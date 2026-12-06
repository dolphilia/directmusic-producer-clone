#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeSwitchPointProperties final : public AppKitPropertiesContent {
public:
    static constexpr std::size_t variationOffset = 4;
    struct Labels {
        std::string tab, scrollbar, group, description, chordChange;
        std::array<std::string, variationOffset> controls;
        int tabWidth;
        bool operator==(const Labels&) const = default;
    };
    struct Check { bool enabled = false, checked = false, mixed = false; };
    using State = std::array<Check, variationOffset + 32>;
    using Edit = std::function<void(std::size_t check, bool enabled)>;

    NativeSwitchPointProperties(Labels, Edit);
    ~NativeSwitchPointProperties() override;
    void update(const State&, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
