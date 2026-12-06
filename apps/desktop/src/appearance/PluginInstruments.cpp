#include "PluginInstruments.h"
#include "../playback/PluginRack.h"
#include "AudioUnitEditor.h"
#include "NativeAppKitWindow.h"
#include "NativePluginAssignmentsWindow.h"
#include "PluginParameterEditor.h"
#include "Vst3Editor.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace desktop {
namespace {
using namespace producer;
constexpr unsigned maximumBlock=8192;
using Specs=PluginAssignments;
using Formats=PluginFormats;
using Loaded=PluginLoaded;

struct AssignmentRow {std::uint32_t pchannel;juce::String text;};


class AssignmentWindow final {
public:
    explicit AssignmentWindow(void* owner)
        : native_(owner, NativeAppKitWindow::centredContentBounds(owner, {
              NativePluginAssignmentsWindow::width, NativePluginAssignmentsWindow::height}), {
            [this] { scan(); },
            [this](std::int64_t channel, int plugin) { assign(channel, plugin); },
            [this](std::uint32_t channel) { remove(channel); },
            [this](std::uint32_t channel) { edit(channel); }
        }) {}

    bool isVisible() const { return native_.isVisible(); }
    void showAssignment() { native_.show(); }
    void focusEditorButton() { native_.focusEditorButton(); }

    bool snapshot(const juce::File& file) const {
        return isVisible() && file.getParentDirectory().createDirectory()
            && native_.snapshot(file.getFullPathName().toRawUTF8());
    }

    void setPlugins(const std::vector<juce::PluginDescription>& choices) {
        std::vector<std::string> captions;
        captions.reserve(choices.size());
        for (const auto& plugin : choices)
            captions.push_back((plugin.name + " (" + plugin.pluginFormatName + ")").toStdString());
        native_.setPlugins(std::move(captions));
    }

    void update(std::vector<AssignmentRow> values, bool busy, bool editable, const juce::String& status) {
        std::vector<NativePluginAssignmentsWindow::Row> rows;
        rows.reserve(values.size());
        for (const auto& entry : values)
            rows.push_back({entry.pchannel, entry.text.toStdString()});
        native_.update(std::move(rows), busy, editable, status.toStdString());
    }

    std::function<void()> scan;
    std::function<void(juce::int64, int)> assign;
    std::function<void(std::uint32_t)> remove, edit;

private:
    NativePluginAssignmentsWindow native_;
};

class EditorWindow final {
public:
    EditorWindow(void* owner, juce::AudioProcessor& processor, const juce::String& name,
                 std::function<void()> closed)
        : editor_(processor, owner, [owner](sequence::Rect size) {
              return NativeAppKitWindow::centredContentBounds(owner, {size.width, size.height});
          }, name.toStdString(), std::move(closed)) {}

    bool isVisible() const { return editor_.isVisible(); }
    void raiseEditor() { editor_.raise(); }
    bool snapshotParameters(const juce::File& file) const {
        return isVisible() && file.getParentDirectory().createDirectory()
            && editor_.snapshot(file.getFullPathName().toRawUTF8());
    }

private:
    PluginParameterEditor editor_;
};
}

struct PluginInstruments::Impl : std::enable_shared_from_this<Impl> {
    void* owner;
    engine::AudioPlayer& audio;
    std::function<bool()> canEdit;
    std::function<void(formats::Bytes)> save;
    std::function<void(std::string)> report;
    Formats factory=makePluginFormats();
    Specs assignments;
    PluginRack::Voices voices;
    std::shared_ptr<PluginRack> rack;
    std::vector<juce::PluginDescription> choices;
    std::unique_ptr<AssignmentWindow> dialog;
    std::map<std::uint32_t,std::unique_ptr<EditorWindow>> editors;
    std::map<std::uint32_t,std::unique_ptr<AudioUnitCocoaEditor>> audioUnitEditors;
    std::map<std::uint32_t,std::unique_ptr<Vst3Editor>> vst3Editors;
    std::map<std::uint32_t,std::string> unavailable;
    std::vector<std::function<void()>> whenReady;
    std::uint64_t project=0;
    bool loading=false,editing=false,waitingToAttach=false,invalid=false;
    bool refreshNeeded=true,lastCanEdit=false,reportedFailure=false;
    juce::String status;

    Impl(void* parent,engine::AudioPlayer& player,std::function<bool()> editable,
        std::function<void(formats::Bytes)> store,std::function<void(std::string)> notice)
        :owner(parent),audio(player),canEdit(std::move(editable)),save(std::move(store)),report(std::move(notice)){}
    ~Impl(){
        audioUnitEditors.clear();
        vst3Editors.clear();
        editors.clear();
        audio.setInstrumentRack(nullptr);
    }
    void refresh(){
        if(!dialog||!dialog->isVisible())return;
        const auto editable=canEdit();
        if(!refreshNeeded&&editable==lastCanEdit)return;
        refreshNeeded=false;lastCanEdit=editable;
        std::vector<AssignmentRow> rows;
        for(const auto& [channel,spec]:assignments){
            auto text=juce::String(std::uint64_t(channel)+1)+"   "+spec.description.name+" ("+spec.description.pluginFormatName+")";
            if(const auto entry=unavailable.find(channel);entry!=unavailable.end())text+=" — Unavailable";
            rows.push_back({channel,text});
        }
        auto message=status;
        if(loading)message="Loading Project instruments…";
        else if(editing)message="Opening instrument…";
        else if(!editable)message="Stop playback or capture to change assignments.";
        else if(message.isEmpty()&&choices.empty())message="Scan for installed VST3 and Audio Unit instruments.";
        dialog->update(std::move(rows),loading||editing,editable,message);
    }
    void notice(const std::string& text){
        status=juce::String(text);refreshNeeded=true;refresh();
        report(text);
    }
    void show(){
        if(!dialog){
            dialog=std::make_unique<AssignmentWindow>(owner);
            dialog->scan=[this]{scan();};
            dialog->assign=[this](auto channel,auto index){assign(channel,index);};
            dialog->remove=[this](auto channel){remove(channel);};
            dialog->edit=[this](auto channel){edit(channel);};
        }
        dialog->showAssignment();
        refreshNeeded=true;refresh();
    }
    void scan(){
        if(!canEdit()||loading||editing)return;
        try{
            scanInstalledInstruments(factory, choices);
            dialog->setPlugins(choices);
            status=juce::String(choices.size())+" instruments found";
            refreshNeeded=true;refresh();
        }catch(const std::exception& e){notice(e.what());}
    }
    void attach(const PluginRack::Voices& next){
        auto nextRack=next.empty()?nullptr:std::make_shared<PluginRack>(next);
        audio.setInstrumentRack(nextRack);
        rack=std::move(nextRack);reportedFailure=false;
    }
    void load(PluginAssignment assignment,bool offline,double rate,Loaded done){
        const auto stats=audio.stats();
        const auto sampleRate=rate>0?rate:stats.sampleRate>0?stats.sampleRate:48000;
        const auto block=offline?maximumBlock:std::max(1u,stats.bufferFrames);
        loadPluginVoice(factory,std::move(assignment),sampleRate,static_cast<int>(block),offline,std::move(done));
    }
    void restore(formats::ByteView bytes){
        ++project;
        whenReady.clear();
        audioUnitEditors.clear();
        vst3Editors.clear();
        editors.clear();
        attach({});
        voices.clear();assignments.clear();unavailable.clear();status.clear();
        loading=editing=waitingToAttach=invalid=false;
        refreshNeeded=true;
        try{assignments=decodePluginAssignments(bytes);}
        catch(const std::exception& e){invalid=true;notice(e.what());return;}
        if(!assignments.empty()){
            loading=true;
            restoreNext(assignments.begin()->first,project);
        }
        refresh();
    }
    void restoreNext(std::uint32_t channel,std::uint64_t revision){
        load(assignments.at(channel),false,0,[weak=weak_from_this(),channel,revision](auto voice,auto error){
            auto self=weak.lock();
            if(!self||self->project!=revision)return;
            if(voice)self->voices.emplace(channel,std::move(voice));
            else self->unavailable.emplace(channel,error.empty()?"Instrument could not be opened":std::move(error));
            const auto next=self->assignments.upper_bound(channel);
            if(next!=self->assignments.end())self->restoreNext(next->first,revision);
            else {
                self->waitingToAttach=true;
                self->poll();
            }
        });
    }
    void poll(){
        if(waitingToAttach&&canEdit()){
            waitingToAttach=false;loading=false;
            try{attach(voices);}
            catch(const std::exception& e){
                for(const auto& [channel,voice]:voices){(void)voice;unavailable[channel]=e.what();}
                voices.clear();notice(e.what());
            }
            if(!unavailable.empty()){
                const auto& [channel,reason]=*unavailable.begin();
                notice(assignments.at(channel).description.name.toStdString()+": "+reason);
            }
            refreshNeeded=true;
            auto pending=std::move(whenReady);
            whenReady.clear();
            for(auto& run:pending)run();
        }
        if(rack&&rack->failed()&&!reportedFailure){
            reportedFailure=true;
            notice("A plug-in failed during processing.");
        }
        refresh();
    }
    void capture(Specs& snapshot){
        audio.withAudioPaused([&]{
            for(auto& [channel,spec]:snapshot){
                const auto found=voices.find(channel);
                if(found!=voices.end())found->second->processor().getStateInformation(spec.state);
            }
        });
    }
    void store(){
        if(invalid||loading||editing||assignments.empty())return;
        auto snapshot=assignments;
        capture(snapshot);
        save(encodePluginAssignments(snapshot));
        assignments=std::move(snapshot);
    }
    void apply(Specs next,PluginRack::Voices nextVoices,std::uint32_t channel){
        const auto data=encodePluginAssignments(next);
        const auto previous=voices;
        attach(nextVoices);
        try{save(data);}
        catch(...){attach(previous);throw;}
        audioUnitEditors.erase(channel);
        vst3Editors.erase(channel);
        editors.erase(channel);
        voices=std::move(nextVoices);assignments=std::move(next);
        unavailable.erase(channel);invalid=false;status.clear();
        refreshNeeded=true;refresh();
    }
    void assign(juce::int64 number,int index){
        if(!canEdit()||loading||editing)return;
        if(number<1||number>0xfffffffcu){notice("Enter a valid PChannel number");return;}
        if(!juce::isPositiveAndBelow(index,static_cast<int>(choices.size()))){notice("Choose an instrument");return;}
        const auto channel=static_cast<std::uint32_t>(number-1);
        if(assignments.size()==maximumPluginAssignments&&!assignments.contains(channel)){
            notice("This Project already has 64 plug-in instruments");return;
        }
        const auto revision=project;
        PluginAssignment entry{channel,choices[index],{}};
        editing=true;refreshNeeded=true;refresh();
        load(entry,false,0,[weak=weak_from_this(),revision,entry,channel](auto voice,auto error) mutable{
            auto self=weak.lock();
            if(!self||self->project!=revision)return;
            self->editing=false;self->refreshNeeded=true;
            if(!voice){self->notice(error.empty()?"The instrument could not be opened":error);return;}
            if(!self->canEdit()){self->notice("Stop playback or capture before changing instruments.");return;}
            try{
                auto next=self->assignments;
                self->capture(next);
                voice->processor().fillInPluginDescription(entry.description);
                voice->processor().getStateInformation(entry.state);
                next.insert_or_assign(channel,std::move(entry));
                auto nextVoices=self->voices;
                nextVoices.insert_or_assign(channel,std::move(voice));
                self->apply(std::move(next),std::move(nextVoices),channel);
            }catch(const std::exception& e){self->notice(e.what());}
        });
    }
    void remove(std::uint32_t channel){
        if(!canEdit()||loading||editing)return;
        try{
            auto next=assignments;next.erase(channel);capture(next);
            auto nextVoices=voices;nextVoices.erase(channel);
            apply(std::move(next),std::move(nextVoices),channel);
        }catch(const std::exception& e){notice(e.what());}
    }
    void edit(std::uint32_t channel){
        if (const auto current = audioUnitEditors.find(channel); current != audioUnitEditors.end()) {
            if (current->second->raiseIfVisible()) return;
            audioUnitEditors.erase(current);
        }
        if (const auto current = vst3Editors.find(channel); current != vst3Editors.end()) {
            if (current->second->raiseIfVisible()) return;
            vst3Editors.erase(current);
        }
        if(const auto current=editors.find(channel);current!=editors.end()&&current->second->isVisible()){
            current->second->raiseEditor();return;
        }
        const auto found=voices.find(channel);
        if(found==voices.end()){
            if(const auto entry=unavailable.find(channel);entry!=unavailable.end())notice(entry->second);
            return;
        }
        try {
            auto& processor=found->second->processor();
            const auto& description=assignments.at(channel).description;
            const auto& name=description.name;
            auto closed=[this]{
                try{store();}catch(const std::exception& e){notice(e.what());}
                if(dialog)dialog->focusEditorButton();
            };
            if (description.pluginFormatName == "AudioUnit") {
                auto fallback = [weak = weak_from_this(), channel, revision = project, closed] {
                    const auto self = weak.lock();
                    if (!self || self->project != revision) return;
                    const auto voice = self->voices.find(channel);
                    if (voice == self->voices.end()) return;
                    self->audioUnitEditors.erase(channel);
                    try {
                        self->editors[channel] = std::make_unique<EditorWindow>(self->owner,
                            voice->second->processor(), self->assignments.at(channel).description.name, closed);
                    } catch (const std::exception& e) {
                        self->notice(e.what());
                    }
                };
                if (auto native = AudioUnitCocoaEditor::open(processor, owner,
                                                           name.toStdString(), closed, fallback)) {
                    audioUnitEditors[channel] = std::move(native);
                    return;
                }
                fallback();
                return;
            }
            if (auto native = Vst3Editor::open(processor, owner, name.toStdString(), closed)) {
                vst3Editors[channel] = std::move(native);
                return;
            }
            editors[channel] = std::make_unique<EditorWindow>(owner, processor, name, std::move(closed));
        }catch(const std::exception& e){notice(e.what());}
    }
    struct OfflineLoad : std::enable_shared_from_this<OfflineLoad>{
        Formats formats;
        double rate;
        std::vector<PluginAssignment> queue;
        PluginRack::Voices voices;
        ExportReady done;
        void next(){
            if(queue.empty()){
                try{
                    auto rack=std::make_shared<PluginRack>(std::move(voices));
                    rack->prepare(rate,maximumBlock);
                    done(std::move(rack),{});
                }catch(const std::exception& e){done({},e.what());}
                return;
            }
            auto spec=std::move(queue.back());queue.pop_back();
            const auto channel=spec.pchannel;
            const auto name=spec.description.name.toStdString();
            loadPluginVoice(formats,std::move(spec),rate,maximumBlock,true,[self=shared_from_this(),channel,name](auto voice,auto error){
                if(!voice){self->done({},name+": "+error);return;}
                self->voices.emplace(channel,std::move(voice));
                self->next();
            });
        }
    };
    void prepareExport(double rate,ExportReady done){
        if(!std::isfinite(rate)||rate<8000||rate>384000||rate!=std::floor(rate)){
            done({},"Audio export requires an integer sample rate from 8000 to 384000 Hz");
            return;
        }
        if(loading){
            whenReady.push_back([weak=weak_from_this(),rate,done=std::move(done)]() mutable{
                if(auto self=weak.lock())self->prepareExport(rate,std::move(done));
            });
            return;
        }
        if(voices.empty()){done({},{});return;}
        std::shared_ptr<OfflineLoad> offline;
        try{
            auto snapshot=assignments;
            capture(snapshot);
            offline=std::make_shared<OfflineLoad>();
            offline->formats=factory;offline->rate=rate;
            for(auto& [channel,spec]:snapshot)if(voices.contains(channel))offline->queue.push_back(std::move(spec));
        }catch(const std::exception& e){done({},e.what());return;}
        offline->done=std::move(done);
        offline->next();
    }
};

PluginInstruments::PluginInstruments(void* owner,engine::AudioPlayer& audio,std::function<bool()> canEdit,
    std::function<void(formats::Bytes)> save,std::function<void(std::string)> report)
    :impl_(std::make_shared<Impl>(owner,audio,std::move(canEdit),std::move(save),std::move(report))){}
PluginInstruments::~PluginInstruments()=default;
void PluginInstruments::show(){impl_->show();}
void PluginInstruments::restore(formats::ByteView bytes){impl_->restore(bytes);}
void PluginInstruments::store(){impl_->store();}
void PluginInstruments::poll(){impl_->poll();}
void PluginInstruments::prepareExport(double rate,ExportReady done){impl_->prepareExport(rate,std::move(done));}
bool PluginInstruments::ready() const noexcept{return !impl_->loading;}
bool PluginInstruments::snapshotAssignment(const juce::File& file) const {
    return impl_->dialog && impl_->dialog->snapshot(file);
}

bool PluginInstruments::snapshotParameters(const juce::File& file) const {
    return std::any_of(impl_->editors.begin(), impl_->editors.end(), [&](const auto& entry) {
        return entry.second->snapshotParameters(file);
    });
}
}
