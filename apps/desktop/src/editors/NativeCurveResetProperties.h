#pragma once

#include "NativePropertyRows.h"

namespace desktop {

class NativeCurveResetProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        NativePropertyRows::Labels page;
        std::string enable, value, duration;
        std::array<std::string, 4> columns;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, 5> values;
        std::string explanation;
        bool editable = false, resetEnabled = false;
    };
    struct Actions {
        std::function<void(bool)> enable;
        std::function<void(std::size_t, const std::string&, int delta)> edit;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativeCurveResetProperties(Labels, Actions);
    ~NativeCurveResetProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
