#include "StyleEditor.h"
#include "EditCommands.h"
#include "../appearance/ReskiaRaster.h"
#include <algorithm>
#include <bit>
#include <charconv>

namespace dm=producer::formats::directmusic;
namespace {
long long integer(const juce::String& text,long long low,long long high) {
    const auto input=text.trim().toStdString();long long value=0;
    const auto result=std::from_chars(input.data(),input.data()+input.size(),value);
    if(result.ec!=std::errc{}||result.ptr!=input.data()+input.size()||value<low||value>high)
        throw std::runtime_error("Enter a whole number within the field's range");
    return value;
}
std::uint32_t hex(const juce::String& text) {
    auto input=text.trim().toStdString();if(input.starts_with("0x")||input.starts_with("0X"))input.erase(0,2);
    std::uint32_t value=0;const auto result=std::from_chars(input.data(),input.data()+input.size(),value,16);
    if(result.ec!=std::errc{}||result.ptr!=input.data()+input.size())throw std::runtime_error("Enter up to eight hexadecimal digits");
    return value;
}
dm::StyleMeter meter(const StyleForm& form,std::size_t first) {
    return {static_cast<unsigned>(integer(form.value(first),1,255)),static_cast<unsigned>(integer(form.value(first+1),1,256)),
        static_cast<unsigned>(integer(form.value(first+2),1,65535))};
}
void addMeter(StyleForm& form,dm::StyleMeter value) {
    form.add("Beats per Measure",juce::String(value.beats));form.add("Beat Denominator",juce::String(value.denominator));
    form.add("Grids per Beat",juce::String(value.grids));
}
bool isContextMenuKey(const juce::KeyPress& key) {
    return key.getKeyCode()==juce::KeyPress::F10Key&&key.getModifiers().isShiftDown();
}
juce::Rectangle<int> popupAnchor(const juce::MouseEvent& event) {
    const auto p=event.getScreenPosition();
    return {p.x,p.y,1,1};
}
constexpr std::array styleHeadings{"Name","Length","Time Sig","Groove Range","Dest Range","Embellishment","Chord Rhythm"};
constexpr std::array<std::pair<unsigned,char>,4> embellishmentSlots{{{4,'I'},{1,'F'},{2,'B'},{8,'E'}}};
constexpr int motifRulerHeight=33,motifChordHeight=22,motifPartHeight=23;
constexpr int motifSwitchHeight=18,motifCCHeight=22,motifControlsHeight=124;
constexpr int variationButtonHeight=15;

class StyleHeaderLook final : public ProducerTableHeaderLook {
    void drawTableHeaderBackground(juce::Graphics& output,juce::TableHeaderComponent& header) override {
        ProducerTableHeaderLook::drawTableHeaderBackground(output,header);
        // Producer draws captions at different offsets from the row values.
        constexpr std::array offsets{3,93,135,201,296,381,477};
        const auto bounds=header.getLocalBounds();
        desktop::paintEditorRegion(output, bounds, "Style list captions", [&](juce::Graphics& g) {
            g.setColour(juce::Colours::black);
            g.setFont(juce::FontOptions(11));
            for(std::size_t i=0;i<offsets.size();++i)
                g.drawText(styleHeadings[i],bounds.withTrimmedLeft(offsets[i]),juce::Justification::centredLeft);
        });
    }
    void drawTableHeaderColumn(juce::Graphics&,juce::TableHeaderComponent&,const juce::String&,int,int,int,bool,bool,int) override {}
};

class StyleValueLabel final : public juce::Label {
public:
    explicit StyleValueLabel(int column):column_(column){}
private:
    void paint(juce::Graphics& output) override {
        desktop::paintEditorRegion(output, getLocalBounds(), "Style list range and flag values",
                                   [this](juce::Graphics& g) { paintValue(g); });
    }
    void paintValue(juce::Graphics& g) {
        const auto text=getText();
        auto area=getLocalBounds().withTrimmedLeft(3);
        g.setFont(getFont());
        g.setColour(findColour(juce::Label::textColourId));
        if(column_==6){
            const auto raw=text.indexOf("0x");
            const auto flags=raw<0?text:text.substring(0,raw);
            for(const auto& [_,letter]:embellishmentSlots){
                const auto slot=area.removeFromLeft(12);
                if(flags.containsChar(letter))g.drawText(juce::String::charToString(letter),slot,juce::Justification::centredLeft);
            }
            if(raw>=0)g.drawText(text.substring(raw),area,juce::Justification::centredLeft);
        }else{
            const auto low=area.removeFromLeft(26);
            g.drawText(text.upToFirstOccurrenceOf(" ",false,false),low,juce::Justification::centredLeft);
            g.drawText(text.fromLastOccurrenceOf(" ",false,false),area,juce::Justification::centredLeft);
        }
    }
    const int column_;
};
}

void StylePaneLabel::paint(juce::Graphics& output) {
    desktop::paintEditorRegion(output, getLocalBounds(), "Style pane labels",
                               [this](juce::Graphics& g) { juce::Label::paint(g); });
}

void StyleForm::clear(){rows_.clear();}
StyleForm::Row::Row(const juce::String& title){
    label.setText(title,juce::dontSendNotification);
    label.setFont(juce::FontOptions(12));
}
void StyleForm::add(const juce::String& title,const juce::String& value) {
    auto row=std::make_unique<Row>(title);addAndMakeVisible(row->label);addAndMakeVisible(row->text);
    useReskiaTextEditor(row->text, "Style and Pattern form fields");
    row->text.setTitle(title);row->text.setFont(juce::FontOptions(12));row->text.setColour(juce::TextEditor::textColourId,juce::Colours::black);
    row->text.setSelectAllWhenFocused(true);row->text.setText(value,juce::dontSendNotification);
    row->text.onReturnKey=[safe=juce::Component::SafePointer<StyleForm>(this)]{juce::MessageManager::callAsync([safe]{if(safe&&safe->apply)safe->apply();});};
    row->text.onEscapeKey=[safe=juce::Component::SafePointer<StyleForm>(this)]{juce::MessageManager::callAsync([safe]{if(safe&&safe->cancel)safe->cancel();});};
    rows_.push_back(std::move(row));
}
void StyleForm::addChoice(const juce::String& title,std::span<const std::pair<int,juce::String>> choices,int value){
    auto row=std::make_unique<Row>(title);
    row->choice=std::make_unique<ProducerListComboBox>(16,8);
    auto& choice=*row->choice;
    choice.setTitle(title);
    for(const auto& [id,label]:choices)choice.addItem(label,id+1);
    if(std::ranges::none_of(choices,[value](const auto& item){return item.first==value;}))
        choice.addItem(juce::String(value),value+1);
    choice.setSelectedId(value+1,juce::dontSendNotification);
    addAndMakeVisible(row->label);
    addAndMakeVisible(choice);
    rows_.push_back(std::move(row));
}
juce::String StyleForm::value(std::size_t index) const{
    const auto& row=*rows_.at(index);
    return row.choice?juce::String(row.choice->getSelectedId()-1):row.text.getText();
}
void StyleForm::resized(){
    const int width=std::max(80,(getWidth()-18)/2);
    for(std::size_t i=0;i<rows_.size();++i){
        const int x=6+static_cast<int>(i%2)*(width+6),y=static_cast<int>(i/2)*48;
        auto& row=*rows_[i];
        row.label.setBounds(x,y,width,19);
        (row.choice?static_cast<juce::Component&>(*row.choice):row.text).setBounds(x,y+20,width,24);
    }
}

class StyleEditor::List final:public juce::Component,private juce::TableListBoxModel {
    class Table final : public juce::TableListBox {
    public:
        Table(const char* name,List& list):TableListBox(name,&list),list_(list){}
    private:
        void paint(juce::Graphics& output) override {
            desktop::paintEditorRegion(output, getLocalBounds(), "Style list background",
                                       [this](juce::Graphics& g) { juce::ListBox::paint(g); });
        }
        juce::String getNameForRow(int row) override {return list_.getCellTooltip(row,1);}
        List& list_;
    };
public:
    List(StyleEditor& owner,bool motifs):owner_(owner),motifs_(motifs),
        table_(motifs?"Motifs":"Patterns",*this){
        addAndMakeVisible(table_);
        table_.setTitle(motifs?"Motifs":"Patterns");
        table_.setRowHeight(14);
        table_.setHeaderHeight(motifs?0:19);
        table_.getHeader().setLookAndFeel(&headerLook_);
        const std::array widths{85,37,55,78,69,83,160};
        for(std::size_t i=0;i<styleHeadings.size();++i)
            table_.getHeader().addColumn(styleHeadings[i],static_cast<int>(i)+1,widths[i],24,-1,juce::TableHeaderComponent::visible);
    }
    ~List() override{table_.getHeader().setLookAndFeel(nullptr);table_.setModel(nullptr);}
    void update(){
        const juce::ScopedValueSetter<bool> guard(selecting_,true);
        indices_.clear();
        for(std::size_t i=0;i<owner_.view_.patterns.size();++i)
            if(owner_.view_.patterns[i].isMotif()==motifs_)indices_.push_back(i);
        if(!motifs_)std::stable_partition(indices_.begin(),indices_.end(),[this](auto index){
            return owner_.view_.patterns[index].settings.embellishment==0;
        });
        table_.updateContent();
        select(owner_.selectedPattern_);
        table_.repaint();
    }
    void select(std::optional<std::size_t> index){
        const juce::ScopedValueSetter<bool> guard(selecting_,true);
        const auto found=index?std::find(indices_.begin(),indices_.end(),*index):indices_.end();
        if(found==indices_.end())table_.deselectAllRows();
        else table_.selectRow(static_cast<int>(found-indices_.begin()));
    }
    int contentHeight(){return table_.getHeaderHeight()+table_.getRowHeight()*getNumRows();}
    void resized() override{
        table_.setBounds(getLocalBounds().reduced(2));
        auto& header=table_.getHeader();
        const auto rhythmStart=header.getColumnPosition(6).getX();
        header.setColumnWidth(7,std::max(160,table_.getWidth()-rhythmStart-14));
    }
    void paintOverChildren(juce::Graphics& g) override {drawProducerInsetTextFrame(g,getLocalBounds(),true);}
private:
    StyleEditor& owner_;
    bool motifs_,selecting_=false;
    StyleHeaderLook headerLook_;
    Table table_;
    std::vector<std::size_t> indices_;
    int getNumRows() override{return static_cast<int>(indices_.size());}
    void paintRowBackground(juce::Graphics& output,int,int width,int height,bool selected) override{
        desktop::paintEditorRegion(output, {0, 0, width, height}, "Style list rows",
            [&](juce::Graphics& g) { g.fillAll(selected?juce::Colour(0xff000080):juce::Colours::white); });
    }
    juce::String cellText(const dm::StylePattern& p,int column) const {
        const auto& info=p.settings;
        switch(column){
            case 1:return juce::String(p.name);
            case 2:return juce::String(info.measures);
            case 3:return juce::String(info.meter.beats)+"/"+juce::String(info.meter.denominator);
            default:break;
        }
        if(motifs_)return {};
        if(column==4)return juce::String(info.grooveLow)+" "+juce::String(info.grooveHigh);
        if(column==5){
            const auto [low,high]=p.destinationGroove.value_or(std::pair{0u,100u});
            return juce::String(low)+" "+juce::String(high);
        }
        if(column==6){
            juce::String result;
            for(const auto& [flag,letter]:embellishmentSlots)
                if(info.embellishment&flag)result<<letter;
            if(const auto other=info.embellishment&~15u)result+=" 0x"+juce::String::toHexString(other).toUpperCase();
            return result.trim();
        }
        return {};
    }
    juce::String getCellTooltip(int row,int column) override{
        return row>=0&&row<getNumRows()?cellText(owner_.view_.patterns[indices_[static_cast<std::size_t>(row)]],column):juce::String{};
    }
    juce::Component* refreshComponentForCell(int row,int column,bool selected,juce::Component* previous) override{
        const auto text=getCellTooltip(row,column);
        if(text.isEmpty()){delete previous;return nullptr;}
        auto* label=static_cast<juce::Label*>(previous);
        if(!label){
            if(column>=4&&column<=6)label=new StyleValueLabel(column);
            else label=new StylePaneLabel();
            label->setFont(juce::FontOptions(11));
            label->setBorderSize({0,3,0,2});
            label->setInterceptsMouseClicks(false,false);
        }
        label->setText(text,juce::dontSendNotification);
        label->setColour(juce::Label::textColourId,selected?juce::Colours::white:juce::Colours::black);
        return label;
    }
    void paintCell(juce::Graphics& output,int row,int column,int width,int height,bool selected) override{
        if(row<0||row>=getNumRows()||column!=7||motifs_)return;
        const auto index=indices_[static_cast<std::size_t>(row)];
        const auto& pattern=owner_.view_.patterns[index];
        const auto* rhythm=dm::stylePatternAt(owner_.document->root(),index).find("rhtm");
        if(!rhythm||rhythm->data.size()!=pattern.settings.measures*4u)return;
        const auto beats=std::min(pattern.settings.meter.beats,32u);
        desktop::paintEditorRegion(output, {0, 0, width, height}, "Style chord rhythm cells", [&](juce::Graphics& g) {
            g.setColour(selected?juce::Colours::white:juce::Colours::black);
            int x=2;
            const auto centre=height/2.0f;
            for(unsigned bar=0;bar<pattern.settings.measures&&x<width-4;++bar){
                const auto value=producer::formats::read32(rhythm->data,bar*4);
                for(unsigned beat=0;beat<beats&&x<width-4;++beat,x+=3){
                    const bool chord=(value&(std::uint32_t{1}<<beat))!=0;
                    const auto half=chord?4.0f:1.0f;
                    g.drawVerticalLine(x,centre-half,centre+half);
                }
                x+=3;
            }
        });
    }
    void selectedRowsChanged(int row) override{
        if(!selecting_&&row>=0&&row<getNumRows())owner_.selected(indices_[static_cast<std::size_t>(row)]);
    }
    void cellDoubleClicked(int row,int,const juce::MouseEvent&) override{returnKeyPressed(row);}
    void cellClicked(int row,int,const juce::MouseEvent& e) override {
        if(e.mods.isPopupMenu())showActions(row,popupAnchor(e));
    }
    void backgroundClicked(const juce::MouseEvent& e) override {
        if(e.mods.isPopupMenu())showActions(-1,popupAnchor(e));
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(!isContextMenuKey(key))return false;
        const auto row=table_.getSelectedRow();
        showActions(row,row<0?getScreenBounds().removeFromTop(1):table_.getScreenBounds());
        return true;
    }
    void showActions(int row,juce::Rectangle<int> anchor) {
        const auto index=row>=0&&row<getNumRows()?std::optional(indices_[static_cast<std::size_t>(row)]):std::nullopt;
        if(index)owner_.selected(*index);
        const juce::Component::SafePointer safe(&owner_);
        juce::PopupMenu menu;
        menu.setLookAndFeel(&owner_.getLookAndFeel());
        menu.addItem(motifs_?"New Motif":"New Pattern",[safe,motifs=motifs_]{if(safe)safe->addPattern(motifs);});
        if(index){
            menu.addSeparator();
            menu.addItem(TRANS("Duplicate"),[safe,index]{if(safe&&safe->selectedPattern()==index)safe->duplicatePattern();});
            menu.addItem(motifs_?"Delete Motif":"Delete Pattern",[safe,index]{if(safe&&safe->selectedPattern()==index)safe->removePattern();});
        }
        menu.showMenuAsync(juce::PopupMenu::Options{}.withTargetScreenArea(anchor).withParentComponent(getTopLevelComponent()));
    }
    void returnKeyPressed(int row) override{
        if(row>=0&&row<getNumRows()&&owner_.openPattern)owner_.openPattern(indices_[static_cast<std::size_t>(row)]);
    }
};

void StyleEditor::BandChoice::mouseDown(const juce::MouseEvent& e) {
    if(!e.mods.isPopupMenu())ProducerClassicComboBox::mouseDown(e);
}
void StyleEditor::BandChoice::mouseUp(const juce::MouseEvent& e) {
    if(e.mods.isPopupMenu())showActions(popupAnchor(e));
    else ProducerClassicComboBox::mouseUp(e);
}
bool StyleEditor::BandChoice::keyPressed(const juce::KeyPress& key) {
    if(!isContextMenuKey(key))return ProducerClassicComboBox::keyPressed(key);
    showActions(getScreenBounds());
    return true;
}

StyleEditor::StyleEditor(std::shared_ptr<producer::project::Document> source,std::function<juce::String()> displayName)
    :DocumentEditor(std::move(source)),displayName_(std::move(displayName)),
    patterns_(std::make_unique<List>(*this,false)),motifs_(std::make_unique<List>(*this,true)){
    for(auto* c:std::initializer_list<juce::Component*>{&form_,patterns_.get(),motifs_.get(),&settings_,&tempoLabel_,&tempo_,
        &tempoUp_,&tempoDown_,&bandLabel_,&bands_,&defaultBand_,&apply_})addAndMakeVisible(c);
    settings_.setTitle("Style Settings");
    settings_.setTooltip("Edit the Style name, tempo and time signature");
    settings_.onClick=[this]{settingsVisible_=!settingsVisible_;resized();};
    settings_.paintLabel=[this](juce::Graphics& g,juce::Rectangle<int> area){
        auto meterArea=area.removeFromLeft(area.getWidth()/2);
        g.setColour(juce::Colours::black);
        g.setFont(juce::FontOptions(11));
        g.drawText(settings_.getButtonText(),meterArea.withTrimmedLeft(6),juce::Justification::centredLeft);
        const auto meter=view_.settings.meter;
        drawProducerBeatDivision(g,area.withTrimmedLeft(6),meter.grids,meter.denominator,juce::Colours::black);
        g.setColour(juce::Colour(0xff999999));
        g.fillRect(area.removeFromLeft(1).reduced(0,2));
    };
    tempo_.setTitle("Style Tempo");
    useReskiaTextEditor(tempo_, "Style toolbar tempo field");
    tempo_.setFont(juce::FontOptions(11));
    tempo_.setIndents(3,1);
    tempo_.setColour(juce::TextEditor::textColourId,juce::Colours::black);
    tempo_.setColour(juce::TextEditor::highlightColourId,juce::Colour(0xff0066b8));
    tempo_.setColour(juce::TextEditor::highlightedTextColourId,juce::Colours::white);
    tempo_.setSelectAllWhenFocused(true);
    tempo_.onReturnKey=[this]{juce::MessageManager::callAsync([safe=juce::Component::SafePointer<StyleEditor>(this)]{
        if(safe)safe->applyTempo();
    });};
    tempo_.onEscapeKey=[this]{tempo_.setText(juce::String(view_.settings.tempo,2),false);};
    tempoUp_.setTitle("Increase Style Tempo");tempoDown_.setTitle("Decrease Style Tempo");
    tempoUp_.onClick=[this]{stepTempo(1);};tempoDown_.onClick=[this]{stepTempo(-1);};
    for(auto* label:{&tempoLabel_,&bandLabel_}){
        label->setFont(juce::FontOptions(11));
        label->setBorderSize({});
    }
    bands_.setTitle("Style Bands");
    bands_.setColour(juce::ComboBox::backgroundColourId,juce::Colours::white);
    bands_.setColour(juce::ComboBox::arrowColourId,juce::Colours::black);
    bands_.onChange=[this]{updateBandControls();};
    bands_.showActions=[this](auto anchor){showBandActions(anchor);};
    bandLabel_.addMouseListener(this,false);
    defaultBand_.setTitle("Default Style Band");
    defaultBand_.useEnabledColoursWhenDisabled=true;
    defaultBand_.onClick=[this]{
        const int id=bands_.getSelectedId();
        if(id>1){
            const auto address=bandValues_.at(static_cast<std::size_t>(id-1)).address;
            bands_.setSelectedId(1,juce::dontSendNotification);
            commit("Set Default Style Band",[&](auto& root){dm::setDefaultStyleBand(root,address);},true);
        }
        updateBandControls();
    };
    form_.apply=[this]{applyStyle();};form_.cancel=[this]{refreshDocument();};apply_.onClick=form_.apply;
    setSize(760,550);refreshDocument();
}
StyleEditor::~StyleEditor()=default;
std::string StyleEditor::title() const {return (TRANS("Style")+": "+displayName_()).toStdString();}
bool StyleEditor::hasCommittedTempoFocus() const {
    return tempo_.hasKeyboardFocus(false)&&tempo_.getText()==juce::String(view_.settings.tempo,2);
}
void StyleEditor::refreshDocument(){
    view_=dm::inspectStyle(document->root());bandValues_=dm::inspectStyleBands(document->root());
    std::erase_if(bandValues_,[](const auto& b){return b.address.scope!=dm::BandScope::style;});
    settings_.setButtonText(juce::String(view_.settings.meter.beats)+"/"+juce::String(view_.settings.meter.denominator));
    tempo_.setText(juce::String(view_.settings.tempo,2),false);
    form_.clear();form_.add("Style Name",displayName_());form_.add("Tempo (BPM)",juce::String(view_.settings.tempo,3));addMeter(form_,view_.settings.meter);
    const int band=bands_.getSelectedId();
    bands_.clear(juce::dontSendNotification);
    for(std::size_t i=0;i<bandValues_.size();++i)bands_.addItem(bandValues_[i].name,static_cast<int>(i)+1);
    bands_.setSelectedId(bandValues_.empty()?0:std::clamp(band,1,static_cast<int>(bandValues_.size())),juce::dontSendNotification);
    updateBandControls();
    if(selectedPattern_&&*selectedPattern_>=view_.patterns.size())selectedPattern_.reset();
    patterns_->update();motifs_->update();
    setName(title());resized();
}
void StyleEditor::selectPattern(std::size_t index){
    if(index>=view_.patterns.size())return;
    selectedPattern_=index;
    patterns_->select(index);motifs_->select(index);
}
void StyleEditor::selected(std::size_t index){
    selectPattern(index);
    if(locatePattern)locatePattern(index);
}
void StyleEditor::updateBandControls(){
    const auto selected=bands_.getSelectedId();
    bands_.setEnabled(!bandValues_.empty());
    defaultBand_.setEnabled(selected>0);
    defaultBand_.setToggleState(selected==1,juce::dontSendNotification);
}
void StyleEditor::mouseUp(const juce::MouseEvent& event) {
    if(event.eventComponent==&bandLabel_&&event.mods.isPopupMenu())showBandActions(popupAnchor(event));
}
void StyleEditor::showBandActions(juce::Rectangle<int> anchor) {
    const auto selected=bands_.getSelectedId();
    const juce::Component::SafePointer safe(this);
    juce::PopupMenu menu;
    menu.setLookAndFeel(&getLookAndFeel());
    menu.addItem(TRANS("New Band"),[safe]{if(safe)safe->addBand();});
    if(selected>0){
        const auto address=bandValues_.at(static_cast<std::size_t>(selected-1)).address;
        menu.addItem(TRANS("Open Band"),[safe,address]{if(safe&&safe->openBand)safe->openBand(address);});
        menu.addItem(TRANS("Delete Band"),[safe,selected]{if(safe&&safe->bands_.getSelectedId()==selected)safe->removeBand();});
    }
    menu.showMenuAsync(juce::PopupMenu::Options{}.withTargetScreenArea(anchor).withParentComponent(getTopLevelComponent()));
}
void StyleEditor::addBand() {
    dm::BandAddress address;
    if(commit("Add Style Band",[&](auto& root){address=dm::addStyleBand(root,"Band "+std::to_string(bandValues_.size()+1),true);})&&openBand)
        openBand(address);
}
bool StyleEditor::commit(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit,bool ownership){
    try{const bool edited=document->apply(label,edit);if(edited&&ownership&&ownershipChanged)ownershipChanged();refreshDocument();if(edited&&changed)changed();return edited;}
    catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());return false;}
}
namespace {
double styleTempo(const juce::String& value){
    const auto text=value.trim().toStdString();std::size_t used=0;
    const auto bpm=std::stod(text,&used);
    if(used!=text.size())throw std::runtime_error("Enter a numeric tempo");
    return bpm;
}
}
void StyleEditor::applyTempo(){
    if(tempo_.getText()==juce::String(view_.settings.tempo,2))return;
    commit("Style Tempo",[&](auto& root){dm::changeStyleTiming(root,{view_.settings.meter,styleTempo(tempo_.getText())});});
}
void StyleEditor::stepTempo(int step){
    const auto bpm=std::clamp(view_.settings.tempo+step,1.0,1000.0);
    if(commit("Style Tempo",[&](auto& root){dm::changeStyleTiming(root,{view_.settings.meter,bpm});})){
        tempo_.grabKeyboardFocus();
        tempo_.selectAll();
    }
}
void StyleEditor::applyStyle(){
    commit("Style Settings",[&](auto& root){
        const auto displayed=juce::String(view_.settings.tempo,3);
        const auto value=form_.value(1);
        const auto tempo=value==displayed?view_.settings.tempo:styleTempo(value);
        const auto name=form_.value(0);
        const dm::StyleSettings settings{meter(form_,2),tempo};
        if(name==displayName_())dm::changeStyleTiming(root,settings);
        else dm::changeStyleSettings(root,name.toStdString(),settings);
    });
}
void StyleEditor::addPattern(bool motif){
    std::size_t index=SIZE_MAX;
    const juce::String prefix=motif?"Motif":"Pattern";
    unsigned next=1;
    while(std::any_of(view_.patterns.begin(),view_.patterns.end(),[&](const auto& p){return juce::String(p.name)==prefix+juce::String(next);}))++next;
    if(commit(motif?"New Motif":"New Pattern",[&](auto& root){
        index=dm::addStylePattern(root,(prefix+juce::String(next)).toStdString(),0,motif);
        if(motif)dm::changeStyleMotifSettings(root,index,{0,0,0,0,dm::triggerBeat});
    })&&openPattern)
        openPattern(index);
}
void StyleEditor::duplicatePattern(){
    if(!selectedPattern_)return;
    const auto selected=*selectedPattern_;
    const bool motif=view_.patterns.at(selected).isMotif();
    std::size_t index=SIZE_MAX;
    if(commit(motif?"Duplicate Motif":"Duplicate Pattern",[&](auto& root){index=dm::duplicateStylePattern(root,selected,view_.patterns.at(selected).name+" Copy");})&&openPattern)
        openPattern(index);
}
void StyleEditor::removePattern(){
    if(!selectedPattern_)return;
    const auto selected=*selectedPattern_;
    commit(view_.patterns.at(selected).isMotif()?"Delete Motif":"Delete Pattern",
        [&,selected](auto& root){dm::deleteStylePattern(root,selected);},true);
}
void StyleEditor::removeBand(){
    const int selected=bands_.getSelectedId()-1;
    if(selected<0)return;
    const auto address=bandValues_.at(static_cast<std::size_t>(selected)).address;
    commit("Delete Style Band",[&](auto& root){dm::deleteStyleBand(root,address);},true);
}
void StyleEditor::paint(juce::Graphics& output){
    desktop::paintEditorRegion(output, getLocalBounds(), "Style designer background",
                               [](juce::Graphics& g) { g.fillAll(juce::Colour(0xffeeeeee)); });
}
void StyleEditor::resized(){
    const int w=getWidth();
    auto bar=getLocalBounds().reduced(3,3).removeFromTop(20);
    settings_.setBounds(bar.removeFromLeft(90));
    bar.removeFromLeft(15);
    tempoLabel_.setBounds(bar.removeFromLeft(41));
    auto tempo=bar.removeFromLeft(80);
    tempo_.setBounds(tempo);
    auto spin=tempo.removeFromRight(16).reduced(2,2);
    tempoUp_.setBounds(spin.removeFromTop(spin.getHeight()/2));
    tempoDown_.setBounds(spin);
    bar.removeFromLeft(17);
    bandLabel_.setBounds(bar.removeFromLeft(36));
    bands_.setBounds(bar.removeFromLeft(std::clamp(bar.getWidth()-64,0,212)));
    bar.removeFromLeft(10);
    defaultBand_.setBounds(bar.removeFromLeft(58));
    form_.setVisible(settingsVisible_);apply_.setVisible(settingsVisible_);
    if(settingsVisible_){
        form_.setBounds(0,34,w,146);form_.resized();apply_.setBounds(6,180,100,24);
    }
    const auto top=settingsVisible_?208:25;
    const auto bottom=getHeight()-3;
    const auto height=std::max(0,bottom-top);
    constexpr int minimumPatternPaneHeight=182;
    const auto upper=std::clamp(patterns_->contentHeight()+15,
                                std::min(height/2,minimumPatternPaneHeight),height*3/4);
    const auto split=top+upper;
    patterns_->setBounds(3,top,w-6,std::max(0,split-top-2));
    motifs_->setBounds(3,split+2,w-6,std::max(0,bottom-split-2));
}

namespace {
constexpr int variationPage=5,rollPage=6,notePage=3,groupPage=7,flagsPage=8;
constexpr std::uint32_t variationModeMask=0xa0000000u,directMusicMode=0x20000000u;
constexpr auto allDirectMusicChoices=UINT32_MAX&~0x80000000u;
constexpr const char* degrees[]{"I","II","III","IV","V","VI","VII"};
struct ChoiceColumn {int bit;const char* header;const char* description;};
constexpr ChoiceColumn additionalChoices[]{
    {21,"Scale","On scale"},{22,"Flat","Flat from scale"},{23,"Sharp","Sharp from scale"},
    {24,"Triad","Triad"},{25,"6/7","Sixth or seventh chord"},{26,"Complex","Complex chord"},
    {27,"Tonic","Destination tonic"},{28,"Dom","Destination dominant"},{30,"Other","Other destination"}};
bool directMusicChoices(std::uint32_t word){return (word&variationModeMask)==directMusicMode;}
bool matrixEditable(std::uint32_t word){return !word||word==UINT32_MAX||directMusicChoices(word);}
}

class PatternVariationTable final:public juce::Component,private juce::TableListBoxModel {
public:
    PatternVariationTable():table_("Part Variation Compatibility",this){
        addAndMakeVisible(table_);table_.setTitle("Part Variation Compatibility");table_.setRowHeight(24);
        auto& header=table_.getHeader();
        header.addColumn("Variation",1,66,60,96,juce::TableHeaderComponent::visible);
        header.addColumn("Mode",2,91,72,120,juce::TableHeaderComponent::visible);
        for(int bit=0;bit<21;++bit){
            const auto group=bit<7?"M ":bit<14?"m ":"O ";
            header.addColumn(juce::String(group)+degrees[bit%7],3+bit,38,34,70,juce::TableHeaderComponent::visible);
        }
        for(const auto& choice:additionalChoices)
            header.addColumn(choice.header,3+choice.bit,54,45,82,juce::TableHeaderComponent::visible);
    }
    ~PatternVariationTable() override{table_.setModel(nullptr);}
    std::function<void(std::size_t)> select;
    std::function<void(std::size_t,std::uint32_t)> change;
    void showChoices(const std::array<std::uint32_t,32>& values,std::size_t row){
        words_=values;
        updating_=true;table_.updateContent();
        if(table_.getSelectedRow()!=static_cast<int>(row))table_.selectRow(static_cast<int>(row));
        table_.repaint();updating_=false;
    }
    void resized() override{table_.setBounds(getLocalBounds());}
private:
    juce::TableListBox table_;
    std::array<std::uint32_t,32> words_{};
    bool updating_=false;
    int getNumRows() override{return static_cast<int>(words_.size());}
    void paintRowBackground(juce::Graphics& output,int row,int width,int height,bool selected) override{
        const juce::Rectangle<int> bounds{0,0,width,height};
        desktop::paintEditorRegion(output,bounds,"Style variation rows",[&](juce::Graphics& g){
            g.setColour(juce::Colour(selected?0xffd5e0f3:row%2?0xffededed:0xfffafafa));
            g.fillRect(bounds);
        });
    }
    void paintCell(juce::Graphics& output,int row,int column,int width,int height,bool) override{
        desktop::paintEditorRegion(output,{0,0,width,height},"Style variation cells",
            [&](juce::Graphics& g){paintVariationCell(g,row,column,width,height);});
    }
    void paintVariationCell(juce::Graphics& g,int row,int column,int width,int height){
        const auto word=words_.at(static_cast<std::size_t>(row));
        g.setFont(juce::FontOptions(12));g.setColour(juce::Colours::black);
        if(column<=2){
            const auto label=column==1?juce::String(row+1):juce::String(
                !word?"Disabled":word==UINT32_MAX?"Any":directMusicChoices(word)?"DirectMusic":"Legacy");
            g.drawText(label,4,0,width-8,height,juce::Justification::centredLeft);
        }else{
            const juce::Rectangle<int> mark{(width-12)/2,(height-12)/2,12,12};
            if(matrixEditable(word)&&(word&(std::uint32_t{1}<<(column-3)))){
                g.setColour(juce::Colour(0xff23674c));g.fillRect(mark);
                g.setColour(juce::Colours::white);g.drawLine(mark.getX()+2,mark.getY()+6,mark.getX()+5,mark.getY()+9,1.4f);
                g.drawLine(mark.getX()+5,mark.getY()+9,mark.getRight()-2,mark.getY()+3,1.4f);
            }else{
                g.setColour(juce::Colour(matrixEditable(word)?0xff888888:0xffc9c9c9));g.drawRect(mark);
            }
        }
        g.setColour(juce::Colour(0xffd2d2d2));g.drawVerticalLine(width-1,0,static_cast<float>(height));
    }
    juce::String getCellTooltip(int,int column) override{
        const int bit=column-3;
        if(bit>=0&&bit<21)
            return juce::String(bit<7?"Major degree ":bit<14?"Minor degree ":"Other chord on degree ")+degrees[bit%7];
        for(const auto& choice:additionalChoices)if(choice.bit==bit)return choice.description;
        return {};
    }
    void selectedRowsChanged(int row) override{
        if(updating_||row<0)return;
        juce::MessageManager::callAsync([safe=juce::Component::SafePointer<PatternVariationTable>(this),row]{
            if(safe&&safe->table_.getSelectedRow()==row&&safe->select)safe->select(static_cast<std::size_t>(row));
        });
    }
    void cellClicked(int row,int column,const juce::MouseEvent& event) override{
        if(column<=2||event.mods.isPopupMenu())return;
        const auto index=static_cast<std::size_t>(row);
        const auto word=words_.at(index);
        if(!matrixEditable(word))return;
        const auto value=((word==UINT32_MAX?allDirectMusicChoices:word)^(std::uint32_t{1}<<(column-3)))|directMusicMode;
        juce::MessageManager::callAsync([safe=juce::Component::SafePointer<PatternVariationTable>(this),index,word,value]{
            if(safe&&safe->isShowing()&&safe->words_[index]==word&&safe->change)safe->change(index,value);
        });
    }
};

class EmbeddedVariationChoices final:public juce::Component {
public:
    EmbeddedVariationChoices(){
        setTitle("Variation Choices grid");
        setWantsKeyboardFocus(true);
        constexpr std::array captions{"Functions","Root","Type","Dest"};
        for(std::size_t i=0;i<headers_.size();++i){
            auto& header=headers_[i];
            header.setText(captions[i],juce::dontSendNotification);
            header.setTitle(captions[i]);
            header.setFont(juce::FontOptions(11.0f));
            header.setJustificationType(juce::Justification::centred);
            addAndMakeVisible(header);
        }
        for(std::size_t i=0;i<selectors_.size();++i){
            auto& selector=selectors_[i];
            selector.setTitle("Variation "+juce::String(static_cast<int>(i)+1));
            selector.setToggleable(true);
            selector.onClick=[this,i]{selectRow(i,{});rowDrag_.reset();};
            selector.press=[this,i](auto mods){selectRow(i,mods);};
            selector.context=[this,i](auto anchor){
                if(!(selectedRows_&bit(i)))selectRow(i,{});
                rowDrag_.reset();
                showContextMenu(i,anchor);
            };
            selector.dragSelection=[this](const auto& event){
                if(!rowDrag_)return;
                const auto point=event.getEventRelativeTo(this).getPosition();
                const auto row=rowAt(point.y);
                if(!row||point.x<selectorLeft||point.x>=cellLeft)return;
                setRows(rowDrag_->retained|bit(*row));
            };
            selector.release=[this,i](const auto& event){
                if(const auto drag=std::exchange(rowDrag_,std::nullopt);drag&&event.mouseWasDraggedSinceMouseDown()){
                    const auto point=event.getEventRelativeTo(this).getPosition();
                    const auto row=rowAt(point.y);
                    setRows(row&&point.x>=selectorLeft&&point.x<cellLeft?drag->retained|bit(*row):bit(i));
                }
            };
            addAndMakeVisible(selector);
        }
        setSize(790,600);
    }
    std::function<void(const char*,std::uint32_t,const std::array<std::uint32_t,32>&)> change;
    std::function<EditorClipboard*()> clipboard;
    std::function<void()> selectionChanged;

    void showChoices(const dm::StylePart& part){
        if(words_!=part.variationChoices||disabled_!=part.disabledVariations){
            ++revision_;
            painting_.reset();
            if(!std::equal(words_.begin(),words_.end(),part.variationChoices.begin(),
                [](auto old,auto updated){return rowMode(old)==rowMode(updated);})){
                cellAnchor_.reset();
                selectedCells_.fill(0);
            }
        }
        words_=part.variationChoices;
        disabled_=part.disabledVariations;
        for(std::size_t i=0;i<selectors_.size();++i){
            juce::String description=isDisabled(i)?"Disabled":"Enabled";
            const auto mode=rowMode(words_[i]);
            description+=mode==directMusicMode?", DirectMusic":mode==imaMode?", IMA":", Other mode";
            selectors_[i].setDescription(description);
        }
        repaint();
    }
    void clearSelection(){
        rowAnchor_.reset();
        cellAnchor_.reset();
        rowDrag_.reset();
        painting_.reset();
        setRows(0);
    }
    bool canCommand(int command) const {
        if(!selectedRows_||!clipboard)return false;
        const auto* data=clipboard();
        return data&&(command==editCopy||(command==editPaste&&std::holds_alternative<CopiedVariationChoices>(*data)));
    }
    void perform(int command){
        if(!canCommand(command))return;
        auto& data=*clipboard();
        if(command==editCopy){
            CopiedVariationChoices copied;
            for(std::size_t row=0;row<words_.size();++row)
                if(selectedRows_&bit(row))copied.rows.push_back(words_[row]);
            data=std::move(copied);
            if(selectionChanged)selectionChanged();
            return;
        }
        const auto& copied=std::get<CopiedVariationChoices>(data);
        if(copied.rows.size()!=static_cast<std::size_t>(std::popcount(selectedRows_))){
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Style Designer",
                "The number of copied variations must equal the number of selected variations.",{},this);
            return;
        }
        auto words=words_;
        std::size_t i=0;
        for(std::size_t row=0;row<words.size();++row)
            if(selectedRows_&bit(row))words[row]=copied.rows[i++];
        if(change)change("Paste Variation Choices",selectedRows_,words);
        clearSelection();
    }

private:
    static constexpr int rowTop=18,rowHeight=18,selectorLeft=30,cellLeft=42;
    static constexpr std::uint32_t imaMode=0,allImaChoices=0x5fffffffu;
    struct Cell {const char* label;int bit,width;};
    static constexpr std::array<Cell,30> directMusicCells{{
        {"I",0,20},{"i",7,20},{"i",14,20},{"II",1,20},{"ii",8,20},{"ii",15,20},
        {"III",2,20},{"iii",9,20},{"iii",16,20},{"IV",3,20},{"iv",10,20},{"iv",17,20},
        {"V",4,20},{"v",11,20},{"v",18,20},{"VI",5,20},{"vi",12,20},{"vi",19,20},
        {"VII",6,20},{"vii",13,20},{"vii",20,20},
        {"S",21,40},{"b",22,40},{"#",23,40},
        {"tri",24,20},{"6,7",25,20},{"Com",26,40},
        {"-> I",27,40},{"-> V",28,40},{"-> Oth",30,40}
    }};
    static constexpr std::array<Cell,15> imaCells{{
        {"I",0,60},{"II",1,60},{"III",2,60},{"IV",3,60},{"V",4,60},{"VI",5,60},{"VII",6,60},
        {"b/#",7,40},{"M",8,20},{"m",9,20},{"oth",10,40},
        {"Sim",11,40},{"Com",12,40},{"-> I",13,60},{"-> V",14,60}
    }};
    static constexpr std::array<int,4> groupWidths{420,120,80,120};

    static void bevel(juce::Graphics& g,juce::Rectangle<int> area,juce::Colour colour,bool sunken){
        g.setColour(colour);
        g.fillRect(area);
        g.setColour(juce::Colours::black);
        g.drawRect(area);
        auto inset=area.reduced(1);
        g.setColour(juce::Colour(sunken?0xff707070:0xffffffff));
        g.fillRect(inset.withHeight(1));
        g.fillRect(inset.withWidth(1));
        g.setColour(juce::Colour(sunken?0xffffffff:0xff707070));
        g.fillRect(inset.withTop(inset.getBottom()-1));
        g.fillRect(inset.withLeft(inset.getRight()-1));
    }
    class RowButton final:public juce::Button {
    public:
        RowButton():Button(""){}
        std::function<void(juce::Rectangle<int>)> context;
        std::function<void(juce::ModifierKeys)> press;
        std::function<void(const juce::MouseEvent&)> dragSelection;
        std::function<void(const juce::MouseEvent&)> release;
    private:
        bool contextClick_=false;
        void paintButton(juce::Graphics& output,bool,bool down) override {
            const auto bounds=getLocalBounds();
            desktop::paintEditorRegion(output,bounds,"Pattern variation row selectors",[&](juce::Graphics& g){
                bevel(g,bounds,juce::Colour(getToggleState()?0xffff1919:0xffd4d0c8),down||getToggleState());
                if(hasKeyboardFocus(false))drawProducerFocusDots(g,bounds.reduced(2,3));
            });
        }
        void mouseDown(const juce::MouseEvent& event) override {
            contextClick_=event.mods.isRightButtonDown();
            if(contextClick_||!event.mods.isLeftButtonDown())return;
            grabKeyboardFocus();
            if(press)press(event.mods);
        }
        void mouseDrag(const juce::MouseEvent& event) override {
            if(!contextClick_&&event.mods.isLeftButtonDown()&&dragSelection)dragSelection(event);
        }
        void mouseUp(const juce::MouseEvent& event) override {
            if(std::exchange(contextClick_,false)){
                if(context)context(popupAnchor(event));
            }else if(release)release(event);
        }
        bool keyPressed(const juce::KeyPress& key) override {
            if(isContextMenuKey(key)&&context){context(getScreenBounds());return true;}
            if(key==juce::KeyPress::spaceKey){triggerClick();return true;}
            return Button::keyPressed(key);
        }
    };
    std::array<juce::Label,4> headers_;
    std::array<RowButton,32> selectors_;
    std::array<std::uint32_t,32> words_{};
    std::array<std::uint32_t,32> selectedCells_{};
    std::uint32_t disabled_=0;
    std::uint32_t selectedRows_=0;
    std::optional<std::size_t> rowAnchor_;
    struct CellPosition {std::size_t row,column;bool operator==(const CellPosition&) const=default;};
    std::optional<CellPosition> cellAnchor_;
    struct RowDrag {std::uint32_t retained;};
    std::optional<RowDrag> rowDrag_;
    struct CellPaint {CellPosition start;std::optional<CellPosition> end;bool on;};
    std::optional<CellPaint> painting_;
    std::uint64_t revision_=0;

    static constexpr std::uint32_t bit(std::size_t index){return std::uint32_t{1}<<index;}
    static bool additive(juce::ModifierKeys mods){return mods.isCtrlDown()||mods.isCommandDown();}
    static std::uint32_t rowMode(std::uint32_t word){
        return word==UINT32_MAX?directMusicMode:word&variationModeMask;
    }
    static bool editable(std::uint32_t word){
        const auto mode=rowMode(word);
        return mode==imaMode||mode==directMusicMode;
    }
    static std::uint32_t defaultChoices(std::uint32_t mode){
        return mode==imaMode?allImaChoices:mode|(allDirectMusicChoices&~variationModeMask);
    }
    bool isDisabled(std::size_t row) const{return (disabled_&bit(row))!=0;}
    std::span<const Cell> cellsFor(std::size_t row) const {
        if(rowMode(words_[row])==imaMode)return imaCells;
        return directMusicCells;
    }
    const Cell& cellFor(CellPosition cell) const{return cellsFor(cell.row)[cell.column];}
    int cellX(CellPosition cell) const {
        int x=cellLeft;
        const auto cells=cellsFor(cell.row);
        for(std::size_t i=0;i<cell.column;++i)x+=cells[i].width;
        return x;
    }
    std::optional<std::size_t> rowAt(int y) const {
        if(y>=rowTop&&y<rowTop+static_cast<int>(words_.size())*rowHeight)
            return static_cast<std::size_t>((y-rowTop)/rowHeight);
        return {};
    }
    std::optional<CellPosition> cellAt(juce::Point<int> point) const {
        const auto row=rowAt(point.y);
        if(!row||point.x<cellLeft)return {};
        int right=cellLeft;
        const auto cells=cellsFor(*row);
        for(std::size_t column=0;column<cells.size();++column){
            right+=cells[column].width;
            if(point.x<right)return CellPosition{*row,column};
        }
        return {};
    }
    bool hasSelectedCells() const {return std::ranges::any_of(selectedCells_,[](auto mask){return mask!=0;});}
    void selectionUpdated(){
        ++revision_;
        for(std::size_t i=0;i<selectors_.size();++i)
            selectors_[i].setToggleState((selectedRows_&bit(i))!=0,juce::dontSendNotification);
        repaint();
        if(selectionChanged)selectionChanged();
    }
    void setRows(std::uint32_t rows){
        if(selectedRows_==rows&&!hasSelectedCells())return;
        selectedRows_=rows;
        selectedCells_.fill(0);
        cellAnchor_.reset();
        selectionUpdated();
    }
    void selectRow(std::size_t row,juce::ModifierKeys mods){
        rowDrag_.reset();
        if(additive(mods)){
            setRows(selectedRows_^bit(row));
        }else if(mods.isShiftDown()){
            const auto anchor=rowAnchor_.value_or(row);
            const auto [first,last]=std::minmax(anchor,row);
            setRows((UINT32_MAX<<first)&(UINT32_MAX>>(31-last)));
        }else{
            rowDrag_=RowDrag{selectedRows_&bit(row)?0u:bit(row)};
            rowAnchor_=row;
            setRows(bit(row));
        }
    }
    void selectCell(CellPosition cell,juce::ModifierKeys mods){
        selectedRows_=0;
        rowAnchor_.reset();
        if(additive(mods)){
            selectedCells_[cell.row]^=bit(cellFor(cell).bit);
            cellAnchor_=cell;
        }else{
            const auto from=cellAnchor_.value_or(cell);
            const auto fromX=cellX(from),toX=cellX(cell);
            const auto left=std::min(fromX,toX);
            const auto right=std::max(fromX+cellFor(from).width,toX+cellFor(cell).width);
            const auto [top,bottom]=std::minmax(from.row,cell.row);
            selectedCells_.fill(0);
            for(auto row=top;row<=bottom;++row){
                int x=cellLeft;
                for(const auto& column:cellsFor(row)){
                    if(x<right&&x+column.width>left)selectedCells_[row]|=bit(column.bit);
                    x+=column.width;
                }
            }
        }
        selectionUpdated();
    }
    void applyCells(const std::array<std::uint32_t,32>& cells,bool on){
        auto words=words_;
        std::uint32_t rows=0;
        for(std::size_t row=0;row<words.size();++row){
            if(!cells[row]||!editable(words[row]))continue;
            auto word=words[row]==UINT32_MAX?allDirectMusicChoices:words[row];
            words[row]=on?word|cells[row]:word&~cells[row];
            rows|=bit(row);
        }
        if(rows&&change)change("Change Part Variation Compatibility",rows,words);
    }
    void resized() override {
        int left=cellLeft;
        for(std::size_t i=0;i<headers_.size();++i){
            const int width=i==0?62:38;
            headers_[i].setBounds(left+(groupWidths[i]-width)/2,0,width,16);
            left+=groupWidths[i];
        }
        for(std::size_t i=0;i<selectors_.size();++i)
            selectors_[i].setBounds(selectorLeft,rowTop+static_cast<int>(i)*rowHeight,10,rowHeight);
    }
    void paint(juce::Graphics& output) override {
        desktop::paintEditorRegion(output,getLocalBounds(),"Pattern variation grid",
            [this](juce::Graphics& g){paintGrid(g);});
    }
    void paintGrid(juce::Graphics& g) {
        g.fillAll(juce::Colour(0xffeeeeee));
        int start=cellLeft;
        g.setColour(juce::Colour(0xff909090));
        for(std::size_t i=0;i<headers_.size();++i){
            const auto bounds=headers_[i].getBounds();
            g.fillRect(start+2,8,bounds.getX()-start-2,1);
            g.fillRect(bounds.getRight(),8,start+groupWidths[i]-bounds.getRight()-2,1);
            start+=groupWidths[i];
        }
        static const auto stipple=[] {
            juce::Image image(juce::Image::RGB,2,2,false);
            for(int y=0;y<2;++y)for(int x=0;x<2;++x)
                image.setPixelAt(x,y,juce::Colour((x+y)%2?0xff909090:0xffcccccc));
            return image;
        }();
        for(std::size_t row=0;row<words_.size();++row){
            const auto y=rowTop+static_cast<int>(row)*rowHeight;
            if(!g.clipRegionIntersects({0,y,getWidth(),rowHeight}))continue;
            const bool rowSelected=(selectedRows_&bit(row))!=0,disabled=isDisabled(row);
            g.setColour(juce::Colours::black);
            g.setFont(juce::FontOptions(11.0f));
            g.drawText(juce::String(static_cast<int>(row)+1),0,y,26,rowHeight,juce::Justification::centredRight);
            int x=cellLeft;
            const auto cells=cellsFor(row);
            for(std::size_t column=0;column<cells.size();++column){
                const auto& cell=cells[column];
                const CellPosition position{row,column};
                const bool preview=painting_&&(painting_->start==position||painting_->end==position)&&editable(words_[row]);
                const bool checked=preview?painting_->on:(words_[row]&bit(cell.bit))!=0;
                const bool selected=rowSelected||(selectedCells_[row]&bit(cell.bit))!=0;
                const juce::Rectangle<int> bounds{x,y,cell.width,rowHeight};
                bevel(g,bounds,juce::Colour(selected?0xffff1919:checked?0xfff8f8f8:0xffd0d0d0),checked);
                if(disabled&&!selected&&!preview){
                    juce::Graphics::ScopedSaveState save(g);
                    g.setTiledImageFill(stipple,0,0,1.0f);
                    g.fillRect(bounds.reduced(3));
                }
                g.setColour(juce::Colour(checked?0xff000000:0xff676767));
                const bool italic=rowMode(words_[row])!=imaMode&&cell.bit>=14&&cell.bit<=20;
                g.setFont(juce::FontOptions(11.0f,juce::Font::bold|(italic?juce::Font::italic:0)));
                g.drawText(cell.label,bounds,juce::Justification::centred);
                x+=cell.width;
            }
        }
    }
    void mouseDown(const juce::MouseEvent& event) override {
        const auto cell=cellAt(event.getPosition());
        if(!cell)return;
        if(event.mods.isRightButtonDown()){showContextMenu(cell->row,popupAnchor(event));return;}
        if(!event.mods.isLeftButtonDown())return;
        grabKeyboardFocus();
        if(additive(event.mods)||event.mods.isShiftDown()){
            selectCell(*cell,event.mods);
            return;
        }
        clearSelection();
        if(!editable(words_[cell->row]))return;
        painting_=CellPaint{*cell,*cell,(words_[cell->row]&bit(cellFor(*cell).bit))==0};
        repaint();
    }
    void mouseDrag(const juce::MouseEvent& event) override {
        if(!painting_)return;
        const auto end=cellAt(event.getPosition());
        if(painting_->end==end)return;
        painting_->end=end;
        repaint();
    }
    void mouseUp(const juce::MouseEvent& event) override {
        const auto paint=std::exchange(painting_,std::nullopt);
        if(!paint)return;
        repaint();
        const auto end=cellAt(event.getPosition());
        if(!end)return;
        std::array<std::uint32_t,32> cells{};
        for(const auto cell:{paint->start,*end})cells[cell.row]|=bit(cellFor(cell).bit);
        applyCells(cells,paint->on);
    }
    bool keyPressed(const juce::KeyPress& key) override {
        if(key==juce::KeyPress::escapeKey&&painting_){
            painting_.reset();
            repaint();
            return true;
        }
        return false;
    }
    void focusLost(FocusChangeType) override {
        if(!painting_)return;
        painting_.reset();
        repaint();
    }
    void enableRows(bool enabled){
        auto words=words_;
        for(std::size_t row=0;row<words.size();++row){
            if(!(selectedRows_&bit(row)))continue;
            auto& word=words[row];
            if(!enabled)word=rowMode(word);
            else if(isDisabled(row))word=defaultChoices(rowMode(word));
        }
        if(change)change(enabled?"Enable Pattern Variations":"Disable Pattern Variations",
            selectedRows_,words);
    }
    void changeMode(std::uint32_t mode){
        auto words=words_;
        std::uint32_t rows=0;
        for(std::size_t row=0;row<words.size();++row){
            if(!(selectedRows_&bit(row))||rowMode(words[row])==mode)continue;
            words[row]=isDisabled(row)?mode:defaultChoices(mode);
            rows|=bit(row);
        }
        if(rows&&change)change("Change Variation Choices Mode",rows,words);
        clearSelection();
    }
    bool selectedModeIs(std::uint32_t mode) const {
        return std::has_single_bit(selectedRows_)&&rowMode(words_[std::countr_zero(selectedRows_)])==mode;
    }
    void showContextMenu(std::size_t row,juce::Rectangle<int> anchor){
        enum {enableRow=1,disableRow,copyRows,pasteRows,ima,directMusic,properties};
        const bool hasSelection=selectedRows_||hasSelectedCells();
        static ProducerMenuLook look{163,ProducerMenuLook::Scope::popupAndSubmenus,11.0f};
        juce::PopupMenu menu;
        menu.setLookAndFeel(&look);
        menu.addItem(enableRow,TRANS("Enable"),hasSelection);
        menu.addItem(disableRow,TRANS("Disable"),hasSelection);
        menu.addSeparator();
        menu.addItem(copyRows,TRANS("Copy Row(s)"),canCommand(editCopy));
        menu.addItem(pasteRows,TRANS("Paste Row(s)"),canCommand(editPaste));
        menu.addSeparator();
        menu.addItem(ima,"IMA",selectedRows_!=0,selectedModeIs(imaMode));
        menu.addItem(directMusic,"DirectMusic",selectedRows_!=0,selectedModeIs(directMusicMode));
        menu.addSeparator();
        menu.addItem(properties,TRANS("Properties"),false);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&selectors_[row]).withTargetScreenArea(anchor)
            .withParentComponent(getTopLevelComponent()).withMaximumNumColumns(1),
            [safe=juce::Component::SafePointer<EmbeddedVariationChoices>(this),revision=revision_](int command){
                if(!safe||!safe->isShowing()||safe->revision_!=revision)return;
                if(command==enableRow||command==disableRow){
                    if(safe->selectedRows_)safe->enableRows(command==enableRow);
                    else safe->applyCells(safe->selectedCells_,command==enableRow);
                    safe->clearSelection();
                }else if(command==copyRows||command==pasteRows)safe->perform(command==copyRows?editCopy:editPaste);
                else if(command==ima||command==directMusic)safe->changeMode(command==directMusic?directMusicMode:imaMode);
            });
    }
};

PatternEditor::PatternEditor(std::shared_ptr<producer::project::Document> source,std::size_t at,std::optional<std::size_t> track,
                             bool choicesWindow,std::function<juce::String(std::uint32_t)> channelName)
    :DocumentEditor(std::move(source)),pattern(at),embeddedTrack(track),channelName_(std::move(channelName)){
    if(choicesWindow&&embeddedTrack){
        embeddedChoices_=std::make_unique<EmbeddedVariationChoices>();
        embeddedChoices_->change=[this](auto label,auto rows,const auto& words){
            commit(label,[&](auto& root){
                editSelectedPart(root,[&](auto& payload,auto part){
                    dm::setEmbeddedPatternVariationChoices(payload,part,rows,words);
                });
            });
        };
        embeddedChoices_->selectionChanged=[this]{if(selectionChanged)selectionChanged();};
        embeddedChoices_->clipboard=[this]() -> EditorClipboard* {return variationClipboard?&variationClipboard():nullptr;};
        viewport_.setViewedComponent(embeddedChoices_.get(),false);
        addAndMakeVisible(viewport_);
        setSize(790,600);
        refreshDocument();
        return;
    }
    variationTable_=std::make_unique<PatternVariationTable>();
    for(auto* c:std::initializer_list<juce::Component*>{&page_,&part_,&note_,&viewport_,&status_,&apply_,&unique_,&addNote_,&cloneNote_,&deleteNote_,&assignBand_,&editBand_,&motifProperties_,&audition_,&stop_,&visibleVariation_,&previewVariation_,&previewBand_,&boundary_,&loop_,&roll_,variationTable_.get(),&noteProperties_,&zoomIn_,&zoomOut_,&allowAll_,&disableVariation_,&convertChoices_,&membershipLabel_})addAndMakeVisible(c);
    page_.setTitle("Pattern property page");page_.addItemList({"Pattern","Part","Note","Motif Band","Variation","Piano Roll"},1);page_.setSelectedId(rollPage,juce::dontSendNotification);
    if(embeddedTrack){
        page_.addItem(TRANS("Track Group Assignment"),groupPage);page_.addItem(TRANS("Flags"),flagsPage);
        for(auto* toggle:{&resetVariation_,&enablePlay_,&notifications_})addChildComponent(*toggle);
        resetVariation_.onClick=[this]{
            commit("Pattern Variation Order",[this](auto& root){dm::setStyleVariationReset(root,pattern,resetVariation_.getToggleState());});
        };
        const auto setFlag=[this](std::uint32_t flag,bool enabled){
            try{
                if(document->apply("Pattern Track Flags",[&](auto& root){dm::setTrackFlag(root,*embeddedTrack,flag,enabled);})&&changed)changed();
                else refreshDocument();
            }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
        };
        enablePlay_.onClick=[this,setFlag]{setFlag(dm::trackPlayEnabled,enablePlay_.getToggleState());};
        notifications_.onClick=[this,setFlag]{setFlag(dm::trackNotificationEnabled,notifications_.getToggleState());};
    }
    part_.setTitle("Pattern Part Reference");note_.setTitle("Style Note");
    page_.onChange=[this]{configure();};part_.onChange=[this]{if(!configuring_){reference_=static_cast<std::size_t>(std::max(0,part_.getSelectedId()-1));noteIndex_=0;partExpanded_.reset();configure();}};
    note_.onChange=[this]{if(!configuring_){auto& index=page_.getSelectedId()==5?variationIndex_:noteIndex_;index=static_cast<std::size_t>(std::max(0,note_.getSelectedId()-1));configure();}};
    viewport_.setViewedComponent(&form_,false);form_.apply=[this]{apply();};form_.cancel=[this]{configure();};apply_.onClick=form_.apply;
    unique_.onClick=[this]{commit("Make Part Unique",[&](auto& root){dm::unshareStylePart(root,pattern,reference_);});};
    addNote_.onClick=[this]{notes(0);};cloneNote_.onClick=[this]{notes(1);};deleteNote_.onClick=[this]{notes(2);};
    visibleVariation_.setTitle("Visible Note Variation");visibleVariation_.addItem(TRANS("All Note Variations"),1);
    for(int i=1;i<=32;++i)visibleVariation_.addItem("Show Variation "+juce::String(i),i+1);
    visibleVariation_.setSelectedId(1,juce::dontSendNotification);visibleVariation_.onChange=[this]{configure();};
    noteProperties_.onClick=[this]{openNoteProperties();};zoomIn_.onClick=[this]{zoomRoll(1.5);};
    zoomOut_.onClick=[this]{zoomRoll(1/1.5);};
    addChildComponent(partProperties_);
    partProperties_.onClick=[this]{showPartPage(reference_,PatternEditorPage::part);};
    addChildComponent(partDisclosure_);
    addChildComponent(motifScroll_);
    motifScroll_.setTitle("Motif time");
    motifScroll_.setAutoHide(false);
    motifScroll_.setSingleStepSize(producer::music::clocksPerQuarter);
    motifScroll_.addListener(this);
    for(auto* label:{&motifSwitchCaption_,&motifCCSummary_}){
        addChildComponent(*label);
        label->setFont(juce::FontOptions(11.0f));
        label->setColour(juce::Label::textColourId,juce::Colours::black);
        label->setInterceptsMouseClicks(false,false);
    }
    partDisclosure_.onClick=[this]{
        partExpanded_=!partDisclosure_.getToggleState();
        configure();
    };
    addChildComponent(styleVariationChoices_);
    styleVariationChoices_.setTitle("Variation Choices");
    styleVariationChoices_.onClick=[this]{showPartPage(reference_,PatternEditorPage::variations);};
    for(std::size_t i=0;i<styleVariations_.size();++i){
        auto& button=styleVariations_[i];
        button.pattern=true;
        button.setToggleable(true);
        button.setButtonText(juce::String(static_cast<int>(i)+1));
        button.setTitle("Pattern Variation "+button.getButtonText());
        button.setMouseClickGrabsKeyboardFocus(false);
        button.onClick=[this,i]{
            auto bit=std::uint32_t{1}<<i;
            if(styleVariations_[i].soloClick())
                styleVariationMask_=(styleVariationMask_^bit)==bit?UINT32_MAX:bit;
            else styleVariationMask_^=bit;
            configure();
            if(stylePattern_&&selectPatternTransport)selectPatternTransport();
        };
        addChildComponent(button);
    }
    roll_.selectionChanged=[this](auto selected){setRollSelection(selected);};
    roll_.openProperties=[this]{openNoteProperties();};
    roll_.deleteSelected=[this]{perform(editDelete);};
    roll_.failure=[this](const auto& message){if(failure)failure(message);};
    roll_.insert=[this](auto value){
        std::size_t index=0;
        if(commit("Insert Pattern Note",[&](auto& root){
            editSelectedPart(root,[&](auto& data,auto part){
                index=dm::insertStyleNote(data,part,value);
                dm::refreshAutomaticStylePartInversion(data,part);
            });
        }))
            roll_.selectOnly(index);
    };
    roll_.edit=[this](const auto& edited,bool resize){
        commit(resize?"Resize Pattern Notes":"Move Pattern Notes",[&](auto& root){
            editSelectedPart(root,[&](auto& data,auto part){
                for(const auto& [index,value]:edited)dm::changeStyleNote(data,part,index,value);
                if(!resize)dm::refreshAutomaticStylePartInversion(data,part);
            });
        });
    };
    variationTable_->select=[this](auto row){if(page_.getSelectedId()==variationPage&&row!=variationIndex_){variationIndex_=row;configure();}};
    variationTable_->change=[this](auto row,auto word){changeChoices(row,word);};
    allowAll_.onClick=[this]{changeChoices(variationIndex_,allDirectMusicChoices);};
    disableVariation_.onClick=[this]{changeChoices(variationIndex_,0);};
    convertChoices_.onClick=[this]{
        const auto word=view_.parts.at(selectedPart()).variationChoices[variationIndex_];
        changeChoices(variationIndex_,(word&~variationModeMask)|directMusicMode);
    };
    membershipLabel_.setText("Note Membership",juce::dontSendNotification);
    for(std::size_t i=0;i<membership_.size();++i){
        auto& button=membership_[i];addAndMakeVisible(button);
        button.setButtonText(juce::String(i+1));button.setTitle("Note Membership Variation "+juce::String(i+1));
        button.onClick=[this,i]{
            commit("Change Note Variation Membership",[&](auto& root){
                auto value=view_.parts.at(selectedPart()).notes.at(noteIndex_);
                value.variations^=std::uint32_t{1}<<i;
                editSelectedPart(root,[&](auto& data,auto part){dm::changeStyleNote(data,part,noteIndex_,value);});
            });
        };
    }
    assignBand_.onClick=[this]{if(chooseMotifBand)chooseMotifBand();};editBand_.onClick=[this]{if(openBand)openBand(dm::BandAddress::motifBand(pattern));};
    motifProperties_.onClick=[this]{if(requestMotifProperties)requestMotifProperties();};
    previewVariation_.setTitle("Audition Variation");previewVariation_.addItem(TRANS("Variation Auto"),1);
    for(int i=1;i<=32;++i)previewVariation_.addItem("Variation "+juce::String(i),i+1);
    previewVariation_.setSelectedId(1,juce::dontSendNotification);
    previewBand_.setTitle("Audition Band");boundary_.setTitle("Motif start boundary");
    boundary_.addItemList({"Saved Boundary","Now","Next Beat","Next Bar","Next Grid"},1);boundary_.setSelectedId(1,juce::dontSendNotification);
    loop_.setToggleState(true,juce::dontSendNotification);
    stop_.setEnabled(false);stop_.onClick=[this]{if(stopAudition)stopAudition();};
    audition_.onClick=[this]{
        const auto when=boundary_.isVisible()?static_cast<unsigned>(std::max(0,boundary_.getSelectedId()-1)):1u;
        if(audition)audition(auditionOptions(),when);
    };
    setSize(760,540);refreshDocument();
}
desktop::StylePreviewOptions PatternEditor::auditionOptions() const {
    desktop::StylePreviewOptions options;
    options.variation=static_cast<unsigned>(std::max(0,previewVariation_.getSelectedId()-1));
    const auto band=previewBand_.getSelectedId()-2;
    if(band>=0&&static_cast<std::size_t>(band)<previewBands_.size())options.band=previewBands_[static_cast<std::size_t>(band)];
    options.loopPattern=loop_.getToggleState();
    if(stylePattern_){
        options.harmony=dm::stylePatternCompositionHarmony();
        if(!options.variation&&std::has_single_bit(styleVariationMask_))
            options.variation=std::countr_zero(styleVariationMask_)+1;
    }
    return options;
}
void PatternEditor::setPatternPlayback(std::span<const std::uint32_t> variations,std::optional<producer::music::Tick> tick) {
    if(!stylePattern_)return;
    roll_.setStylePlaybackPosition(tick);
    const auto mask=reference_<variations.size()?variations[reference_]:0u;
    for(std::size_t row=0;row<styleVariations_.size();++row)
        styleVariations_[row].setPlaying((mask&(std::uint32_t{1}<<row))!=0);
}
PatternEditor::~PatternEditor(){
    motifScroll_.removeListener(this);
    if(embeddedChoices_)viewport_.setViewedComponent(nullptr,false);
}
bool PatternEditor::isMotif() const noexcept {
    return !embeddedTrack&&pattern<view_.patterns.size()&&view_.patterns[pattern].isMotif();
}
std::string PatternEditor::title() const{
    if(embeddedChoices_){
        if(pattern>=view_.patterns.size())return TRANS("Variation Choices").toStdString();
        const auto& settings=view_.patterns[pattern];
        auto title=(TRANS("Variation Choices")+": "+document->name()+" - "+settings.name).toStdString();
        if(reference_<settings.parts.size()){
            const auto& ref=settings.parts[reference_];
            title+=" ("+ref.name.value_or(view_.parts[ref.part].name)+")";
        }
        return title;
    }
    if(pattern>=view_.patterns.size())return TRANS(embeddedTrack?"Pattern Track":"Pattern").toStdString();
    const auto kind=TRANS(embeddedTrack?"Pattern Track":view_.patterns[pattern].isMotif()?"Motif":"Pattern");
    return (kind+": "+document->name()+" - "+view_.patterns[pattern].name).toStdString();
}
const producer::formats::Chunk& PatternEditor::content() const {
    return embeddedTrack?dm::patternTrackAt(document->root(),*embeddedTrack):document->root();
}
void PatternEditor::refreshDocument(){
    try{
        view_=dm::inspectStyle(content());
        if(embeddedTrack)trackFlags_=dm::trackFlags(document->root(),*embeddedTrack);
    }
    catch(const std::exception& e){
        if(!embeddedTrack)throw;
        view_={};configure();status_.setText(e.what(),juce::dontSendNotification);setEnabled(false);setName(title());return;
    }
    setEnabled(true);
    const auto old=previewBand_.getSelectedId();previewBands_.clear();previewBand_.clear(juce::dontSendNotification);
    previewBand_.addItem(TRANS("Default Band"),1);
    if(!embeddedTrack)for(const auto& band:dm::inspectStyleBands(document->root()))if(band.address.scope==dm::BandScope::style){
        previewBands_.push_back(band.address);
        previewBand_.addItem(band.name,static_cast<int>(previewBands_.size())+1);
    }
    previewBand_.setSelectedId(std::clamp(old,1,static_cast<int>(previewBands_.size())+1),juce::dontSendNotification);
    previewBand_.setVisible(!previewBands_.empty());configure();setName(title());
}
void PatternEditor::configure(){
    if(embeddedChoices_){
        const bool valid=pattern<view_.patterns.size()&&!view_.patterns[pattern].parts.empty();
        viewport_.setVisible(valid);
        if(valid){
            reference_=std::min(reference_,view_.patterns[pattern].parts.size()-1);
            embeddedChoices_->showChoices(view_.parts[selectedPart()]);
        }
        return;
    }
    configuring_=true;form_.clear();part_.clear(juce::dontSendNotification);note_.clear(juce::dontSendNotification);
    const bool valid=pattern<view_.patterns.size();
    if(!valid){
        audition_.setEnabled(false);roll_.showPart(nullptr,0,UINT32_MAX);
        collapsedMotif_=false;
        motifRoll_=false;
        motifScroll_.setVisible(false);
        motifSwitchCaption_.setVisible(false);
        motifCCSummary_.setVisible(false);
        status_.setVisible(true);
        partDisclosure_.setVisible(false);
        styleVariationChoices_.setVisible(false);
        for(auto& button:styleVariations_)button.setVisible(false);
        status_.setText("The Pattern was removed. Reopen it from the Project Tree.",juce::dontSendNotification);
        configuring_=false;return;
    }
    const auto& value=view_.patterns[pattern];const auto& settings=value.settings;
    stylePattern_=!embeddedTrack&&!value.isMotif();
    roll_.setStylePatternEditing(stylePattern_);
    for(std::size_t i=0;i<value.parts.size();++i){const auto& ref=value.parts[i];
        const auto& part=view_.parts[ref.part];
        part_.addItem("Part "+juce::String(static_cast<int>(ref.part)+1)+" / "+juce::String(ref.name.value_or(part.name)),static_cast<int>(i)+1);}
    if(!value.parts.empty())reference_=std::min(reference_,value.parts.size()-1);
    const dm::StylePartRef* ref=reference_<value.parts.size()?&value.parts[reference_]:nullptr;
    const dm::StylePart* part=ref?&view_.parts[ref->part]:nullptr;
    part_.setSelectedId(ref?static_cast<int>(reference_)+1:0,juce::dontSendNotification);
    const auto page=page_.getSelectedId();
    const bool piano=page==rollPage,choices=page==variationPage;
    motifRoll_=piano&&isMotif()&&part;
    const bool expanded=partExpanded_.value_or(!motifRoll_&&part&&!part->notes.empty());
    collapsedMotif_=motifRoll_&&!expanded;
    motifScroll_.setVisible(motifRoll_);
    motifSwitchCaption_.setVisible(motifRoll_&&expanded);
    motifCCSummary_.setVisible(motifRoll_&&expanded);
    if(motifRoll_){
        const auto channel=ref->pchannel.value_or(ref->logicalPart);
        const auto number=juce::String(static_cast<juce::int64>(channel)+1);
        const auto channelName=channelName_(channel);
        auto partName=juce::String(ref->name.value_or(part->name));
        if(partName.isEmpty()||(!ref->name&&partName==juce::String(dm::kindName(dm::Kind::unknown))))
            partName=juce::String(static_cast<int>(ref->logicalPart)+1);
        motifPartCaption_=number+" ("+(channelName.isNotEmpty()?channelName:number)+"): "+
                          partName;
        motifCCSummary_.setText(part->hasCurves?"CC Tracks":"No CC Tracks",juce::dontSendNotification);
        motifFirstTick_=0;
        for(const auto& item:part->notes)
            motifFirstTick_=std::min(motifFirstTick_,dm::styleGridTime(part->meter,item.grid)+item.offset);
    }
    for(auto* control:std::initializer_list<juce::Component*>{&page_,&audition_,&stop_,&status_})
        control->setVisible(!collapsedMotif_);
    if(choices&&part)for(int i=1;i<=32;++i)note_.addItem("Variation "+juce::String(i),i);
    if(page==notePage&&part)for(std::size_t i=0;i<part->notes.size();++i)note_.addItem("Note "+juce::String(static_cast<int>(i)+1)+" / Grid "+juce::String(part->notes[i].grid),static_cast<int>(i)+1);
    if(part&&!part->notes.empty())noteIndex_=std::min(noteIndex_,part->notes.size()-1);
    const bool hasNote=part&&noteIndex_<part->notes.size();
    note_.setSelectedId(part&&choices?static_cast<int>(variationIndex_)+1:page==notePage&&hasNote?static_cast<int>(noteIndex_)+1:0,juce::dontSendNotification);
    note_.setTitle(choices?"Variation Choice":"Style Note");
    page_.setItemEnabled(4,value.isMotif());
    audition_.setEnabled(!value.parts.empty());audition_.setButtonText(embeddedTrack?"Play Segment":value.isMotif()?"Play Motif":"Audition");
    stop_.setButtonText(embeddedTrack?"Stop Segment":"Stop");
    previewVariation_.setVisible(!embeddedTrack&&!collapsedMotif_);
    previewBand_.setVisible(!previewBands_.empty()&&!collapsedMotif_);
    boundary_.setVisible(value.isMotif()&&!embeddedTrack&&!collapsedMotif_);loop_.setVisible(!value.isMotif()&&!embeddedTrack);
    part_.setVisible(!collapsedMotif_&&(page==2||page==notePage||choices||piano));note_.setVisible(page==notePage||choices);
    partProperties_.setVisible(!embeddedTrack&&piano&&part&&!collapsedMotif_);
    const bool variationButtons=(piano&&stylePattern_&&part)||motifRoll_;
    partDisclosure_.setVisible(variationButtons);
    partDisclosure_.setToggleState(expanded,juce::dontSendNotification);
    partDisclosure_.setTitle(expanded?"Collapse Pattern Part":"Expand Pattern Part");
    partDisclosure_.setDescription(motifRoll_?motifPartCaption_:juce::String{});
    styleVariationChoices_.setVisible(variationButtons&&expanded);
    std::uint32_t usedVariations=0;
    if(variationButtons)for(const auto& item:part->notes)usedVariations|=item.variations;
    if(motifRoll_){
        // Legacy Motif Parts can leave the upper 16 choice words unused.
        const auto upperChoices=std::any_of(part->variationChoices.begin()+16,part->variationChoices.end(),
            [](auto word){return word!=0&&word!=0x60000000u;});
        motifVariationCount_=upperChoices||(usedVariations&0xffff0000u)?32:16;
    }
    for(std::size_t i=0;i<styleVariations_.size();++i){
        auto& button=styleVariations_[i];
        button.setVisible(variationButtons&&expanded&&(!motifRoll_||i<static_cast<std::size_t>(motifVariationCount_)));
        if(!variationButtons)continue;
        const auto bit=std::uint32_t{1}<<i;
        const bool used=(usedVariations&bit)!=0;
        const auto ink=juce::Colour(used?0xff000000:0xffeeeeee);
        button.setColour(juce::TextButton::textColourOnId,ink);
        button.setColour(juce::TextButton::textColourOffId,ink);
        button.setPatternContent(used,(part->disabledVariations&bit)!=0);
        button.setToggleState((styleVariationMask_&bit)!=0,juce::dontSendNotification);
    }
    visibleVariation_.setVisible(piano&&!stylePattern_&&!motifRoll_);
    viewport_.setVisible(!piano);
    roll_.setVisible(piano&&(!stylePattern_||expanded)&&!collapsedMotif_);
    std::size_t uses=0;if(ref)for(const auto& p:view_.patterns)for(const auto& r:p.parts)if(r.part==ref->part)++uses;
    unique_.setVisible(page==2||page==notePage||(piano&&!collapsedMotif_));unique_.setEnabled(uses>1);
    addNote_.setVisible(page==notePage);cloneNote_.setVisible(page==notePage);deleteNote_.setVisible(page==notePage);
    addNote_.setEnabled(part!=nullptr);cloneNote_.setEnabled(hasNote);deleteNote_.setEnabled(hasNote);
    assignBand_.setVisible(page==4&&value.isMotif());editBand_.setVisible(page==4&&value.isMotif());editBand_.setEnabled(value.hasBand);
    motifProperties_.setVisible(page==4&&value.isMotif());
    apply_.setVisible(!piano&&page!=4&&page!=flagsPage);
    apply_.setEnabled(page==1||(page==2&&part)||(page==notePage&&hasNote)||(choices&&part)||page==groupPage);
    resetVariation_.setVisible(embeddedTrack&&page==1);
    if(embeddedTrack){
        enablePlay_.setVisible(page==flagsPage);notifications_.setVisible(page==flagsPage);
        resetVariation_.setToggleState(value.resetVariationOnPlay,juce::dontSendNotification);
        enablePlay_.setToggleState((trackFlags_&dm::trackPlayEnabled)!=0,juce::dontSendNotification);
        notifications_.setToggleState((trackFlags_&dm::trackNotificationEnabled)!=0,juce::dontSendNotification);
    }
    for(auto* c:{&noteProperties_,&zoomIn_,&zoomOut_})c->setVisible(roll_.isVisible());
    for(auto* c:{&allowAll_,&disableVariation_,&convertChoices_}){c->setVisible(choices);c->setEnabled(part!=nullptr);}
    variationTable_->setVisible(choices&&part);
    const bool showMembership=page==notePage&&hasNote;
    membershipLabel_.setVisible(showMembership);
    for(std::size_t i=0;i<membership_.size();++i){
        membership_[i].setVisible(showMembership);
        membership_[i].setToggleState(showMembership&&(part->notes[noteIndex_].variations&(std::uint32_t{1}<<i)),juce::dontSendNotification);
    }
    const auto filter=visibleVariation_.getSelectedId()-2;
    roll_.showPart(part,ref?ref->subChordLevel:0,stylePattern_||isMotif()?styleVariationMask_:
                   filter>=0?std::uint32_t{1}<<filter:UINT32_MAX,
                   ref?ref->noteColours:dm::StyleNoteColours{});
    status_.setText({},juce::dontSendNotification);
    if(piano){
        const auto& selection=roll_.selection();
        setRollSelection(selection.empty()?std::nullopt:std::optional(*selection.begin()));
    }else if(page==1){
        form_.add("Pattern Name",value.name);form_.add("Measures",juce::String(settings.measures));addMeter(form_,settings.meter);
        form_.add("Groove Low (0-100)",juce::String(settings.grooveLow));form_.add("Groove High (0-100)",juce::String(settings.grooveHigh));
        form_.add("Embellishment (hex)",juce::String::toHexString(settings.embellishment));
    }else if(page==2&&part){
        form_.add("Part Name",ref->name.value_or(part->name));form_.add("Measures",juce::String(part->measures));addMeter(form_,part->meter);
        form_.add("Part Play Mode (0-255)",juce::String(part->playMode));form_.add("PChannel (1-based)",juce::String(static_cast<juce::int64>(ref->pchannel.value_or(ref->logicalPart))+1));
        if(embeddedTrack){
            form_.add("Variation Lock",juce::String(ref->variationLock));
            form_.add("Variation Mode",juce::String(ref->variationMode));
        }else{
            using Mode=producer::music::VariationMode;
            const std::pair<int,juce::String> modes[]{
                {static_cast<int>(Mode::random),"in random order"},
                {static_cast<int>(Mode::sequential),"in order from first"},
                {static_cast<int>(Mode::randomStart),"in order from random"},
                {static_cast<int>(Mode::noRepeat),"with no repeats"},
                {static_cast<int>(Mode::randomRow),"by shuffling"}};
            std::vector<std::pair<int,juce::String>> locks{{0,"None"}};
            for(const auto& entry:view_.patterns)
                for(const auto& partRef:entry.parts)
                    if(partRef.variationLock&&std::ranges::none_of(locks,[id=partRef.variationLock](const auto& item){return item.first==id;}))
                        locks.emplace_back(partRef.variationLock,juce::String(partRef.variationLock));
            if(locks.size()<=UINT8_MAX){
                std::ranges::sort(locks,{},&std::pair<int,juce::String>::first);
                unsigned nextLock=1;
                while(nextLock<locks.size()&&locks[nextLock].first==static_cast<int>(nextLock))++nextLock;
                locks.emplace_back(static_cast<int>(nextLock),juce::String(nextLock)+"-create");
            }
            form_.addChoice("Lock ID",locks,ref->variationLock);
            form_.addChoice("Play",modes,ref->variationMode);
        }
        form_.add("SubChord Level (1-32)",juce::String(static_cast<unsigned>(ref->subChordLevel)+1));
        if(!embeddedTrack){
            const std::pair<int,juce::String> inversionModes[]{{0,"Manual"},{1,"Automatic"}};
            form_.addChoice("Inversion Boundaries",inversionModes,part->inversion.automatic);
            form_.add("Low Inversion Boundary (MIDI)",juce::String(part->inversion.range.low));
            form_.add("High Inversion Boundary (MIDI)",juce::String(part->inversion.range.high));
        }
        status_.setText("Part "+juce::String(static_cast<int>(ref->part)+1)+" is used by "+juce::String(uses)+" reference(s).",juce::dontSendNotification);
    }else if(page==notePage&&hasNote){
        const auto& n=part->notes[noteIndex_];
        form_.add("Grid Start",juce::String(n.grid));form_.add("Duration (ticks)",juce::String(n.duration));
        form_.add("Variations (hex)",juce::String::toHexString(n.variations));form_.add("Offset (ticks)",juce::String(n.offset));
        form_.add("Music Value (0-65535)",juce::String(n.musicValue));form_.add("Velocity (1-127)",juce::String(n.velocity));
        form_.add("Note Play Mode (0-255)",juce::String(n.playMode));
    }else if(page==4&&value.isMotif()){
        status_.setText(value.hasBand?"This Motif has its own Band.":"This Motif uses the Style's Default Band.",juce::dontSendNotification);
    }else if(page==groupPage&&embeddedTrack){
        const auto& tracks=document->segment().tracks;
        const auto track=std::find_if(tracks.begin(),tracks.end(),[&](const auto& item){return item.index==*embeddedTrack;});
        if(track!=tracks.end()){
            juce::StringArray groups;
            for(unsigned bit=0;bit<32;++bit)if(track->groups&(std::uint32_t{1}<<bit))groups.add(juce::String(bit+1));
            form_.add("Track Groups (1-32)",groups.joinIntoString(", "));
        }
    }else if(choices&&part){
        const auto word=part->variationChoices[variationIndex_];
        form_.add("Chord Compatibility Flags (hex)",juce::String::toHexString(word));
        convertChoices_.setEnabled(!matrixEditable(word));disableVariation_.setEnabled(word!=0);
        variationTable_->showChoices(part->variationChoices,variationIndex_);
    }
    configuring_=false;resized();repaint();if(selectionChanged)selectionChanged();
}
std::size_t PatternEditor::selectedPart() const{return view_.patterns.at(pattern).parts.at(reference_).part;}
void PatternEditor::setRollSelection(std::optional<std::size_t> selected){
    if(selected)noteIndex_=*selected;
    noteProperties_.setEnabled(selected.has_value());
    if(page_.getSelectedId()==rollPage){
        const auto count=roll_.selection().size();
        const auto summary=count?juce::String(count)+(count==1?" note selected  |  ":" notes selected  |  "):juce::String{};
        juce::String settings;
        if(stylePattern_&&pattern<view_.patterns.size()&&reference_<view_.patterns[pattern].parts.size()){
            const auto& ref=view_.patterns[pattern].parts[reference_];
            const auto mode=view_.parts.at(ref.part).playMode;
            const auto name=mode==dm::stylePlayChordScale?juce::String("Chord/Scale"):
                mode==dm::stylePlayFixed?juce::String("Fixed"):"Play Mode "+juce::String(mode);
            settings="PChannel "+juce::String(static_cast<juce::int64>(ref.pchannel.value_or(ref.logicalPart))+1)
                +"  |  "+name+"  |  Chord Level "+juce::String(static_cast<int>(ref.subChordLevel)+1)+"  |  ";
        }
        status_.setText(summary+settings+(stylePattern_?"Chords for Composition 2CM7":"C major pitch reference"),
            juce::dontSendNotification);
    }
    if(!configuring_&&selectionChanged)selectionChanged();
}
void PatternEditor::openNoteProperties(){
    if(roll_.selection().empty())return;
    if(requestNoteProperties&&selectedPatternNote()){
        requestNoteProperties();
        return;
    }
    page_.setSelectedId(notePage,juce::dontSendNotification);configure();
}
std::optional<PatternRoll::NoteSelection> PatternEditor::selectedPatternNote() const {
    if(embeddedTrack||page_.getSelectedId()!=rollPage||collapsedMotif_)return {};
    return roll_.selectedNote();
}
void PatternEditor::editSelectedPatternNote(dm::StyleNote note,std::optional<std::uint8_t> pitch){
    if(!selectedPatternNote())return;
    const auto index=*roll_.selection().begin();
    if(pitch)roll_.setNotePitch(note,*pitch);
    commit("Pattern Note Properties",[&](auto& root){
        const auto part=selectedPart();
        dm::changeStyleNote(root,part,index,note);
        dm::refreshAutomaticStylePartInversion(root,part);
    });
}
juce::String PatternEditor::notePropertiesTitle() const {
    const auto& selected=view_.patterns.at(pattern);
    const auto& ref=selected.parts.at(reference_);
    auto name=juce::String(ref.name.value_or(view_.parts.at(ref.part).name));
    if(name.isEmpty())name=juce::String(static_cast<juce::int64>(reference_)+1);
    return juce::String(document->name())+" - "+juce::String(selected.name)+" - "+name+" Note Properties";
}
bool PatternEditor::canCommand(int command) const{
    if(embeddedChoices_)return embeddedChoices_->isVisible()&&embeddedChoices_->canCommand(command);
    if(page_.getSelectedId()!=rollPage||!roll_.isVisible())return false;
    if(command==editInsertNote)return roll_.canInsertAtPatternCursor();
    return command==editSelectAll?roll_.hasVisibleNotes():command==editDelete&&!roll_.selection().empty();
}
void PatternEditor::perform(int command){
    if(!canCommand(command))return;
    if(embeddedChoices_){embeddedChoices_->perform(command);return;}
    if(command==editInsertNote){roll_.insertAtPatternCursor();return;}
    if(command==editSelectAll){roll_.selectAll();return;}
    const auto selection=roll_.selection();
    if(commit("Delete Pattern Notes",[&](auto& root){
        editSelectedPart(root,[&](auto& data,auto part){
            for(auto i=selection.rbegin();i!=selection.rend();++i)dm::deleteStyleNote(data,part,*i);
            dm::refreshAutomaticStylePartInversion(data,part);
        });
    }))roll_.clearSelection();
}
void PatternEditor::clearSelection(){
    if(embeddedChoices_)embeddedChoices_->clearSelection();
    else roll_.clearSelection();
}
void PatternEditor::focusEditor(){
    if(embeddedChoices_&&embeddedChoices_->isShowing())embeddedChoices_->grabKeyboardFocus();
    else if(roll_.isShowing())roll_.grabKeyboardFocus();
    else if(collapsedMotif_)partDisclosure_.grabKeyboardFocus();
    else grabKeyboardFocus();
}
void PatternEditor::showPartPage(std::size_t reference,PatternEditorPage page){
    if(embeddedChoices_){
        if(reference_!=reference)embeddedChoices_->clearSelection();
        reference_=reference;
        configure();
        setName(title());
        return;
    }
    reference_=reference;
    noteIndex_=0;
    const auto id=page==PatternEditorPage::variations?variationPage:page==PatternEditorPage::part?2:rollPage;
    page_.setSelectedId(id,juce::dontSendNotification);
    configure();
}
void PatternEditor::changeChoices(std::size_t row,std::uint32_t word){
    variationIndex_=row;
    commit("Change Part Variation Compatibility",[&](auto& root){
        editSelectedPart(root,[&](auto& data,auto part){dm::setStylePartVariation(data,part,row,word);});
    });
}
void PatternEditor::editSelectedPart(producer::formats::Chunk& root,
    const std::function<void(producer::formats::Chunk&,std::size_t)>& edit){
    if(embeddedTrack)dm::editEmbeddedPatternPart(root,reference_,edit);
    else edit(root,selectedPart());
}
bool PatternEditor::commit(const std::string& label,const std::function<void(producer::formats::Chunk&)>& action){
    try{
        const bool edited=document->apply(label,[&](auto& root){action(embeddedTrack?dm::patternTrackAt(root,*embeddedTrack):root);});
        if(edited&&changed)changed();else refreshDocument();
        return edited;
    }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());return false;}
}
void PatternEditor::apply(){
    if(embeddedTrack&&page_.getSelectedId()==groupPage){
        try{
            std::uint32_t groups=0;
            for(const auto& item:juce::StringArray::fromTokens(form_.value(0),",",""))
                groups|=std::uint32_t{1}<<(integer(item,1,32)-1);
            if(document->apply("Pattern Track Groups",[&](auto& root){dm::setTrackGroups(root,*embeddedTrack,groups);})&&changed)changed();
            else refreshDocument();
        }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
        return;
    }
    commit("Pattern Properties",[&](auto& root){
        const auto& selected=view_.patterns.at(pattern);const auto page=page_.getSelectedId();
        if(page==1){auto settings=selected.settings;
            settings.measures=static_cast<unsigned>(integer(form_.value(1),1,65535));settings.meter=meter(form_,2);
            settings.grooveLow=static_cast<unsigned>(integer(form_.value(5),0,100));settings.grooveHigh=static_cast<unsigned>(integer(form_.value(6),0,100));
            const auto embellishment=hex(form_.value(7));if(embellishment>UINT16_MAX)throw std::runtime_error("Embellishment needs a WORD value");
            settings.embellishment=static_cast<std::uint16_t>(embellishment);dm::changeStylePattern(root,pattern,form_.value(0).toStdString(),settings);
        }else if(page==2){
            auto ref=selected.parts.at(reference_);
            const auto& part=view_.parts.at(ref.part);
            const auto name=form_.value(0).toStdString();
            const dm::StylePartSettings settings{embeddedTrack?part.name:name,meter(form_,2),
                static_cast<unsigned>(integer(form_.value(1),1,65535)),static_cast<std::uint8_t>(integer(form_.value(5),0,255))};
            auto inversion=part.inversion;
            if(!embeddedTrack){
                inversion.automatic=integer(form_.value(10),0,1)!=0;
                if(!inversion.automatic){
                    inversion.range.low=static_cast<std::uint8_t>(integer(form_.value(11),0,127));
                    inversion.range.high=static_cast<std::uint8_t>(integer(form_.value(12),0,127));
                }
            }
            editSelectedPart(root,[&](auto& data,auto index){
                dm::changeStylePart(data,index,settings);
                if(inversion!=part.inversion)dm::setStylePartInversion(data,index,inversion);
            });
            if(embeddedTrack&&name!=ref.name.value_or(part.name))dm::renameEmbeddedPatternPartRef(root,reference_,name);
            const auto channel=static_cast<std::uint32_t>(integer(form_.value(6),1,0xfffffffcu)-1);
            if(channel!=ref.pchannel.value_or(ref.logicalPart))ref.pchannel=channel;
            ref.variationLock=static_cast<std::uint8_t>(integer(form_.value(7),0,255));ref.variationMode=static_cast<std::uint8_t>(integer(form_.value(8),0,255));
            const auto level=integer(form_.value(9),1,256)-1;
            if(level>=32&&level!=ref.subChordLevel)throw std::runtime_error("Choose SubChord Level 1 to 32");
            ref.subChordLevel=static_cast<std::uint8_t>(level);
            if(embeddedTrack)ref.part=dm::inspectStyle(root).patterns.at(pattern).parts.at(reference_).part;
            dm::changeStylePartRef(root,pattern,reference_,ref);
        }else if(page==3){
            dm::StyleNote note;
            note.grid=static_cast<std::int32_t>(integer(form_.value(0),INT32_MIN,INT32_MAX));note.duration=static_cast<std::int32_t>(integer(form_.value(1),1,INT32_MAX));
            note.variations=hex(form_.value(2));note.offset=static_cast<std::int16_t>(integer(form_.value(3),INT16_MIN,INT16_MAX));
            note.musicValue=static_cast<std::uint16_t>(integer(form_.value(4),0,UINT16_MAX));note.velocity=static_cast<std::uint8_t>(integer(form_.value(5),1,127));
            note.playMode=static_cast<std::uint8_t>(integer(form_.value(6),0,255));
            editSelectedPart(root,[&](auto& data,auto part){
                dm::changeStyleNote(data,part,noteIndex_,note);
                dm::refreshAutomaticStylePartInversion(data,part);
            });
        }else if(page==5)editSelectedPart(root,[&](auto& data,auto part){
            dm::setStylePartVariation(data,part,variationIndex_,hex(form_.value(0)));
        });
    });
}
void PatternEditor::notes(int action){
    commit(action==0?"Add Style Note":action==1?"Clone Style Note":"Delete Style Note",[&](auto& root){
        editSelectedPart(root,[&](auto& data,auto part){
            if(action==2)dm::deleteStyleNote(data,part,noteIndex_);
            else {
                const auto value=action==1?view_.parts.at(selectedPart()).notes.at(noteIndex_):dm::StyleNote{};
                noteIndex_=dm::insertStyleNote(data,part,value,action==1?std::optional(noteIndex_):std::nullopt);
            }
            dm::refreshAutomaticStylePartInversion(data,part);
        });
    });
}
int PatternEditor::motifPartHeaderHeight() const {
    return collapsedMotif_?motifPartHeight:3+2*variationButtonHeight*(motifVariationCount_/16);
}
int PatternEditor::motifKeyboardHeight() const {
    const auto available=getHeight()-motifRulerHeight-motifChordHeight-motifPartHeaderHeight()
                                      -motifSwitchHeight-motifCCHeight-motifControlsHeight-6;
    return std::clamp(available,1,170);
}
juce::Rectangle<int> PatternEditor::motifTimelineBounds() const {
    const auto expandedHeight=collapsedMotif_?0:motifKeyboardHeight()+motifSwitchHeight+motifCCHeight;
    return getLocalBounds().withTrimmedLeft(8).withTrimmedRight(18)
        .withHeight(motifRulerHeight+motifChordHeight+motifPartHeaderHeight()+expandedHeight);
}
void PatternEditor::scrollBarMoved(juce::ScrollBar*,double) {
    if(motifRoll_)layoutMotifTimeline();
    repaint();
}
void PatternEditor::zoomRoll(double factor){
    if(!motifRoll_){roll_.zoomBy(factor);return;}
    motifTicksPerPoint_=std::clamp(motifTicksPerPoint_/factor,0.75,24.0);
    layoutMotifTimeline();
    repaint();
}
void PatternEditor::paintMotifTimeline(juce::Graphics& g,juce::Rectangle<int> rows){
    using producer::music::Tick;
    const auto& settings=view_.patterns[pattern].settings;
    const auto divider=rows.getX()+PatternRoll::stylePianoWidth;
    const auto first=static_cast<Tick>(motifScroll_.getCurrentRangeStart());
    const auto length=dm::stylePatternLength(settings.meter,settings.measures);
    const auto end=divider+juce::roundToInt(std::clamp((length-first)/motifTicksPerPoint_,0.0,
                                                     static_cast<double>(std::max(0,rows.getRight()-divider))));
    const auto chordTop=rows.getY()+motifRulerHeight;
    const auto partTop=chordTop+motifChordHeight;
    const auto pianoTop=partTop+motifPartHeaderHeight();
    const auto switchTop=pianoTop+motifKeyboardHeight();
    const juce::Rectangle<int> timeArea{divider,rows.getY(),end-divider,rows.getHeight()};
    g.setColour(juce::Colour(0xffebe8f8));
    g.fillRect(rows.withRight(divider));
    if(!timeArea.isEmpty()){
        g.setGradientFill({juce::Colour(0xffc7c7d2),0.0f,static_cast<float>(partTop),juce::Colours::white,
                           0.0f,static_cast<float>(pianoTop),false});
        g.fillRect(timeArea.withTop(partTop).withBottom(pianoTop));
        if(!collapsedMotif_){
            g.setGradientFill({juce::Colour(0xffc7c7d2),0.0f,static_cast<float>(switchTop),juce::Colours::white,
                               0.0f,static_cast<float>(rows.getBottom()),false});
            g.fillRect(timeArea.withTop(switchTop));
        }
        g.setGradientFill({juce::Colour(0xffc7c7d2),0.0f,static_cast<float>(rows.getY()),juce::Colours::white,
                           0.0f,static_cast<float>(chordTop),false});
        g.fillRect(timeArea.withBottom(chordTop));
        const auto beat=producer::music::clocksPerQuarter*4/settings.meter.denominator;
        const auto measure=beat*settings.meter.beats;
        const auto last=first+static_cast<Tick>(timeArea.getWidth()*motifTicksPerPoint_);
        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(timeArea);
        for(auto tick=first<0?0:(first/beat+1)*beat;tick<last;tick+=beat){
            const auto x=divider+juce::roundToInt((tick-first)/motifTicksPerPoint_);
            g.setColour(juce::Colour(tick%measure==0?0xff202023:0xff7373a0));
            g.drawVerticalLine(x,static_cast<float>(rows.getY()),static_cast<float>(rows.getBottom()));
        }
        g.setColour(juce::Colours::black);
        g.setFont(juce::FontOptions(11));
        for(auto tick=first/measure*measure;tick<last;tick+=measure){
            const auto x=divider+juce::roundToInt((tick-first)/motifTicksPerPoint_);
            g.drawText(juce::String(static_cast<juce::int64>(tick/measure)+1),std::max(divider,x)+3,
                       chordTop-18,33,17,juce::Justification::centredLeft);
        }
        if(first==0)g.drawText("2CM7",divider+2,chordTop,45,motifChordHeight,juce::Justification::centredLeft);
        if(collapsedMotif_)
            roll_.paintNoteSummary(g,timeArea.withTop(partTop),first,motifTicksPerPoint_);
    }
    g.setColour(juce::Colours::black);
    g.setFont(juce::FontOptions(juce::Font::getDefaultSerifFontName(),12.0f,juce::Font::bold));
    const auto label=rows.withRight(divider).reduced(2,0);
    g.drawText(juce::String(settings.meter.beats)+"/"+juce::String(settings.meter.denominator),
               label.withHeight(19),juce::Justification::centredLeft);
    g.drawText("(M) Chords for",label.withY(chordTop).withHeight(motifChordHeight),juce::Justification::centredLeft);
    g.drawText(motifPartCaption_,label.withY(partTop).withHeight(collapsedMotif_?motifPartHeight:20),juce::Justification::centredLeft);
    if(!collapsedMotif_){
        const auto ccTop=switchTop+motifSwitchHeight;
        g.drawText("CC",label.withY(ccTop).withHeight(motifCCHeight),juce::Justification::centredLeft);
        for(auto y:{switchTop,ccTop})g.drawHorizontalLine(y,static_cast<float>(rows.getX()),static_cast<float>(rows.getRight()));
    }
    g.drawRect(rows,2);
    g.drawVerticalLine(divider,static_cast<float>(rows.getY()),static_cast<float>(rows.getBottom()));
    g.drawVerticalLine(end,static_cast<float>(rows.getY()),static_cast<float>(rows.getBottom()));
    for(auto y:{chordTop,partTop})g.drawHorizontalLine(y,static_cast<float>(rows.getX()),static_cast<float>(rows.getRight()));
}
void PatternEditor::paint(juce::Graphics& output){
    desktop::paintEditorRegion(output, getLocalBounds(), "Pattern editor background", [&](juce::Graphics& g) {
        g.fillAll(juce::Colour(motifRoll_?0xffffffff:embeddedChoices_?0xffeeeeee:0xffc0c0c0));
    });
    if(!motifRoll_)return;

    const auto rows=motifTimelineBounds();
    desktop::paintEditorRegion(output,rows.withRight(rows.getRight()+1),"Motif timeline",
        [&](juce::Graphics& g){paintMotifTimeline(g,rows);});
    if(static_cast<producer::music::Tick>(motifScroll_.getCurrentRangeStart())==0){
        const int x=rows.getX()+PatternRoll::stylePianoWidth+1;
        const int top=rows.getBottom(), bottom=motifScroll_.getY();
        desktop::paintEditorRegion(output,{x,top,1,bottom-top},"Motif start line",[&](juce::Graphics& g){
            g.setColour(juce::Colour(0xffbc2424));
            g.drawVerticalLine(x,static_cast<float>(top),static_cast<float>(bottom));
        });
    }
}
void PatternEditor::layoutMotifTimeline(){
    const auto rows=motifTimelineBounds();
    const auto divider=rows.getX()+PatternRoll::stylePianoWidth;
    const auto visibleWidth=std::max(1,rows.getRight()-divider);
    const auto visibleTicks=visibleWidth*motifTicksPerPoint_;
    const auto& settings=view_.patterns[pattern].settings;
    const auto length=dm::stylePatternLength(settings.meter,settings.measures);
    motifScroll_.setBounds(rows.getX(),getHeight()-16,rows.getWidth(),16);
    motifScroll_.setRangeLimits(static_cast<double>(motifFirstTick_),std::max(static_cast<double>(length),visibleTicks));
    motifScroll_.setCurrentRange(motifScroll_.getCurrentRangeStart(),visibleTicks,juce::dontSendNotification);
    const auto first=static_cast<producer::music::Tick>(motifScroll_.getCurrentRangeStart());
    const auto remaining=std::clamp((length-first)/motifTicksPerPoint_,16.0,static_cast<double>(std::max(16,visibleWidth)));
    const auto partTop=rows.getY()+motifRulerHeight+motifChordHeight;
    partDisclosure_.setBounds(divider+juce::roundToInt(remaining)-17,partTop+3,16,16);
    if(collapsedMotif_)return;
    const auto step=std::clamp((visibleWidth-56)/16,9,17);
    for(int i=0;i<motifVariationCount_;++i)
        styleVariations_[static_cast<std::size_t>(i)].setBounds(divider+7+step*(i%16),
            partTop+2+2*variationButtonHeight*(i/16),step,2*variationButtonHeight);
    styleVariationChoices_.setBounds(divider+9+step*16,partTop+2,24,2*variationButtonHeight);
    const auto rollTop=partTop+motifPartHeaderHeight();
    roll_.setBounds(rows.getX(),rollTop,rows.getWidth(),motifKeyboardHeight());
    roll_.followMotifTimeline(first,motifTicksPerPoint_,length);
    motifSwitchCaption_.setBounds(rows.getX(),roll_.getBottom(),PatternRoll::stylePianoWidth,motifSwitchHeight);
    motifCCSummary_.setBounds(divider,roll_.getBottom()+motifSwitchHeight,visibleWidth,motifCCHeight);

    // Keep the authoring and audition controls reachable below the musical display.
    const auto toolsTop=getHeight()-motifControlsHeight;
    page_.setBounds(6,toolsTop,120,24);
    part_.setBounds(134,toolsTop,std::max(100,getWidth()-240),24);
    partProperties_.setBounds(getWidth()-100,toolsTop,94,24);
    const auto auditionY=toolsTop+28;
    audition_.setBounds(6,auditionY,88,24);stop_.setBounds(98,auditionY,58,24);
    previewVariation_.setBounds(162,auditionY,128,24);boundary_.setBounds(296,auditionY,138,24);
    previewBand_.setBounds(440,auditionY,std::max(100,getWidth()-446),24);
    const auto actionsY=toolsTop+56;
    unique_.setBounds(6,actionsY,140,24);noteProperties_.setBounds(152,actionsY,108,24);
    zoomOut_.setBounds(266,actionsY,75,24);zoomIn_.setBounds(347,actionsY,75,24);
    status_.setBounds(6,actionsY+26,getWidth()-12,22);
}
void PatternEditor::resized(){
    if(embeddedChoices_){viewport_.setBounds(getLocalBounds());return;}
    if(motifRoll_){layoutMotifTimeline();return;}
    const auto page=page_.getSelectedId();
    const bool piano=page==rollPage,choices=page==variationPage,styleRoll=piano&&stylePattern_;
    const int width=std::max(100,getWidth()-12);
    const auto pageWidth=embeddedTrack?176:120;
    const int partButtonWidth=partProperties_.isVisible()?100:0;
    page_.setBounds(6,4,pageWidth,24);part_.setBounds(pageWidth+14,4,std::max(100,getWidth()-pageWidth-20-partButtonWidth),24);
    partProperties_.setBounds(getWidth()-partButtonWidth,4,std::max(0,partButtonWidth-6),24);
    note_.setBounds(6,34,width,24);visibleVariation_.setBounds(6,34,170,24);
    const bool wrap=(getWidth()<512&&page==notePage)||(getWidth()<465&&choices)||(getWidth()<445&&piano);
    const int y=getHeight()-(wrap?58:30);
    const bool bandOnAuditionRow=styleRoll&&getWidth()>=540;
    const int auditionY=styleRoll?std::max(115,y-(bandOnAuditionRow?56:85)):63;
    audition_.setBounds(6,auditionY,embeddedTrack?106:88,24);stop_.setBounds(embeddedTrack?118:98,auditionY,embeddedTrack?103:58,24);previewVariation_.setBounds(162,auditionY,128,24);
    boundary_.setBounds(296,auditionY,138,24);loop_.setBounds(296,auditionY,98,24);
    previewBand_.setBounds(bandOnAuditionRow?396:6,bandOnAuditionRow?auditionY:auditionY+29,
        std::max(100,getWidth()-(bandOnAuditionRow?402:12)),24);
    int top=previewBand_.isVisible()?122:93;
    if(membershipLabel_.isVisible()){
        membershipLabel_.setBounds(6,top,130,20);top+=22;
        constexpr int buttonWidth=44,buttonHeight=22;
        const auto perRow=std::max(1,std::min(32,width/buttonWidth));
        for(std::size_t i=0;i<membership_.size();++i)
            membership_[i].setBounds(6+static_cast<int>(i)%perRow*buttonWidth,
                top+static_cast<int>(i)/perRow*buttonHeight,buttonWidth,buttonHeight);
        top+=(31/perRow+1)*buttonHeight+4;
    }
    if(resetVariation_.isVisible()){
        resetVariation_.setBounds(6,top,width,24);
        top+=28;
    }
    enablePlay_.setBounds(6,top,width,24);notifications_.setBounds(6,top+27,width,24);
    viewport_.setVisible(!piano&&page!=flagsPage);
    viewport_.setBounds(0,top,getWidth(),choices?46:std::max(20,y-top-28));
    form_.setSize(std::max(100,viewport_.getWidth()-16),choices?45:page==2&&!embeddedTrack?336:264);form_.resized();
    if(styleRoll){
        const int left=6+PatternRoll::stylePianoWidth;
        const int step=std::clamp((getWidth()-left-48)/16,9,17);
        for(std::size_t i=0;i<styleVariations_.size();++i)
            styleVariations_[i].setBounds(left+step*static_cast<int>(i%16),34+15*static_cast<int>(i/16),step,15);
        styleVariationChoices_.setBounds(left+step*16+2,34,24,30);
        partDisclosure_.setBounds(std::min(left+370,getWidth()-22),34,16,16);
        roll_.setBounds(6,65,width,std::clamp(auditionY-69,20,205));
    }else roll_.setBounds(6,top,width,std::max(20,y-top-26));
    variationTable_->setBounds(6,top+48,width,std::max(20,y-top-51));
    status_.setBounds(6,y-25,getWidth()-12,24);
    apply_.setBounds(6,y,70,24);unique_.setBounds(82,y,140,24);
    const auto noteX=wrap?6:228,noteY=wrap?y+28:y;
    addNote_.setBounds(noteX,noteY,85,24);cloneNote_.setBounds(noteX+91,noteY,90,24);deleteNote_.setBounds(noteX+187,noteY,90,24);
    motifProperties_.setBounds(6,y,88,24);assignBand_.setBounds(100,y,110,24);editBand_.setBounds(216,y,140,24);
    if(piano)unique_.setBounds(6,y,140,24);
    noteProperties_.setBounds(152,y,108,24);
    zoomOut_.setBounds(wrap?6:266,wrap?y+28:y,75,24);zoomIn_.setBounds(wrap?87:347,wrap?y+28:y,75,24);
    allowAll_.setBounds(82,y,80,24);disableVariation_.setBounds(168,y,76,24);
    convertChoices_.setBounds(wrap?6:250,wrap?y+28:y,145,24);
}
