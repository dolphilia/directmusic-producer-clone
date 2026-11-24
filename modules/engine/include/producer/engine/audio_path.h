#pragma once

#include <producer/music/parameter.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace producer::engine {
struct AudioSend {std::size_t destination;float gain;};
struct AudioReverb {double seconds;float input,wet,dry,damping;};
struct EchoParameterCurve {
    double begin,end,authoredStartSeconds;
    music::ParameterCurve value;
    double authoredStartTick=0;
};
struct EchoParameter {
    std::vector<EchoParameterCurve> musicTime,clockTime;
};
struct AudioEcho {
    float wet,feedback;
    std::array<double,2> delaySeconds;
    std::array<EchoParameter,2> automation={};
};
struct AudioFileOutput {std::size_t index=SIZE_MAX;};
using AudioEffect=std::variant<AudioSend,AudioReverb,AudioEcho,AudioFileOutput>;
enum class AudioBusInput { normal,left,right,swapped };
struct AudioBuffer {
    unsigned channels=2;
    float leftGain=1,rightGain=1;
    std::vector<AudioEffect> effects;
    AudioBusInput synthInput=AudioBusInput::normal;
};
struct AudioRoute {
    std::uint32_t base,count;
    std::vector<std::size_t> buffers;
};
struct AudioPath {
    std::vector<AudioBuffer> buffers;
    std::vector<AudioRoute> routes;
};

struct FileOutputLayout {
    std::uint64_t pathKey=0;
    std::size_t buffers=0;
    std::string issue;
    bool configured() const noexcept {return buffers||!issue.empty();}
};
struct AudioPathPlan {
    AudioPath path;
    std::vector<std::size_t> order;
    FileOutputLayout fileOutput{};
    double echoDelaySeconds=0;
    static AudioPathPlan compile(AudioPath);
};

namespace detail {
struct Stereo {
    float left=0,right=0;
    Stereo& operator+=(Stereo other) noexcept {left+=other.left;right+=other.right;return *this;}
    Stereo operator*(float gain) const noexcept {return {left*gain,right*gain};}
};
}

// Preallocated, buffer-major storage for one device block.
struct FileOutputBlock {
    std::uint64_t pathKey=0;
    std::size_t frames=0;
    std::span<detail::Stereo> samples;
};

namespace detail {
class AudioPathMixer {
public:
    AudioPathMixer(const AudioPathPlan&,double sampleRate);
    bool add(std::uint32_t pchannel,Stereo) noexcept;
    Stereo process(FileOutputBlock* capture=nullptr,std::size_t frame=0) noexcept;
    void reset() noexcept;
    bool active() const noexcept {return active_;}
    bool automated() const noexcept {return automated_;}
    void setPosition(double musicTick,double clockSeconds) noexcept {musicTick_=musicTick;clockSeconds_=clockSeconds;}
    const AudioPathPlan* plan() const noexcept {return plan_;}
private:
    struct Delay {
        std::vector<float> memory;
        std::size_t position=0,filled=0;
        float feedback=0,filter=0;
        float read() const noexcept;
        void write(float) noexcept;
        void reset() noexcept {position=filled=0;filter=0;}
    };
    struct Reverb {
        struct Channel {std::array<Delay,4> combs;std::array<Delay,2> allpasses;};
        std::array<Channel,2> channels;
        AudioReverb settings;
        std::size_t remaining=0,tailFrames;
        Reverb(AudioReverb,double rate);
        Stereo process(Stereo) noexcept;
        void reset() noexcept;
    };
    struct Echo {
        std::array<Delay,2> channels;
        const AudioEcho* settings;
        std::size_t remaining=0,tailFrames=0;
        Echo(const AudioEcho&,double rate,unsigned channelCount);
        Stereo process(Stereo,double musicTick,double clockSeconds) noexcept;
        void reset() noexcept;
    };
    struct Bus {
        Stereo input;
        std::vector<std::variant<AudioSend,Reverb,Echo,AudioFileOutput>> effects;
    };
    const AudioPathPlan* plan_;
    std::vector<Bus> buses_;
    double musicTick_=-std::numeric_limits<double>::infinity();
    double clockSeconds_=-std::numeric_limits<double>::infinity();
    bool active_=false,automated_=false;
};
}
}
