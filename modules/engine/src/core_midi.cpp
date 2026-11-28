#include "core_midi.h"

#include <CoreAudio/HostTime.h>
#include <mutex>

namespace producer::engine {
namespace {
MIDIClientRef clientForProcess() {
    // Keep one client across project, player and device changes.
    static MIDIClientRef client = 0;
    if (!client) MIDIClientCreate(CFSTR("Producer C Prototype"), nullptr, nullptr, &client);
    return client;
}

bool offline(MIDIObjectRef object) {
    SInt32 offline = 0;
    return MIDIObjectGetIntegerProperty(object, kMIDIPropertyOffline, &offline) == noErr && offline;
}

std::string endpointName(MIDIEndpointRef endpoint) {
    CFStringRef value = nullptr;
    if (MIDIObjectGetStringProperty(endpoint, kMIDIPropertyDisplayName, &value) != noErr &&
        MIDIObjectGetStringProperty(endpoint, kMIDIPropertyName, &value) != noErr)
        return {};
    if (!value) return {};
    const auto capacity = CFStringGetMaximumSizeForEncoding(CFStringGetLength(value), kCFStringEncodingUTF8) + 1;
    std::string name(static_cast<std::size_t>(capacity), '\0');
    const auto converted = CFStringGetCString(value, name.data(), capacity, kCFStringEncodingUTF8);
    CFRelease(value);
    if (!converted) return {};
    name.resize(std::char_traits<char>::length(name.c_str()));
    return name;
}
}

std::vector<CoreMidiEndpoint> coreMidiEndpoints(bool output) {
    std::vector<CoreMidiEndpoint> result;
    if (!clientForProcess()) return result;
    const auto count = output ? MIDIGetNumberOfDestinations() : MIDIGetNumberOfSources();
    for (ItemCount i = 0; i < count; ++i) {
        const auto endpoint = output ? MIDIGetDestination(i) : MIDIGetSource(i);
        MIDIEntityRef entity = 0;
        MIDIDeviceRef device = 0;
        if (!endpoint || offline(endpoint)) continue;
        if (MIDIEndpointGetEntity(endpoint, &entity) == noErr && entity &&
            (offline(entity) || (MIDIEntityGetDevice(entity, &device) == noErr && device && offline(device))))
            continue;
        MIDIUniqueID id = 0;
        if (MIDIObjectGetIntegerProperty(endpoint, kMIDIPropertyUniqueID, &id) != noErr || !id)
            continue;
        auto name = endpointName(endpoint);
        if (!name.empty()) result.push_back({endpoint, {std::to_string(id), std::move(name)}});
    }
    return result;
}

double coreMidiHostSeconds(MIDITimeStamp time) noexcept {
    return static_cast<double>(AudioConvertHostTimeToNanos(time ? time : AudioGetCurrentHostTime())) * 1e-9;
}

struct CoreMidiInput::Receiver {
    explicit Receiver(Receive callback) : receive(std::move(callback)) {}
    std::mutex mutex;
    Receive receive;
    bool started = false;

    static void visit(void* context, MIDITimeStamp time, MIDIUniversalMessage message) {
        auto& receiver = *static_cast<Receiver*>(context);
        if (message.type != kMIDIMessageTypeChannelVoice1 || message.group != 0) {
            receiver.receive(nullptr, 0, 0);
            return;
        }
        const auto& voice = message.channelVoice1;
        auto status = static_cast<std::uint8_t>((static_cast<unsigned>(voice.status) << 4) | voice.channel);
        std::uint8_t bytes[] {status, 0, 0};
        int length = 3;
        switch (voice.status) {
        case kMIDICVStatusNoteOn:
        case kMIDICVStatusNoteOff:
            bytes[1] = voice.note.number;
            bytes[2] = voice.note.velocity;
            break;
        case kMIDICVStatusPolyPressure:
            bytes[1] = voice.polyPressure.noteNumber;
            bytes[2] = voice.polyPressure.pressure;
            break;
        case kMIDICVStatusControlChange:
            bytes[1] = voice.controlChange.index;
            bytes[2] = voice.controlChange.data;
            break;
        case kMIDICVStatusProgramChange:
            bytes[1] = voice.program;
            length = 2;
            break;
        case kMIDICVStatusChannelPressure:
            bytes[1] = voice.channelPressure;
            length = 2;
            break;
        case kMIDICVStatusPitchBend:
            bytes[1] = static_cast<std::uint8_t>(voice.pitchBend & 0x7f);
            bytes[2] = static_cast<std::uint8_t>((voice.pitchBend >> 7) & 0x7f);
            break;
        default:
            receiver.receive(nullptr, 0, 0);
            return;
        }
        receiver.receive(bytes, length, coreMidiHostSeconds(time));
    }
};

CoreMidiInput::CoreMidiInput(MIDIEndpointRef endpoint, Receive receive)
    : source(endpoint), receiver(std::make_shared<Receiver>(std::move(receive))) {}

std::unique_ptr<CoreMidiInput> CoreMidiInput::open(MIDIEndpointRef endpoint, Receive receive) {
    const auto client = clientForProcess();
    if (!client || !endpoint) return {};
    auto input = std::unique_ptr<CoreMidiInput>(new CoreMidiInput(endpoint, std::move(receive)));
    const auto receiver = input->receiver;
    if (MIDIInputPortCreateWithProtocol(client, CFSTR("Input"), kMIDIProtocol_1_0, &input->port,
            ^(const MIDIEventList* events, void*) {
                std::lock_guard lock(receiver->mutex);
                if (receiver->started) MIDIEventListForEachEvent(events, Receiver::visit, receiver.get());
            }) != noErr || MIDIPortConnectSource(input->port, endpoint, nullptr) != noErr)
        return {};
    return input;
}

void CoreMidiInput::start() {
    std::lock_guard lock(receiver->mutex);
    receiver->started = true;
}

CoreMidiInput::~CoreMidiInput() {
    {
        std::lock_guard lock(receiver->mutex);
        receiver->started = false;
    }
    if (port) MIDIPortDispose(port);
}

std::unique_ptr<CoreMidiOutput> CoreMidiOutput::open(MIDIEndpointRef endpoint) {
    const auto client = clientForProcess();
    if (!client || !endpoint) return {};
    auto output = std::unique_ptr<CoreMidiOutput>(new CoreMidiOutput(endpoint));
    if (MIDIOutputPortCreate(client, CFSTR("Output"), &output->port) != noErr) return {};
    return output;
}

CoreMidiOutput::~CoreMidiOutput() {
    if (port) MIDIPortDispose(port);
}

bool CoreMidiOutput::send(std::uint8_t status, std::uint8_t data1, std::uint8_t data2) {
    MIDIEventList events;
    auto* current = MIDIEventListInit(&events, kMIDIProtocol_1_0);
    const auto word = MIDI1UPChannelVoiceMessage(0, status >> 4, status & 15, data1, data2);
    if (!MIDIEventListAdd(&events, sizeof(events), current, AudioGetCurrentHostTime(), 1, &word)) return false;
    return MIDISendEventList(port, destination, &events) == noErr;
}
}
