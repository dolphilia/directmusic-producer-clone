#include "PatternRoll.h"
#include "../appearance/MenuModel.h"
#include "PatternRepeats.h"
#include "../appearance/PianoRollPaint.h"
#include "../appearance/AppKitControlButtons.h"
#include "../appearance/AppKitEditorPointer.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicContextMenu.h"
#include "../sequence/SequenceView.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace dm=producer::formats::directmusic;
namespace music=producer::music;
namespace {
constexpr int pianoWidth=58,rulerHeight=23,scrollSize=14;
constexpr int pitchHeights[]{PatternRoll::minimumPitchRowHeight,9,11,13,16,21};
constexpr int patternTopPitch=70;
constexpr double baseTicksPerPixel=6;
const music::HarmonyTimeline referenceHarmony;



bool sharp(int pitch) {
    constexpr bool keys[]{false,true,false,true,false,false,true,false,true,false,true,false};
    return keys[pitch%12];
}
}

class PatternRoll::NativeFace final {
    using Scrollbar = desktop::AppKitHorizontalScrollbar;

public:
    explicit NativeFace(PatternRoll& owner) : owner_(owner) {}

    void present(void* host, Rect clip) {
        host_ = host;
        clip_ = clip;
        refresh();
    }
    void refresh() {
        const auto frame = owner_.frame_;
        const auto visible = frame.intersect(clip_);
        if (!owner_.visible_ || visible.empty() || !desktop::NativeAppKitWindow::viewIsShowing(host_)) {
            pointer_.detach();
            time_.detach();
            pitch_.detach();
            zoom_.detach();
            surface_.detach();
            return;
        }
        const Point origin{frame.x, frame.y};
        const auto localClip = visible.translated({-origin.x, -origin.y});
        surface_.attach(host_, frame);
        surface_.setContentClip(localClip);
        pointer_.attach(host_, frame, localClip);
        if (!owner_.timelineGutter_) {
            const auto bar = owner_.timeBounds_.translated(origin);
            time_.attachRange(host_, bar, {owner_.timeLength_, owner_.timeExtent_,
                owner_.left_ - owner_.timeStart_, 192, owner_.timeStart_}, bar.intersect(visible));
        } else time_.detach();
        const auto pitchBar = owner_.pitchBounds_.translated(origin);
        pitch_.attachRange(host_, pitchBar, {128, owner_.pitchExtent_, double(127 - owner_.topPitch_), 1},
            pitchBar.intersect(visible));
        std::array<desktop::AppKitControlButtons::Placement, 2> zoom{};
        if (!owner_.timelineGutter_ && owner_.part_) {
            for (std::size_t i = 0; i < zoom.size(); ++i) {
                const auto button = owner_.zoomBounds_[i].translated(origin);
                zoom[i] = {button, button.intersect(visible), owner_.canZoomPitch(i == 0)};
            }
        }
        zoom_.attachInView(host_, zoom);
        repaint();
    }

    void repaint() { surface_.invalidate({0, 0, owner_.frame_.width, owner_.frame_.height}); }
    bool focusInput() const { return pointer_.focus(); }
    bool hasInputFocus() const { return pointer_.focused(); }
    bool isShowing() const { return surface_.attached(); }
    void* host() const { return isShowing() ? host_ : nullptr; }
    bool zoomHovered(std::size_t index) const { return zoom_.hovered(index); }
    bool zoomPressed(std::size_t index) const { return zoom_.pressed(index); }

    void appendKeyViews(std::vector<void*>& views) const {
        if (!isShowing()) return;
        if (auto* input = pointer_.nativeView()) views.push_back(input);
        if (time_.attached()) views.push_back(time_.nativeView());
        if (pitch_.attached()) views.push_back(pitch_.nativeView());
        if (!owner_.timelineGutter_ && owner_.part_) {
            for (std::size_t index = 0; index < 2; ++index)
                if (owner_.canZoomPitch(index == 0)) views.push_back(zoom_.nativeButton(index));
        }
    }

private:
    PatternRoll& owner_;
    void* host_ = nullptr;
    Rect clip_;
    desktop::sequence::View surface_{[this](auto& painter) { owner_.paintNativeRoll(painter, {}); },
        {"Piano Roll unavailable", {}, false, "PRODUCER_PATTERN_ROLL_SURFACE_FAILURE", "Pattern Piano Roll", {}, true}};
    Scrollbar time_{"Pattern time", [this](double offset) { owner_.setTimeOffset(offset); },
        Scrollbar::WheelAxis::horizontal, "Pattern time scrollbar", Scrollbar::ArrowExtent::extended, 192};
    desktop::AppKitVerticalScrollbar pitch_{"Pattern pitch", [this](double offset) { owner_.setPitchOffset(offset); },
        "Pattern pitch scrollbar", Scrollbar::ArrowExtent::extended, 1};
    desktop::AppKitControlButtons zoom_{std::array<std::string, 2>{"Zoom Pattern Pitch In", "Zoom Pattern Pitch Out"},
        [this](std::size_t index) { owner_.zoomPitch(index == 0); },
        [this](std::size_t index) { surface_.invalidate(owner_.zoomBounds_[index]); }, true, {}, true};
    desktop::AppKitEditorPointer pointer_{"Pattern Piano Roll", "", {
        .press = [this](auto event) {
            const auto tracking = owner_.beginGesture(event.local, event.toggle, event.contextMenu);
            if (event.clicks == 2 && !event.contextMenu) owner_.doubleClickAt(event.local);
            return tracking;
        },
        .drag = [this](auto event) { owner_.dragGesture(event.local, event.dragged, event.option); },
        .release = [this](auto event) {
            if (!event.contextMenu) owner_.finishGesture();
            else if (!event.dragged) owner_.contextMenu(event.screen);
        },
        .cancel = [this] { owner_.cancelGesture(); },
        .scroll = [this](float x, float y, bool shift) { return owner_.scroll(x, y, shift); },
        .hitTest = [this](auto point) {
            return !owner_.pitchBounds_.contains(point)
                && (owner_.timelineGutter_ || (!owner_.timeBounds_.contains(point)
                    && (!owner_.part_ || std::ranges::none_of(owner_.zoomBounds_, [point](Rect rect) { return rect.contains(point); }))));
        },
        .key = [this](unsigned code, bool command) {
            if (command) return false;
            switch (code) {
                case 53: return owner_.handleKey(Key::escape);
                case 36: case 76: return owner_.handleKey(Key::enter);
                case 114: return owner_.handleKey(Key::insert);
                case 51: case 117: return owner_.handleKey(Key::remove);
                default: return false;
            }
        },
        .optionKey = [this](unsigned code) { return (code == 36 || code == 76) && owner_.handleKey(Key::enter, true); },
        .horizontalResizeCursor = [this](auto point) { return owner_.hasResizeHandle(point); }
    }, true};
};

class PatternRoll::EmbeddedInput final {
public:
    explicit EmbeddedInput(PatternRoll& owner) : owner_(owner) { pointer_.setAccessible(false); }

    void present(void* host, Rect frame, Rect clip) {
        host_ = host;
        frame_ = frame;
        clip_ = clip;
        if (!host_ || clip_.empty()) {
            pointer_.detach();
            pitch_.detach();
            return;
        }
        pointer_.attach(host_, frame_, clip_);
        const Point origin{frame_.x, frame_.y};
        const auto bar = owner_.pitchBounds_.translated(origin);
        pitch_.attachRange(host_, bar, {128, owner_.pitchExtent_, double(127 - owner_.topPitch_), 1},
            bar.intersect(clip_.translated(origin)));
    }
    void refresh() { if (host_) present(host_, frame_, clip_); }
    bool focus() const { return pointer_.focus(); }
    bool focused() const { return pointer_.focused(); }

private:
    PatternRoll& owner_;
    void* host_ = nullptr;
    Rect frame_, clip_;
    desktop::AppKitVerticalScrollbar pitch_{"Pattern pitch", [this](double offset) { owner_.setPitchOffset(offset); },
        "Pattern pitch scrollbar", desktop::AppKitHorizontalScrollbar::ArrowExtent::thickness, 1};
    desktop::AppKitEditorPointer pointer_{"", "", {
        .press = [this](auto event) {
            const auto tracking = owner_.beginGesture(event.local, event.toggle, event.contextMenu);
            if (tracking && event.contextMenu) owner_.contextMenu(event.screen);
            return tracking && !event.contextMenu;
        },
        .drag = [this](auto event) { owner_.dragGesture(event.local, event.dragged, event.option); },
        .release = [this](auto event) {
            const juce::WeakReference<PatternRoll> safe(&owner_);
            owner_.finishGesture();
            if (safe && event.clicks >= 2 && event.pressTravel < 4 && event.pressSeconds <= 0.3)
                safe->doubleClickAt(event.local);
        },
        .cancel = [this] { owner_.cancelGesture(); },
        .scroll = {},
        .hitTest = [this](auto point) { return owner_.part_ && owner_.gridBounds().contains(point); },
        .scrollAt = [this](auto point, float x, float y, bool shift) {
            const auto& forward = owner_.scrollEmbeddedTimeline;
            return owner_.scroll(x, y, shift) || (forward && forward(point, x, y, shift));
        },
        .cursor = [this](auto event) {
            using Cursor = desktop::AppKitEditorPointer::Cursor;
            const auto gesture = owner_.gesture_;
            return gesture == Gesture::resizeStart || gesture == Gesture::resizeEnd || owner_.hasResizeHandle(event.local)
                ? Cursor::horizontalResize : Cursor::arrow;
        }
    }, true};
};

PatternRoll::PatternRoll(bool classicPitchRail)
    :
      pitchRailWidth_(classicPitchRail?timelinePitchRailWidth:scrollSize) {
    if (classicPitchRail) embeddedInput_ = std::make_unique<EmbeddedInput>(*this);
    else face_ = std::make_unique<NativeFace>(*this);
}

PatternRoll::~PatternRoll() {
    gesture_ = Gesture::none;
    contextMenu_.reset();
    if (embeddedInput_) embeddedInput_->present(nullptr, {}, {});
    if (face_) face_->present(nullptr, {});
}
void PatternRoll::showPart(const dm::StylePart* part,unsigned level,std::uint32_t visibleVariations,
                           dm::StyleNoteColours colours,bool keepView,std::shared_ptr<const music::HarmonyTimeline> harmony) {
    const auto id=part?std::optional(part->identity):std::nullopt;
    const bool changedPart=identity_!=id;
    if(changedPart||(part&&part->notes.size()!=pitches_.size()))selected_.clear();
    part_=part;identity_=id;level_=level;mask_=visibleVariations;noteColours_=colours;
    harmony_=std::move(harmony);
    gesture_=Gesture::none;preview_.clear();originalNotes_.clear();anchorNote_.reset();
    pitches_.clear();
    if(part)for(const auto& note:part->notes){
        const auto pitch=dm::styleNotePitch(*part,note,level_,encodingHarmony());
        pitches_.push_back(pitch?std::optional<int>(*pitch):std::nullopt);
    }
    if(changedPart&&!keepView) {
        left_=0;
        resetPitchView(timelineGutter_||stylePatternEditing_?patternTopPitch:72);
        patternCursor_.reset();
    }
    std::erase_if(selected_,[&](auto i){return !visible(i);});
    sync();
}
void PatternRoll::resetPitchView(int defaultTopPitch) {
    topPitch_=defaultTopPitch;
    for(const auto pitch:pitches_)
        if(pitch)topPitch_=std::max(topPitch_,std::min(127,*pitch+(motifTimeline_?0:4)));
}
std::uint8_t PatternRoll::playMode(const Note& note) const {
    return note.playMode==dm::stylePlayFromPart?part_->playMode:note.playMode;
}
const music::HarmonyTimeline& PatternRoll::encodingHarmony() const {
    if(harmony_)return *harmony_;
    return stylePatternEditing_?dm::stylePatternCompositionHarmony():referenceHarmony;
}
bool PatternRoll::visible(std::size_t i) const {
    return part_&&i<pitches_.size()&&pitches_[i]&&part_->notes[i].duration>0&&
        (mask_==UINT32_MAX||(mask_&part_->notes[i].variations));
}
void PatternRoll::selectOnly(std::size_t index) {
    selected_.clear();
    if(visible(index)){selected_.insert(index);notify(index);}
    else notify();
}
void PatternRoll::selectAll() {
    selected_.clear();
    for(std::size_t i=0;i<pitches_.size();++i)if(visible(i))selected_.insert(i);
    notify();
}
void PatternRoll::clearSelection() {
    selected_.clear();
    notify();
}
void PatternRoll::mirrorSelection(const std::set<std::size_t>& selection) {
    selected_=selection;
    std::erase_if(selected_,[this](auto index){return !visible(index);});
    repaint();
}
bool PatternRoll::hasVisibleNotes() const {
    for(std::size_t i=0;i<pitches_.size();++i)if(visible(i))return true;
    return false;
}
std::optional<PatternRoll::NoteSelection> PatternRoll::selectedNote() const {
    if(selected_.size()!=1)return {};
    const auto index=*selected_.begin();
    if(!visible(index))return {};
    return NoteSelection{part_->notes[index],part_->meter,static_cast<std::uint8_t>(*pitches_[index]),
        part_->measures,timelineGutter_&&!motifTimeline_};
}
void PatternRoll::setNotePitch(Note& note,std::uint8_t pitch) const {
    const auto& harmony=encodingHarmony();
    const auto time=dm::styleGridTime(part_->meter,note.grid);
    const auto value=music::pitchMusicValue(pitch,playMode(note),level_,harmony.key,harmony.at(time),note.musicValue);
    if(!value)throw std::runtime_error("The selected Play Mode cannot encode this pitch.");
    note.musicValue=*value;
}
void PatternRoll::notify(std::optional<std::size_t> primary) {
    repaint();
    if(!primary&&!selected_.empty())primary=*selected_.begin();
    if(selectionChanged)selectionChanged(primary);
}
PatternRoll::Rect PatternRoll::gridBounds() const {
    auto width=std::max(0,getWidth()-gridLeft()-(timelineGutter_?0:pitchRailWidth_));
    if(motifTimeline_&&timelineEnd_)
        width=juce::roundToInt(std::clamp(x(*timelineEnd_)-gridLeft(),0.0f,static_cast<float>(width)));
    const auto height=std::max(1,getHeight()-gridTop()-(timelineGutter_?0:scrollSize));
    return {static_cast<float>(gridLeft()), static_cast<float>(gridTop()),
        static_cast<float>(width), static_cast<float>(height)};
}
int PatternRoll::gridTop() const {return timelineGutter_?0:rulerHeight;}
int PatternRoll::gridLeft() const {
    return timelineGutter_?timelineGutter_:stylePatternEditing_?stylePianoWidth:pianoWidth;
}
float PatternRoll::x(Tick tick) const {
    return gridLeft()+static_cast<float>((tick-left_)*zoom_/baseTicksPerPixel);
}
PatternRoll::Tick PatternRoll::time(float position) const {
    return left_+static_cast<Tick>(std::llround((position-gridLeft())*baseTicksPerPixel/zoom_));
}
int PatternRoll::pitchAt(float position) const {
    return std::clamp(topPitch_-static_cast<int>(std::floor((position-gridTop())/keyHeight_)),0,127);
}
PatternRoll::Rect PatternRoll::bounds(const DrawNote& note) const {
    const auto time=dm::styleGridTime(part_->meter,note.value.grid)+note.value.offset;
    return {x(time),static_cast<float>(gridTop()+(topPitch_-note.pitch)*keyHeight_+1),
        std::max(5.0f,x(time+note.value.duration)-x(time)),static_cast<float>(keyHeight_-2)};
}
std::optional<std::size_t> PatternRoll::hit(Point point) const {
    if(!gridBounds().contains(point))return {};
    for(std::size_t i=pitches_.size();i-->0;)
        if(visible(i)&&bounds({part_->notes[i],*pitches_[i]}).contains(point))return i;
    return {};
}
PatternRoll::Gesture PatternRoll::noteGesture(std::size_t index,float position) const {
    const auto box=bounds({part_->notes[index],*pitches_[index]});
    const auto edge=std::min(5.0f,box.width/3);
    if(timelineGutter_&&position<box.x+edge)return Gesture::resizeStart;
    if(position>=box.right()-edge)return Gesture::resizeEnd;
    return Gesture::move;
}
bool PatternRoll::hasResizeHandle(Point point) const {
    const auto index=hit(point);
    const auto handle=index?noteGesture(*index,point.x):Gesture::none;
    return handle==Gesture::resizeStart||handle==Gesture::resizeEnd;
}
void PatternRoll::sync() {
    const auto grid=gridBounds();
    const bool segmentGrid = timelineGutter_ && !stylePatternEditing_ && !motifTimeline_;
    const auto pitchRight = grid.x - (segmentGrid ? desktop::timelineHeaderRuleWidth : 0);
    const Rect pitch{timelineGutter_ ? pitchRight - pitchRailWidth_ : grid.right(), grid.y,
        static_cast<float>(pitchRailWidth_), grid.height};
    const Rect time{grid.x, grid.bottom(), grid.width, scrollSize};
    const auto zoomX = static_cast<float>(gridLeft() - 36);
    zoomBounds_ = {Rect{zoomX, 3, 18, 17}, Rect{zoomX + 18, 3, 18, 17}};
    pitchBounds_ = pitch;
    timeBounds_ = time;
    if(!timelineGutter_){
        Tick first=0,last=3072;
        if(part_) {
            const auto partLength=dm::stylePatternLength(part_->meter,part_->measures);
            first= -static_cast<Tick>(music::clocksPerQuarter*4/part_->meter.denominator);
            last=partLength;
            for(std::size_t i=0;i<pitches_.size();++i)if(visible(i)){
                const auto& note=part_->notes[i];
                const auto at=dm::styleGridTime(part_->meter,note.grid)+note.offset;
                first=std::min(first,at);last=std::max(last,at+note.duration);
            }
        }
        const auto visibleTime = std::max(1.0, grid.width * baseTicksPerPixel / zoom_);
        const auto stop = std::max<double>(last + 192, visibleTime);
        timeStart_ = static_cast<double>(first);
        timeLength_ = stop - timeStart_;
        timeExtent_ = std::min(visibleTime, timeLength_);
        left_ = static_cast<Tick>(std::clamp(static_cast<double>(left_), timeStart_, stop - timeExtent_));
    }
    const auto visibleKeys = std::min(128.0, std::max(1.0, grid.height / static_cast<double>(keyHeight_)));
    pitchExtent_ = visibleKeys;
    topPitch_ = 127 - static_cast<int>(std::min<double>(127 - topPitch_, 128 - pitchExtent_));
    if (face_) face_->refresh();
    if (embeddedInput_) embeddedInput_->refresh();
    repaint();
}
void PatternRoll::followTimeline(Tick first,double ticksPerPixel,int gutterWidth,Tick end,Tick patternLength){
    const auto zoom=baseTicksPerPixel/ticksPerPixel;
    if(timelineGutter_==gutterWidth&&left_==first&&zoom_==zoom&&timelineEnd_==end&&patternLength_==patternLength)return;
    if(!timelineGutter_){
        keyHeight_=11;
        resetPitchView(patternTopPitch);
    }
    timelineGutter_=gutterWidth;
    left_=first;
    timelineEnd_=end;
    patternLength_=patternLength;
    zoom_=zoom;
    sync();
}
void PatternRoll::followMotifTimeline(Tick first,double ticksPerPixel,Tick length){
    motifTimeline_=true;
    followTimeline(first,ticksPerPixel,stylePianoWidth,length,length);
}
template<typename Line>
void PatternRoll::visitNoteSummary(Rect area,Tick first,double ticksPerPoint,Line draw) const {
    int low=127,high=0;
    for(std::size_t i=0;i<pitches_.size();++i)if(visible(i)){
        low=std::min(low,*pitches_[i]);
        high=std::max(high,*pitches_[i]);
    }
    if(high<low||area.empty())return;
    for(std::size_t i=0;i<pitches_.size();++i)if(visible(i)){
        const auto& note=part_->notes[i];
        const auto start=dm::styleGridTime(part_->meter,note.grid)+note.offset-first;
        const auto x=area.x+start/ticksPerPoint;
        const auto height = static_cast<int>(area.height);
        const auto top = static_cast<int>(area.y);
        const auto y = high == low ? top + height / 2 : top + 2 + (high - *pitches_[i]) * std::max(0, height - 5) / (high - low);
        draw(static_cast<float>(x),y,static_cast<float>(note.duration/ticksPerPoint));
    }
}


void PatternRoll::paintNoteSummary(desktop::sequence::Painter& painter, Rect area, Tick first, double ticksPerPoint) const {
    const auto ink = desktop::pianoRollNoteInk(false, noteColours_);
    painter.clip(area, [&] {
        visitNoteSummary(area, first, ticksPerPoint, [&](float x, int y, float width) {
            painter.fill({x, static_cast<float>(y), width, 1}, ink);
        });
    });
}
void PatternRoll::zoomBy(double factor) {
    zoom_=std::clamp(zoom_*factor,0.25,8.0);sync();
}
bool PatternRoll::canZoomPitch(bool in) const noexcept {
    return in?keyHeight_<pitchHeights[std::size(pitchHeights)-1]:keyHeight_>pitchHeights[0];
}
void PatternRoll::zoomPitch(bool in){
    if(!canZoomPitch(in))return;
    const auto step=std::find(std::begin(pitchHeights),std::end(pitchHeights),keyHeight_);
    const auto centre=topPitch_-getHeight()/(2*keyHeight_);
    keyHeight_=step[in?1:-1];
    topPitch_=std::clamp(centre+getHeight()/(2*keyHeight_),0,127);
    sync();
}
void PatternRoll::setTimeOffset(double offset) {
    left_ = static_cast<Tick>(timeStart_ + offset);
    face_->refresh();
}

void PatternRoll::setPitchOffset(double offset) {
    topPitch_ = 127 - static_cast<int>(offset);
    if (face_) face_->refresh();
    if (embeddedInput_) embeddedInput_->refresh();
    repaint();
}

void PatternRoll::repaint() {
    if (face_) face_->repaint();
    else if (repaintEmbeddedRoll) repaintEmbeddedRoll();
}

void PatternRoll::paintNativeRoll(desktop::sequence::Painter& painter, Point offset) const {
    namespace seq = desktop::sequence;
    const auto rect = [offset](Rect box) { return box.translated(offset); };
    const auto fill = [&](float x, float y, float width, float height, std::uint32_t ink) {
        painter.fill(rect({x, y, width, height}), ink);
    };
    const auto grid = gridBounds();
    const Rect local{0, 0, frame_.width, frame_.height};
    painter.fill(rect(local), motifTimeline_ ? 0xffffffff : 0xffc0c0c0);
    if (face_ && !timelineGutter_ && part_) {
        static const std::array icons{seq::bundledControlSvg("zoom-in"), seq::bundledControlSvg("zoom-out")};
        for (std::size_t index = 0; index < zoomBounds_.size(); ++index) {
            const auto box = rect(zoomBounds_[index]);
            const auto enabled = canZoomPitch(index == 0);
            desktop::paintClassicButtonFace(painter, box,
                {{}, 11, enabled, face_->zoomHovered(index), face_->zoomPressed(index)});
            const Rect artwork{box.x + box.width * 0.5f - 6, box.y + box.height * 0.5f - 6, 12, 12};
            painter.withOpacity(artwork, enabled ? 1.0f : 0.5f, [&] { painter.svg(artwork, icons[index]); });
        }
    }
    const bool producerGrid = timelineGutter_ || stylePatternEditing_;
    const bool segmentGrid = timelineGutter_ && !stylePatternEditing_ && !motifTimeline_;
    const bool active = stylePatternEditing_ || (timelineGutter_ && timelineActive && timelineActive());
    const auto size = producerGrid ? 10.0f : 12.0f;
    if (segmentGrid) {
        if (active) painter.verticalGradient(rect(grid), 0xffffffc0, 0xffffffff);
        else painter.fill(rect(grid), 0xffffffff);
    }
    for (int y = gridTop(), pitch = topPitch_; y < grid.bottom() && pitch >= 0; y += keyHeight_, --pitch) {
        const auto top = static_cast<float>(y);
        const auto height = std::min(static_cast<float>(keyHeight_), grid.bottom() - top);
        const auto black = sharp(pitch);
        const auto whiteKey = segmentGrid ? desktop::timelinePianoWhiteKeyColour : active ? 0xffffffdc : 0xfffffee9;
        const auto keyInk = producerGrid ? black ? 0xff000000 : whiteKey : black ? 0xff333333 : 0xfffafafa;
        const auto rowInk = producerGrid ? black ? 0xffe4e3ef : active ? 0xffffffdc : 0xfffafafa
                                         : black ? 0xffdedede : 0xfff7f7f7;
        fill(0, top, grid.x, height, keyInk);
        if (!segmentGrid || black)
            fill(grid.x, top, grid.width, height, segmentGrid ? desktop::timelinePianoSharpRowColour : rowInk);
        fill(0, top, grid.right(), 1, producerGrid ? 0xff000000 : pitch % 12 == 0 ? 0xff999999 : 0xffd3d3d3);
        if (height >= (segmentGrid ? 7 : 10) && (pianoKeyLabel || pitch % 12 == 0)) {
            const auto label = pianoKeyLabel ? pianoKeyLabel(pitch) : "C" + juce::String(pitch / 12 - (producerGrid ? 0 : 1));
            const auto width = grid.x - 6 - (timelineGutter_ ? pitchRailWidth_ : 0)
                - (segmentGrid ? desktop::timelineHeaderRuleWidth : 0);
            painter.text(rect({3, top, width, height}), label.toRawUTF8(), segmentGrid ? seq::Font::pitch : seq::Font::caption,
                segmentGrid ? std::min(11.0f, height) : size, black ? 0xffffffff : 0xff000000,
                seq::TextAlignment::left, 1, true);
        }
    }
    if (segmentGrid)
        fill(grid.x - desktop::timelineHeaderRuleWidth, grid.y, desktop::timelineHeaderRuleWidth,
             grid.height, desktop::timelineRuleColour);
    if (grid.empty()) return;
    if (!part_) {
        painter.text(rect(grid.reduced(10)), "Select a Part.", seq::Font::caption, size, 0xff000000, seq::TextAlignment::centre);
        return;
    }

    const auto right = time(grid.right());
    const auto meter = part_->meter;
    const auto partLength = dm::stylePatternLength(meter, part_->measures);
    const desktop::PatternRepeats repeats{patternLength_, partLength, timelineEnd_.value_or(0)};
    const auto beat = music::clocksPerQuarter * 4 / meter.denominator;
    const auto measure = beat * meter.beats;
    const auto floorBy = [](Tick value, Tick by) { return value / by - (value % by < 0 ? 1 : 0); };
    painter.clip(rect(Rect{grid.x, 0, grid.width, grid.bottom()}), [&] {
        if (segmentGrid && timelineEnd_) {
            if (part_->extraBars.pickup) fill(x(-measure), grid.y, x(0) - x(-measure), grid.height, 0xffd2d2d2);
            if (part_->extraBars.extension) fill(x(*timelineEnd_), grid.y,
                x(*timelineEnd_ + measure * part_->extraBars.extension) - x(*timelineEnd_), grid.height, 0xffd2d2d2);
        }
        if (beat * zoom_ / baseTicksPerPixel / meter.grids >= 6) {
            const auto first = dm::nearestStyleGrid(meter, left_);
            const auto last = dm::nearestStyleGrid(meter, right);
            for (auto line = static_cast<Tick>(first); line <= last; ++line) {
                const auto px = std::trunc(x(dm::styleGridTime(meter, static_cast<std::int32_t>(line))));
                fill(px, grid.y, 1, grid.height, producerGrid ? desktop::timelineGridColour : 0xffcccccc);
            }
        }
        for (auto at = floorBy(left_, beat) * beat; at <= right; at += beat) {
            const auto bar = at % measure == 0;
            const auto px = std::trunc(x(at));
            const auto top = bar ? 0.0f : grid.y;
            if (producerGrid && (!segmentGrid || px != grid.x || !bar)) {
                const auto width = bar ? desktop::timelineRuleWidth : 1;
                fill(px - width / 2, top, static_cast<float>(width), grid.bottom() - top,
                     bar ? desktop::timelineRuleColour : desktop::timelineBeatColour);
            } else if (!producerGrid) {
                fill(px, top, 1, grid.bottom() - top, bar ? 0xff777777 : 0xffaaaaaa);
            }
            if (bar && !timelineGutter_)
                painter.text(rect({px + 3, 0, 36, rulerHeight}), std::to_string(floorBy(at, measure) + 1),
                             seq::Font::caption, size, 0xff000000);
        }
        const auto repeatStart = x(timelineGutter_ && patternLength_ > 0 ? std::min(patternLength_, partLength) : partLength);
        if (timelineGutter_ && timelineEnd_) {
            const seq::Rect boxes[]{rect({repeatStart, grid.y, std::min(grid.right(), x(*timelineEnd_)) - repeatStart,
                grid.height})};
            painter.fillDiagonalHatch(boxes, {offset.x, offset.y}, 0x00000000, 0x34555560, true);
        } else if (repeatStart < grid.right()) {
            fill(repeatStart, grid.y, grid.right() - repeatStart, grid.height,
                 stylePatternEditing_ ? 0xffffffff : 0x33000000);
        }
    });
    painter.clip(rect(grid), [&] {
        struct Edge { float x; int change; };
        std::array<std::vector<Edge>, 128> noteEdges;
        std::vector<seq::Rect> selectedBoxes;
        const auto normal = desktop::pianoRollNoteInk(false, noteColours_);
        const auto selection = desktop::pianoRollNoteInk(true, noteColours_);
        const auto occurrence = [&](Rect box, int pitch, bool selected, float actualEnd) {
            if (box.intersect(grid).empty()) return;
            if (timelineGutter_ && selected) selectedBoxes.push_back(rect(box));
            else painter.fill(rect(box), selected ? selection : normal);
            if (timelineGutter_) {
                const auto start = std::max(box.x, grid.x);
                const auto end = std::min(actualEnd, grid.right());
                if (start < end) {
                    noteEdges[pitch].push_back({start, 1});
                    noteEdges[pitch].push_back({end, -1});
                }
            }
        };
        for (std::size_t i = 0; i < pitches_.size(); ++i) {
            if (!visible(i)) continue;
            const auto edited = preview_.find(i);
            const auto note = edited == preview_.end() ? DrawNote{part_->notes[i], *pitches_[i]} : edited->second;
            const auto box = bounds(note);
            const auto selected = selected_.contains(i);
            const auto atGrid = dm::styleGridTime(meter, note.value.grid);
            const auto at = atGrid + note.value.offset;
            occurrence(box, note.pitch, selected, x(at + note.value.duration));
            repeats.visit(atGrid, at, note.value.duration, left_, right, [&](Tick base, Tick limit) {
                const auto start = x(base + at);
                const auto end = x(std::min(base + at + note.value.duration, limit));
                occurrence(Rect{start, box.y, std::min(std::max(5.0f, end - start), x(limit) - start), box.height}, note.pitch, selected, end);
            });
        }
        std::vector<seq::Rect> overlaps;
        for (auto pitch = 0; pitch < static_cast<int>(noteEdges.size()); ++pitch) {
            auto& edges = noteEdges[pitch];
            if (edges.size() < 4) continue;
            std::ranges::sort(edges, [](Edge a, Edge b) { return a.x == b.x ? a.change > b.change : a.x < b.x; });
            const auto y = grid.y + (topPitch_ - pitch) * keyHeight_ + 2;
            int count = 0;
            float from = 0;
            for (const auto [x, change] : edges) {
                const auto previous = count;
                count += change;
                if (previous < 2 && count >= 2) from = x;
                if (previous >= 2 && count < 2 && x > from)
                    overlaps.push_back(rect({from, y, x - from, static_cast<float>(keyHeight_ - 4)}));
            }
        }
        painter.fillDiagonalHatch(overlaps, {offset.x, offset.y}, 0xff800080, 0xffffdfff, false);
        for (const auto box : selectedBoxes) painter.fill(box, selection);
        if (gesture_ == Gesture::lasso) {
            painter.fill(rect(lasso_), 0x283b75ad);
            painter.outline(rect(lasso_), 0xff456687);
        }
        const auto marker = insertionMarker ? insertionMarker() : std::nullopt;
        if (const auto snap = marker ? insertionGrid(*marker) : std::nullopt) {
            const auto tick = dm::styleGridTime(meter, *snap);
            const auto next = dm::styleGridTime(meter, *snap + 1);
            const auto top = grid.y + (topPitch_ - cursorPitch_) * keyHeight_ + 1;
            fill(x(tick), top, std::max(1.0f, x(next) - x(tick)), static_cast<float>(keyHeight_ - 2), 0x40406e94);
        }
        if (patternCursor_) fill(std::round(x(*patternCursor_)), grid.y, 1, grid.height, 0xffbc2424);
        if (stylePlaybackPosition_) fill(std::round(x(*stylePlaybackPosition_)), grid.y, 1, grid.height, 0xffdc3333);
    });
    if (motifTimeline_) {
        painter.outline(rect(local), 0xff000000);
        fill(grid.right(), 0, 1, grid.bottom(), 0xff000000);
    }
}
bool PatternRoll::beginGesture(Point position,bool extend,bool context) {
    if(!part_||!gridBounds().contains(position))return false;
    cursorPitch_=pitchAt(position.y);
    if(stylePatternEditing_)patternCursor_=time(position.x);
    if(moveTimelineCursor)moveTimelineCursor(time(position.x));
    anchor_=position;anchorNote_=hit(position);
    gesture_=Gesture::none;originalNotes_.clear();preview_.clear();
    if(anchorNote_) {
        const auto index=*anchorNote_;
        if(context) {
            if(!selected_.contains(index))selectOnly(index);
            return true;
        }
        if(extend&&selected_.contains(index)){selected_.erase(index);notify();return false;}
        if(!extend&&!selected_.contains(index))selected_.clear();
        selected_.insert(index);
        gesture_=noteGesture(index,position.x);
        for(const auto id:selected_)originalNotes_.emplace(id,DrawNote{part_->notes[id],*pitches_[id]});
        notify(index);
    }else {
        if(!extend)selected_.clear();
        if(context){notify();return true;}
        originalSelection_=selected_;lasso_={anchor_.x,anchor_.y,0,0};gesture_=Gesture::lasso;
        notify();
    }
    return true;
}
void PatternRoll::doubleClickAt(Point position) {
    if(!part_||!gridBounds().contains(position))return;
    gesture_=Gesture::none;preview_.clear();
    if(const auto index=hit(position)) {
        selectOnly(*index);
        if(openProperties)openProperties();
        return;
    }
    insertNoteAt(time(position.x),pitchAt(position.y));
}
void PatternRoll::insertAtCursor(Tick tick){
    if(part_&&timelineGutter_&&!motifTimeline_&&timelineEnd_&&tick>=*timelineEnd_&&insertionGrid(tick))
        tick%=dm::stylePatternLength(part_->meter,part_->measures);
    insertNoteAt(tick,cursorPitch_);
}
void PatternRoll::setGridSnap(bool enabled) {
    gridSnap_=enabled;
    repaint();
}
void PatternRoll::setStylePatternEditing(bool enabled) {
    if(stylePatternEditing_==enabled)return;
    stylePatternEditing_=enabled;
    patternCursor_.reset();
    gridSnap_=enabled;
    zoom_=enabled?baseTicksPerPixel/8.0:1.0;
    topPitch_=enabled?patternTopPitch:72;
    keyHeight_=enabled?11:13;
}
void PatternRoll::setStylePlaybackPosition(std::optional<Tick> position){
    if(stylePlaybackPosition_==position)return;
    stylePlaybackPosition_=position;
    repaint();
}
bool PatternRoll::canInsertAtPatternCursor() const {
    return stylePatternEditing_&&patternCursor_&&canInsertAtCursor(*patternCursor_);
}
void PatternRoll::insertAtPatternCursor() {
    if(!canInsertAtPatternCursor())return;
    focusInput();
    insertAtCursor(*patternCursor_);
}
void PatternRoll::focusInput() {
    if (face_) face_->focusInput();
    else if (embeddedInput_) embeddedInput_->focus();
}
bool PatternRoll::hasInputFocus() const {
    return face_ ? face_->hasInputFocus() : embeddedInput_ && embeddedInput_->focused();
}
std::optional<std::int32_t> PatternRoll::insertionGrid(Tick at) const {
    if(!part_||!mask_)return {};
    const auto meter=part_->meter;
    const auto partLength=dm::stylePatternLength(meter,part_->measures);
    const auto beat=music::clocksPerQuarter*4/meter.denominator;
    const auto bar=beat*meter.beats;
    auto length=std::min(partLength,timelineEnd_.value_or(partLength));
    auto earliest=-beat;
    if(timelineGutter_&&!motifTimeline_&&timelineEnd_){
        if(part_->extraBars.pickup)earliest=-bar;
        if(part_->extraBars.extension&&*timelineEnd_==partLength)
            length+=bar*part_->extraBars.extension;
    }
    if(at<earliest||at>=length)return {};
    auto grid=dm::nearestStyleGrid(meter,at);
    if(grid==INT32_MAX)return {};
    const auto snapped=dm::styleGridTime(meter,grid);
    if(snapped>=length||(gridSnap_&&snapped>at))--grid;
    return grid;
}
bool PatternRoll::canInsertAtCursor(Tick at) const {return insertionGrid(at).has_value();}
void PatternRoll::insertNoteAt(Tick at,int pitch) {
    const auto grid=insertionGrid(at);
    if(!grid)return;
    const auto meter=part_->meter;
    Note note;
    note.grid=*grid;
    const auto gridLength=dm::styleGridTime(meter,note.grid+1)-dm::styleGridTime(meter,note.grid);
    note.duration=static_cast<std::int32_t>(std::max<Tick>(1,gridLength-(timelineGutter_||stylePatternEditing_?1:0)));
    if(timelineGutter_&&!motifTimeline_){
        const auto last=static_cast<std::int32_t>(std::min<Tick>(Tick(part_->measures)*meter.beats*meter.grids-1,INT32_MAX));
        const auto anchor=std::clamp(note.grid,0,last);
        const auto offset=dm::styleGridTime(meter,note.grid)-dm::styleGridTime(meter,anchor);
        if(offset<INT16_MIN||offset>INT16_MAX)return;
        note.offset=static_cast<std::int16_t>(offset);
        note.grid=anchor;
    }
    note.variations=!stylePatternEditing_&&mask_==UINT32_MAX?1:mask_;
    if(part_->playMode==dm::stylePlayFromPart)note.playMode=dm::stylePlayFixed;
    const auto& harmony=encodingHarmony();
    const auto value=music::pitchMusicValue(static_cast<std::uint8_t>(pitch),playMode(note),level_,harmony.key,
        harmony.at(dm::styleGridTime(meter,note.grid)+note.offset));
    if(!value){if(failure)failure("The selected Play Mode cannot encode this pitch.");return;}
    note.musicValue=*value;
    if(insert){
        insert(note);
    }
}
void PatternRoll::dragGesture(Point position,bool moved,bool fine) {
    if(!part_)return;
    if(gesture_==Gesture::lasso) {
        const Rect area{std::min(anchor_.x, position.x), std::min(anchor_.y, position.y),
            std::abs(anchor_.x - position.x), std::abs(anchor_.y - position.y)};
        lasso_ = area.intersect(gridBounds());
        selected_=originalSelection_;
        for(std::size_t i=0;i<pitches_.size();++i)
            if(visible(i)&&!bounds({part_->notes[i],*pitches_[i]}).intersect(lasso_).empty())selected_.insert(i);
        notify();return;
    }
    if(!anchorNote_||originalNotes_.empty()||!moved)return;
    const bool resizeStart=gesture_==Gesture::resizeStart;
    if(gesture_!=Gesture::move&&gesture_!=Gesture::resizeEnd&&!resizeStart)return;
    const auto meter=part_->meter;
    const auto timeDelta=time(position.x)-time(anchor_.x);
    const auto& anchor=originalNotes_.at(*anchorNote_);
    const auto gridAt=dm::styleGridTime(meter,anchor.value.grid);
    const auto nextGrid=dm::nearestStyleGrid(meter,gridAt+timeDelta);
    auto shift=nextGrid-static_cast<Tick>(anchor.value.grid);
    const auto gridShift=dm::styleGridTime(meter,nextGrid)-gridAt;
    auto durationShift=fine?timeDelta:gridShift;
    int pitchDelta=static_cast<int>(std::lround((anchor_.y-position.y)/keyHeight_));
    int low=127,high=0;
    Tick earliest=INT64_MIN,latest=INT64_MAX,shortest=INT64_MIN,longest=INT64_MAX;
    Tick firstStartShift=INT64_MIN,lastStartShift=INT64_MAX;
    const auto lastGrid=static_cast<Tick>(part_->measures)*meter.beats*meter.grids-1;
    for(const auto& [index,note]:originalNotes_){
        (void)index;
        low=std::min(low,note.pitch);high=std::max(high,note.pitch);
        const auto grid=static_cast<Tick>(note.value.grid);
        const auto firstGrid=std::min<Tick>(-static_cast<Tick>(meter.grids),grid);
        earliest=std::max(earliest,firstGrid-grid);
        const auto finalGrid=std::min<Tick>(INT32_MAX,std::max(lastGrid,grid));
        latest=std::min(latest,finalGrid-grid);
        shortest=std::max(shortest,1-static_cast<Tick>(note.value.duration));
        longest=std::min(longest,INT32_MAX-static_cast<Tick>(note.value.duration));
        if(resizeStart){
            const auto beginning=dm::styleGridTime(meter,note.value.grid)+note.value.offset;
            const auto first=dm::styleGridTime(meter,static_cast<std::int32_t>(firstGrid));
            const auto last=dm::styleGridTime(meter,static_cast<std::int32_t>(finalGrid));
            firstStartShift=std::max(firstStartShift,std::min<Tick>(0,first-beginning));
            lastStartShift=std::min(lastStartShift,std::max<Tick>(0,last-beginning));
        }
    }
    pitchDelta=std::clamp(pitchDelta,-low,127-high);
    shift=std::clamp(shift,earliest,latest);
    durationShift=resizeStart?std::clamp(durationShift,std::max(firstStartShift,-longest),std::min(lastStartShift,-shortest)):
        std::clamp(durationShift,shortest,longest);
    preview_.clear();
    for(const auto& [index,original]:originalNotes_) {
        auto note=original;
        if(resizeStart){
            const auto beginning=dm::styleGridTime(meter,note.value.grid)+note.value.offset+durationShift;
            note.value.grid=dm::nearestStyleGrid(meter,beginning);
            note.value.offset=static_cast<std::int16_t>(beginning-dm::styleGridTime(meter,note.value.grid));
            note.value.duration=static_cast<std::int32_t>(note.value.duration-durationShift);
        }else if(gesture_==Gesture::resizeEnd)
            note.value.duration=static_cast<std::int32_t>(note.value.duration+durationShift);
        else {
            note.value.grid=static_cast<std::int32_t>(note.value.grid+shift);
            note.pitch+=pitchDelta;
        }
        preview_.emplace(index,note);
    }
    repaint();
}
void PatternRoll::finishGesture() {
    if(!part_)return;
    const auto prior=gesture_;gesture_=Gesture::none;
    const bool resized=prior==Gesture::resizeStart||prior==Gesture::resizeEnd;
    if(!preview_.empty()&&(prior==Gesture::move||resized)) {
        std::map<std::size_t,Note> edited;
        const auto& harmony=encodingHarmony();
        for(auto& [index,note]:preview_) {
            const auto value=music::pitchMusicValue(static_cast<std::uint8_t>(note.pitch),playMode(note.value),level_,
                harmony.key,harmony.at(dm::styleGridTime(part_->meter,note.value.grid)),note.value.musicValue);
            if(!value){preview_.clear();if(failure)failure("A selected note's Play Mode cannot encode this pitch.");repaint();return;}
            note.value.musicValue=*value;
            edited.emplace(index,note.value);
        }
        preview_.clear();
        if(edit)edit(edited,resized);
    }
    repaint();
}
bool PatternRoll::scroll(float x,float y,bool shift) {
    if(shift||std::abs(x)>std::abs(y)){
        if(timelineGutter_)return false;
        const auto delta=x!=0?x:y;
        left_-=static_cast<Tick>(std::lround(delta*1200/zoom_));
    }else topPitch_=std::clamp(topPitch_+static_cast<int>(std::lround(y*18)),0,127);
    sync();
    return true;
}
bool PatternRoll::cancelGesture() {
    if(gesture_==Gesture::none)return false;
    if(gesture_==Gesture::lasso)selected_=originalSelection_;
    gesture_=Gesture::none;preview_.clear();notify();
    return true;
}

bool PatternRoll::handleKey(Key key, bool option) {
    if (key == Key::escape) return cancelGesture();
    if (stylePatternEditing_ && (key == Key::insert || (key == Key::enter && option))) {
        insertAtPatternCursor();
        return true;
    }
    if (key == Key::enter && !selected_.empty()) {
        if (openProperties) openProperties();
        return true;
    }
    if (key == Key::remove && timelineGutter_ && !selected_.empty() && deleteSelected) {
        deleteSelected();
        return true;
    }
    return false;
}
void PatternRoll::contextMenu(Point point) {
    if(showTimelineMenu){showTimelineMenu(point);return;}
    desktop::MenuModel menu;
    if(openProperties)menu.addItem(1,TRANS("Note Properties"),!selected_.empty());
    if(stylePatternEditing_)menu.addItem(4,TRANS("Insert Note"),canInsertAtPatternCursor());
    menu.addItem(2,TRANS("Select All"),part_&&!pitches_.empty());
    menu.addItem(3,TRANS("Delete"),!selected_.empty());
    using Reference = juce::WeakReference<PatternRoll>;
    const auto perform = [safe = Reference(this)](int selected) {
        if (!safe) return;
        if (selected == 1 && safe->openProperties) safe->openProperties();
        if (selected == 2) safe->selectAll();
        if (selected == 3 && safe->deleteSelected) safe->deleteSelected();
        if (selected == 4) safe->insertAtPatternCursor();
    };
    auto* host = face_ ? face_->host() : nullptr;
    if (!host) return;
    if (!contextMenu_) contextMenu_ = std::make_unique<desktop::ClassicContextMenu>();
    contextMenu_->openNative(host, frame_, menu, "Pattern Roll menu", "PRODUCER_PATTERN_POPUP_SURFACE_FAILURE",
        {.fontHeight = 12}, [safe = Reference(this)] { return safe && safe->isShowing(); }, perform);
}

void PatternRoll::present(void* host, Rect clip) {
    if (face_) face_->present(host, clip);
}

void PatternRoll::setBounds(int x, int y, int width, int height) {
    const Rect frame{static_cast<float>(x), static_cast<float>(y), static_cast<float>(std::max(0, width)),
        static_cast<float>(std::max(0, height))};
    if (frame_ == frame) return;
    frame_ = frame;
    sync();
}

void PatternRoll::setVisible(bool visible) {
    if (visible_ == visible) return;
    visible_ = visible;
    if (!visible) dismissContextMenu();
    if (face_) face_->refresh();
}

bool PatternRoll::isShowing() const { return face_ && face_->isShowing(); }

void PatternRoll::appendIndependentKeyViews(std::vector<void*>& views) const {
    if (face_) face_->appendKeyViews(views);
}

void PatternRoll::placeEmbeddedInput(void* host, Rect frame, Rect clip) {
    if (embeddedInput_) embeddedInput_->present(host, frame, clip);
}

void PatternRoll::dismissContextMenu() {
    if(contextMenu_)contextMenu_->close();
}

bool PatternRoll::snapshotContextMenu(const juce::File& file) const {
    return contextMenu_ && contextMenu_->snapshot(file);
}
