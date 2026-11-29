#pragma once

#include <producer/music/harmony.h>
#include <juce_gui_basics/juce_gui_basics.h>

class HarmonyKeyboard final:public juce::Component {
public:
    HarmonyKeyboard(const juce::String& title,int octaves,
                    juce::Colour selectedColour=juce::Colour(0xffbd3535));
    ~HarmonyKeyboard() override;
    void showChord(const producer::music::SubChord&,bool enabled,bool flats);
    void showScale(producer::music::ChordKey,std::uint64_t chord,bool enabled,bool flats);
    static juce::String pitchName(unsigned note,bool flats);
    std::function<void(unsigned)> toggle;

    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    void focusGained(FocusChangeType) override;
    void focusLost(FocusChangeType) override;
private:
    class Key;
    std::vector<std::unique_ptr<Key>> keys_;
    int octaves_;
    juce::Colour selectedColour_;
    unsigned caret_=0;
    void show(std::uint64_t tones,std::uint64_t missing,int root,bool enabled,bool flats);
    void activate(unsigned);
};

class InversionKeyboard final:public juce::Label {
public:
    void show(std::uint64_t tones,unsigned first,unsigned last,bool flats);
    static unsigned firstWhiteKey(unsigned note);
    static unsigned lastWhiteKey(unsigned note);
private:
    void paint(juce::Graphics&) override;
    void paintKeys(juce::Graphics&) const;
    std::uint64_t tones_=0;
    unsigned first_=0,last_=23;
};
