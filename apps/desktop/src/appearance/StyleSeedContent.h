#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class StyleSeedContent {
public:
    static constexpr auto title = "Edit Variation Seed";
    static constexpr int width() { return 328; }
    static constexpr int height() { return 104; }
    using Validate = std::function<std::optional<std::uint32_t>(const std::string&)>;
    using Finish = std::function<void(std::optional<std::uint32_t>)>;

    StyleSeedContent(std::string value, std::string caption, std::string cancelCaption, Validate, Finish);
    ~StyleSeedContent();
    bool attach(void* parent);
    void detach();
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

}
