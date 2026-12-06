#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>

namespace desktop {

class AppKitPaneControl final {
public:
    enum class Kind { grip, divider, editorDivider };

    struct Actions {
        std::function<void(sequence::Point)> begin, move, end;
        std::function<bool()> cancel;
        std::function<void(int)> resize;
        std::function<void(bool)> highlight{};
    };

    AppKitPaneControl(Kind, Actions, const char* accessibilityLabel = "Project Tree width");
    ~AppKitPaneControl();

    void attach(void* anchor, sequence::Rect bounds);
    void detach();
    void finishTracking();
    void setPaneWidth(int width, int minimum, int maximum, bool right);
    bool focused() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

using AppKitProjectTreeDockControl = AppKitPaneControl;

}
