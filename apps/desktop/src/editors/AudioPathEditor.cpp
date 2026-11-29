#include "../appearance/ProducerLook.h"
#include "AudioPathEditor.h"
#include "../appearance/ReskiaRaster.h"
#include "../appearance/ReskiaDragImage.h"
#include <producer/formats/directmusic.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <stdexcept>

namespace dm=producer::formats::directmusic;
using producer::formats::Chunk;
namespace {
std::int64_t integer(juce::String value,std::int64_t low,std::int64_t high) {
    const auto input=value.trim().toStdString();std::int64_t number=0;
    const auto end=input.data()+input.size();
    const auto parsed=std::from_chars(input.data(),end,number);
    if(parsed.ec!=std::errc{}||parsed.ptr!=end||number<low||number>high)
        throw std::runtime_error("Enter a whole number within the field's range");
    return number;
}
juce::String channels(std::uint32_t base,std::uint32_t count) {
    const auto first=juce::String(static_cast<juce::int64>(base)+1);
    return count==1?first:first+"–"+juce::String(static_cast<juce::int64>(base)+count);
}
enum MixColumn { mixGroupColumn=1,busColumn,bufferColumn,effectsColumn };
constexpr int aecItem=1,fileOutputItem=6,wavesItem=10;
constexpr std::array paletteNames{"AEC","Chorus","Compressor","Distortion","Echo","FileOutput","Flanger",
    "Gargle","ParamEq","WavesReverb"};
bool availableEffect(int item) {return item==fileOutputItem||item==wavesItem;}
juce::String typeName(const dm::AudioPathEffect& effect) {
    if(effect.classId==dm::fileOutputClass)return "FileOutput";
    if(effect.classId==dm::wavesReverbClass)return "Waves Reverb";
    if(effect.classId==dm::audioSendClass)return "Send";
    return "Unsupported effect";
}
constexpr std::uint32_t effectColour=0xff000080;

template <typename List>
class AudioPathList : public List {
public:
    using List::List;
private:
    void paint(juce::Graphics& output) override {
        desktop::paintEditorRegion(output, this->getLocalBounds(), "AudioPath list background",
                                   [this](juce::Graphics& g) { List::paint(g); });
    }
};

class AudioPathPaletteList final : public AudioPathList<juce::ListBox> {
public:
    using AudioPathList::AudioPathList;
    juce::ScaledImage takeDragImage() { return std::exchange(dragImage, {}); }

private:
    juce::ScaledImage createSnapshotOfRows(const juce::SparseSet<int>& rows, int& x, int& y) override {
        dragImage = {};
        if (desktop::useReskiaDragImages() && rows.size() == 1) {
            if (auto* content = getViewport()->getViewedComponent()) {
                const auto bounds = getRowPosition(rows[0], true).getIntersection(getViewport()->getBounds());
                const auto image = desktop::makeReskiaDragImage(*content, content->getLocalArea(this, bounds),
                                                               0.6f, "AudioPath palette drag");
                if (image.getImage().isValid()) {
                    x = bounds.getX();
                    y = bounds.getY();
                    dragImage = image;
                    return image;
                }
            }
        }
        return ListBox::createSnapshotOfRows(rows, x, y);
    }

    juce::ScaledImage dragImage;
};

class InsertAudioPathEffectDialog final : public juce::DialogWindow {
    class FieldLabel final : public juce::Label {
    public:
        using Label::Label;
    private:
        void paint(juce::Graphics& output) override {
            desktop::paintClassicControl(output, getLocalBounds(), "AudioPath insert effect labels",
                                         [this](juce::Graphics& g) { Label::paint(g); });
        }
    };
public:
    InsertAudioPathEffectDialog(juce::Component& owner,int candidate,const std::vector<dm::AudioPathEffect>& effects)
        : DialogWindow("Insert New Effect",juce::Colour(0xffeeeeee),false,false) {
        setAssociatedComponent(&owner);
        setUsingNativeTitleBar(true);
        for(auto* label:{&typeLabel_,&nameLabel_}){
            label->setFont(juce::FontOptions(11.0f));
            label->setBorderSize({});
            label->setColour(juce::Label::textColourId,juce::Colours::black);
        }
        for(std::size_t i=0;i<paletteNames.size();++i){
            const auto item=static_cast<int>(i)+1;
            const juce::String name=paletteNames[i];
            type_.addItem(name+" : "+name,item);
            type_.setItemEnabled(item,availableEffect(item));
        }
        type_.setTitle("Base on existing effect");
        type_.setSelectedId(candidate,juce::dontSendNotification);
        name_.setTitle("Instance name");
        name_.setFont(juce::FontOptions(11.0f));
        name_.setInputRestrictions(255);
        name_.setColour(juce::TextEditor::backgroundColourId,juce::Colours::white);
        name_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        const auto fileName=nextName(fileOutputItem,effects);
        const auto wavesName=nextName(wavesItem,effects);
        const auto update=[this,fileName,wavesName]{
            const auto item=type_.getSelectedId();
            name_.setText(item==fileOutputItem?fileName:item==wavesItem?wavesName:juce::String{},false);
            name_.setEnabled(availableEffect(item));
            ok_.setEnabled(availableEffect(item));
        };
        type_.onChange=update;
        update();
        ok_.onClick=[this]{exitModalState(1);};
        ok_.isDefault=[this]{return ok_.isEnabled()&&!cancel_.hasKeyboardFocus(false);};
        cancel_.onClick=[this]{closeButtonPressed();};
        cancel_.isDefault=[this]{return cancel_.hasKeyboardFocus(false);};
        name_.onReturnKey=[this]{if(ok_.isEnabled())exitModalState(1);};
        name_.onEscapeKey=[this]{closeButtonPressed();};
        for(auto* component:std::initializer_list<juce::Component*>{&typeLabel_,&type_,&nameLabel_,&name_,&ok_,&cancel_})
            form_.addAndMakeVisible(*component);
        typeLabel_.setBounds(13,9,253,17);
        type_.setBounds(13,28,255,19);
        nameLabel_.setBounds(13,54,170,17);
        name_.setBounds(13,75,162,19);
        ok_.setBounds(13,119,74,23);
        cancel_.setBounds(196,119,74,23);
        form_.setSize(282,154);
        setContentNonOwned(&form_,true);
        centreAroundComponent(owner.getTopLevelComponent(),getWidth(),getHeight());
        desktop::addAppOwnedWindowToDesktop(*this, "Insert AudioPath effect");
    }
    ~InsertAudioPathEffectDialog() override {clearContentComponent();}
    int item() const {return type_.getSelectedId();}
    juce::String instanceName() const {return name_.getText().trim();}
    void focusChoice() {type_.grabKeyboardFocus();}

private:
    void paint(juce::Graphics& output) override {
        desktop::paintClassicControl(output, getLocalBounds(), "AudioPath insert effect background",
                                     [this](juce::Graphics& g) { DialogWindow::paint(g); });
    }
    static juce::String nextName(int item,const std::vector<dm::AudioPathEffect>& effects) {
        const juce::String base=paletteNames[static_cast<std::size_t>(item-1)];
        for(std::size_t index=1;;++index){
            const auto name=base+juce::String(index);
            if(std::none_of(effects.begin(),effects.end(),[&](const auto& effect){return effect.name==name.toStdString();}))
                return name;
        }
    }
    void closeButtonPressed() override {exitModalState(0);}
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey){closeButtonPressed();return true;}
        if(key==juce::KeyPress::returnKey){
            if(cancel_.hasKeyboardFocus(false))closeButtonPressed();
            else if(ok_.isEnabled())exitModalState(1);
            return true;
        }
        return DialogWindow::keyPressed(key);
    }
    juce::Component form_;
    FieldLabel typeLabel_{"","Base on existing effect:"},nameLabel_{"","Instance name:"};
    ProducerListComboBox type_{12,7};
    ProducerInsetTextEditor name_;
    ProducerDialogButton ok_{"OK"},cancel_{"Cancel"};
};

juce::String busLabel(std::uint32_t bus) {
    switch(bus){
    case dm::audioBusLeft:return "Left";
    case dm::audioBusRight:return "Right";
    case dm::audioBusReverbSend:return "Reverb Send";
    case dm::audioBusChorusSend:return "Chorus Send";
    default:return "Bus "+juce::String(bus);
    }
}
class AudioPathBusDialog final : public ProducerAlertWindow {
    enum BusChoice { mono,stereo,reverb,chorus,left,right };
    class BusList final : private juce::ListBoxModel {
    public:
        explicit BusList(const char* title):view(title,this){
            view.setTitle(title);
            view.setRowHeight(21);
            view.setColour(juce::ListBox::backgroundColourId,juce::Colours::white);
        }
        ~BusList() override {view.setModel(nullptr);}
        AudioPathList<juce::ListBox> view;
        juce::StringArray names;
        std::function<void()> selectionChanged;
        bool availableList=false;
    private:
        int getNumRows() override {return names.size();}
        juce::String getNameForRow(int row) override {return names[row];}
        bool unavailable(int row) const noexcept {return availableList&&(row==reverb||row==chorus);}
        juce::String getTooltipForRow(int row) override {
            return unavailable(row)?"This synth bus is unavailable on macOS":juce::String{};
        }
        void selectedRowsChanged(int) override {if(selectionChanged)selectionChanged();}
        void paintListBoxItem(int row,juce::Graphics& output,int w,int h,bool selected) override {
            if(!juce::isPositiveAndBelow(row,names.size()))return;
            desktop::paintEditorRegion(output, {0, 0, w, h}, "AudioPath bus dialog rows", [&](juce::Graphics& g) {
                if(selected)g.fillAll(juce::Colour(effectColour));
                g.setColour(selected?juce::Colours::white:unavailable(row)?juce::Colours::dimgrey:juce::Colours::black);
                g.setFont(juce::FontOptions(13));
                g.drawText(getNameForRow(row),5,0,w-10,h,juce::Justification::centredLeft,true);
            });
        }
    };
public:
    AudioPathBusDialog(juce::Component& owner,const dm::AudioPathBuffer& buffer)
        :ProducerAlertWindow("Add/Remove Buses",{},juce::MessageBoxIconType::NoIcon,&owner),
         originalChannels_(buffer.channels),initial_(dm::audioPathInputBuses(buffer)),buses_(initial_),channels_(buffer.channels) {
        setLookAndFeel(&owner.getLookAndFeel());
        form_.setSize(406,185);
        for(auto* child:std::initializer_list<juce::Component*>{&available_.view,&used_.view,&availableLabel_,&usedLabel_,
            &add_,&remove_,&reset_})form_.addAndMakeVisible(child);
        availableLabel_.setBounds(0,0,148,22);
        usedLabel_.setBounds(258,0,148,22);
        available_.view.setBounds(0,23,148,156);
        used_.view.setBounds(258,23,148,156);
        add_.setBounds(155,43,96,24);
        remove_.setBounds(155,74,96,24);
        reset_.setBounds(155,155,96,24);
        available_.availableList=true;
        available_.names={"Mono","Stereo (L+R)","Reverb Send","Chorus Send","Left","Right"};
        available_.view.updateContent();
        available_.view.selectRow(mono);
        available_.selectionChanged=used_.selectionChanged=[this]{updateButtons();};
        add_.onClick=[this]{addBus();};
        remove_.onClick=[this]{
            const auto row=used_.view.getSelectedRow();
            if(row<0)return;
            buses_.erase(buses_.begin()+row);
            refreshList();
        };
        reset_.onClick=[this]{
            channels_=originalChannels_;
            buses_={dm::audioBusLeft};
            if(channels_==2)buses_.push_back(dm::audioBusRight);
            refreshList();
        };
        addCustomComponent(&form_);
        addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
        addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        refreshList();
    }
    ~AudioPathBusDialog() override {removeCustomComponent(0);}
    unsigned channels() const noexcept {return channels_;}
    const std::vector<std::uint32_t>& buses() const noexcept {return buses_;}
private:
    juce::Component form_;
    BusList available_{"Buses available from synth"},used_{"Buses in use"};
    juce::Label availableLabel_{"","Buses available from synth:"},usedLabel_{"","Buses in use:"};
    ProducerDialogButton add_{"Add >>"},remove_{"<< Remove"},reset_{"Reset"};
    unsigned originalChannels_;
    std::vector<std::uint32_t> initial_,buses_;
    unsigned channels_;
    bool canAdd(int row) const {
        if(row==mono||row==stereo)return buses_.empty();
        if((row!=left&&row!=right)||buses_.size()>=2)return false;
        const auto bus=row==left?dm::audioBusLeft:dm::audioBusRight;
        return std::find(buses_.begin(),buses_.end(),bus)==buses_.end();
    }
    void addBus(){
        const auto row=available_.view.getSelectedRow();
        if(!canAdd(row))return;
        channels_=row==mono?1:2;
        if(row==mono||row==stereo||row==left)buses_.push_back(dm::audioBusLeft);
        if(row==stereo||row==right)buses_.push_back(dm::audioBusRight);
        refreshList();
    }
    void refreshList(){
        used_.names.clear();
        for(auto bus:buses_)used_.names.add(channels_==1&&bus==dm::audioBusLeft?"Mono":busLabel(bus));
        used_.view.deselectAllRows();
        used_.view.updateContent();
        if(!buses_.empty())used_.view.selectRow(0);
        updateButtons();
    }
    void updateButtons(){
        add_.setEnabled(canAdd(available_.view.getSelectedRow()));
        remove_.setEnabled(used_.view.getSelectedRow()>=0);
        const bool unchanged=channels_==originalChannels_&&buses_==initial_;
        getButton("OK")->setEnabled(unchanged||dm::validAudioPathInputBuses(channels_,buses_));
    }
};
}
class AudioPathEditor::EffectPalette final : private juce::ListBoxModel {
public:
    explicit EffectPalette(AudioPathEditor& editor):owner_(editor),list("Effect Palette",this) {
        list.setTitle("Effect Palette");
        list.setRowHeight(21);
        list.setColour(juce::ListBox::backgroundColourId,juce::Colours::white);
    }
    ~EffectPalette() override{list.setModel(nullptr);}
private:
    AudioPathEditor& owner_;
public:
    AudioPathPaletteList list;
private:
    int getNumRows() override{return static_cast<int>(paletteNames.size());}
    juce::String getNameForRow(int row) override{return paletteNames[static_cast<std::size_t>(row)];}
    juce::String getTooltipForRow(int row) override {
        return availableEffect(row+1)?"Drag to a buffer's Effects List": "This effect is unavailable for insertion";
    }
    void paintListBoxItem(int row,juce::Graphics& output,int w,int h,bool selected) override {
        if(row<0||row>=getNumRows())return;
        desktop::paintEditorRegion(output, {0, 0, w, h}, "AudioPath effect palette rows", [&](juce::Graphics& g) {
            if(selected)g.fillAll(juce::Colour(effectColour));
            g.setColour(selected?juce::Colours::white:availableEffect(row+1)?juce::Colours::black:juce::Colours::dimgrey);
            g.setFont(juce::FontOptions(12));
            g.drawText(getNameForRow(row),5,0,w-10,h,juce::Justification::centredLeft,true);
        });
    }
    juce::var getDragSourceDescription(const juce::SparseSet<int>& rows) override {
        if(rows.size()==1&&availableEffect(rows[0]+1))return "AudioPathPalette:"+juce::String(rows[0]+1);
        return {};
    }
    void listBoxItemDoubleClicked(int row,const juce::MouseEvent&) override {
        if(availableEffect(row+1))owner_.insertEffect(row+1);
    }
    void returnKeyPressed(int row) override {
        if(availableEffect(row+1))owner_.insertEffect(row+1);
    }
};

void AudioPathEditor::dragOperationStarted(const juce::DragAndDropTarget::SourceDetails& details) {
    if (auto* list = dynamic_cast<AudioPathPaletteList*>(details.sourceComponent.get())) {
        const auto image = list->takeDragImage();
        auto& desktopInstance = juce::Desktop::getInstance();
        if (image.getImage().isValid() && desktopInstance.getNumDraggingMouseSources() == 1) {
            if (auto* input = desktopInstance.getDraggingMouseSource(0))
                desktop::presentReskiaDragImage(*list, details.description, image, *input, "AudioPath palette drag window");
        }
    }
}

class AudioPathEditor::MixTable final : private juce::TableListBoxModel {
    class EffectCell final : public juce::Component,public juce::DragAndDropTarget {
    public:
        explicit EffectCell(AudioPathEditor& editor):owner_(editor){setTitle("Effects List");}
        void show(int row){
            row_=row;
            juce::StringArray names;
            if(const auto buffer=bufferIndex())
                for(std::size_t i=0;i<owner_.path_.buffers[*buffer].effects.size();++i)
                    names.add(owner_.effectName(*buffer,i));
            setTitle(names.isEmpty()?juce::String("Effects List"):"Effects List: "+names.joinIntoString(" | "));
            repaint();
        }
        void paint(juce::Graphics& output) override {
            if(const auto buffer=bufferIndex()){
                const auto& effects=owner_.path_.buffers[*buffer].effects;
                if(effects.empty())return;
                desktop::paintEditorRegion(output, getLocalBounds(), "AudioPath effect cells",
                    [&](juce::Graphics& g) { paintEffects(g, *buffer, effects); });
            }
        }
        void mouseDown(const juce::MouseEvent& event) override {
            grabbed_=effectAt(event.x);
            owner_.selectMixRow(row_,grabbed_);
            if(event.mods.isPopupMenu())owner_.showCellMenu(effectsColumn);
        }
        void mouseDoubleClick(const juce::MouseEvent&) override {
            if(owner_.effect_)owner_.editEffect();
            else owner_.insertEffect();
        }
        void mouseDrag(const juce::MouseEvent& event) override {
            if(!grabbed_||event.mods.isPopupMenu()||!event.mouseWasDraggedSinceMouseDown()||owner_.isDragAndDropActive())return;
            if (const auto buffer = bufferIndex()) {
                const auto description = "AudioPathEffect:" + juce::String(*buffer) + ":" + juce::String(*grabbed_);
                const auto bounds = getLocalBounds();
                const auto press = bounds.getConstrainedPoint(event.getMouseDownPosition());
                const auto image = desktop::useReskiaDragImages()
                    ? desktop::makeReskiaDragImage(*this, bounds, 0.6f, "AudioPath effect cell drag", press)
                    : juce::ScaledImage{};
                const auto offset = -press;
                if (image.getImage().isValid()) {
                    const auto childrenBefore = owner_.getChildren();
                    const auto imageBounds = image.getScaledBounds().getLargestIntegerWithin();
                    owner_.startDragging(description, this, image, false, &offset, &event.source);
                    for (auto* child : owner_.getChildren()) {
                        if (!childrenBefore.contains(child) && child->getLocalBounds() == imageBounds) {
                            desktop::presentReskiaDragImage(*this, description, image, event.source,
                                                           "AudioPath effect cell drag", child);
                            return;
                        }
                    }
                    juce::Logger::writeToLog("AudioPath effect cell drag: could not find the embedded drag image");
                } else {
                    owner_.startDragging(description, this, juce::ScaledImage{}, false);
                }
            }
        }
        bool isInterestedInDragSource(const SourceDetails& details) override {
            if(!details.sourceComponent||details.sourceComponent->findParentComponentOfClass<AudioPathEditor>()!=&owner_)return false;
            const auto buffer=bufferIndex();
            if(!buffer)return false;
            const auto value=details.description.toString();
            if(value.startsWith("AudioPathPalette:"))return availableEffect(value.fromLastOccurrenceOf(":",false,false).getIntValue());
            return value.startsWith("AudioPathEffect:"+juce::String(*buffer)+":");
        }
        void itemDropped(const SourceDetails& details) override {
            if(!isInterestedInDragSource(details))return;
            const auto value=details.description.toString();
            const auto position=effectAt(details.localPosition.x);
            owner_.selectMixRow(row_,position);
            if(value.startsWith("AudioPathPalette:")){
                owner_.insertEffect(value.fromLastOccurrenceOf(":",false,false).getIntValue());
                return;
            }
            const auto from=static_cast<std::size_t>(value.fromLastOccurrenceOf(":",false,false).getLargeIntValue());
            const auto buffer=*owner_.buffer_;
            const auto count=owner_.path_.buffers[buffer].effects.size();
            if(!count||from>=count)return;
            const auto to=position.value_or(count-1);
            owner_.commit("Reorder AudioPath Effect",[&](auto& path){
                dm::moveAudioPathEffect(path,buffer,from,to);
                owner_.effect_=to;
            });
        }
    private:
        void paintEffects(juce::Graphics& g, std::size_t buffer, const std::vector<dm::AudioPathEffect>& effects) {
            int x=1;
            for(std::size_t i=0;i<effects.size()&&x<getWidth();++i){
                const auto name=owner_.effectName(buffer,i);
                const auto w=effectWidth(name);
                const juce::Rectangle<int> box(x,1,w-1,getHeight()-2);
                const bool selected=owner_.buffer_==buffer&&owner_.effect_==i;
                if(selected){
                    g.setColour(juce::Colour(effectColour));
                    g.fillRect(box);
                }
                g.setColour(selected?juce::Colours::white:juce::Colours::black);
                g.setFont(juce::FontOptions(12));
                g.drawText(name,box.reduced(4,0),juce::Justification::centredLeft,true);
                g.setColour(juce::Colour(0xffa9a9a9));
                g.drawVerticalLine(x+w-1,3.0f,static_cast<float>(getHeight()-3));
                x+=w;
            }
        }
        AudioPathEditor& owner_;
        int row_=-1;
        std::optional<std::size_t> grabbed_;
        std::optional<std::size_t> bufferIndex() const {
            if(row_<0||static_cast<std::size_t>(row_)>=owner_.mixRows_.size())return {};
            return owner_.mixRows_[row_].buffer;
        }
        static int effectWidth(const juce::String& name) {
            return std::clamp(juce::roundToInt(juce::GlyphArrangement::getStringWidth(juce::Font(juce::FontOptions(12)),name))+12,40,220);
        }
        std::optional<std::size_t> effectAt(int x) const {
            const auto buffer=bufferIndex();
            if(!buffer)return {};
            int end=1;
            for(std::size_t i=0;i<owner_.path_.buffers[*buffer].effects.size();++i){
                end+=effectWidth(owner_.effectName(*buffer,i));
                if(x<end)return i;
            }
            return {};
        }
    };

    AudioPathEditor& owner_;
    ProducerTableHeaderLook headerLook_;
public:
    explicit MixTable(AudioPathEditor& editor):owner_(editor),table("AudioPath signal routing",this) {
        table.setTitle("AudioPath signal routing");
        table.setHeaderHeight(24);
        table.setRowHeight(24);
        table.setColour(juce::ListBox::backgroundColourId,juce::Colours::white);
        constexpr auto options=juce::TableHeaderComponent::visible|juce::TableHeaderComponent::resizable;
        auto& header=table.getHeader();
        header.addColumn("Mix Group",mixGroupColumn,152,65,-1,options);
        header.addColumn("Bus",busColumn,102,40,-1,options);
        header.addColumn("Buffer",bufferColumn,150,65,-1,options);
        header.addColumn("Effects List",effectsColumn,246,110,-1,options);
        header.setStretchToFitActive(true);
        header.setLookAndFeel(&headerLook_);
    }
    ~MixTable() override{
        table.getHeader().setLookAndFeel(nullptr);
        table.setModel(nullptr);
    }
    AudioPathList<juce::TableListBox> table;
    bool syncing=false;
    void select(int row){
        const juce::ScopedValueSetter guard(syncing,true);
        if(row>=0)table.selectRow(row);
        else table.deselectAllRows();
        table.repaint();
    }
private:
    int getNumRows() override{return static_cast<int>(owner_.mixRows_.size());}
    juce::String getCellTooltip(int row,int column) override {
        if(row<0||row>=getNumRows())return {};
        const auto& item=owner_.mixRows_[row];
        if(column==mixGroupColumn)return item.group;
        if(column==busColumn)return item.buffer?owner_.busName(*item.buffer):juce::String{};
        if(column==bufferColumn)return item.buffer?owner_.bufferName(*item.buffer):juce::String("Disconnected");
        return {};
    }
    void paintRowBackground(juce::Graphics& output,int,int w,int h,bool selected) override {
        if(selected)desktop::paintEditorRegion(output, {0, 0, w, h}, "AudioPath selected routing rows",
            [](juce::Graphics& g) { g.fillAll(juce::Colour(0xffe2edf6)); });
    }
    void paintCell(juce::Graphics& output,int row,int column,int w,int h,bool) override {
        if(column==effectsColumn)return;
        desktop::paintEditorRegion(output, {0, 0, w, h}, "AudioPath routing cells", [&](juce::Graphics& g) {
            g.setColour(juce::Colours::black);
            g.setFont(juce::FontOptions(12));
            g.drawText(getCellTooltip(row,column),4,0,w-8,h,juce::Justification::centredLeft,true);
        });
    }
    juce::Component* refreshComponentForCell(int row,int column,bool,juce::Component* existing) override {
        if(column!=effectsColumn||row<0||row>=getNumRows()||!owner_.mixRows_[row].buffer){
            delete existing;
            return nullptr;
        }
        auto* cell=existing?static_cast<EffectCell*>(existing):new EffectCell(owner_);
        cell->show(row);
        return cell;
    }
    void selectedRowsChanged(int row) override {if(!syncing)owner_.selectMixRow(row);}
    void cellClicked(int row,int column,const juce::MouseEvent& event) override {
        owner_.selectMixRow(row);
        if(event.mods.isPopupMenu())owner_.showCellMenu(column);
    }
    void cellDoubleClicked(int,int column,const juce::MouseEvent&) override {
        if(column==mixGroupColumn&&owner_.port_){
            if(owner_.route_)owner_.editRoute(false);
            else owner_.editPort(false);
        }else if(column==busColumn)owner_.editBuses();
        else if(column==bufferColumn&&owner_.bufferEditable())owner_.editBuffer();
    }
    void returnKeyPressed(int) override {owner_.editBuses();}
};

void AudioPathEditor::PaneLabel::paint(juce::Graphics& output) {
    desktop::paintEditorRegion(output, getLocalBounds(), "AudioPath pane labels",
                               [this](juce::Graphics& g) { juce::Label::paint(g); });
}

void AudioPathEditor::PaneDivider::paint(juce::Graphics& output) {
    desktop::paintEditorRegion(output, getLocalBounds(), "AudioPath pane divider",
                               [this](juce::Graphics& g) { StretchableLayoutResizerBar::paint(g); });
}

AudioPathEditor::AudioPathEditor(std::shared_ptr<producer::project::Document> source,bool embedded)
    :DocumentEditor(std::move(source)),embedded_(embedded),mix_(std::make_unique<MixTable>(*this)),
     palette_(std::make_unique<EffectPalette>(*this)) {
    for(auto* c:std::initializer_list<juce::Component*>{&name_,&paletteLabel_,&notice_,&divider_,&mix_->table,&palette_->list,
        &addPort_,&addRoute_,&editRoute_,&deleteRoute_,&addBuffer_,&editBuffer_,&deleteBuffer_,&addSend_,&addEffect_,
        &editEffect_,&deleteEffect_,&effectUp_,&effectDown_,&assign_})
        addAndMakeVisible(c);
    split_.setItemLayout(0,260,-1,-.78);
    split_.setItemLayout(1,5,5,5);
    split_.setItemLayout(2,105,255,-.22);
    paletteLabel_.setText("Effect Palette",juce::dontSendNotification);
    name_.setTitle("AudioPath Name");
    name_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
    name_.onReturnKey=[this]{commit("Rename AudioPath",[&](auto& path){dm::setDocumentName(path,name_.getText().toStdString());});};
    name_.onEscapeKey=[this]{name_.setText(pathName_,false);};
    assign_.setVisible(!embedded_);
    assign_.onClick=[this]{if(assignToPrimary)assignToPrimary();};
    addPort_.onClick=[this]{editPort(true);};
    addRoute_.onClick=[this]{editRoute(true);};
    editRoute_.onClick=[this]{if(route_)editRoute(false);else editPort(false);};
    deleteRoute_.onClick=[this]{commit("Remove PChannel Route",[&](auto& path){dm::deleteAudioPathRoute(path,*port_,*route_);route_.reset();});};
    addBuffer_.onClick=[this]{addBuffer();};
    editBuffer_.onClick=[this]{editBuffer();};
    deleteBuffer_.onClick=[this]{commit("Remove AudioPath Buffer",[&](auto& path){dm::deleteAudioPathBuffer(path,*buffer_);buffer_.reset();effect_.reset();});};
    addSend_.onClick=[this]{editSend(true);};
    addEffect_.onClick=[this]{insertEffect();};
    editEffect_.onClick=[this]{editEffect();};
    deleteEffect_.onClick=[this]{commit("Remove AudioPath Effect",[&](auto& path){dm::deleteAudioPathEffect(path,*buffer_,*effect_);effect_.reset();});};
    effectUp_.onClick=[this]{reorderEffect(-1);};
    effectDown_.onClick=[this]{reorderEffect(1);};
    setSize(900,480);
    refreshDocument();
}
AudioPathEditor::~AudioPathEditor()=default;
std::string AudioPathEditor::title() const {
    return (TRANS("AudioPath")+": "+(embedded_?document->name()+" / ":std::string{})+juce::String(pathName_)).toStdString();
}
void AudioPathEditor::refreshDocument() {
    try{
        const auto* root=embedded_?dm::embeddedAudioPath(document->root()):&document->root();
        if(!root)throw std::runtime_error("This Segment has no embedded AudioPath.");
        path_=dm::inspectAudioPath(*root);pathName_=dm::documentName(*root);valid_=true;
        notice_.setText("",juce::dontSendNotification);
    }catch(const std::exception& e){
        path_={};valid_=false;notice_.setText(e.what(),juce::dontSendNotification);
    }
    name_.setText(pathName_,false);setName(title());
    if(port_&&*port_>=path_.ports.size())port_.reset();
    if(route_&&(!port_||*route_>=path_.ports[*port_].routes.size()))route_.reset();
    if(buffer_&&*buffer_>=path_.buffers.size())buffer_.reset();
    if(effect_&&(!buffer_||*effect_>=path_.buffers[*buffer_].effects.size()))effect_.reset();
    if(!port_&&!path_.ports.empty())port_=0;
    syncRows();
}
juce::String AudioPathEditor::bufferName(std::size_t i) const {
    const auto& b=path_.buffers.at(i);
    const auto kind=b.id==dm::environmentalBufferId?"Environmental Reverb":b.mixIn()?"Mix-in":"Input";
    const auto channel=b.channels==1?"Mono":b.channels==2?"Stereo":"Unknown layout";
    return juce::String(i+1)+"  "+(b.name.empty()?juce::String(channel)+" "+kind:juce::String(b.name));
}
juce::String AudioPathEditor::effectName(std::size_t buffer,std::size_t effect) const {
    const auto& value=path_.buffers.at(buffer).effects.at(effect);
    if(!value.name.empty())return value.name;
    if(value.classId==dm::audioSendClass){
        const auto target=dm::audioPathDestination(path_,buffer,value.sendTo);
        return "Send to "+(target?bufferName(*target):juce::String("Missing buffer"));
    }
    return typeName(value);
}
juce::String AudioPathEditor::busName(std::size_t i) const {
    const auto& buffer=path_.buffers[i];
    if(buffer.mixIn())return {};
    if(buffer.flags&dm::audioBufferPredefined)return "Default";
    if(buffer.buses.size()==2&&buffer.buses.front()==dm::audioBusLeft&&buffer.buses.back()==dm::audioBusRight)
        return "Stereo (L+R)";
    if(buffer.channels==1&&buffer.buses.size()==1&&buffer.buses.front()==dm::audioBusLeft)return "Mono";
    juce::StringArray names;
    for(const auto bus:buffer.buses)names.add(busLabel(bus));
    return names.joinIntoString(", ");
}
void AudioPathEditor::syncRows() {
    mixRows_.clear();
    std::vector<bool> routed(path_.buffers.size());
    std::size_t group=0;
    for(std::size_t p=0;p<path_.ports.size();++p){
        const auto& port=path_.ports[p];
        if(port.routes.empty())mixRows_.push_back({p,{},{},channels(port.base,port.count)+" Port "+juce::String(p+1)});
        for(std::size_t i=0;i<port.routes.size();++i){
            const auto& route=port.routes[i];
            auto title=channels(route.base,route.count)+": Mix Group "+juce::String(++group);
            if(route.buffers.empty())mixRows_.push_back({p,i,{},title});
            for(const auto buffer:route.buffers){
                mixRows_.push_back({p,i,buffer,title});
                title.clear();
                routed[buffer]=true;
            }
        }
    }
    for(std::size_t i=0;i<routed.size();++i)if(!routed[i])
        mixRows_.push_back({{},{},i,path_.buffers[i].mixIn()?"Mix-in "+juce::String(++group):juce::String("Unassigned")});
    const auto match=std::find_if(mixRows_.begin(),mixRows_.end(),[&](const auto& row){
        return row.buffer==buffer_&&row.port==port_&&row.route==route_;
    });
    const auto selected=match==mixRows_.end()?std::find_if(mixRows_.begin(),mixRows_.end(),[&](const auto& row){
        return buffer_?row.buffer==buffer_:row.port==port_&&row.route==route_;
    }):match;
    const juce::ScopedValueSetter guard(mix_->syncing,true);
    mix_->table.updateContent();
    if(selected!=mixRows_.end()){
        const auto row=static_cast<int>(selected-mixRows_.begin());
        mix_->select(row);
        selectMixRow(row,effect_);
    }else if(!mixRows_.empty()){
        mix_->select(0);
        selectMixRow(0);
    }else syncControls();
}
void AudioPathEditor::selectMixRow(int row,std::optional<std::size_t> effect) {
    if(row<0||static_cast<std::size_t>(row)>=mixRows_.size())return;
    const auto& target=mixRows_[static_cast<std::size_t>(row)];
    if(target.port)port_=target.port;
    route_=target.route;
    buffer_=target.buffer;
    effect_=effect;
    mix_->select(row);
    syncControls();
}
bool AudioPathEditor::bufferEditable() const {
    if(!buffer_)return false;
    const auto& buffer=path_.buffers[*buffer_];
    return !(buffer.flags&dm::audioBufferPredefined)||buffer.id==dm::stereoBufferId||buffer.id==dm::monoBufferId;
}
bool AudioPathEditor::busesEditable() const {
    if(!bufferEditable())return false;
    const auto& buffer=path_.buffers[*buffer_];
    return !buffer.mixIn()&&!(buffer.capabilities&dm::audioBuffer3d)&&(buffer.channels==1||buffer.channels==2);
}
void AudioPathEditor::syncControls() {
    name_.setEnabled(valid_);
    addPort_.setEnabled(valid_);
    addRoute_.setEnabled(bool(port_));
    editRoute_.setEnabled(bool(port_));
    deleteRoute_.setEnabled(bool(route_));
    addBuffer_.setEnabled(valid_);
    deleteBuffer_.setEnabled(bool(buffer_));
    assign_.setEnabled(valid_&&bool(assignToPrimary));
    const bool editable=bufferEditable();
    editBuffer_.setEnabled(buffer_.has_value());
    addEffect_.setEnabled(editable);
    bool canSend=false;
    if(editable)for(std::size_t i=0;i<path_.buffers.size();++i)
        if(dm::audioPathCanSend(path_,*buffer_,i)){canSend=true;break;}
    addSend_.setEnabled(canSend);
    const auto count=buffer_?path_.buffers[*buffer_].effects.size():0;
    const bool selected=effect_&&*effect_<count;
    editEffect_.setEnabled(selected);
    deleteEffect_.setEnabled(selected&&editable);
    effectUp_.setEnabled(selected&&editable&&*effect_>0);
    effectDown_.setEnabled(selected&&editable&&*effect_+1<count);
}
void AudioPathEditor::showCellMenu(int column) {
    juce::PopupMenu menu;
    menu.setLookAndFeel(&getLookAndFeel());
    const auto add=[&](const char* name,juce::TextButton& button){
        menu.addItem(name,button.isEnabled(),false,[safe=juce::Component::SafePointer<juce::TextButton>(&button)]{
            if(safe&&safe->isEnabled()&&safe->onClick)safe->onClick();
        });
    };
    if(column==effectsColumn){
        add("Insert Effect...",addEffect_);add("Insert Send...",addSend_);
        menu.addSeparator();
        add("Move Earlier",effectUp_);add("Move Later",effectDown_);add("Delete Effect",deleteEffect_);
        add("Properties",editEffect_);
    }else if(column==mixGroupColumn){
        add("Add Port...",addPort_);add("Add Route...",addRoute_);
        if(port_)menu.addItem(TRANS("Port Properties..."),[safe=juce::Component::SafePointer<AudioPathEditor>(this)]{
            if(safe&&safe->port_)safe->editPort(false);
        });
        add("Route Properties...",editRoute_);add("Remove Route",deleteRoute_);
    }else{
        menu.addItem(TRANS("Add/Remove Buses..."),busesEditable(),false,[safe=juce::Component::SafePointer<AudioPathEditor>(this)]{
            if(safe)safe->editBuses();
        });
        add("Add Buffer...",addBuffer_);add("Remove Buffer",deleteBuffer_);add("Properties",editBuffer_);
    }
    menu.showMenuAsync({});
}
void AudioPathEditor::commit(const std::string& label,const Edit& edit) {
    if(!valid_)return;
    try{
        const bool changedBytes=document->apply(label,[&](auto& root){
            auto* path=embedded_?root.find("RIFF","DMAP"):&root;
            if(!path)throw std::runtime_error("This Segment has no embedded AudioPath");
            edit(*path);(void)dm::inspectAudioPath(*path);
        });
        refreshDocument();if(changedBytes&&changed)changed();
    }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
}
void AudioPathEditor::show(std::string title,std::string instruction,const std::function<void(juce::AlertWindow&)>& fields,Apply apply) {
    dialog_=std::make_unique<ProducerAlertWindow>(TRANS(juce::String(title)),TRANS(juce::String(instruction)),
        juce::MessageBoxIconType::NoIcon,this);
    auto* window=dialog_.get();window->setLookAndFeel(&getLookAndFeel());fields(*window);
    window->addButton(TRANS("Apply"),1,juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton(TRANS("Cancel"),0,juce::KeyPress(juce::KeyPress::escapeKey));
    window->enterModalState(true,juce::ModalCallbackFunction::create([safe=juce::Component::SafePointer<AudioPathEditor>(this),
        dialog=juce::Component::SafePointer<juce::AlertWindow>(window),apply=std::move(apply)](int result){
        if(dialog)dialog->setVisible(false);
        if(!safe||!dialog||result!=1)return;
        try{apply(*safe,*dialog);}catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
    }),false);
}
void AudioPathEditor::editPort(bool add) {
    const auto index=add?path_.ports.size():*port_;
    std::uint64_t base=0;
    for(const auto& p:path_.ports)base=std::max(base,std::uint64_t(p.base)+p.count);
    const auto current=add?dm::AudioPathPort{static_cast<std::uint32_t>(base),16,0,{}}:path_.ports[index];
    show(add?"Add Port":"Port Properties","Set the PChannel range.",[&](auto& window){
        window.addTextEditor("base",juce::String(static_cast<juce::int64>(current.base)+1),TRANS("First PChannel"));
        window.addTextEditor("count",juce::String(current.count),TRANS("PChannel Count"));
    },[index,add](auto& editor,const auto& window){
        const auto base=static_cast<std::uint32_t>(integer(window.getTextEditorContents("base"),1,0xfffffffcu)-1);
        const auto count=static_cast<std::uint32_t>(integer(window.getTextEditorContents("count"),1,0xfffffffcu));
        editor.commit(add?"Add AudioPath Port":"AudioPath Port Range",[&](auto& path){
            if(add){
                editor.port_=dm::addAudioPathPort(path,base,count);
                editor.route_.reset();editor.buffer_.reset();editor.effect_.reset();
            }else dm::setAudioPathPortRange(path,index,base,count);
        });
    });
}
void AudioPathEditor::editRoute(bool add) {
    const auto port=*port_;const auto route=add?std::optional<std::size_t>{}:route_;
    const auto& parent=path_.ports[port];
    auto base=parent.base;
    for(const auto& existing:parent.routes)base=std::max(base,existing.base+existing.count);
    auto value=route?parent.routes[*route]:dm::AudioPathRoute{base,1,0,{}};
    show(add?"Add PChannel Route":"Route Properties","Enter buffer numbers in signal order. An empty list disconnects the range.",[&](auto& window){
        window.addTextEditor("base",juce::String(static_cast<juce::int64>(value.base)+1),TRANS("First PChannel"));
        window.addTextEditor("count",juce::String(value.count),TRANS("PChannel Count"));
        juce::StringArray ids;for(const auto i:value.buffers)ids.add(juce::String(i+1));
        window.addTextEditor("buffers",ids.joinIntoString(", "),TRANS("Buffers"));
    },[port,route,value](auto& editor,const auto& window) mutable {
        value.base=static_cast<std::uint32_t>(integer(window.getTextEditorContents("base"),1,0xfffffffcu)-1);
        value.count=static_cast<std::uint32_t>(integer(window.getTextEditorContents("count"),1,0xfffffffcu));
        value.buffers.clear();
        const auto text=window.getTextEditorContents("buffers").trim();
        if(text.isNotEmpty())for(const auto& token:juce::StringArray::fromTokens(text,",",""))
            value.buffers.push_back(static_cast<std::size_t>(integer(token,1,editor.path_.buffers.size())-1));
        editor.commit("PChannel Route",[&](auto& path){
            editor.route_=dm::setAudioPathRoute(path,port,route,value);
            editor.buffer_=value.buffers.empty()?std::nullopt:std::optional(value.buffers.front());
            editor.effect_.reset();
        });
    });
}
void AudioPathEditor::addBuffer() {
    show("Add Buffer","Choose a synth input or a Send destination.",[](auto& window){
        window.addComboBox("type",{"Stereo Input","Mono Input","Stereo Mix-in","Mono Mix-in","Environmental Reverb"},TRANS("Buffer Type"));
        window.getComboBoxComponent("type")->setSelectedId(1);
    },[](auto& editor,const auto& window){
        const auto type=window.getComboBoxComponent("type")->getSelectedId();
        editor.commit("Add AudioPath Buffer",[&](auto& path){
            editor.buffer_=type==5?dm::addEnvironmentalAudioBuffer(path):dm::addAudioPathBuffer(path,type%2?2:1,type>=3);
            editor.effect_.reset();
        });
    });
}
void AudioPathEditor::editBuffer() {
    if(!buffer_)return;
    const auto index=*buffer_;const auto& value=path_.buffers[index];
    const bool editable=bufferEditable();
    const bool standard=value.flags&dm::audioBufferPredefined;
    const auto type=standard?"Standard buffer":"User Defined buffer";
    const auto title=juce::String(type)+" / "+bufferName(index)+" / "+juce::String(value.channels)+" channels";
    show("Buffer Properties",title.toStdString(),[&](auto& window){
        window.addTextBlock(standard&&editable?"Changing levels creates a User Defined buffer.":juce::String{});
        window.addTextEditor("volume",juce::String(value.volume),TRANS("Volume (-10000 to 0)"));
        window.addTextEditor("pan",juce::String(value.pan),TRANS("Pan (-10000 to 10000)"));
        for(const auto* id:{"volume","pan"})window.getTextEditor(id)->setReadOnly(!editable);
    },[index,editable](auto& editor,const auto& window){
        if(!editable)return;
        const auto volume=static_cast<std::int32_t>(integer(window.getTextEditorContents("volume"),-10000,0));
        const auto pan=static_cast<std::int32_t>(integer(window.getTextEditorContents("pan"),-10000,10000));
        editor.commit("AudioPath Buffer Levels",[&](auto& path){dm::setAudioPathBufferLevels(path,index,volume,pan);});
    });
}
void AudioPathEditor::editBuses() {
    if(!busesEditable())return;
    const auto index=*buffer_;
    auto dialog=std::make_unique<AudioPathBusDialog>(*this,path_.buffers[index]);
    auto* window=dialog.get();
    dialog_=std::move(dialog);
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<AudioPathEditor>(this),
         draft=juce::Component::SafePointer<AudioPathBusDialog>(window),index,revision=document->revision()](int result){
            if(draft)draft->setVisible(false);
            if(!safe||!draft||result!=1)return;
            if(safe->document->revision()!=revision){
                if(safe->failure)safe->failure("The AudioPath changed. Reopen Add/Remove Buses.");
                return;
            }
            safe->commit("AudioPath Buses",[&](auto& path){
                dm::setAudioPathBufferBuses(path,index,draft->channels(),draft->buses());
            });
        }),false);
}
void AudioPathEditor::insertEffect(std::optional<int> paletteItem) {
    if(!bufferEditable()||(insertEffectDialog_&&insertEffectDialog_->isVisible()))return;
    const auto buffer=*buffer_;
    const auto& effects=path_.buffers[buffer].effects;
    const auto at=effect_.value_or(effects.size());
    auto dialog=std::make_unique<InsertAudioPathEffectDialog>(*this,paletteItem.value_or(aecItem),effects);
    auto* window=dialog.get();
    insertEffectDialog_=std::move(dialog);
    window->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<AudioPathEditor>(this),draft=juce::Component::SafePointer(window),
         buffer,at,revision=document->revision()](int result){
            if(draft)draft->setVisible(false);
            if(!safe||!draft)return;
            if(safe->isShowing())safe->mix_->table.grabKeyboardFocus();
            if(result!=1||!availableEffect(draft->item()))return;
            if(safe->document->revision()!=revision){
                if(safe->failure)safe->failure("The AudioPath changed. Reopen Insert New Effect.");
                return;
            }
            const auto name=draft->instanceName();
            if(name.isEmpty()){
                if(safe->failure)safe->failure("Enter an effect instance name");
                return;
            }
            safe->commit("Insert AudioPath Effect",[&](auto& path){
                safe->effect_=dm::insertAudioPathEffect(path,buffer,at,
                    draft->item()==fileOutputItem?dm::fileOutputClass:dm::wavesReverbClass,name.toStdString());
            });
        }),false);
    window->focusChoice();
}
void AudioPathEditor::editEffect() {
    if(!buffer_||!effect_)return;
    const auto buffer=*buffer_,index=*effect_;
    const auto& effect=path_.buffers[buffer].effects[index];
    if(effect.classId==dm::audioSendClass&&effect.attenuation){editSend(false);return;}
    const auto type=typeName(effect);
    const bool editable=bufferEditable()&&(effect.classId==dm::fileOutputClass||effect.classId==dm::wavesReverbClass);
    const auto status=effect.classId==dm::fileOutputClass?"Records this buffer from this position in the Effects List.":
        effect.classId==dm::wavesReverbClass?"Playback uses the built-in Waves Reverb settings.":"Stored effect data is retained.";
    show("Effect Properties",status,[&](auto& window){
        window.addTextEditor("type",type,TRANS("Effect Type"));
        window.getTextEditor("type")->setReadOnly(true);
        window.addTextEditor("name",effect.name,TRANS("Instance name"));
        window.getTextEditor("name")->setInputRestrictions(255);
        window.getTextEditor("name")->setReadOnly(!editable);
    },[buffer,index,editable](auto& editor,const auto& window){
        if(!editable)return;
        editor.commit("Rename AudioPath Effect",[&](auto& path){
            dm::setAudioPathEffectName(path,buffer,index,window.getTextEditorContents("name").trim().toStdString());
        });
    });
}
void AudioPathEditor::editSend(bool add) {
    const auto buffer=*buffer_;const auto effect=add?std::optional<std::size_t>{}:effect_;
    const auto* current=effect?&path_.buffers[buffer].effects[*effect]:nullptr;
    const auto target=current?dm::audioPathDestination(path_,buffer,current->sendTo):std::nullopt;
    const auto attenuation=current?current->attenuation.value_or(0):0;
    std::vector<std::size_t> destinations;juce::StringArray names;int selected=1;
    for(std::size_t i=0;i<path_.buffers.size();++i)if(dm::audioPathCanSend(path_,buffer,i)){
        destinations.push_back(i);names.add(bufferName(i));if(target==i)selected=names.size();
    }
    if(destinations.empty())return;
    const auto before=add?effect_:std::nullopt;
    show(add?"Insert Send":"Send Properties","Choose a mix-in buffer and its send attenuation.",[&](auto& window){
        window.addComboBox("target",names,TRANS("Destination"));window.getComboBoxComponent("target")->setSelectedId(selected);
        window.getComboBoxComponent("target")->setTitle("Destination");
        window.addTextEditor("gain",juce::String(attenuation),TRANS("Attenuation (-10000 to 0)"));
        window.getTextEditor("gain")->setTitle("Attenuation");
    },[buffer,effect,before,destinations=std::move(destinations)](auto& editor,const auto& window){
        const auto target=destinations.at(static_cast<std::size_t>(window.getComboBoxComponent("target")->getSelectedId()-1));
        const auto gain=static_cast<std::int32_t>(integer(window.getTextEditorContents("gain"),-10000,0));
        editor.commit(effect?"AudioPath Send Properties":"Add AudioPath Send",[&](auto& path){
            if(effect)dm::setAudioPathSend(path,buffer,*effect,target,gain);
            else {
                const auto inserted=dm::addAudioPathSend(path,buffer,target,gain);
                if(before)dm::moveAudioPathEffect(path,buffer,inserted,*before);
                editor.effect_=before.value_or(inserted);
            }
        });
    });
}
void AudioPathEditor::reorderEffect(int delta) {
    const auto target=static_cast<std::size_t>(static_cast<std::ptrdiff_t>(*effect_)+delta);
    commit("Reorder AudioPath Effect",[&](auto& path){dm::moveAudioPathEffect(path,*buffer_,*effect_,target);effect_=target;});
}
void AudioPathEditor::resized() {
    auto bounds=getLocalBounds().reduced(6);
    auto header=bounds.removeFromTop(29);
    if(!embedded_)assign_.setBounds(header.removeFromRight(146).reduced(2));
    name_.setBounds(header.reduced(2));
    notice_.setBounds(bounds.removeFromBottom(23));
    const auto buttons=[](juce::Rectangle<int> line,std::initializer_list<juce::TextButton*> row){
        const auto width=line.getWidth()/static_cast<int>(row.size());
        for(auto* button:row)button->setBounds(line.removeFromLeft(width).reduced(2));
    };
    auto bottom=bounds.removeFromBottom(56);
    buttons(bottom.removeFromTop(28),{&addPort_,&addRoute_,&editRoute_,&deleteRoute_,&addBuffer_,&editBuffer_,&deleteBuffer_});
    buttons(bottom,{&addEffect_,&addSend_,&editEffect_,&deleteEffect_,&effectUp_,&effectDown_});
    juce::Component* columns[]{&mix_->table,&divider_,&palette_->list};
    split_.layOutComponents(columns,3,bounds.getX(),bounds.getY(),bounds.getWidth(),bounds.getHeight(),false,true);
    auto paletteBounds=palette_->list.getBounds();
    paletteLabel_.setBounds(paletteBounds.removeFromTop(24).reduced(4,0));
    palette_->list.setBounds(paletteBounds);
}
