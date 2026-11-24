#pragma once

#include <producer/engine/midi_sink.h>

namespace producer::engine {
class OutputStatus;

// The host owns all instruments and prepares them before the device starts.
class InstrumentRack : public PerformanceMidiSink {
public:
    static constexpr unsigned liveLayer=UINT32_MAX;
    virtual bool assigned(std::uint32_t pchannel) const noexcept=0;
    virtual void prepare(double sampleRate,int maximumFrames)=0;
    virtual void mix(float* left,float* right,int frames,std::uint64_t firstFrame,OutputStatus*) noexcept=0;
    virtual bool failed() const noexcept=0;
    virtual void silenceIdle() noexcept {}
};

// The same timed notes and layer resets feed the instruments and SMF recorder.
class PerformanceMidiRouter final : public PerformanceMidiSink {
public:
    PerformanceMidiRouter(PerformanceMidiSink* capture,InstrumentRack* rack,bool routeNotes=true) noexcept
        :capture_(capture),rack_(rack),routeNotes_(routeNotes){}
    PerformanceMidiSink* sink() noexcept {return capture_||rack_?this:nullptr;}
    void message(PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage midi,bool initial,
        std::size_t id) noexcept override {
        if(capture_)capture_->message(source,frame,midi,initial,id);
        if(rack_&&routeNotes_)rack_->message(source,frame,midi,initial,id);
    }
    void reset(PerformanceMidiSource source,std::uint64_t frame) noexcept override {
        if(capture_)capture_->reset(source,frame);
        if(rack_)rack_->reset(source,frame);
    }
    void muteChannel(std::uint64_t frame,std::uint32_t channel) noexcept override {
        if(capture_)capture_->muteChannel(frame,channel);
        if(rack_)rack_->muteChannel(frame,channel);
    }
    void clock(unsigned source,std::uint64_t frame,PerformanceMidiClock clock) noexcept override {
        if(capture_)capture_->clock(source,frame,clock);
        if(rack_&&routeNotes_)rack_->clock(source,frame,clock);
    }
    void loopBoundary(unsigned source,std::uint64_t frame) noexcept override {
        if(capture_)capture_->loopBoundary(source,frame);
    }
    void endBlock(std::uint64_t end) noexcept override {
        if(capture_)capture_->endBlock(end);
    }
    void outputStopped() noexcept override {}
private:
    PerformanceMidiSink* capture_;
    InstrumentRack* rack_;
    bool routeNotes_;
};
}
