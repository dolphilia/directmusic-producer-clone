#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <optional>
#include <string>

namespace desktop {

class PropertyNumberInput {
public:
    enum class Selection { system, light, blue };
    enum class Host { nextToPeer, parent };

    struct Actions {
        std::function<void(std::string, int)> submit;
        std::function<void()> cancel;
        std::function<void(bool)> tab;
        std::function<void()> focusChanged;
        std::function<void(std::string)> change;
        std::function<void(std::string)> blur;
        std::function<void()> returnPressed;
        bool submitOnTab = true;
        bool spinsWithArrowKeys = true;
        bool handlesTabKey = false;
    };

    PropertyNumberInput(std::string title, int maximumLength, Actions actions,
                        std::string allowedCharacters = "0123456789", float fontSize = 10.0f,
                        sequence::Point textOffset = {}, Selection selection = Selection::system,
                        bool drawsDisabledText = true);
    ~PropertyNumberInput();
    PropertyNumberInput(const PropertyNumberInput&) = delete;
    PropertyNumberInput& operator=(const PropertyNumberInput&) = delete;

    void attach(void* parent, sequence::Rect frame, std::optional<sequence::Rect> clip = std::nullopt,
                Host placement = Host::nextToPeer);
    void detach();
    bool attached() const;
    bool focused() const;
    std::string text() const;
    void setTitle(const std::string& title);
    void setTooltip(const std::string& tooltip);
    void setCentered();
    void setTextColour(std::uint32_t argb);
    void setDrawsUnfocusedText(bool draws);
    void update(const std::string& committed, bool enabled, bool preserveFocus);
    void commit();
    void focus();
    void selectAll();
    void spin(int delta);

private:
    void* field;
    void* eventMonitor;
    void* clipView = nullptr;
};

}
