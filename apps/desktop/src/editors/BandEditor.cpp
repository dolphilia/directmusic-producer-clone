#include "BandEditor.h"
#include "../appearance/MenuModel.h"
#include "BandInstruments.h"
#include "PChannelListWindow.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/AppKitColumnHeader.h"
#include "../appearance/AppKitEditorPointer.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ViewportWheel.h"
#include <producer/formats/style.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace dm=producer::formats::directmusic;
namespace {
enum Column { channelNumber=1,channelName,instrumentName,octave,transpose,priority };
constexpr int channelTableWidth=410,mixerWidth=300,mixerHeight=236;
constexpr int bandTopInset=13,mixerTopInset=33;
constexpr int wideTableHeight=280,narrowTableHeight=154;
constexpr auto selectedRowColour = 0xffbdccd8u;
constexpr auto rowFocusColour = 0xff444444u;

namespace seq = desktop::sequence;

struct CellStyle {
    bool inactive, bold;
};

CellStyle cellStyle(const dm::BandInstrument& instrument, int column) {
    const bool unassigned = !(instrument.flags & 1u);
    const bool pitchColumn = column == octave || column == transpose;
    const bool inactive = (column == instrumentName && unassigned)
        || (pitchColumn && unassigned && !(instrument.flags & 0x80u))
        || (column == priority && (!(instrument.flags & 0x800u) || !instrument.priority));
    return {inactive, column == channelNumber || column == channelName || ((pitchColumn || column == instrumentName) && !inactive)};
}
}

#include "BandNativeControls.inc"

namespace {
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
      vertical_("Band editor vertical scroll", [this](double offset) { setViewportOffset(offsetX_, juce::roundToInt(offset)); },
          "Band editor vertical scrollbar"),
      horizontal_("Band editor horizontal scroll", [this](double offset) { setViewportOffset(juce::roundToInt(offset), offsetY_); },
          desktop::AppKitHorizontalScrollbar::WheelAxis::horizontal, "Band editor horizontal scrollbar"),
      channelHighlighted_(!at.segmentEvent()) {
    const auto& band=dm::bandAt(document->root(),address);
    if(const auto* guid=band.find("guid");guid&&guid->data.size()==16)identity_=producer::formats::readGuid(guid->data,0);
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
    chrome_ = std::make_unique<Chrome>(*this);
    resizeEditor(760, 460);
    refreshDocument();
}
BandEditor::~BandEditor() {
    setDirectEditorView(nullptr);
}
std::string BandEditor::title() const {
    const auto owner=address.standalone()?std::string{}:document->name()+" - ";
    const auto kind=TRANS("Band");
    return (kind+": "+owner+(motifName_.empty()?std::string{}:motifName_+" - ")
        +(band_.name.empty()?kind:juce::String(band_.name))).toStdString();
}
void BandEditor::setNotice(std::string text) {
    notice_ = std::move(text);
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
        setNotice({});
    }catch(const std::exception& e){valid_=false;band_={};motifName_.clear();setNotice(e.what());}
    instrumentLabels_.clear();
    for(const auto& instrument:band_.instruments){
        auto name=instrument.collection&&dlsPatchName?dlsPatchName(instrument):juce::String{};
        if(name.isNotEmpty())name+=" (DLS)";
        if(name.isEmpty()&&gmPatchName)name=gmPatchName(instrument);
        instrumentLabels_.push_back(name.isEmpty()?desktop::bandPatchName(instrument):name);
    }
    const bool hasChannel=valid_&&!band_.instruments.empty();
    list_->updateContent();
    if(hasChannel)list_->selectRow(static_cast<int>(selected_),true);
    else list_->deselectAllRows();
    add_.setEnabled(valid_);properties_.setEnabled(valid_);insert_.setVisible(isRootEditor());insert_.setEnabled(valid_);
    assign_.setEnabled(hasChannel);allKeys_.setEnabled(hasChannel);noKeys_.setEnabled(hasChannel);
    updating_=false;
    updateMixReadout();list_->refreshFace();mixer_->repaint();keyboard_->repaint();
    placeNativeControls();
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
int BandEditor::channelCount() const { return static_cast<int>(band_.instruments.size()); }
juce::String BandEditor::cellText(std::size_t row,int column) const {
    if (row >= band_.instruments.size()) return {};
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
void BandEditor::selectChannelRow(int row){
    if(updating_||row<0){list_->refreshFace();return;}
    selected_=static_cast<std::size_t>(row);
    channelHighlighted_=true;
    updateMixReadout();list_->refreshFace();mixer_->repaint();keyboard_->repaint();
    if(selectionChanged)selectionChanged();
}
void BandEditor::selectPChannel(std::uint32_t channel){
    const auto it=std::find_if(band_.instruments.begin(),band_.instruments.end(),[channel](const auto& i){return i.pchannel==channel;});
    if(it==band_.instruments.end())return;
    selected_=static_cast<std::size_t>(it-band_.instruments.begin());
    const juce::ScopedValueSetter guard(updating_,true);
    list_->selectRow(static_cast<int>(selected_));
    channelHighlighted_=false;
    updateMixReadout();list_->refreshFace();mixer_->repaint();keyboard_->repaint();
}
void BandEditor::highlightChannel(){
    if(channelHighlighted_)return;
    channelHighlighted_=true;
    updateMixReadout();list_->refreshFace();mixer_->repaint();
}
void BandEditor::updateMixReadout(std::optional<std::pair<int,int>> values){
    if(!values&&channelHighlighted_&&selected_<band_.instruments.size()){
        const auto& i=band_.instruments[selected_];
        values=std::pair(i.pan,i.volume);
    }
    mixStatus_=values?"Pan "+desktop::bandPanName(values->first)+" Vol "+juce::String(values->second):juce::String{};
}
void BandEditor::activateChannelRow(int row){
    if(row>=0&&row<channelCount()){list_->selectRow(row);highlightChannel();if(requestProperties)requestProperties();}
}
void BandEditor::deleteChannelRow(int row){
    if(row>=0&&row<channelCount())commit("Remove Band PChannel",[&](auto& band){dm::deleteBandInstrument(band,static_cast<std::size_t>(row));});
}
void BandEditor::showChannelMenu(MenuPoint screenPosition){
    desktop::MenuModel menu;
    menu.addItem(1,TRANS("Insert PChannel"),valid_);
    menu.addItem(2,TRANS("Add/Remove PChannels"),valid_);
    menu.addItem(3,TRANS("Delete PChannel(s)"),valid_&&channelCount()>0);
    menu.addSeparator();
    menu.addItem(4,TRANS("Properties"),valid_&&channelCount()>0);
    if(valid_&&selected_<band_.instruments.size()&&canChooseHalionProgram&&
        canChooseHalionProgram(band_.instruments[selected_].pchannel))
        menu.addItem(5,juce::String::fromUTF8("HALion Programs…"));
    const auto perform = [safe = Reference(this)](int action) {
        if (!safe) return;
        if (action == 1 || action == 2) safe->showChannels();
        else if (action == 3) safe->deleteChannelRow(static_cast<int>(safe->selected_));
        else if (action == 4) safe->activateChannelRow(static_cast<int>(safe->selected_));
        else if (action == 5&&safe->assignHalion) safe->assignHalion();
    };
    if (!channelMenu_) channelMenu_ = std::make_unique<desktop::ClassicContextMenu>();
    channelMenu_->openOnScreen(directEditorView(), {static_cast<float>(screenPosition.x), static_cast<float>(screenPosition.y), 1, 1},
        menu, "Band channel menu", "PRODUCER_BAND_CHANNEL_MENU_SURFACE_FAILURE",
        {.standard = true, .minimumWidth = 200, .fontHeight = 13, .padding = 3},
        [safe = Reference(this)] { return safe != nullptr; }, perform);
}
bool BandEditor::snapshotContextMenu(const juce::File& file) const {
    return channelMenu_ && channelMenu_->snapshot(file);
}
bool BandEditor::snapshotPChannelChoices(const juce::File& file) const {
    return channels_ && channels_->active() && file.getParentDirectory().createDirectory()
        && channels_->snapshot(file.getFullPathName().toRawUTF8());
}
void BandEditor::showChannels(){
    if(!valid_||(channels_&&channels_->active()))return;
    const auto apply = [safe=Reference(this)](const auto& initial,const auto& selected){
            if(!safe||initial==selected)return;
            safe->commit("Add/Remove Band PChannels",[&](auto& band){
                if(bandChannels(dm::inspectBand(band))!=initial)throw std::runtime_error("PChannels changed while the dialog was open. Reopen it to edit the current list.");
                dm::setBandPChannels(band,selected);
            });
        };
    using Window = desktop::NativeAppKitWindow;
    channels_ = std::make_unique<desktop::PChannelListWindow>(bandChannels(band_), dm::bandChannelLimit);
    const auto screen = Window::viewBoundsOnScreen(directView_, bounds_);
    const seq::Point centre{screen.x + screen.width / 2, screen.y + screen.height / 2};
    if (!directView_ || !channels_->show(directView_, centre, Window::visibleScreenBoundsAt(centre), "Add/Remove PChannels", apply))
        channels_.reset();
}
bool BandEditor::hasNativeDesigner() const { return chrome_ && chrome_->attached(); }

void BandEditor::setDirectEditorView(void* view) {
    directView_ = view;
    placeNativeControls();
}

bool BandEditor::focusDirectEditor() {
    return list_->focusNativeRows() || chrome_->focusFirstButton();
}

bool BandEditor::scrollDirectEditor(seq::Point, float x, float y, bool shift) {
    const auto [dx, dy] = desktop::viewportWheelOffset(x, y, shift, false,
        !horizontalBounds_.empty(), !verticalBounds_.empty(), 16, 16);
    const auto oldX = offsetX_, oldY = offsetY_;
    if (dx || dy) setViewportOffset(offsetX_ + dx, offsetY_ + dy);
    return offsetX_ != oldX || offsetY_ != oldY;
}

void BandEditor::setViewportOffset(int x, int y) {
    offsetX_ = std::clamp(x, 0, std::max(0, static_cast<int>(contentBounds_.width - viewportBounds_.width)));
    offsetY_ = std::clamp(y, 0, std::max(0, static_cast<int>(contentBounds_.height - viewportBounds_.height)));
    placeNativeControls();
}

void BandEditor::placeNativeControls() {
    auto* host = desktop::NativeAppKitWindow::viewIsShowing(directView_) ? directView_ : nullptr;
    const seq::Rect clip{float(offsetX_), float(offsetY_), viewportBounds_.width, viewportBounds_.height};
    auto frame = contentBounds_;
    frame.x = -clip.x;
    frame.y = -clip.y;
    auto* content = viewport_.place(host, viewportBounds_, frame);
    list_->place(content, tableBounds_, clip);
    mixer_->place(content, mixerBounds_, clip);
    keyboard_->place(content, keyboardBounds_, clip);
    chrome_->place(content, clip);
    if (host && !verticalBounds_.empty())
        vertical_.attachRange(host, verticalBounds_, {contentBounds_.height, viewportBounds_.height, double(offsetY_), 16}, bounds_);
    else vertical_.detach();
    if (host && !horizontalBounds_.empty())
        horizontal_.attachRange(host, horizontalBounds_, {contentBounds_.width, viewportBounds_.width, double(offsetX_), 16}, bounds_);
    else horizontal_.detach();
}

void BandEditor::resizeEditor(int width, int height) {
    const auto stackedAt = [](int w) { return w < 570; };
    const auto wrapsAt = [](int w) { return w < 500; };
    const auto bandHeight = [&](int w) {
        return stackedAt(w) ? narrowTableHeight + 4 + mixerHeight : std::max(wideTableHeight, mixerTopInset + mixerHeight);
    };
    const auto totalHeight = [&](int w) { return bandTopInset + bandHeight(w) + 4 + (wrapsAt(w) ? 56 : 28) + 23 + 44 + 21 + 7; };
    constexpr int railWidth = 18;
    bounds_ = {0, 0, float(width), float(height)};
    const auto initialVertical = totalHeight(width) > height;
    const auto contentWidth = std::max(350, width - (initialVertical ? railWidth : 0));
    const bool stacked = stackedAt(contentWidth), wrap = wrapsAt(contentWidth);
    const auto authoredHeight = totalHeight(contentWidth);
    viewportBounds_ = bounds_;
    const bool canShowBars = width > railWidth && height > railWidth;
    const bool vertical = canShowBars && (authoredHeight > height || (contentWidth > width && authoredHeight > height - railWidth));
    const bool horizontal = canShowBars && contentWidth > width - (vertical ? railWidth : 0);
    verticalBounds_ = vertical ? viewportBounds_.removeFromRight(railWidth) : seq::Rect{};
    horizontalBounds_ = horizontal ? viewportBounds_.removeFromBottom(railWidth) : seq::Rect{};
    if (!verticalBounds_.empty()) verticalBounds_.height = viewportBounds_.height;
    contentBounds_ = {0, 0, static_cast<float>(contentWidth), std::max(static_cast<float>(authoredHeight), viewportBounds_.height)};

    seq::Rect area{7, bandTopInset, contentBounds_.width - 10, contentBounds_.height - bandTopInset};
    auto controls = area.removeFromTop(static_cast<float>(bandHeight(contentWidth)));
    if (stacked) {
        tableBounds_ = controls.removeFromTop(narrowTableHeight);
        mixerBounds_ = {controls.x, controls.y + 4, mixerWidth, mixerHeight};
    } else {
        const auto w = static_cast<int>(controls.width);
        const auto tableWidth = std::min(channelTableWidth, w - 2 - std::min(mixerWidth, w * 43 / 100));
        tableBounds_ = controls.removeFromLeft(static_cast<float>(tableWidth));
        tableBounds_.height = wideTableHeight;
        controls.removeFromLeft(2);
        mixerBounds_ = {controls.x, controls.y + mixerTopInset, std::min(float(mixerWidth), controls.width), mixerHeight};
    }
    const auto inset = [](seq::Rect frame, float x, float y) {
        return seq::Rect{frame.x + x, frame.y + y, std::max(0.0f, frame.width - 2 * x), std::max(0.0f, frame.height - 2 * y)};
    };
    area.removeFromTop(4);
    auto toolbar = area.removeFromTop(28);
    add_.bounds = inset(toolbar.removeFromLeft(162), 1, 2);
    properties_.bounds = inset(toolbar.removeFromLeft(88), 1, 2);
    if (wrap) toolbar = area.removeFromTop(28);
    if (isRootEditor()) insert_.bounds = inset(toolbar.removeFromLeft(125), 1, 2);
    assign_.bounds = inset(toolbar.removeFromLeft(96), 1, 2);
    const auto keysWidth = std::min(area.width, float(channelTableWidth + 4 + mixerWidth));
    auto keys = area.removeFromTop(23);
    keys.width = keysWidth;
    noKeys_.bounds = inset(keys.removeFromRight(72), 2, 1);
    allKeys_.bounds = inset(keys.removeFromRight(72), 2, 1);
    downloadKeysBounds_ = keys;
    keyboardBounds_ = area.removeFromTop(44);
    keyboardBounds_.width = keysWidth;
    noticeBounds_ = area.removeFromTop(21);
    setViewportOffset(offsetX_, offsetY_);
}
