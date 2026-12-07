#pragma once

#include <producer/engine/audio_player.h>

#include <functional>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace desktop {

struct PerformanceOptions {
    enum class Synthesizer { builtIn=1, generalUser=5, custom=6, halion7=7, halionSonic=8 };
    producer::engine::MidiConfiguration midi;
    std::string audioDevice;
    int rate=0,buffer=0;
    int echoMode=1;
    unsigned voices=producer::engine::maximumSynthVoices;
    bool persistLatency=false;
    Synthesizer synthesizer=Synthesizer::generalUser;
    std::string soundFontPath;
};

class PerformanceOptionsWindow {
public:
    using Translate = std::function<std::string(const char*)>;
    using Result = std::variant<PerformanceOptions,std::string>;
    using Apply = std::function<void(Result)>;

    PerformanceOptionsWindow(PerformanceOptions, std::vector<producer::engine::MidiDevice> inputs,
        std::vector<producer::engine::MidiDevice> outputs, std::vector<producer::engine::MidiDevice> audioOutputs,
        const producer::engine::AudioStats&, std::string audioPath, bool canChangeAudio, const Translate&);
    ~PerformanceOptionsWindow();
    bool show(void* owner, Apply);
    bool active() const;
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
