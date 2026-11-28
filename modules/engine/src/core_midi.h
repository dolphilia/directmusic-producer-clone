#pragma once

#include <producer/engine/midi_devices.h>
#include <CoreMIDI/CoreMIDI.h>
#include <functional>

namespace producer::engine {
struct CoreMidiEndpoint {
    MIDIEndpointRef handle;
    MidiDevice device;
};

std::vector<CoreMidiEndpoint> coreMidiEndpoints(bool output);
double coreMidiHostSeconds(MIDITimeStamp time) noexcept;

class CoreMidiInput {
public:
    using Receive = std::function<void(const std::uint8_t*, int, double)>;
    static std::unique_ptr<CoreMidiInput> open(MIDIEndpointRef, Receive);
    ~CoreMidiInput();
    void start();
    MIDIEndpointRef endpoint() const noexcept { return source; }

private:
    struct Receiver;
    CoreMidiInput(MIDIEndpointRef, Receive);
    MIDIEndpointRef source;
    MIDIPortRef port = 0;
    std::shared_ptr<Receiver> receiver;
};

class CoreMidiOutput {
public:
    static std::unique_ptr<CoreMidiOutput> open(MIDIEndpointRef);
    ~CoreMidiOutput();
    bool send(std::uint8_t status, std::uint8_t data1, std::uint8_t data2);
    MIDIEndpointRef endpoint() const noexcept { return destination; }

private:
    explicit CoreMidiOutput(MIDIEndpointRef endpoint) : destination(endpoint) {}
    MIDIEndpointRef destination;
    MIDIPortRef port = 0;
};
}
