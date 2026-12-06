#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeSignpostProperties final : public AppKitPropertiesContent {
public:
    struct Group { std::uint32_t mask; std::string name; };
    struct Settings {
        std::string caption, cadence, empty;
        std::vector<Group> groups;
    };
    struct State {
        std::uint32_t group = 0;
        bool cadence = false, enabled = false, groupEditable = false;
    };

    NativeSignpostProperties(Settings, std::function<void(std::uint32_t)>, std::function<void(bool)>);
    ~NativeSignpostProperties() override;
    void update(State);
    bool snapshotChoices(const char* path) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
