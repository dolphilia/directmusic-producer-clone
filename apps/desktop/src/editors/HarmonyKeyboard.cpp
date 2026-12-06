#include "HarmonyKeyboard.h"
#include "HarmonyKeyboardPaint.h"

namespace music = producer::music;

juce::String HarmonyKeyboard::pitchName(unsigned note,bool flats) {
    const auto name=desktop::harmonyPitchName(note,flats);
    return juce::String::fromUTF8(name.data(),static_cast<int>(name.size()));
}
void HarmonyKeyboard::showChord(const music::SubChord& sub,bool enabled,bool flats) {
    const auto tones=music::chordTones(sub);
    show(tones.value_or(0),0,sub.root,enabled&&tones.has_value(),flats);
}
void HarmonyKeyboard::showScale(music::ChordKey key,std::uint64_t chord,bool enabled,bool flats) {
    const auto scale=music::scalePitchClasses(key);
    const auto pitchClasses=(chord|(chord>>12)|(chord>>24)|(chord>>36))&0xfff;
    show(scale.value_or(0),scale?(pitchClasses&~*scale):0,key.root%12,enabled&&scale.has_value(),flats);
}

HarmonyKeyboard::HarmonyKeyboard(const juce::String& title, int octaves, std::uint32_t selectedColour)
    : native_(title.toStdString(), octaves, TRANS("On").toStdString(), TRANS("Off").toStdString(),
              [this](unsigned note) { if (toggle) toggle(note); }, selectedColour) {}

HarmonyKeyboard::~HarmonyKeyboard() = default;

void HarmonyKeyboard::setVisible(bool visible) {
    visible_ = visible;
    if (!visible_) native_.detach();
}

void HarmonyKeyboard::place(void* host, desktop::sequence::Rect bounds) {
    if (visible_ && host && !bounds.empty()) native_.attach(host, bounds);
    else native_.detach();
}

void* HarmonyKeyboard::independentInputView() const { return native_.nativeView(); }

void HarmonyKeyboard::show(std::uint64_t tones, std::uint64_t missing, int root, bool enabled, bool flats) {
    enabled_ = enabled;
    native_.update({tones, missing, root, enabled, flats});
}
