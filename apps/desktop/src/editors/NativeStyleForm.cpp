#include "NativeStyleForm.h"

#include "../appearance/ViewportWheel.h"

namespace seq = desktop::sequence;

namespace {
constexpr int scrollStep = 16;
constexpr float scrollbarWidth = 18;
}

StyleForm::~StyleForm() { clear(); }

void StyleForm::useNativeFields(seq::ViewOptions options, std::function<void()> focusChanged) {
    jassert(rows_.empty());
    focusChanged_ = std::move(focusChanged);
    surface_ = std::make_unique<seq::View>([this](auto& painter) { paint(painter); }, std::move(options));
}

void StyleForm::useVerticalScrollbar(std::string title, const char* surface, std::function<void()> scrolled) {
    scrolled_ = std::move(scrolled);
    scrollbar_ = std::make_unique<desktop::AppKitVerticalScrollbar>(std::move(title),
        [this](double offset) { changeOffset(juce::roundToInt(offset)); }, surface);
}

void StyleForm::clear() {
    const juce::ScopedValueSetter clearing(clearing_, true);
    rows_.clear();
}

void StyleForm::add(const juce::String& title, const juce::String& value) {
    auto row = std::make_unique<Row>();
    row->caption = title.toStdString();
    auto& field = *row;
    const auto dispatch = [safe = juce::WeakReference<StyleForm>(this)](auto action) {
        juce::MessageManager::callAsync([safe, action] {
            if (safe) if (const auto callback = safe.get()->*action) callback();
        });
    };
    desktop::ClassicTextInput::Style style;
    style.size = 10.5f;
    style.border = desktop::ClassicTextInput::Border::simpleInset;
    style.textInset = style.editingInset = {4, 0};
    style.allowTextPaste = true;
    row->text = std::make_unique<desktop::ClassicTextInput>(row->caption, value.toStdString(),
        desktop::ClassicTextInput::Actions{
            .submit = [dispatch](std::string) { dispatch(&StyleForm::apply); },
            .cancel = [dispatch](bool restore) { if (restore) dispatch(&StyleForm::cancel); },
            .tab = [&field](bool backwards) {
                desktop::NativeAppKitWindow::focusSiblingView(field.text->accessibilityHandle(), backwards);
            },
            .focusChanged = [this] { if (!clearing_ && focusChanged_) focusChanged_(); }
        }, style);
    rows_.push_back(std::move(row));
}

void StyleForm::addChoice(const juce::String& title, std::span<const std::pair<int, juce::String>> choices, int value) {
    auto row = std::make_unique<Row>();
    row->caption = title.toStdString();
    row->choice = std::make_unique<desktop::AppKitEditorChoice>(16, desktop::AppKitEditorChoice::Placement::list, 8);
    auto& choice = *row->choice;
    choice.setTitle(title);
    for (const auto& [id, label] : choices) choice.addItem(label, id + 1);
    if (std::ranges::none_of(choices, [value](const auto& item) { return item.first == value; }))
        choice.addItem(juce::String(value), value + 1);
    choice.setSelectedId(value + 1, juce::dontSendNotification);
    rows_.push_back(std::move(row));
}

juce::String StyleForm::value(std::size_t index) const {
    const auto& row = *rows_.at(index);
    return row.choice ? juce::String(row.choice->getSelectedId() - 1) : juce::String(row.text->text());
}

bool StyleForm::snapshotChoices(const juce::File& file) const {
    return std::ranges::any_of(rows_, [&file](const auto& row) { return row->choice && row->choice->snapshot(file); });
}

bool StyleForm::hasNativeInputFocus() const {
    return std::ranges::any_of(rows_, [](const auto& row) { return row->text && row->text->focused(); });
}

void StyleForm::appendIndependentKeyViews(std::vector<void*>& views) const {
    for (const auto& row : rows_) {
        auto* view = row->choice ? row->choice->inputView()
            : row->text->attached() ? row->text->accessibilityHandle() : nullptr;
        if (view) views.push_back(view);
    }
}

void* StyleForm::scrollbarView() const {
    return scrollbar_ && scrollbar_->attached() ? scrollbar_->nativeView() : nullptr;
}

void StyleForm::setBounds(seq::Rect frame, int contentWidth, int contentHeight) {
    bounds_ = frame;
    contentWidth_ = contentWidth;
    contentHeight_ = contentHeight;
    offset_ = std::min(offset_, maximumOffset());
}

void StyleForm::present(void* host, seq::Point origin, seq::Rect clip) {
    host_ = host;
    origin_ = origin;
    clip_ = clip;
    sync();
}

bool StyleForm::scroll(seq::Point position, float x, float y, bool shift) {
    if (!visible_ || !bounds_.contains(position) || maximumOffset() == 0) return false;
    const auto delta = desktop::viewportWheelOffset(x, y, shift, false, false, true, scrollStep, scrollStep)[1];
    changeOffset(offset_ + delta);
    return delta != 0;
}

int StyleForm::maximumOffset() const {
    return scrollbar_ ? std::max(0, contentHeight_ - juce::roundToInt(bounds_.height)) : 0;
}

void StyleForm::changeOffset(int offset) {
    offset = std::clamp(offset, 0, maximumOffset());
    if (offset == offset_) return;
    offset_ = offset;
    sync();
    if (const auto scrolled = scrolled_) scrolled();
}

seq::Rect StyleForm::labelBounds(std::size_t row) const {
    const auto width = std::max(80, (contentWidth_ - 18) / 2);
    return {static_cast<float>(6 + static_cast<int>(row % 2) * (width + 6)),
            static_cast<float>(row / 2 * 48) - offset_, static_cast<float>(width), 19};
}

void StyleForm::paint(seq::Painter& painter) const {
    for (std::size_t index = 0; index < rows_.size(); ++index) {
        auto box = labelBounds(index);
        box.x += 2;
        box.width -= 4;
        if (!box.intersect(painter.dirty()).empty())
            painter.text(box, rows_[index]->caption, seq::Font::caption, 12, 0xff000000);
    }
}

void StyleForm::sync() {
    auto frame = bounds_.translated(origin_);
    const bool scrollable = maximumOffset() > 0 && frame.width > scrollbarWidth && frame.height > scrollbarWidth;
    const auto rail = scrollable ? frame.removeFromRight(scrollbarWidth) : seq::Rect{};
    const auto clip = frame.intersect(clip_);
    auto* host = visible_ && !clip.empty() ? host_ : nullptr;
    if (surface_) {
        if (host) {
            surface_->attach(host, frame);
            surface_->setContentClip(clip.translated({-frame.x, -frame.y}));
            surface_->invalidate({0, 0, frame.width, frame.height});
        } else surface_->detach();
    }
    for (std::size_t index = 0; index < rows_.size(); ++index) {
        const auto label = labelBounds(index);
        const seq::Rect field{frame.x + label.x, frame.y + label.y + 20, label.width, 24};
        auto& row = *rows_[index];
        if (row.choice) {
            row.choice->setBounds(field);
            row.choice->present(host, clip);
        } else if (host && !field.intersect(clip).empty()) {
            row.text->attach(host, field, field.intersect(clip), desktop::ClassicTextInput::Host::peer);
        } else if (row.text->attached()) row.text->detach(false);
    }
    if (!scrollbar_) return;
    const auto railClip = rail.intersect(clip_);
    if (host_ && visible_ && scrollable && !railClip.empty()) {
        scrollbar_->attachRange(host_, rail, {static_cast<double>(contentHeight_), rail.height,
            static_cast<double>(offset_), scrollStep}, railClip);
    } else scrollbar_->detach();
}
