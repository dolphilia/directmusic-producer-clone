#pragma once

#include "NativeAppKitWindow.h"
#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <optional>
#include <string_view>
#include <variant>

namespace desktop {

class AppKitEditorPointer final {
public:
    struct Event {
        sequence::Point local, screen;
        bool contextMenu, toggle, dragged;
        int clicks;
        bool option = false;
        bool shift = false;
        bool additive = false;
        bool rightButton = false;
        sequence::Point pressLocal{};
        bool command = false;
        bool control = false;
        float pressTravel = 0;
        double pressSeconds = 0;
    };

    enum class Cursor {
        arrow, openHand, closedHand, copy, horizontalResize, verticalResize, crosshair,
        move, resizeTopLeftBottomRight, resizeTopRightBottomLeft
    };

    struct CursorAsset {
        const char* name;
        int width,height,hotspotX,hotspotY;
    };
    using CursorShape = std::variant<Cursor, CursorAsset>;

    struct Actions {
        std::function<bool(Event)> press;
        std::function<void(Event)> drag, release;
        std::function<void()> cancel;
        std::function<bool(float x, float y, bool shift)> scroll;
        std::function<bool(sequence::Point)> hitTest{};
        std::function<bool(unsigned code, bool command)> key{};
        std::function<bool()> activate{};
        std::function<void()> focusChanged{};
        std::function<void()> appearanceChanged{};
        std::function<bool(unsigned code)> optionKey{};
        std::function<bool(sequence::Point)> horizontalResizeCursor{};
        std::function<bool(unsigned code)> shiftKey{};
        std::function<std::optional<CursorAsset>(sequence::Point)> cursorAsset{};
        std::function<bool(sequence::Point, float x, float y, bool shift)> scrollAt{};
        bool verticalResizeCursor = false;
        bool activatesOnRelease = false;
        std::function<void(Event)> buttonClick{};
        std::function<void(Event)> buttonContextMenu{};
        std::function<CursorShape(Event)> cursor{};
        bool captureMouseRelease = false;
        std::function<bool(NativeAppKitWindow::KeyStroke)> keyStroke{};
    };

    AppKitEditorPointer(const char* label, const char* help, Actions, bool takesKeyboardFocus = false);
    ~AppKitEditorPointer();
    void attach(void* host, sequence::Rect frame, sequence::Rect visible);
    void detach();
    void setAccessible(bool);
    void setButtonState(std::string_view title, bool selected, bool takesKeyboardFocus, std::string_view value = {});
    void configureButton(bool enabled, bool focusOnPress, std::string_view help, bool showsTooltip = false);
    void setTooltip(std::string_view);
    void* nativeView() const;
    bool focus() const;
    bool focused() const;
    bool hovered() const;
    bool pressed() const;
    bool tracking() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace desktop
