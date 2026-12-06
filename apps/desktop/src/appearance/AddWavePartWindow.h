#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <set>
#include <string>

namespace desktop {

class AddWavePartWindow {
public:
    AddWavePartWindow(std::set<std::uint32_t> occupied, std::function<std::string(std::uint32_t)> channelName,
                     std::function<void(std::uint32_t)> create);
    ~AddWavePartWindow();

    bool show(void* owner, std::function<void()> closed);
    bool active() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
