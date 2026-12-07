#include "TransportOptions.h"

#include <algorithm>

namespace desktop {
namespace {
namespace engine=producer::engine;
}

MetronomeOptions loadMetronomeOptions(const juce::PropertiesFile& settings){
    MetronomeOptions options;
    if(const auto xml=settings.getXmlValue("metronome-options")){
        const auto read=[&](const char* key,int value,int limit){return static_cast<unsigned>(std::clamp(xml->getIntAttribute(key,value),0,limit));};
        options.sound={{read("downbeatNote",36,127),read("downbeatVelocity",117,127)},
                       {read("beatNote",37,127),read("beatVelocity",100,127)},read("pchannel",9,4095)};
        options.bars=read("bars",0,8);
        options.recordOnly=xml->getBoolAttribute("recordOnly",true);
        options.enabled=xml->getBoolAttribute("enabled",false);
    }
    return options;
}
void saveMetronomeOptions(juce::PropertiesFile& settings,const MetronomeOptions& options){
    juce::XmlElement xml("Metronome");
    xml.setAttribute("downbeatNote",static_cast<int>(options.sound.downbeat.note));
    xml.setAttribute("downbeatVelocity",static_cast<int>(options.sound.downbeat.velocity));
    xml.setAttribute("beatNote",static_cast<int>(options.sound.beat.note));
    xml.setAttribute("beatVelocity",static_cast<int>(options.sound.beat.velocity));
    xml.setAttribute("pchannel",static_cast<int>(options.sound.pchannel));
    xml.setAttribute("bars",static_cast<int>(options.bars));
    xml.setAttribute("recordOnly",options.recordOnly);xml.setAttribute("enabled",options.enabled);
    settings.setValue("metronome-options",&xml);
}
TempoModifierOptions loadTempoModifierOptions(const juce::PropertiesFile& settings) {
    const auto xml=settings.getXmlValue("tempo-modifier");
    if(!xml||!xml->hasTagName("TempoModifier"))return {};
    const auto text=xml->getStringAttribute("factor");
    auto end=text.getCharPointer();
    const auto factor=juce::CharacterFunctions::readDoubleValue(end);
    if(!end.isEmpty()||!engine::PlaybackSettings::validSpeed(factor))return {};
    return {factor,xml->getBoolAttribute("enabled",true)};
}
void saveTempoModifierOptions(juce::PropertiesFile& settings,const TempoModifierOptions& options) {
    juce::XmlElement xml("TempoModifier");
    xml.setAttribute("factor",options.factor);
    xml.setAttribute("enabled",options.enabled);
    settings.setValue("tempo-modifier",&xml);
}
PerformanceOptions loadPerformanceOptions(const juce::PropertiesFile& settings){
    PerformanceOptions options;
    if(const auto xml=settings.getXmlValue("midi-performance-options")){
        options.midi.inputId=xml->getStringAttribute("input").toStdString();
        options.midi.outputId=xml->getStringAttribute("output").toStdString();
        if(xml->hasAttribute("echoInput"))options.midi.echoRoutes.front().inputId=xml->getStringAttribute("echoInput").toStdString();
        if(xml->hasAttribute("echoPort"))options.midi.echoRoutes.front().port=
            static_cast<unsigned>(std::clamp(xml->getIntAttribute("echoPort"),0,255));
        for(auto* route:xml->getChildWithTagNameIterator("EchoRoute")){
            const int row=route->getIntAttribute("row");
            if(row<2||row>static_cast<int>(options.midi.echoRoutes.size()))continue;
            auto& target=options.midi.echoRoutes[static_cast<std::size_t>(row-1)];
            target.inputId=route->getStringAttribute("input").toStdString();
            target.port=static_cast<unsigned>(std::clamp(route->getIntAttribute("port"),0,255));
        }
        options.midi.inputPort=static_cast<unsigned>(std::clamp(xml->getIntAttribute("inputPort"),0,255));
        options.midi.outputPort=static_cast<unsigned>(std::clamp(xml->getIntAttribute("outputPort"),0,255));
        options.midi.echo=xml->getBoolAttribute("echo");options.midi.thru=xml->getBoolAttribute("thru");
        options.echoMode=std::clamp(xml->getIntAttribute("echoMode",(options.midi.echo?1:0)+(options.midi.thru?2:0)),1,3);
        options.midi.latencyAdjustmentMs=std::clamp(xml->getIntAttribute("latencyAdjustment"),-1000,1000);
        options.persistLatency=xml->getBoolAttribute("persistLatency");
        options.audioDevice=xml->getStringAttribute("audioDevice").toStdString();
        const auto synth=xml->getIntAttribute("synthesizer",static_cast<int>(options.synthesizer));
        if(synth==static_cast<int>(PerformanceOptions::Synthesizer::builtIn)||
            synth==static_cast<int>(PerformanceOptions::Synthesizer::custom)||
            synth==static_cast<int>(PerformanceOptions::Synthesizer::halion7)||
            synth==static_cast<int>(PerformanceOptions::Synthesizer::halionSonic))
            options.synthesizer=static_cast<PerformanceOptions::Synthesizer>(synth);
        options.soundFontPath=xml->getStringAttribute("soundFontPath").toStdString();
        options.rate=xml->getIntAttribute("sampleRate");
        if(options.rate<8000||options.rate>384000)options.rate=0;
        options.buffer=xml->getIntAttribute("bufferFrames");
        if(options.buffer<16||options.buffer>8192)options.buffer=0;
        options.voices=static_cast<unsigned>(std::clamp(xml->getIntAttribute("voices",engine::maximumSynthVoices),1,
            static_cast<int>(engine::maximumSynthVoices)));
    }
    return options;
}
void savePerformanceOptions(juce::PropertiesFile& settings,const PerformanceOptions& options){
    juce::XmlElement xml("MidiPerformance");
    xml.setAttribute("input",juce::String(options.midi.inputId));xml.setAttribute("output",juce::String(options.midi.outputId));
    const auto& routes=options.midi.echoRoutes;
    if(routes.front().inputId)xml.setAttribute("echoInput",juce::String(*routes.front().inputId));
    if(routes.front().port)xml.setAttribute("echoPort",static_cast<int>(*routes.front().port));
    for(std::size_t i=1;i<routes.size();++i){
        const auto& route=routes[i];
        if(!route.port&&(!route.inputId||route.inputId->empty()))continue;
        auto* element=xml.createNewChildElement("EchoRoute");
        element->setAttribute("row",static_cast<int>(i+1));
        element->setAttribute("input",juce::String(route.inputId.value_or("")));
        element->setAttribute("port",static_cast<int>(route.port.value_or(0)));
    }
    xml.setAttribute("echoMode",options.echoMode);
    xml.setAttribute("inputPort",static_cast<int>(options.midi.inputPort));xml.setAttribute("outputPort",static_cast<int>(options.midi.outputPort));
    xml.setAttribute("echo",options.midi.echo);xml.setAttribute("thru",options.midi.thru);
    xml.setAttribute("latencyAdjustment",options.midi.latencyAdjustmentMs);
    xml.setAttribute("persistLatency",options.persistLatency);
    xml.setAttribute("audioDevice",juce::String(options.audioDevice));
    xml.setAttribute("synthesizer",static_cast<int>(options.synthesizer));
    xml.setAttribute("soundFontPath",juce::String(options.soundFontPath));
    xml.setAttribute("sampleRate",options.rate);xml.setAttribute("bufferFrames",options.buffer);
    xml.setAttribute("voices",static_cast<int>(options.voices));
    settings.setValue("midi-performance-options",&xml);
}
std::unique_ptr<MetronomeOptionsDialog> metronomeOptionsDialog(
        void* ownerView,
        const MetronomeOptions& options,
        std::function<void(const MetronomeOptions&)> apply){
    auto window=std::make_unique<MetronomeOptionsWindow>(options);
    if(!window->show(ownerView,std::move(apply)))return {};
    return window;
}
std::unique_ptr<PerformanceOptionsDialog> performanceOptionsDialog(
        void* ownerView,
        const PerformanceOptions& options,
        std::vector<engine::MidiDevice> inputs,std::vector<engine::MidiDevice> outputs,
        std::vector<engine::MidiDevice> audioOutputs,const engine::AudioStats& stats,
        const juce::String& audioPath,bool canChangeAudio,std::function<void(const PerformanceOptions&)> apply,
        std::function<void(const std::string&)> failure){
    auto window=std::make_unique<PerformanceOptionsWindow>(options,std::move(inputs),std::move(outputs),
        std::move(audioOutputs),stats,audioPath.toStdString(),canChangeAudio,
        [](const char* caption){return TRANS(caption).toStdString();});
    if(!window->show(ownerView,
        [apply=std::move(apply),failure=std::move(failure)](PerformanceOptionsWindow::Result result){
            try{
                if(const auto* why=std::get_if<std::string>(&result))throw std::runtime_error(*why);
                if(apply)apply(std::get<PerformanceOptions>(result));
            }catch(const std::exception& error){if(failure)failure(error.what());}
        }))return {};
    return window;
}
std::unique_ptr<TransitionOptionsDialog> transitionOptionsDialog(void* ownerView,const TransitionOptions& options,
        const juce::StringArray& bridges,int bridgeId,std::function<void(TransitionOptions,int)> apply){
    std::vector<std::string> names;
    names.reserve(static_cast<std::size_t>(bridges.size()));
    for(const auto& bridge:bridges)names.push_back(bridge.toStdString());
    auto window=std::make_unique<TransitionOptionsWindow>(options,std::move(names),bridgeId,
        [](const char* caption){return TRANS(caption).toStdString();});
    if(!window->show(ownerView,std::move(apply)))return {};
    return window;
}
}
