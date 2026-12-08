#import <AppKit/AppKit.h>

#include "HalionStartupCheck.h"
#include "PluginRack.h"
#include <juce_events/juce_events.h>
#include <chrono>
#include <utility>

namespace desktop {
namespace {
constexpr auto timeout=std::chrono::seconds(6);
constexpr int instrumentMissing=2;
}

int runHalionStartupCheck(HalionProduct product){
    @autoreleasepool {
        [[NSApplication sharedApplication] setActivationPolicy:NSApplicationActivationPolicyProhibited];
        juce::ScopedJuceInitialiser_GUI events;
        const auto formats=makePluginFormats();
        juce::PluginDescription instrument;
        try {instrument=findHalionPlugin(formats,product);}
        catch(const std::exception&) {return instrumentMissing;}
        try {
            juce::String error;
            return formats->createPluginInstance(instrument,48000,512,error)!=nullptr?0:1;
        }catch(...){return 1;}
    }
}

struct HalionStartupCheck::Impl : juce::Timer {
    NSTask* task=[NSTask new];
    std::function<void(std::string)> done;
    const std::chrono::steady_clock::time_point deadline=std::chrono::steady_clock::now()+timeout;
    bool launched=false;

    Impl(HalionProduct product,std::function<void(std::string)> completion):done(std::move(completion)){
        const auto executable=juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName();
        task.executableURL=[NSURL fileURLWithPath:[NSString stringWithUTF8String:executable.toRawUTF8()]];
        task.arguments=@[[NSString stringWithUTF8String:halionStartupCheckOption],product==HalionProduct::sonic?@"sonic":@"full"];
        task.standardInput=NSFileHandle.fileHandleWithNullDevice;
        task.standardOutput=NSFileHandle.fileHandleWithNullDevice;
        task.standardError=NSFileHandle.fileHandleWithNullDevice;
        launched=[task launchAndReturnError:nullptr];
        startTimer(30);
    }

    ~Impl() override {
        stopTimer();
        if(launched&&task.running)[task terminate];
        [task release];
    }

    void timerCallback() override {
        std::string error;
        if(!launched)error="Could not start the HALion startup check.";
        else if(task.running){
            if(std::chrono::steady_clock::now()<deadline)return;
            error="HALion startup did not respond within 6 seconds. Check Steinberg MediaBay and retry in MIDI/Performance Options or reopen the Project.";
        }else if(task.terminationReason!=NSTaskTerminationReasonExit)error="HALion stopped unexpectedly during startup.";
        else if(task.terminationStatus==instrumentMissing)error="The HALion VST3 is unavailable. Check the installed plug-in.";
        else if(task.terminationStatus!=0)error="HALion could not initialise during the startup check.";
        stopTimer();
        auto completion=std::move(done);
        completion(std::move(error));
    }
};

HalionStartupCheck::HalionStartupCheck(HalionProduct product,std::function<void(std::string)> done)
    :impl_(std::make_unique<Impl>(product,std::move(done))){}
HalionStartupCheck::~HalionStartupCheck()=default;
}
