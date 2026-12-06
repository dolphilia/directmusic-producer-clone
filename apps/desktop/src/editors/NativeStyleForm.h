#pragma once

#include "../appearance/AppKitEditorChoice.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../appearance/ClassicTextInput.h"

#include <span>

class StyleForm final {
public:
    StyleForm() = default;
    ~StyleForm();

    void useNativeFields(desktop::sequence::ViewOptions, std::function<void()> focusChanged);
    void useVerticalScrollbar(std::string title, const char* surface, std::function<void()> scrolled);
    void clear();
    void add(const juce::String& title, const juce::String& value);
    void addChoice(const juce::String& title, std::span<const std::pair<int, juce::String>> choices, int value);
    juce::String value(std::size_t index) const;
    bool snapshotChoices(const juce::File&) const;
    bool hasNativeInputFocus() const;
    void appendIndependentKeyViews(std::vector<void*>&) const;
    void* scrollbarView() const;

    void setVisible(bool visible) { visible_ = visible; }
    void setBounds(desktop::sequence::Rect frame, int contentWidth, int contentHeight);
    void present(void* host, desktop::sequence::Point origin, desktop::sequence::Rect clip);
    bool scroll(desktop::sequence::Point, float x, float y, bool shift);

    std::function<void()> apply, cancel;

private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(StyleForm)

    struct Row {
        std::string caption;
        std::unique_ptr<desktop::ClassicTextInput> text;
        std::unique_ptr<desktop::AppKitEditorChoice> choice;
    };

    void changeOffset(int offset);
    int maximumOffset() const;
    desktop::sequence::Rect labelBounds(std::size_t row) const;
    void sync();
    void paint(desktop::sequence::Painter&) const;

    std::vector<std::unique_ptr<Row>> rows_;
    std::unique_ptr<desktop::sequence::View> surface_;
    std::unique_ptr<desktop::AppKitVerticalScrollbar> scrollbar_;
    std::function<void()> focusChanged_, scrolled_;
    void* host_ = nullptr;
    desktop::sequence::Rect bounds_, clip_;
    desktop::sequence::Point origin_;
    int contentWidth_ = 0, contentHeight_ = 0, offset_ = 0;
    bool visible_ = false, clearing_ = false;
};
