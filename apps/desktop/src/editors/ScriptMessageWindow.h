#pragma once

#include <functional>
#include <string>

#include "../sequence/SequenceRaster.h"
#include <memory>

class ScriptMessageWindow final {
public:
    explicit ScriptMessageWindow(void* ownerView);
    ~ScriptMessageWindow();

    void show();
    void append(std::string message, bool selectMessage = false);
    void clear();
    void closeButtonPressed();
    bool isVisible() const;
    bool isActiveWindow() const;
    desktop::sequence::Rect screenBounds() const;
    bool snapshot(const char* path) const;
    std::function<void()> closed;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
