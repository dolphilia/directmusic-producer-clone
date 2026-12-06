#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class AppKitFilePanel {
public:
    enum class Mode { open, save };

    struct Options {
        std::string title;
        std::filesystem::path initialPath;
        std::vector<std::string> extensions;
        std::string invalidExtensionMessage;
        bool allowMultiple = false;
        std::string accessoryLabel{};
    };

    using Completion = std::function<void(std::vector<std::filesystem::path>)>;

    AppKitFilePanel(Mode mode, const Options& options, Completion completed);
    ~AppKitFilePanel();

    AppKitFilePanel(const AppKitFilePanel&) = delete;
    AppKitFilePanel& operator=(const AppKitFilePanel&) = delete;

private:
    struct State;
    std::shared_ptr<State> state_;
};

} // namespace desktop
