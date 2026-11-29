#include "PatternRoll.h"
#include "PatternRepeats.h"
#include "../appearance/PianoRollAppearance.h"
#if PRODUCER_DESKTOP_RESKIA
#include "../appearance/ReskiaRaster.h"
#endif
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

const juce::Image& overlapHatch() {
    static const auto tile=[]{
        constexpr int spacing=8;
        juce::Image image(juce::Image::RGB,spacing,spacing,false);
        const juce::Colour purple(0xff800080),stripe(0xffffdfff);
        for(int y=0;y<spacing;++y)
            for(int x=0;x<spacing;++x)
                image.setPixelAt(x,y,x==y?stripe:purple);
        return image;
    }();
    return tile;
}

bool sharp(int pitch) {
    constexpr bool keys[]{false,true,false,true,false,false,true,false,true,false,true,false};
    return keys[pitch%12];
}
}
void desktop::paintPatternRepeatBackground(juce::Graphics& g,juce::Rectangle<float> area) {
    if(area.isEmpty())return;
    static const auto tile=[]{
        constexpr int spacing=8;
        juce::Image image(juce::Image::ARGB,spacing,spacing,true);
        const juce::Colour line(0x34555560);
        for(int y=0;y<spacing;++y)
            for(int x=0;x<spacing;++x)
                if(x==y||x+y==spacing-1)image.setPixelAt(x,y,line);
        return image;
    }();
    juce::Graphics::ScopedSaveState save(g);
    g.setTiledImageFill(tile,0,0,1.0f);
    g.fillRect(area);
}
PatternRoll::PatternRoll(bool classicPitchRail)
    : vertical_(classicPitchRail?std::unique_ptr<juce::ScrollBar>(std::make_unique<ProducerScrollBar>(true))
                               :std::make_unique<juce::ScrollBar>(true)),
      pitchRailWidth_(classicPitchRail?timelinePitchRailWidth:scrollSize) {
    setTitle("Pattern Piano Roll");setWantsKeyboardFocus(true);
    for(auto* bar:{&horizontal_,vertical_.get()}){addAndMakeVisible(*bar);bar->addListener(this);}
    horizontal_.setTitle("Pattern time");vertical_->setTitle("Pattern pitch");
    for(bool increase:{true,false}){
        auto& button=increase?pitchIn_:pitchOut_;
        button.setTitle(increase?"Zoom Pattern Pitch In":"Zoom Pattern Pitch Out");
        button.setTooltip(button.getTitle());
        button.onClick=[this,increase]{zoomPitch(increase);};
        addChildComponent(button);
    }
}
PatternRoll::~PatternRoll() {
    horizontal_.removeListener(this);vertical_->removeListener(this);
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
juce::Rectangle<int> PatternRoll::gridBounds() const {
    auto width=std::max(0,getWidth()-gridLeft()-(timelineGutter_?0:pitchRailWidth_));
    if(motifTimeline_&&timelineEnd_)
        width=juce::roundToInt(std::clamp(x(*timelineEnd_)-gridLeft(),0.0f,static_cast<float>(width)));
    return {gridLeft(),gridTop(),width,
        std::max(1,getHeight()-gridTop()-(timelineGutter_?0:scrollSize))};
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
juce::Rectangle<float> PatternRoll::bounds(const DrawNote& note) const {
    const auto time=dm::styleGridTime(part_->meter,note.value.grid)+note.value.offset;
    return {x(time),static_cast<float>(gridTop()+(topPitch_-note.pitch)*keyHeight_+1),
        std::max(5.0f,x(time+note.value.duration)-x(time)),static_cast<float>(keyHeight_-2)};
}
std::optional<std::size_t> PatternRoll::hit(juce::Point<float> point) const {
    if(!gridBounds().toFloat().contains(point))return {};
    for(std::size_t i=pitches_.size();i-->0;)
        if(visible(i)&&bounds({part_->notes[i],*pitches_[i]}).contains(point))return i;
    return {};
}
PatternRoll::Gesture PatternRoll::noteGesture(std::size_t index,float position) const {
    const auto box=bounds({part_->notes[index],*pitches_[index]});
    const auto edge=std::min(5.0f,box.getWidth()/3);
    if(timelineGutter_&&position<box.getX()+edge)return Gesture::resizeStart;
    if(position>=box.getRight()-edge)return Gesture::resizeEnd;
    return Gesture::move;
}
void PatternRoll::updateNoteCursor(juce::Point<float> point) {
    const auto index=hit(point);
    const auto handle=index?noteGesture(*index,point.x):Gesture::none;
    setMouseCursor(handle==Gesture::resizeStart||handle==Gesture::resizeEnd?
        juce::MouseCursor::LeftRightResizeCursor:juce::MouseCursor::NormalCursor);
}
void PatternRoll::sync() {
    const auto grid=gridBounds();
    pitchIn_.setVisible(!timelineGutter_&&part_);
    pitchOut_.setVisible(pitchIn_.isVisible());
    pitchIn_.setEnabled(canZoomPitch(true));
    pitchOut_.setEnabled(canZoomPitch(false));
    const auto pitchButtons=juce::Rectangle<int>(gridLeft()-36,3,36,17);
    pitchIn_.setBounds(pitchButtons.withWidth(18));
    pitchOut_.setBounds(pitchButtons.withTrimmedLeft(18));
    horizontal_.setBounds(grid.getX(),grid.getBottom(),grid.getWidth(),scrollSize);
    const bool segmentGrid=timelineGutter_&&!stylePatternEditing_&&!motifTimeline_;
    const auto pitchRight=grid.getX()-(segmentGrid?desktop::timelineHeaderRuleWidth:0);
    vertical_->setBounds(timelineGutter_?pitchRight-pitchRailWidth_:grid.getRight(),grid.getY(),pitchRailWidth_,grid.getHeight());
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
        const auto visibleTime=std::max(1.0,grid.getWidth()*baseTicksPerPixel/zoom_);
        horizontal_.setRangeLimits(first,std::max<double>(last+192,visibleTime));
        horizontal_.setCurrentRange(left_,visibleTime,juce::dontSendNotification);
        horizontal_.setSingleStepSize(192);
        left_=static_cast<Tick>(horizontal_.getCurrentRangeStart());
    }
    const auto visibleKeys=std::min(128.0,std::max(1.0,grid.getHeight()/static_cast<double>(keyHeight_)));
    vertical_->setRangeLimits(0,128);
    vertical_->setCurrentRange(127-topPitch_,visibleKeys,juce::dontSendNotification);
    vertical_->setSingleStepSize(1);
    topPitch_=127-static_cast<int>(vertical_->getCurrentRangeStart());
    repaint();
}
void PatternRoll::resized(){sync();}
void PatternRoll::followTimeline(Tick first,double ticksPerPixel,int gutterWidth,Tick end,Tick patternLength){
    const auto zoom=baseTicksPerPixel/ticksPerPixel;
    if(timelineGutter_==gutterWidth&&left_==first&&zoom_==zoom&&timelineEnd_==end&&patternLength_==patternLength)return;
    if(!timelineGutter_){
        keyHeight_=11;
        resetPitchView(patternTopPitch);
    }
    timelineGutter_=gutterWidth;
    horizontal_.setVisible(false);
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
void PatternRoll::setInstrumentName(juce::String name){
    if(getDescription()==name)return;
    setDescription(name);
    repaint();
}
void PatternRoll::paintNoteSummary(juce::Graphics& g,juce::Rectangle<int> area,Tick first,double ticksPerPoint) const {
    int low=127,high=0;
    for(std::size_t i=0;i<pitches_.size();++i)if(visible(i)){
        low=std::min(low,*pitches_[i]);
        high=std::max(high,*pitches_[i]);
    }
    if(high<low||area.isEmpty())return;
    juce::Graphics::ScopedSaveState clip(g);
    g.reduceClipRegion(area);
    g.setColour(desktop::pianoRollNoteColour(false,noteColours_));
    for(std::size_t i=0;i<pitches_.size();++i)if(visible(i)){
        const auto& note=part_->notes[i];
        const auto start=dm::styleGridTime(part_->meter,note.grid)+note.offset-first;
        const auto x=area.getX()+start/ticksPerPoint;
        const auto y=high==low?area.getCentreY():
            area.getY()+2+(high-*pitches_[i])*std::max(0,area.getHeight()-5)/(high-low);
        g.drawHorizontalLine(y,static_cast<float>(x),static_cast<float>(x+note.duration/ticksPerPoint));
    }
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
void PatternRoll::scrollBarMoved(juce::ScrollBar* bar,double value) {
    if(bar==&horizontal_)left_=static_cast<Tick>(value);
    else topPitch_=127-static_cast<int>(value);
    repaint();
}
void PatternRoll::paint(juce::Graphics& output) {
#if PRODUCER_DESKTOP_RESKIA
    desktop::paintWithOptionalReskia(output, getLocalBounds(), "PRODUCER_RESKIA_EDITORS", "Pattern roll",
                                     [this](juce::Graphics& g) { paintRoll(g); });
#else
    paintRoll(output);
#endif
}

void PatternRoll::paintRoll(juce::Graphics& g) {
    g.fillAll(juce::Colour(motifTimeline_?0xffffffff:0xffc0c0c0));
    const bool producerGrid=timelineGutter_||stylePatternEditing_;
    const bool segmentGrid=timelineGutter_&&!stylePatternEditing_&&!motifTimeline_;
    g.setFont(juce::FontOptions(producerGrid?10.0f:12.0f));
    const auto grid=gridBounds();
    const bool active=stylePatternEditing_||(timelineGutter_&&timelineActive&&timelineActive());
    const auto whiteRow=active?0xffffffdc:0xfffafafa;
    const auto whiteKey=active?0xffffffdc:0xfffffee9;
    if(segmentGrid){
        g.setColour(juce::Colours::white);
        g.fillRect(grid);
        if(active)desktop::paintTimelineRowBackground(g,grid,true);
    }
    for(int y=grid.getY(),pitch=topPitch_;y<grid.getBottom()&&pitch>=0;y+=keyHeight_,--pitch) {
        const auto height=std::min(keyHeight_,grid.getBottom()-y);
        const bool black=sharp(pitch);
        const auto keyColour=producerGrid?(black?0xff000000:(segmentGrid?desktop::timelinePianoWhiteKeyColour:whiteKey))
            :(black?0xff333333:0xfffafafa);
        const auto rowColour=producerGrid?(black?0xffe4e3ef:whiteRow):(black?0xffdedede:0xfff7f7f7);
        g.setColour(juce::Colour(keyColour));g.fillRect(0,y,grid.getX(),height);
        if(!segmentGrid||black){
            g.setColour(juce::Colour(segmentGrid?desktop::timelinePianoSharpRowColour:rowColour));
            g.fillRect(grid.getX(),y,grid.getWidth(),height);
        }
        if(producerGrid){
            g.setColour(juce::Colours::black);
            g.fillRect(0,y,grid.getRight(),1);
        }else{
            g.setColour(juce::Colour(pitch%12==0?0xff999999:0xffd3d3d3));
            g.drawHorizontalLine(y,0,static_cast<float>(grid.getRight()));
        }
        if(height>=(segmentGrid?7:10)&&(pianoKeyLabel||pitch%12==0)) {
            const auto label=pianoKeyLabel?pianoKeyLabel(pitch):"C"+juce::String(pitch/12-(producerGrid?0:1));
            if(label.isEmpty())continue;
            juce::Graphics::ScopedSaveState style(g);
            if(segmentGrid)g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(),
                static_cast<float>(std::min(11,height)),juce::Font::plain));
            g.setColour(sharp(pitch)?juce::Colours::white:juce::Colours::black);
            const auto labelWidth=grid.getX()-6-(timelineGutter_?pitchRailWidth_:0)-
                (segmentGrid?desktop::timelineHeaderRuleWidth:0);
            g.drawText(label,3,y,labelWidth,height,juce::Justification::centredLeft);
        }
    }
    if(segmentGrid){
        g.setColour(juce::Colours::black);
        g.fillRect(grid.getX()-desktop::timelineHeaderRuleWidth,grid.getY(),
            desktop::timelineHeaderRuleWidth,grid.getHeight());
    }
    if(grid.isEmpty())return;
    if(!part_) {
        g.setColour(juce::Colours::black);
        g.drawText("Select a Part.",grid.reduced(10),juce::Justification::centred);
        return;
    }
    const auto right=time(static_cast<float>(grid.getRight()));
    const auto meter=part_->meter;
    const auto partLength=dm::stylePatternLength(meter,part_->measures);
    const desktop::PatternRepeats repeats{patternLength_,partLength,timelineEnd_.value_or(0)};
    const auto beat=music::clocksPerQuarter*4/meter.denominator,measure=beat*meter.beats;
    const auto floorBy=[](Tick value,Tick by){return value/by-(value%by<0?1:0);};
    {
        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion({grid.getX(),0,grid.getWidth(),grid.getBottom()});
        if(timelineGutter_&&!motifTimeline_&&timelineEnd_){
            g.setColour(juce::Colour(0xffd2d2d2));
            if(part_->extraBars.pickup)
                g.fillRect(x(-measure),static_cast<float>(grid.getY()),x(0)-x(-measure),static_cast<float>(grid.getHeight()));
            if(part_->extraBars.extension)
                g.fillRect(x(*timelineEnd_),static_cast<float>(grid.getY()),
                    x(*timelineEnd_+measure*part_->extraBars.extension)-x(*timelineEnd_),static_cast<float>(grid.getHeight()));
        }
        if(beat*zoom_/baseTicksPerPixel/meter.grids>=6) {
            const auto start=dm::nearestStyleGrid(meter,left_);
            const auto end=dm::nearestStyleGrid(meter,right);
            g.setColour(juce::Colour(producerGrid?desktop::timelineGridColour:0xffcccccc));
            for(auto gridLine=static_cast<Tick>(start);gridLine<=end;++gridLine)
                g.drawVerticalLine(static_cast<int>(x(dm::styleGridTime(meter,static_cast<std::int32_t>(gridLine)))),grid.getY(),static_cast<float>(grid.getBottom()));
        }
        for(auto at=floorBy(left_,beat)*beat;at<=right;at+=beat) {
            const bool bar=at%measure==0;
            const auto px=static_cast<int>(x(at));
            if(producerGrid){
                if(!segmentGrid||px!=grid.getX()||!bar)
                    desktop::drawTimelineBeatLine(g,px,bar?0:grid.getY(),grid.getBottom(),bar);
            }else{
                g.setColour(juce::Colour(bar?0xff777777:0xffaaaaaa));
                g.drawVerticalLine(px,bar?0.0f:static_cast<float>(grid.getY()),static_cast<float>(grid.getBottom()));
            }
            if(bar&&!timelineGutter_){
                g.setColour(juce::Colours::black);
                g.drawText(juce::String(static_cast<juce::int64>(floorBy(at,measure)+1)),px+3,0,36,rulerHeight,juce::Justification::centredLeft);
            }
        }
        const auto repeatStart=x(timelineGutter_&&patternLength_>0?std::min(patternLength_,partLength):partLength);
        if(timelineGutter_&&timelineEnd_)
            desktop::paintPatternRepeatBackground(g,{repeatStart,static_cast<float>(grid.getY()),
                std::min(static_cast<float>(grid.getRight()),x(*timelineEnd_))-repeatStart,static_cast<float>(grid.getHeight())});
        else if(repeatStart<grid.getRight()){
            g.setColour(stylePatternEditing_?juce::Colours::white:juce::Colour(0x33000000));
            g.fillRect(repeatStart,static_cast<float>(grid.getY()),grid.getRight()-repeatStart,static_cast<float>(grid.getHeight()));
        }
    }
    {
        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(grid);
        struct Edge {float x;int change;};
        std::array<std::vector<Edge>,128> noteEdges;
        std::vector<juce::Rectangle<float>> selectedBoxes;
        const auto drawNote=[&](juce::Rectangle<float> box,bool selected){
            g.setColour(desktop::pianoRollNoteColour(selected,noteColours_));
            g.fillRect(box);
        };
        const auto drawOccurrence=[&](juce::Rectangle<float> box,int pitch,bool selected,float actualEnd){
            if(!box.intersects(grid.toFloat()))return;
            if(timelineGutter_&&selected)selectedBoxes.push_back(box);
            else drawNote(box,selected);
            if(timelineGutter_){
                // Ignore the extra pixel width used to make short notes editable.
                const auto start=std::max(box.getX(),static_cast<float>(grid.getX()));
                const auto end=std::min(actualEnd,static_cast<float>(grid.getRight()));
                if(start<end){
                    auto& edges=noteEdges[pitch];
                    edges.push_back({start,1});
                    edges.push_back({end,-1});
                }
            }
        };
        for(std::size_t i=0;i<pitches_.size();++i)if(visible(i)){
            const auto edited=preview_.find(i);
            const auto note=edited==preview_.end()?DrawNote{part_->notes[i],*pitches_[i]}:edited->second;
            const auto box=bounds(note);
            const bool selected=selected_.contains(i);
            const auto gridTime=dm::styleGridTime(meter,note.value.grid);
            const auto at=gridTime+note.value.offset;
            drawOccurrence(box,note.pitch,selected,x(at+note.value.duration));
            repeats.visit(gridTime,at,note.value.duration,left_,right,[&](Tick base,Tick limit){
                const auto start=x(base+at);
                const auto end=x(std::min(base+at+note.value.duration,limit));
                drawOccurrence(box.withX(start).withWidth(std::min(std::max(5.0f,end-start),x(limit)-start)),
                    note.pitch,selected,end);
            });
        }
        if(timelineGutter_){
            g.setTiledImageFill(overlapHatch(),0,0,1.0f);
            for(auto pitch=0;pitch<static_cast<int>(noteEdges.size());++pitch){
                auto& edges=noteEdges[pitch];
                if(edges.size()<4)continue;
                std::ranges::sort(edges,[](const Edge& a,const Edge& b){
                    return a.x==b.x?a.change>b.change:a.x<b.x;
                });
                const auto y=static_cast<float>(grid.getY()+(topPitch_-pitch)*keyHeight_+2);
                int active=0;
                float overlapStart=0;
                for(const auto edge:edges){
                    const auto previous=active;
                    active+=edge.change;
                    if(previous<2&&active>=2)overlapStart=edge.x;
                    if(previous>=2&&active<2&&edge.x>overlapStart)
                        g.fillRect(overlapStart,y,edge.x-overlapStart,static_cast<float>(keyHeight_-4));
                }
            }
            for(const auto box:selectedBoxes)drawNote(box,true);
        }
        if(gesture_==Gesture::lasso){
            g.setColour(juce::Colour(0x283b75ad));g.fillRect(lasso_);
            g.setColour(juce::Colour(0xff456687));g.drawRect(lasso_,1);
        }
        const auto markerTime=insertionMarker?insertionMarker():std::nullopt;
        const auto markerGrid=markerTime?insertionGrid(*markerTime):std::nullopt;
        if(markerGrid){
            const auto tick=dm::styleGridTime(meter,*markerGrid);
            const auto next=dm::styleGridTime(meter,*markerGrid+1);
            const auto top=grid.getY()+(topPitch_-cursorPitch_)*keyHeight_+1;
            g.setColour(juce::Colour(0x40406e94));
            g.fillRect(x(tick),static_cast<float>(top),std::max(1.0f,x(next)-x(tick)),static_cast<float>(keyHeight_-2));
        }
        if(patternCursor_){
            g.setColour(juce::Colour(0xffbc2424));
            g.drawVerticalLine(juce::roundToInt(x(*patternCursor_)),
                static_cast<float>(grid.getY()),static_cast<float>(grid.getBottom()));
        }
        if(stylePlaybackPosition_){
            g.setColour(juce::Colour(0xffdc3333));
            g.drawVerticalLine(juce::roundToInt(x(*stylePlaybackPosition_)),
                static_cast<float>(grid.getY()),static_cast<float>(grid.getBottom()));
        }
    }
    if(motifTimeline_){
        g.setColour(juce::Colours::black);
        g.drawRect(getLocalBounds(),1);
        g.drawVerticalLine(grid.getRight(),0,static_cast<float>(grid.getBottom()));
    }
}
void PatternRoll::mouseDown(const juce::MouseEvent& event) {
    if(!part_||!gridBounds().toFloat().contains(event.position))return;
    grabKeyboardFocus();
    cursorPitch_=pitchAt(event.position.y);
    if(stylePatternEditing_)patternCursor_=time(event.position.x);
    if(moveTimelineCursor)moveTimelineCursor(time(event.position.x));
    const bool extend=event.mods.isShiftDown()||event.mods.isCommandDown()||event.mods.isCtrlDown();
    anchor_=event.position;anchorNote_=hit(event.position);
    gesture_=Gesture::none;originalNotes_.clear();preview_.clear();
    if(anchorNote_) {
        const auto index=*anchorNote_;
        if(event.mods.isPopupMenu()) {
            if(!selected_.contains(index))selectOnly(index);
            contextMenu(event.getScreenPosition());return;
        }
        if(extend&&selected_.contains(index)){selected_.erase(index);notify();return;}
        if(!extend&&!selected_.contains(index))selected_.clear();
        selected_.insert(index);
        gesture_=noteGesture(index,event.position.x);
        for(const auto id:selected_)originalNotes_.emplace(id,DrawNote{part_->notes[id],*pitches_[id]});
        notify(index);
    }else {
        if(!extend)selected_.clear();
        if(event.mods.isPopupMenu()){notify();contextMenu(event.getScreenPosition());return;}
        originalSelection_=selected_;lasso_={anchor_,anchor_};gesture_=Gesture::lasso;
        notify();
    }
}
void PatternRoll::mouseDoubleClick(const juce::MouseEvent& event) {
    if(!part_||!gridBounds().toFloat().contains(event.position)||event.mods.isPopupMenu())return;
    gesture_=Gesture::none;preview_.clear();
    if(const auto index=hit(event.position)) {
        selectOnly(*index);
        if(openProperties)openProperties();
        return;
    }
    insertNoteAt(time(event.position.x),pitchAt(event.position.y));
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
    grabKeyboardFocus();
    insertAtCursor(*patternCursor_);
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
        if(timelineGutter_)updateNoteCursor(getMouseXYRelative().toFloat());
    }
}
void PatternRoll::mouseDrag(const juce::MouseEvent& event) {
    if(!part_)return;
    if(gesture_==Gesture::lasso) {
        lasso_=juce::Rectangle<float>(anchor_,event.position).getIntersection(gridBounds().toFloat());
        selected_=originalSelection_;
        for(std::size_t i=0;i<pitches_.size();++i)
            if(visible(i)&&bounds({part_->notes[i],*pitches_[i]}).intersects(lasso_))selected_.insert(i);
        notify();return;
    }
    if(!anchorNote_||originalNotes_.empty()||event.getDistanceFromDragStart()<3)return;
    const bool resizeStart=gesture_==Gesture::resizeStart;
    if(gesture_!=Gesture::move&&gesture_!=Gesture::resizeEnd&&!resizeStart)return;
    const auto meter=part_->meter;
    const auto timeDelta=time(event.position.x)-time(anchor_.x);
    const auto& anchor=originalNotes_.at(*anchorNote_);
    const auto gridAt=dm::styleGridTime(meter,anchor.value.grid);
    const auto nextGrid=dm::nearestStyleGrid(meter,gridAt+timeDelta);
    auto shift=nextGrid-static_cast<Tick>(anchor.value.grid);
    const auto gridShift=dm::styleGridTime(meter,nextGrid)-gridAt;
    auto durationShift=event.mods.isAltDown()?timeDelta:gridShift;
    int pitchDelta=static_cast<int>(std::lround((anchor_.y-event.position.y)/keyHeight_));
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
void PatternRoll::mouseUp(const juce::MouseEvent&) {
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
void PatternRoll::mouseMove(const juce::MouseEvent& event) {
    updateNoteCursor(event.position);
}
void PatternRoll::mouseWheelMove(const juce::MouseEvent& event,const juce::MouseWheelDetails& wheel) {
    if(event.mods.isShiftDown()||std::abs(wheel.deltaX)>std::abs(wheel.deltaY)){
        if(timelineGutter_){juce::Component::mouseWheelMove(event,wheel);return;}
        const auto delta=wheel.deltaX!=0?wheel.deltaX:wheel.deltaY;
        left_-=static_cast<Tick>(std::lround(delta*1200/zoom_));
    }else topPitch_=std::clamp(topPitch_+static_cast<int>(std::lround(wheel.deltaY*18)),0,127);
    sync();
}
bool PatternRoll::keyPressed(const juce::KeyPress& key) {
    if(key.getKeyCode()==juce::KeyPress::escapeKey&&gesture_!=Gesture::none){
        if(gesture_==Gesture::lasso)selected_=originalSelection_;
        gesture_=Gesture::none;preview_.clear();notify();return true;
    }
    if(stylePatternEditing_&&(key==juce::KeyPress::insertKey||
        key==juce::KeyPress(juce::KeyPress::returnKey,juce::ModifierKeys::altModifier,0))){
        insertAtPatternCursor();
        return true;
    }
    if(key.getKeyCode()==juce::KeyPress::returnKey&&!selected_.empty()){if(openProperties)openProperties();return true;}
    if(timelineGutter_&&(key.getKeyCode()==juce::KeyPress::deleteKey||key.getKeyCode()==juce::KeyPress::backspaceKey)
        &&!selected_.empty()&&deleteSelected){
        deleteSelected();
        return true;
    }
    return false;
}
void PatternRoll::contextMenu(juce::Point<int> point) {
    if(showTimelineMenu){showTimelineMenu(point);return;}
    juce::PopupMenu menu;
    if(openProperties)menu.addItem(1,TRANS("Note Properties"),!selected_.empty());
    if(stylePatternEditing_)menu.addItem(4,TRANS("Insert Note"),canInsertAtPatternCursor());
    menu.addItem(2,TRANS("Select All"),part_&&!pitches_.empty());
    menu.addItem(3,TRANS("Delete"),!selected_.empty());
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
        [safe=juce::Component::SafePointer<PatternRoll>(this)](int selected){
            if(!safe)return;
            if(selected==1&&safe->openProperties)safe->openProperties();
            if(selected==2)safe->selectAll();
            if(selected==3&&safe->deleteSelected)safe->deleteSelected();
            if(selected==4)safe->insertAtPatternCursor();
        });
}
