#include "DlsEditor.h"
#include "NativePcmButtons.h"
#include "../appearance/AppKitControlButtons.h"
#include "../appearance/AppKitDocumentViewport.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../appearance/NativeApplicationCommands.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/AppKitEditorPointer.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/NativeIconAssets.h"
#include "../appearance/ViewportWheel.h"
#include "../appearance/PropertyFrame.h"
#include "DlsInstrumentPaint.h"
#include "WaveformPaint.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <producer/formats/dls_edit.h>
#include <producer/formats/wave_edit.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
#include <vector>
namespace dm=producer::formats::directmusic;
namespace {
long long number(const juce::String& entry,long long low,long long high){const auto text=entry.trim().toStdString();std::size_t used=0;long long value=0;try{value=std::stoll(text,&used);}catch(...){throw std::runtime_error("Enter a whole number");}if(used!=text.size()||value<low||value>high)throw std::runtime_error("Value outside allowed range");return value;}
double decimal(const juce::String& entry,double low,double high){const auto text=entry.trim().toStdString();std::size_t used=0;double value=0;try{value=std::stod(text,&used);}catch(...){throw std::runtime_error("Enter a number");}if(used!=text.size()||!std::isfinite(value)||value<low||value>high)throw std::runtime_error("Value outside allowed range");return value;}
juce::String noteName(int note){return juce::MidiMessage::getMidiNoteName(note,true,true,5);}
int noteNumber(const juce::String& entry){
    const auto text=entry.trim();
    for(int key=0;key<128;++key)if(text.equalsIgnoreCase(noteName(key)))return key;
    return static_cast<int>(number(text,0,127));
}
bool hasArticulation(const producer::formats::Chunk& owner){
    return owner.find("LIST","lart")||owner.find("LIST","lar2");
}

}

class DlsEditor::CollectionField final {
public:
    CollectionField(DlsEditor& owner, std::size_t index)
        : input_("", "", desktop::ClassicTextInput::Actions{
              .submit = [this, &owner, index](std::string) {
                  if (owner.page_.getSelectedId() != 5) owner.commit();
                  else if (index == 2) owner.scalePcm();
                  else input_.resignFocus();
              },
              .cancel = [&owner](bool restore) { if (restore) owner.configure(); },
              .change = [&owner](std::string) { if (owner.page_.getSelectedId() == 5) owner.repaintWaveform(); },
              .tab = [this](bool backwards) {
                  desktop::NativeAppKitWindow::focusSiblingView(input_.accessibilityHandle(), backwards);
              }}, style()) {}

    void setVisible(bool value) { visible_ = value; }
    bool isVisible() const { return visible_; }
    void setBounds(float x, float y, float width, float height) { frame_ = {x, y, width, height}; }
    Rect labelBounds() const { return {frame_.x, frame_.y, frame_.width, std::min(18.0f, frame_.height)}; }
    const juce::String& caption() const { return caption_; }
    juce::String text() const { return juce::String(input_.text()); }
    void assign(const juce::String& label, const juce::String& value) {
        caption_ = label;
        input_.setTitle(label.toStdString());
        setText(value);
    }
    void setText(const juce::String& value) { input_.setText(value.toStdString()); }
    void* nativeKeyView() const { return input_.attached() ? input_.accessibilityHandle() : nullptr; }
    void present(void* host, Rect clip) {
        auto edit = frame_;
        edit.removeFromTop(18);
        const auto visible = edit.intersect(clip);
        if (!host || !visible_ || visible.empty() || !input_.attach(host, edit, visible, desktop::ClassicTextInput::Host::peer))
            input_.detach(false);
    }
    void paintLabel(desktop::sequence::Painter& painter) const {
        auto area = labelBounds();
        area.removeFromLeft(3);
        area.removeFromRight(3);
        painter.text(area, caption_.toRawUTF8(), desktop::sequence::Font::caption, 12, 0xff000000);
    }

private:
    desktop::ClassicTextInput input_;
    juce::String caption_;
    Rect frame_;
    bool visible_ = false;

    static desktop::ClassicTextInput::Style style() {
        desktop::ClassicTextInput::Style result;
        result.size = 10.5f;
        result.textInset = {2, 0};
        result.editingInset = {2, 0};
        result.border = desktop::ClassicTextInput::Border::simpleInset;
        return result;
    }
};

class DlsEditor::Canvas final
{
public:
    explicit Canvas(DlsEditor& editor) : owner(editor) {
    }
    void* nativeKeyView() const { return input_.nativeView(); }
    bool focusNative() const { return input_.focus(); }
    void layout(Rect frame) { frame_ = frame; }
    Rect bounds() const { return frame_; }
    int getWidth() const { return static_cast<int>(frame_.width); }
    int getHeight() const { return static_cast<int>(frame_.height); }
    void present(void* host, Rect clip) {
        const auto visible = frame_.intersect(clip);
        if (!host || visible.empty()) input_.detach();
        else input_.attach(host, frame_, visible.translated({-frame_.x, -frame_.y}));
    }
    Rect waveArea() const {
        Rect area{0, 0, frame_.width, frame_.height};
        if (!owner.showPoolWave_) {
            area = area.reduced(8);
            area.removeFromBottom(64);
            return area;
        }
        const auto remaining = frames() - std::min(owner.waveFirst_, frames());
        area.width = static_cast<float>(std::min<double>(getWidth(), std::ceil(remaining / owner.waveFramesPerPoint_)));
        return area;
    }
private:
    DlsEditor& owner;std::optional<std::size_t> drag_;
    bool press(int x, int y, bool contextMenu) {
        if (owner.showPoolWave_ && contextMenu) return false;
        if (!owner.showPoolWave_ && y > getHeight() - 64) {
            owner.play(std::clamp(static_cast<int>((x - 8) * 128.0 / std::max(1, getWidth() - 16)), 0, 127));
            return false;
        }
        const auto inside = waveArea().contains({static_cast<float>(x), static_cast<float>(y)});
        if (owner.page_.getSelectedId() != 5 || !inside || !frames()) return false;
        drag_ = frame(x);
        select(x);
        return true;
    }

    void drag(int x) {
        if (drag_ && owner.page_.getSelectedId() == 5 && frames()) select(x);
    }

    Rect frame_;

    desktop::AppKitEditorPointer input_{"DLS waveform and key range", "Select sample frames or audition the Collection keyboard",
        {.press = [this](auto event) {
             return press(juce::roundToInt(event.local.x), juce::roundToInt(event.local.y), event.contextMenu);
         },
         .drag = [this](auto event) { drag(juce::roundToInt(event.local.x)); },
         .release = [this](auto) { drag_.reset(); },
         .cancel = [this] { drag_.reset(); },
         .scroll = {}}, true};

    std::size_t frames() const{return owner.wave_<owner.view_.waves.size()?owner.view_.waves[owner.wave_].mono.size():0;}
    std::size_t frame(int x) const{
        if(owner.showPoolWave_){
            const auto offset=static_cast<std::size_t>(std::clamp(x,0,getWidth())*owner.waveFramesPerPoint_);
            return std::min(frames()-1,owner.waveFirst_+offset);
        }
        const auto area = waveArea();
        const auto ratio = (x - area.x) / static_cast<double>(std::max(1.0f, area.width));
        return std::min(frames()-1,static_cast<std::size_t>(std::clamp(ratio,0.0,1.0)*frames()));
    }
    void select(int x){const auto at=frame(x);owner.setPcmSelection(std::min(*drag_,at),std::max(*drag_,at)+1,*drag_);}
};
#include "DlsInstrumentViews.inc"

void DlsEditor::Notice::paint(desktop::sequence::Painter& painter) const {
    if (text.isEmpty()) return;
    auto area = bounds;
    area.removeFromLeft(3);
    area.removeFromRight(3);
    painter.text(area, text.toRawUTF8(), desktop::sequence::Font::caption, 12, 0xff000000,
        desktop::sequence::TextAlignment::left, 0.7f, true);
}

#include "DlsCollectionViews.inc"



DlsEditor::DlsEditor(std::shared_ptr<producer::project::Document> source):DocumentEditor(std::move(source)),
    canvas_(std::make_unique<Canvas>(*this)),instrumentPanel_(std::make_unique<InstrumentPanel>(*this)){
    instrumentViewportFace_ = std::make_unique<InstrumentViewportFace>(*this);
    instruments_.setTitle("DLS Instrument");regions_.setTitle("DLS Region");waves_.setTitle("DLS Wave");page_.setTitle("DLS property page");page_.addItemList({"Instrument","Region","Sample / Loop","Envelope","PCM Edit"},1);page_.setSelectedId(1,juce::dontSendNotification);
    instruments_.onChange=[this]{if(updating_)return;instrument_=static_cast<std::size_t>(std::max(0,instruments_.getSelectedId()-1));region_.reset();refreshDocument();};
    regions_.onChange=[this]{
        if(updating_)return;
        const int index=regions_.getSelectedId()-2;
        selectRegion(index>=0?std::optional<std::size_t>(static_cast<std::size_t>(index)):std::nullopt);
    };
    waves_.onChange=[this]{if(!updating_&&waves_.getSelectedId()>0)selectWave(static_cast<std::size_t>(waves_.getSelectedId()-1));};page_.onChange=[this]{if(!updating_)configure();};
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        fields_[i] = std::make_unique<CollectionField>(*this, i);
    }
    collectionFace_ = std::make_unique<CollectionFace>(*this);
    poolFace_ = std::make_unique<PoolFace>(*this);
    tone_.onClick=[this]{
        std::size_t added=0;
        if(change("Add DLS Tone",[&](auto& root){std::vector<float> pcm(4800);for(std::size_t i=0;i<pcm.size();++i)pcm[i]=static_cast<float>(std::sin(i*440*2*std::numbers::pi/48000)*.5);added=dm::appendDlsWave(root,dm::newPcmWave("Tone",48000,pcm));dm::Region p;p.unityNote=69;p.loopLength=4800;dm::setDlsWaveSample(root,added,p);}))selectWave(added);
    };
    import_.onClick=[this]{if(chooseWaveFile)chooseWaveFile();};
    addProjectWave_.onClick=[this]{if(chooseProjectWave)chooseProjectWave();};
    extractWave_.onClick=[this]{
        try{if(createWaveDocument)createWaveDocument(dm::extractDlsWave(document->root(),wave_));}
        catch(const std::exception& e){if(failure)failure(e.what());}
    };
    add_.onClick=[this]{change("Add DLS Instrument",[&](auto& root){instrument_=dm::appendDefaultDlsInstrument(root,wave_);region_=0;});};
    addRegion_.onClick=[this]{change("Add DLS Region",[&](auto& root){region_=dm::appendDlsRegion(root,instrument_,wave_);});};
    duplicateRegion_.onClick=[this]{if(region_)change("Duplicate DLS Region",[&](auto& root){region_=dm::duplicateDlsRegion(root,instrument_,*region_);});};
    deleteRegion_.onClick=[this]{if(region_)change("Delete DLS Region",[&](auto& root){const auto previous=*region_;dm::removeDlsRegion(root,instrument_,previous);region_=previous?previous-1:0;});};
    trim_.onClick=[this]{trimPcm();};scale_.onClick=[this]{scalePcm();};
    trim_.setTooltip("Keep the selected sample frames. Referencing loops are clipped and shifted. Undo restores PCM and loops together.");scale_.setTooltip("Scale all channels of this Wave, with integer clipping. Region attenuation stays unchanged.");
    preview_.onClick=[this]{const auto r=sampleValue();play(std::clamp<int>(r.unityNote,r.keyLow,r.keyHigh));};stop_.onClick=[this]{if(stopAudition)stopAudition();};inherit_.onClick=[this]{if(region_)change("Inherit DLS Wave sample",[&](auto& root){dm::inheritDlsRegionSample(root,instrument_,*region_);});};
    resizeEditor(760, 520);
    refreshDocument();
}
DlsEditor::~DlsEditor() {
    directView_ = nullptr;
    presentCollectionViews();
    instrumentViewportFace_->present(nullptr);
}
bool DlsEditor::snapshotRegionWaveChoices(const juce::File& file) const {
    return instrumentPanel_->snapshotWaveChoices(file);
}

void DlsEditor::setDirectEditorView(void* view) {
    directView_ = view;
    presentCollectionViews();
    instrumentViewportFace_->present(instrumentPanelVisible() && desktop::NativeAppKitWindow::viewIsShowing(view) ? view : nullptr);
}

bool DlsEditor::focusDirectEditor() {
    if (showPoolWave_) return canvas_->focusNative();
    if (showInstrumentPanel_) return instrumentPanel_->focusNative();
    return instruments_.focus();
}

bool DlsEditor::scrollDirectEditor(desktop::sequence::Point, float x, float y, bool shift) {
    return instrumentPanelVisible() && instrumentViewportFace_->scroll(x, y, shift);
}
bool DlsEditor::snapshotContextMenu(const juce::File& file) const {
    return instrumentPanel_->snapshotContextMenu(file);
}

bool DlsEditor::snapshotCollectionChoices(const juce::File& file) const {
    for (const auto* choice : {&instruments_, &regions_, &waves_, &page_})
        if (choice->snapshot(file)) return true;
    return false;
}
std::string DlsEditor::title() const{
    if(openedPoolWave())return (TRANS("Wave")+": "+view_.waves[wave_].name).toStdString();
    if(!showInstrumentPanel_||instrument_>=view_.instruments.size())return DocumentEditor::title();
    const auto& i=view_.instruments[instrument_];
    const auto prefix=TRANS("Instrument").toStdString()+": "+(i.name.empty()?std::string{}:i.name+": ");
    return prefix+std::to_string((i.bank>>8)&127u)+", "+
        std::to_string(i.bank&127u)+", "+std::to_string(i.program);
}
void DlsEditor::selectRegion(std::optional<std::size_t> index){
    region_=index;
    for(const auto& r:view_.regions)
        if(r.instrument==instrument_&&index&&r.index==*index)wave_=r.wave;
    regions_.setSelectedId(index?static_cast<int>(*index)+2:1,juce::dontSendNotification);
    waves_.setSelectedId(static_cast<int>(wave_)+1,juce::dontSendNotification);
    configure();
}
void DlsEditor::selectWave(std::size_t index){
    if(index>=view_.waves.size())return;
    wave_=index;
    region_.reset();
    waves_.setSelectedId(static_cast<int>(index)+1,juce::dontSendNotification);
    regions_.setSelectedId(1,juce::dontSendNotification);
    configure();
}
void DlsEditor::addWave(const producer::formats::Chunk& source,const std::string& fallbackName){
    std::size_t added=0;
    if(change("Add DLS Wave",[&](auto& root){added=dm::appendDlsWave(root,source,fallbackName);}))selectWave(added);
}
void DlsEditor::openPoolWave(std::size_t index){
    if(index>=view_.waves.size())return;
    if(!showPoolWave_||wave_!=index){
        waveFirst_=0;
        // Choose a power-of-two scale using a fixed initial width, so resizing does not change it.
        constexpr std::size_t initialWidth=1024;
        const auto frames=view_.waves[index].mono.size();
        const auto framesPerPoint=(frames+initialWidth-1)/initialWidth;
        waveFramesPerPoint_=static_cast<double>(std::bit_ceil(framesPerPoint));
    }
    showPoolWave_=true;
    showInstrumentPanel_=false;
    page_.setSelectedId(5,juce::dontSendNotification);
    selectWave(index);
    canvas_->focusNative();
    if(poolWaveViewChanged)poolWaveViewChanged(index);
}
std::optional<std::size_t> DlsEditor::openedPoolWave() const noexcept {
    return showPoolWave_&&valid_&&wave_<view_.waves.size()?std::optional(wave_):std::nullopt;
}
juce::String DlsEditor::waveZoomStatus() const {
    return waveFramesPerPoint_>=1.0?"Zoom 1:"+juce::String(static_cast<juce::int64>(waveFramesPerPoint_)):
        "Zoom "+juce::String(static_cast<int>(1.0/waveFramesPerPoint_))+":1";
}
juce::String DlsEditor::waveFormatStatus() const {return waveFormat_;}
bool DlsEditor::canZoomWave(bool in) const noexcept {
    return openedPoolWave()&&!view_.waves[wave_].mono.empty()&&
        (in?waveFramesPerPoint_>0.125:waveFramesPerPoint_<view_.waves[wave_].mono.size());
}
void DlsEditor::zoomWave(bool in){
    if(!canZoomWave(in))return;
    waveFramesPerPoint_*=in?0.5:2.0;
    updateWaveScroll();
}
void DlsEditor::scrollWaveTo(double first) {
    waveFirst_ = static_cast<std::size_t>(std::llround(first));
    poolFace_->setOffset(static_cast<double>(waveFirst_));
    presentCollectionViews();
}
void DlsEditor::updateWaveScroll(){
    if(!openedPoolWave())return;
    const auto frames=view_.waves[wave_].mono.size();
    const auto capacity=static_cast<std::size_t>(std::ceil(std::max(1,canvas_->getWidth())*waveFramesPerPoint_));
    constexpr int trailingSpace=100;
    const auto paddedFrames=frames+static_cast<std::size_t>(std::ceil(trailingSpace*waveFramesPerPoint_));
    const auto limit=frames>0&&paddedFrames>capacity?std::min(frames-1,paddedFrames-capacity):0;
    waveFirst_=std::min(waveFirst_,limit);
    poolFace_->setRange(static_cast<double>(capacity + limit), static_cast<double>(capacity),
        static_cast<double>(waveFirst_), std::max(1.0, waveFramesPerPoint_));
    presentCollectionViews();
    repaintWaveform();
    if(waveZoomChanged)waveZoomChanged();
}
void DlsEditor::openCollection(){
    if(!showInstrumentPanel_&&!showPoolWave_)return;
    const bool leavingWave=showPoolWave_;
    if(leavingWave)page_.setSelectedId(1,juce::dontSendNotification);
    showPoolWave_=false;
    showInstrumentPanel_=false;
    configure();
    instruments_.focus();
    if(leavingWave&&poolWaveViewChanged)poolWaveViewChanged(std::nullopt);
}
void DlsEditor::openInstrument(std::size_t index,std::size_t region){
    if(index>=view_.instruments.size())return;
    if(showInstrumentPanel_&&instrument_==index&&region_==region)return;
    const bool leavingWave=showPoolWave_;
    showPoolWave_=false;
    showInstrumentPanel_=true;
    page_.setSelectedId(1,juce::dontSendNotification);
    instrument_=index;
    region_=region;
    refreshDocument();
    instrumentPanel_->focusNative();
    if(leavingWave&&poolWaveViewChanged)poolWaveViewChanged(std::nullopt);
}
dm::Region DlsEditor::sampleValue() const{if(page_.getSelectedId()!=5)for(const auto& r:view_.regions)if(r.instrument==instrument_&&region_&&r.index==*region_)return r;if(wave_<view_.waves.size()){auto r=dm::waveParameters(dm::dlsWaveAt(document->root(),wave_));r.wave=wave_;return r;}return {};}
void DlsEditor::refreshDocument(){updating_=true;try{view_=dm::inspectDls(document->root());valid_=true;instrument_=view_.instruments.empty()?0:std::min(instrument_,view_.instruments.size()-1);wave_=view_.waves.empty()?0:std::min(wave_,view_.waves.size()-1);instruments_.clear(juce::dontSendNotification);for(const auto& i:view_.instruments)instruments_.addItem(juce::String(i.name.empty()?"Instrument "+std::to_string(i.program+1):i.name),static_cast<int>(i.index)+1);instruments_.setSelectedId(static_cast<int>(instrument_)+1,juce::dontSendNotification);regions_.clear(juce::dontSendNotification);regions_.addItem(TRANS("Instrument / Wave defaults"),1);bool found=false;for(const auto& r:view_.regions)if(r.instrument==instrument_){regions_.addItem("Region "+juce::String(static_cast<int>(r.index)+1)+"  Keys "+juce::String(r.keyLow)+"-"+juce::String(r.keyHigh),static_cast<int>(r.index)+2);if(region_&&*region_==r.index){found=true;wave_=r.wave;}}if(!found)region_.reset();regions_.setSelectedId(region_?static_cast<int>(*region_)+2:1,juce::dontSendNotification);waves_.clear(juce::dontSendNotification);for(std::size_t i=0;i<view_.waves.size();++i)waves_.addItem("Wave "+juce::String(static_cast<int>(i)+1)+" "+juce::String(view_.waves[i].name),static_cast<int>(i)+1);waves_.setSelectedId(static_cast<int>(wave_)+1,juce::dontSendNotification);}catch(const std::exception& e){valid_=false;view_={};notice_.setText(e.what(),juce::dontSendNotification);}updating_=false;
    configure();
}
void DlsEditor::configure(){fieldsUsed_=0;const auto add=[&](const char* label,const juce::String& value){fields_[static_cast<std::size_t>(fieldsUsed_++)]->assign(label,value);};const int page=page_.getSelectedId();const auto sample=sampleValue();
    waveformLoop_.reset();
    if(page==5&&sample.loopLength)waveformLoop_=std::pair{static_cast<std::size_t>(sample.loopStart),static_cast<std::size_t>(sample.loopStart)+sample.loopLength};
    if(valid_){if(page==1&&instrument_<view_.instruments.size()){const auto& i=view_.instruments[instrument_];add("Name",i.name);add("Program (1-128)",juce::String(i.program+1));add("Bank MSB",juce::String((i.bank>>8)&127));add("Bank LSB",juce::String(i.bank&127));add("Percussion (0/1)",i.bank&0x80000000u?"1":"0");}
        if(page==2&&region_){add("Key low",juce::String(sample.keyLow));add("Key high",juce::String(sample.keyHigh));add("Velocity low",juce::String(sample.velocityLow));add("Velocity high",juce::String(sample.velocityHigh));add("Wave (1-based)",juce::String(static_cast<int>(sample.wave)+1));add("Key group",juce::String(sample.keyGroup));}
        if(page==3&&!view_.waves.empty()){add("Root key",juce::String(sample.unityNote));add("Fine tune (cents)",juce::String(sample.fineTune));add("Attenuation (dB)",juce::String(sample.attenuation/(65536.0*10),4));add("Loop start (frames)",juce::String(sample.loopStart));add("Loop length (frames)",juce::String(sample.loopLength));add("Loop type (0/1)",juce::String(sample.loopType));}
        if(page==4&&instrument_<view_.instruments.size()){unsigned ignored=0;const auto e=dm::dlsEnvelope(dm::dlsInstrumentAt(document->root(),instrument_),region_?&dm::dlsRegionAt(document->root(),instrument_,*region_):nullptr,ignored);add("Attack (seconds)",juce::String(e.attack,6));add("Decay (seconds)",juce::String(e.decay,6));add("Sustain (%)",juce::String(e.sustain*100,4));add("Release (seconds)",juce::String(e.release,6));}
        if(page==5&&!view_.waves.empty()){add("Selection start (frame)","0");add("Selection end (exclusive)",juce::String(static_cast<juce::int64>(view_.waves[wave_].mono.size())));add("PCM volume (%)","100");add("Insert at (frame)","0");}
    }
    const bool showPanel=showInstrumentPanel_&&valid_&&instrument_<view_.instruments.size();
    const bool showCollection=!showPanel&&!showPoolWave_;
    for (std::size_t i=0;i<fields_.size();++i) fields_[i]->setVisible(showCollection&&i<static_cast<std::size_t>(fieldsUsed_));
    add_.setEnabled(valid_&&!view_.waves.empty());preview_.setEnabled(valid_&&!view_.waves.empty()&&(page==3||page==5||!view_.instruments.empty()));inherit_.setEnabled(valid_&&region_.has_value());
    for(auto* button:{&addRegion_,&duplicateRegion_,&deleteRegion_})button->setVisible(page==2);
    addRegion_.setEnabled(valid_&&!view_.instruments.empty()&&!view_.waves.empty());duplicateRegion_.setEnabled(valid_&&region_.has_value());deleteRegion_.setEnabled(valid_&&region_.has_value());
    trim_.setVisible(page==5);scale_.setVisible(page==5);
    const bool hasPcm=valid_&&!view_.waves.empty()&&!view_.waves[wave_].mono.empty();
    trim_.setEnabled(hasPcm);scale_.setEnabled(hasPcm);
    addProjectWave_.setEnabled(valid_);
    extractWave_.setEnabled(valid_&&!view_.waves.empty());
    if(page==5)preview_.setEnabled(hasPcm);
    for (auto* choice : {&instruments_, &regions_, &waves_, &page_}) choice->setVisible(showCollection);
    for (auto* button : {&tone_, &import_, &add_, &preview_, &stop_, &inherit_, &addProjectWave_, &extractWave_})
        button->setVisible(showCollection);
    if(!showCollection){
        trim_.setVisible(false);scale_.setVisible(false);
    }
    if(showPanel)instrumentPanel_->refresh();
    refreshAuditionNotice();
    layout();
    repaintWaveform();
}

bool DlsEditor::auditionUsesWave() const {
    const auto page=page_.getSelectedId();
    return (page==3&&!region_)||page==5;
}

void DlsEditor::refreshAuditionNotice() {
    if(!valid_)return;
    juce::String text;
    if(!showInstrumentPanel_)text=region_?"Region selected. Enter commits; Inherit Wave removes its sample override.":
        "Instrument / Wave defaults. Select a Region to edit its range or override.";
    if(page_.getSelectedId()==5&&!view_.waves.empty()){
        const auto info=dm::inspectPcm(dm::dlsWaveAt(document->root(),wave_));
        waveFormat_=juce::String(info.sampleRate)+" Hz "+juce::String(info.bits)+" bit "+
            (info.channels==1?"Mono":info.channels==2?"Stereo":juce::String(info.channels)+" channels")+
            ", "+juce::String(static_cast<juce::int64>(info.frames))+" samples";
        text=waveFormat_;
    }
    if(auditionQueries&&!auditionUsesWave()&&instrument_<view_.instruments.size()){
        const auto queries=auditionQueries();
        const auto& root=document->root();
        const auto& instrument=dm::dlsInstrumentAt(root,instrument_);
        const auto collection=dm::dlsCondition(root,queries);
        unsigned playable=0,matched=0,excluded=0,unresolved=0;
        bool unresolvedArticulation=false;
        const auto checkArticulations=[&](const auto& owner){
            for(const auto& list:owner.children)if(list.id=="LIST"&&(list.type=="lart"||list.type=="lar2"))
                if(dm::dlsConditionUnresolved(dm::dlsCondition(list,queries)))unresolvedArticulation=true;
        };
        std::size_t index=0;
        for(const auto& regionChunk:instrument.find("LIST","lrgn")->children){
            if(regionChunk.id!="LIST"||(regionChunk.type!="rgn "&&regionChunk.type!="rgn2"))continue;
            const auto current=index++;
            if(region_&&*region_!=current)continue;
            const auto result=dm::dlsConditionAllows(collection)?dm::dlsCondition(regionChunk,queries):collection;
            if(dm::dlsConditionAllows(result)){
                ++playable;
                if(result==dm::DlsCondition::match||collection==dm::DlsCondition::match)++matched;
                checkArticulations(regionChunk);
            }else if(dm::dlsConditionUnresolved(result))++unresolved;
            else ++excluded;
        }
        if(playable)checkArticulations(instrument);
        if(matched||excluded||unresolved||unresolvedArticulation){
            text="DLS audition: "+juce::String(playable)+" eligible, "+juce::String(excluded)+" condition false, "+
                juce::String(unresolved)+" unresolved";
            if(unresolvedArticulation)text+=". Unresolved articulation omitted";
        }
    }
    notice_.setText(text,juce::dontSendNotification);
    if (instrumentViewportFace_->attached()) instrumentViewportFace_->repaintNotice();
    if (collectionFace_->attached()) collectionFace_->repaintNotice();
}
void DlsEditor::trimPcm(){if(valid_&&!view_.waves.empty())change("Trim DLS PCM",[&](auto& root){const auto [begin,end]=pcmSelection();dm::trimDlsWave(root,wave_,begin,end);});}
void DlsEditor::scalePcm(){if(valid_&&!view_.waves.empty())change("Scale DLS PCM",[&](auto& root){dm::scaleDlsWave(root,wave_,static_cast<unsigned>(number(fields_[2]->text(),0,400)));});}
std::pair<std::size_t,std::size_t> DlsEditor::pcmSelection() const {
    const auto frames=static_cast<long long>(view_.waves.at(wave_).mono.size());
    return {static_cast<std::size_t>(number(fields_[0]->text(),0,frames)),static_cast<std::size_t>(number(fields_[1]->text(),0,frames))};
}
std::size_t DlsEditor::pcmInsertion() const{
    return static_cast<std::size_t>(number(fields_[3]->text(),0,static_cast<long long>(view_.waves.at(wave_).mono.size())));
}
void DlsEditor::setPcmSelection(std::size_t begin,std::size_t end,std::size_t insertion){
    fields_[0]->setText(juce::String(static_cast<juce::int64>(begin)));
    fields_[1]->setText(juce::String(static_cast<juce::int64>(end)));
    fields_[3]->setText(juce::String(static_cast<juce::int64>(insertion)));
    repaintWaveform();
}
bool DlsEditor::change(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit){
    try{
        if(!document->apply(label,edit)){
            if(showInstrumentPanel_)instrumentPanel_->refresh();
            return false;
        }
        refreshDocument();if(changed)changed();return true;
    }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());return false;}
}
void DlsEditor::bindPcmCommands(desktop::ApplicationCommands& manager){
    collectionFace_->bindPcmCommands(manager);
}
bool DlsEditor::canPcmCommand(int id,const EditorClipboard& clipboard) const {
    if(!valid_||page_.getSelectedId()!=5||view_.waves.empty())return false;
    if(id==editSelectAll)return !view_.waves[wave_].mono.empty();
    try{
        if(id==editPaste){
            const auto* clip=std::get_if<CopiedPcm>(&clipboard);
            (void)pcmInsertion();
            return clip&&dm::matchingPcmFormats(dm::inspectPcm(dm::dlsWaveAt(document->root(),wave_)),dm::inspectPcm(clip->wave));
        }
        if(id==editCut||id==editCopy||id==editDelete){const auto [begin,end]=pcmSelection();return begin<end;}
    }catch(const std::exception&){}
    return false;
}
void DlsEditor::performPcmCommand(int id,EditorClipboard& clipboard){
    if(!canPcmCommand(id,clipboard))return;
    if(id==editSelectAll){setPcmSelection(0,view_.waves[wave_].mono.size(),0);return;}
    if(id==editPaste){
        const auto& clip=std::get<CopiedPcm>(clipboard).wave;
        const auto at=pcmInsertion(),frames=dm::inspectPcm(clip).frames;
        if(change("Paste DLS PCM",[&](auto& root){dm::insertDlsWaveFrames(root,wave_,at,clip);}))
            setPcmSelection(at,at+frames,at);
        return;
    }
    const auto [begin,end]=pcmSelection();
    const auto& source=dm::dlsWaveAt(document->root(),wave_);
    if(id==editCopy){clipboard=CopiedPcm{dm::copyPcmFrames(source,begin,end)};return;}
    std::optional<CopiedPcm> cut;
    if(id==editCut)cut=CopiedPcm{dm::copyPcmFrames(source,begin,end)};
    if(change(id==editCut?"Cut DLS PCM":"Delete DLS PCM",[&](auto& root){dm::eraseDlsWaveFrames(root,wave_,begin,end);})){
        if(cut)clipboard=std::move(*cut);
        setPcmSelection(begin,begin,begin);
    }
}
void DlsEditor::commit(){if(!valid_||!fieldsUsed_)return;change("DLS Properties",[&](auto& root){const auto page=page_.getSelectedId();if(page==1){const auto bank=static_cast<std::uint32_t>((number(fields_[2]->text(),0,127)<<8)|number(fields_[3]->text(),0,127))|(number(fields_[4]->text(),0,1)?0x80000000u:0);dm::changeDlsInstrument(root,instrument_,bank,static_cast<std::uint32_t>(number(fields_[1]->text(),1,128)-1),fields_[0]->text().toStdString());}
    else if(page==2&&region_){auto r=sampleValue();r.keyLow=static_cast<std::uint16_t>(number(fields_[0]->text(),0,127));r.keyHigh=static_cast<std::uint16_t>(number(fields_[1]->text(),0,127));r.velocityLow=static_cast<std::uint16_t>(number(fields_[2]->text(),0,127));r.velocityHigh=static_cast<std::uint16_t>(number(fields_[3]->text(),0,127));r.wave=static_cast<std::size_t>(number(fields_[4]->text(),1,static_cast<long long>(view_.waves.size()))-1);r.keyGroup=static_cast<std::uint16_t>(number(fields_[5]->text(),0,15));dm::changeDlsRegion(root,instrument_,*region_,r);wave_=r.wave;}
    else if(page==3){auto r=sampleValue();r.unityNote=static_cast<std::uint16_t>(number(fields_[0]->text(),0,127));r.fineTune=static_cast<std::int16_t>(number(fields_[1]->text(),-12000,12000));r.attenuation=static_cast<std::int32_t>(std::lround(decimal(fields_[2]->text(),-24,96)*10*65536));r.loopStart=static_cast<std::uint32_t>(number(fields_[3]->text(),0,UINT32_MAX));r.loopLength=static_cast<std::uint32_t>(number(fields_[4]->text(),0,UINT32_MAX));r.loopType=static_cast<std::uint32_t>(number(fields_[5]->text(),0,1));if(region_)dm::changeDlsRegion(root,instrument_,*region_,r);else dm::setDlsWaveSample(root,wave_,r);}
    else if(page==4)dm::setDlsEnvelope(root,instrument_,region_,{decimal(fields_[0]->text(),0,60),decimal(fields_[1]->text(),0,60),decimal(fields_[2]->text(),0,100)/100,decimal(fields_[3]->text(),0,60)});
});}
void DlsEditor::play(int key){
    if(!valid_||!audition)return;
    try{
        const auto queries=auditionQueries?auditionQueries():dm::DlsQueries{};
        auto samples=auditionUsesWave()?desktop::auditionDlsWave(document->root(),wave_):
            desktop::auditionDls(document->root(),instrument_,region_,&queries);
        const auto note=static_cast<unsigned>(key);
        if(!std::any_of(samples.begin(),samples.end(),[note](const auto& sample){
            return note>=sample.keyLow&&note<=sample.keyHigh&&96u>=sample.velocityLow&&96u<=sample.velocityHigh;
        })){
            if(stopAudition)stopAudition();
            return;
        }
        audition(std::move(samples),key);
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
bool DlsEditor::hasNativeContent() const {
    return instrumentViewportFace_->attached() || collectionFace_->attached() || poolFace_->attached();
}

void DlsEditor::repaintWaveform() {
    if (collectionFace_->attached()) {
        collectionFace_->repaintWaveform();
        return;
    }
    if (poolFace_->attached()) poolFace_->repaintWaveform();
}

void DlsEditor::presentCollectionViews() {
    auto* host = desktop::NativeAppKitWindow::viewIsShowing(directView_) ? directView_ : nullptr;
    const bool panel = instrumentPanelVisible();
    if (!host || panel) canvas_->present(nullptr, {});
    if (showPoolWave_) {
        collectionFace_->present(nullptr);
        poolFace_->present(host);
    } else {
        poolFace_->present(nullptr);
        collectionFace_->present(panel ? nullptr : host);
    }
}

bool DlsEditor::instrumentPanelVisible() const {
    return showInstrumentPanel_ && valid_ && instrument_ < view_.instruments.size();
}

void DlsEditor::resizeEditor(int width, int height) {
    bounds_ = {0, 0, static_cast<float>(std::max(0, width)), static_cast<float>(std::max(0, height))};
    layout();
}

void DlsEditor::layout() {
    const auto bounds = bounds_;
    const bool panel = instrumentPanelVisible();
    if (!panel) instrumentViewportFace_->present(nullptr);
    if (showPoolWave_) {
        auto plot = bounds;
        auto controls = plot.removeFromBottom(15);
        const auto zoomOut = controls.removeFromRight(17);
        const auto zoomIn = controls.removeFromRight(17);
        canvas_->layout(plot);
        poolFace_->layout(bounds, controls, zoomIn, zoomOut);
        if (openedPoolWave()) updateWaveScroll();
        else presentCollectionViews();
        return;
    }
    if (panel) {
        notice_.bounds = {6, std::max(0.0f, bounds.height - 28), std::max(0.0f, bounds.width - 12), 28};
        presentCollectionViews();
        instrumentViewportFace_->layout(bounds);
        instrumentViewportFace_->present(desktop::NativeAppKitWindow::viewIsShowing(directView_) ? directView_ : nullptr);
        return;
    }
    instruments_.setBounds(4, 4, 230, 24);
    regions_.setBounds(240, 4, std::max(100.0f, bounds.width - 244), 24);
    waves_.setBounds(4, 34, 230, 24);
    page_.setBounds(240, 34, 190, 24);
    float x = 4;
    for (auto* button : {&tone_, &import_, &add_, &preview_, &stop_, &inherit_}) {
        const float width = button == &add_ ? 112 : button == &import_ ? 110 : button == &inherit_ ? 105 : 76;
        button->setBounds(x, 66, width, 24);
        x += width + 4;
    }
    addProjectWave_.setBounds(4, 98, 155, 24);
    extractWave_.setBounds(165, 98, 168, 24);
    addRegion_.setBounds(4, 130, 112, 24);
    duplicateRegion_.setBounds(122, 130, 132, 24);
    deleteRegion_.setBounds(260, 130, 112, 24);
    trim_.setBounds(4, 130, 140, 24);
    scale_.setBounds(150, 130, 110, 24);
    const auto page = page_.getSelectedId();
    const bool wrap = page == 5 && bounds.width < 540;
    collectionFace_->layout(bounds, {wrap ? 4.0f : 266.0f, wrap ? 162.0f : 130.0f}, page == 5);
    const float top = wrap ? 198 : page == 2 || page == 5 ? 166 : 132;
    for (int i = 0; i < fieldsUsed_; ++i) fields_[static_cast<std::size_t>(i)]->setBounds(6, top + 4 + i * 48, 230, 42);
    canvas_->layout({245, top, std::max(1.0f, bounds.width - 249), std::max(1.0f, bounds.height - top - 36)});
    notice_.bounds = {6, bounds.height - 30, std::max(0.0f, bounds.width - 12), 26};
    presentCollectionViews();
}
