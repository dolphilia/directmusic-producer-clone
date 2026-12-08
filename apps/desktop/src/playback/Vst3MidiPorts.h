#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace juce { class AudioProcessor; class MidiBuffer; }

namespace desktop {
struct Vst3NoteEvent {
    enum class Kind { on,off,volume,pan };
    int offset;
    std::int32_t id;
    std::uint8_t slot,pitch,velocity;
    Kind kind;
    double value=0;
    std::size_t order=0;
};

// The VST3 adapter reads this only while processing the matching buffer.
struct Vst3PortBInput {
    const juce::MidiBuffer* portA = nullptr;
    const juce::MidiBuffer* portB = nullptr;
    std::span<const Vst3NoteEvent> notes={};
};
inline thread_local Vst3PortBInput vst3PortBInput;
inline thread_local int vst3NoteEventCapacity=0;

struct Vst3ParameterPoint {
    std::uint32_t id;
    int offset;
    float value;
};
struct Vst3ParameterInput {
    const juce::MidiBuffer* buffer=nullptr;
    std::span<const Vst3ParameterPoint> points;
    bool* failed=nullptr;
};
inline thread_local Vst3ParameterInput vst3ParameterInput;

struct Vst3EditorEdit {
    enum class Phase { begin, value, end };
    std::uint32_t id;
    Phase phase;
    double value=0;
};

// IComponentHandler edit calls and the registration both live on the UI thread.
struct Vst3EditorEditListener {
    const juce::AudioProcessor* processor=nullptr;
    void* context=nullptr;
    void (*callback)(void*,Vst3EditorEdit) noexcept=nullptr;
};
inline thread_local Vst3EditorEditListener vst3EditorEditListener;
inline void reportVst3EditorEdit(const juce::AudioProcessor* processor,Vst3EditorEdit edit) noexcept {
    const auto listener=vst3EditorEditListener;
    if(listener.processor==processor&&listener.callback)listener.callback(listener.context,edit);
}

// After state restoration, query the controller while locating HALion's loader.
inline thread_local bool readCurrentVst3ParameterTitles = false;
}
