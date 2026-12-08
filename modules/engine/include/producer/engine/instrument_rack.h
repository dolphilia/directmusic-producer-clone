#pragma once

#include <producer/engine/midi_sink.h>
#include <producer/music/parameter.h>
#include <producer/music/note_expression.h>
#include <span>
#include <string>
#include <string_view>

namespace producer::engine {
class OutputStatus;

struct InstrumentBus {
    unsigned index;
    std::string label;
};
class InstrumentBusCapture {
public:
    virtual ~InstrumentBusCapture()=default;
    virtual void write(unsigned bus,int offset,std::span<const float> left,std::span<const float> right) noexcept=0;
};

// The host owns all instruments and prepares them before the device starts.
class InstrumentRack : public PerformanceMidiSink {
public:
    virtual bool needsRealtimeExport() const noexcept {return false;}
    static constexpr unsigned liveLayer=UINT32_MAX;
    virtual bool assigned(std::uint32_t pchannel) const noexcept=0;
    virtual bool overridesAuthoredInstrument(std::uint32_t pchannel) const noexcept {return assigned(pchannel);}
    void sampledNote(PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage midi,
                     std::size_t id) noexcept override {
        if(overridesAuthoredInstrument(midi.channel))message(source,frame,midi,false,id);
    }
    virtual void prepare(double sampleRate,int maximumFrames)=0;
    virtual void mix(float* left,float* right,int frames,std::uint64_t firstFrame,OutputStatus*,
        InstrumentBusCapture* capture=nullptr,int captureOffset=0) noexcept=0;
    virtual std::span<const InstrumentBus> exportBuses() const noexcept {return {};}
    virtual std::string_view exportBusIssue() const noexcept {return {};}
    virtual bool failed() const noexcept=0;
    virtual std::string_view failureReason() const noexcept {return {};}
    virtual void automate(std::uint64_t,const music::InstrumentParameter&,float) noexcept {}
    virtual void expressNote(PerformanceMidiSource,std::uint64_t,std::size_t,music::NoteExpressionType,double) noexcept {}
    virtual void scorePosition(std::string_view,double,bool,double=1.0) noexcept {}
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
    void sampledNote(PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage midi,
                     std::size_t id) noexcept override {
        if(capture_)capture_->sampledNote(source,frame,midi,id);
        if(rack_&&routeNotes_)rack_->sampledNote(source,frame,midi,id);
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
