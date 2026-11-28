#include "macos_hal.h"

#include <CoreAudio/CoreAudio.h>
#include <CoreAudio/HostTime.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    PrototypeHalOutput *owner;
    AudioDeviceID device;
    AudioDeviceIOProcID callback;
    float *planes;
    UInt32 capacity;
    UInt32 previous_frames;
    UInt32 buffer_frames;
    double sample_rate;
    bool started, was_audible;
} HalStream;

struct PrototypeHalOutput {
    HalStream *stream;
    CFStringRef device_uid;
    PrototypeExternalOutput *renderer;
    UInt32 requested_frames;
    bool log_audio;
    char message[256];
    _Atomic uint64_t dropped_blocks;
    _Atomic uint64_t last_onset_ns;
};

static OSStatus read_property(AudioObjectID object, AudioObjectPropertySelector selector,
                              AudioObjectPropertyScope scope, void *result, UInt32 size)
{
    const AudioObjectPropertyAddress address = {selector, scope, kAudioObjectPropertyElementMain};
    return AudioObjectGetPropertyData(object, &address, 0, NULL, &size, result);
}

static OSStatus set_buffer_frames(AudioDeviceID device, UInt32 frames)
{
    const AudioObjectPropertyAddress address = {kAudioDevicePropertyBufferFrameSize,
        kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain};
    return AudioObjectSetPropertyData(device, &address, 0, NULL, sizeof(frames), &frames);
}

static bool read_buffer_frames(AudioDeviceID device, UInt32 *frames)
{
    return read_property(device, kAudioDevicePropertyBufferFrameSize, kAudioObjectPropertyScopeGlobal,
                         frames, sizeof(*frames)) == noErr && *frames > 0;
}

static bool device_alive(AudioDeviceID device)
{
    UInt32 alive = 0;
    return device != kAudioObjectUnknown &&
        read_property(device, kAudioDevicePropertyDeviceIsAlive, kAudioObjectPropertyScopeGlobal,
                      &alive, sizeof(alive)) == noErr && alive;
}

static AudioDeviceID selected_device(const PrototypeHalOutput *hal)
{
    AudioDeviceID device = kAudioObjectUnknown;
    if (hal->device_uid) {
        const AudioObjectPropertyAddress address = {kAudioHardwarePropertyTranslateUIDToDevice,
            kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain};
        UInt32 size = sizeof(device);
        if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &address, sizeof(hal->device_uid),
                                       &hal->device_uid, &size, &device) != noErr)
            return kAudioObjectUnknown;
    } else if (read_property(kAudioObjectSystemObject, kAudioHardwarePropertyDefaultOutputDevice,
                             kAudioObjectPropertyScopeGlobal, &device, sizeof(device)) != noErr) {
        return kAudioObjectUnknown;
    }
    return device;
}

static bool read_format(AudioDeviceID device, double *rate, UInt32 *frames)
{
    return device_alive(device) &&
        read_property(device, kAudioDevicePropertyNominalSampleRate, kAudioObjectPropertyScopeGlobal,
                      rate, sizeof(*rate)) == noErr && isfinite(*rate) && *rate > 0 &&
        read_buffer_frames(device, frames);
}

static void name_device(AudioDeviceID device, char *name, size_t capacity)
{
    CFStringRef value = NULL;
    if (read_property(device, kAudioObjectPropertyName, kAudioObjectPropertyScopeGlobal,
                      &value, sizeof(value)) == noErr && value) {
        const bool converted = CFStringGetCString(value, name, (CFIndex)capacity, kCFStringEncodingUTF8);
        CFRelease(value);
        if (converted)
            return;
    }
    snprintf(name, capacity, "Core Audio device %u", device);
}

static bool supports_stereo_float(AudioDeviceID device, double sample_rate)
{
    const AudioObjectPropertyAddress address = {kAudioDevicePropertyStreams, kAudioObjectPropertyScopeOutput,
                                                kAudioObjectPropertyElementMain};
    UInt32 bytes = 0;
    if (AudioObjectGetPropertyDataSize(device, &address, 0, NULL, &bytes) != noErr ||
        bytes == 0 || bytes % sizeof(AudioStreamID) != 0)
        return false;
    AudioStreamID *streams = malloc(bytes);
    if (!streams)
        return false;
    bool supported = AudioObjectGetPropertyData(device, &address, 0, NULL, &bytes, streams) == noErr;
    unsigned channels = 0;
    for (size_t i = 0; supported && i < bytes / sizeof(*streams); ++i) {
        AudioStreamBasicDescription format;
        supported = read_property(streams[i], kAudioStreamPropertyVirtualFormat, kAudioObjectPropertyScopeGlobal,
                                  &format, sizeof(format)) == noErr &&
                    format.mFormatID == kAudioFormatLinearPCM && format.mBitsPerChannel == 32 &&
                    (format.mFormatFlags & kAudioFormatFlagIsFloat) &&
                    !(format.mFormatFlags & kAudioFormatFlagIsBigEndian) &&
                    (format.mFormatFlags & kAudioFormatFlagIsPacked) && format.mSampleRate == sample_rate;
        if (supported)
            channels += format.mChannelsPerFrame;
    }
    free(streams);
    return supported && channels >= 2;
}

static OSStatus render(AudioObjectID device, const AudioTimeStamp *now, const AudioBufferList *input,
                       const AudioTimeStamp *input_time, AudioBufferList *output,
                       const AudioTimeStamp *output_time, void *context)
{
    (void)device;
    (void)now;
    (void)input;
    (void)input_time;
    HalStream *stream = context;
    PrototypeHalOutput *hal = stream->owner;
    if (!output)
        return noErr;

    UInt32 frames = 0;
    UInt32 channels = 0;
    for (UInt32 i = 0; i < output->mNumberBuffers && channels < 2; ++i) {
        const AudioBuffer *buffer = &output->mBuffers[i];
        if (!buffer->mData || !buffer->mNumberChannels)
            goto silence;
        const size_t stride = (size_t)buffer->mNumberChannels * sizeof(float);
        if (buffer->mDataByteSize % stride)
            goto silence;
        const UInt32 size = (UInt32)(buffer->mDataByteSize / stride);
        if (size == 0 || size > stream->capacity || (frames && frames != size))
            goto silence;
        frames = size;
        channels += buffer->mNumberChannels;
    }
    if (channels < 2)
        goto silence;

    double playback_lead = 0;
    uint64_t output_host_ns = 0;
    if (output_time && (output_time->mFlags & kAudioTimeStampHostTimeValid)) {
        output_host_ns = AudioConvertHostTimeToNanos(output_time->mHostTime);
        const UInt64 current = AudioGetCurrentHostTime();
        if (output_time->mHostTime > current)
            playback_lead = (double)AudioConvertHostTimeToNanos(output_time->mHostTime - current) * 1e-9;
    }
    float *planes[] = {stream->planes, stream->planes + stream->capacity};
    prototype_render_external_output_at(hal->renderer, planes[0], planes[1], (int)frames,
                                        playback_lead, (double)output_host_ns * 1e-9);
    if (hal->log_audio) {
        UInt32 first = 0;
        while (first < frames && fabsf(planes[0][first]) <= 1e-6f && fabsf(planes[1][first]) <= 1e-6f)
            ++first;
        if (first < frames && !stream->was_audible && output_host_ns)
            atomic_store_explicit(&hal->last_onset_ns,
                output_host_ns + (uint64_t)((double)first * 1e9 / stream->sample_rate), memory_order_relaxed);
        stream->was_audible = first < frames;
    }
    channels = 0;
    for (UInt32 i = 0; i < output->mNumberBuffers; ++i) {
        const AudioBuffer *buffer = &output->mBuffers[i];
        float *pcm = buffer->mData;
        if (!pcm)
            continue;
        if (channels >= 2) {
            memset(pcm, 0, buffer->mDataByteSize);
            continue;
        }
        for (UInt32 channel = 0; channel < buffer->mNumberChannels; ++channel, ++channels) {
            const float *samples = channels < 2 ? planes[channels] : NULL;
            for (UInt32 sample = 0; sample < frames; ++sample)
                pcm[(size_t)sample * buffer->mNumberChannels + channel] = samples ? samples[sample] : 0;
        }
    }
    return noErr;

silence:
    stream->was_audible = false;
    atomic_fetch_add_explicit(&hal->dropped_blocks, 1, memory_order_relaxed);
    for (UInt32 i = 0; i < output->mNumberBuffers; ++i) {
        const AudioBuffer *buffer = &output->mBuffers[i];
        if (buffer->mData)
            memset(buffer->mData, 0, buffer->mDataByteSize);
    }
    return noErr;
}

static bool close_stream(PrototypeHalOutput *hal)
{
    HalStream *stream = hal->stream;
    if (!stream)
        return true;
    stream->started = false;
    if (stream->callback) {
        AudioDeviceStop(stream->device, stream->callback);
        const OSStatus status = AudioDeviceDestroyIOProcID(stream->device, stream->callback);
        if (status != noErr && !((status == kAudioHardwareBadDeviceError || status == kAudioHardwareBadObjectError) &&
                                 !device_alive(stream->device))) {
            prototype_suspend_external_output(hal->renderer);
            return false;
        }
    }
    prototype_suspend_external_output(hal->renderer);
    UInt32 current_frames;
    if (stream->buffer_frames != stream->previous_frames &&
        read_buffer_frames(stream->device, &current_frames) && current_frames == stream->buffer_frames &&
        set_buffer_frames(stream->device, stream->previous_frames) != noErr)
        fprintf(stderr, "Cannot restore the Core Audio output buffer to %u frames\n", stream->previous_frames);
    free(stream->planes);
    free(stream);
    hal->stream = NULL;
    return true;
}

static bool open_stream(PrototypeHalOutput *hal, ProducerPrototype *project, AudioDeviceID device,
                        double rate, UInt32 frames, char *status, size_t status_size)
{
    if (!supports_stereo_float(device, rate)) {
        snprintf(status, status_size, "Core Audio output requires stereo float PCM at %.0f Hz", rate);
        return false;
    }

    HalStream *stream = calloc(1, sizeof(*stream));
    if (!stream) {
        snprintf(status, status_size, "Cannot allocate the Core Audio stream");
        return false;
    }
    hal->stream = stream;
    stream->owner = hal;
    stream->device = device;
    stream->sample_rate = rate;
    stream->previous_frames = stream->buffer_frames = frames;
    if (hal->requested_frames && hal->requested_frames != frames) {
        const OSStatus configured = set_buffer_frames(device, hal->requested_frames);
        if (configured == noErr)
            read_buffer_frames(device, &stream->buffer_frames);
        if (configured != noErr || stream->buffer_frames != hal->requested_frames) {
            snprintf(status, status_size, "The Core Audio device rejected a %u-frame buffer", hal->requested_frames);
            close_stream(hal);
            return false;
        }
    }
    stream->capacity = stream->buffer_frames;
    UInt32 variable_maximum = 0;
    if (read_property(device, kAudioDevicePropertyUsesVariableBufferFrameSizes, kAudioObjectPropertyScopeGlobal,
                      &variable_maximum, sizeof(variable_maximum)) == noErr && variable_maximum > stream->capacity)
        stream->capacity = variable_maximum;
    if (stream->capacity > 8192) {
        snprintf(status, status_size, "The Core Audio output block exceeds the bridge limit (%u frames)",
                 stream->capacity);
        close_stream(hal);
        return false;
    }
    stream->planes = calloc((size_t)stream->capacity * 2, sizeof(*stream->planes));
    if (!stream->planes) {
        snprintf(status, status_size, "Cannot allocate Core Audio output buffers");
        close_stream(hal);
        return false;
    }

    char device_name[160];
    name_device(device, device_name, sizeof(device_name));
    if (!prototype_prepare_external_output(project, hal->renderer, rate, (int)stream->capacity, device_name)) {
        snprintf(status, status_size, "%s", prototype_error(project));
        close_stream(hal);
        return false;
    }
    OSStatus result = AudioDeviceCreateIOProcID(device, render, stream, &stream->callback);
    if (result == noErr)
        result = AudioDeviceStart(device, stream->callback);
    if (result != noErr) {
        snprintf(status, status_size, "Cannot start Core Audio HAL output (OSStatus %d)", (int)result);
        close_stream(hal);
        return false;
    }
    stream->started = true;
    snprintf(status, status_size, "Core Audio HAL output: %s (%u), %.0f Hz, %u frames",
             device_name, device, rate, stream->buffer_frames);
    return true;
}

PrototypeHalOutput *prototype_hal_open(ProducerPrototype *project, const char *device_uid,
                                      unsigned requested_frames, bool log_audio, char *status, size_t status_size)
{
    PrototypeHalOutput *hal = calloc(1, sizeof(*hal));
    if (!hal) {
        snprintf(status, status_size, "Cannot allocate the Core Audio output");
        return NULL;
    }
    hal->requested_frames = requested_frames;
    hal->log_audio = log_audio;
    if (device_uid) {
        hal->device_uid = CFStringCreateWithCString(NULL, device_uid, kCFStringEncodingUTF8);
        if (!hal->device_uid) {
            snprintf(status, status_size, "Invalid Core Audio output UID");
            free(hal);
            return NULL;
        }
    }
    atomic_init(&hal->dropped_blocks, 0);
    atomic_init(&hal->last_onset_ns, 0);
    hal->renderer = prototype_create_external_output(project);
    if (!hal->renderer) {
        snprintf(status, status_size, "%s", prototype_error(project));
        prototype_hal_close(hal, project);
        return NULL;
    }
    const AudioDeviceID device = selected_device(hal);
    double rate;
    UInt32 frames;
    if (read_format(device, &rate, &frames))
        open_stream(hal, project, device, rate, frames, status, status_size);
    else
        snprintf(status, status_size, "Core Audio HAL output is unavailable");
    snprintf(hal->message, sizeof(hal->message), "%s", status);
    return hal;
}

const char *prototype_hal_poll(PrototypeHalOutput *hal, ProducerPrototype *project)
{
    if (!hal)
        return NULL;
    const AudioDeviceID device = selected_device(hal);
    double rate;
    UInt32 frames;
    const bool present = read_format(device, &rate, &frames);
    const bool had_stream = hal->stream && hal->stream->started;
    if (present && had_stream && device == hal->stream->device &&
        rate == hal->stream->sample_rate && frames == hal->stream->buffer_frames)
        return NULL;

    char message[sizeof(hal->message)];
    if (!close_stream(hal)) {
        snprintf(message, sizeof(message), "Cannot release the previous Core Audio callback");
    } else if (!present) {
        snprintf(message, sizeof(message), "Core Audio HAL output is unavailable");
    } else if (read_format(device, &rate, &frames)) {
        // Closing the old stream can restore the device's original block size.
        open_stream(hal, project, device, rate, frames, message, sizeof(message));
    } else {
        snprintf(message, sizeof(message), "Core Audio HAL output is unavailable");
    }
    if (!had_stream && strcmp(message, hal->message) == 0)
        return NULL;
    snprintf(hal->message, sizeof(hal->message), "%s", message);
    return hal->message;
}

uint64_t prototype_hal_dropped_blocks(const PrototypeHalOutput *hal)
{
    return hal ? atomic_load_explicit(&hal->dropped_blocks, memory_order_relaxed) : 0;
}

uint64_t prototype_hal_last_onset_ns(const PrototypeHalOutput *hal)
{
    return hal ? atomic_load_explicit(&hal->last_onset_ns, memory_order_relaxed) : 0;
}

bool prototype_hal_close(PrototypeHalOutput *hal, ProducerPrototype *project)
{
    if (!hal)
        return true;
    if (!close_stream(hal))
        return false;
    if (hal->renderer) {
        prototype_close_external_output(project);
        prototype_destroy_external_output(hal->renderer);
    }
    if (hal->device_uid)
        CFRelease(hal->device_uid);
    free(hal);
    return true;
}
