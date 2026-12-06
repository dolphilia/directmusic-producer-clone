#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeMarkerProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        std::string tab;
        std::array<std::string, 5> fields, captions;
    };

    struct State {
        std::array<std::string, 5> fields;
        bool editable = false;
    };

    using Change = std::function<void(std::size_t, const std::string&)>;
    NativeMarkerProperties(Labels, Change);
    ~NativeMarkerProperties() override;

    void update(State, bool resetInput);
    void* attach(void* windowContent) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
