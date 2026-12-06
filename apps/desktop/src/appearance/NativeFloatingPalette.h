#pragma once

#include "NativeAppKitWindow.h"

#include <string>

namespace desktop {

class NativeFloatingPalette {
public:
    struct Actions {
        std::function<void()> close, dock, dragEnded;
        std::function<void(sequence::Point screen, int gripX, int centreOffset)> dragged, dropped;
        std::function<void(void* host, sequence::Rect bounds)> placeContent;
        bool fullContent = false;
        bool useWindowHost = false;
    };

    NativeFloatingPalette(NativeAppKitWindow::Options, void* owner, std::string title, Actions);
    ~NativeFloatingPalette();

    sequence::Rect bounds() const;
    void setBounds(sequence::Rect);
    bool visible() const;
    bool active() const;
    bool dragging() const;
    void show(bool);
    void refreshContent();
    void activate();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
