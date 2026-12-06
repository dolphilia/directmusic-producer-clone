#pragma once

#include "NativePropertyRows.h"

#include <cstdint>

namespace desktop {

class NativePatternVariationProperties final : public AppKitPropertiesContent {
public:
    using Labels = NativePropertyRows::Labels;
    struct State {
        std::optional<std::uint32_t> mask;
        std::string noteDescription;
    };
    struct Actions {
        std::function<void(std::uint32_t)> edit;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativePatternVariationProperties(Labels, Actions);
    ~NativePatternVariationProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
