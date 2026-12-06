#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <producer/engine/audio_player.h>
#include "MetronomeOptionsWindow.h"
#include "PerformanceOptionsWindow.h"
#include "TransitionOptionsWindow.h"

namespace desktop {

struct TempoModifierOptions {
    double factor=1;
    bool enabled=true;
};

MetronomeOptions loadMetronomeOptions(const juce::PropertiesFile&);
void saveMetronomeOptions(juce::PropertiesFile&,const MetronomeOptions&);
TempoModifierOptions loadTempoModifierOptions(const juce::PropertiesFile&);
void saveTempoModifierOptions(juce::PropertiesFile&,const TempoModifierOptions&);
PerformanceOptions loadPerformanceOptions(const juce::PropertiesFile&);
void savePerformanceOptions(juce::PropertiesFile&,const PerformanceOptions&);

using MetronomeOptionsDialog = MetronomeOptionsWindow;
using PerformanceOptionsDialog = PerformanceOptionsWindow;
using TransitionOptionsDialog = TransitionOptionsWindow;
std::unique_ptr<MetronomeOptionsDialog> metronomeOptionsDialog(
    void* ownerView,
    const MetronomeOptions&,
    std::function<void(const MetronomeOptions&)> apply);
std::unique_ptr<PerformanceOptionsDialog> performanceOptionsDialog(
    void* ownerView,
    const PerformanceOptions&,
    std::vector<producer::engine::MidiDevice> inputs,std::vector<producer::engine::MidiDevice> outputs,
    std::vector<producer::engine::MidiDevice> audioOutputs,const producer::engine::AudioStats&,const juce::String& audioPath,bool canChangeAudio,
    std::function<void(const PerformanceOptions&)> apply,std::function<void(const std::string&)> failure);
std::unique_ptr<TransitionOptionsDialog> transitionOptionsDialog(
    void* ownerView,
    const TransitionOptions&,
    const juce::StringArray& bridges,int bridgeId,std::function<void(TransitionOptions,int)> apply);

}
