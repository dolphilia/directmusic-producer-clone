#include "WaveEditor.h"
#include "../appearance/AppKitEditorPointer.h"
#include "../appearance/AppKitFilePanel.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/NativeIconAssets.h"
#include "NativePcmButtons.h"
#include "WaveformPaint.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace dm=producer::formats::directmusic;
namespace {
constexpr auto streamingTitle = "Wave Streaming";
constexpr auto streamingDescription = "Set how this Wave is loaded for playback.";

long long whole(const juce::String& text,long long low,long long high){const auto s=text.trim().toStdString();std::size_t n=0;long long v=0;try{v=std::stoll(s,&n);}catch(...){throw std::runtime_error("Enter a whole number");}if(n!=s.size()||v<low||v>high)throw std::runtime_error("Value outside allowed range");return v;}
template<class Label>
void setCaption(Label& label, const juce::String& text) {
    label.text = text;
}
}
class WaveEditor::Canvas final
{
    struct Point { float x, y; };
    struct Box {
        int x, y, width, height;
        bool contains(Point point) const {
            return point.x >= x && point.x < x + width && point.y >= y && point.y < y + height;
        }
    };
    enum class LoopEdge {start,end};
    struct LoopDrag {
        LoopEdge edge;
        float pointer,origin;
        double scale;
        std::size_t firstFrame;
        std::uint64_t revision;
        dm::Region preview;
    };
public:
    explicit Canvas(WaveEditor& editor) : owner(editor) {
    }

    Box area() const {
        const auto width = static_cast<int>(frame_.width), height = static_cast<int>(frame_.height);
        if (owner.toolsVisible_) {
            const auto dx = std::min(8, width / 2), dy = std::min(8, height / 2);
            return {dx, dy, width - 2 * dx, height - 2 * dy};
        }
        return {0, 0, static_cast<int>(std::min(static_cast<double>(width),
            std::ceil(owner.visibleFrames_ / owner.framesPerPoint_))), height};
    }
    double scale() const {
        return owner.toolsVisible_ ? static_cast<double>(owner.visibleFrames_) / std::max(1, area().width)
                                   : owner.framesPerPoint_;
    }
    void layout(Rect frame) { frame_ = frame; }
    Rect bounds() const { return frame_; }
    void present(void* host, Rect clip) {
        const auto visible = frame_.intersect(clip);
        if (!host || visible.empty()) {
            input_.detach();
            surface_.detach();
            return;
        }
        surface_.attach(host, frame_);
        const Rect localClip{visible.x - frame_.x, visible.y - frame_.y, visible.width, visible.height};
        surface_.setContentClip(localClip);
        input_.attach(host, frame_, localClip);
    }
    void* inputView() const { return input_.nativeView(); }
    bool focusInput() const { return input_.focus(); }
    bool nativeActive() const { return surface_.attached(); }
    bool snapshotNative(const juce::File& path) const {
        return path.getParentDirectory().createDirectory() && surface_.writePNG(path.getFullPathName().toRawUTF8());
    }
    void repaint() { surface_.invalidate(localBounds()); }
    void repaintPlayback(std::optional<std::size_t> previous,std::optional<std::size_t> now) {
        const auto bounds = area();
        if (!nativeActive() || bounds.width <= 0 || bounds.height <= 0 || !owner.visibleFrames_) return;
        for (const auto frame : {previous, now}) {
            if (frame && *frame >= owner.firstFrame_ && *frame <= owner.firstFrame_ + owner.visibleFrames_)
                surface_.invalidate({static_cast<float>(loopMarkerX(*frame, bounds)), static_cast<float>(bounds.y),
                    1, static_cast<float>(bounds.height)});
        }
    }
    void beginDrag(Point position) {
        if(const auto edge=loopEdgeAt(position)){
            const auto bounds=area();
            auto origin=static_cast<float>(bounds.x);
            if(owner.toolsVisible_){
                const auto frame=*edge==LoopEdge::start?owner.sample_.loopStart:
                    std::size_t(owner.sample_.loopStart)+owner.sample_.loopLength;
                origin+=position.x-loopMarkerX(frame,bounds);
            }
            loopDrag_=LoopDrag{*edge,position.x,origin,scale(),
                owner.firstFrame_,owner.document->revision(),owner.sample_};
            return;
        }
        drag_=frame(juce::roundToInt(position.x));
        owner.setPcmSelection(*drag_,*drag_,*drag_);
    }
    void continueDrag(float pointer) {
        if(loopDrag_)previewLoop(pointer);
        else if(drag_&&owner.info_.frames)select(juce::roundToInt(pointer));
    }
    void finishDrag(Point position,bool moved) {
        if(loopDrag_){
            if(moved)previewLoop(position.x);
            if(!loopDrag_)return;
            const auto gesture=*loopDrag_;
            loopDrag_.reset();
            if(gesture.preview.loopStart!=owner.sample_.loopStart||gesture.preview.loopLength!=owner.sample_.loopLength){
                const dm::WaveLoopRange old{owner.sample_.loopStart,
                    owner.sample_.loopStart+(owner.sample_.loopLength-1)};
                owner.changeLoop("Modify Loop",[&](auto& root){
                    dm::setPcmWaveLoop(root,gesture.preview.loopStart,
                        std::size_t(gesture.preview.loopStart)+gesture.preview.loopLength);
                },old);
            }
            showLoopPreview(owner.sample_);
            return;
        }
        if(!drag_)return;
        if(!owner.valid_||!owner.info_.frames){drag_.reset();return;}
        const auto x=juce::roundToInt(position.x);
        if(moved){
            if(owner.selectionLengthLocked_){
                const auto cursor=frame(x);
                owner.setPcmSelection(cursor,cursor,cursor,true);
            }else{
                select(x);
                const auto snap=[&](std::size_t frame){
                    if(!owner.snapToZero_)return frame;
                    return std::min(owner.info_.frames-1,dm::snapWaveSelectionFrame(owner.document->root(),frame));
                };
                const auto begin=snap(owner.begin_),last=snap(owner.end_-1);
                const auto anchor=*drag_==owner.begin_?begin:last;
                owner.setPcmSelection(std::min(begin,last),std::max(begin,last)+1,anchor);
            }
        }else if(owner.snapToZero_&&!owner.toolsVisible_){
            const auto cursor=std::min(owner.info_.frames-1,dm::snapWaveSelectionFrame(owner.document->root(),*drag_));
            owner.setPcmSelection(cursor,cursor,cursor,true);
        }
        drag_.reset();
    }
private:
    bool cancelLoopDrag() {
        if(!loopDrag_)return false;
        loopDrag_.reset();
        showLoopPreview(owner.sample_);
        return true;
    }
    WaveEditor& owner;std::optional<std::size_t> drag_;
    std::optional<LoopDrag> loopDrag_;
    Rect frame_;
    Rect localBounds() const { return {0, 0, frame_.width, frame_.height}; }
    desktop::sequence::View surface_{[this](auto& painter) { paintNative(painter); },
        {"Waveform rendering unavailable", {}, false, "PRODUCER_WAVEFORM_SURFACE_FAILURE", "Wave waveform"}};
    desktop::AppKitEditorPointer input_{"Wave PCM frame selection", "", {
        .press = [this](auto event) {
            const Point point{event.local.x, event.local.y};
            if (!owner.valid_ || !owner.info_.frames || !area().contains(point)) return false;
            if (!event.contextMenu) beginDrag(point);
            return true;
        },
        .drag = [this](auto event) { if (!event.contextMenu) continueDrag(event.local.x); },
        .release = [this](auto event) {
            if (!event.contextMenu) finishDrag({event.local.x, event.local.y}, event.dragged);
            else if (!event.dragged) owner.showLoopTools(frame_, event.screen);
        },
        .cancel = [this] { if (!cancelLoopDrag()) drag_.reset(); },
        .scroll = {},
        .shiftKey = [this](unsigned code) {
            if (code != 109) return false;
            owner.showLoopTools(frame_);
            return true;
        },
        .cursorAsset = [this](auto point) -> std::optional<desktop::AppKitEditorPointer::CursorAsset> {
            const auto edge = loopDrag_ ? std::optional(loopDrag_->edge) : loopEdgeAt({point.x, point.y});
            if (!edge) return {};
            return desktop::AppKitEditorPointer::CursorAsset{
                *edge == LoopEdge::start ? "wave-loop-start" : "wave-loop-end", 20, 20, 10, 10};
        }
    }, true};

    void paintNative(desktop::sequence::Painter& painter) const {
        const auto& loop = loopDrag_ && loopDrag_->revision == owner.document->revision() ? loopDrag_->preview : owner.sample_;
        const auto pcmPage = !owner.samplePage();
        const auto showInsertion = pcmPage || (!owner.showSelection_ && (owner.insertion_ != 0 || owner.showCursorStatus_));
        const auto box = area();
        desktop::sequence::paintWaveform(painter,{
            localBounds(), {static_cast<float>(box.x), static_cast<float>(box.y),
                static_cast<float>(box.width), static_cast<float>(box.height)},
            scale(),owner.firstFrame_,owner.visibleFrames_,
            owner.pcm_.left,owner.pcm_.right,owner.toolsVisible_,
            owner.showSelection_ ? std::optional(std::pair(owner.begin_,owner.end_)) : std::nullopt,
            loop.loopLength ? std::optional(std::pair<std::size_t,std::size_t>(
                loop.loopStart,static_cast<std::size_t>(loop.loopStart)+loop.loopLength)) : std::nullopt,
            showInsertion ? std::optional(owner.insertion_) : std::nullopt,owner.playbackFrame_,
            pcmPage ? 0xff404040u : 0xffff0000u
        });
    }
    int loopMarkerX(std::size_t frame,Box bounds) const {
        return std::min(bounds.x+bounds.width-1,bounds.x+static_cast<int>((frame-owner.firstFrame_)/scale()));
    }
    std::optional<LoopEdge> loopEdgeAt(Point position) const {
        const auto bounds=area();
        if(!owner.sample_.loopLength||!owner.visibleFrames_||!bounds.contains(position))return {};
        const auto first=owner.firstFrame_;
        const auto distance=[&](std::size_t frame){
            if(frame<first||frame>first+owner.visibleFrames_)return std::numeric_limits<float>::infinity();
            return std::abs(loopMarkerX(frame,bounds)-position.x);
        };
        const auto start=distance(owner.sample_.loopStart);
        const auto end=distance(std::size_t(owner.sample_.loopStart)+owner.sample_.loopLength);
        if(std::min(start,end)>4)return {};
        return start<=end?LoopEdge::start:LoopEdge::end;
    }
    void showLoopPreview(const dm::Region& range){
        repaint();
        if(owner.loopPreviewChanged)owner.loopPreviewChanged(range);
    }
    void previewLoop(float pointer){
        auto& gesture=*loopDrag_;
        if(gesture.revision!=owner.document->revision()||!owner.valid_){
            loopDrag_.reset();
            showLoopPreview(owner.sample_);
            return;
        }
        const auto base=owner.sample_;
        const auto start=std::int64_t(base.loopStart);
        const auto end=start+base.loopLength-1;
        const auto last=static_cast<std::int64_t>(std::min<std::size_t>(owner.info_.frames,UINT32_MAX))-1;
        const bool movingStart=gesture.edge==LoopEdge::start,locked=owner.loopLengthLocked_;
        const auto anchor=movingStart?start:end;
        const auto low=movingStart?0:locked?end-start:start;
        const auto high=movingStart?(locked?last-(end-start):end):last;
        auto target=anchor;
        if(pointer!=gesture.pointer){
            const auto boundary=std::llround((pointer-gesture.origin)*gesture.scale)
                +static_cast<std::int64_t>(gesture.firstFrame);
            target=std::clamp(movingStart?boundary:boundary-1,low,high);
        }
        // Wave Tools retains its PCM snapping. Original loop handles track the pointer.
        if(owner.toolsVisible_&&target!=anchor)
            target=std::clamp<std::int64_t>(owner.snapFrame(static_cast<std::size_t>(target)),low,high);
        const auto first=movingStart?target:locked?start+target-end:start;
        const auto stop=movingStart?(locked?end+target-start:end):target;
        if(first==gesture.preview.loopStart&&stop-first+1==gesture.preview.loopLength)return;
        gesture.preview.loopStart=static_cast<std::uint32_t>(first);
        gesture.preview.loopLength=static_cast<std::uint32_t>(stop-first+1);
        showLoopPreview(gesture.preview);
    }
    std::size_t frame(int x) const{
        const auto a=area();
        const auto pixels=std::clamp(x-a.x,0,a.width);
        return owner.firstFrame_+std::min(owner.visibleFrames_-1,static_cast<std::size_t>(pixels*scale()));
    }
    void select(int x){const auto at=frame(x),anchor=std::min(*drag_,owner.info_.frames-1);owner.setPcmSelection(std::min(anchor,at),std::max(anchor,at)+1,anchor);}
};

#include "WaveNativeControls.inc"

WaveEditor::WaveEditor(std::shared_ptr<producer::project::Document> source,bool snapToZero)
    : DocumentEditor(std::move(source)), snapToZero_(snapToZero), canvas_(std::make_unique<Canvas>(*this)) {
    fit_.setTitle("Fit waveform");
    loopTools_.onClick = [this] { showLoopTools(loopTools_.bounds); };
    tools_.onClick = [this] { showTools(false); };
    zoomIn_.onClick = [this] { zoom(true); };
    zoomOut_.onClick = [this] { zoom(false); };
    fit_.onClick = [this] { setViewport(0, info_.frames); };
    setLoop_.onClick = [this] { editLoopFromSelection(false); };
    streaming_.onClick = [this] { editStreaming(); };
    for (std::size_t index = 0; index < fields_.size(); ++index) {
        const auto submit = [this, index] {
            if (samplePage()) applySample();
            else if (index == 2) scale();
            else {
                fields_[index]->resignFocus();
                canvas_->focusInput();
            }
        };
        const auto cancel = [this] { configure(); };
        const auto change = [this, index] {
            if (configuring_ || samplePage()) return;
            try {
                if (index == 3) {
                    insertion_ = pcmInsertion();
                    canvas_->repaint();
                } else if (index < 2) selection();
            } catch (...) {}
        };
        fields_[index] = std::make_unique<Field>(submit, cancel, change, [this] {
            if (commands_) commands_->commandStatusChanged();
        });
    }
    controls_ = std::make_unique<Controls>(*this);
    tone_.onClick=[this]{change("Generate Wave Tone",[&](auto& root){for(const auto* id:{"PEAK","levl"})if(root.find(id))throw std::runtime_error("Tone generation cannot rebuild peak metadata");auto& data=root.find("data")->data;for(std::size_t i=0;i<info_.frames;++i){const auto v=.5*std::sin(i*440*2*std::numbers::pi/info_.sampleRate);for(unsigned ch=0;ch<info_.channels;++ch){const auto at=i*info_.blockAlign+ch*(info_.bits/8);if(info_.bits==8)data[at]=static_cast<std::uint8_t>(std::lround(v*128)+128);else producer::formats::put16(data,at,static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(v*32768))));}}});};
    apply_.onClick=[this]{applySample();};trim_.onClick=[this]{trim();};scale_.onClick=[this]{scale();};
    play_.onClick=[this]{try{if(!samplePage())selection();if(audition)audition(desktop::auditionWave(document->root(),begin_,end_,samplePage()&&begin_==0&&end_==info_.frames));}catch(const std::exception& e){if(failure)failure(e.what());}};
    stop_.onClick=[this]{if(stopAudition)stopAudition();};insert_.onClick=[this]{try{if(!samplePage())selection();if(insertInPrimary)insertInPrimary(begin_,end_);}catch(const std::exception& e){if(failure)failure(e.what());}};export_.onClick=[this]{exportPcm();};
    resizeEditor(760, 500);
    refreshDocument();
}
WaveEditor::~WaveEditor() {
    commands_ = nullptr;
    setDirectEditorView(nullptr);
    controls_.reset();
}

void WaveEditor::setDirectEditorView(void* view) {
    if (!view && directView_ && loopMenu_) loopMenu_->close();
    directView_ = view;
    controls_->present();
}

bool WaveEditor::focusDirectEditor() {
    return canvas_->focusInput() || controls_->focusPage();
}

juce::String WaveEditor::fieldText(std::size_t index) const {
    return fields_[index]->text();
}

void WaveEditor::setFieldText(std::size_t index, const juce::String& text) {
    fields_[index]->setText(text);
}

void WaveEditor::refreshDocument(){
    const bool wasValid=valid_;
    const auto previousFrames=info_.frames;
    try{
        info_=dm::inspectPcm(document->root());
        pcm_=dm::decodePcmAudio(document->root());
        sample_=dm::waveParameters(document->root());
        valid_=true;
        if(!wasValid||previousFrames!=info_.frames){
            begin_=0;end_=info_.frames;insertion_=std::min(insertion_,info_.frames);
            showSelection_=false;
            showCursorStatus_=false;
        }
    } catch (const std::exception& error) {
        valid_ = false;
        info_ = {};
        pcm_ = {};
        sample_ = {};
        setCaption(notice_, error.what());
    }
    if(!wasValid||(toolsVisible_&&visibleFrames_==previousFrames))setViewport(0,info_.frames);
    else setViewport(firstFrame_,visibleFrames_);
    configure();
}
void WaveEditor::configure() {
    configuring_ = true;
    used_ = 0;
    const auto add = [&](const char* label, const juce::String& value) {
        const auto index = static_cast<std::size_t>(used_++);
        setCaption(labels_[index], label);
        fields_[index]->setFieldTitle(label);
        setFieldText(index, value);
    };
    const bool sample = samplePage();
    if (valid_) {
        if (sample) {
            add("Name", document->name());
            add("Root key", juce::String(sample_.unityNote));
            add("Fine tune (cents)", juce::String(sample_.fineTune));
            add("Loop start (frames)", juce::String(sample_.loopStart));
            add("Loop length (frames)", juce::String(sample_.loopLength));
        } else {
            add("Selection start (frame)", juce::String(static_cast<juce::int64>(begin_)));
            add("Selection end (exclusive)", juce::String(static_cast<juce::int64>(end_)));
            add("PCM volume (%)", "100");
            add("Insert at (frame)", juce::String(static_cast<juce::int64>(insertion_)));
        }
        setCaption(notice_, juce::String(info_.channels) + " channels  " + juce::String(info_.sampleRate) + " Hz  "
            + juce::String(info_.bits) + " bit  " + juce::String(static_cast<juce::int64>(info_.frames))
            + " frames. Drag to select; sample loops and Segment loops are separate.");
    }
    for (std::size_t index = 0; index < fields_.size(); ++index) {
        const bool visible = toolsVisible_ && index < static_cast<std::size_t>(used_);
        labels_[index].setVisible(visible);
    }
    for (auto* control : {&tone_, &play_, &stop_, &insert_, &export_, &loopTools_, &fit_})
        control->setVisible(toolsVisible_);
    notice_.setVisible(toolsVisible_);
    visibleRange_.setVisible(toolsVisible_);
    tools_.setVisible(toolsVisible_);
    apply_.setVisible(toolsVisible_ && sample);
    setLoop_.setVisible(toolsVisible_ && sample);
    streaming_.setVisible(toolsVisible_ && sample);
    trim_.setVisible(toolsVisible_ && !sample);
    scale_.setVisible(toolsVisible_ && !sample);
    for (auto* button : {&tone_, &trim_, &scale_, &play_, &insert_, &export_}) button->setEnabled(canAudition());
    setLoop_.setEnabled(valid_ && begin_ < end_);
    loopTools_.setEnabled(valid_);
    apply_.setEnabled(valid_);
    streaming_.setEnabled(valid_);
    configuring_ = false;
    canvas_->repaint();
    layout();
}

void WaveEditor::showTools(bool visible) {
    toolsVisible_ = visible;
    if (!visible) page_ = 1;
    configure();
    if (visible) setViewport(0, info_.frames);
    if (visible && controls_->focusPage()) return;
    canvas_->focusInput();
}

void WaveEditor::selectPage(int page) {
    if (page == page_) return;
    page_ = page;
    configure();
}
void WaveEditor::editSample(const dm::Region& sample,std::optional<std::uint32_t> options){
    change("Wave Sample / Loop",[&](auto& root){dm::setPcmWaveSample(root,sample,options);});
}
void WaveEditor::setPlaybackFrame(std::optional<std::size_t> frame){
    if(playbackFrame_==frame)return;
    const auto previous=std::exchange(playbackFrame_,frame);
    canvas_->repaintPlayback(previous,frame);
}
juce::String WaveEditor::zoomStatus() const {
    if(!canAudition()||toolsVisible_)return {};
    return framesPerPoint_>=1?"Zoom 1:"+juce::String(static_cast<int>(framesPerPoint_)):
        "Zoom "+juce::String(static_cast<int>(1/framesPerPoint_))+":1";
}
juce::String WaveEditor::formatStatus() const {
    if(!canAudition())return {};
    if(showsSelectionStatus()){
        const auto asText=[](std::size_t frame){return juce::String(static_cast<juce::int64>(frame));};
        const auto time=[this,&asText](std::size_t frame){
            const auto rate=info_.sampleRate;
            const auto milliseconds=rate>=1000?frame/(rate/1000):(frame%rate)*1000/rate;
            return asText(frame/rate).paddedLeft('0',2)+"."+asText(milliseconds%1000).paddedLeft('0',3);
        };
        const auto range=selectionRange();
        return "Samples "+asText(range.start)+" (Time "+time(range.start)+") thru "+asText(range.end)+" (Time "+time(range.end)+") selected.";
    }
    return juce::String(info_.sampleRate)+" Hz "+juce::String(info_.bits)+" bit "+
        (info_.channels==1?"Mono, ":"Stereo, ")+juce::String(static_cast<juce::int64>(info_.frames))+" samples";
}
WaveEditor::Selection WaveEditor::selectionRange() const noexcept {
    if(hasSelection())return {begin_,end_-1,end_-begin_};
    const auto cursor=info_.frames?std::min(insertion_,info_.frames-1):0;
    return {cursor,cursor,info_.frames?std::size_t(1):std::size_t(0)};
}
void WaveEditor::editSelection(std::size_t start,std::size_t end){
    if(start<=end&&end<info_.frames)setPcmSelection(start,end+1,start);
}
std::pair<std::size_t,std::size_t> WaveEditor::pcmSelection() const {
    const auto frames=static_cast<long long>(info_.frames);
    return {static_cast<std::size_t>(whole(fieldText(0),0,frames)),static_cast<std::size_t>(whole(fieldText(1),0,frames))};
}
std::pair<std::size_t,std::size_t> WaveEditor::loopSelection() const {
    return !samplePage()?pcmSelection():std::pair{begin_,end_};
}
std::size_t WaveEditor::snapFrame(std::size_t frame) const {
    if(!snapToZero_||frame==0||frame==info_.frames)return frame;
    return dm::nearestPcmZeroFrame(document->root(),frame);
}
std::pair<std::size_t,std::size_t> WaveEditor::snapSelection(std::pair<std::size_t,std::size_t> range) const {
    const auto start=snapFrame(range.first);
    return {start,range.first==range.second?start:snapFrame(range.second)};
}
std::size_t WaveEditor::pcmInsertion() const{return static_cast<std::size_t>(whole(fieldText(3),0,static_cast<long long>(info_.frames)));}
void WaveEditor::setPcmSelection(std::size_t begin,std::size_t end,std::size_t insertion,bool showCursorStatus){
    begin_=begin;end_=end;insertion_=insertion;
    showSelection_=begin<end;
    showCursorStatus_=showCursorStatus;
    [[maybe_unused]] const auto wasLoopEnabled=setLoop_.isEnabled();
    setLoop_.setEnabled(valid_&&begin_<end_);
    if(!samplePage()){
        setFieldText(0,juce::String(static_cast<juce::int64>(begin_)));
        setFieldText(1,juce::String(static_cast<juce::int64>(end_)));
        setFieldText(3,juce::String(static_cast<juce::int64>(insertion_)));
    }
    canvas_->repaint();
    if (wasLoopEnabled != setLoop_.isEnabled()) controls_->present();
    if(selectionChanged)selectionChanged();
}
void WaveEditor::selection(){
    const auto [begin,end]=pcmSelection();
    if(begin>end)throw std::runtime_error("Selection end precedes its start");
    if(begin!=begin_||end!=end_){
        showSelection_=true;
        showCursorStatus_=false;
    }
    begin_=begin;end_=end;canvas_->repaint();
    if(selectionChanged)selectionChanged();
}
void WaveEditor::setViewport(std::size_t first,std::size_t count){
    visibleFrames_=info_.frames?std::clamp(count,std::size_t(1),info_.frames):0;
    const auto limit=viewportLimit();
    firstFrame_=std::min(first,limit);
    if(info_.frames)visibleFrames_=std::min(visibleFrames_,info_.frames-firstFrame_);
    const auto capacity=toolsVisible_?visibleFrames_:viewportCapacity();
    const auto length = static_cast<double>(std::max<std::size_t>(1, capacity + limit));
    const auto lineStep = static_cast<double>(std::max(std::size_t(1), visibleFrames_ / 10));
    const bool scrollable = limit != 0;
    zoomIn_.setEnabled(canZoom(true));
    zoomOut_.setEnabled(canZoom(false));
    fit_.setEnabled(scrollable);
    setCaption(visibleRange_, "Frames " + juce::String(static_cast<juce::int64>(firstFrame_)) + "–"
        + juce::String(static_cast<juce::int64>(firstFrame_ + visibleFrames_)));
    const auto extent = scrollable ? static_cast<double>(capacity) : length;
    controls_->setRange({length, extent, static_cast<double>(firstFrame_), lineStep});
    controls_->present();
    canvas_->repaint();
}
std::size_t WaveEditor::viewportCapacity() const {
    const auto width = static_cast<int>(canvas_->bounds().width);
    return static_cast<std::size_t>(std::ceil(std::max(1, width) * framesPerPoint_));
}
std::size_t WaveEditor::viewportLimit() const {
    if(toolsVisible_)return info_.frames-visibleFrames_;
    const auto framesPerScreenPoint=framesPerPoint_;
    // The Wave scroll range includes 100 points after the last sample.
    const auto contentPoints=std::floor(info_.frames/framesPerScreenPoint);
    const auto width = scrollBounds_.width;
    const auto excess=std::max(0.0,contentPoints+100-width);
    return info_.frames?static_cast<std::size_t>(std::min(excess*framesPerScreenPoint,
        static_cast<double>(info_.frames-1))):0;
}
void WaveEditor::recenterAfterLoopSearchUndo(){
    if(toolsVisible_||!hasSelection())return;
    const auto centre=begin_+(end_-begin_-1)/2;
    const auto capacity=viewportCapacity();
    setViewport(centre>capacity/2?centre-capacity/2:0,capacity);
}
bool WaveEditor::canZoom(bool in) const noexcept {
    if(!canAudition())return false;
    if(toolsVisible_)return in?visibleFrames_>1:visibleFrames_<info_.frames;
    return in?framesPerPoint_>0.125:framesPerPoint_<65536.0;
}
void WaveEditor::zoom(bool in){
    if(!visibleFrames_||!canZoom(in))return;
    const auto oldEnd=firstFrame_+visibleFrames_;
    const auto anchor=insertion_>=firstFrame_&&insertion_<oldEnd?insertion_:firstFrame_+visibleFrames_/2;
    if(!toolsVisible_)framesPerPoint_*=in?0.5:2.0;
    const auto count=toolsVisible_?(in?(visibleFrames_+1)/2:std::min(info_.frames,visibleFrames_*2)):viewportCapacity();
    const auto offset=(anchor-firstFrame_)*count/visibleFrames_;
    setViewport(anchor>offset?anchor-offset:0,count);
}
void WaveEditor::scrollTo(double start) {
    setViewport(static_cast<std::size_t>(std::llround(std::max(0.0,start))),toolsVisible_?visibleFrames_:viewportCapacity());
}
void WaveEditor::editLoopFromSelection(bool clear){
    changeLoop(clear?"Clear Sample Loop":"Set Loop From Selection",[&](auto& root){
        if(clear){dm::setPcmWaveLoop(root,0,0);return;}
        const auto [begin,end]=toolsVisible_?snapSelection(loopSelection()):loopSelection();
        if(begin>=end||end>info_.frames||end>UINT32_MAX)throw std::runtime_error("Select a nonempty range inside the Wave");
        auto loop=dm::waveParameters(root);
        loop.loopType=0;
        loop.loopStart=static_cast<std::uint32_t>(begin);
        loop.loopLength=static_cast<std::uint32_t>(end-begin);
        dm::setPcmWaveSample(root,loop);
    });
}
void WaveEditor::findBestLoopEnd(){
    changeLoop("Find Best Loop End",[&](auto& root){
        const auto best=[&]{
            if(toolsVisible_){
                const auto [begin,end]=loopSelection();
                return dm::bestPcmLoopEnd(root,begin,end);
            }
            const auto range=selectionRange();
            return dm::bestWaveLoopEnd(root,range.start,range.end);
        }();
        dm::setPcmWaveLoop(root,sample_.loopStart,best);
    });
}
void WaveEditor::cloneLoop(){
    try{
        if(!document->cloneWaveLoop(validateEdit))return;
        if(sourceEdited)sourceEdited(std::nullopt);
        refreshDocument();if(changed)changed();
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
void WaveEditor::showLoopTools(Rect anchor, std::optional<desktop::sequence::Point> screenPosition) {
    if(!valid_)return;
    bool hasRange=false,hasCandidate=false;
    try{
        const auto [begin,end]=loopSelection();
        hasRange=begin<end&&(toolsVisible_||hasSelection());
        hasCandidate=sample_.loopLength&&(!toolsVisible_||(hasRange&&end>sample_.loopStart));
    }catch(const std::exception&){}
    desktop::MenuModel menu;
    menu.addItem(1,TRANS("Snap To Zero"),true,snapToZero_);
    menu.addSeparator();
    if(commands_)desktop::addMenuCommand(menu,*commands_,editSelectAll);
    menu.addItem(2,TRANS("Set Loop From Selection"),hasRange);
    menu.addItem(3,TRANS("Find Best Loop End From Selection"),hasCandidate);
    menu.addSeparator();
    if(commands_){desktop::addMenuCommand(menu,*commands_,editCut);desktop::addMenuCommand(menu,*commands_,editCopy);}
    menu.addItem(4,TRANS("Clone Loop"),sample_.loopLength!=0);
    if(commands_){desktop::addMenuCommand(menu,*commands_,editPaste);desktop::addMenuCommand(menu,*commands_,editDelete);}
    menu.addItem(5,TRANS("Clear Sample Loop"),sample_.loopLength!=0);
    menu.addSeparator();
    desktop::MenuModel::Item properties(TRANS("Properties"));
    properties.itemID=7;
    properties.isEnabled=bool(showProperties);
    properties.shortcutKeyDescription="F11";
    menu.addItem(std::move(properties));
    menu.addItem(6,toolsVisible_?"Hide Wave Tools":"Wave Tools...");
    const auto perform = [safe = Reference(this)](int action) {
        if (!safe) return;
        switch (action) {
            case 1:
                safe->snapToZero_ = !safe->snapToZero_;
                if (safe->snapToZeroChanged) safe->snapToZeroChanged(safe->snapToZero_);
                break;
            case 2: safe->editLoopFromSelection(false); break;
            case 3: safe->findBestLoopEnd(); break;
            case 4: safe->cloneLoop(); break;
            case 5: safe->editLoopFromSelection(true); break;
            case 6: safe->showTools(!safe->toolsVisible_); break;
            case 7: if (safe->showProperties) safe->showProperties(); break;
            default: break;
        }
    };
    if (!loopMenu_) loopMenu_ = std::make_unique<desktop::ClassicContextMenu>();
    const desktop::ClassicContextMenu::Style style{.standard = true, .minimumWidth = 313, .fontHeight = 13, .padding = 3};
    if (directView_) {
        if (screenPosition) {
            const auto local = desktop::NativeAppKitWindow::viewPointFromScreen(directView_, *screenPosition);
            anchor = {local.x, local.y, 1, 1};
        }
        loopMenu_->openNative(directView_, anchor, menu, "Wave Tools menu", "PRODUCER_WAVE_TOOLS_POPUP_SURFACE_FAILURE",
            style, [safe=Reference(this)] {
                return safe && desktop::NativeAppKitWindow::viewIsShowing(safe->directView_);
            }, perform);
    }
}
bool WaveEditor::snapshotContextMenu(const juce::File& file) const {
    return loopMenu_ && loopMenu_->snapshot(file);
}
bool WaveEditor::changeLoop(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit,
                        std::optional<dm::WaveLoopRange> loopBeforeDrag){
    using HistoryOnSave=producer::project::Document::HistoryOnSave;
    return change(label,edit,loopBeforeDrag,toolsVisible_?HistoryOnSave::retain:HistoryOnSave::reset);
}
bool WaveEditor::change(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit,
                        std::optional<dm::WaveLoopRange> loopBeforeDrag,
                        producer::project::Document::HistoryOnSave historyOnSave){
    try{
        if(!document->apply(label,[&](auto& root){edit(root);if(validateEdit)validateEdit(root);},historyOnSave))return false;
        if(sourceEdited)sourceEdited(loopBeforeDrag);
        refreshDocument();if(changed)changed();return true;
    }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());return false;}
}
void WaveEditor::setStreaming(const dm::WaveStreaming& settings){
    change("Wave Streaming",[&](auto& root){dm::setWaveStreaming(root,settings);});
}
void WaveEditor::editStreaming(){
    try{
        const auto settings=dm::waveStreaming(document->root());
        const auto playbackId = settings.enabled ? 2 : 1;
        const auto prerollId = settings.noPreroll ? 2 : 1;
        using Content = desktop::TextChoiceContent;
        Content::Form form{350, 284, {108, 242, 57, 28}, {181, 242, 61, 28},
            streamingTitle, streamingDescription, "Apply", "Cancel",
            "Wave Streaming display unavailable", "PRODUCER_WAVE_STREAMING_SURFACE_FAILURE", streamingTitle, false, true};
        std::vector<Content::Field> fields{
            {{35, 104, 280, 22}, "Playback", Content::Choices{{{1, "Static", 12, true}, {2, "Streaming", 12, true}}, playbackId}},
            {{35, 154, 280, 22}, "Read-ahead (100 ns)", std::to_string(settings.readAhead)},
            {{35, 204, 280, 22}, "Preroll", Content::Choices{
                {{1, "Preload audio", 12, true}, {2, "Load on demand", 12, true}}, prerollId}}};
        streamingSheet_.show(directView_, streamingTitle, true,
            [safe=Reference(this), revision=document->revision()](std::optional<Content::Value> value) {
                if (!safe) return;
                if (!safe->controls_->focusStreamingButton()) safe->focusDirectEditor();
                if (!value || safe->document->revision() != revision) return;
                safe->confirmStreaming(juce::String(std::get<std::string>((*value)[1])),
                    std::get<int>((*value)[0]) == 2, std::get<int>((*value)[2]) == 2);
            }, std::move(form), std::move(fields));
    }catch(const std::exception& e){if(failure)failure(e.what());}
}

void WaveEditor::confirmStreaming(const juce::String& readAhead, bool streaming, bool loadOnDemand) {
    try {
        setStreaming({whole(readAhead, 0, INT64_MAX), streaming, loadOnDemand});
    } catch (const std::exception& error) {
        if (failure) failure(error.what());
    }
}

bool WaveEditor::snapshotStreamingForm(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && streamingSheet_.snapshot(file.getFullPathName().toRawUTF8());
}

bool WaveEditor::snapshotStreamingChoices(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && streamingSheet_.snapshotChoices(file.getFullPathName().toRawUTF8());
}

void WaveEditor::bindPcmCommands(desktop::ApplicationCommands& manager){
    commands_=&manager;
    controls_->bindPcmCommands(manager);
}
bool WaveEditor::canPcmCommand(int id,const EditorClipboard& clipboard) const {
    if(!valid_||(toolsVisible_&&samplePage()))return false;
    if(id==editSelectAll)return info_.frames>0;
    try{
        if(id==editPaste){
            const auto* clip=std::get_if<CopiedPcm>(&clipboard);
            if(toolsVisible_)(void)pcmInsertion();
            return clip&&dm::matchingPcmFormats(info_,dm::inspectPcm(clip->wave));
        }
        if(id==editCut||id==editCopy||id==editDelete){const auto [begin,end]=loopSelection();return begin<end&&(toolsVisible_||hasSelection());}
    }catch(const std::exception&){}
    return false;
}
void WaveEditor::performPcmCommand(int id,EditorClipboard& clipboard){
    if(!canPcmCommand(id,clipboard))return;
    if(id==editSelectAll){setPcmSelection(0,info_.frames,0);return;}
    if(id==editPaste){
        const auto& clip=std::get<CopiedPcm>(clipboard).wave;
        const auto at=snapFrame(toolsVisible_?pcmInsertion():insertion_),frames=dm::inspectPcm(clip).frames;
        if(change("Paste Wave PCM",[&](auto& root){dm::insertPcmFrames(root,at,clip);}))
            setPcmSelection(at,at+frames,at);
        return;
    }
    const auto [begin,end]=toolsVisible_?snapSelection(pcmSelection()):loopSelection();
    if(begin==end)throw std::runtime_error("The selection snaps to a single frame position. Select a wider range or turn off Snap to Zero.");
    if(id==editCopy){clipboard=CopiedPcm{dm::copyPcmFrames(document->root(),begin,end)};return;}
    std::optional<CopiedPcm> cut;
    if(id==editCut)cut=CopiedPcm{dm::copyPcmFrames(document->root(),begin,end)};
    if(change(id==editCut?"Cut Wave PCM":"Delete Wave PCM",[&](auto& root){dm::erasePcmFrames(root,begin,end);})){
        if(cut)clipboard=std::move(*cut);
        setPcmSelection(begin,begin,begin);
    }
}
void WaveEditor::applySample(){change("Wave Sample / Loop",[&](auto& root){auto r=dm::waveParameters(root);r.unityNote=static_cast<std::uint16_t>(whole(fieldText(1),0,127));r.fineTune=static_cast<std::int16_t>(whole(fieldText(2),-12000,12000));r.loopStart=static_cast<std::uint32_t>(whole(fieldText(3),0,UINT32_MAX));r.loopLength=static_cast<std::uint32_t>(whole(fieldText(4),0,UINT32_MAX));dm::setPcmWaveSample(root,r);const auto name=fieldText(0).trim().toStdString();if(name.empty())throw std::runtime_error("Name must not be empty");dm::setDocumentName(root,name);});}
void WaveEditor::trim(){change("Trim Wave PCM",[&](auto& root){selection();dm::trimPcmWave(root,begin_,end_);});}
void WaveEditor::scale(){change("Scale Wave PCM",[&](auto& root){dm::scalePcmWave(root,static_cast<unsigned>(whole(fieldText(2),0,400)));});}
void WaveEditor::exportPcm() {
    try {
        if (!samplePage()) selection();
        auto output = dm::copyPcmFrames(document->root(), begin_, end_).encode();
        const auto folder = document->path().empty()
            ? juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
            : juce::File(document->path().string()).getParentDirectory();
        const auto initial = folder.getChildFile(document->name() + ".wav");
        const auto safe = Reference(this);
        auto write = [safe, output = std::move(output)](const juce::File& selected) {
            if (!safe || selected == juce::File{}) return;
            try {
                producer::formats::writeFileAtomic(selected.withFileExtension(".wav").getFullPathName().toStdString(),
                                                   output);
            } catch (const std::exception& error) {
                if (safe->failure) safe->failure(error.what());
            }
        };
        if (chooser_) return;
        const desktop::AppKitFilePanel::Options options{
            "Export selected PCM frames", initial.getFullPathName().toStdString(), {"wav"},
            TRANS("Choose a file with an allowed extension.").toStdString()
        };
        chooser_ = std::make_unique<desktop::AppKitFilePanel>(desktop::AppKitFilePanel::Mode::save, options,
            [safe, write = std::move(write)](const auto& selection) {
                if (!safe) return;
                safe->chooser_.reset();
                if (!selection.paths.empty()) write(juce::File(selection.paths.front().string()));
            });
    } catch (const std::exception& error) {
        if (failure) failure(error.what());
    }
}
bool WaveEditor::hasNativeInputFocus() const {
    return std::ranges::any_of(fields_, [](const auto& field) { return field && field->focused(); });
}
bool WaveEditor::nativeWaveformActive() const { return canvas_->nativeActive(); }
bool WaveEditor::snapshotNativeWaveform(const juce::File& path) const { return canvas_->snapshotNative(path); }
bool WaveEditor::snapshotPropertyPageChoices(const juce::File& file) const {
    return controls_->snapshotPage(file);
}
void WaveEditor::resizeEditor(int width, int height) {
    bounds_ = {0, 0, static_cast<float>(std::max(0, width)), static_cast<float>(std::max(0, height))};
    layout();
}

void WaveEditor::layout() {
    const auto width = bounds_.width, height = bounds_.height;
    for (const auto& field : fields_) field->bounds = {};
    if (!toolsVisible_) {
        const auto bottom = std::max(0.0f, height - 17);
        canvas_->layout({0, 0, width, bottom});
        scrollBounds_ = {0, bottom, std::max(0.0f, width - 36), 17};
        zoomOut_.bounds = {width - 36, bottom, 18, 17};
        zoomIn_.bounds = {width - 18, bottom, 18, 17};
        controls_->layoutPcmButtons({}, false);
        setViewport(firstFrame_, viewportCapacity());
        return;
    }
    const float toolsX = width < 450 ? 166 : 212;
    pageBounds_ = {6, 4, toolsX - 12, 24};
    loopTools_.bounds = {toolsX, 4, 106, 24};
    zoomOut_.bounds = {toolsX + 112, 4, 32, 24};
    zoomIn_.bounds = {toolsX + 148, 4, 32, 24};
    fit_.bounds = {toolsX + 184, 4, 43, 24};
    visibleRange_.bounds = {toolsX + 232, 4, std::max(1.0f, width - toolsX - 238), 24};
    float x = 6;
    for (auto* button : {&tone_, &play_, &stop_, &insert_, &export_}) {
        const float buttonWidth = button == &insert_ ? 130 : button == &tone_ || button == &export_ ? 120 : 76;
        button->bounds = {x, 34, buttonWidth, 24};
        x += buttonWidth + 4;
    }
    apply_.bounds = {6, 66, 140, 24};
    setLoop_.bounds = {152, 66, 172, 24};
    streaming_.bounds = {330, 66, 110, 24};
    trim_.bounds = {6, 66, 140, 24};
    scale_.bounds = {152, 66, 100, 24};
    const bool wrap = !samplePage() && width < 532;
    controls_->layoutPcmButtons({wrap ? 6.0f : 258.0f, wrap ? 98.0f : 66.0f}, !samplePage());
    const float top = wrap ? 132 : 100;
    tools_.bounds = {6, top + 245, 148, 24};
    for (int index = 0; index < used_; ++index) {
        const auto row = static_cast<std::size_t>(index);
        labels_[row].bounds = {6, top + 4 + index * 48, 230, 18};
        fields_[row]->bounds = {6, top + 22 + index * 48, 230, 24};
    }
    canvas_->layout({245, top, std::max(1.0f, width - 249), std::max(1.0f, height - top - 54)});
    scrollBounds_ = {253, height - 52, std::max(1.0f, width - 265), 16};
    notice_.bounds = {6, height - 30, std::max(0.0f, width - 12), 26};
    controls_->present();
}
