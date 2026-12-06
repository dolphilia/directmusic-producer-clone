#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>

namespace desktop {

void paintDockedToolbarBevel(sequence::Painter&, sequence::Rect area);

class NativeToolbarDockFrame {
public:
    struct Actions {
        std::function<void(sequence::Point screen, sequence::Point grip)> drag, drop;
        std::function<void()> ended;
    };

    explicit NativeToolbarDockFrame(Actions);
    ~NativeToolbarDockFrame();
    void attach(void* parent, sequence::Rect frame);
    void detach();
    bool dragging() const;
    bool displayed() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
