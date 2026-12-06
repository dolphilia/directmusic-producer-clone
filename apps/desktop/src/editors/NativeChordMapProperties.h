#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeChordMapProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        std::string tab, name, nameField, mode;
        std::array<std::string, 2> modeChoices;
    };
    struct Actions {
        std::function<void(const std::string&)> rename;
        std::function<void(bool)> changeMode;
    };
    struct State {
        std::string name;
        bool variable = false;
    };

    NativeChordMapProperties(Labels, Actions);
    ~NativeChordMapProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
