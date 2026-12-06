#pragma once

#include <filedialogbridge/filedialogbridge.h>

#include <filesystem>
#include <functional>
#include <memory>
#include <span>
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

    struct Selection {
        std::vector<std::filesystem::path> paths;
        bool replacesExistingFile = false;
    };

    using Completion = std::function<void(Selection)>;

    AppKitFilePanel(Mode mode, const Options& options, Completion completed);
    ~AppKitFilePanel();

    AppKitFilePanel(const AppKitFilePanel&) = delete;
    AppKitFilePanel& operator=(const AppKitFilePanel&) = delete;

private:
    struct State;
    std::shared_ptr<State> state_;
};

class AppKitOpenFileSheet {
public:
    using Completion = std::function<void(filedialogbridge_status, filedialogbridge_error, std::filesystem::path)>;

    AppKitOpenFileSheet(void* parentView, const std::string& title,
                       std::span<const char* const> extensions, Completion completed);
    ~AppKitOpenFileSheet();

    filedialogbridge_error startError() const;

private:
    struct State;
    std::unique_ptr<State> state_;
};

} // namespace desktop
