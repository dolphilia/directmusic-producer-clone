#pragma once

#include <functional>
#include <memory>
#include <optional>

namespace desktop {

class PatternLengthDialog {
public:
    using Finish = std::function<void(std::optional<unsigned>)>;

    explicit PatternLengthDialog(unsigned measures);
    ~PatternLengthDialog();

    bool show(void* owner, Finish finished);
    static bool snapshotCurrent(const char* path);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
