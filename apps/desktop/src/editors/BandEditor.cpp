#include "BandEditor.h"
#include "BandInstruments.h"
#include "PChannelListDialog.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"
#include <producer/formats/style.h>
#include <algorithm>
#include <cmath>
#include <iterator>

namespace dm=producer::formats::directmusic;
class BandEditor::Keyboard final:public juce::Component,public juce::SettableTooltipClient {
public:
    explicit Keyboard(BandEditor& editor):owner(editor){setTitle("Band DLS download keys");setTooltip("Drag a range; Command-click toggles one key. Whole DLS Regions intersecting the selected keys are loaded.");}
    void paint(juce::Graphics& output) override {
        desktop::paintEditorRegion(output,getLocalBounds(),"Band download keys",[&](juce::Graphics& g){
            g.fillAll(juce::Colour(0xffd4d0c8));
            if(!owner.valid_||owner.selected_>=owner.band_.instruments.size())return;
            const auto& instrument=owner.band_.instruments[owner.selected_];
            const auto mask=preview.value_or(instrument.keys);
            const float width=getWidth()/128.0f;
            for(unsigned key=0;key<128;++key){
                const auto pc=key%12;
                const bool black=pc==1||pc==3||pc==6||pc==8||pc==10;
                const bool selected=producer::music::contains(mask,key)&&(preview||(instrument.flags&0x10));
                g.setColour(selected?juce::Colour(black?0xff607ca4:0xffa8c2e8)
                                     :black?juce::Colours::black:juce::Colours::white);
                g.fillRect(key*width,0.0f,std::max(1.0f,width-1),static_cast<float>(getHeight()));
            }
        });
    }
    void mouseDown(const juce::MouseEvent& e) override{if(!owner.valid_||owner.selected_>=owner.band_.instruments.size())return;start=key(e.x);toggle=e.mods.isCommandDown()||e.mods.isCtrlDown()||e.mods.isShiftDown();if(toggle){preview=owner.band_.instruments[owner.selected_].keys;(*preview)[*start/32]^=std::uint32_t(1)<<(*start%32);}else select(*start);repaint();}
    void mouseDrag(const juce::MouseEvent& e) override{if(start&&!toggle)select(key(e.x));}
    void mouseUp(const juce::MouseEvent&) override{if(!start||!preview)return;const auto mask=*preview;start.reset();preview.reset();owner.commit("Band Download Keys",[&](auto& band){auto i=dm::inspectBand(band).instruments.at(owner.selected_);i.keys=mask;i.flags|=0x10;dm::changeBandInstrument(band,owner.selected_,i);});}
private:
    BandEditor& owner;std::optional<unsigned> start;std::optional<producer::music::KeyMask> preview;bool toggle=false;
    unsigned key(int x) const{return static_cast<unsigned>(std::clamp(int(x*128.0/std::max(1,getWidth())),0,127));}
    void select(unsigned at){preview=producer::music::KeyMask{};for(auto n=std::min(*start,at);n<=std::max(*start,at);++n)(*preview)[n/32]|=std::uint32_t(1)<<(n%32);repaint();}
};
class BandEditor::ChannelTable final : public juce::TableListBox {
public:
    explicit ChannelTable(BandEditor& owner) : TableListBox({},&owner),owner_(owner) {
        getHeader().setLookAndFeel(&headerLook_);
    }
    ~ChannelTable() override {getHeader().setLookAndFeel(nullptr);}
    void paint(juce::Graphics& output) override {
        desktop::paintEditorRegion(output,getLocalBounds(),"Band table background",
            [this](juce::Graphics& g){juce::ListBox::paint(g);});
    }
    void paintOverChildren(juce::Graphics& output) override {
        desktop::paintEditorRegion(output,getLocalBounds(),"Band table outline",
            [this](juce::Graphics& g){juce::ListBox::paintOverChildren(g);});
    }
private:
    ProducerTableHeaderLook headerLook_;
    juce::String getNameForRow(int row) override {return owner_.rowName(row);}
    BandEditor& owner_;
};

class BandEditor::Mixer final : public juce::Component,public juce::SettableTooltipClient {
public:
    explicit Mixer(BandEditor& editor) : owner(editor){
        setTitle("Band pan and volume mixer");
        setTooltip("Drag a PChannel marker left or right for pan, up or down for volume.");
    }
    juce::Rectangle<int> markerTravel() const {return getLocalBounds().reduced(12,10);}
    juce::Point<float> position(int pan,int volume) const {
        const auto r=markerTravel();
        return {r.getX()+r.getWidth()*pan/127.0f,r.getBottom()-r.getHeight()*volume/127.0f};
    }
    juce::Rectangle<float> marker(const dm::BandInstrument& i) const {
        const auto pos=preview&&original&&original->pchannel==i.pchannel?position(preview->first,preview->second):position(i.pan,i.volume);
        return {pos.x-12,pos.y-10,24,20};
    }
    void paint(juce::Graphics& output) override {
        desktop::paintEditorRegion(output,getLocalBounds(),"Band mixer",
            [this](juce::Graphics& g){paintMixer(g);});
    }
    void paintMixer(juce::Graphics& g) const {
        const auto r=getLocalBounds();
        if(r.isEmpty())return;
        g.fillAll(juce::Colour(0xffbfbfbf));
        const auto grid=[&](juce::Colour colour,int offset){
            g.setColour(colour);
            for(int x=8+offset;x<r.getWidth()-1;x+=8)g.drawVerticalLine(x,0,static_cast<float>(r.getBottom()));
            for(int y=8+offset;y<r.getHeight()-1;y+=8)g.drawHorizontalLine(y,0,static_cast<float>(r.getRight()));
        };
        grid(juce::Colour(0xffd5d5d5),1);
        grid(juce::Colour(0xff9b9b9b),0);
        const auto centre=position(63,63);
        g.setColour(juce::Colour(0xff8e895c));
        g.drawVerticalLine(juce::roundToInt(centre.x),0,static_cast<float>(r.getBottom()));
        g.drawHorizontalLine(juce::roundToInt(centre.y),0,static_cast<float>(r.getRight()));
        g.setColour(juce::Colour(0xff777777));g.drawRect(r);
        if(!owner.valid_)return;
        g.setFont(juce::FontOptions(11));
        const auto draw=[&](std::size_t index){
            const auto& i=owner.band_.instruments[index];
            const auto box=marker(i).toNearestInt();
            const bool selected=index==owner.selected_&&owner.channelHighlighted_;
            g.setColour(juce::Colour(selected?0xffd52723:0xffc9c9c9));
            g.fillRect(box);
            g.setColour(juce::Colour(0xff3c3c3c));g.drawRect(box);
            g.setColour(juce::Colours::white.withAlpha(0.8f));
            g.drawHorizontalLine(box.getY(),static_cast<float>(box.getX()),static_cast<float>(box.getRight()-1));
            g.drawVerticalLine(box.getX(),static_cast<float>(box.getY()),static_cast<float>(box.getBottom()-1));
            g.setColour(juce::Colour(selected?0xffffffff:(i.flags&1u)?0xff171717:0xff656565));
            g.drawFittedText(juce::String(static_cast<juce::int64>(i.pchannel)+1),box,
                juce::Justification::centred,1,0.55f);
        };
        for(std::size_t i=0;i<owner.band_.instruments.size();++i)if(i!=owner.selected_)draw(i);
        if(owner.selected_<owner.band_.instruments.size())draw(owner.selected_);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if(!owner.valid_)return;
        const auto& instruments=owner.band_.instruments;
        auto index=owner.selected_;
        if(index>=instruments.size()||!marker(instruments[index]).toNearestInt().contains(e.getPosition())){
            const auto it=std::find_if(instruments.rbegin(),instruments.rend(),[&](const auto& instrument){
                return marker(instrument).toNearestInt().contains(e.getPosition());
            });
            if(it==instruments.rend())return;
            index=static_cast<std::size_t>(std::prev(it.base())-instruments.begin());
        }
        owner.list_->selectRow(static_cast<int>(index));
        owner.highlightChannel();
        original=instruments[index];
        start=e.position;
        if(e.mods.isPopupMenu()){original.reset();owner.showChannelMenu(e.getScreenPosition());}
        else if(e.getNumberOfClicks()>1){original.reset();if(owner.requestProperties)owner.requestProperties();}
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if(!original)return;
        preview=valuesAt(e.position);
        owner.updateMixReadout(preview);
        repaint();
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if(!original)return;
        const auto channel=original->pchannel;
        const auto values=e.mouseWasDraggedSinceMouseDown()?valuesAt(e.position):std::nullopt;
        original.reset();
        preview.reset();
        if(!values){owner.updateMixReadout();repaint();return;}
        owner.commit("Band Pan / Volume",[&](auto& band){
            const auto view=dm::inspectBand(band);
            const auto found=std::find_if(view.instruments.begin(),view.instruments.end(),[&](const auto& i){return i.pchannel==channel;});
            if(found==view.instruments.end())return;
            auto instrument=*found;
            instrument.pan=static_cast<std::uint8_t>(values->first);
            instrument.volume=static_cast<std::uint8_t>(values->second);
            instrument.flags|=0x60u;
            dm::changeBandInstrument(band,static_cast<std::size_t>(found-view.instruments.begin()),instrument);
        });
    }
private:
    std::optional<std::pair<int,int>> valuesAt(juce::Point<float> point) const {
        const auto r=markerTravel();
        if(r.isEmpty()||point==start)return std::nullopt;
        const auto delta=point-start;
        const auto pan=std::clamp(int(std::lround(original->pan+delta.x*127/r.getWidth())),0,127);
        const auto volume=std::clamp(int(std::lround(original->volume-delta.y*127/r.getHeight())),0,127);
        return std::pair(pan,volume);
    }
    BandEditor& owner;
    juce::Point<float> start;
    std::optional<dm::BandInstrument> original;
    std::optional<std::pair<int,int>> preview;
};

namespace {
enum Column { channelNumber=1,channelName,instrumentName,octave,transpose,priority };
constexpr int channelTableWidth=410,mixerWidth=300,mixerHeight=236;
constexpr int bandTopInset=13,mixerTopInset=33;
constexpr int wideTableHeight=280,narrowTableHeight=154;
juce::String bandCellValue(const dm::BandInstrument& i,int column){
    const int shift=(i.flags&0x80u)?i.transpose.value_or(0):0;
    switch(column){
        case channelNumber:case channelName:return juce::String(static_cast<juce::int64>(i.pchannel)+1);
        case octave:return juce::String(shift/12);
        case transpose:{
            const int semitones=shift%12;
            return semitones==0?juce::String("None"):(semitones>0?"+":"")+juce::String(semitones);
        }
        case priority:return (i.flags&0x800u)&&i.priority?juce::String(*i.priority):juce::String("Standard");
        default:return {};
    }
}
std::vector<std::uint32_t> bandChannels(const dm::BandView& view) {
    std::vector<std::uint32_t> result;
    for(const auto& instrument:view.instruments)result.push_back(instrument.pchannel);
    std::sort(result.begin(),result.end());
    return result;
}
}
BandEditor::BandEditor(std::shared_ptr<producer::project::Document> source,dm::BandAddress at)
    : DocumentEditor(std::move(source)),address(at),mixer_(std::make_unique<Mixer>(*this)),
      keyboard_(std::make_unique<Keyboard>(*this)),list_(std::make_unique<ChannelTable>(*this)),
      channelHighlighted_(!at.segmentEvent()) {
    const auto& band=dm::bandAt(document->root(),address);
    if(const auto* guid=band.find("guid");guid&&guid->data.size()==16)identity_=producer::formats::readGuid(guid->data,0);
    list_->setRowHeight(18);
    list_->setHeaderHeight(27);
    list_->setColour(juce::ListBox::backgroundColourId,juce::Colours::white);
    list_->setColour(juce::ListBox::outlineColourId,juce::Colour(0xff9a9a9a));
    list_->setOutlineThickness(1);
    list_->setTitle("Band PChannels");
    auto& header=list_->getHeader();
    header.setStretchToFitActive(true);
    constexpr auto flags=juce::TableHeaderComponent::visible|juce::TableHeaderComponent::resizable;
    header.addColumn("PCh#",channelNumber,34,32,-1,flags);
    header.addColumn("PCh Name",channelName,87,68,-1,flags);
    header.addColumn("Instrument",instrumentName,102,80,-1,flags);
    header.addColumn("Oct",octave,28,26,-1,flags);
    header.addColumn("Trans",transpose,37,34,-1,flags);
    header.addColumn("Priority",priority,120,63,-1,flags);
    addAndMakeVisible(viewport_);
    viewport_.setViewedComponent(&content_,false);
    viewport_.setTitle("Band editor scroll area");
    for(auto* c:std::initializer_list<juce::Component*>{list_.get(),mixer_.get(),keyboard_.get(),&add_,&properties_,&insert_,&assign_,&allKeys_,&noKeys_,&notice_,&downloadKeysLabel_})
        content_.addAndMakeVisible(c);
    downloadKeysLabel_.setFont(juce::FontOptions(12));
    add_.onClick=[this]{showChannels();};
    properties_.onClick=[this]{if(requestProperties)requestProperties();};
    assign_.onClick=[this]{if(assignDls)assignDls();};
    const auto keys=[this](bool all){
        commit("Band Download Keys",[&](auto& band){
            auto i=dm::inspectBand(band).instruments.at(selected_);
            i.keys=all?producer::music::allKeys:producer::music::KeyMask{};
            i.flags|=0x10;
            dm::changeBandInstrument(band,selected_,i);
        });
    };
    allKeys_.onClick=[keys]{keys(true);};noKeys_.onClick=[keys]{keys(false);};
    insert_.onClick=[this]{
        if(insertInPrimary)try{insertInPrimary(dm::bandAt(document->root(),address));}
        catch(const std::exception& e){if(failure)failure(e.what());}
    };
    setSize(760,460);
    refreshDocument();
}
BandEditor::~BandEditor(){list_->setModel(nullptr);viewport_.setViewedComponent(nullptr,false);}
std::string BandEditor::title() const {
    const auto owner=address.standalone()?std::string{}:document->name()+" - ";
    const auto kind=TRANS("Band");
    return (kind+": "+owner+(motifName_.empty()?std::string{}:motifName_+" - ")
        +(band_.name.empty()?kind:juce::String(band_.name))).toStdString();
}
void BandEditor::refreshDocument() {
    const auto prior=selected_<band_.instruments.size()?std::optional(band_.instruments[selected_].pchannel):std::nullopt;
    updating_=true;
    try {
        const auto& band=dm::bandAt(document->root(),address);
        if(identity_){
            const auto* id=band.find("guid");
            if(!id||id->data.size()!=16||producer::formats::readGuid(id->data,0)!=*identity_)
                throw std::runtime_error("The owned Band at this position changed. Reopen it from the Project Tree.");
        }
        band_=dm::inspectBand(band);
        motifName_=address.scope==dm::BandScope::motif?dm::documentName(dm::stylePatternAt(document->root(),address.track)):std::string{};
        valid_=true;
        selected_=band_.instruments.empty()?0:std::min(selected_,band_.instruments.size()-1);
        if(prior){
            const auto row=std::find_if(band_.instruments.begin(),band_.instruments.end(),[&](const auto& i){return i.pchannel==*prior;});
            if(row!=band_.instruments.end())selected_=static_cast<std::size_t>(row-band_.instruments.begin());
        }
        notice_.setText({},juce::dontSendNotification);
    }catch(const std::exception& e){valid_=false;band_={};motifName_.clear();notice_.setText(e.what(),juce::dontSendNotification);}
    instrumentLabels_.clear();
    for(const auto& instrument:band_.instruments){
        auto name=instrument.collection&&dlsPatchName?dlsPatchName(instrument):juce::String{};
        instrumentLabels_.push_back(name.isEmpty()?desktop::bandPatchName(instrument):name+" (DLS)");
    }
    const bool hasChannel=valid_&&!band_.instruments.empty();
    list_->updateContent();
    if(hasChannel)list_->selectRow(static_cast<int>(selected_),true);
    else list_->deselectAllRows();
    add_.setEnabled(valid_);properties_.setEnabled(valid_);insert_.setVisible(isRootEditor());insert_.setEnabled(valid_);
    assign_.setEnabled(hasChannel);allKeys_.setEnabled(hasChannel);noKeys_.setEnabled(hasChannel);
    updating_=false;
    setName(title());updateMixReadout();mixer_->repaint();keyboard_->repaint();repaint();
}
void BandEditor::commit(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit) {
    if(!valid_)return;
    try {
        const bool edited=document->apply(label,[&](auto& root){edit(dm::bandAt(root,address));});
        refreshDocument();
        if(selectionChanged)selectionChanged();
        if(edited&&changed)changed();
    }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
}
int BandEditor::getNumRows(){return static_cast<int>(band_.instruments.size());}
juce::String BandEditor::cellText(std::size_t row,int column) const {
    const auto& instrument=band_.instruments[row];
    if(column==instrumentName)return instrumentLabels_[row];
    if(column==channelName&&pchannelName){
        const auto name=pchannelName(instrument.pchannel);
        if(name.isNotEmpty())return name;
    }
    return bandCellValue(instrument,column);
}
juce::String BandEditor::rowName(int row) const {
    if(row<0||static_cast<std::size_t>(row)>=band_.instruments.size())return {};
    const auto& i=band_.instruments[static_cast<std::size_t>(row)];
    const auto number=cellText(row,channelNumber),name=cellText(row,channelName);
    return "PChannel "+number+(number!=name?", "+name:juce::String{})+", "+cellText(row,instrumentName)+((i.flags&1u)?"":", inactive");
}
void BandEditor::paintRowBackground(juce::Graphics& output,int,int width,int height,bool selected){
    const juce::Rectangle<int> bounds(0,0,width,height);
    desktop::paintEditorRegion(output,bounds,"Band table rows",[&](juce::Graphics& g){
        g.fillAll(selected&&channelHighlighted_?juce::Colour(0xffbdccd8):juce::Colours::white);
        if(selected){
            g.setColour(juce::Colour(0xff444444));
            drawProducerFocusDots(g,bounds.reduced(1,0));
        }
    });
}
void BandEditor::paintCell(juce::Graphics& output,int row,int column,int width,int height,bool selected){
    if(row<0||static_cast<std::size_t>(row)>=band_.instruments.size())return;
    const auto& i=band_.instruments[static_cast<std::size_t>(row)];
    const bool unassigned=!(i.flags&1u);
    const bool pitchColumn=column==octave||column==transpose;
    const bool inactive=(column==instrumentName&&unassigned)
        ||(pitchColumn&&unassigned&&!(i.flags&0x80u))
        ||(column==priority&&(!(i.flags&0x800u)||!i.priority));
    const bool bold=column==channelNumber||column==channelName||((pitchColumn||column==instrumentName)&&!inactive);
    desktop::paintEditorRegion(output,{0,0,width,height},"Band table cells",[&](juce::Graphics& g){
        g.setColour(selected&&channelHighlighted_?juce::Colours::white:juce::Colour(inactive?0xff656565:0xff171717));
        g.setFont(juce::FontOptions(11).withStyle(bold?"Bold":"Regular"));
        g.drawText(cellText(row,column),4,0,width-8,height,
            column==octave?juce::Justification::centred:juce::Justification::centredLeft,true);
    });
}
juce::String BandEditor::getCellTooltip(int row,int column){
    return row>=0&&static_cast<std::size_t>(row)<band_.instruments.size()?cellText(row,column):juce::String{};
}
void BandEditor::selectedRowsChanged(int row){
    if(updating_||row<0)return;
    selected_=static_cast<std::size_t>(row);
    channelHighlighted_=true;
    updateMixReadout();mixer_->repaint();keyboard_->repaint();
    if(selectionChanged)selectionChanged();
}
void BandEditor::selectPChannel(std::uint32_t channel){
    const auto it=std::find_if(band_.instruments.begin(),band_.instruments.end(),[channel](const auto& i){return i.pchannel==channel;});
    if(it==band_.instruments.end())return;
    selected_=static_cast<std::size_t>(it-band_.instruments.begin());
    const juce::ScopedValueSetter guard(updating_,true);
    list_->selectRow(static_cast<int>(selected_));
    channelHighlighted_=false;
    updateMixReadout();list_->repaint();mixer_->repaint();keyboard_->repaint();
}
void BandEditor::highlightChannel(){
    if(channelHighlighted_)return;
    channelHighlighted_=true;
    updateMixReadout();list_->repaint();mixer_->repaint();
}
void BandEditor::updateMixReadout(std::optional<std::pair<int,int>> values){
    if(!values&&channelHighlighted_&&selected_<band_.instruments.size()){
        const auto& i=band_.instruments[selected_];
        values=std::pair(i.pan,i.volume);
    }
    mixStatus_=values?"Pan "+desktop::bandPanName(values->first)+" Vol "+juce::String(values->second):juce::String{};
}
void BandEditor::cellClicked(int row,int,const juce::MouseEvent& e){
    highlightChannel();
    if(e.mods.isPopupMenu()){list_->selectRow(row);showChannelMenu(e.getScreenPosition());}
}
void BandEditor::cellDoubleClicked(int row,int,const juce::MouseEvent& e){
    if(!e.mods.isPopupMenu())returnKeyPressed(row);
}
void BandEditor::backgroundClicked(const juce::MouseEvent& e){if(e.mods.isPopupMenu())showChannelMenu(e.getScreenPosition());}
void BandEditor::returnKeyPressed(int row){
    if(row>=0&&row<getNumRows()){list_->selectRow(row);highlightChannel();if(requestProperties)requestProperties();}
}
void BandEditor::deleteKeyPressed(int row){
    if(row>=0&&row<getNumRows())commit("Remove Band PChannel",[&](auto& band){dm::deleteBandInstrument(band,static_cast<std::size_t>(row));});
}
void BandEditor::showChannelMenu(juce::Point<int> screenPosition){
    static ProducerMenuLook look{200,ProducerMenuLook::Scope::popupAndSubmenus};
    juce::PopupMenu menu;
    menu.setLookAndFeel(&look);
    menu.addItem(1,TRANS("Insert PChannel"),valid_);
    menu.addItem(2,TRANS("Add/Remove PChannels"),valid_);
    menu.addItem(3,TRANS("Delete PChannel(s)"),valid_&&getNumRows()>0);
    menu.addSeparator();
    menu.addItem(4,TRANS("Properties"),valid_&&getNumRows()>0);
    const auto options=juce::PopupMenu::Options().withTargetComponent(list_.get())
        .withTargetScreenArea({screenPosition.x,screenPosition.y,1,1})
        .withParentComponent(getTopLevelComponent()).withMaximumNumColumns(1);
    menu.showMenuAsync(options,
        [safe=juce::Component::SafePointer<BandEditor>(this)](int action){
            if(!safe)return;
            if(action==1||action==2)safe->showChannels();
            else if(action==3)safe->deleteKeyPressed(static_cast<int>(safe->selected_));
            else if(action==4)safe->returnKeyPressed(static_cast<int>(safe->selected_));
        });
}
void BandEditor::showChannels(){
    if(!valid_||(channels_&&channels_->isCurrentlyModal()))return;
    channels_=std::make_unique<PChannelListDialog>(*this,bandChannels(band_),dm::bandChannelLimit);
    channels_->enterModalState(true,juce::ModalCallbackFunction::create(
        [safe=juce::Component::SafePointer<BandEditor>(this),dialog=juce::Component::SafePointer<PChannelListDialog>(channels_.get())](int result){
            if(!dialog)return;
            dialog->setVisible(false);
            if(!safe||result!=1||dialog->initial()==dialog->channels())return;
            const auto initial=dialog->initial(),selected=dialog->channels();
            safe->commit("Add/Remove Band PChannels",[&](auto& band){
                if(bandChannels(dm::inspectBand(band))!=initial)throw std::runtime_error("PChannels changed while the dialog was open. Reopen it to edit the current list.");
                dm::setBandPChannels(band,selected);
            });
        }),false);
}
void BandEditor::paint(juce::Graphics& output){
    desktop::paintEditorRegion(output,getLocalBounds(),"Band editor background",[](juce::Graphics& g){
        g.fillAll(juce::Colour(0xffeeeeee));
    });
}
void BandEditor::resized(){
    viewport_.setBounds(getLocalBounds());
    const auto stackedAt=[](int width){return width<570;};
    const auto wrapsToolsAt=[](int width){return width<500;};
    const auto bandHeightFor=[&](int width){
        return stackedAt(width)?narrowTableHeight+4+mixerHeight:std::max(wideTableHeight,mixerTopInset+mixerHeight);
    };
    const auto totalHeight=[&](int width){return bandTopInset+bandHeightFor(width)+4+(wrapsToolsAt(width)?56:28)+23+44+21+7;};
    const auto scrollWidth=totalHeight(getWidth())>getHeight()?viewport_.getScrollBarThickness():0;
    const int width=std::max(350,getWidth()-scrollWidth);
    const bool stacked=stackedAt(width),wrapTools=wrapsToolsAt(width);
    const int tableHeight=stacked?narrowTableHeight:wideTableHeight;
    const int bandHeight=bandHeightFor(width);
    content_.setSize(width,totalHeight(width));
    auto area=content_.getLocalBounds().withTrimmedLeft(7).withTrimmedRight(3).withTrimmedTop(bandTopInset);
    auto bandArea=area.removeFromTop(bandHeight);
    juce::Rectangle<int> graph;
    if(stacked){
        list_->setBounds(bandArea.removeFromTop(tableHeight));
        graph=bandArea.withTrimmedTop(4).withWidth(mixerWidth);
    }else{
        const int tableWidth=std::min(channelTableWidth,bandArea.getWidth()-2-std::min(mixerWidth,bandArea.getWidth()*43/100));
        list_->setBounds(bandArea.removeFromLeft(tableWidth).withHeight(tableHeight));
        bandArea.removeFromLeft(2);
        graph=bandArea.withTrimmedTop(mixerTopInset).withWidth(std::min(mixerWidth,bandArea.getWidth()));
    }
    mixer_->setBounds(graph.withHeight(mixerHeight));
    area.removeFromTop(4);
    auto toolbar=area.removeFromTop(28);
    add_.setBounds(toolbar.removeFromLeft(162).reduced(1,2));
    properties_.setBounds(toolbar.removeFromLeft(88).reduced(1,2));
    if(wrapTools)toolbar=area.removeFromTop(28);
    if(isRootEditor())insert_.setBounds(toolbar.removeFromLeft(125).reduced(1,2));
    assign_.setBounds(toolbar.removeFromLeft(96).reduced(1,2));
    const int keysWidth=std::min(area.getWidth(),channelTableWidth+4+mixerWidth);
    auto keyboardTools=area.removeFromTop(23).withWidth(keysWidth);
    noKeys_.setBounds(keyboardTools.removeFromRight(72).reduced(2,1));
    allKeys_.setBounds(keyboardTools.removeFromRight(72).reduced(2,1));
    downloadKeysLabel_.setBounds(keyboardTools);
    keyboard_->setBounds(area.removeFromTop(44).withWidth(keysWidth));
    notice_.setBounds(area.removeFromTop(21));
}
