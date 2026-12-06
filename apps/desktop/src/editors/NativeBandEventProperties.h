#pragma once

#include "../appearance/AppKitPropertiesContent.h"
#include "NativeTimedPositionControls.h"

#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeBandEventProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        std::string tab, name, caption;
        NativeTimedPositionControls::Values position;
        float tabWidth = 58;
    };
    struct State {
        std::string name;
        NativeTimedPositionControls::Values position;
        bool available = false;
    };
    struct Actions {
        std::function<void(const std::string&)> rename;
        std::function<void(std::size_t, const std::string&, int)> editPosition;
    };

    NativeBandEventProperties(Labels, Actions);
    ~NativeBandEventProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
