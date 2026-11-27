#include "bridge.h"

#include <CoreAudio/CoreAudio.h>
#include <CoreFoundation/CoreFoundation.h>
#include <vector>

uint32_t prototype_macos_output_stream_latency(const char* deviceUID) {
    AudioObjectPropertyAddress property{kAudioHardwarePropertyDefaultOutputDevice,
        kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain};
    AudioDeviceID device = kAudioObjectUnknown;
    UInt32 size = sizeof(device);
    OSStatus result;
    if (deviceUID) {
        const auto uid = CFStringCreateWithCString(nullptr, deviceUID, kCFStringEncodingUTF8);
        if (!uid) return 0;
        property.mSelector = kAudioHardwarePropertyTranslateUIDToDevice;
        result = AudioObjectGetPropertyData(kAudioObjectSystemObject, &property,
                                           sizeof(uid), &uid, &size, &device);
        CFRelease(uid);
    } else {
        result = AudioObjectGetPropertyData(kAudioObjectSystemObject, &property,
                                           0, nullptr, &size, &device);
    }
    if (result != noErr || device == kAudioObjectUnknown) return 0;

    property.mSelector = kAudioDevicePropertyStreams;
    property.mScope = kAudioObjectPropertyScopeOutput;
    if (AudioObjectGetPropertyDataSize(device, &property, 0, nullptr, &size) != noErr ||
        size < sizeof(AudioStreamID) || size % sizeof(AudioStreamID) != 0)
        return 0;

    try {
        std::vector<AudioStreamID> streams(size / sizeof(AudioStreamID));
        if (AudioObjectGetPropertyData(device, &property, 0, nullptr, &size, streams.data()) != noErr ||
            size < sizeof(AudioStreamID))
            return 0;

        property.mSelector = kAudioStreamPropertyLatency;
        property.mScope = kAudioObjectPropertyScopeGlobal;
        UInt32 latency = 0;
        size = sizeof(latency);
        if (AudioObjectGetPropertyData(streams.front(), &property, 0, nullptr, &size, &latency) == noErr)
            return latency;
    } catch (...) {
        return 0;
    }
    return 0;
}
