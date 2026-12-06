#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeEchoCurveProperties final : public AppKitPropertiesContent {
public:
    static constexpr std::size_t timeFields = 12, fieldCount = 14;

    struct Labels {
        std::string tab, shape, shapeCaption, increase, decrease;
        std::array<std::string, 4> musicColumns, clockColumns;
        std::array<std::string, 3> times;
        std::array<std::string, 2> values, valueCaptions, flips, startModes;
        std::array<std::string, 5> shapes;
    };
    struct State {
        std::array<std::string, fieldCount> text;
        std::array<bool, fieldCount> editable{};
        std::string shape, notice;
        int selectedShape = 0;
        bool canChooseShape = false, clockTime = false, mixedStart = false;
        std::array<bool, 2> canFlip{}, canChangeMode{}, modes{};
    };
    struct Actions {
        std::function<void(std::size_t, const std::string&, int)> edit;
        std::function<void()> cancel;
        std::function<void(int)> chooseShape;
        std::function<void(std::size_t, bool)> changeMode;
        std::function<void(bool horizontal)> flip;
    };

    NativeEchoCurveProperties(Labels, Actions);
    ~NativeEchoCurveProperties() override;
    void update(State, bool reset);
    void focusFirst();
    bool snapshotChoices(const char*) const;
    bool snapshotFrame(const char*) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
