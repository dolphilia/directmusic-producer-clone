#pragma once

#include <functional>
#include <memory>

namespace desktop {

class AlternateTempoWindow {
public:
    AlternateTempoWindow(double percent, int minimum, int maximum, std::function<bool(double)> apply);
    ~AlternateTempoWindow();
    bool show(void* ownerView, std::function<void()> closed);
    bool active() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
