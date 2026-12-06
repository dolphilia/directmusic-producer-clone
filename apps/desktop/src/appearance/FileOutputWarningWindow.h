#pragma once

#include <functional>
#include <memory>
#include <string>

namespace desktop {

class FileOutputWarningWindow {
public:
    FileOutputWarningWindow(std::string path, std::string detail);
    ~FileOutputWarningWindow();
    bool show(void* ownerView, std::function<void()> closed);
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
