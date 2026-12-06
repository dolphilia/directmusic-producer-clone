#pragma once

#include <functional>
#include <memory>
#include <optional>

namespace desktop {

class TimeSignatureDialog {
public:
    struct Meter { unsigned beats, denominator, grids; };
    using Finish = std::function<void(std::optional<Meter>)>;

    TimeSignatureDialog(Meter meter, bool pattern);
    ~TimeSignatureDialog();

    bool show(void* owner, Finish finished);
    static bool snapshotCurrent(const char* path);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
