#pragma once
#include <producer/engine/midi_sink.h>
#include <array>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>
namespace producer::engine {
struct MidiDevice {std::string id,name;};
struct MidiEchoRoute {
    // In the first row, an absent selection follows the recording input.
    std::optional<std::string> inputId;
    std::optional<unsigned> port; // Older settings use the recording input port.
    bool operator==(const MidiEchoRoute&) const=default;
};
using MidiEchoRoutes=std::array<MidiEchoRoute,8>;
struct MidiConfiguration {
    std::string inputId,outputId;
    unsigned inputPort=0,outputPort=0;
    bool echo=false,thru=false;
    int latencyAdjustmentMs=0;
    MidiEchoRoutes echoRoutes;
};
struct MidiCapture {
    enum class Kind { message,loop,stop } kind=Kind::message;
    std::uint64_t session=0,pass=0;
    music::Tick time=0,restart=0;
    music::MidiMessage message;
};
struct MidiStatus {
    std::string inputId,outputId,error;
    bool inputConnected=false,outputConnected=false,echo=false,thru=false;
    unsigned inputPort=0,outputPort=0;
    std::uint64_t received=0,sent=0,ignored=0,inputDrops=0,outputDrops=0,captureDrops=0,unrouted=0,disconnects=0,reconnects=0,activeTake=0,requestedTake=0;
    double maximumOutputLateness=0;
    bool enabled=true,echoInputConnected=false;
    int latencyAdjustmentMs=0;
};
enum class MidiBackend { juce, coreMidi };
// Configuration, enumeration and captured-vector draining run on the UI thread.
// The audio interface uses fixed storage, never device locks or heap allocation.
class MidiDevices final : public MidiSink {
public:
    explicit MidiDevices(MidiBackend = MidiBackend::juce);
    ~MidiDevices() override;
    static bool backendAvailable(MidiBackend) noexcept;
    MidiDevices(const MidiDevices&)=delete;MidiDevices& operator=(const MidiDevices&)=delete;
    std::vector<MidiDevice> inputs() const;
    std::vector<MidiDevice> outputs() const;
    bool selectInput(const std::string&,unsigned port=0);
    bool selectOutput(const std::string&,unsigned port=0);
    bool configure(const MidiConfiguration&,bool allowMissing=false);
    void poll();
    void setEnabled(bool);
    void setOutputLatencyAdjustment(int milliseconds);
    void setEcho(bool);void setThru(bool);
    void panic() noexcept;
    void beginTake(std::uint64_t session) noexcept;
    void endTake() noexcept;
    std::vector<MidiCapture> drainCapture();
    MidiStatus status() const;
    std::span<const LiveMidi> beginAudioBlock(double seconds,double sampleRate,int frames,music::Tick position,std::uint64_t pass) noexcept;
    void audioStopped() noexcept;
    void send(music::MidiMessage,int sampleOffset) noexcept override;
    void reset(int sampleOffset) noexcept override;
    void muteChannel(std::uint32_t pchannel,int sampleOffset) noexcept override;
    bool acceptsInput(std::uint64_t) const noexcept override;
    void input(const LiveMidi&,music::Tick,std::uint64_t,bool,int) noexcept override;
    void boundary(MidiBoundary,music::Tick,music::Tick,std::uint64_t,int) noexcept override;
    bool takeLivePanic() noexcept;
    bool takeOutputChase() noexcept;
private:
    class Impl;std::unique_ptr<Impl> impl_;
};
}
