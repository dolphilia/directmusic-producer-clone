#include "HelpWindow.h"
#include "HelpCatalog.h"
#include "ProducerLook.h"
#include "ReskiaRaster.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace desktop {
#if JUCE_MAC
void printHelpTopic(const HelpTopic&);
#endif

namespace {

const auto windowBackground = juce::Colour(0xfff2f3f5);
const auto articleText = juce::Colour(0xff202733);
const auto linkColour = juce::Colour(0xff1459a0);

juce::String helpText(bool japanese, const char* english, const char* translated) {
    return juce::String::fromUTF8(japanese ? translated : english);
}

class ContentsItem final : public juce::TreeViewItem {
public:
    ContentsItem(const HelpTopic& topic, std::function<void(juce::String)> open)
        : topic_(topic), open_(std::move(open)) {}

    bool mightContainSubItems() override { return getNumSubItems() > 0; }
    juce::String getUniqueName() const override { return topic_.id; }
    juce::String getAccessibilityName() override { return topic_.title; }
    void itemSelectionChanged(bool selected) override {
        if (selected)
            open_(topic_.id);
    }
    void paintItem(juce::Graphics& output, int width, int height) override {
        paintClassicControl(output, {0, 0, width, height}, "Help contents rows", [&](juce::Graphics& g) {
            if (isSelected())
                g.fillAll(linkColour);
            g.setColour(isSelected() ? juce::Colours::white : articleText);
            g.setFont(juce::FontOptions(13));
            const auto row = juce::Rectangle<int>(4, 0, std::max(0, width - 8), height);
            g.drawText(topic_.title, row, juce::Justification::centredLeft);
        });
    }

private:
    const HelpTopic& topic_;
    std::function<void(juce::String)> open_;
};

class HelpEmptyResults final : public juce::Label {
private:
    void paint(juce::Graphics& output) override {
        paintClassicControl(output, getLocalBounds(), "Help empty results", [this](juce::Graphics& g) {
            juce::Label::paint(g);
        });
    }
};

void styleHelpScrollbars(ProducerLook& look, juce::Viewport& viewport) {
    look.useClassicScrollbar(viewport.getVerticalScrollBar());
    look.useClassicScrollbar(viewport.getHorizontalScrollBar());
}

class HelpTabs final : public juce::TabbedComponent {
public:
    HelpTabs() : TabbedComponent(juce::TabbedButtonBar::TabsAtTop) {
        getTabbedButtonBar().setLookAndFeel(&tabLook_);
    }
    ~HelpTabs() override { getTabbedButtonBar().setLookAndFeel(nullptr); }

private:
    void paint(juce::Graphics& output) override {
        paintClassicControl(output, getLocalBounds(), "Help navigation tab frame", [this](juce::Graphics& g) {
            juce::TabbedComponent::paint(g);
        });
    }

    ProducerPropertyTabLook tabLook_;
};

class TopicList final : public juce::Component, private juce::ListBoxModel {
public:
    TopicList(const HelpCatalog& catalog, bool searchBody, bool japanese, ProducerLook& look,
              std::function<void(juce::String)> open)
        : catalog_(catalog), open_(std::move(open)), searchBody_(searchBody) {
        const auto title = searchBody ? helpText(japanese, "Search help", "ヘルプを検索")
                                      : helpText(japanese, "Filter help index", "索引を絞り込む");
        useReskiaTextEditor(query_);
        query_.setTitle(title);
        query_.setTextToShowWhenEmpty(title, juce::Colours::grey);
        query_.setColour(juce::TextEditor::backgroundColourId, juce::Colours::white);
        query_.setColour(juce::TextEditor::textColourId, articleText);
        query_.setColour(juce::TextEditor::highlightColourId, linkColour);
        query_.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
        query_.setColour(juce::CaretComponent::caretColourId, articleText);
        query_.onTextChange = [this] { updateList(); };
        query_.onReturnKey = [this] { activate(list_.getSelectedRow()); };
        list_.setTitle(searchBody ? helpText(japanese, "Search results", "検索結果")
                                  : helpText(japanese, "Help index", "ヘルプの索引"));
        list_.setRowHeight(25);
        list_.setColour(juce::ListBox::backgroundColourId, windowBackground);
        styleHelpScrollbars(look, *list_.getViewport());
        noResults_.setColour(juce::Label::textColourId, articleText);
        noResults_.setText(helpText(japanese, "No matching topics.", "該当する記事がありません。"), juce::dontSendNotification);
        addAndMakeVisible(query_);
        addAndMakeVisible(list_);
        addChildComponent(noResults_);
        updateList();
    }

    ~TopicList() override { list_.setModel(nullptr); }

    void resized() override {
        auto area = getLocalBounds().reduced(6);
        query_.setBounds(area.removeFromTop(30).withTrimmedBottom(5));
        list_.setBounds(area);
        noResults_.setBounds(area.removeFromTop(28).reduced(4, 0));
    }

private:
    const HelpCatalog& catalog_;
    std::function<void(juce::String)> open_;
    bool searchBody_;
    std::vector<const HelpTopic*> pages_;
    juce::TextEditor query_;
    juce::ListBox list_{{}, this};
    HelpEmptyResults noResults_;

    void updateList() {
        pages_ = catalog_.matching(query_.getText(), searchBody_);
        list_.deselectAllRows();
        list_.updateContent();
        if (!query_.getText().trim().isEmpty() && !pages_.empty())
            list_.selectRow(0);
        noResults_.setVisible(!query_.getText().trim().isEmpty() && pages_.empty());
        list_.repaint();
    }
    int getNumRows() override { return static_cast<int>(pages_.size()); }
    juce::String getNameForRow(int row) override {
        return juce::isPositiveAndBelow(row, getNumRows()) ? pages_[static_cast<std::size_t>(row)]->title : "";
    }
    void paintListBoxItem(int row, juce::Graphics& output, int width, int height, bool selected) override {
        paintClassicControl(output, {0, 0, width, height}, "Help index and search rows", [&](juce::Graphics& g) {
            if (selected)
                g.fillAll(linkColour);
            g.setColour(selected ? juce::Colours::white : articleText);
            g.setFont(juce::FontOptions(13));
            g.drawText(getNameForRow(row), 6, 0, width - 10, height, juce::Justification::centredLeft);
        });
    }
    void activate(int row) {
        if (juce::isPositiveAndBelow(row, getNumRows()))
            open_(pages_[static_cast<std::size_t>(row)]->id);
    }
    void listBoxItemClicked(int row, const juce::MouseEvent& event) override {
        if (!event.mods.isPopupMenu())
            activate(row);
    }
    void returnKeyPressed(int row) override { activate(row); }
};

void revealFocusedArticleItem(juce::Component& item) {
    auto* viewport = item.findParentComponentOfClass<juce::Viewport>();
    if (viewport == nullptr)
        return;
    const auto visible = viewport->getViewArea();
    const auto bounds = item.getBounds();
    if (bounds.getY() < visible.getY() || bounds.getHeight() >= visible.getHeight())
        viewport->setViewPosition(0, bounds.getY());
    else if (bounds.getBottom() > visible.getBottom())
        viewport->setViewPosition(0, bounds.getBottom() - visible.getHeight());
}

class ArticleText final : public juce::Component {
public:
    ArticleText(juce::String text, float size, bool bold = false, bool cell = false)
        : size_(size), bold_(bold), cell_(cell) {
        setTitle(text);
        setWantsKeyboardFocus(true);
    }

    int measure(int width, float scale) {
        if (width == layoutWidth_ && scale == layoutScale_)
            return measuredHeight();
#if PRODUCER_DESKTOP_RESKIA
        textRaster_ = {};
#endif
        layoutWidth_ = width;
        layoutScale_ = scale;
        juce::AttributedString text(getTitle());
        text.setFont(juce::FontOptions(size_ * scale, bold_ ? juce::Font::bold : juce::Font::plain));
        text.setColour(articleText);
        const auto inset = cell_ ? 12 : 0;
        layout_.createLayout(text, static_cast<float>(std::max(1, width - inset)));
        return measuredHeight();
    }
    void paint(juce::Graphics& output) override {
        const auto bounds = getLocalBounds();
#if PRODUCER_DESKTOP_RESKIA
        const auto direct = isReskiaRaster(output);
#else
        constexpr auto direct = false;
#endif
        paintClassicControl(output, bounds, "Help article text and tables", [&](juce::Graphics& g) {
            if (cell_)
                g.fillAll(bold_ ? juce::Colour(0xffe5ecf5) : juce::Colour(0xfff3f6fa));
            drawText(g, direct);
            if (hasKeyboardFocus(false)) {
                g.setColour(linkColour);
                g.drawRect(bounds);
            }
        });
    }

private:
    int measuredHeight() const {
        return static_cast<int>(std::ceil(layout_.getHeight())) + (cell_ ? 12 : 3);
    }

    void drawText(juce::Graphics& g, [[maybe_unused]] bool direct) {
        const auto inset = cell_ ? 6 : 0;
        const juce::Rectangle<int> area{inset, inset, std::max(1, getWidth() - 2 * inset),
                                       static_cast<int>(std::ceil(layout_.getHeight()))};
        const auto paint = [&](juce::Graphics& target) {
            layout_.draw(target, area.toFloat().withHeight(layout_.getHeight()));
        };
#if PRODUCER_DESKTOP_RESKIA
        // Only cache text inside the direct AppKit frame. Background and focus still paint live.
        const auto bounds = getLocalBounds();
        if (direct && g.clipRegionIntersects(bounds)) {
            const auto scale = g.getInternalContext().getPhysicalPixelScaleFactor();
            if (scale == 1.0f || scale == 2.0f) {
                const auto pixels = bounds * static_cast<int>(scale);
                if (rasterScale_ != scale || textRaster_.getBounds() != pixels) {
                    rasterScale_ = scale;
                    if (rasteriseReskiaImage(textRaster_, bounds, scale, paint) != nullptr)
                        textRaster_ = {};
                }
                if (textRaster_.isValid()) {
                    const juce::Graphics::ScopedSaveState saved(g);
                    g.setOpacity(1.0f);
                    g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
                    g.drawImage(textRaster_, bounds.toFloat());
                    return;
                }
            }
        }
#endif
        paint(g);
    }

    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override {
        return std::make_unique<juce::AccessibilityHandler>(*this, juce::AccessibilityRole::staticText);
    }

    void focusGained(FocusChangeType) override {
        revealFocusedArticleItem(*this);
        repaint();
    }
    void focusLost(FocusChangeType) override { repaint(); }

    float size_;
    bool bold_, cell_;
    juce::TextLayout layout_;
    int layoutWidth_ = 0;
    float layoutScale_ = 0.0f;
#if PRODUCER_DESKTOP_RESKIA
    juce::Image textRaster_;
    float rasterScale_ = 0.0f;
#endif
};

class TopicLink final : public juce::HyperlinkButton {
public:
    TopicLink(juce::String text, juce::String target, std::function<void(juce::String)> open)
        : juce::HyperlinkButton(std::move(text), {}), target_(std::move(target)), open_(std::move(open)) {
        setColour(juce::HyperlinkButton::textColourId, linkColour);
    }
    int measure(int width, float scale) {
        juce::AttributedString text(getButtonText());
        text.setFont(juce::FontOptions(15.0f * scale, juce::Font::underlined));
        text.setColour(linkColour);
        layout_.createLayout(text, static_cast<float>(std::max(1, width - 4)));
        return static_cast<int>(std::ceil(layout_.getHeight())) + 8;
    }
    void paintButton(juce::Graphics& output, bool highlighted, bool down) override {
        const auto bounds = getLocalBounds();
        paintClassicControl(output, bounds, "Help article links", [&](juce::Graphics& g) {
            if (highlighted || down)
                g.fillAll(juce::Colour(0xffeef4fb));
            if (hasKeyboardFocus(true)) {
                g.setColour(linkColour);
                g.drawRect(bounds);
            }
            layout_.draw(g, bounds.toFloat().reduced(2.0f, 4.0f));
        });
    }
    void clicked() override {
        auto open = open_;
        open(target_);
    }
    void focusGained(FocusChangeType cause) override {
        juce::HyperlinkButton::focusGained(cause);
        revealFocusedArticleItem(*this);
    }

private:
    juce::String target_;
    std::function<void(juce::String)> open_;
    juce::TextLayout layout_;
};

class Article final : public juce::Component {
public:
    explicit Article(std::function<void(juce::String)> open) : open_(std::move(open)) {
        setTitle("Help article");
    }

    void showTopic(const HelpTopic& topic) {
        rows_.clear();
        setTitle(topic.title);
        appendText(topic.title, 26.0f, true, 18);
        for (const auto& block : topic.body) {
            switch (block.type) {
                case HelpBlock::Type::paragraph:
                    appendText(block.text, 15.0f, false, 12);
                    break;
                case HelpBlock::Type::heading:
                    appendText(block.text, 19.0f, true, 7, block.anchor);
                    break;
                case HelpBlock::Type::list:
                    for (const auto& item : block.rows.front())
                        appendText(juce::String::fromUTF8("•  ") + item, 15.0f, false, 7);
                    break;
                case HelpBlock::Type::table:
                    for (std::size_t i = 0; i < block.rows.size(); ++i)
                        appendTableRow(block.rows[i], i == 0);
                    break;
                case HelpBlock::Type::link: {
                    auto& row = rows_.emplace_back();
                    row.link = std::make_unique<TopicLink>(block.text, block.target, open_);
                    addAndMakeVisible(*row.link);
                    break;
                }
            }
        }
    }

    void reflow(int width, int minHeight, float scale) {
        constexpr int margin = 20;
        const auto textWidth = std::max(1, width - 2 * margin);
        int y = margin;
        for (auto& row : rows_) {
            if (row.link) {
                const auto height = row.link->measure(textWidth, scale);
                row.link->setBounds(margin, y, textWidth, height);
                y += height;
            } else if (row.right) {
                const auto leftWidth = std::max(1, textWidth * 2 / 5);
                const auto rightWidth = std::max(1, textWidth - leftWidth - 1);
                const auto height = std::max(row.left->measure(leftWidth, scale), row.right->measure(rightWidth, scale));
                row.left->setBounds(margin, y, leftWidth, height);
                row.right->setBounds(margin + leftWidth + 1, y, rightWidth, height);
                y += height + 1;
            } else {
                const auto height = row.left->measure(textWidth, scale);
                row.left->setBounds(margin, y, textWidth, height);
                y += height + row.gap;
            }
        }
        setSize(width, std::max(minHeight, y + margin));
        repaint();
    }

    int anchorY(const juce::String& anchor) const {
        if (anchor.isEmpty())
            return 0;
        const auto row = std::ranges::find_if(rows_, [&anchor](const auto& entry) { return entry.anchor == anchor; });
        return row == rows_.end() ? 0 : row->left->getY();
    }

    void paint(juce::Graphics& output) override {
        paintClassicControl(output, getLocalBounds(), "Help article background",
                            [](juce::Graphics& g) { g.fillAll(juce::Colours::white); });
    }

private:
    struct Row {
        std::unique_ptr<ArticleText> left, right;
        std::unique_ptr<TopicLink> link;
        int gap = 0;
        juce::String anchor;
    };

    std::vector<Row> rows_;
    std::function<void(juce::String)> open_;

    void appendText(const juce::String& text, float size, bool bold, int gap, const juce::String& anchor = {}) {
        auto& row = rows_.emplace_back();
        row.left = std::make_unique<ArticleText>(text, size, bold);
        row.anchor = anchor;
        row.gap = gap;
        addAndMakeVisible(*row.left);
    }
    void appendTableRow(const juce::StringArray& cells, bool heading) {
        auto& row = rows_.emplace_back();
        row.left = std::make_unique<ArticleText>(cells[0], 14.0f, heading, true);
        row.right = std::make_unique<ArticleText>(cells[1], 14.0f, heading, true);
        addAndMakeVisible(*row.left);
        addAndMakeVisible(*row.right);
    }
};

}

class HelpWindow::Viewer final : public juce::Component {
public:
    explicit Viewer(bool japanese)
        : japanese_(japanese), catalog_(HelpCatalog::bundled(japanese)),
          index_(catalog_, false, japanese, scrollbarLook_, [this](auto target) { open(target); }),
          search_(catalog_, true, japanese, scrollbarLook_, [this](auto target) { open(target); }),
          article_([this](auto target) { open(target); }) {
        for (auto* child : std::initializer_list<juce::Component*>{&toggle_, &back_, &forward_, &smaller_, &larger_, &tabs_, &viewport_})
            addAndMakeVisible(*child);
        contents_.setTitle(label("Help contents", "ヘルプの目次"));
        styleHelpScrollbars(scrollbarLook_, *contents_.getViewport());
        root_ = makeTree(*catalog_.find("home"));
        contents_.setRootItem(root_.get());
        root_->setOpen(false);
        tabs_.addTab(label("Contents", "目次"), windowBackground, &contents_, false);
        tabs_.addTab(label("Index", "索引"), windowBackground, &index_, false);
        tabs_.addTab(label("Search", "検索"), windowBackground, &search_, false);
        viewport_.setViewedComponent(&article_, false);
        viewport_.setScrollBarsShown(true, false);
        styleHelpScrollbars(scrollbarLook_, viewport_);
        viewport_.setTitle(label("Help article scroll area", "ヘルプ本文のスクロール領域"));
        viewport_.getVerticalScrollBar().setTitle(label("Article position", "本文のスクロール位置"));
        updateNavigationToggle();
        toggle_.onClick = [this] {
            tabs_.setVisible(!tabs_.isVisible());
            updateNavigationToggle();
            resized();
        };
        back_.setButtonText(label("Back", "戻る"));
        forward_.setButtonText(label("Forward", "進む"));
        back_.onClick = [this] { navigate(-1); };
        forward_.onClick = [this] { navigate(1); };
        smaller_.setTitle(label("Reduce help text size", "ヘルプの文字を小さくする"));
        larger_.setTitle(label("Increase help text size", "ヘルプの文字を大きくする"));
        smaller_.onClick = [this] { changeTextSize(-1); };
        larger_.onClick = [this] { changeTextSize(1); };
#if JUCE_MAC
        addAndMakeVisible(print_);
        print_.setButtonText(label("Print...", "印刷…"));
        print_.setTitle(label("Print article", "記事を印刷"));
        print_.onClick = [this] { printArticle(); };
#endif
        display();
    }

    ~Viewer() override {
        viewport_.setViewedComponent(nullptr, false);
        tabs_.clearTabs();
        contents_.setRootItem(nullptr);
    }

    void open(const juce::String& target) {
        const auto id = target.upToFirstOccurrenceOf("#", false, false);
        const auto* topic = catalog_.find(id);
        const auto anchor = target.fromFirstOccurrenceOf("#", false, false);
        if (!topic || (topic == history_[current_].topic && anchor == history_[current_].anchor))
            return;
        rememberScroll();
        history_.resize(current_ + 1);
        history_.push_back({topic, anchor, std::nullopt});
        ++current_;
        display();
    }

    void resized() override {
        auto area = getLocalBounds();
        auto bar = area.removeFromTop(40).reduced(8, 6);
        for (auto* button : {&toggle_, &back_, &forward_})
            button->setBounds(bar.removeFromLeft(76).reduced(2, 0));
        larger_.setBounds(bar.removeFromRight(38).reduced(2, 0));
        smaller_.setBounds(bar.removeFromRight(38).reduced(2, 0));
#if JUCE_MAC
        print_.setBounds(bar.removeFromRight(70).reduced(2, 0));
#endif
        if (tabs_.isVisible())
            tabs_.setBounds(area.removeFromLeft(std::clamp(area.getWidth() / 3, 170, 310)).reduced(3));
        viewport_.setBounds(area.reduced(3));
        article_.reflow(std::max(1, viewport_.getWidth() - viewport_.getScrollBarThickness()),
                        viewport_.getHeight(), 1.0f + static_cast<float>(textSize_) * 0.15f);
    }
    void paint(juce::Graphics& output) override {
        static const bool profile =
            juce::SystemStats::getEnvironmentVariable("PRODUCER_HELP_PAINT_PROFILE", {}) == "1";
        if (profile) {
            paintStarted_ = juce::Time::getMillisecondCounterHiRes();
            paintClip_ = output.getClipBounds().getIntersection(getLocalBounds());
#if PRODUCER_DESKTOP_RESKIA
            reskiaFrame_ = isReskiaRaster(output);
#endif
        }
        paintClassicControl(output, getLocalBounds(), "Help viewer background",
                            [](juce::Graphics& g) { g.fillAll(windowBackground); });
    }
    void paintOverChildren(juce::Graphics&) override {
        if (!paintStarted_)
            return;
        const auto elapsed = juce::Time::getMillisecondCounterHiRes() - *paintStarted_;
        juce::Logger::writeToLog(juce::String("Help frame: ") + (reskiaFrame_ ? "reskia" : "juce")
            + " y=" + juce::String(viewport_.getViewPositionY())
            + " clip=" + juce::String(paintClip_.getWidth()) + "x" + juce::String(paintClip_.getHeight())
            + " ms=" + juce::String(elapsed, 3));
        paintStarted_.reset();
    }
    void focusReadingArea() { viewport_.grabKeyboardFocus(); }

#if JUCE_MAC
    void printArticle() const { printHelpTopic(*history_[current_].topic); }
#endif

private:
    struct Visit {
        const HelpTopic* topic;
        juce::String anchor;
        std::optional<int> scroll;
    };
    const bool japanese_;
    const HelpCatalog& catalog_;
    std::vector<Visit> history_{{catalog_.find("home"), {}, std::nullopt}};
    std::size_t current_ = 0;
    int textSize_ = 0;
    ProducerDialogButton toggle_{"Hide"}, back_{"Back"}, forward_{"Forward"}, smaller_{"A-"}, larger_{"A+"};
#if JUCE_MAC
    ProducerDialogButton print_{"Print..."};
#endif
    ProducerLook scrollbarLook_;
    HelpTabs tabs_;
    juce::TreeView contents_;
    std::unique_ptr<ContentsItem> root_;
    std::map<juce::String, ContentsItem*> items_;
    TopicList index_, search_;
    Article article_;
    juce::Viewport viewport_;
    std::optional<double> paintStarted_;
    juce::Rectangle<int> paintClip_;
    bool reskiaFrame_ = false;

    juce::String label(const char* english, const char* translated) const {
        return helpText(japanese_, english, translated);
    }
    void updateNavigationToggle() {
        toggle_.setButtonText(tabs_.isVisible() ? label("Hide", "隠す") : label("Show", "表示"));
        toggle_.setTitle(tabs_.isVisible() ? label("Hide help navigation", "ヘルプのナビゲーションを隠す")
                                          : label("Show help navigation", "ヘルプのナビゲーションを表示"));
    }

    std::unique_ptr<ContentsItem> makeTree(const HelpTopic& topic) {
        auto item = std::make_unique<ContentsItem>(topic, [this](auto target) { open(target); });
        items_.emplace(topic.id, item.get());
        for (const auto& child : catalog_.topics())
            if (child.parent == topic.id)
                item->addSubItem(makeTree(child).release());
        return item;
    }
    void rememberScroll() { history_[current_].scroll = viewport_.getViewPositionY(); }
    void navigate(int delta) {
        const auto next = static_cast<int>(current_) + delta;
        if (!juce::isPositiveAndBelow(next, static_cast<int>(history_.size())))
            return;
        rememberScroll();
        current_ = static_cast<std::size_t>(next);
        display();
    }
    void display() {
        const auto& visit = history_[current_];
        auto* item = items_.at(visit.topic->id);
        for (auto* parent = item->getParentItem(); parent; parent = parent->getParentItem())
            parent->setOpen(true);
        item->setSelected(true, true, juce::dontSendNotification);
        contents_.scrollToKeepItemVisible(item);
        const auto reading = article_.hasKeyboardFocus(true);
        article_.showTopic(*visit.topic);
        resized();
        viewport_.setViewPosition(0, visit.scroll.value_or(article_.anchorY(visit.anchor)));
        if (reading)
            focusReadingArea();
        back_.setEnabled(current_ > 0);
        forward_.setEnabled(current_ + 1 < history_.size());
    }
    void changeTextSize(int delta) {
        textSize_ = std::clamp(textSize_ + delta, -1, 4);
        smaller_.setEnabled(textSize_ > -1);
        larger_.setEnabled(textSize_ < 4);
        resized();
    }
};

HelpWindow::HelpWindow(juce::Component& owner, bool japanese)
    : DocumentWindow(helpText(japanese, "DirectMusic Producer Help", "DirectMusic Producer ヘルプ"),
                     windowBackground, closeButton, false),
      viewer_(std::make_unique<Viewer>(japanese)) {
    setAssociatedComponent(&owner);
    setUsingNativeTitleBar(true);
    setResizable(true, false);
    setResizeLimits(550, 300, 1200, 900);
    setContentNonOwned(viewer_.get(), false);
    centreAroundComponent(&owner, 740, 480);
}

HelpWindow::~HelpWindow() { clearContentComponent(); }

void HelpWindow::show(const juce::String& topic) {
    const auto enteringHelp = !isVisible() || !hasKeyboardFocus(true);
    if (topic.isNotEmpty())
        viewer_->open(topic);
    if (!isOnDesktop())
        desktop::addAppOwnedWindowToDesktop(*this, "Help");
    setVisible(true);
    toFront(true);
    if (enteringHelp)
        viewer_->focusReadingArea();
}

void HelpWindow::closeButtonPressed() {
    setVisible(false);
    if (closed)
        closed();
}

bool HelpWindow::keyPressed(const juce::KeyPress& key) {
#if JUCE_MAC
    if (key == juce::KeyPress('p', juce::ModifierKeys::commandModifier, 0)) {
        viewer_->printArticle();
        return true;
    }
#endif
    if (key != juce::KeyPress('w', juce::ModifierKeys::commandModifier, 0))
        return DocumentWindow::keyPressed(key);
    closeButtonPressed();
    return true;
}
}
