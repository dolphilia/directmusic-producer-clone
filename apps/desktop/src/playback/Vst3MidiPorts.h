#pragma once

namespace juce { class MidiBuffer; }

namespace desktop {
// The VST3 adapter reads this only while processing the matching buffer.
struct Vst3PortBInput {
    const juce::MidiBuffer* portA = nullptr;
    const juce::MidiBuffer* portB = nullptr;
};
inline thread_local Vst3PortBInput vst3PortBInput;

// After state restoration, query the controller while locating HALion's loader.
inline thread_local bool readCurrentVst3ParameterTitles = false;
}
