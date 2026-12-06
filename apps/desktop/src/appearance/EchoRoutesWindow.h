#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

std::string echoPChannelRange(unsigned port);

class EchoRoutesWindow {
public:
    struct Device {
        std::string id;
        std::string name;
    };

    struct Route {
        std::optional<std::string> inputId;
        std::optional<unsigned> port;
    };

    using Routes = std::vector<Route>;
    using Translate = std::function<std::string(const char*)>;
    using Dismiss = std::function<void(std::optional<Routes>)>;

    EchoRoutesWindow(Routes, std::vector<Device>, unsigned inheritedPort, bool canFollowInput, const Translate&);
    ~EchoRoutesWindow();
    bool show(void* owner, Dismiss);
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
