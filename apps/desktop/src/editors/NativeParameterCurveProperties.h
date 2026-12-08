#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeParameterCurveProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        std::array<std::string, 4> tabs;
        std::array<std::string, 7> fields;
        std::array<std::string, 3> referenceFields;
        std::array<std::string, 5> shapes;
        std::array<std::string, 3> modes;
        std::array<std::string, 2> flips;
        std::string scrollbar;
    };
    struct State {
        std::array<std::string, 5> text;
        std::array<bool, 5> editable{};
        std::array<std::string, 2> choices;
        std::array<int, 2> selected{};
        std::array<bool, 2> canFlip{};
        bool musicalTime = true;
        bool choicesEditable = true;
        bool modeEditable = true;
        bool showFlip = false;
        std::string notice;
    };
    struct Actions {
        std::function<void(std::size_t, const std::string&)> edit;
        std::function<void(std::size_t, int)> choose;
        std::function<void(bool horizontal)> flip;
        std::function<void(std::size_t)> openTab;
    };

    NativeParameterCurveProperties(Labels, Actions);
    ~NativeParameterCurveProperties() override;
    void update(State, bool reset);
    bool snapshotChoices(const char*) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
