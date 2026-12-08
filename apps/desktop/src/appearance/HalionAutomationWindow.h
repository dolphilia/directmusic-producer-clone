#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

struct HalionAutomationParameter {
    std::string name, id, unit, value;
};

struct HalionAutomationInput {
    std::uint32_t channel;
    std::uint8_t controller;
    std::string parameter;
    bool usedInProject = false;
};

class HalionAutomationWindow {
public:
    struct SequencePart {
        std::uint32_t channel;
        std::string name;
    };
    using Apply = std::function<std::string(const HalionAutomationParameter&, std::uint32_t, std::uint8_t, bool)>;
    using AddParameterLane = std::function<std::string(const HalionAutomationParameter&, std::uint32_t)>;
    HalionAutomationWindow();
    ~HalionAutomationWindow();
    bool show(void* owner, std::vector<HalionAutomationParameter>, std::vector<std::uint32_t>,
        std::vector<HalionAutomationInput>, std::optional<SequencePart>, Apply, AddParameterLane, std::function<void()> editText);
    bool active() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
