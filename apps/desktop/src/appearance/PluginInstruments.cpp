#include "PluginInstruments.h"
#include "../playback/PluginRack.h"
#include "../appearance/ProducerLook.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace desktop {
namespace {
using namespace producer;
constexpr std::size_t maximumAssignments=64;
constexpr unsigned maximumBlock=8192;
constexpr std::size_t maximumStateBytes=16*1024*1024;
using Specs=std::map<std::uint32_t,PluginAssignment>;
using Formats=std::shared_ptr<juce::AudioPluginFormatManager>;

formats::Bytes encode(const Specs& assignments){
    if(assignments.empty())return {};
    juce::XmlElement root("PluginInstruments");
    root.setAttribute("version",1);
    for(const auto& [channel,entry]:assignments){
        auto* element=root.createNewChildElement("Assignment");
        element->setAttribute("pchannel",juce::String(channel));
        element->addChildElement(entry.description.createXml().release());
        if(entry.state.getSize()){
            auto* state=element->createNewChildElement("State");
            state->addTextElement(entry.state.toBase64Encoding());
        }
    }
    const auto text=root.toString(juce::XmlElement::TextFormat{}.singleLine()).toStdString();
    if(text.size()>maximumStateBytes)throw std::runtime_error("Plug-in state exceeds the Project size limit");
    return {text.begin(),text.end()};
}
Specs decode(formats::ByteView bytes){
    Specs result;
    if(bytes.empty())return result;
    if(bytes.size()>maximumStateBytes)throw std::runtime_error("Plug-in state exceeds the Project size limit");
    const auto root=juce::parseXML(juce::String::fromUTF8(reinterpret_cast<const char*>(bytes.data()),static_cast<int>(bytes.size())));
    if(!root||!root->hasTagName("PluginInstruments")||root->getIntAttribute("version")!=1)
        throw std::runtime_error("Invalid Project plug-in assignments");
    for(const auto* element:root->getChildWithTagNameIterator("Assignment")){
        const auto number=element->getStringAttribute("pchannel");
        const auto channel=number.containsOnly("0123456789")&&number.isNotEmpty()?number.getLargeIntValue():-1;
        const auto* description=element->getChildByName("PLUGIN");
        PluginAssignment entry{};
        if(channel<0||channel>=0xfffffffcu||!description||!entry.description.loadFromXml(*description)||
            !entry.description.isInstrument||result.size()>=maximumAssignments)
            throw std::runtime_error("Invalid Project plug-in assignment");
        entry.pchannel=static_cast<std::uint32_t>(channel);
        if(const auto* state=element->getChildByName("State"))
            if(!entry.state.fromBase64Encoding(state->getAllSubText()))
                throw std::runtime_error("Invalid Project plug-in state");
        if(!result.emplace(entry.pchannel,std::move(entry)).second)
            throw std::runtime_error("Duplicate plug-in PChannel");
    }
    return result;
}

using Loaded=std::function<void(std::shared_ptr<HostedInstrument>,std::string)>;
void loadVoice(const Formats& factory,PluginAssignment assignment,double rate,int frames,bool offline,Loaded done){
    auto description=assignment.description;
    if(description.pluginFormatName=="VST3"){
        const auto path=description.fileOrIdentifier;
        if(!juce::File::isAbsolutePath(path)||
            !juce::VST3PluginFormat{}.getDefaultLocationsToSearch().isFileInPath(juce::File(path),true)){
            done({},"The VST3 is outside the installed plug-in folders");
            return;
        }
    }
    if(description.pluginFormatName=="AudioUnit"&&!description.fileOrIdentifier.startsWith("AudioUnit:Synths/aumu,")){
        done({},"The Audio Unit instrument is not registered with macOS");
        return;
    }
    factory->createPluginInstanceAsync(description,rate,frames,
        [factory,assignment=std::move(assignment),offline,done=std::move(done)](auto instance,const auto& error) mutable{
            if(!instance){done({},error.toStdString());return;}
            std::shared_ptr<HostedInstrument> voice;
            try{
                voice=std::make_shared<HostedInstrument>(std::move(instance),offline);
                if(assignment.state.getSize())voice->processor().setStateInformation(assignment.state.getData(),
                    static_cast<int>(assignment.state.getSize()));
            }catch(const std::exception& e){done({},e.what());return;}
            catch(...){done({},"The instrument failed to initialise");return;}
            done(std::move(voice),{});
        });
}

struct AssignmentRow {std::uint32_t pchannel;juce::String text;};

class AssignmentWindow final : public juce::DocumentWindow,private juce::ListBoxModel {
public:
    explicit AssignmentWindow(juce::Component& owner)
        :DocumentWindow("Plug-in Instruments",juce::Colour(0xffc0c0c0),closeButton),list_("PChannel instruments",this){
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form_,false);
        form_.addAndMakeVisible(list_);
        form_.addAndMakeVisible(channelLabel_);
        form_.addAndMakeVisible(pluginLabel_);
        form_.addAndMakeVisible(channel_);
        form_.addAndMakeVisible(plugins_);
        for(auto* button:{&scan_,&assign_,&remove_,&edit_})form_.addAndMakeVisible(*button);
        form_.addAndMakeVisible(status_);
        list_.setTitle("PChannel assignments");
        channel_.setTitle("PChannel");
        channel_.setInputRestrictions(10,"0123456789");
        channel_.setText("1",false);
        plugins_.setTitle("Instrument");
        plugins_.setTextWhenNothingSelected("Select an installed AU or VST3 instrument");
        scan_.onClick=[this]{scan();};
        assign_.onClick=[this]{assign(channel_.getText().getLargeIntValue(),plugins_.getSelectedItemIndex());};
        remove_.onClick=[this]{if(auto row=selection())remove(*row);};
        edit_.onClick=[this]{if(auto row=selection())edit(*row);};
        centreAroundComponent(&owner,600,324);
        resized();
    }
    ~AssignmentWindow() override {list_.setModel(nullptr);clearContentComponent();}
    void closeButtonPressed() override {setVisible(false);}
    void resized() override{
        juce::DocumentWindow::resized();
        auto area=form_.getLocalBounds().reduced(12);
        list_.setBounds(area.removeFromTop(157));
        area.removeFromTop(12);
        auto labels=area.removeFromTop(18);
        channelLabel_.setBounds(labels.removeFromLeft(88));
        pluginLabel_.setBounds(labels);
        auto row=area.removeFromTop(24);
        channel_.setBounds(row.removeFromLeft(72));row.removeFromLeft(16);
        scan_.setBounds(row.removeFromRight(84));row.removeFromRight(8);
        plugins_.setBounds(row);
        area.removeFromTop(10);row=area.removeFromTop(25);
        assign_.setBounds(row.removeFromLeft(104));row.removeFromLeft(8);
        remove_.setBounds(row.removeFromLeft(104));row.removeFromLeft(8);
        edit_.setBounds(row.removeFromLeft(104));
        status_.setBounds(area);
    }
    void setPlugins(const std::vector<juce::PluginDescription>& choices){
        plugins_.clear(juce::dontSendNotification);
        for(std::size_t i=0;i<choices.size();++i)
            plugins_.addItem(choices[i].name+" ("+choices[i].pluginFormatName+")",static_cast<int>(i+1));
    }
    void update(std::vector<AssignmentRow> values,bool busy,bool editable,const juce::String& status){
        const auto channel=selection();
        rows_=std::move(values);
        list_.updateContent();
        if(channel){
            const auto found=std::find_if(rows_.begin(),rows_.end(),[&](const auto& row){return row.pchannel==*channel;});
            if(found==rows_.end())list_.deselectAllRows();
            else list_.selectRow(static_cast<int>(found-rows_.begin()),false,true);
        }
        scan_.setEnabled(!busy&&editable);assign_.setEnabled(!busy&&editable);
        remove_.setEnabled(!busy&&editable);edit_.setEnabled(!busy);
        if(status_.getText()!=status)status_.setText(status,juce::dontSendNotification);
    }
    std::function<void()> scan;
    std::function<void(juce::int64,int)> assign;
    std::function<void(std::uint32_t)> remove,edit;
private:
    juce::Component form_;
    juce::ListBox list_;
    juce::Label channelLabel_{"","PChannel"},pluginLabel_{"","Instrument"},status_;
    ProducerInsetTextEditor channel_;
    ProducerClassicComboBox plugins_;
    ProducerDialogButton scan_{"Scan"},assign_{"Assign"},remove_{"Remove"},edit_{"Open Editor"};
    std::vector<AssignmentRow> rows_;
    std::optional<std::uint32_t> selection() const {
        const auto index=list_.getSelectedRow();
        return juce::isPositiveAndBelow(index,static_cast<int>(rows_.size()))?std::optional(rows_[index].pchannel):std::nullopt;
    }
    int getNumRows() override{return static_cast<int>(rows_.size());}
    juce::String getNameForRow(int row) override {
        return juce::isPositiveAndBelow(row,static_cast<int>(rows_.size()))?rows_[row].text:juce::String{};
    }
    void selectedRowsChanged(int) override {
        if(auto channel=selection())channel_.setText(juce::String(std::uint64_t(*channel)+1),false);
    }
    void paintListBoxItem(int row,juce::Graphics& graphics,int width,int height,bool selected) override{
        if(!juce::isPositiveAndBelow(row,static_cast<int>(rows_.size())))return;
        graphics.fillAll(selected?juce::Colour(0xff0a246a):juce::Colours::white);
        graphics.setColour(selected?juce::Colours::white:juce::Colours::black);
        graphics.setFont(juce::FontOptions(13));
        graphics.drawFittedText(rows_[row].text,8,0,width-16,height,juce::Justification::centredLeft,1);
    }
};

class EditorWindow final : public juce::DocumentWindow {
public:
    EditorWindow(juce::Component& owner,juce::AudioProcessorEditor* editor,const juce::String& name,std::function<void()> closed)
        :DocumentWindow(name,juce::Colour(0xffc0c0c0),closeButton),closed_(std::move(closed)){
        setUsingNativeTitleBar(true);
        setContentOwned(editor,true);
        setResizable(editor->isResizable(),false);
        centreAroundComponent(&owner,getWidth(),getHeight());
        setVisible(true);
    }
    void closeButtonPressed() override {
        setVisible(false);
        clearContentComponent();
        closed_();
    }
private:
    std::function<void()> closed_;
};
}

struct PluginInstruments::Impl : std::enable_shared_from_this<Impl> {
    juce::Component& owner;
    engine::AudioPlayer& audio;
    std::function<bool()> canEdit;
    std::function<void(formats::Bytes)> save;
    std::function<void(std::string)> report;
    Formats factory=std::make_shared<juce::AudioPluginFormatManager>();
    Specs assignments;
    PluginRack::Voices voices;
    std::shared_ptr<PluginRack> rack;
    std::vector<juce::PluginDescription> choices;
    std::unique_ptr<AssignmentWindow> dialog;
    std::map<std::uint32_t,std::unique_ptr<EditorWindow>> editors;
    std::map<std::uint32_t,std::string> unavailable;
    std::vector<std::function<void()>> whenReady;
    std::uint64_t project=0;
    bool loading=false,editing=false,waitingToAttach=false,invalid=false;
    bool refreshNeeded=true,lastCanEdit=false,reportedFailure=false;
    juce::String status;

    Impl(juce::Component& parent,engine::AudioPlayer& player,std::function<bool()> editable,
        std::function<void(formats::Bytes)> store,std::function<void(std::string)> notice)
        :owner(parent),audio(player),canEdit(std::move(editable)),save(std::move(store)),report(std::move(notice)){
        factory->addFormat(std::make_unique<juce::VST3PluginFormat>());
        factory->addFormat(std::make_unique<juce::AudioUnitPluginFormat>());
    }
    ~Impl(){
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
        dialog->setVisible(true);dialog->toFront(true);
        refreshNeeded=true;refresh();
    }
    void scan(){
        if(!canEdit()||loading||editing)return;
        try{
            choices.clear();
            for(auto* format:factory->getFormats()){
                const auto candidates=format->searchPathsForPlugins(format->getDefaultLocationsToSearch(),true,true);
                for(const auto& candidate:candidates){
                    if(format->getName()=="AudioUnit"){
                        // Registered AU identifiers already carry their type.
                        // Loading an AUv3 to scan its metadata would block the message thread.
                        if(candidate.startsWith("AudioUnit:Synths/aumu,")){
                            juce::PluginDescription description;
                            description.fileOrIdentifier=candidate;
                            description.pluginFormatName=format->getName();
                            description.name=format->getNameOfPluginFromIdentifier(candidate);
                            description.isInstrument=true;
                            choices.push_back(std::move(description));
                        }
                        continue;
                    }
                    juce::OwnedArray<juce::PluginDescription> found;
                    format->findAllTypesForFile(found,candidate);
                    for(const auto* item:found)if(item->isInstrument)
                        if(std::none_of(choices.begin(),choices.end(),[item](const auto& prior){return prior.isDuplicateOf(*item);}))
                            choices.push_back(*item);
                }
            }
            std::sort(choices.begin(),choices.end(),[](const auto& a,const auto& b){
                const auto name=a.name.compareIgnoreCase(b.name);
                return name?name<0:a.pluginFormatName<b.pluginFormatName;
            });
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
        loadVoice(factory,std::move(assignment),sampleRate,static_cast<int>(block),offline,std::move(done));
    }
    void restore(formats::ByteView bytes){
        ++project;
        whenReady.clear();
        editors.clear();
        attach({});
        voices.clear();assignments.clear();unavailable.clear();status.clear();
        loading=editing=waitingToAttach=invalid=false;
        refreshNeeded=true;
        try{assignments=decode(bytes);}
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
        save(encode(snapshot));
        assignments=std::move(snapshot);
    }
    void apply(Specs next,PluginRack::Voices nextVoices,std::uint32_t channel){
        const auto data=encode(next);
        const auto previous=voices;
        attach(nextVoices);
        try{save(data);}
        catch(...){attach(previous);throw;}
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
        if(assignments.size()==maximumAssignments&&!assignments.contains(channel)){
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
        if(const auto current=editors.find(channel);current!=editors.end()&&current->second->isVisible()){
            current->second->toFront(true);return;
        }
        const auto found=voices.find(channel);
        if(found==voices.end()){
            if(const auto entry=unavailable.find(channel);entry!=unavailable.end())notice(entry->second);
            return;
        }
        try {
            auto& processor=found->second->processor();
            auto* editor=processor.hasEditor()?processor.createEditorAndMakeActive():nullptr;
            if(!editor)editor=new juce::GenericAudioProcessorEditor(processor);
            editors[channel]=std::make_unique<EditorWindow>(owner,editor,assignments.at(channel).description.name,[this]{
                try{store();}catch(const std::exception& e){notice(e.what());}
            });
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
            loadVoice(formats,std::move(spec),rate,maximumBlock,true,[self=shared_from_this(),channel,name](auto voice,auto error){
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

PluginInstruments::PluginInstruments(juce::Component& owner,engine::AudioPlayer& audio,std::function<bool()> canEdit,
    std::function<void(formats::Bytes)> save,std::function<void(std::string)> report)
    :impl_(std::make_shared<Impl>(owner,audio,std::move(canEdit),std::move(save),std::move(report))){}
PluginInstruments::~PluginInstruments()=default;
void PluginInstruments::show(){impl_->show();}
void PluginInstruments::restore(formats::ByteView bytes){impl_->restore(bytes);}
void PluginInstruments::store(){impl_->store();}
void PluginInstruments::poll(){impl_->poll();}
void PluginInstruments::prepareExport(double rate,ExportReady done){impl_->prepareExport(rate,std::move(done));}
bool PluginInstruments::ready() const noexcept{return !impl_->loading;}
}
