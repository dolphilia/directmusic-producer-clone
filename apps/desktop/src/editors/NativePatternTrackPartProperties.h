#pragma once

#include "NativeWavePropertyTabs.h"
#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativePatternTrackPartProperties final : public AppKitPropertiesContent {
public:
    enum Number : std::size_t { channel, inversionLow, inversionHigh, numberCount };
    enum Text : std::size_t { name, channelName, textCount };
    enum Choice : std::size_t { lock, order, playMode, chordLevel, choiceCount };
    enum Button : std::size_t { length, details, unselectedColour, selectedColour, buttonCount };

    struct Labels {
        NativeWavePropertyTabs tabs;
        std::array<std::string, numberCount> numbers;
        std::array<std::string, textCount> names;
        std::array<std::string, choiceCount> groups;
        std::array<std::string, 6> captions;
        std::array<std::string, buttonCount> buttons;
        std::string automatic;
        bool operator==(const Labels&) const = default;
    };
    struct Option {
        int id;
        std::string name;
        bool operator==(const Option&) const = default;
    };
    struct Selection {
        int selected = 0;
        std::string title, caption;
        std::vector<Option> options;
        bool operator==(const Selection&) const = default;
    };
    struct State {
        std::array<std::string, numberCount> numbers;
        std::array<std::string, textCount> names;
        std::array<Selection, choiceCount> selections;
        std::string meter, length, lengthTooltip, notice;
        bool available = false, numericChannel = false, renameChannel = false, automatic = false;
    };
    struct Actions {
        std::function<void(Number, const std::string&, int)> editNumber;
        std::function<void(Text, const std::string&)> editText;
        std::function<void(Choice, int)> choose;
        std::function<void(Button, void* ownerView)> open;
        std::function<void(bool)> setAutomatic;
        std::function<void(std::size_t, bool)> openTab;
    };

    NativePatternTrackPartProperties(Labels, Actions);
    ~NativePatternTrackPartProperties() override;
    void update(State, bool reset);
    void focusFirst();
    void focusButton(Button);
    bool snapshotChoices(const char*) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
