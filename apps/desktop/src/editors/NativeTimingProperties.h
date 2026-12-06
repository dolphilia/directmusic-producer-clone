#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class NativeTimingProperties final : public AppKitPropertiesContent {
public:
    enum class Kind { tempo, meter };
    struct Labels {
        Kind kind;
        std::string tab, scrollbar, tempoCaption, meterCaption, meterAction, none;
        int tabWidth;
        std::array<std::string, 4> fields;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        struct Meter { int beats, denominator, grids; };
        std::array<std::string, 4> values;
        std::optional<Meter> meter;
        bool enabled = false;
    };
    struct Actions {
        std::function<void(std::size_t, const std::string&, int delta)> edit;
        std::function<void(void* owner)> openMeter;
    };

    NativeTimingProperties(Labels, Actions);
    ~NativeTimingProperties() override;
    void update(State, bool reset);
    void focusMeter();
    void* attach(void*) override;
    void detach() override;
    void didActivate() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
