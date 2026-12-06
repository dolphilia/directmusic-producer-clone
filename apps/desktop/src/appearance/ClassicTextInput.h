#pragma once

#include "../sequence/SequenceView.h"

#include <cstddef>
#include <optional>
#include <string>

namespace desktop {

class ClassicTextInput {
public:
    enum class Border { outline, bevel, inset, focusOutline, simpleInset, none };
    enum class Host { nextToPeer, peer };

    struct Actions {
        std::function<void(std::string)> submit;
        std::function<void(bool restoreFocus)> cancel;
        std::function<void(std::string)> change{};
        std::function<void(bool backwards)> tab{};
        std::function<void(std::string)> blur{};
        std::function<void(int delta)> step{};
        std::function<void()> focusChanged{};
    };

    struct Style {
        std::string placeholder;
        float size = 12;
        std::uint32_t ink = 0xff000000;
        std::uint32_t selection = 0xffc3c3fb;
        std::uint32_t selectionInk = 0xff000000;
        sequence::Point textInset{0, 0};
        sequence::Point editingInset{0, 0};
        std::uint32_t outlineColour = 0;
        std::uint32_t focusedOutlineColour = 0;
        std::uint32_t placeholderInk = 0;
        bool editable = true;
        Border border = Border::outline;
        bool showEndWhenClipped = false;
        bool centreUnfocusedText = false;
        std::size_t digitLimit = 0;
        bool allowTextPaste = false;
        std::size_t characterLimit = 0;
        std::uint32_t background = 0xffffffff;
    };

    ClassicTextInput(std::string title, std::string value, Actions);
    ClassicTextInput(std::string title, std::string value, Actions, Style);
    ~ClassicTextInput();
    ClassicTextInput(const ClassicTextInput&) = delete;
    ClassicTextInput& operator=(const ClassicTextInput&) = delete;

    bool attachAndFocus(void* parent, sequence::Rect frame);
    bool attach(void* parent, sequence::Rect frame, std::optional<sequence::Rect> clip = std::nullopt,
                Host placement = Host::nextToPeer);
    void detach(bool commitOnBlur = true);
    bool attached() const;
    bool focused() const;
    void* accessibilityHandle() const { return field; }
    bool focus();
    void resignFocus();
    void clearSelection();
    std::string text() const;
    void setText(const std::string&);
    void setTitle(const std::string&);
    void setEnabled(bool enabled);
    void setEditable(bool editable);
    void setColours(std::uint32_t ink, std::uint32_t background);
    void setTooltip(const std::string&);

private:
    void* field;
    void* eventMonitor = nullptr;
    void* clipView = nullptr;
    std::unique_ptr<sequence::View> outline;
    sequence::Rect outlineBounds;
    std::uint32_t outlineColour;
    std::uint32_t focusedOutlineColour;
    Border border;
};

}
