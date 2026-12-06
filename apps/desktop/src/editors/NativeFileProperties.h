#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class NativeFileProperties final : public AppKitPropertiesContent {
public:
    struct FileDetails {
        std::string title, path, tooltip;
        std::array<std::string, 4> captions;
        std::array<std::string, 3> metadata;
        bool operator==(const FileDetails&) const = default;
    };

    struct State {
        std::string title;
        std::array<std::string, 3> tabs;
        std::string name, source, aliasLabel, alias;
        std::string membership, keepLabel, cacheNote;
        std::array<std::optional<FileDetails>, 2> files;
        bool keep = false;
        bool operator==(const State&) const = default;
    };

    NativeFileProperties(State, int selectedPage, std::function<void(bool)> keepChanged = {});
    ~NativeFileProperties() override;

    const std::string& title() const;
    bool matches(const State&) const;
    int selectedPage() const;
    void selectPage(int);
    void* attach(void* windowContent) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace desktop
