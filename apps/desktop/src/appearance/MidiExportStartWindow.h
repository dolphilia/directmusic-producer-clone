#pragma once

#include <functional>
#include <memory>
#include <optional>

namespace desktop {

class MidiExportStartWindow {
public:
    explicit MidiExportStartWindow(bool leadIn);
    ~MidiExportStartWindow();
    bool show(void* ownerView, std::function<void(std::optional<bool>)> closed);
    bool active() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
