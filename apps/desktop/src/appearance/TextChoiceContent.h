#pragma once

#include "AppKitContentSheet.h"
#include "ClassicChoicePopup.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace desktop {

class TextChoiceContent {
public:
    struct Note {
        sequence::Rect bounds;
        std::string text;
    };

    struct Form {
        int width, height;
        sequence::Rect acceptButton, cancelButton;
        std::string title, description;
        std::string acceptLabel, cancelLabel;
        const char* failureStatus;
        const char* failureVariable;
        const char* surfaceName;
        bool labelColon = false;
        bool focusAccept = false;
        float descriptionHeight = 59;
        std::vector<std::string> descriptionLines{};
        std::optional<Note> note{};
    };

    struct Choices {
        std::vector<ClassicPopupItem> items;
        int selectedId;
        float faceTextHeight = 15;
    };

    struct Field {
        sequence::Rect bounds;
        std::string label;
        std::variant<std::string, Choices> initial;
        std::string accessibilityLabel{};
        bool centreUnfocusedText = false;
        bool readOnly = false;
        std::size_t characterLimit = 0;
        bool showEndWhenClipped = false;
    };
    using Value = std::vector<std::variant<std::string, int>>;
    using Finish = std::function<void(std::optional<Value>)>;

    TextChoiceContent(Form, std::vector<Field>, Finish);
    ~TextChoiceContent();
    int width() const;
    int height() const;
    bool attach(void* parent);
    void detach();
    bool snapshot(const char* path) const;
    bool snapshotChoices(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

using AppKitTextChoiceSheet = AppKitContentSheet<TextChoiceContent, TextChoiceContent::Value>;

}
