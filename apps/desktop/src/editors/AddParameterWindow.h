#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

class AddParameterWindow {
public:
    struct Object {
        std::string name, channels;
        std::vector<std::string> parameters;
        bool canAdd = false;
    };
    struct Stage {
        std::string name;
        std::vector<Object> tools, effects;
    };
    struct Choice {
        std::size_t stage, object, parameter;
        bool tools;
    };
    using Finish = std::function<void(std::optional<Choice>)>;

    AddParameterWindow(std::array<Stage, 3> stages, bool startWithTools);
    ~AddParameterWindow();

    bool show(void* owner, Finish finished);
    bool active() const;
    bool usesTools() const;
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
