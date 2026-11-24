#include "TimedEventDialogs.h"
#include "../appearance/ProducerLook.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <limits>
#include <stdexcept>

namespace desktop {
namespace {
namespace music=producer::music;
using music::Tick;
constexpr auto surface=0xffd4d0c8;
constexpr auto propertySurface=0xffefefef;
constexpr int noMotifItem=std::numeric_limits<int>::max();

std::unique_ptr<ProducerClassicComboBox> makeTriggerReferenceChoice(bool modeless) {
    if(!modeless)return std::make_unique<ProducerClassicComboBox>();
    auto choice=std::make_unique<ProducerListComboBox>(11,8);
    choice->popupStyle=ProducerListComboBox::PopupStyle::compact;
    choice->embedPopupWhenFits=true;
    choice->highlightValueWhilePopupOpen=false;
    return choice;
}

class TriggerTabLook final : public juce::LookAndFeel_V2 {
    int getTabButtonOverlap(int) override {return 0;}
    int getTabButtonBestWidth(juce::TabBarButton&,int) override {return 61;}
    void drawTabButton(juce::TabBarButton& tab,juce::Graphics& g,bool,bool) override {
        const auto area=tab.getLocalBounds().withTrimmedTop(tab.isFrontTab()?0:2);
        g.setColour(juce::Colour(propertySurface));
        g.fillRect(area);
        g.setColour(juce::Colour(0xff999999));
        g.drawRect(area);
        if(tab.isFrontTab()){
            g.setColour(juce::Colour(propertySurface));
            g.fillRect(area.reduced(1,0).removeFromBottom(1));
        }
        g.setColour(juce::Colours::black);
        g.setFont(juce::FontOptions(11.0f));
        g.drawText(tab.getButtonText(),area,juce::Justification::centred);
        if(tab.hasKeyboardFocus(false))drawProducerFocusDots(g,area.reduced(3));
    }
};

void label(juce::Component& parent,juce::Label& field,const juce::String& text,juce::Rectangle<int> bounds) {
    parent.addAndMakeVisible(field);
    field.setText(text,juce::dontSendNotification);
    field.setBounds(bounds);
}
void combo(juce::Component& parent,juce::ComboBox& field,const char* name,juce::Rectangle<int> bounds) {
    parent.addAndMakeVisible(field);
    field.setTitle(name);
    field.setBounds(bounds);
    field.setTextWhenNothingSelected("<None>");
}

class Positions final : public juce::Component {
public:
    Positions(music::MeterMap meter,Tick time,Tick logical,const char* measureName,bool compact=false,
        std::optional<Tick> scriptLength={})
        : meter_(std::move(meter)),time_(time),logical_(logical),scriptLength_(scriptLength) {
        const std::array names{measureName,"Beat","Tick"};
        const int firstColumn=compact?70:101, columnWidth=compact?68:92;
        const int startRow=compact?17:24,belongsRow=compact?32:53,rowHeight=compact?14:24;
        label(*this,labels_[0],compact?"Start Time:":"Start Time",{0,startRow,compact?66:92,rowHeight});
        label(*this,labels_[1],compact?"Belongs To:":"Belongs To",{0,belongsRow,compact?66:92,rowHeight});
        for(int column=0;column<3;++column)
            label(*this,labels_[column+2],names[column],{firstColumn+columnWidth*column,0,60,compact?14:22});
        for(std::size_t i=0;i<fields_.size();++i){
            auto& field=fields_[i];
            addAndMakeVisible(field);
            field.setTitle(juce::String(i<3?"Start Time ":"Belongs To ")+names[i%3]);
            field.setInputRestrictions(11,"0123456789-");
            field.setSelectAllWhenFocused(true);
            field.setColour(juce::TextEditor::textColourId,juce::Colours::black);
            const int x=firstColumn+columnWidth*static_cast<int>(i%3);
            const int y=i<3?startRow:belongsRow;
            field.setBounds(x,y,compact?42:81,rowHeight);
            if(compact){
                field.setFont(juce::FontOptions(11.0f));
                field.setIndents(3,0);
                field.onReturnKey=field.onFocusLost=[this]{if(committed)committed();};
                auto& spin=spins_[i];
                for(auto* button:{&spin.up,&spin.down}){
                    addAndMakeVisible(*button);
                    button->setTitle(field.getTitle()+(button==&spin.up?" up":" down"));
                    button->setWantsKeyboardFocus(false);
                }
                const int spinHeight=rowHeight/2;
                spin.up.setBounds(x+42,y,15,spinHeight);
                spin.down.setBounds(x+42,y+spinHeight,15,spinHeight);
                spin.up.onClick=[this,i]{step(i,1);};
                spin.down.onClick=[this,i]{step(i,-1);};
            }
        }
        reset(time,logical);
        if(compact)for(auto& item:labels_)item.setFont(juce::FontOptions(11.0f));
    }
    Tick start() const {
        if(!changed(0,3))return time_;
        if(scriptLength_)return meter_.time({number(0),beat(1),0})+number(2);
        return meter_.time({number(0),beat(1),number(2)});
    }
    Tick belongsTo() const {
        if(!changed(3,5)){
            if(scriptLength_&&changed(0,1)){
                auto belongs=meter_.position(logical_);
                belongs.measure+=number(0)-initial_[0].getLargeIntValue();
                return meter_.time(belongs);
            }
            return logical_;
        }
        return meter_.time({number(3),beat(4),0});
    }
    void setEscapeAction(const std::function<void()>& action) {
        for(auto& field:fields_)field.onEscapeKey=action;
    }
    void reset(Tick time,Tick logical) {
        time_=time;logical_=logical;
        const auto startBeat=scriptLength_?dm::scriptStartBeat(meter_,time,*scriptLength_):time;
        auto start=meter_.position(startBeat);
        if(scriptLength_)start.tick=time-startBeat;
        const auto belongs=meter_.position(logical);
        const std::array<Tick,5> values{start.measure,start.beat,start.tick,belongs.measure,belongs.beat};
        for(std::size_t i=0;i<fields_.size();++i){
            initial_[i]=juce::String(values[i]);
            if(fields_[i].getText()!=initial_[i])fields_[i].setText(initial_[i],false);
        }
    }
    void clearFields() {
        for(auto& field:fields_){
            field.clear();
            field.setColour(juce::TextEditor::backgroundColourId,juce::Colour(propertySurface));
        }
    }
    void paintOverChildren(juce::Graphics& g) override {
        if(isEnabled())return;
        for(const auto& field:fields_){
            const auto bounds=field.getBounds();
            g.setColour(juce::Colour(0xffa0a0a0));
            g.fillRect(bounds.withHeight(1));
            g.fillRect(bounds.withWidth(1));
            g.setColour(juce::Colours::white);
            g.fillRect(bounds.withTop(bounds.getBottom()-1));
        }
    }
    std::function<void()> committed;
private:
    music::MeterMap meter_;
    Tick time_,logical_;
    std::optional<Tick> scriptLength_;
    std::array<juce::Label,5> labels_;
    std::array<juce::TextEditor,5> fields_;
    struct Spin {ProducerSpinButton up{true},down{false};};
    std::array<Spin,5> spins_;
    std::array<juce::String,5> initial_;

    void step(std::size_t field,int delta) {
        auto& entry=fields_[field];
        const auto value=std::clamp<Tick>(entry.getText().getLargeIntValue(),INT32_MIN,INT32_MAX);
        const bool stepStartBar=field==0;
        const bool stepStartTick=field==2;
        const bool belongsToStartBeat=stepStartBar&&!scriptLength_&&fields_[3].getText().getLargeIntValue()==value&&
            fields_[4].getText().getLargeIntValue()==fields_[1].getText().getLargeIntValue();
        const auto next=juce::String(std::clamp<Tick>(value+delta,INT32_MIN,INT32_MAX));
        entry.setText(next,false);
        if(belongsToStartBeat)fields_[3].setText(next,false);
        if(committed)committed();
        if(stepStartBar||stepStartTick){
            entry.grabKeyboardFocus();
            entry.selectAll();
        }
    }

    bool changed(std::size_t begin,std::size_t end) const {
        for(auto i=begin;i<end;++i)if(fields_[i].getText().trim()!=initial_[i])return true;
        return false;
    }
    Tick number(std::size_t i) const {
        const auto text=fields_[i].getText().trim().toStdString();
        Tick value=0;
        const auto result=std::from_chars(text.data(),text.data()+text.size(),value);
        if(result.ec!=std::errc{}||result.ptr!=text.data()+text.size()||value<INT32_MIN||value>INT32_MAX)
            throw std::runtime_error("Enter a whole number for each musical position");
        return value;
    }
    int beat(std::size_t i) const {return static_cast<int>(number(i));}
};

template<class Reference> bool sameSource(const Reference& saved,const Reference& candidate) {
    if(saved.identity)return saved.identity==candidate.identity;
    if(!saved.filename.empty())return saved.filename==candidate.filename;
    return !saved.name.empty()&&saved.name==candidate.name;
}
template<class Source,class Reference> int savedChoice(const std::vector<Source>& choices,const Reference& saved) {
    int selected=0;
    for(std::size_t i=0;i<choices.size();++i)if(sameSource(saved,choices[i].reference)){
        if(selected)return 0;
        selected=static_cast<int>(i)+1;
    }
    return selected;
}
template<class Reference> juce::String savedLabel(const Reference& reference) {
    return "Saved: "+juce::String(reference.name.empty()?reference.filename:reference.name);
}
template<class Source> void addSources(juce::ComboBox& box,const std::vector<Source>& sources,int first=1) {
    for(std::size_t i=0;i<sources.size();++i)box.addItem(sources[i].label,first+static_cast<int>(i));
}

constexpr std::array<std::uint32_t,11> boundaries{0,dm::triggerGrid,dm::triggerBeat,dm::triggerBar,
    dm::triggerMarker,dm::triggerSegmentEnd,dm::triggerDefault,dm::triggerAlign|dm::triggerBeat,
    dm::triggerAlign|dm::triggerBar,dm::triggerAlign|dm::triggerSegmentEnd,dm::triggerQueue};
constexpr int queueItem=static_cast<int>(boundaries.size());
constexpr auto boundaryMask=dm::segmentBoundaryMask|dm::triggerMarker|dm::triggerDefault|dm::triggerAlign;
constexpr auto performanceBoundaryMask=boundaryMask&~dm::triggerMarker;
constexpr std::array performanceBoundaries{dm::triggerDefault,0u,dm::triggerGrid,dm::triggerBeat,dm::triggerBar,
    dm::triggerAlign|dm::triggerBeat,dm::triggerAlign|dm::triggerBar,dm::triggerAlign|dm::triggerSegmentEnd,
    dm::triggerSegmentEnd,dm::triggerQueue};
constexpr std::array<std::uint32_t,5> entryFlags{0,dm::triggerValidTick,dm::triggerValidGrid,dm::triggerValidBeat,dm::triggerValidBar};
constexpr std::array<std::uint32_t,3> invalidationFlags{0,dm::triggerNoInvalidate,dm::triggerInvalidatePrimary};
constexpr std::array deliveryFlags{dm::scriptPrepare,dm::scriptQueue,dm::scriptAtTime};

template<std::size_t N> void selectFlags(juce::ComboBox& box,const juce::StringArray& names,
    const std::array<std::uint32_t,N>& options,std::uint32_t value) {
    box.addItemList(names,1);
    const auto match=std::find(options.begin(),options.end(),value);
    if(match==options.end())box.addItem("Keep Saved Combination",static_cast<int>(N)+1);
    box.setSelectedId(static_cast<int>(match-options.begin())+1,juce::dontSendNotification);
}
void replaceFlags(std::uint32_t& flags,std::uint32_t mask,std::uint32_t value) {
    flags=(flags&~mask)|value;
}
}

class SegmentTriggerDialog::Form final : public juce::TabbedComponent {
public:
    Form(SegmentTriggerDialog* window,dm::SegmentTrigger original,music::MeterMap meter,
        std::vector<TriggerSource> segments,std::vector<TriggerSource> styles)
        : TabbedComponent(juce::TabbedButtonBar::TabsAtTop),window_(window),original_(std::move(original)),
          segments_(std::move(segments)),styles_(std::move(styles)),
          positions_(std::move(meter),original_.time,original_.logical,"Bar",window==nullptr),
          style_(makeTriggerReferenceChoice(window==nullptr)),
          motif_(makeTriggerReferenceChoice(window==nullptr)) {
        if(window_)setSize(430,287);
        else {
            setSize(391,172);
            setTabBarDepth(23);
            setIndent(4);
            setColour(juce::TabbedComponent::backgroundColourId,juce::Colour(propertySurface));
            getTabbedButtonBar().setLookAndFeel(&tabLook_);
            getTabbedButtonBar().setTitle("Segment/Motif Trigger Properties tabs");
        }
        const bool motif=original_.itemFlags&dm::triggerMotif;
        if(original_.reference){
            auto& sources=motif?styles_:segments_;
            if(const auto id=original_.reference->projectFileId()){
                const auto target=std::ranges::find_if(sources,[&](const auto& candidate){
                    return candidate.projectFileId==id&&
                        (motif||!original_.reference->identity||
                         candidate.reference.identity==original_.reference->identity||
                         candidate.duplicateSegmentGuid==original_.reference->identity);
                });
                if(target!=sources.end())initialSource_=static_cast<int>(target-sources.begin())+1;
            }else if(!(initialSource_=savedChoice(sources,*original_.reference))){
                sources.push_back({savedLabel(*original_.reference),*original_.reference,{}});
                initialSource_=static_cast<int>(sources.size());
            }
            if(motif&&initialSource_&&!original_.motif.empty()){
                auto& names=sources[static_cast<std::size_t>(initialSource_-1)].motifs;
                if(!names.contains(original_.motif))names.add(original_.motif);
            }
        }
        const auto bg=juce::Colour(window_?surface:propertySurface);
        addTab("Segment",bg,&segmentPage_,false);
        addTab("Boundary",bg,&boundaryPage_,false);
        for(auto* button:{&segmentType_,&motifType_}){
            segmentPage_.addAndMakeVisible(button);
            button->setRadioGroupId(1);
            button->onClick=[this]{updateSource();commitValue();};
        }
        segmentType_.setBounds(4,8,93,24);motifType_.setBounds(4,39,93,24);
        (motif?motifType_:segmentType_).setToggleState(true,juce::dontSendNotification);
        combo(segmentPage_,segment_,"Segment",{101,8,313,24});
        combo(segmentPage_,*style_,"Style",{101,39,151,24});
        combo(segmentPage_,*motif_,"Motif",{260,39,154,24});
        addSources(segment_,segments_);addSources(*style_,styles_);
        (motif?*style_:segment_).setSelectedId(initialSource_,juce::dontSendNotification);
        segment_.onChange=motif_->onChange=[this]{updateSource();commitValue();};
        style_->onChange=[this]{updateMotifs();updateSource();commitValue();};
        updateMotifs();
        if(motif&&initialSource_&&!original_.motif.empty())
            motif_->setSelectedId(styles_[initialSource_-1].motifs.indexOf(original_.motif)+1,juce::dontSendNotification);
        label(segmentPage_,labels_[0],"Type",{4,78,56,24});
        for(auto* button:{&primary_,&secondary_}){
            segmentPage_.addAndMakeVisible(button);
            button->setRadioGroupId(2);
            button->onClick=[this]{updateRole(true);commitValue();};
        }
        primary_.setBounds(62,78,87,24);secondary_.setBounds(151,78,102,24);
        (original_.playFlags&dm::triggerSecondary?secondary_:primary_).setToggleState(true,juce::dontSendNotification);
        segmentPage_.addAndMakeVisible(control_);
        control_.setBounds(254,78,164,24);
        control_.setToggleState(bool(original_.playFlags&dm::triggerControl),juce::dontSendNotification);
        control_.onClick=[this]{updateRole(true);commitValue();};
        segmentPage_.addAndMakeVisible(positions_);positions_.setBounds(4,120,416,80);
        label(segmentPage_,labels_[1],{}, {4,210,410,24});

        const auto field=[&](int row,const char* name,juce::ComboBox& box){
            const int y=10+row*34;
            label(boundaryPage_,labels_[row+2],name,{4,y,116,24});
            combo(boundaryPage_,box,name,{121,y,293,24});
        };
        if(window_){
            field(0,"Start Boundary",boundary_);field(1,"Valid Start",entry_);
            field(2,"Invalidation",invalidation_);field(3,"AudioPath",path_);
            selectFlags(boundary_,{"At Position","Next Grid","Next Beat","Next Bar","Next Play Marker","Segment End",
                "Default","Align to Beat","Align to Barline","Align to Segment","Primary Queue"},boundaries,original_.playFlags&boundaryMask);
            selectFlags(entry_,{"By Boundary","Time","Grid","Beat","Barline"},entryFlags,original_.playFlags&dm::validStartMask);
            selectFlags(invalidation_,{"Cut Off (Regenerate Secondary Segs)","Don't Cut Off","Don't Cut Off Secondary Segs"},
                invalidationFlags,original_.playFlags&dm::segmentInvalidationMask);
            boundary_.onChange=[this]{updateBoundary();commitValue();};
            entry_.onChange=invalidation_.onChange=[this]{commitValue();};
        }else{
            configureModelessLayout();
            configurePerformanceBoundary();
        }
        path_.addItemList({"Inherit","Use Target AudioPath"},1);
        path_.setSelectedId(original_.playFlags&dm::triggerUseAudioPath?2:1,juce::dontSendNotification);
        path_.onChange=[this]{commitValue();};
        updateSource();updateRole(false);
    }
    ~Form() override {positions_.committed={};clearTabs();getTabbedButtonBar().setLookAndFeel(nullptr);}

    void showEmptySelection() {
        segmentPage_.setEnabled(false);
        boundaryPage_.setEnabled(false);
        for(auto* radio:{&segmentType_,&motifType_,&primary_,&secondary_})
            radio->setToggleState(false,juce::dontSendNotification);
        positions_.clearFields();
        performance_.setSelectedId(0,juce::dontSendNotification);
        performance_.setTextWhenNothingSelected({});
        path_.setSelectedId(0,juce::dontSendNotification);
        path_.setTextWhenNothingSelected({});
        for(auto* radio:{&cutChoices_[0],&timingChoices_[0]})
            radio->setToggleState(false,juce::dontSendNotification);
    }

    dm::SegmentTrigger value() const {
        auto event=original_;
        const bool motif=motifType_.getToggleState();
        const int source=(motif?*style_:segment_).getSelectedId();
        const int choice=selectedMotif();
        if(window_&&(!source||(motif&&!choice)))throw std::runtime_error("Choose a Segment or Motif");
        const bool sameType=bool(original_.itemFlags&dm::triggerMotif)==motif;
        if(!source){
            if(!sameType||initialSource_){
                event.reference.reset();
                event.motif.clear();
            }
        }else{
            const auto& target=(motif?styles_:segments_).at(static_cast<std::size_t>(source-1));
            event.motif=motif&&choice?target.motifs[choice-1].toStdString():std::string{};
            if(!sameType||source!=initialSource_){
                event.reference=target.reference;
                if(sameType&&target.projectFileId&&original_.reference&&original_.reference->projectFileId()){
                    event.reference->projectAssociation=original_.reference->projectAssociation;
                    producer::formats::putGuid(event.reference->projectAssociation,0,*target.projectFileId);
                }
            }
        }
        replaceFlags(event.itemFlags,dm::triggerMotif,motif?dm::triggerMotif:0);
        event.time=positions_.start();event.logical=positions_.belongsTo();
        const auto role=secondary_.getToggleState()?dm::triggerSecondary|(control_.getToggleState()?dm::triggerControl:0):0;
        if(secondary_.getToggleState()!=bool(original_.playFlags&dm::triggerSecondary)||
            control_.getToggleState()!=bool(original_.playFlags&dm::triggerControl))
            replaceFlags(event.playFlags,dm::triggerSecondary|dm::triggerControl,role);
        replaceFlags(event.playFlags,dm::triggerUseAudioPath,path_.getSelectedId()==2?dm::triggerUseAudioPath:0);
        if(!window_){
            applyPerformanceBoundary(event.playFlags);
            return event;
        }
        const auto boundary=static_cast<std::size_t>(boundary_.getSelectedId()-1);
        if(boundary<boundaries.size()){
            const bool changed=(event.playFlags&boundaryMask)!=boundaries[boundary];
            replaceFlags(event.playFlags,boundaryMask,boundaries[boundary]);
            const auto entry=static_cast<std::size_t>(entry_.getSelectedId()-1);
            if(event.playFlags&dm::triggerAlign){
                if(entry<entryFlags.size())replaceFlags(event.playFlags,dm::validStartMask,entryFlags[entry]);
            }else if(changed)replaceFlags(event.playFlags,dm::validStartMask,0);
        }
        const auto invalidation=static_cast<std::size_t>(invalidation_.getSelectedId()-1);
        if(invalidation_.isEnabled()&&invalidation<invalidationFlags.size())
            replaceFlags(event.playFlags,dm::segmentInvalidationMask,invalidationFlags[invalidation]);
        return event;
    }
    std::function<void(const dm::SegmentTrigger&)> changed;
    std::function<void(const juce::String&)> failure;
private:
    SegmentTriggerDialog* window_;
    TriggerTabLook tabLook_;
    dm::SegmentTrigger original_;
    std::vector<TriggerSource> segments_,styles_;
    juce::Component segmentPage_,boundaryPage_;
    Positions positions_;
    std::array<juce::Label,6> labels_;
    ProducerRadioButton segmentType_{"Segment"},motifType_{"Motif"};
    ProducerRadioButton primary_{"Primary"},secondary_{"Secondary"};
    ProducerCheckBox control_{"Controlling Segment"};
    ProducerClassicComboBox segment_;
    std::unique_ptr<ProducerClassicComboBox> style_,motif_;
    juce::ComboBox boundary_,entry_,invalidation_,path_;
    ProducerGroupFrame sourcesFrame_{""},roleFrame_{"Type"};
    juce::Label segmentLabel_,motifLabel_;
    juce::Label boundaryName_,alignMessage_;
    ProducerGroupFrame performanceFrame_{"Performance Boundary"},alignFrame_{"Align Options"},timingFrame_{"Timing"};
    ProducerListComboBox performance_{11,static_cast<int>(performanceBoundaries.size())+1};
    ProducerCheckBox marker_{"Start at next marker"};
    std::array<ProducerRadioButton,4> alignChoices_{ProducerRadioButton("at any Time"),ProducerRadioButton("on any Grid"),
        ProducerRadioButton("on any Beat"),ProducerRadioButton("on any Barline")};
    std::array<ProducerRadioButton,3> cutChoices_{ProducerRadioButton("Cut Off (Regenerate Secondary Segs)"),
        ProducerRadioButton("Don't Cut Off"),ProducerRadioButton("Don't Cut Off Secondary Segs")};
    std::array<ProducerRadioButton,2> timingChoices_{ProducerRadioButton("Quick Response"),
        ProducerRadioButton("After Prepare Time")};
    int initialSource_=0;

    void currentTabChanged(int index,const juce::String&) override {
        if(window_||!segmentPage_.isEnabled())return;
        if(index==0&&segmentType_.isShowing())
            (motifType_.getToggleState()?motifType_:segmentType_).grabKeyboardFocus();
        else if(index==1&&marker_.isShowing()){
            auto& first=marker_.isEnabled()?static_cast<juce::Component&>(marker_):performance_;
            first.grabKeyboardFocus();
        }
    }

    void configureModelessLayout() {
        segmentPage_.addAndMakeVisible(sourcesFrame_);
        sourcesFrame_.setBounds(10,5,365,56);
        sourcesFrame_.toBack();
        segmentPage_.addAndMakeVisible(roleFrame_);
        roleFrame_.setBounds(10,64,365,29);
        roleFrame_.toBack();
        labels_[0].setVisible(false);
        labels_[1].setVisible(false);
        segmentType_.setBounds(14,14,72,18);
        motifType_.setBounds(14,39,72,18);
        label(segmentPage_,segmentLabel_,"Segment:",{79,17,52,18});
        label(segmentPage_,motifLabel_,"Motif:",{79,39,52,18});
        segmentLabel_.setFont(juce::FontOptions(11.0f));
        motifLabel_.setFont(juce::FontOptions(11.0f));
        segment_.setBounds(131,17,237,18);
        style_->setBounds(132,17,236,18);
        for(auto* source:{&segment_,style_.get(),motif_.get()})source->setTextWhenNothingSelected({});
        motif_->paintValue=[this](juce::Graphics& g,juce::Rectangle<int> area,const juce::String& text,juce::Colour){
            if(text.isEmpty())g.setColour(juce::Colours::black);
            g.drawFittedText(text.isEmpty()?motif_->getDescription():text,area.reduced(1,0),juce::Justification::centredLeft,1);
        };
        primary_.setBounds(54,72,91,19);
        secondary_.setBounds(153,72,88,19);
        control_.setBounds(245,72,128,19);
        positions_.setBounds(10,95,365,46);
        positions_.committed=[this]{commitValue();};
    }

    void configureBoundaryRadios(auto& choices,int group,int x,int y,int width,int rowHeight) {
        for(auto& radio:choices){
            radio.setRadioGroupId(group,juce::dontSendNotification);
            radio.onClick=[this]{commitValue();};
            boundaryPage_.addAndMakeVisible(radio);
            radio.setBounds(x,y,width,rowHeight);
            y+=rowHeight;
        }
    }

    void configurePerformanceBoundary() {
        label(boundaryPage_,boundaryName_,{},{6,6,372,14});
        boundaryName_.setFont(juce::FontOptions(11.0f));
        boundaryName_.setBorderSize({0,2,0,2});
        boundaryName_.setColour(juce::Label::outlineColourId,juce::Colour(0xffc4c4c4));
        label(boundaryPage_,alignMessage_,"If no enter switchpoints\n(destination), switch:",{213,30,154,22});
        alignMessage_.setFont(juce::FontOptions(11.0f));
        alignMessage_.setBorderSize({});
        for(auto* group:{&performanceFrame_,&alignFrame_,&timingFrame_}){
            group->setInterceptsMouseClicks(false,false);
            boundaryPage_.addAndMakeVisible(*group);
            group->toBack();
        }
        performanceFrame_.setBounds(8,20,190,85);
        alignFrame_.setBounds(204,20,170,76);
        timingFrame_.setBounds(204,97,170,32);
        boundaryPage_.addAndMakeVisible(marker_);
        marker_.setBounds(17,45,175,17);
        marker_.setExplicitFocusOrder(1);
        marker_.setToggleState((original_.playFlags&dm::triggerMarker)!=0,juce::dontSendNotification);
        marker_.onClick=[this]{commitValue();};
        combo(boundaryPage_,performance_,"Performance Boundary",{20,87,166,17});
        performance_.setExplicitFocusOrder(2);
        performance_.popupStyle=ProducerListComboBox::PopupStyle::compact;
        performance_.highlightValueWhilePopupOpen=false;
        selectFlags(performance_,{"Segment's Default","Immediate","Grid","Beat","Barline","Align to Beat",
            "Align to Barline","Align to Segment","End of Segment","End of Segment Queue"},
            performanceBoundaries,original_.playFlags&performanceBoundaryMask);
        configureBoundaryRadios(alignChoices_,3,222,52,145,11);
        constexpr int cutTop=106,cutRowHeight=11;
        configureBoundaryRadios(cutChoices_,4,8,cutTop,188,cutRowHeight);
        for(std::size_t i=0;i<cutChoices_.size();++i)
            cutChoices_[i].setTopLeftPosition(8,cutTop+cutRowHeight*static_cast<int>((i+2)%cutChoices_.size()));
        configureBoundaryRadios(timingChoices_,5,223,107,147,11);
        const auto savedEntry=original_.playFlags&dm::validStartMask;
        for(std::size_t i=0;i<alignChoices_.size();++i)
            alignChoices_[i].setToggleState(savedEntry==entryFlags[i+1],juce::dontSendNotification);
        const auto savedCut=original_.playFlags&dm::segmentInvalidationMask;
        for(std::size_t i=0;i<cutChoices_.size();++i)
            cutChoices_[i].setToggleState(savedCut==invalidationFlags[i],juce::dontSendNotification);
        timingChoices_[(original_.playFlags&dm::triggerAfterPrepare)?1:0].setToggleState(true,juce::dontSendNotification);
        combo(boundaryPage_,path_,"AudioPath",{274,129,100,11});
        label(boundaryPage_,labels_[5],"AudioPath",{204,129,70,11});
        labels_[5].setFont(juce::FontOptions(10.0f));
        performance_.onChange=[this]{
            const auto mode=selectedPerformanceBoundary();
            if(mode&(dm::triggerAlign|dm::triggerQueue))marker_.setToggleState(false,juce::dontSendNotification);
            if(mode&dm::triggerAlign){
                if(std::none_of(alignChoices_.begin(),alignChoices_.end(),[](const auto& choice){return choice.getToggleState();}))
                    alignChoices_.front().setToggleState(true,juce::dontSendNotification);
            }else{
                for(auto& choice:alignChoices_)choice.setToggleState(false,juce::dontSendNotification);
            }
            updateBoundary();
            commitValue();
        };
    }

    std::uint32_t selectedPerformanceBoundary() const {
        const auto index=static_cast<std::size_t>(performance_.getSelectedId()-1);
        return index<performanceBoundaries.size()?performanceBoundaries[index]:original_.playFlags&performanceBoundaryMask;
    }

    void applyPerformanceBoundary(std::uint32_t& flags) const {
        const auto mode=selectedPerformanceBoundary();
        const bool changed=(flags&performanceBoundaryMask)!=mode;
        replaceFlags(flags,performanceBoundaryMask,mode);
        replaceFlags(flags,dm::triggerMarker,marker_.getToggleState()?dm::triggerMarker:0);
        replaceFlags(flags,dm::triggerAfterPrepare,timingChoices_[1].getToggleState()?dm::triggerAfterPrepare:0);
        if(mode&dm::triggerAlign){
            for(std::size_t i=0;i<alignChoices_.size();++i)
                if(alignChoices_[i].getToggleState())replaceFlags(flags,dm::validStartMask,entryFlags[i+1]);
        }else if(changed)replaceFlags(flags,dm::validStartMask,0);
        for(std::size_t i=0;i<cutChoices_.size();++i)
            if(cutChoices_[i].getToggleState())replaceFlags(flags,dm::segmentInvalidationMask,invalidationFlags[i]);
    }

    void commitValue() {
        if(!changed||!original_.issue.empty())return;
        try {changed(value());}
        catch(const std::exception& e){if(failure)failure(e.what());}
    }

    void updateMotifs() {
        motif_->clear(juce::dontSendNotification);
        const auto id=style_->getSelectedId();
        if(id<=0)return;
        if(!window_)motif_->addItem("<None>",noMotifItem);
        motif_->addItemList(styles_[id-1].motifs,1);
        if(!window_)motif_->setSelectedId(noMotifItem,juce::dontSendNotification);
    }
    int selectedMotif() const {
        const auto id=motif_->getSelectedId();
        return id==noMotifItem?0:id;
    }
    void updateSource() {
        const bool motif=motifType_.getToggleState();
        segment_.setEnabled(!motif&&!segments_.empty());
        style_->setEnabled(motif&&!styles_.empty());
        motif_->setEnabled(motif&&motif_->getNumItems()>0);
        if(!window_){
            segmentLabel_.setText(motif?"Style:":"Segment:",juce::dontSendNotification);
            segmentLabel_.setJustificationType(motif?juce::Justification::centredRight:juce::Justification::centredLeft);
            motifLabel_.setJustificationType(juce::Justification::centredRight);
            motifLabel_.setEnabled(motif);
            segment_.setVisible(!motif);
            style_->setVisible(motif);
            motif_->setBounds(motif?132:131,39,motif?236:237,18);
            if(motif){
                motif_->setColour(juce::ComboBox::backgroundColourId,juce::Colours::white);
                motif_->setColour(juce::ComboBox::arrowColourId,juce::Colours::black);
            }else{
                motif_->removeColour(juce::ComboBox::backgroundColourId);
                motif_->removeColour(juce::ComboBox::arrowColourId);
            }
            motif_->setDescription(motif&&!style_->getSelectedId()?"<Select Style Above>":"");
            motif_->repaint();
            juce::String name;
            const auto id=(motif?*style_:segment_).getSelectedId();
            if(id>0){
                const auto& reference=(motif?styles_:segments_)[static_cast<std::size_t>(id-1)].reference;
                name=juce::String(reference.name.empty()?reference.filename:reference.name);
                if(motif&&selectedMotif()>0)name=motif_->getText()+" ("+name+")";
            }
            boundaryName_.setText(name,juce::dontSendNotification);
        }
        const bool assigned=motif?style_->getSelectedId()&&selectedMotif():segment_.getSelectedId()!=0;
        if(window_)window_->getButton("OK")->setEnabled(assigned&&original_.issue.empty());
        labels_[1].setText(original_.issue.empty()?(assigned?juce::String{}:
            motif?"Choose a Style and Motif.":"Choose a Segment."):juce::String(original_.issue),juce::dontSendNotification);
    }
    void updateBoundary() {
        if(!window_){
            const auto mode=selectedPerformanceBoundary();
            const bool aligned=(mode&dm::triggerAlign)!=0;
            marker_.setEnabled(!aligned&&!(mode&dm::triggerQueue));
            alignMessage_.setColour(juce::Label::textColourId,aligned?juce::Colours::black:juce::Colours::grey);
            for(auto& choice:alignChoices_)choice.setEnabled(aligned);
            cutChoices_.front().setButtonText(mode==dm::triggerDefault?
                "Use Target Boundary Invalidation":"Cut Off (Regenerate Secondary Segs)");
            return;
        }
        const auto i=static_cast<std::size_t>(boundary_.getSelectedId()-1);
        entry_.setEnabled(i<boundaries.size()&&(boundaries[i]&dm::triggerAlign));
        invalidation_.setEnabled(primary_.getToggleState()||control_.getToggleState());
        invalidation_.changeItemText(1,i<boundaries.size()&&boundaries[i]==dm::triggerDefault?
            "Use Target Boundary Invalidation":"Cut Off (Regenerate Secondary Segs)");
    }
    void updateRole(bool changed) {
        const bool primary=primary_.getToggleState();
        if(primary&&changed)control_.setToggleState(false,juce::dontSendNotification);
        control_.setEnabled(!primary);
        auto& box=window_?boundary_:static_cast<juce::ComboBox&>(performance_);
        const int queue=window_?queueItem:static_cast<int>(performanceBoundaries.size());
        box.setItemEnabled(queue,primary);
        if(changed&&!primary&&box.getSelectedId()==queue)
            box.setSelectedId(window_?1:2,juce::dontSendNotification);
        updateBoundary();
    }
};

SegmentTriggerDialog::SegmentTriggerDialog(juce::Component& owner,dm::SegmentTrigger event,music::MeterMap meter,
    std::vector<TriggerSource> segments,std::vector<TriggerSource> styles,juce::String title)
    : AlertWindow(title,{},juce::MessageBoxIconType::NoIcon,&owner) {
    setLookAndFeel(&owner.getLookAndFeel());
    addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
    addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    form_=std::make_unique<Form>(this,std::move(event),std::move(meter),std::move(segments),std::move(styles));
    addCustomComponent(form_.get());
}
SegmentTriggerDialog::~SegmentTriggerDialog(){removeCustomComponent(0);}
dm::SegmentTrigger SegmentTriggerDialog::value() const {return form_->value();}

std::unique_ptr<juce::TabbedComponent> SegmentTriggerDialog::modelessEditor(dm::SegmentTrigger event,music::MeterMap meter,
    std::vector<TriggerSource> segments,std::vector<TriggerSource> styles,
    std::function<void(const dm::SegmentTrigger&)> change,std::function<void(const juce::String&)> failure) {
    auto form=std::make_unique<Form>(nullptr,std::move(event),std::move(meter),std::move(segments),std::move(styles));
    form->changed=std::move(change);
    form->failure=std::move(failure);
    return form;
}

std::unique_ptr<juce::TabbedComponent> SegmentTriggerDialog::modelessEmpty(music::MeterMap meter) {
    auto form=std::make_unique<Form>(nullptr,dm::SegmentTrigger{},std::move(meter),
        std::vector<TriggerSource>{},std::vector<TriggerSource>{});
    form->showEmptySelection();
    return form;
}

namespace {
std::unique_ptr<juce::ComboBox> scriptChoice(bool modeless,int emptyPopupHeight=0) {
    if(!modeless)return std::make_unique<juce::ComboBox>();
    auto choice=std::make_unique<ProducerListComboBox>(15,7);
    choice->popupStyle=ProducerListComboBox::PopupStyle::compact;
    choice->embedPopupWhenFits=true;
    choice->emptyPopupHeight=emptyPopupHeight;
    return choice;
}
}

class ScriptRoutineDialog::Form final : public juce::Component {
public:
    Form(ScriptRoutineDialog* window,dm::ScriptTrackEvent original,music::MeterMap meter,Tick length,
        std::vector<ScriptSource> scripts)
        : window_(window),original_(std::move(original)),scripts_(std::move(scripts)),
          positions_(std::move(meter),original_.time,original_.logical,"Measure",!window,length),
          script_(scriptChoice(!window,167)),routine_(scriptChoice(!window,167)) {
        if(original_.reference){
            const auto match=savedChoice(scripts_,*original_.reference);
            if(match)initialSource_=match+1;
            else {
                scripts_.push_back({savedLabel(*original_.reference),*original_.reference,{},false});
                initialSource_=static_cast<int>(scripts_.size())+1;
            }
            if(window_&&!original_.routine.empty()){
                auto& names=scripts_[static_cast<std::size_t>(initialSource_-2)].routines;
                if(!names.contains(original_.routine))names.add(original_.routine);
            }
        }
        for(auto& source:scripts_)source.routines.sort(true);
        const int labelX=window_?4:12, inputX=window_?99:85;
        label(*this,labels_[0],"Script",{labelX,8,inputX-labelX-3,24});combo(*this,*script_,"Script",{inputX,8,324,24});
        label(*this,labels_[1],"Routine",{labelX,40,inputX-labelX-3,24});combo(*this,*routine_,"Routine",{inputX,40,324,24});
        if(!original_.reference&&!original_.routine.empty()){
            initialSource_=0;
            script_->setTextWhenNothingSelected({});
        }else if(window_)script_->addItem("<None>",1);
        addSources(*script_,scripts_,2);
        script_->setSelectedId(initialSource_,juce::dontSendNotification);
        updateRoutines();
        selectSavedRoutine();
        script_->onChange=[this]{
            updateRoutines();
            if(!window_&&script_->getSelectedId()==initialSource_)selectSavedRoutine();
            if(window_)updateButton();
        };
        routine_->onChange=[this]{if(window_)updateButton();else commit();};
        const std::array widths=window_?std::array{122,151,137}:std::array{105,132,130};
        const auto timing=std::find(deliveryFlags.begin(),deliveryFlags.end(),original_.timing);
        const auto selected=static_cast<std::size_t>(timing-deliveryFlags.begin());
        const auto choiceCount=selected==deliveryFlags.size()?timing_.size():deliveryFlags.size();
        addAndMakeVisible(timingGroup_);
        timingGroup_.setBounds(4,68,419,choiceCount>deliveryFlags.size()?65:43);
        int x=6;
        for(std::size_t i=0;i<choiceCount;++i){
            auto& button=timing_[i];
            button.setRadioGroupId(1);
            addAndMakeVisible(button);
            button.setBounds(i==3?6:x,i==3?107:81,i==3?200:widths[i],24);
            button.setToggleState(i==selected,juce::dontSendNotification);
            if(!window_)button.onClick=[this]{commit();};
            button.moveSelection=[this,i,choiceCount](int direction){
                const auto count=static_cast<int>(choiceCount);
                auto& next=timing_[static_cast<std::size_t>((static_cast<int>(i)+direction+count)%count)];
                next.grabKeyboardFocus();
                next.triggerClick();
            };
            if(i<3)x+=widths[i];
        }
        addAndMakeVisible(positions_);
        positions_.setBounds(window_?4:12,window_||choiceCount>deliveryFlags.size()?139:122,window_?416:316,window_?80:49);
        positions_.setEscapeAction([this]{
            if(window_)window_->exitModalState(0);
            else positions_.reset(original_.time,original_.logical);
        });
        if(window_)updateButton();
        else positions_.committed=[this]{commit();};
        setSize(window_?430:391,window_?238:190);
    }
    void resized() override {
        if(window_)return;
        script_->setBounds(85,8,std::max(1,getWidth()-97),24);
        routine_->setBounds(85,40,std::max(1,getWidth()-97),24);
        timingGroup_.setSize(std::max(1,getWidth()-8),timingGroup_.getHeight());
    }
    void mouseDown(const juce::MouseEvent& event) override {
        constexpr int moveMargin=12;
        dragWindow_=!window_&&event.mods.isLeftButtonDown()&&event.y>=getHeight()-moveMargin
            ?findParentComponentOfClass<juce::DocumentWindow>():nullptr;
        if(auto* floating=dragWindow_.getComponent())
            dragOrigin_=floating->getPosition();
    }
    void mouseDrag(const juce::MouseEvent& event) override {
        if(auto* floating=dragWindow_.getComponent())
            floating->setBoundsConstrained(floating->getBounds().withPosition(dragOrigin_+event.getOffsetFromDragStart()));
    }
    void mouseUp(const juce::MouseEvent&) override {dragWindow_=nullptr;}
    void showEmptySelection(bool multiple) {
        script_->setText(multiple?"Multiple Routines Selected":juce::String{},juce::dontSendNotification);
        script_->setTextWhenNothingSelected({});
        routine_->setTextWhenNothingSelected({});
        for(auto& button:timing_)button.setToggleState(false,juce::dontSendNotification);
        positions_.clearFields();
        setEnabled(false);
    }
    std::function<bool(const dm::ScriptTrackEvent&)> changed;
    std::function<void(const std::string&)> failure;
    dm::ScriptTrackEvent value() const {
        auto event=original_;
        const auto source=script_->getSelectedId();
        if(source>1){
            const auto& choice=scripts_.at(static_cast<std::size_t>(source-2));
            if(source!=initialSource_)event.reference=choice.reference;
            event.routine=routine_->getText().toStdString();
        }
        event.time=positions_.start();event.logical=positions_.belongsTo();
        for(std::size_t i=0;i<deliveryFlags.size();++i)
            if(timing_[i].getToggleState())event.timing=deliveryFlags[i];
        return event;
    }
private:
    ScriptRoutineDialog* window_;
    dm::ScriptTrackEvent original_;
    std::vector<ScriptSource> scripts_;
    Positions positions_;
    std::array<juce::Label,2> labels_;
    std::unique_ptr<juce::ComboBox> script_,routine_;
    ProducerGroupFrame timingGroup_{"Timing"};
    std::array<ProducerRadioButton,4> timing_{ProducerRadioButton{"Quick response"},
        ProducerRadioButton{"Before Time Stamp"},ProducerRadioButton{"At Time Stamp"},
        ProducerRadioButton{"Keep Saved Timing"}};
    int initialSource_=1;
    juce::Component::SafePointer<juce::DocumentWindow> dragWindow_;
    juce::Point<int> dragOrigin_;

    void updateRoutines() {
        routine_->clear(juce::dontSendNotification);
        bool showEmptyList=false;
        if(const auto id=script_->getSelectedId();id>1){
            const auto& source=scripts_[id-2];
            // Keep the saved name visible while choosing a routine for another Script.
            // Set it before adding candidates so even an identical name requires selection.
            if(!window_&&id!=initialSource_)
                routine_->setText(juce::String(original_.routine),juce::dontSendNotification);
            routine_->addItemList(source.routines,1);
            showEmptyList=!window_&&source.available;
        }else if(id==initialSource_&&!original_.reference&&!original_.routine.empty())
            routine_->addItem(original_.routine,1);
        routine_->setEnabled(routine_->getNumItems()>0||showEmptyList);
    }
    void selectSavedRoutine() {
        if(initialSource_>1&&!original_.routine.empty())
            routine_->setText(original_.routine,juce::dontSendNotification);
        else if(!original_.reference&&!original_.routine.empty())
            routine_->setSelectedId(1,juce::dontSendNotification);
    }
    bool ready() const {
        const auto source=script_->getSelectedId();
        const bool unassigned=source==initialSource_&&!original_.reference;
        const bool keepsSavedRoutine=source==initialSource_&&!original_.routine.empty()&&
            routine_->getText()==juce::String(original_.routine);
        return original_.issue.empty()&&(unassigned||(source>1&&(routine_->getSelectedId()>0||keepsSavedRoutine)));
    }
    void updateButton() {window_->getButton("OK")->setEnabled(ready());}
    void commit() {
        if(!changed||!ready())return;
        try{
            const auto event=value();
            if(event==original_||!changed(event))return;
            original_=event;
            initialSource_=script_->getSelectedId();
            positions_.reset(event.time,event.logical);
        }catch(const std::exception& e){
            positions_.reset(original_.time,original_.logical);
            script_->setSelectedId(initialSource_,juce::dontSendNotification);
            updateRoutines();
            selectSavedRoutine();
            const auto selected=std::find(deliveryFlags.begin(),deliveryFlags.end(),original_.timing)-deliveryFlags.begin();
            timing_[static_cast<std::size_t>(selected)].setToggleState(true,juce::dontSendNotification);
            if(failure)failure(e.what());
        }
    }
};

ScriptRoutineDialog::ScriptRoutineDialog(juce::Component& owner,dm::ScriptTrackEvent event,music::MeterMap meter,Tick length,
    std::vector<ScriptSource> scripts)
    : AlertWindow("Script Routine Properties",{},juce::MessageBoxIconType::NoIcon,&owner) {
    setLookAndFeel(&owner.getLookAndFeel());
    addButton("OK",1,juce::KeyPress(juce::KeyPress::returnKey));
    addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
    form_=std::make_unique<Form>(this,std::move(event),std::move(meter),length,std::move(scripts));
    form_->setExplicitFocusOrder(1);
    getButton("OK")->setExplicitFocusOrder(2);
    getButton("Cancel")->setExplicitFocusOrder(3);
    addCustomComponent(form_.get());
}
ScriptRoutineDialog::~ScriptRoutineDialog(){removeCustomComponent(0);}
dm::ScriptTrackEvent ScriptRoutineDialog::value() const {return form_->value();}
std::unique_ptr<juce::Component> ScriptRoutineDialog::modelessEditor(
    const dm::ScriptTrackEvent* event,bool multiple,music::MeterMap meter,Tick length,std::vector<ScriptSource> scripts,
    std::function<bool(const dm::ScriptTrackEvent&)> change,std::function<void(const std::string&)> failure) {
    std::stable_sort(scripts.begin(),scripts.end(),[](const auto& left,const auto& right){
        const auto labelOrder=left.label.compareNatural(right.label);
        if(labelOrder!=0)return labelOrder<0;
        return juce::String(left.reference.filename).compareNatural(juce::String(right.reference.filename))<0;
    });
    auto form=std::make_unique<Form>(nullptr,event?*event:dm::ScriptTrackEvent{},std::move(meter),length,std::move(scripts));
    if(event){
        form->changed=std::move(change);
        form->failure=std::move(failure);
    }else form->showEmptySelection(multiple);
    return form;
}
}
