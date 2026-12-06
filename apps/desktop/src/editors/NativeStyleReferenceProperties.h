#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeStyleReferenceProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        std::string tab, measure, measureCaption;
        std::array<std::string, 2> spins;
    };
    struct State {
        std::string source, measure;
        std::vector<std::string> choices;
        int selected = 0;
        bool editable = false;
        std::array<bool, 2> canStep{};
    };
    struct Actions {
        std::function<void(std::size_t)> chooseSource;
        std::function<void(const std::string&)> editMeasure;
        std::function<void(int)> stepMeasure;
    };

    NativeStyleReferenceProperties(Labels, Actions);
    ~NativeStyleReferenceProperties() override;
    void update(State, bool reset);
    bool snapshotChoices(const char*) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
