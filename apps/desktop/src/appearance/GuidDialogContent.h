#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class GuidDialogContent {
public:
    static constexpr int width() { return 350; }
    static constexpr int height() { return 154; }
    static constexpr const char* title = "Edit GUID";

    using Value = std::array<std::uint8_t, 16>;
    struct Candidate {
        Value value;
        std::string caption;
    };
    using Generate = std::function<Candidate()>;
    using Finish = std::function<void(std::optional<Value>)>;

    GuidDialogContent(std::string current, Generate, Finish);
    ~GuidDialogContent();
    bool attach(void* parent);
    void detach();
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

}
