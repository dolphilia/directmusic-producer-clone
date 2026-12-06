#pragma once

#include "NativePropertyRows.h"

#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeStyleSeedProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        NativePropertyRows::Labels page;
        std::string enable, generate, edit;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        bool hasTrack = false, seedEnabled = false, editable = false;
    };
    struct Actions {
        std::function<void(bool)> toggle;
        std::function<void()> generate;
        std::function<void(void* owner)> edit;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativeStyleSeedProperties(Labels, Actions);
    ~NativeStyleSeedProperties() override;
    void update(State);
    void focusToggle();
    void focusEdit();
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
