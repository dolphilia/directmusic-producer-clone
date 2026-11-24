#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include <producer/engine/audio_player.h>

namespace desktop {

struct MetronomeOptions {
    producer::engine::MetronomeSound sound;
    unsigned bars=0;
    bool recordOnly=true,enabled=false;
};

struct TempoModifierOptions {
    double factor=1;
    bool enabled=true;
};

struct PerformanceOptions {
    enum class Synthesizer { builtIn=1, generalUser=5, custom=6 };
    producer::engine::MidiConfiguration midi;
    std::string audioDevice;
    int rate=0,buffer=0;
    int echoMode=1;
    unsigned voices=producer::engine::maximumSynthVoices;
    bool persistLatency=false;
    Synthesizer synthesizer=Synthesizer::generalUser;
    std::string soundFontPath;
};

struct TransitionOptions {
    enum class Boundary { immediate, grid, beat, barline, alignBeat, alignBarline, alignEnd, end, queue };
    static constexpr bool isAligned(Boundary value) noexcept {
        return value>=Boundary::alignBeat&&value<=Boundary::alignEnd;
    }
    Boundary boundary=Boundary::barline;
    producer::engine::ValidStart validStart=producer::engine::ValidStart::tick;
    producer::engine::LaunchInvalidation cut=producer::engine::LaunchInvalidation::cutAll;
    bool useDefault=true, marker=false, prepare=false;
};

MetronomeOptions loadMetronomeOptions(const juce::PropertiesFile&);
void saveMetronomeOptions(juce::PropertiesFile&,const MetronomeOptions&);
TempoModifierOptions loadTempoModifierOptions(const juce::PropertiesFile&);
void saveTempoModifierOptions(juce::PropertiesFile&,const TempoModifierOptions&);
PerformanceOptions loadPerformanceOptions(const juce::PropertiesFile&);
void savePerformanceOptions(juce::PropertiesFile&,const PerformanceOptions&);

std::unique_ptr<juce::DialogWindow> metronomeOptionsDialog(juce::Component&,const MetronomeOptions&,
    std::function<void(const MetronomeOptions&)> apply);
std::unique_ptr<juce::DialogWindow> alternateTempoDialog(juce::Component&,double percent,
    int minimum,int maximum,std::function<bool(double)> apply);
std::unique_ptr<juce::DialogWindow> performanceOptionsDialog(juce::Component&,const PerformanceOptions&,
    std::vector<producer::engine::MidiDevice> inputs,std::vector<producer::engine::MidiDevice> outputs,
    std::vector<producer::engine::MidiDevice> audioOutputs,const producer::engine::AudioStats&,const juce::String& audioPath,bool canChangeAudio,
    std::function<void(const PerformanceOptions&)> apply);
std::unique_ptr<juce::DialogWindow> transitionOptionsDialog(juce::Component&,const TransitionOptions&,
    const juce::StringArray& bridges,int bridgeId,std::function<void(TransitionOptions,int)> apply);
std::unique_ptr<juce::DialogWindow> midiExportStartDialog(juce::Component& owner,bool leadIn,
    std::function<void(std::optional<bool>)> dismissed);

}
