#include "ApplicationWarningWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicWarningPaint.h"
#include "../sequence/SequenceView.h"

#include <utility>

namespace desktop {

struct ApplicationWarningWindow::Impl {
    Impl(std::string title, std::string message, Layout layout)
        : title(std::move(title)), message(std::move(message)), layout(layout),
          bounds{0, 0, static_cast<float>(layout.width), static_cast<float>(layout.height)},
          button{bounds.width - 91, bounds.height - 33, 75, 23},
          artwork(sequence::bundledControlSvg(layout.artwork)),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = layout.unavailableMessage, .failureVariable = layout.failureVariable,
               .surfaceName = layout.surfaceName, .stackBelowSubviews = true}) {
        addClassicDialogLabel(root, layout.message, this->message.c_str());
        ok.title = @"OK";
        ok.frame = NSMakeRect(button.x, button.y, button.width, button.height);
        ok.buttonType = NSButtonTypeMomentaryPushIn;
        ok.focusRingType = NSFocusRingTypeNone;
        ok.target = ok;
        ok.action = @selector(invoke:);
        ok->activate = [this] { window.finish(0); };
        ok->redraw = [this] { surface.invalidate(button); };
        [root addSubview:ok];
        [ok release];
    }

    ~Impl() { window.close(); [root release]; }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
            if (event.window != root.window) return event;
            switch (event.keyCode) {
                case 36: case 49: case 53: case 76:
                    window.finish(0);
                    return nil;
                default: return event;
            }
        }];
        [root.window makeFirstResponder:ok];
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        surface.detach();
        [root removeFromSuperview];
    }

    void paint(sequence::Painter& painter) const {
        paintApplicationWarning(painter, {bounds, layout.message, layout.icon, layout.background, message,
            {button, {"OK", 11, true, false, ok->pressed != NO, true, root.window.firstResponder == ok}},
            layout.footerHeight, layout.footerColour}, artwork);
    }

    const std::string title, message;
    const Layout layout;
    const sequence::Rect bounds, button;
    const std::string artwork;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicExactButton* ok = [ProducerClassicExactButton new];
    sequence::View surface;
    AppKitModalWindow window;
    id monitor = nil;
};

ApplicationWarningWindow::ApplicationWarningWindow(std::string title, std::string message, Layout layout)
    : impl_(std::make_unique<Impl>(std::move(title), std::move(message), layout)) {}
ApplicationWarningWindow::~ApplicationWarningWindow() = default;

bool ApplicationWarningWindow::show(void* owner, sequence::Rect screenContentBounds, std::function<void()> closed) {
    auto* content = impl_.get();
    return content->window.show(owner, content->title.c_str(), content->layout.width, content->layout.height,
        [content](void* view) { return content->attach(static_cast<NSView*>(view)); },
        [content] { content->detach(); }, [closed = std::move(closed)](int) { if (closed) closed(); },
        AppKitModalCaption::system, screenContentBounds);
}

bool ApplicationWarningWindow::active() const { return impl_->window.active(); }
bool ApplicationWarningWindow::snapshot(const char* path) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path);
}

}
