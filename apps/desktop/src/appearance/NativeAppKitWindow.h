#pragma once

#include "KeyStroke.h"
#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string_view>

namespace desktop {

class NativeAppKitWindow final {
public:
    enum class Style { standard, borderless, palette };
    enum class KeyAction { contextHelp, editMenu, nextDocument };
    using KeyStroke = desktop::KeyStroke;
    struct Backdrop {
        std::uint32_t colour;
        const char* failureVariable;
        const char* surfaceName;
    };

    struct Options {
        sequence::Rect bounds;
        sequence::Point minimum, maximum;
        Style style;
        bool auxiliary, resizable, shadow;
        std::optional<Backdrop> backdrop;
        bool layoutUnderlay = false;
        void* managedParentView = nullptr;
    };

    struct Status {
        sequence::Rect frame;
        bool fullScreen, minimised, key;
    };

    NativeAppKitWindow(Options, std::function<void()> requestClose,
                       std::function<void()> geometryChanged, std::function<void()> presentationChanged);
    ~NativeAppKitWindow();

    void* contentView() const;
    enum class FocusActivation { preserveKeyWindow, activateWindow };
    using FocusReturn = std::function<bool(FocusActivation)>;
    FocusReturn captureFocus() const;
    void* layoutAnchor() const;
    void* layoutUnderlay() const;
    void setResponderChangedCallback(std::function<void(void*)>);
    void setUnhandledKeyCallback(std::function<bool(KeyStroke)>);
    void setTitle(std::string_view);
    void setShown(bool);
    void attachToOwner(void* ownerView);
    void placeContentMoveCorner();
    void focus();
    void activate(void* responder);
    void prepareToClose();
    bool isVisible() const;
    bool isFullScreen() const;
    void toggleFullScreen();
    sequence::Rect contentBounds() const;
    sequence::Rect normalContentBounds() const;
    void setContentBounds(sequence::Rect);
    void setContentLimits(sequence::Point minimum, sequence::Point maximum);
    void setKeyWindowChangedCallback(std::function<void(bool)>);
    void setKeyAction(std::function<bool(KeyAction)>);

    static std::optional<KeyAction> actionForKey(KeyStroke);
    static std::optional<Status> status(void* contentView);
    static sequence::Rect visibleScreenBounds(void* view);
    static sequence::Rect visibleScreenBoundsAt(sequence::Point);
    static sequence::Rect visibleScreenBoundsFor(sequence::Rect);
    static sequence::Rect centredContentBounds(void* anchor, sequence::Point size);
    static sequence::Point pointerScreenPosition();
    static sequence::Point viewPointFromScreen(void* view, sequence::Point screen);
    static sequence::Rect viewBoundsOnScreen(void* view, sequence::Rect bounds);
    static sequence::Rect viewBoundsFromTopLeft(void* view, sequence::Rect bounds);
    static bool viewIsShowing(void* view);
    static bool viewBlockedByModal(void* view);
    static bool viewHasKeyboardFocus(void* view);
    static void connectKeyViews(std::span<void* const> views);
    static void focusSiblingView(void* view, bool backwards);
    static bool screenPointHitsView(void* view, sequence::Point screen);
    static bool hasKeyWindow(void* contentView);
    static std::optional<sequence::Rect> markedTextBounds(void* contentView);
    static bool toggleFullScreen(void* contentView);
    static void playAlertSound();
    static bool snapshot(void* contentView, const char* path);
    // The caller owns the image. The rectangle is in the supplied view's coordinates.
    static CGImageRef copyContentRegion(void* contentView, sequence::Rect);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace desktop
