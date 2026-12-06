#pragma once

#include <producer/music/harmony.h>

#include "NativeHarmonyKeyboard.h"
#include <juce_core/juce_core.h>

class HarmonyKeyboard final
{
public:
    HarmonyKeyboard(const juce::String& title, int octaves, std::uint32_t selectedColour = 0xffbd3535);
    ~HarmonyKeyboard();
    void setVisible(bool visible);
    bool isVisible() const { return visible_; }
    bool isEnabled() const { return enabled_; }
    void place(void* host, desktop::sequence::Rect bounds);
    void* independentInputView() const;
    void showChord(const producer::music::SubChord&,bool enabled,bool flats);
    void showScale(producer::music::ChordKey,std::uint64_t chord,bool enabled,bool flats);
    static juce::String pitchName(unsigned note,bool flats);
    std::function<void(unsigned)> toggle;
private:
    void show(std::uint64_t tones,std::uint64_t missing,int root,bool enabled,bool flats);
    desktop::NativeHarmonyKeyboard native_;
    bool visible_ = false, enabled_ = false;
};
