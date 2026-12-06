#include "HelpWindow.h"
#include "HelpCatalog.h"

#include "NativeHelpWindow.h"

#include <optional>
#include <utility>

namespace desktop {

void printHelpTopic(const HelpTopic&);

class HelpWindow::Viewer final {
public:
    Viewer(HelpWindow& help, void* owner, sequence::Rect placement, bool japanese)
        : catalog_(HelpCatalog::bundled(japanese)),
          window_(owner, placement, japanese, topics(catalog_), {
              [this](const std::string& target) { open(juce::String::fromUTF8(target.c_str())); },
              [this](const std::string& query, bool body) { return matches(query, body); },
              [this](int delta) { navigate(delta); },
              [this] { printHelpTopic(*history_[current_].topic); },
              [&help] { if (help.closed) help.closed(); }
          }) {
        display();
    }

    void show(const juce::String& topic) {
        if (topic.isNotEmpty()) open(topic);
        window_.show();
    }

    bool isVisible() const { return window_.isVisible(); }
    bool isActive() const { return window_.isActive(); }
    void close() { window_.close(); }
    bool snapshot(const juce::File& file) const {
        return isVisible() && file.getParentDirectory().createDirectory() && window_.snapshot(file.getFullPathName().toRawUTF8());
    }

private:
    static std::vector<NativeHelpContents::Topic> topics(const HelpCatalog& catalog) {
        std::vector<NativeHelpContents::Topic> items;
        items.reserve(catalog.topics().size());
        for (const auto& topic : catalog.topics())
            items.push_back({topic.id.toStdString(), topic.parent.toStdString(), topic.title.toStdString()});
        return items;
    }

    NativeHelpTopicList::Matches matches(const std::string& text, bool includeBody) const {
        const auto query = juce::String::fromUTF8(text.c_str());
        NativeHelpTopicList::Matches result{{}, query.trim().isNotEmpty()};
        for (const auto* item : catalog_.matching(query, includeBody))
            result.topics.push_back({item->title.toStdString(), item->id.toStdString()});
        return result;
    }

    void open(const juce::String& target) {
        const auto* topic = catalog_.find(target.upToFirstOccurrenceOf("#", false, false));
        const auto anchor = target.fromFirstOccurrenceOf("#", false, false).toStdString();
        if (!topic || (topic == history_[current_].topic && anchor == history_[current_].anchor)) return;
        rememberScroll();
        history_.resize(current_ + 1);
        history_.push_back({topic, anchor, std::nullopt});
        ++current_;
        display();
    }

    void navigate(int delta) {
        const auto next = static_cast<int>(current_) + delta;
        if (!juce::isPositiveAndBelow(next, static_cast<int>(history_.size()))) return;
        rememberScroll();
        current_ = static_cast<std::size_t>(next);
        display();
    }

    void rememberScroll() { history_[current_].scroll = window_.scrollOffset(); }

    void display() {
        const auto& visit = history_[current_];
        window_.setTopic(visit.topic->id.toStdString(), visit.topic->title.toStdString(), articleRows(*visit.topic),
                         visit.anchor, visit.scroll, current_ > 0, current_ + 1 < history_.size());
    }

    static std::vector<NativeHelpArticle::Row> articleRows(const HelpTopic& topic) {
        using Row = NativeHelpArticle::Row;
        std::vector<Row> rows;
        rows.push_back({.text = topic.title.toStdString(), .textSize = 26, .gap = 18, .bold = true});
        for (const auto& block : topic.body) {
            switch (block.type) {
                case HelpBlock::Type::paragraph:
                    rows.push_back({.text = block.text.toStdString(), .textSize = 15, .gap = 12});
                    break;
                case HelpBlock::Type::heading:
                    rows.push_back({.text = block.text.toStdString(), .anchor = block.anchor.toStdString(),
                                    .textSize = 19, .gap = 7, .bold = true});
                    break;
                case HelpBlock::Type::list:
                    for (const auto& item : block.rows.front())
                        rows.push_back({.text = "•  " + item.toStdString(), .textSize = 15, .gap = 7});
                    break;
                case HelpBlock::Type::table:
                    for (std::size_t i = 0; i < block.rows.size(); ++i)
                        rows.push_back({.text = block.rows[i][0].toStdString(), .rightColumn = block.rows[i][1].toStdString(),
                                        .textSize = 14, .gap = 1, .bold = i == 0, .table = true});
                    break;
                case HelpBlock::Type::link:
                    rows.push_back({.text = block.text.toStdString(), .target = block.target.toStdString(), .textSize = 15});
                    break;
            }
        }
        return rows;
    }

    struct Visit {
        const HelpTopic* topic;
        std::string anchor;
        std::optional<double> scroll;
    };

    const HelpCatalog& catalog_;
    std::vector<Visit> history_{{catalog_.find("home"), {}, std::nullopt}};
    std::size_t current_ = 0;
    NativeHelpWindow window_;
};

HelpWindow::HelpWindow(void* owner, sequence::Rect placement, bool japanese)
    : viewer_(std::make_unique<Viewer>(*this, owner, placement, japanese)) {}
HelpWindow::~HelpWindow() = default;
void HelpWindow::show(const juce::String& topic) { viewer_->show(topic); }
void HelpWindow::closeButtonPressed() { viewer_->close(); }
bool HelpWindow::isVisible() const { return viewer_->isVisible(); }
bool HelpWindow::isActiveWindow() const { return viewer_->isActive(); }
bool HelpWindow::snapshot(const juce::File& file) const { return viewer_->snapshot(file); }

}
