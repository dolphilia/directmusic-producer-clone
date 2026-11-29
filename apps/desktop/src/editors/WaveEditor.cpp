#include "WaveEditor.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/IconAssets.h"
#include "../appearance/ReskiaRaster.h"
#include <producer/formats/container.h>
#include <algorithm>
#include <cmath>
#include <charconv>
#include <numbers>
#include <set>
namespace dm=producer::formats::directmusic;
namespace {
long long whole(const juce::String& text,long long low,long long high){const auto s=text.trim().toStdString();std::size_t n=0;long long v=0;try{v=std::stoll(s,&n);}catch(...){throw std::runtime_error("Enter a whole number");}if(n!=s.size()||v<low||v>high)throw std::runtime_error("Value outside allowed range");return v;}
long long whole(const juce::TextEditor& field,long long low,long long high){return whole(field.getText(),low,high);}
constexpr std::int64_t referencePerSecond=10000000;
constexpr std::array timeColumns{"Bar","Beat","Grid","Tick"};
constexpr std::array clockColumns{"Min","Sec","Grid","Ms"};

std::int64_t roundedScale(std::int64_t value,std::uint32_t numerator,std::uint32_t denominator) {
    const auto whole=value/denominator;
    const auto fraction=((value%denominator)*numerator+denominator/2)/denominator;
    if(whole>(INT64_MAX-fraction)/numerator)throw std::runtime_error("Time exceeds the supported range");
    return whole*numerator+fraction;
}

juce::String clockText(std::int64_t reference){
    const auto seconds=reference/referencePerSecond;
    return juce::String(seconds/3600)+":"+juce::String(seconds/60%60).paddedLeft('0',2)
        +":"+juce::String(seconds%60).paddedLeft('0',2)+"."
        +juce::String(reference%referencePerSecond).paddedLeft('0',7);
}

std::int64_t parseClock(const juce::String& text){
    if(!text.containsChar(':'))return whole(text,0,INT64_MAX);
    const auto parts=juce::StringArray::fromTokens(text.trim(),":","");
    if(parts.size()!=3)throw std::runtime_error("Use hours:minutes:seconds for Clock Time");
    const auto hours=whole(parts[0],0,INT64_MAX/(3600*referencePerSecond));
    const auto minutes=whole(parts[1],0,59);
    const auto second=parts[2].upToFirstOccurrenceOf(".",false,false);
    const auto seconds=whole(second,0,59);
    const auto fraction=parts[2].fromFirstOccurrenceOf(".",false,false);
    if(parts[2].containsChar('.')&&(fraction.isEmpty()||fraction.length()>7||!fraction.containsOnly("0123456789")))
        throw std::runtime_error("Clock Time accepts up to seven fractional digits");
    const auto remainder=(minutes*60+seconds)*referencePerSecond
        +(fraction.isEmpty()?0:whole(fraction.paddedRight('0',7),0,referencePerSecond-1));
    const auto base=hours*3600*referencePerSecond;
    if(base>INT64_MAX-remainder)throw std::runtime_error("Clock Time exceeds the supported range");
    return base+remainder;
}

using TimeParts=std::array<juce::String,4>;
TimeParts compactClockText(std::int64_t reference){
    const auto ms=reference/10000;
    return {juce::String(ms/60000),juce::String(ms/1000%60),{},juce::String(ms%1000)};
}

std::int64_t parseCompactClock(const TimeParts& parts){
    constexpr auto perMinute=60*referencePerSecond;
    const auto minutes=whole(parts[0],0,INT64_MAX/perMinute);
    const auto seconds=whole(parts[1],0,59);
    const auto millis=whole(parts[3],0,999);
    const auto remainder=seconds*referencePerSecond+millis*10000;
    const auto base=minutes*perMinute;
    if(base>INT64_MAX-remainder)throw std::runtime_error("Clock Time exceeds the supported range");
    return base+remainder;
}

class WavePropertiesTabLook final : public juce::LookAndFeel_V2 {
    int getTabButtonOverlap(int) override {return 0;}
    int getTabButtonBestWidth(juce::TabBarButton& button,int) override {
        const auto name=button.getButtonText();
        if(name=="Track Group Assignment")return 139;
        if(name=="Flags")return 48;
        if(name=="Wave Track"||name=="Wave Part")return 73;
        constexpr std::array widths{49,46,79,66};
        return widths.at(static_cast<std::size_t>(button.getIndex()));
    }
    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar&,juce::Graphics& output,int w,int h) override {
        const juce::Rectangle<int> edge{0, h - 1, w, 1};
        desktop::paintClassicControl(output, edge, "Wave property tab strip", [&](juce::Graphics& g) {
            g.setColour(juce::Colours::white);
            g.fillRect(edge);
        });
    }
    void drawTabButton(juce::TabBarButton& button,juce::Graphics& output,bool,bool down) override {
        const auto bounds=button.getLocalBounds().withTrimmedTop(button.isFrontTab()?0:2);
        desktop::paintClassicControl(output, bounds, "Wave property tabs", [&](juce::Graphics& g) {
            g.setColour(juce::Colour(down?0xffdddddd:0xffededed));
            g.fillRect(bounds);
            g.setColour(juce::Colours::white);
            g.fillRect(bounds.withHeight(1));
            g.fillRect(bounds.withWidth(1));
            g.setColour(juce::Colour(0xff858585));
            g.fillRect(bounds.withLeft(bounds.getRight()-1));
            g.setColour(juce::Colours::black);
            g.setFont(juce::FontOptions(12.0f));
            g.drawText(button.getButtonText(),bounds.reduced(4,0),juce::Justification::centred);
            if(button.hasKeyboardFocus(false))drawProducerFocusDots(g,bounds.reduced(2));
        });
    }
};

class WavePropertiesSliderLook final : public juce::LookAndFeel_V2 {
    int getSliderThumbRadius(juce::Slider&) override {return 4;}
    void drawLinearSlider(juce::Graphics& output,int x,int y,int w,int h,float value,float,float,
        juce::Slider::SliderStyle,juce::Slider& slider) override {
        const auto centre=y+h/2;
        const juce::Rectangle<int> track{x, y, w, h};
        const juce::Rectangle<int> thumb{juce::roundToInt(value)-2,centre-5,5,11};
        desktop::paintClassicControl(output, track.getUnion(thumb), "Wave property sliders", [&](juce::Graphics& g) {
            g.setColour(juce::Colour(0xff808080));
            g.fillRect(x,centre,w,1);
            g.setColour(juce::Colours::white);
            g.fillRect(x,centre+1,w,1);
            g.setColour(juce::Colour(0xffb8b8b8));
            g.fillRect(thumb);
            g.setColour(juce::Colours::white);
            g.fillRect(thumb.withWidth(1));
            g.setColour(juce::Colour(0xff707070));
            g.fillRect(thumb.withLeft(thumb.getRight()-1));
            if(slider.hasKeyboardFocus(false))drawProducerFocusDots(g,track);
        });
    }
};

juce::String performanceText(std::int64_t value,int digits){
    return juce::String(static_cast<double>(value)/100.0,digits);
}

std::int64_t readPerformance(const juce::TextEditor& field,std::int64_t min,std::int64_t max,bool decimal){
    if(!decimal)return whole(field,min,max);
    const auto text=field.getText().trim().toStdString();
    std::size_t used=0;
    double value;
    try{value=std::stod(text,&used);}
    catch(const std::exception&){throw std::runtime_error("Enter a decimal value");}
    if(used!=text.size()||!std::isfinite(value)||value<min/100.0||value>max/100.0)
        throw std::runtime_error("Value outside allowed range");
    return std::llround(value*100.0);
}
TimeParts musicalTimeText(const producer::music::MeterMap& meter,std::int64_t tick,bool distance){
    auto position=meter.gridPosition(tick);
    // Producer can express a position as a small signed offset from its grid.
    if(position.tick&&tick<INT64_MAX-3072){
        const auto next=meter.boundaryAtOrAfter(tick,producer::music::Pulse::grid);
        if(next>tick&&next-tick<position.tick){
            position=meter.gridPosition(next);
            position.tick=tick-next;
        }
    }
    const int zero=distance?1:0;
    return {juce::String(position.measure-zero),juce::String(position.beat-zero),
        juce::String(position.grid-zero),juce::String(position.tick)};
}
std::int64_t parseMusicalTime(const producer::music::MeterMap& meter,const TimeParts& parts,bool distance){
    const int zero=distance?1:0;
    const auto bar=whole(parts[0],distance?0:INT64_MIN,INT64_MAX-zero)+zero;
    const auto beat=static_cast<int>(whole(parts[1],1-zero,255-zero))+zero;
    const auto grid=static_cast<int>(whole(parts[2],1-zero,3072-zero))+zero;
    const auto anchor=meter.gridTime({bar,beat,grid,0});
    const auto tick=whole(parts[3],-3071,3071);
    if((tick<0&&anchor<INT64_MIN-tick)||(tick>0&&anchor>INT64_MAX-tick))
        throw std::runtime_error("Music Time exceeds the supported range");
    return anchor+tick;
}
juce::String timeText(const TimeParts& parts){
    return parts[0]+":"+parts[1]+":"+parts[2]+":"+parts[3];
}
std::uint32_t variationBits(const juce::TextEditor& field) {
    auto text=field.getText().trim().toStdString();
    if(text.starts_with("0x")||text.starts_with("0X"))text.erase(0,2);
    std::uint32_t mask=0;
    const auto result=std::from_chars(text.data(),text.data()+text.size(),mask,16);
    if(result.ec!=std::errc{}||result.ptr!=text.data()+text.size())
        throw std::runtime_error("Enter a hexadecimal variation mask (up to FFFFFFFF)");
    return mask;
}
void field(juce::Component& owner,juce::Label& label,juce::TextEditor& editor){owner.addAndMakeVisible(label);owner.addAndMakeVisible(editor);label.setFont(juce::FontOptions(12));editor.setFont(juce::FontOptions(12));editor.setColour(juce::TextEditor::textColourId,juce::Colours::black);editor.setSelectAllWhenFocused(true);}
}
class WaveEditor::Canvas final:public juce::Component {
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
    explicit Canvas(WaveEditor& o):owner(o){setTitle("Wave PCM frame selection");setWantsKeyboardFocus(true);}
    juce::Rectangle<int> area() const {
        auto bounds=getLocalBounds();
        if(owner.toolsVisible_)return bounds.reduced(8);
        return bounds.withWidth(static_cast<int>(std::min(static_cast<double>(bounds.getWidth()),
            std::ceil(owner.visibleFrames_/owner.framesPerPoint_))));
    }
    double scale() const {
        return owner.toolsVisible_?static_cast<double>(owner.visibleFrames_)/std::max(1,area().getWidth()):owner.framesPerPoint_;
    }
    void paint(juce::Graphics& output) override {
#if PRODUCER_DESKTOP_RESKIA
        desktop::paintWithOptionalReskia(output, getLocalBounds(), "PRODUCER_RESKIA_EDITORS", "Wave waveform",
            [this](juce::Graphics& g){paintWaveform(g);});
#else
        paintWaveform(output);
#endif
    }
    void paintWaveform(juce::Graphics& g) const {
        g.fillAll(juce::Colour(0xffeeeeee));
        const auto a=area();
        g.setColour(juce::Colours::white);g.fillRect(a);
        const auto count=owner.visibleFrames_;
        if(a.isEmpty()||!count)return;
        const auto first=owner.firstFrame_,end=first+count;
        const auto samplesPerPoint=scale();
        const auto xAt=[&](std::size_t frame){return a.getX()+static_cast<float>((frame-first)/samplesPerPoint);};
        const auto left=std::max(owner.begin_,first),right=std::min(owner.end_,end);
        if(owner.showSelection_&&left<right){
            g.setColour(juce::Colours::red);
            g.fillRect(xAt(left),static_cast<float>(a.getY()),xAt(right)-xAt(left),static_cast<float>(a.getHeight()));
        }
        const auto channels=owner.pcm_.right.empty()?1:2;
        g.setColour(juce::Colours::black);
        for(int channel=0;channel<channels;++channel){
            const auto& pcm=channel?owner.pcm_.right:owner.pcm_.left;
            const auto height=a.getHeight()/channels,centre=a.getY()+channel*height+height/2;
            const auto amplitude=std::max(0,height/2-3);
            g.drawHorizontalLine(centre,static_cast<float>(a.getX()),static_cast<float>(a.getRight()));
            if(!owner.toolsVisible_&&samplesPerPoint>=1){
                auto previous=static_cast<float>(centre-pcm[first]*amplitude);
                for(int x=1;x<a.getWidth();++x){
                    const auto frame=std::min(end-1,first+static_cast<std::size_t>(x*samplesPerPoint));
                    const auto next=static_cast<float>(centre-pcm[frame]*amplitude);
                    g.drawLine(static_cast<float>(x-1),previous,static_cast<float>(x),next);
                    previous=next;
                }
            }else if(count<=static_cast<std::size_t>(a.getWidth())){
                auto y=centre-pcm[first]*amplitude;
                for(std::size_t frame=first;frame<end;++frame){
                    const auto next=centre-pcm[frame]*amplitude;
                    if(frame>first)g.drawLine(xAt(frame-1),y,xAt(frame),next);
                    if(a.getWidth()/count>=3)g.fillEllipse(xAt(frame)-1,next-1,3,3);
                    y=next;
                }
            }else{
                for(int x=0;x<a.getWidth();++x){
                    const auto begin=first+std::size_t(x)*count/a.getWidth();
                    const auto stop=first+std::size_t(x+1)*count/a.getWidth();
                    const auto [low,high]=std::minmax_element(pcm.begin()+begin,pcm.begin()+stop);
                    g.drawVerticalLine(a.getX()+x,centre-*high*amplitude,centre-*low*amplitude+1);
                }
            }
        }
        const auto marker=[&](std::size_t frame,juce::Colour colour){
            if(frame<first||frame>end)return;
            g.setColour(colour);
            const int x=std::min(a.getRight()-1,static_cast<int>(xAt(frame)));
            g.drawVerticalLine(x,static_cast<float>(a.getY()),static_cast<float>(a.getBottom()));
        };
        const auto& loop=loopDrag_&&loopDrag_->revision==owner.document->revision()?loopDrag_->preview:owner.sample_;
        if(loop.loopLength){
            marker(loop.loopStart,loopColour(LoopEdge::start));
            marker(std::size_t(loop.loopStart)+loop.loopLength,loopColour(LoopEdge::end));
        }else if(!owner.toolsVisible_){
            const auto edge=[&](std::size_t frame,juce::Colour colour){
                if(frame<first||frame>end)return;
                g.setColour(colour);
                const auto x=std::min(static_cast<float>(a.getRight()-1),xAt(frame));
                constexpr float dashes[]{2.f,2.f};
                g.drawDashedLine({x,0,x,static_cast<float>(a.getBottom())},dashes,2);
            };
            edge(0,juce::Colour(0xff19752d));
            edge(owner.info_.frames,juce::Colour(0xff193da2));
        }
        if(owner.page_.getSelectedId()==2)marker(owner.insertion_,juce::Colour(0xff404040));
        else if(!owner.showSelection_&&(owner.insertion_!=0||owner.showCursorStatus_))marker(owner.insertion_,juce::Colours::red);
        if(owner.playbackFrame_)marker(*owner.playbackFrame_,juce::Colours::black);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if(!owner.valid_||!owner.info_.frames||!area().contains(e.getPosition()))return;
        if(e.mods.isPopupMenu()){owner.showLoopTools(*this,e.getScreenPosition());return;}
        grabKeyboardFocus();
        if(const auto edge=loopEdgeAt(e.position)){
            const auto bounds=area();
            auto origin=static_cast<float>(bounds.getX());
            if(owner.toolsVisible_){
                const auto frame=*edge==LoopEdge::start?owner.sample_.loopStart:
                    std::size_t(owner.sample_.loopStart)+owner.sample_.loopLength;
                origin+=e.position.x-loopMarkerX(frame,bounds);
            }
            loopDrag_=LoopDrag{*edge,e.position.x,origin,scale(),
                owner.firstFrame_,owner.document->revision(),owner.sample_};
            updateLoopCursor(edge);
            return;
        }
        drag_=frame(e.x);
        owner.setPcmSelection(*drag_,*drag_,*drag_);
    }
    void mouseMove(const juce::MouseEvent& e) override {updateLoopCursor(loopEdgeAt(e.position));}
    void mouseExit(const juce::MouseEvent&) override {if(!loopDrag_)updateLoopCursor(std::nullopt);}
    void mouseDrag(const juce::MouseEvent& e) override{
        if(loopDrag_)previewLoop(e.position.x);
        else if(drag_&&owner.info_.frames)select(e.x);
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if(loopDrag_){
            if(e.mouseWasDraggedSinceMouseDown())previewLoop(e.position.x);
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
            updateLoopCursor(loopEdgeAt(e.position));
            return;
        }
        if(!drag_)return;
        if(!owner.valid_||!owner.info_.frames){drag_.reset();return;}
        if(e.mouseWasDraggedSinceMouseDown()){
            if(owner.selectionLengthLocked_){
                const auto cursor=frame(e.x);
                owner.setPcmSelection(cursor,cursor,cursor,true);
            }else{
                select(e.x);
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
    bool keyPressed(const juce::KeyPress& key) override {
        if(key.getKeyCode()==juce::KeyPress::escapeKey&&loopDrag_){
            loopDrag_.reset();
            showLoopPreview(owner.sample_);
            updateLoopCursor(loopEdgeAt(getMouseXYRelative().toFloat()));
            return true;
        }
        if(key.getKeyCode()==juce::KeyPress::F10Key&&key.getModifiers().isShiftDown()){
            owner.showLoopTools(*this);return true;
        }
        return false;
    }
private:
    WaveEditor& owner;std::optional<std::size_t> drag_;
    std::optional<LoopDrag> loopDrag_;
    static juce::Colour loopColour(LoopEdge edge){
        return juce::Colour(edge==LoopEdge::start?0xff19752d:0xff193da2);
    }
    int loopMarkerX(std::size_t frame,juce::Rectangle<int> bounds) const {
        return std::min(bounds.getRight()-1,bounds.getX()+static_cast<int>((frame-owner.firstFrame_)/scale()));
    }
    std::optional<LoopEdge> loopEdgeAt(juce::Point<float> position) const {
        const auto bounds=area();
        if(!owner.sample_.loopLength||!owner.visibleFrames_||!bounds.toFloat().contains(position))return {};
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
    void updateLoopCursor(std::optional<LoopEdge> edge){
        static const auto start = desktop::createIconCursor("wave-loop-start", {20, 20}, {10, 10});
        static const auto end = desktop::createIconCursor("wave-loop-end", {20, 20}, {10, 10});
        setMouseCursor(edge?(*edge==LoopEdge::start?start:end):juce::MouseCursor::NormalCursor);
        setDescription(edge?(*edge==LoopEdge::start?"Resize loop start":"Resize loop end"):juce::String{});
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
        const auto pixels=std::clamp(x-a.getX(),0,a.getWidth());
        return owner.firstFrame_+std::min(owner.visibleFrames_-1,static_cast<std::size_t>(pixels*scale()));
    }
    void select(int x){const auto at=frame(x),anchor=std::min(*drag_,owner.info_.frames-1);owner.setPcmSelection(std::min(anchor,at),std::max(anchor,at)+1,anchor);}
};
WaveEditor::WaveEditor(std::shared_ptr<producer::project::Document> source,bool snapToZero)
    :DocumentEditor(std::move(source)),snapToZero_(snapToZero),canvas_(std::make_unique<Canvas>(*this)){
    for(auto* c:std::initializer_list<juce::Component*>{&page_,&notice_,&tone_,&apply_,&trim_,&scale_,&play_,&stop_,&insert_,&export_,&zoomIn_,&zoomOut_,&fit_,&setLoop_,&loopTools_,&streaming_,&visibleRange_,&scroll_,canvas_.get()})addAndMakeVisible(c);
    for(auto& button:pcmButtons_)addChildComponent(button);
    addChildComponent(tools_);
    tools_.onClick=[this]{showTools(false);};
    zoomIn_.setTitle("Zoom waveform in");zoomIn_.setTooltip("Zoom waveform in");zoomIn_.onClick=[this]{zoom(true);};
    zoomOut_.setTitle("Zoom waveform out");zoomOut_.setTooltip("Zoom waveform out");zoomOut_.onClick=[this]{zoom(false);};
    fit_.setTitle("Fit waveform");fit_.onClick=[this]{setViewport(0,info_.frames);};
    setLoop_.onClick=[this]{editLoopFromSelection(false);};
    loopTools_.onClick=[this]{showLoopTools(loopTools_);};
    streaming_.onClick=[this]{editStreaming();};
    visibleRange_.setFont(juce::FontOptions(12));
    scroll_.setTitle("Waveform horizontal scroll");scroll_.setAutoHide(false);scroll_.addListener(this);
    page_.setTitle("Wave property page");page_.addItemList({"Sample / Loop","PCM Edit"},1);page_.setSelectedId(1,juce::dontSendNotification);page_.onChange=[this]{configure();};
    for(std::size_t i=0;i<fields_.size();++i){
        field(*this,labels_[i],fields_[i]);
        useReskiaTextEditor(fields_[i], "Wave sample and PCM fields");
        fields_[i].onReturnKey=[this,i]{if(page_.getSelectedId()==1)applySample();else if(i==2)scale();else fields_[i].giveAwayKeyboardFocus();};
        fields_[i].onEscapeKey=[this]{configure();};
        fields_[i].onTextChange=[this,i]{if(!configuring_&&page_.getSelectedId()==2){try{if(i==3){insertion_=pcmInsertion();canvas_->repaint();}else if(i<2)selection();}catch(...){}}};
    }
    tone_.onClick=[this]{change("Generate Wave Tone",[&](auto& root){for(const auto* id:{"PEAK","levl"})if(root.find(id))throw std::runtime_error("Tone generation cannot rebuild peak metadata");auto& data=root.find("data")->data;for(std::size_t i=0;i<info_.frames;++i){const auto v=.5*std::sin(i*440*2*std::numbers::pi/info_.sampleRate);for(unsigned ch=0;ch<info_.channels;++ch){const auto at=i*info_.blockAlign+ch*(info_.bits/8);if(info_.bits==8)data[at]=static_cast<std::uint8_t>(std::lround(v*128)+128);else producer::formats::put16(data,at,static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(v*32768))));}}});};
    apply_.onClick=[this]{applySample();};trim_.onClick=[this]{trim();};scale_.onClick=[this]{scale();};
    play_.onClick=[this]{try{if(page_.getSelectedId()==2)selection();if(audition)audition(desktop::auditionWave(document->root(),begin_,end_,page_.getSelectedId()==1&&begin_==0&&end_==info_.frames));}catch(const std::exception& e){if(failure)failure(e.what());}};
    stop_.onClick=[this]{if(stopAudition)stopAudition();};insert_.onClick=[this]{try{if(page_.getSelectedId()==2)selection();if(insertInPrimary)insertInPrimary(begin_,end_);}catch(const std::exception& e){if(failure)failure(e.what());}};export_.onClick=[this]{exportPcm();};setSize(760,500);refreshDocument();
}
WaveEditor::~WaveEditor(){scroll_.removeListener(this);}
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
    }catch(const std::exception& e){valid_=false;info_={};pcm_={};sample_={};notice_.setText(e.what(),juce::dontSendNotification);}
    if(!wasValid||(toolsVisible_&&visibleFrames_==previousFrames))setViewport(0,info_.frames);
    else setViewport(firstFrame_,visibleFrames_);
    setName(title());configure();
}
void WaveEditor::configure(){configuring_=true;used_=0;const auto add=[&](const char* label,const juce::String& value){const auto n=static_cast<std::size_t>(used_++);labels_[n].setText(label,juce::dontSendNotification);fields_[n].setTitle(label);fields_[n].setText(value,juce::dontSendNotification);};const bool sample=page_.getSelectedId()==1;
    if(valid_){if(sample){const auto& r=sample_;add("Name",document->name());add("Root key",juce::String(r.unityNote));add("Fine tune (cents)",juce::String(r.fineTune));add("Loop start (frames)",juce::String(r.loopStart));add("Loop length (frames)",juce::String(r.loopLength));}else{add("Selection start (frame)",juce::String(static_cast<juce::int64>(begin_)));add("Selection end (exclusive)",juce::String(static_cast<juce::int64>(end_)));add("PCM volume (%)","100");add("Insert at (frame)",juce::String(static_cast<juce::int64>(insertion_)));}
        notice_.setText(juce::String(info_.channels)+" channels  "+juce::String(info_.sampleRate)+" Hz  "+juce::String(info_.bits)+" bit  "+juce::String(static_cast<juce::int64>(info_.frames))+" frames. Drag to select; sample loops and Segment loops are separate.",juce::dontSendNotification);}
    for(std::size_t i=0;i<fields_.size();++i){labels_[i].setVisible(i<static_cast<std::size_t>(used_));fields_[i].setVisible(i<static_cast<std::size_t>(used_));}
    apply_.setVisible(sample);setLoop_.setVisible(sample);trim_.setVisible(!sample);scale_.setVisible(!sample);
    streaming_.setVisible(sample);streaming_.setEnabled(valid_);
    for(auto& button:pcmButtons_)button.setVisible(!sample);
    for(auto* button:{&tone_,&trim_,&scale_,&play_,&insert_,&export_})button->setEnabled(valid_&&info_.frames>0);
    setLoop_.setEnabled(valid_&&begin_<end_);
    loopTools_.setEnabled(valid_);
    apply_.setEnabled(valid_);configuring_=false;notice_.setTooltip(notice_.getText());canvas_->repaint();
    for(auto* control:std::initializer_list<juce::Component*>{&page_,&notice_,&tone_,&play_,&stop_,&insert_,&export_,&loopTools_,&fit_,&visibleRange_,&tools_})
        control->setVisible(toolsVisible_);
    if(!toolsVisible_){
        for(auto* control:std::initializer_list<juce::Component*>{&apply_,&trim_,&scale_,&setLoop_,&streaming_})control->setVisible(false);
        for(auto& button:pcmButtons_)button.setVisible(false);
        for(auto& label:labels_)label.setVisible(false);
        for(auto& editor:fields_)editor.setVisible(false);
    }
    resized();
}
void WaveEditor::showTools(bool visible){
    toolsVisible_=visible;
    if(!visible)page_.setSelectedId(1,juce::dontSendNotification);
    configure();
    if(visible)setViewport(0,info_.frames);
}
void WaveEditor::editSample(const dm::Region& sample,std::optional<std::uint32_t> options){
    change("Wave Sample / Loop",[&](auto& root){dm::setPcmWaveSample(root,sample,options);});
}
void WaveEditor::setPlaybackFrame(std::optional<std::size_t> frame){
    if(playbackFrame_==frame)return;
    playbackFrame_=frame;
    canvas_->repaint();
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
    return {static_cast<std::size_t>(whole(fields_[0],0,frames)),static_cast<std::size_t>(whole(fields_[1],0,frames))};
}
std::pair<std::size_t,std::size_t> WaveEditor::loopSelection() const {
    return page_.getSelectedId()==2?pcmSelection():std::pair{begin_,end_};
}
std::size_t WaveEditor::snapFrame(std::size_t frame) const {
    if(!snapToZero_||frame==0||frame==info_.frames)return frame;
    return dm::nearestPcmZeroFrame(document->root(),frame);
}
std::pair<std::size_t,std::size_t> WaveEditor::snapSelection(std::pair<std::size_t,std::size_t> range) const {
    const auto start=snapFrame(range.first);
    return {start,range.first==range.second?start:snapFrame(range.second)};
}
std::size_t WaveEditor::pcmInsertion() const{return static_cast<std::size_t>(whole(fields_[3],0,static_cast<long long>(info_.frames)));}
void WaveEditor::setPcmSelection(std::size_t begin,std::size_t end,std::size_t insertion,bool showCursorStatus){
    begin_=begin;end_=end;insertion_=insertion;
    showSelection_=begin<end;
    showCursorStatus_=showCursorStatus;
    setLoop_.setEnabled(valid_&&begin_<end_);
    if(page_.getSelectedId()==2){
        fields_[0].setText(juce::String(static_cast<juce::int64>(begin_)),juce::dontSendNotification);
        fields_[1].setText(juce::String(static_cast<juce::int64>(end_)),juce::dontSendNotification);
        fields_[3].setText(juce::String(static_cast<juce::int64>(insertion_)),juce::dontSendNotification);
    }
    canvas_->repaint();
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
    scroll_.setRangeLimits(0,static_cast<double>(std::max<std::size_t>(1,capacity+limit)));
    scroll_.setCurrentRange(static_cast<double>(firstFrame_),static_cast<double>(capacity),juce::dontSendNotification);
    scroll_.setSingleStepSize(static_cast<double>(std::max(std::size_t(1),visibleFrames_/10)));
    const bool scrollable=limit!=0;
    zoomIn_.setEnabled(canZoom(true));zoomOut_.setEnabled(canZoom(false));fit_.setEnabled(scrollable);
    scroll_.setEnabled(scrollable);
    visibleRange_.setText("Frames "+juce::String(static_cast<juce::int64>(firstFrame_))+"–"+juce::String(static_cast<juce::int64>(firstFrame_+visibleFrames_)),juce::dontSendNotification);
    canvas_->repaint();
}
std::size_t WaveEditor::viewportCapacity() const {
    return static_cast<std::size_t>(std::ceil(std::max(1,canvas_->getWidth())*framesPerPoint_));
}
std::size_t WaveEditor::viewportLimit() const {
    if(toolsVisible_)return info_.frames-visibleFrames_;
    const auto framesPerScreenPoint=framesPerPoint_;
    // The Wave scroll range includes 100 points after the last sample.
    const auto contentPoints=std::floor(info_.frames/framesPerScreenPoint);
    const auto excess=std::max(0.0,contentPoints+100-scroll_.getWidth());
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
void WaveEditor::scrollBarMoved(juce::ScrollBar*,double start){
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
void WaveEditor::showLoopTools(juce::Component& target,std::optional<juce::Point<int>> screenPosition){
    if(!valid_)return;
    bool hasRange=false,hasCandidate=false;
    try{
        const auto [begin,end]=loopSelection();
        hasRange=begin<end&&(toolsVisible_||hasSelection());
        hasCandidate=sample_.loopLength&&(!toolsVisible_||(hasRange&&end>sample_.loopStart));
    }catch(const std::exception&){}
    juce::PopupMenu menu;
    static ProducerMenuLook look{313,ProducerMenuLook::Scope::popupAndSubmenus};
    menu.setLookAndFeel(&look);
    menu.addItem(1,TRANS("Snap To Zero"),true,snapToZero_);
    menu.addSeparator();
    if(commands_)menu.addCommandItem(commands_,editSelectAll);
    menu.addItem(2,TRANS("Set Loop From Selection"),hasRange);
    menu.addItem(3,TRANS("Find Best Loop End From Selection"),hasCandidate);
    menu.addSeparator();
    if(commands_){menu.addCommandItem(commands_,editCut);menu.addCommandItem(commands_,editCopy);}
    menu.addItem(4,TRANS("Clone Loop"),sample_.loopLength!=0);
    if(commands_){menu.addCommandItem(commands_,editPaste);menu.addCommandItem(commands_,editDelete);}
    menu.addItem(5,TRANS("Clear Sample Loop"),sample_.loopLength!=0);
    menu.addSeparator();
    juce::PopupMenu::Item properties(TRANS("Properties"));
    properties.itemID=7;
    properties.isEnabled=bool(showProperties);
    properties.shortcutKeyDescription="F11";
    menu.addItem(std::move(properties));
    menu.addItem(6,toolsVisible_?"Hide Wave Tools":"Wave Tools...");
    auto options=juce::PopupMenu::Options().withTargetComponent(&target)
        .withParentComponent(getTopLevelComponent()).withMaximumNumColumns(1);
    if(screenPosition)options=options.withTargetScreenArea({screenPosition->x,screenPosition->y,1,1});
    menu.showMenuAsync(options,
        [safe=juce::Component::SafePointer<WaveEditor>(this)](int action){
            if(!safe)return;
            switch(action){
                case 1:
                    safe->snapToZero_=!safe->snapToZero_;
                    if(safe->snapToZeroChanged)safe->snapToZeroChanged(safe->snapToZero_);
                    break;
                case 2:safe->editLoopFromSelection(false);break;
                case 3:safe->findBestLoopEnd();break;
                case 4:safe->cloneLoop();break;
                case 5:safe->editLoopFromSelection(true);break;
                case 6:safe->showTools(!safe->toolsVisible_);break;
                case 7:if(safe->showProperties)safe->showProperties();break;
                default:break;
            }
        });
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
        streamingDialog_=std::make_unique<AppOwnedAlertWindow>("Wave Streaming","Set how this Wave is loaded for playback.",
                                                             juce::MessageBoxIconType::NoIcon,this);
        auto* window=streamingDialog_.get();
        window->setLookAndFeel(&getLookAndFeel());
        window->addComboBox("mode",{"Static","Streaming"},"Playback");
        window->getComboBoxComponent("mode")->setSelectedId(settings.enabled?2:1);
        window->addTextEditor("ahead",juce::String(settings.readAhead),"Read-ahead (100 ns)");
        window->addComboBox("preroll",{"Preload audio","Load on demand"},"Preroll");
        window->getComboBoxComponent("preroll")->setSelectedId(settings.noPreroll?2:1);
        window->addButton("Apply",1,juce::KeyPress(juce::KeyPress::returnKey));
        window->addButton("Cancel",0,juce::KeyPress(juce::KeyPress::escapeKey));
        window->enterModalState(true,juce::ModalCallbackFunction::create(
            [safe=juce::Component::SafePointer<WaveEditor>(this),
             dialog=juce::Component::SafePointer<juce::AlertWindow>(window)](int result){
                if(dialog)dialog->setVisible(false);
                if(!safe||!dialog||result!=1)return;
                try{
                    safe->setStreaming({whole(*dialog->getTextEditor("ahead"),0,INT64_MAX),
                        dialog->getComboBoxComponent("mode")->getSelectedId()==2,
                        dialog->getComboBoxComponent("preroll")->getSelectedId()==2});
                }catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}
            }),false);
    }catch(const std::exception& e){if(failure)failure(e.what());}
}
void WaveEditor::bindPcmCommands(juce::ApplicationCommandManager& manager){
    commands_=&manager;
    const int commands[]{editCut,editCopy,editPaste,editDelete};
    for(std::size_t i=0;i<pcmButtons_.size();++i)pcmButtons_[i].setCommandToTrigger(&manager,commands[i],true);
}
bool WaveEditor::canPcmCommand(int id,const EditorClipboard& clipboard) const {
    if(!valid_||(toolsVisible_&&page_.getSelectedId()!=2))return false;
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
void WaveEditor::applySample(){change("Wave Sample / Loop",[&](auto& root){auto r=dm::waveParameters(root);r.unityNote=static_cast<std::uint16_t>(whole(fields_[1],0,127));r.fineTune=static_cast<std::int16_t>(whole(fields_[2],-12000,12000));r.loopStart=static_cast<std::uint32_t>(whole(fields_[3],0,UINT32_MAX));r.loopLength=static_cast<std::uint32_t>(whole(fields_[4],0,UINT32_MAX));dm::setPcmWaveSample(root,r);const auto name=fields_[0].getText().trim().toStdString();if(name.empty())throw std::runtime_error("Name must not be empty");dm::setDocumentName(root,name);});}
void WaveEditor::trim(){change("Trim Wave PCM",[&](auto& root){selection();dm::trimPcmWave(root,begin_,end_);});}
void WaveEditor::scale(){change("Scale Wave PCM",[&](auto& root){dm::scalePcmWave(root,static_cast<unsigned>(whole(fields_[2],0,400)));});}
void WaveEditor::exportPcm(){try{if(page_.getSelectedId()==2)selection();const auto output=dm::copyPcmFrames(document->root(),begin_,end_).encode();const auto folder=document->path().empty()?juce::File::getSpecialLocation(juce::File::userDocumentsDirectory):juce::File(document->path().string()).getParentDirectory();chooser_=std::make_unique<juce::FileChooser>("Export selected PCM frames",folder.getChildFile(document->name()+".wav"),"*.wav");chooser_->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,[safe=juce::Component::SafePointer<WaveEditor>(this),output](const auto& chooser){if(!safe||chooser.getResult()==juce::File{})return;try{producer::formats::writeFileAtomic(chooser.getResult().withFileExtension(".wav").getFullPathName().toStdString(),output);}catch(const std::exception& e){if(safe->failure)safe->failure(e.what());}});}catch(const std::exception& e){if(failure)failure(e.what());}}
void WaveEditor::paint(juce::Graphics& output){
    desktop::paintEditorRegion(output,getLocalBounds(),"Wave editor background",[](juce::Graphics& g){
        g.fillAll(juce::Colour(0xffc0c0c0));
    });
}
void WaveEditor::resized(){
    if(!toolsVisible_){
        const auto bottom=std::max(0,getHeight()-17);
        canvas_->setBounds(0,0,getWidth(),bottom);
        scroll_.setBounds(0,bottom,std::max(0,getWidth()-36),17);
        zoomOut_.setBounds(getWidth()-36,bottom,18,17);
        zoomIn_.setBounds(getWidth()-18,bottom,18,17);
        setViewport(firstFrame_,viewportCapacity());
        return;
    }
    const int toolsX=getWidth()<450?166:212;
    page_.setBounds(6,4,toolsX-12,24);
    loopTools_.setBounds(toolsX,4,106,24);
    zoomOut_.setBounds(toolsX+112,4,32,24);zoomIn_.setBounds(toolsX+148,4,32,24);fit_.setBounds(toolsX+184,4,43,24);
    visibleRange_.setBounds(toolsX+232,4,std::max(1,getWidth()-toolsX-238),24);
    int x=6;
    for(auto* b:{&tone_,&play_,&stop_,&insert_,&export_}){
        const int w=b==&insert_?130:b==&tone_?120:b==&export_?120:76;
        b->setBounds(x,34,w,24);x+=w+4;
    }
    apply_.setBounds(6,66,140,24);setLoop_.setBounds(152,66,172,24);
    streaming_.setBounds(330,66,110,24);
    trim_.setBounds(6,66,140,24);scale_.setBounds(152,66,100,24);
    const bool wrap=page_.getSelectedId()==2&&getWidth()<532;
    x=wrap?6:258;
    for(auto& button:pcmButtons_){button.setBounds(x,wrap?98:66,64,24);x+=68;}
    const int top=wrap?132:100;
    tools_.setBounds(6,top+245,148,24);
    for(int i=0;i<used_;++i){labels_[static_cast<std::size_t>(i)].setBounds(6,top+4+i*48,230,18);fields_[static_cast<std::size_t>(i)].setBounds(6,top+22+i*48,230,24);}
    canvas_->setBounds(245,top,std::max(1,getWidth()-249),std::max(1,getHeight()-top-54));
    scroll_.setBounds(253,getHeight()-52,std::max(1,getWidth()-265),16);
    notice_.setBounds(6,getHeight()-30,getWidth()-12,26);
}

class WaveTrackEditor::TimeField final : public juce::Component {
public:
    enum class Display { preciseClock,compactClock,music };
    explicit TimeField(juce::String title,bool beatOnly=false):title_(std::move(title)),beatOnly_(beatOnly){
        for(std::size_t i=0;i<edits_.size();++i){
            auto& edit=edits_[i];
            addAndMakeVisible(edit);
            edit.setFont(juce::FontOptions(12));
            edit.setColour(juce::TextEditor::textColourId,juce::Colours::black);
            edit.setSelectAllWhenFocused(true);
            edit.onTextChange=[this]{if(edited)edited();};
            edit.onReturnKey=[this]{if(apply)apply();};
            edit.onEscapeKey=[this]{if(revert)revert();};
            auto& more=more_[i];auto& less=less_[i];
            for(auto* button:{&more,&less}){
                addChildComponent(*button);
                button->setWantsKeyboardFocus(false);
                button->setMouseClickGrabsKeyboardFocus(false);
            }
            more.onClick=[this,i]{step(i,1);};
            less.onClick=[this,i]{step(i,-1);};
        }
    }
    void show(std::int64_t native,TimeParts display,Display mode){
        native_=native;display_=std::move(display);mode_=mode;
        for(std::size_t i=0;i<edits_.size();++i){
            const auto column=mode_==Display::music?timeColumns[i]:clockColumns[i];
            edits_[i].setTitle(title_+(mode_==Display::preciseClock?" (h:mm:ss)":" "+juce::String(column)));
            edits_[i].setText(display_[i],false);
            edits_[i].setDescription(display_[i]);
            const bool visible=beatOnly_?i<2:mode_!=Display::preciseClock||i==0;
            edits_[i].setVisible(visible);
            more_[i].setTitle("Increase "+edits_[i].getTitle());
            less_[i].setTitle("Decrease "+edits_[i].getTitle());
            more_[i].setVisible(visible&&hasSpins());
            less_[i].setVisible(visible&&hasSpins());
        }
        enablementChanged();
        resized();
    }
    TimeParts input() const {
        TimeParts result;
        for(std::size_t i=0;i<edits_.size();++i)result[i]=edits_[i].getText();
        return result;
    }
    std::optional<std::int64_t> untouched(const TimeParts& input) const {
        // Several source frames can share one displayed music tick.
        if(input==display_)return native_;
        return std::nullopt;
    }
    void resized() override {
        auto area=getLocalBounds();
        if(mode_==Display::preciseClock){edits_[0].setBounds(area);return;}
        const auto count=beatOnly_?2:edits_.size();
        for(std::size_t i=0;i<count;++i){
            const auto width=area.getWidth()/static_cast<int>(count-i);
            auto cell=area.removeFromLeft(width).withTrimmedRight(i+1==count?0:4);
            if(hasSpins()){
                auto spins=cell.removeFromRight(12);
                more_[i].setBounds(spins.removeFromTop(spins.getHeight()/2));
                less_[i].setBounds(spins);
            }
            edits_[i].setBounds(cell);
        }
    }
    void enablementChanged() override {
        for(std::size_t i=0;i<edits_.size();++i){
            auto& edit=edits_[i];
            const auto enabled=isEnabled()&&(mode_!=Display::compactClock||i!=2);
            edit.setEnabled(mode_!=Display::compactClock||i!=2);
            more_[i].setEnabled(mode_!=Display::compactClock||i!=2);
            less_[i].setEnabled(mode_!=Display::compactClock||i!=2);
            edit.setColour(juce::TextEditor::backgroundColourId,juce::Colour(enabled?0xffffffff:0xffdedede));
            edit.setColour(juce::TextEditor::textColourId,juce::Colour(enabled?0xff000000:0xff646464));
            edit.applyColourToAllText(edit.findColour(juce::TextEditor::textColourId),true);
            edit.invalidateAccessibilityHandler();
        }
    }
    std::function<void()> edited,apply,revert;
    bool applyOnTab=false;
    std::function<TimeParts(const TimeParts&,std::size_t,int)> stepMusic;
private:
    bool keyPressed(const juce::KeyPress& key) override {
        if(applyOnTab&&mode_==Display::music&&key.isKeyCode(juce::KeyPress::tabKey)&&input()!=display_){
            juce::Component::SafePointer<TimeField> field(this);
            juce::MessageManager::callAsync([field]{if(field&&field->apply)field->apply();});
        }
        return false;
    }
    bool hasSpins() const {
        return mode_==Display::compactClock||(mode_==Display::music&&bool(stepMusic));
    }
    void step(std::size_t i,int direction){
        try{
            TimeParts next;
            if(mode_==Display::music){
                next=stepMusic(input(),i,direction);
            }else{
                constexpr std::array<std::int64_t,4> units{600000000,10000000,0,10000};
                const auto visibleValue=parseCompactClock(input());
                const auto delta=units[i]*direction;
                if(delta>0&&visibleValue>INT64_MAX-delta)return;
                next=compactClockText(std::max<std::int64_t>(0,visibleValue+delta));
            }
            if(next==input())return;
            for(std::size_t j=0;j<edits_.size();++j){
                edits_[j].setText(next[j],false);
                edits_[j].setDescription(next[j]);
            }
            if(edited)edited();
            if(mode_==Display::music&&apply){
                juce::Component::SafePointer<TimeField> field(this);
                apply();
                if(field&&field->edits_[i].isShowing()&&field->edits_[i].isEnabled()){
                    field->edits_[i].grabKeyboardFocus();
                    field->edits_[i].selectAll();
                }
            }
        }catch(const std::exception&){}
    }
    juce::String title_;
    const bool beatOnly_;
    std::array<ProducerInsetTextEditor,4> edits_;
    std::array<ProducerSpinButton,4> more_{ProducerSpinButton{true},ProducerSpinButton{true},ProducerSpinButton{true},ProducerSpinButton{true}};
    std::array<ProducerSpinButton,4> less_{ProducerSpinButton{false},ProducerSpinButton{false},ProducerSpinButton{false},ProducerSpinButton{false}};
    TimeParts display_;
    std::int64_t native_=0;
    Display mode_=Display::preciseClock;
};

void WaveTrackEditor::RangeLockButton::paintButton(juce::Graphics& output,bool over,bool down){
    if(!compact_){juce::ToggleButton::paintButton(output,over,down);return;}
    const auto area=getLocalBounds();
    desktop::paintClassicControl(output, area, "Wave range locks", [&](juce::Graphics& g) {
        g.fillAll(juce::Colour(down?0xffd5d5d5:0xffededed));
        g.setColour(juce::Colours::white);
        g.fillRect(area.withHeight(1));
        g.fillRect(area.withWidth(1));
        g.setColour(juce::Colour(0xff808080));
        g.fillRect(area.withTop(area.getBottom()-1));
        g.fillRect(area.withLeft(area.getRight()-1));
        if(!isEnabled()){
            g.setColour(juce::Colour(0xffb7b7b7));
            g.fillRect(area.reduced(2));
            return;
        }
        const auto body=area.withSizeKeepingCentre(12,9).translated(0,3);
        desktop::drawControlIcon(g, getToggleState() ? "range-locked" : "range-unlocked",
                                 body.getX() - 1, body.getY() - 7);
        if(hasKeyboardFocus(false))drawProducerFocusDots(g,area.reduced(2));
    });
}

WaveTrackEditor::~WaveTrackEditor(){
    tabs_.setLookAndFeel(nullptr);
    for(auto& slider:performanceSliders_)slider.setLookAndFeel(nullptr);
}

WaveTrackEditor::WaveTrackEditor(std::shared_ptr<producer::project::Document> source,std::size_t at,bool propertiesOnly)
    :DocumentEditor(std::move(source)),track(at),propertiesOnly_(propertiesOnly){
    for(auto* c:std::initializer_list<juce::Component*>{&parts_,&items_,&sources_,&notice_,&apply_,&revert_,&insert_,&remove_,&source_,&addPart_,&applyPart_,&removePart_})addAndMakeVisible(c);
    parts_.setTitle("Wave Part");items_.setTitle("Wave event");sources_.setTitle("Project Wave source");
    parts_.onChange=[this]{if(!updating_&&parts_.getSelectedId()>0)choosePart(static_cast<std::size_t>(parts_.getSelectedId()-1));};
    items_.onChange=[this]{if(!updating_){selected_=static_cast<std::size_t>(std::max(0,items_.getSelectedId()-1));configure();}};
    addAndMakeVisible(tabs_);
    static WavePropertiesTabLook tabLook;
    if(propertiesOnly_){
        tabs_.setLookAndFeel(&tabLook);
        tabs_.setColour(juce::TabbedComponent::backgroundColourId, juce::Colours::transparentBlack);
    }
    tabs_.setTabBarDepth(propertiesOnly_?23:26);
    const auto panelColour=juce::Colour(propertiesOnly_?0xffededed:0xffd4d0c8);
    tabs_.addTab(TRANS("Wave"),panelColour,&wavePage_,false);
    tabs_.addTab(TRANS("Loop"),panelColour,&loopPage_,false);
    tabs_.addTab(TRANS("Performance"),panelColour,&performancePage_,false);
    tabs_.addTab(TRANS("Variations"),panelColour,&variationsPage_,false);
    const std::array names{"Start","End","Length","Offset By","Start","End (inclusive)","Length",
        propertiesOnly_?"Attenuation (dB)":"Attenuation (0.01 dB)",
        propertiesOnly_?"Fine Tune (semitones)":"Fine Tune (cents)",
        propertiesOnly_?"Volume Range (dB)":"Volume Range (0.01 dB)",
        propertiesOnly_?"Pitch Range (semitones)":"Pitch Range (cents)","Belongs To"};
    for(std::size_t i=0;i<fields_.size();++i){
        const auto id=static_cast<Field>(i);
        auto& page=i<loopStart?wavePage_:i<attenuation?loopPage_:performancePage_;
        const bool loop=i>=loopStart&&i<=loopLength;
        if(i<attenuation||i==belongsTo){
            const auto title=loop?"Loop "+juce::String(names[i]):juce::String(names[i]);
            auto& time=*(times_[i]=std::make_unique<TimeField>(title,propertiesOnly_&&id==belongsTo));
            page.addAndMakeVisible(time);
            time.apply=[this]{change(false);};
            time.revert=[this]{configure();};
            time.applyOnTab=propertiesOnly_&&id==offset;
            if(propertiesOnly_&&(i<=loopLength||id==belongsTo))time.stepMusic=[this,id](const TimeParts& input,std::size_t column,int direction){
                return stepMusicalTime(id,input,column,direction);
            };
            if(loop)time.edited=[this,id]{updateLoopSamples(id);};
            else if(i<=length)time.edited=[this,id]{updateRange(id);};
            else if(i==offset)time.edited=[this]{
                if(selected_<values_.size()&&!values_[selected_].hasSource())updateEmptyRange();
                updateSourceLabels();
            };
        }
        if(i<loopStart||i==belongsTo){
            page.addAndMakeVisible(labels_[i]);
            labels_[i].setFont(juce::FontOptions(12));
        }else{
            field(page,labels_[i],fields_[i]);
            fields_[i].setTitle(juce::String(names[i])+(loop?" (samples)":""));
            fields_[i].onReturnKey=[this]{change(false);};
            fields_[i].onEscapeKey=[this]{configure();};
            if(loop)fields_[i].onTextChange=[this,id]{if(!compactClock())updateLoopSampleText(id);};
            if(loop&&propertiesOnly_){
                const auto row=i-loopStart;
                auto& increase=increaseLoopSamples_[row];
                auto& decrease=decreaseLoopSamples_[row];
                increase.setTitle("Increase "+fields_[i].getTitle());
                decrease.setTitle("Decrease "+fields_[i].getTitle());
                for(auto* button:{&increase,&decrease}){
                    page.addAndMakeVisible(*button);
                    button->setWantsKeyboardFocus(false);
                    button->setMouseClickGrabsKeyboardFocus(false);
                }
                increase.onClick=[this,id]{stepLoopSamples(id,1);};
                decrease.onClick=[this,id]{stepLoopSamples(id,-1);};
            }
        }
        labels_[i].setText(names[i],juce::dontSendNotification);
    }
    for(auto* label:{&waveName_,&sourceEnd_,&sourceLength_,&waveTimeHeading_,&waveSamplesHeading_}){
        wavePage_.addAndMakeVisible(*label);
        label->setFont(juce::FontOptions(12));
    }
    for(auto* label:{&lengthSamples_,&offsetSamples_}){
        wavePage_.addAndMakeVisible(*label);
        label->setFont(juce::FontOptions(12));
        if(propertiesOnly_){
            label->inset=true;
            label->setColour(juce::Label::backgroundColourId,juce::Colour(0xffdedede));
            label->setInterceptsMouseClicks(false,false);
        }
    }
    waveName_.setText("Wave",juce::dontSendNotification);
    waveSamplesHeading_.setText("Samples",juce::dontSendNotification);
    for(auto* label:{&sourceEndCaption_,&sourceLengthCaption_,&sourceSamples_}){
        wavePage_.addChildComponent(*label);
        label->setFont(juce::FontOptions(12));
    }
    sourceEndCaption_.setText("Source",juce::dontSendNotification);
    sourceLengthCaption_.setText("Source",juce::dontSendNotification);
    for(auto* row:{&compactSourceEnd_,&compactSourceLength_})for(auto& label:*row){
        wavePage_.addChildComponent(label);
        label.setFont(juce::FontOptions(12));
    }
    wavePage_.addAndMakeVisible(placementSource_);
    placementSource_.setTitle("Placement Wave source");
    placementSource_.onChange=[this]{updatePlacementSource();};
    for(auto* label:{&loopTimeHeading_,&samplesHeading_}){
        loopPage_.addAndMakeVisible(*label);
        label->setFont(juce::FontOptions(12));
    }
    for(std::size_t i=0;i<timeColumns.size();++i){
        wavePage_.addAndMakeVisible(waveTimeColumns_[i]);
        loopPage_.addAndMakeVisible(loopTimeColumns_[i]);
        for(auto* label:{&waveTimeColumns_[i],&loopTimeColumns_[i]}){
            label->setText(timeColumns[i],juce::dontSendNotification);
            label->setFont(juce::FontOptions(12));
        }
    }
    samplesHeading_.setText("Samples",juce::dontSendNotification);
    wavePage_.addAndMakeVisible(endLock_);wavePage_.addAndMakeVisible(lengthLock_);
    endLock_.setCompact(propertiesOnly_);lengthLock_.setCompact(propertiesOnly_);
    if(propertiesOnly_)lengthLock_.setToggleState(true,juce::dontSendNotification);
    endLock_.onClick=[this]{
        if(endLock_.getToggleState())lengthLock_.setToggleState(false,juce::dontSendNotification);
        times_[end]->setEnabled(!endLock_.getToggleState());times_[length]->setEnabled(!lengthLock_.getToggleState());
    };
    lengthLock_.onClick=[this]{
        if(lengthLock_.getToggleState())endLock_.setToggleState(false,juce::dontSendNotification);
        times_[end]->setEnabled(!endLock_.getToggleState());times_[length]->setEnabled(!lengthLock_.getToggleState());
    };
    loopPage_.addAndMakeVisible(useLoop_);loopPage_.addAndMakeVisible(loopLengthLock_);
    loopLengthLock_.setCompact(propertiesOnly_);
    if(propertiesOnly_){
        wavePage_.addAndMakeVisible(waveSamplesDivider_);
        loopPage_.addAndMakeVisible(loopSamplesDivider_);
        for(auto* divider:{&waveSamplesDivider_,&loopSamplesDivider_}){
            divider->setColour(juce::Label::backgroundColourId,juce::Colour(0xff404040));
            divider->setAccessible(false);
            divider->setInterceptsMouseClicks(false,false);
        }
    }
    const auto addSourceLoopLabel=[this](juce::Label& label){
        loopPage_.addChildComponent(label);
        label.setFont(juce::FontOptions(12));
        label.setColour(juce::Label::textColourId,juce::Colour(0xff595959));
    };
    for(auto& row:sourceLoopTimes_)for(auto& label:row)addSourceLoopLabel(label);
    for(auto& label:sourceLoopSamples_)addSourceLoopLabel(label);
    useLoop_.setTooltip("Repeat the placement between its Start and End samples.");
    useLoop_.onClick=[this]{
        updateLoop();
        if(propertiesOnly_)change(false);
    };
    loopLengthLock_.onClick=[this]{updateLoop();};
    fields_[volumeRange].setTooltip(propertiesOnly_?"Maximum random volume offset in either direction, in dB":"Maximum random volume offset in either direction, in hundredths of a dB");
    fields_[pitchRange].setTooltip(propertiesOnly_?"Maximum random pitch offset in either direction, in semitones":"Maximum random pitch offset in either direction, in cents");
    performancePage_.addAndMakeVisible(ignoreLoops_);ignoreLoops_.setTooltip("Continue this Wave across a Segment loop");
    performancePage_.addAndMakeVisible(noInvalidate_);noInvalidate_.setTooltip("Continue this Wave across a Segment switch or live playback update");
    performancePage_.addAndMakeVisible(streamEvent_);streamEvent_.setTooltip("Use streaming for this placement even if the Wave source is set to Static");
    const std::array performanceFields{attenuation,volumeRange,fineTune,pitchRange};
    constexpr std::array lows{-9600,0,-12000,0};
    constexpr std::array highs{0,int(UINT16_MAX),12000,int(UINT16_MAX)};
    static WavePropertiesSliderLook sliderLook;
    const std::array units{&volumeUnit_,&volumeRangeUnit_,&pitchUnit_,&pitchRangeUnit_};
    if(propertiesOnly_)for(std::size_t i=0;i<performanceFields.size();++i){
        performancePage_.addAndMakeVisible(*units[i]);
        units[i]->setFont(juce::FontOptions(12));
        units[i]->setText(i<2?"dB":"S/Tones",juce::dontSendNotification);
        const auto id=performanceFields[i];
        auto& slider=performanceSliders_[i];
        performancePage_.addAndMakeVisible(slider);
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        slider.setLookAndFeel(&sliderLook);
        slider.setTitle(juce::String(names[id])+" slider");
        slider.setRange(lows[i]/100.0,highs[i]/100.0,0.01);
        slider.setWantsKeyboardFocus(true);
        slider.setExplicitFocusOrder(static_cast<int>(i)*2+1);
        fields_[id].setExplicitFocusOrder(static_cast<int>(i)*2+2);
        slider.onValueChange=[this,id,&slider]{
            const auto value=std::llround(slider.getValue()*100.0);
            fields_[id].setText(performanceText(value,id==fineTune||value%10!=0?2:1),false);
            fields_[id].setDescription(fields_[id].getText());
        };
        fields_[id].onTextChange=[this,id,&slider]{
            try{
                const auto value=readPerformance(fields_[id],std::llround(slider.getMinimum()*100.0),
                    std::llround(slider.getMaximum()*100.0),true);
                slider.setValue(value/100.0,juce::dontSendNotification);
            }catch(const std::exception&){}
        };
        const auto setValue=[this,&slider](double value){
            slider.setValue(value,juce::dontSendNotification);
            slider.onValueChange();
            change(false);
        };
        if(id==attenuation||id==fineTune)slider.resetToDefault=[setValue]{setValue(0);};
        const auto step=id==fineTune?0.01:0.1;
        auto& up=increasePerformance_[i];
        auto& down=decreasePerformance_[i];
        up.setTitle("Increase "+fields_[id].getTitle());
        down.setTitle("Decrease "+fields_[id].getTitle());
        for(auto* button:{&up,&down}){
            performancePage_.addAndMakeVisible(*button);
            button->setWantsKeyboardFocus(false);
            button->setMouseClickGrabsKeyboardFocus(false);
        }
        up.onClick=[&slider,setValue,step]{setValue(slider.getValue()+step);};
        down.onClick=[&slider,setValue,step]{setValue(slider.getValue()-step);};
    }
    if(propertiesOnly_){
        for(auto* label:{&belongsBar_,&belongsBeat_}){
            performancePage_.addAndMakeVisible(*label);
            label->setFont(juce::FontOptions(12));
        }
        belongsBar_.setText("Bar",juce::dontSendNotification);
        belongsBeat_.setText("Beat",juce::dontSendNotification);
    }
    variationsPage_.addAndMakeVisible(variationName_);
    variationsPage_.addAndMakeVisible(variationCaption_);
    variationName_.setFont(juce::FontOptions(12));
    variationName_.setColour(juce::Label::backgroundColourId,juce::Colour(0xffdedede));
    variationName_.inset=propertiesOnly_;
    variationCaption_.setFont(juce::FontOptions(12));
    variationCaption_.setText("belongs to the following variation(s)",juce::dontSendNotification);
    variationName_.setVisible(propertiesOnly_);variationCaption_.setVisible(propertiesOnly_);
    for(std::size_t i=0;i<variations_.size();++i){
        auto& button=variations_[i];
        button.setButtonText(juce::String(static_cast<int>(i)+1));
        button.setTitle("Variation "+button.getButtonText());
        variationsPage_.addAndMakeVisible(button);
        if(propertiesOnly_)button.onClick=[this,i]{changeVariations(i);};
    }
    const char* partNames[]{"Part PChannel","Part Volume (0.01 dB)","Part Variations (hex)"};
    for(std::size_t i=0;i<partFields_.size();++i){
        field(*this,partLabels_[i],partFields_[i]);partLabels_[i].setText(partNames[i],juce::dontSendNotification);partFields_[i].setTitle(partNames[i]);
        useReskiaTextEditor(partFields_[i], partNames[i]);
        partFields_[i].onReturnKey=[this]{changePart(PartAction::apply);};partFields_[i].onEscapeKey=[this]{configure();};
    }
    field(*this,lockLabel_,variationLock_);
    useReskiaTextEditor(variationLock_, "Wave Variation Lock");
    lockLabel_.setText("Variation Lock",juce::dontSendNotification);variationLock_.setTitle("Variation Lock");
    variationLock_.setTooltip("Parts with the same nonzero lock select the same Variation in Auto");
    variationLock_.onReturnKey=[this]{changePart(PartAction::apply);};variationLock_.onEscapeKey=[this]{configure();};
    addAndMakeVisible(modeLabel_);modeLabel_.setText("Variation Mode",juce::dontSendNotification);modeLabel_.setFont(juce::FontOptions(12));
    addAndMakeVisible(variationMode_);variationMode_.setTitle("Variation Mode");
    addAndMakeVisible(persistVariations_);persistVariations_.setTooltip("Keep automatic selection history between plays of this Wave Track");
    addAndMakeVisible(syncVariations_);syncVariations_.setTooltip("Use the active Pattern Variation on matching Track Groups and PChannel");
    addPart_.onClick=[this]{changePart(PartAction::add);};
    applyPart_.onClick=[this]{changePart(PartAction::apply);};
    removePart_.onClick=[this]{changePart(PartAction::remove);};
    apply_.onClick=[this]{change(false);};revert_.onClick=[this]{configure();};remove_.onClick=[this]{change(true);};
    source_.onClick=[this]{if(openSource&&selected_<values_.size())openSource(values_[selected_]);};
    insert_.onClick=[this]{const auto i=sources_.getSelectedId()-1;if(i>=0&&static_cast<std::size_t>(i)<sourcesList_.size()&&selectedPart_<partValues_.size()&&insertWave)insertWave(sourcesList_[static_cast<std::size_t>(i)],partValues_[selectedPart_].address);};
    setSize(propertiesOnly_?391:760,propertiesOnly_?246:520);
    if(propertiesOnly_){
        for(auto* control:std::initializer_list<juce::Component*>{&parts_,&items_,&sources_,&insert_,&remove_,
            &addPart_,&applyPart_,&removePart_,&lockLabel_,&variationLock_,&modeLabel_,&variationMode_,
            &persistVariations_,&syncVariations_,&notice_})control->setVisible(false);
    }
}

void WaveTrackEditor::choosePart(std::size_t index){
    selectedPart_=partValues_.empty()?0:std::min(index,partValues_.size()-1);
    const bool enabled=selectedPart_<partValues_.size();
    parts_.setSelectedId(enabled?static_cast<int>(selectedPart_)+1:0,juce::dontSendNotification);
    values_.clear();items_.clear(juce::dontSendNotification);
    if(enabled)for(const auto& event:dm::inspectWaveItems(document->root()))
        if(event.address.track==track&&event.address.part==partValues_[selectedPart_].address.part)values_.push_back(event);
    for(std::size_t i=0;i<values_.size();++i)
        items_.addItem("Event "+juce::String(static_cast<int>(i)+1)+" / PChannel "+juce::String(static_cast<juce::int64>(values_[i].pchannel)+1),static_cast<int>(i)+1);
    selected_=values_.empty()?0:std::min(selected_,values_.size()-1);
    items_.setSelectedId(values_.empty()?0:static_cast<int>(selected_)+1,juce::dontSendNotification);
    configure();
}

void WaveTrackEditor::selectEvent(dm::WaveAddress address){
    const auto part=std::find_if(partValues_.begin(),partValues_.end(),[&](const auto& p){return p.address==dm::WavePartAddress{address.track,address.part};});
    if(part==partValues_.end())return;
    selected_=0;choosePart(static_cast<std::size_t>(part-partValues_.begin()));
    const auto at=std::find_if(values_.begin(),values_.end(),[&](const auto& v){return v.address==address;});
    if(at==values_.end())return;
    selected_=static_cast<std::size_t>(at-values_.begin());
    items_.setSelectedId(static_cast<int>(selected_)+1,juce::dontSendNotification);configure();
}

void WaveTrackEditor::showMultipleSelection(dm::WavePartAddress part){
    multiplePart_=part;
    refreshDocument();
}

void WaveTrackEditor::refreshDocument(){
    updating_=true;const auto previous=sources_.getSelectedId();
    try{
        partValues_.clear();parts_.clear(juce::dontSendNotification);
        for(const auto& p:dm::inspectWaveParts(document->root()))if(p.address.track==track){
            partValues_.push_back(p);
            parts_.addItem("Part "+juce::String(static_cast<int>(p.address.part)+1)+" / PChannel "+juce::String(static_cast<juce::int64>(p.settings.pchannel)+1)
                +" ("+juce::String(static_cast<juce::int64>(p.eventCount))+" events)",static_cast<int>(partValues_.size()));
        }
        sourcesList_.clear();sources_.clear(juce::dontSendNotification);
        if(catalog)for(auto& d:catalog())if(d->kind()==dm::Kind::wave){
            sourcesList_.push_back(d);sources_.addItem(d->name(),static_cast<int>(sourcesList_.size()));
        }
        sources_.setSelectedId(sourcesList_.empty()?0:std::clamp(previous,1,static_cast<int>(sourcesList_.size())),juce::dontSendNotification);
        choosePart(selectedPart_);
    }catch(const std::exception& e){partValues_.clear();values_.clear();configure();notice_.setText(e.what(),juce::dontSendNotification);}
    updating_=false;setName(title());
}

void WaveTrackEditor::configure(){
    const bool hasPart=selectedPart_<partValues_.size(),hasEvent=selected_<values_.size();
    if(hasPart){
        const auto& p=partValues_[selectedPart_];
        partFields_[0].setText(juce::String(static_cast<juce::int64>(p.settings.pchannel)+1),juce::dontSendNotification);
        partFields_[1].setText(juce::String(p.settings.volume),juce::dontSendNotification);
        partFields_[2].setText(juce::String::toHexString(p.settings.variations).toUpperCase(),juce::dontSendNotification);
        variationLock_.setText(juce::String(static_cast<juce::int64>(p.variation.lock)),juce::dontSendNotification);
        variationMode_.clear(juce::dontSendNotification);
        variationMode_.addItemList({"Sequential","Random","Random Start","No Repeat","Random Row"},1);
        const auto modeId=static_cast<int>(p.variation.mode)+1;
        if(modeId>5)variationMode_.addItem("Unknown ("+juce::String(modeId-1)+")",modeId);
        variationMode_.setSelectedId(modeId,juce::dontSendNotification);
        persistVariations_.setToggleState((p.trackFlags&dm::waveTrackPersistControl)!=0,juce::dontSendNotification);
        syncVariations_.setToggleState((p.trackFlags&dm::waveTrackSyncVariations)!=0,juce::dontSendNotification);
    }
    for(std::size_t i=0;i<partFields_.size();++i){partFields_[i].setVisible(hasPart&&!propertiesOnly_);partLabels_[i].setVisible(hasPart&&!propertiesOnly_);}
    for(auto* c:std::initializer_list<juce::Component*>{&lockLabel_,&variationLock_,&modeLabel_,&variationMode_,&persistVariations_,&syncVariations_})c->setVisible(hasPart&&!propertiesOnly_);
    applyPart_.setEnabled(hasPart);removePart_.setEnabled(hasPart&&partValues_[selectedPart_].canDelete);
    tabs_.setVisible(hasEvent||multiplePart_.has_value());
    sourceInfo_.reset();
    tempo_.reset();
    meter_.reset();
    if(multiplePart_){
        const auto part=std::ranges::find(partValues_,*multiplePart_,&dm::WavePart::address);
        configureMultipleSelection(part!=partValues_.end()&&part->clockTime);
        return;
    }
    if(hasEvent){
        const auto& v=values_[selected_];const auto& p=v.placement;
        if(v.hasSource()&&describeSource)sourceInfo_=describeSource(v);
        if(!v.clockTime)tempo_.emplace(document->segment().tempos);
        meter_.emplace(dm::trackMeter(document->segment(),track));
        const auto sourceName=!v.hasSource()?juce::String("Empty"):sourceInfo_?sourceInfo_->name
            :v.reference.filename.empty()?juce::String("Unavailable"):juce::String(v.reference.filename);
        variationName_.setText(sourceName,juce::dontSendNotification);
        placementSource_.clear(juce::dontSendNotification);
        currentSourceId_=v.hasSource()?1:0;
        std::vector<std::size_t> sourceOrder;
        for(std::size_t i=0;i<sourcesList_.size();++i)sourceOrder.push_back(i);
        if(propertiesOnly_)std::stable_sort(sourceOrder.begin(),sourceOrder.end(),[this](auto a,auto b){
            return juce::String(sourcesList_[a]->name()).compareIgnoreCase(sourcesList_[b]->name())<0;
        });
        const auto project=propertiesOnly_&&projectName?projectName():juce::String{};
        for(const auto i:sourceOrder){
            const auto& candidate=*sourcesList_[i];
            const auto identity=dm::objectIdentity(candidate.root());
            if(!identity)continue;
            const auto choice=static_cast<int>(i)+2;
            const auto file=candidate.path().empty()?candidate.name()+".wvp":candidate.path().filename().string();
            placementSource_.addItem((project.isEmpty()?juce::String(file):project)+": "+candidate.name(),choice);
            if(identity==v.reference.identity)currentSourceId_=choice;
        }
        if(currentSourceId_==1)placementSource_.addItem("Current: "+sourceName,1);
        placementSource_.setSelectedId(currentSourceId_,juce::dontSendNotification);
        placementSource_.setEnabled(placementSource_.getNumItems()>(v.hasSource()?1:0));
        ignoreLoops_.setToggleState((v.flags&dm::waveItemIgnoreLoops)!=0,juce::dontSendNotification);
        noInvalidate_.setToggleState((v.flags&dm::waveItemNoInvalidate)!=0,juce::dontSendNotification);
        streamEvent_.setToggleState((v.flags&dm::waveItemStreaming)!=0,juce::dontSendNotification);
        setTimeHeadings(v.clockTime);
        const bool hasLoop=v.loopStart||v.loopEnd;
        const auto fallbackEnd=sourceInfo_&&sourceInfo_->pcm.frames>1
            ?static_cast<std::uint32_t>(std::min<std::size_t>(sourceInfo_->pcm.frames-1,UINT32_MAX)):1u;
        const bool restoreDesign=!v.clockTime||!hasSessionLoopRange||hasSessionLoopRange(v);
        auto range=hasLoop?dm::WaveLoopRange{v.loopStart,v.loopEnd}
                          :(restoreDesign?v.designLoop:std::nullopt).value_or(dm::WaveLoopRange{0,fallbackEnd});
        if(!hasLoop&&sourceInfo_&&sourceInfo_->loop&&(!v.clockTime||!restoreDesign||!v.designLoop))
            range=*sourceInfo_->loop;
        const auto shownEnd=tempo_?dm::waveDisplaySpan(v,*tempo_).second:p.time+p.duration;
        const std::array<std::int64_t,fieldCount> numbers{p.time,shownEnd,shownEnd-p.time,p.offset,
            0,0,0,
            p.volume,p.pitch,v.volumeRange,v.pitchRange,v.logicalTime};
        for(std::size_t i=0;i<fields_.size();++i){
            if(times_[i]&&(i<loopStart||i>loopLength))showTime(static_cast<Field>(i),numbers[i]);
            if(i>=attenuation&&i<belongsTo){
                const auto value=numbers[i];
                const auto display=propertiesOnly_?performanceText(value,i==fineTune||value%10!=0?2:1):juce::String(value);
                fields_[i].setText(display,false);
                fields_[i].setDescription(display);
            }
        }
        if(propertiesOnly_){
            performanceSliders_[0].setValue(p.volume/100.0,juce::dontSendNotification);
            performanceSliders_[1].setValue(v.volumeRange/100.0,juce::dontSendNotification);
            performanceSliders_[2].setValue(p.pitch/100.0,juce::dontSendNotification);
            performanceSliders_[3].setValue(v.pitchRange/100.0,juce::dontSendNotification);
        }
        if(!v.hasSource())updateEmptyRange();
        endLock_.setEnabled(v.hasSource());
        lengthLock_.setEnabled(v.hasSource());
        times_[end]->setEnabled(v.hasSource()&&!endLock_.getToggleState());
        times_[length]->setEnabled(v.hasSource()&&!lengthLock_.getToggleState());
        times_[belongsTo]->setEnabled(!v.clockTime);
        useLoop_.setToggleState(hasLoop,juce::dontSendNotification);
        useLoop_.setEnabled(v.hasSource());
        showLoopRange(range);
        updateLoop();
        updateSourceLabels();
        for(std::size_t i=0;i<variations_.size();++i){
            const auto bit=std::uint32_t{1}<<i;
            variations_[i].setEnabled((v.partVariations&bit)!=0);
            variations_[i].setToggleState((v.variations&bit)!=0,juce::dontSendNotification);
        }
        notice_.setText(v.clockTime?"Clock Time":"Music Time (768 ticks per quarter)",juce::dontSendNotification);
    }else notice_.setText(hasPart?"Choose a Project Wave and Insert at Cursor, or paste into this Part's Timeline lane.":"Add a Part to this Wave Track before inserting an event.",juce::dontSendNotification);
    apply_.setEnabled(hasEvent);revert_.setEnabled(hasEvent);remove_.setEnabled(hasEvent);source_.setEnabled(hasEvent&&values_[selected_].hasSource()&&bool(openSource));insert_.setEnabled(hasPart&&!sourcesList_.empty());resized();
}

void WaveTrackEditor::setTimeHeadings(bool clockTime){
    for(auto* heading:{&waveTimeHeading_,&loopTimeHeading_}){
        heading->setText("Clock Time (h:mm:ss)",juce::dontSendNotification);
        heading->setVisible(clockTime&&!compactClock());
    }
    for(std::size_t i=0;i<timeColumns.size();++i)
        for(auto* label:{&waveTimeColumns_[i],&loopTimeColumns_[i]}){
            label->setVisible(!clockTime||compactClock());
            label->setText(clockTime?clockColumns[i]:timeColumns[i],juce::dontSendNotification);
        }
}

void WaveTrackEditor::configureMultipleSelection(bool clockTime){
    setTimeHeadings(clockTime);
    placementSource_.clear(juce::dontSendNotification);
    placementSource_.setText({},juce::dontSendNotification);
    useLoop_.setToggleState(true,juce::dontSendNotification);
    for(std::size_t i=0;i<times_.size();++i)if(times_[i]){
        const auto mode=!clockTime||i==belongsTo?TimeField::Display::music:TimeField::Display::compactClock;
        times_[i]->show(0,{},mode);
    }
    for(auto* caption:{&sourceEndCaption_,&sourceLengthCaption_})caption->setVisible(true);
    for(auto* component:{&wavePage_,&loopPage_,&performancePage_,&variationsPage_})component->setEnabled(false);
    for(auto* button:{&apply_,&revert_,&source_})button->setVisible(false);
    resized();
}

std::shared_ptr<producer::project::Document> WaveTrackEditor::pendingSource() const {
    const auto selected=placementSource_.getSelectedId();
    if(selected<2||selected==currentSourceId_)return {};
    const auto index=static_cast<std::size_t>(selected-2);
    return index<sourcesList_.size()?sourcesList_[index]:nullptr;
}

void WaveTrackEditor::updatePlacementSource(){
    if(selected_>=values_.size())return;
    const auto source=pendingSource();
    sourceInfo_.reset();
    try{
        if(source)sourceInfo_=SourceInfo{source->name(),dm::inspectPcm(source->root()),dm::waveSourceLoop(source->root())};
        else if(values_[selected_].hasSource()&&describeSource)sourceInfo_=describeSource(values_[selected_]);
    }catch(const std::exception&){}
    if(sourceInfo_)variationName_.setText(sourceInfo_->name,juce::dontSendNotification);
    const auto hasSource=values_[selected_].hasSource();
    source_.setEnabled(hasSource&&!source&&bool(openSource));
    if(!hasSource)updateEmptyRange();
    if(propertiesOnly_&&tempo_&&!hasSource&&source){
        change(false);
        return;
    }
    useLoop_.setEnabled(hasSource||sourceInfo_.has_value());
    if(!useLoop_.getToggleState()&&sourceInfo_&&sourceInfo_->loop)showLoopRange(*sourceInfo_->loop);
    else refreshLoopTimes();
    updateSourceLabels();
    updateLoop();
    resized();
}

TimeParts WaveTrackEditor::stepMusicalTime(Field field,const TimeParts& input,std::size_t column,int direction) const {
    using producer::music::Pulse;
    if(field==belongsTo){
        const auto current=parseMusicalTime(*meter_,{input[0],input[1],"1","0"},false);
        if(current<INT32_MIN||current>INT32_MAX)throw std::runtime_error("Belongs To is outside the supported range");
        const auto pulse=column==0?Pulse::measure:Pulse::beat;
        const auto boundary=meter_->boundaryAtOrBefore(current,pulse);
        const auto next=direction>0?meter_->boundaryAtOrAfter(boundary+1,pulse)
            :meter_->boundaryAtOrBefore(boundary-1,pulse);
        auto tick=next;
        if(column==0){
            const auto nextMeasure=meter_->boundaryAtOrAfter(next+1,Pulse::measure);
            const auto lastBeat=meter_->boundaryAtOrBefore(nextMeasure-1,Pulse::beat);
            const auto beat=meter_->position(current).beat;
            tick=std::min(next+(beat-1)*meter_->beatLength(next),lastBeat);
        }
        return tick<INT32_MIN||tick>INT32_MAX?input:musicalTimeText(*meter_,tick,false);
    }
    const bool distance=field==length||field==offset||field==loopLength;
    const auto current=parseMusicalTime(*meter_,input,distance);
    if(current<0||current>INT32_MAX)throw std::runtime_error("Wave time exceeds the supported range");
    if(column==3)return musicalTimeText(*meter_,std::clamp<std::int64_t>(current+direction,0,INT32_MAX),distance);
    const std::array pulses{Pulse::measure,Pulse::beat,Pulse::grid};
    const auto pulse=pulses[column];
    auto grid=input;
    grid[3]="0";
    const auto anchor=parseMusicalTime(*meter_,grid,distance);
    const auto boundary=meter_->boundaryAtOrBefore(anchor,pulse);
    const auto next=direction>0?meter_->boundaryAtOrAfter(boundary+1,pulse)
        :meter_->boundaryAtOrBefore(boundary-1,pulse);
    const auto following=meter_->boundaryAtOrAfter(next+1,pulse);
    const auto relative=std::min(anchor-boundary,following-next-1);
    const auto tick=next+relative+current-anchor;
    return musicalTimeText(*meter_,std::clamp<std::int64_t>(tick,0,INT32_MAX),distance);
}

void WaveTrackEditor::updateEmptyRange(){
    const auto mode=tempo_?TimeField::Display::music
        :compactClock()?TimeField::Display::compactClock:TimeField::Display::preciseClock;
    times_[end]->show(0,{},mode);
    times_[length]->show(0,{},mode);
    if(!sourceInfo_||!pendingSource())return;
    const auto& pcm=sourceInfo_->pcm;
    try{
        const auto startTime=readTime(start);
        const auto sourceLength=roundedScale(static_cast<std::int64_t>(pcm.frames),referencePerSecond,pcm.sampleRate);
        const auto audible=sourceLength-readTime(offset);
        if(audible<=0)return;
        if(startTime>(tempo_?INT32_MAX-1:INT64_MAX-audible))return;
        const auto endTime=tempo_?std::max(startTime+1,tempo_->ticks(tempo_->seconds(startTime)
            +static_cast<double>(audible)/referencePerSecond)):startTime+audible;
        showTime(end,endTime);
        showTime(length,endTime-startTime);
    }catch(const std::exception&){}
}

std::int64_t WaveTrackEditor::readTime(Field id) const {
    const auto input=times_[id]->input();
    if(const auto unchanged=times_[id]->untouched(input))return *unchanged;
    if(propertiesOnly_&&id==belongsTo)return parseMusicalTime(*meter_,{input[0],input[1],"1","0"},false);
    const bool loop=id>=loopStart&&id<=loopLength;
    const bool distance=id==length||id==offset||id==loopLength;
    const bool music=tempo_.has_value()||id==belongsTo;
    const auto value=music?parseMusicalTime(*meter_,input,distance)
        :compactClock()?parseCompactClock(input):parseClock(input[0]);
    if(value<0&&id!=belongsTo)throw std::runtime_error("Wave times and lengths must be nonnegative");
    if(!loop&&id!=offset)return value;
    const auto placement=loop&&music?readTime(start):0;
    const auto relative=loop&&id==loopLength;
    if(loop&&!relative&&value<placement)throw std::runtime_error("Wave loop point precedes the placement");
    auto anchor=placement;
    std::int64_t first=0;
    if(relative&&music){
        first=roundedScale(readTime(loopStart),referencePerSecond,sourceInfo_->pcm.sampleRate);
        anchor=tempo_->ticks(tempo_->seconds(placement)+static_cast<double>(first)/referencePerSecond);
        if(value>INT64_MAX-anchor)throw std::runtime_error("Wave loop length exceeds the supported range");
    }
    const auto reference=music?tempo_->sample(relative?anchor+value:value,referencePerSecond)-
        tempo_->sample(placement,referencePerSecond)-first:value;
    if(!loop)return reference;
    const auto samples=roundedScale(reference,sourceInfo_->pcm.sampleRate,referencePerSecond);
    return id==loopEnd&&(music||compactClock())?std::max<std::int64_t>(0,samples-1):samples;
}

std::array<juce::String,4> WaveTrackEditor::timeFields(Field id,std::int64_t native,std::int64_t loopFirstSample) const {
    const bool loop=id>=loopStart&&id<=loopLength;
    const bool distance=id==length||id==offset||id==loopLength;
    const bool music=tempo_.has_value()||id==belongsTo;
    if(loop&&!sourceInfo_)return {"—"};
    // Music Time Length is the distance between the displayed loop endpoints.
    // Keep the inclusive frame count exact in the paired Samples field.
    const auto sampleBoundary=native+(id==loopEnd&&(music||compactClock())?1:0)
        +(music&&id==loopLength?loopFirstSample:0);
    const auto value=loop?roundedScale(sampleBoundary,referencePerSecond,sourceInfo_->pcm.sampleRate):native;
    if(music){
        const auto placement=loop?readTime(start):0;
        auto tick=loop||id==offset?tempo_->ticks(tempo_->seconds(placement)+static_cast<double>(value)/referencePerSecond):value;
        if((id==loopEnd||id==loopLength)&&tempo_->sample(tick,referencePerSecond)-tempo_->sample(placement,referencePerSecond)<value)++tick;
        if(id==loopLength){
            const auto first=roundedScale(loopFirstSample,referencePerSecond,sourceInfo_->pcm.sampleRate);
            tick-=tempo_->ticks(tempo_->seconds(placement)+static_cast<double>(first)/referencePerSecond);
        }
        return musicalTimeText(*meter_,tick,distance);
    }
    return compactClock()?compactClockText(value):TimeParts{clockText(value)};
}

void WaveTrackEditor::showTime(Field id,std::int64_t native){
    const auto mode=tempo_||id==belongsTo?TimeField::Display::music
        :compactClock()?TimeField::Display::compactClock:TimeField::Display::preciseClock;
    if(propertiesOnly_&&id==belongsTo){
        TimeParts display;
        if(tempo_){
            const auto beat=meter_->boundaryAtOrBefore(native,producer::music::Pulse::beat);
            display=musicalTimeText(*meter_,beat,false);
        }
        times_[id]->show(native,std::move(display),mode);
    }else{
        const auto first=id==loopLength&&tempo_&&sourceInfo_?readTime(loopStart):0;
        times_[id]->show(native,timeFields(id,native,first),mode);
    }
}

void WaveTrackEditor::showLoopRange(dm::WaveLoopRange range){
    const std::array<std::int64_t,3> samples{range.start,range.end,static_cast<std::int64_t>(range.end)-range.start+1};
    for(std::size_t i=0;i<samples.size();++i){
        const auto id=static_cast<Field>(loopStart+i);
        showTime(id,samples[i]);
        fields_[id].setText(juce::String(samples[i]),false);
        fields_[id].setDescription(juce::String(samples[i]));
    }
}

std::int64_t WaveTrackEditor::readLoop(Field id) const {
    const auto limit=static_cast<std::int64_t>(UINT32_MAX)+(id==loopLength?1:0);
    const auto frames=whole(fields_[id],id==loopLength?1:0,limit);
    if(sourceInfo_&&readTime(id)!=frames)throw std::runtime_error("Loop time and samples must describe the same position");
    return frames;
}

bool WaveTrackEditor::keyPressed(const juce::KeyPress& key){
    if(!compactClock()||!key.isKeyCode(juce::KeyPress::tabKey)||!useLoop_.getToggleState())return false;
    for(const auto id:{loopStart,loopEnd,loopLength}){
        const auto& field=fields_[id];
        if(!field.hasKeyboardFocus(false))continue;
        const auto next=static_cast<int>(id)+(key.getModifiers().isShiftDown()?-1:1);
        const bool nextSample=next>=loopStart&&next<=loopLength&&fields_[next].isEnabled();
        juce::Component::SafePointer<WaveTrackEditor> editor(this);
        const bool edited=field.getText()!=field.getDescription();
        juce::MessageManager::callAsync([editor,next,nextSample,edited]{
            if(edited&&editor)editor->change(false);
            if(editor&&nextSample&&editor->fields_[next].isShowing()&&editor->fields_[next].isEnabled()){
                editor->fields_[next].grabKeyboardFocus();
                editor->fields_[next].selectAll();
            }
        });
        return nextSample;
    }
    return false;
}

void WaveTrackEditor::updateLoopSampleText(Field id){
    try{showTime(id,whole(fields_[id],0,static_cast<std::int64_t>(UINT32_MAX)+1));}catch(const std::exception&){}
    updateRange(id);
}

void WaveTrackEditor::commitClockLoopSampleText(Field id){
    if(!sourceInfo_||sourceInfo_->pcm.frames<2||id==loopLength){
        updateLoopSampleText(id);
        return;
    }
    const auto maximum=static_cast<std::int64_t>(std::min<std::size_t>(sourceInfo_->pcm.frames-1,UINT32_MAX));
    const auto requested=whole(fields_[id],INT64_MIN,INT64_MAX);
    auto first=whole(fields_[loopStart],INT64_MIN,INT64_MAX);
    auto last=whole(fields_[loopEnd],INT64_MIN,INT64_MAX);
    if(loopLengthLock_.getToggleState()){
        const auto lengthMinusOne=std::min(maximum,readLoop(loopLength)-1);
        first=id==loopStart?std::clamp(requested,std::int64_t{0},maximum-lengthMinusOne)
                          :std::clamp(requested,lengthMinusOne,maximum)-lengthMinusOne;
        last=first+lengthMinusOne;
    }else if(first<0||last>maximum||first>=last){
        // Producer retains six samples when an endpoint falls outside the usable range.
        const auto minimumSpan=std::min<std::int64_t>(5,maximum);
        if(id==loopStart){
            first=std::clamp(requested,std::int64_t{0},maximum-minimumSpan);
            last=std::clamp(last,first+minimumSpan,maximum);
        }else{
            last=std::clamp(requested,minimumSpan,maximum);
            first=std::clamp(first,std::int64_t{0},last-minimumSpan);
        }
    }
    showLoopRange({static_cast<std::uint32_t>(first),static_cast<std::uint32_t>(last)});
}

void WaveTrackEditor::updateLoopSamples(Field id){
    if(!sourceInfo_)return;
    try{
        const auto samples=readTime(id);
        fields_[id].setText(juce::String(samples),false);
        fields_[id].setDescription(juce::String(samples));
        updateRange(id);
    }catch(const std::exception&){}
}

void WaveTrackEditor::stepLoopSamples(Field id,int direction){
    if(!sourceInfo_||sourceInfo_->pcm.frames<2||!fields_[id].isEnabled())return;
    try{
        const auto first=readLoop(loopStart);
        const auto last=readLoop(loopEnd);
        const auto count=readLoop(loopLength);
        const auto lastFrame=static_cast<std::int64_t>(std::min<std::size_t>(sourceInfo_->pcm.frames-1,UINT32_MAX));
        const bool locked=loopLengthLock_.getToggleState();
        const auto next=readLoop(id)+direction;
        if(id==loopStart&&(next<0||next>(locked?lastFrame-count+1:last-1)))return;
        if(id==loopEnd&&(next<(locked?count-1:first+1)||next>lastFrame))return;
        if(id==loopLength&&(next<2||next>lastFrame-first+1))return;
        fields_[id].setText(juce::String(next),false);
        fields_[id].setDescription(juce::String(next));
        showTime(id,next);
        updateRange(id);
        change(false);
    }catch(const std::exception&){}
}

void WaveTrackEditor::refreshLoopTimes(){
    for(const auto id:{loopStart,loopEnd,loopLength}){
        try{showTime(id,whole(fields_[id],0,static_cast<std::int64_t>(UINT32_MAX)+1));}catch(const std::exception&){}
    }
}

void WaveTrackEditor::updateRange(Field edited){
    const bool loop=edited>=loopStart;
    if(!loop&&selected_<values_.size()&&!values_[selected_].hasSource()){
        updateEmptyRange();
        refreshLoopTimes();
        updateLoop();
        updateSourceLabels();
        return;
    }
    const auto first=loop?loopStart:start,last=loop?loopEnd:end,span=loop?loopLength:length;
    const std::int64_t maximum=loop&&sourceInfo_&&sourceInfo_->pcm.frames?std::min<std::size_t>(sourceInfo_->pcm.frames-1,UINT32_MAX)
        :loop?UINT32_MAX:INT64_MAX;
    const std::int64_t inclusive=loop?1:0;
    const auto read=[&](Field i){
        const auto value=loop?readLoop(i):readTime(i);
        if(i==span&&value<1)throw std::runtime_error("Wave length must be positive");
        return value;
    };
    const auto set=[&](Field i,std::int64_t value){
        showTime(i,value);
        if(loop){
            fields_[i].setText(juce::String(value),false);
            fields_[i].setDescription(juce::String(value));
        }
    };
    const bool keepEnd=!loop&&endLock_.getToggleState();
    const bool keepLength=loop?loopLengthLock_.getToggleState():lengthLock_.getToggleState();
    try{
        if(edited==first&&keepEnd){
            const auto lo=read(first),hi=read(last);
            if(hi>lo)set(span,hi-lo);
        }else if(edited==span&&keepEnd){
            const auto hi=read(last),size=read(span);
            if(size<=hi)set(first,hi-size);
        }else if(edited==last&&keepLength){
            const auto hi=read(last),size=read(span)-inclusive;
            if(size<=hi)set(first,hi-size);
        }else if(edited==last||(loop&&edited==first&&!keepLength)){
            const auto lo=read(first),hi=read(last);
            if(hi>lo)set(span,hi-lo+inclusive);
        }else{
            const auto lo=read(first),size=read(span)-inclusive;
            if(lo<=maximum-size)set(last,lo+size);
        }
    }catch(const std::exception&){
        // An incomplete number can remain in the focused field until Apply or Escape.
    }
    if(loop)updateLoop();
    else{
        refreshLoopTimes();
        updateLoop();
        updateSourceLabels();
    }
}

void WaveTrackEditor::updateLoop(){
    const bool enabled=useLoop_.getToggleState();
    const auto sourceLoop=sourceInfo_?sourceInfo_->loop:std::nullopt;
    loopLengthLock_.setEnabled(enabled);
    for(const auto id:{loopStart,loopEnd,loopLength}){
        const bool editable=enabled&&(id!=loopLength||!loopLengthLock_.getToggleState());
        const auto i=static_cast<std::size_t>(id-loopStart);
        if(fields_[id].isEnabled()!=editable){
            fields_[id].setEnabled(editable);
            fields_[id].setColour(juce::TextEditor::backgroundColourId,juce::Colour(editable?0xffffffff:0xffdedede));
            fields_[id].setColour(juce::TextEditor::textColourId,juce::Colour(editable?0xff000000:0xff646464));
            fields_[id].applyColourToAllText(fields_[id].findColour(juce::TextEditor::textColourId),true);
            fields_[id].invalidateAccessibilityHandler();
        }
        times_[id]->setEnabled(editable&&sourceInfo_.has_value());
        increaseLoopSamples_[i].setEnabled(editable&&sourceInfo_.has_value());
        decreaseLoopSamples_[i].setEnabled(editable&&sourceInfo_.has_value());
        sourceLoopSamples_[i].setVisible(sourceLoop.has_value());
        TimeParts fields;
        if(sourceLoop){
            const auto count=static_cast<std::int64_t>(sourceLoop->end)-sourceLoop->start+1;
            const auto samples=id==loopStart?sourceLoop->start:id==loopEnd?sourceLoop->end:count;
            try{fields=timeFields(id,samples,sourceLoop->start);}catch(const std::exception&){}
            sourceLoopSamples_[i].setText(juce::String(samples),juce::dontSendNotification);
        }
        for(std::size_t column=0;column<fields.size();++column){
            auto& label=sourceLoopTimes_[i][column];
            label.setVisible(sourceLoop&&(column==0||tempo_||compactClock()));
            label.setText(fields[column],juce::dontSendNotification);
        }
    }
}

void WaveTrackEditor::updateSourceLabels(){
    const bool empty=selected_<values_.size()&&!values_[selected_].hasSource();
    juce::String naturalEnd=empty?"":"Source end: —",naturalLength=empty?"":"Source length: —",samples="Offset samples: —";
    juce::String placementSamples,offsetSampleCount,sourceSampleCount;
    TimeParts endColumns{},lengthColumns{};
    if(sourceInfo_){
        const auto& pcm=sourceInfo_->pcm;
        try{
            const auto duration=roundedScale(static_cast<std::int64_t>(pcm.frames),referencePerSecond,pcm.sampleRate);
            const auto time=readTime(start);
            const auto offsetTime=readTime(offset);
            if(tempo_){
                const auto seconds=tempo_->seconds(time);
                const auto fullSourceEnd=tempo_->ticks(seconds+static_cast<double>(duration)/referencePerSecond);
                endColumns=musicalTimeText(*meter_,fullSourceEnd,false);
                lengthColumns=musicalTimeText(*meter_,fullSourceEnd-time,true);
            }else{
                lengthColumns=compactClockText(duration);
                const auto remaining=std::max<std::int64_t>(0,duration-offsetTime);
                if(time<=INT64_MAX-remaining){
                    endColumns=compactClockText(time+remaining);
                    naturalEnd="Source end: "+clockText(time+remaining);
                }
            }
            const auto durationText=tempo_?timeText(lengthColumns):clockText(duration);
            naturalLength="Source length: "+durationText+" ("+juce::String(static_cast<juce::int64>(pcm.frames))+" samples)";
            sourceSampleCount=juce::String(static_cast<juce::int64>(pcm.frames));
            const auto offsetFrames=roundedScale(offsetTime,pcm.sampleRate,referencePerSecond);
            offsetSampleCount=juce::String(offsetFrames);
            samples="Offset samples: "+offsetSampleCount;
            const auto span=readTime(length);
            if(!tempo_)placementSamples=juce::String(roundedScale(span,pcm.sampleRate,referencePerSecond));
            else if(time<=INT64_MAX-span){
                const auto& saved=values_[selected_].placement;
                auto endTime=tempo_->seconds(time+span);
                if(time==saved.time&&time+span==dm::waveDisplaySpan(values_[selected_],*tempo_).second)
                    endTime=tempo_->seconds(saved.time+saved.duration)-static_cast<double>(offsetTime)/referencePerSecond;
                const auto seconds=std::max(0.0,endTime-tempo_->seconds(time));
                placementSamples=juce::String(std::llround(seconds*pcm.sampleRate));
            }
            if(tempo_)naturalEnd="Source end: "+timeText(endColumns);
        }catch(const std::exception&){}
    }
    sourceEnd_.setText(naturalEnd,juce::dontSendNotification);
    sourceLength_.setText(naturalLength,juce::dontSendNotification);
    const bool compact=propertiesOnly_;
    offsetSamples_.setText(compact?offsetSampleCount:samples,juce::dontSendNotification);
    offsetSamples_.setTitle(compact?"Offset samples":"");
    lengthSamples_.setText(placementSamples,juce::dontSendNotification);
    lengthSamples_.setTitle("Length samples");
    sourceSamples_.setText(sourceSampleCount,juce::dontSendNotification);
    sourceSamples_.setTitle("Source samples");
    sourceEndCaption_.setVisible(compact);
    sourceLengthCaption_.setVisible(compact);
    sourceSamples_.setVisible(compact);
    sourceEnd_.setVisible(!compact);
    sourceLength_.setVisible(!compact);
    lengthSamples_.setVisible(compact);
    waveSamplesHeading_.setVisible(compact);
    for(std::size_t i=0;i<endColumns.size();++i){
        compactSourceEnd_[i].setVisible(compact);
        compactSourceLength_[i].setVisible(compact);
        const auto column=tempo_?timeColumns[i]:clockColumns[i];
        compactSourceEnd_[i].setTitle("Source End "+juce::String(column));
        compactSourceLength_[i].setTitle("Source Length "+juce::String(column));
        compactSourceEnd_[i].setText(endColumns[i],juce::dontSendNotification);
        compactSourceLength_[i].setText(lengthColumns[i],juce::dontSendNotification);
    }
}

void WaveTrackEditor::changePart(PartAction action){
    if(action!=PartAction::add&&selectedPart_>=partValues_.size())return;
    try{
        dm::WavePartSettings settings=selectedPart_<partValues_.size()?partValues_[selectedPart_].settings:dm::WavePartSettings{};
        if(action==PartAction::apply){
            settings.pchannel=static_cast<std::uint32_t>(whole(partFields_[0],1,0xfffffffcu)-1);
            settings.volume=static_cast<std::int32_t>(whole(partFields_[1],-9600,0));
            settings.variations=variationBits(partFields_[2]);
            if(!settings.variations)throw std::runtime_error("Enable at least one Wave Part variation");
        }
        const bool edited=document->apply(action==PartAction::add?"Add Wave Part":action==PartAction::remove?"Delete Empty Wave Part":"Wave Part Settings",[&](auto& root){
            if(action==PartAction::add)dm::addWavePart(root,track,settings);
            else if(action==PartAction::remove)dm::deleteEmptyWavePart(root,partValues_[selectedPart_].address);
            else{
                const auto lock=static_cast<std::uint32_t>(whole(variationLock_,0,UINT32_MAX));
                const auto mode=static_cast<std::uint32_t>(variationMode_.getSelectedId()-1);
                dm::changeWavePart(root,partValues_[selectedPart_].address,settings,dm::WaveVariationSettings{lock,mode});
                dm::setWaveTrackPersistControl(root,track,persistVariations_.getToggleState());
                dm::setWaveTrackSyncVariations(root,track,syncVariations_.getToggleState());
                if(validateEdit)validateEdit(root);
            }
        });
        if(action==PartAction::add){selectedPart_=partValues_.size();selected_=0;}
        if(action==PartAction::remove&&edited&&partStructureChanged)partStructureChanged();
        refreshDocument();if(edited&&changed)changed();
    }catch(const std::exception& e){configure();if(failure)failure(e.what());}
}

void WaveTrackEditor::changeVariations(std::size_t index){
    if(multiplePart_||selected_>=values_.size())return;
    const auto& event=values_[selected_];
    const auto bit=std::uint32_t{1}<<index;
    const auto enabled=(event.variations&event.partVariations)^bit;
    if(!enabled){
        variations_[index].setToggleState(true,juce::dontSendNotification);
        return;
    }
    bool edited=false;
    try{
        edited=document->apply("Wave Variation",[&](auto& root){
            dm::setWaveItemVariations(root,event.address,enabled);
        });
    }catch(const std::exception& e){
        variations_[index].setToggleState((event.variations&bit)!=0,juce::dontSendNotification);
        if(failure)failure(e.what());
        return;
    }
    if(!edited)return;
    refreshDocument();
    // Refreshing the timeline can replace this sheet if the Wave is now hidden.
    const auto update=changed;
    if(update)update();
}

void WaveTrackEditor::change(bool remove){
    if(multiplePart_||selected_>=values_.size())return;
    try{
        const auto& event=values_[selected_];
        const auto at=event.address;
        const auto replacement=pendingSource();
        const bool edited=document->apply(remove?"Delete Wave Event":replacement?"Change Wave Source":"Wave Placement",[&](auto& root){
            if(remove)dm::deleteWaveItem(root,at);
            else{
                dm::WavePlacement p;
                p.time=readTime(start);
                p.offset=readTime(offset);
                p.duration=readTime(length);
                const auto stop=readTime(end);
                const bool offsetRange=tempo_&&event.hasSource()&&event.placement.offset>0;
                if((event.hasSource()||replacement)&&(stop<p.time||stop-p.time!=p.duration||(!offsetRange&&stop==p.time)))
                    throw std::runtime_error("Wave Start, End and Length must describe the same positive range");
                if(offsetRange){
                    const auto [previousStart,previousEnd]=dm::waveDisplaySpan(event,*tempo_);
                    if((p.time==previousStart&&stop==previousEnd)||(previousStart==previousEnd&&p.duration==0))
                        p.duration=event.placement.duration;
                    else p.duration=tempo_->ticks(tempo_->seconds(stop)+
                        static_cast<double>(event.placement.offset)/referencePerSecond)-p.time;
                }
                p.volume=static_cast<std::int32_t>(readPerformance(fields_[attenuation],-9600,0,propertiesOnly_));
                p.pitch=static_cast<std::int32_t>(readPerformance(fields_[fineTune],-12000,12000,propertiesOnly_));
                std::uint32_t first=0,last=0;
                if(useLoop_.getToggleState()){
                    if(compactClock())for(const auto id:{loopStart,loopEnd,loopLength}){
                        if(fields_[id].getText()==fields_[id].getDescription())continue;
                        commitClockLoopSampleText(id);
                        break;
                    }
                    first=static_cast<std::uint32_t>(readLoop(loopStart));
                    last=static_cast<std::uint32_t>(readLoop(loopEnd));
                    const auto count=readLoop(loopLength);
                    if(last<=first||static_cast<std::int64_t>(last)-first+1!=count)
                        throw std::runtime_error("Wave loop needs at least two samples and matching Start, End and Length");
                }
                std::uint32_t mask=0;
                for(std::size_t i=0;i<variations_.size();++i)
                    if(variations_[i].isEnabled()&&variations_[i].getToggleState())mask|=std::uint32_t{1}<<i;
                if(mask==(event.variations&event.partVariations))mask=event.variations;
                std::optional<std::int32_t> logicalTime;
                if(!event.clockTime){
                    const auto logical=readTime(belongsTo);
                    if(logical<INT32_MIN||logical>INT32_MAX)throw std::runtime_error("Belongs To is outside the supported range");
                    logicalTime=static_cast<std::int32_t>(logical);
                    if(logical==event.logicalTime&&p.time!=event.placement.time){
                        if(p.time>INT32_MAX)throw std::runtime_error("Wave placement exceeds the Segment length limit");
                        logicalTime=dm::waveLogicalTimeAfterMove(event,*meter_,p.time);
                    }
                }
                if(replacement){
                    auto candidate=event;
                    candidate.placement=p;
                    candidate.loopStart=first;candidate.loopEnd=last;
                    desktop::validateWavePlacements(replacement->root(),{&candidate,1});
                }
                dm::placeWaveOnTimeline(root,at,p.time,p.duration);
                if(replacement)dm::assignWaveItemSource(root,at,replacement->root());
                dm::changeWaveItem(root,at,p,first,last,mask,
                    dm::WaveRandomization{static_cast<std::uint16_t>(readPerformance(fields_[volumeRange],0,UINT16_MAX,propertiesOnly_)),
                        static_cast<std::uint16_t>(readPerformance(fields_[pitchRange],0,UINT16_MAX,propertiesOnly_))},logicalTime);
                if(first||last)dm::setWaveItemDesignLoop(root,at,{first,last});
                else if(!replacement&&event.clockTime&&(event.loopStart||event.loopEnd))
                    dm::setWaveItemDesignLoop(root,at,{event.loopStart,event.loopEnd});
                else if((replacement||!event.clockTime||!event.designLoop)&&sourceInfo_&&sourceInfo_->loop)
                    dm::setWaveItemDesignLoop(root,at,*sourceInfo_->loop);
                dm::setWaveItemInvalidation(root,at,ignoreLoops_.getToggleState(),noInvalidate_.getToggleState());
                dm::setWaveItemStreaming(root,at,streamEvent_.getToggleState());
                if(validateEdit)validateEdit(root);
            }
        });
        if(edited&&!remove&&!replacement&&event.clockTime&&(event.loopStart||event.loopEnd)
            &&!useLoop_.getToggleState()&&rememberSessionLoopRange)rememberSessionLoopRange(event);
        if(remove&&edited&&partStructureChanged)partStructureChanged();
        refreshDocument();if(edited&&changed)changed();
    }catch(const std::exception& e){configure();if(failure)failure(e.what());}
}

void WaveTrackEditor::paint(juce::Graphics& output){
    desktop::paintClassicControl(output, getLocalBounds(), "Wave item property background", [&](juce::Graphics& g) {
        g.fillAll(propertiesOnly_ ? ProducerPropertyTabLook::windowColour() : juce::Colour(0xffc0c0c0));
    });
}
void WaveTrackEditor::InsetLabel::paintOverChildren(juce::Graphics& output){
    if(!inset)return;
    const auto bounds=getLocalBounds();
    desktop::paintClassicControl(output,bounds,"Wave property readout frame",[&](juce::Graphics& g){
        drawProducerInsetTextFrame(g,bounds,true);
    });
}
void WaveTrackEditor::resized(){
    const auto w=getWidth();
    parts_.setBounds(6,4,std::max(90,w-250),24);
    addPart_.setBounds(w-238,4,94,24);removePart_.setBounds(w-138,4,132,24);
    const int partWidth=std::max(80,(w-136)/3);
    for(std::size_t i=0;i<partFields_.size();++i){
        const int x=6+static_cast<int>(i)*(partWidth+4);
        partLabels_[i].setBounds(x,32,partWidth,20);partFields_[i].setBounds(x,54,partWidth,24);
    }
    applyPart_.setBounds(w-106,54,100,24);
    lockLabel_.setBounds(6,80,partWidth,20);variationLock_.setBounds(6,100,partWidth,24);
    modeLabel_.setBounds(10+partWidth,80,partWidth,20);variationMode_.setBounds(10+partWidth,100,partWidth,24);
    const auto togglesX=14+partWidth*2;
    persistVariations_.setBounds(togglesX,76,std::max(110,w-togglesX-6),24);
    syncVariations_.setBounds(togglesX,100,std::max(110,w-togglesX-6),24);
    items_.setBounds(6,128,std::max(100,w-116),24);source_.setBounds(w-104,128,98,24);
    sources_.setBounds(6,156,std::max(100,w-170),24);insert_.setBounds(w-158,156,152,24);
    apply_.setBounds(6,184,150,24);revert_.setBounds(162,184,140,24);remove_.setBounds(308,184,120,24);
    notice_.setBounds(6,getHeight()-44,w-12,42);
    if(propertiesOnly_){
        apply_.setBounds(6,getHeight()-30,112,24);
        revert_.setBounds(124,getHeight()-30,112,24);
        source_.setBounds(w-104,getHeight()-30,98,24);
        tabs_.setBounds(6,4,w-12,getHeight()-(multiplePart_?10:40));
    }else tabs_.setBounds(6,214,w-12,std::max(0,notice_.getY()-218));
    const int pageWidth=tabs_.getWidth()-2;
    if(propertiesOnly_){
        layoutFloatingPages(pageWidth);
        return;
    }
    const int timeWidth=std::clamp(pageWidth-235,120,288);
    const auto timeRow=[&](Field value,int y){
        labels_[value].setBounds(8,y,120,24);
        times_[value]->setBounds(128,y,timeWidth,24);
    };
    const int detailX=140+timeWidth;
    const int detailWidth=std::max(0,pageWidth-detailX-8);
    waveName_.setBounds(8,6,120,26);
    placementSource_.setBounds(128,6,std::max(0,pageWidth-136),26);
    waveTimeHeading_.setBounds(128,35,timeWidth,18);
    loopTimeHeading_.setBounds(128,35,timeWidth,18);
    for(std::size_t i=0;i<timeColumns.size();++i){
        const auto x=128+static_cast<int>(i)*timeWidth/4;
        waveTimeColumns_[i].setBounds(x,35,timeWidth/4,18);
        loopTimeColumns_[i].setBounds(x,35,timeWidth/4,18);
    }
    timeRow(start,55);timeRow(end,85);timeRow(length,115);timeRow(offset,145);
    endLock_.setBounds(detailX,85,94,24);
    lengthLock_.setBounds(detailX,115,112,24);
    sourceEnd_.setBounds(8,175,std::max(0,pageWidth-16),24);
    sourceLength_.setBounds(8,200,std::max(0,pageWidth-16),24);
    offsetSamples_.setBounds(detailX,145,detailWidth,24);
    useLoop_.setBounds(8,7,118,24);
    samplesHeading_.setBounds(detailX,35,100,18);
    for(const auto id:{loopStart,loopEnd,loopLength}){
        const auto i=static_cast<std::size_t>(id-loopStart);
        const int y=55+static_cast<int>(id-loopStart)*30;
        timeRow(id,y);
        const auto sampleWidth=std::min(100,detailWidth);
        if(sourceLoopSamples_[i].isVisible()){
            times_[id]->setBounds(128,y,timeWidth,18);
            juce::Rectangle<int> sourceBounds{128,y+17,timeWidth,13};
            if(tempo_){
                for(std::size_t column=0;column<sourceLoopTimes_[i].size();++column){
                    const auto width=sourceBounds.getWidth()/static_cast<int>(sourceLoopTimes_[i].size()-column);
                    sourceLoopTimes_[i][column].setBounds(sourceBounds.removeFromLeft(width));
                }
            }else sourceLoopTimes_[i][0].setBounds(sourceBounds);
            sourceLoopSamples_[i].setBounds(detailX,y+17,sampleWidth,13);
        }
        fields_[id].setBounds(detailX,y,sampleWidth,sourceLoopSamples_[i].isVisible()?18:24);
    }
    loopLengthLock_.setBounds(128,148,145,24);
    const int column=std::max(0,(pageWidth-24)/2);
    const std::array performanceFields{attenuation,fineTune,volumeRange,pitchRange,belongsTo};
    for(std::size_t i=0;i<performanceFields.size();++i){
        const int x=8+static_cast<int>(i%2)*(column+8),y=6+static_cast<int>(i/2)*42;
        labels_[performanceFields[i]].setBounds(x,y,column,18);
        if(performanceFields[i]==belongsTo)times_[belongsTo]->setBounds(x,y+18,column,23);
        else fields_[performanceFields[i]].setBounds(x,y+18,column,23);
    }
    ignoreLoops_.setBounds(column+16,90,column,24);
    noInvalidate_.setBounds(8,137,column,24);
    streamEvent_.setBounds(column+16,137,column,24);
    const int variationWidth=std::max(0,(pageWidth-16)/8);
    for(std::size_t i=0;i<variations_.size();++i)
        variations_[i].setBounds(8+static_cast<int>(i%8)*variationWidth,8+static_cast<int>(i/8)*28,variationWidth,26);
}

void WaveTrackEditor::layoutFloatingPages(int pageWidth){
    constexpr int timeX=63,timeWidth=202,columnWidth=timeWidth/4,samplesX=304;
    waveTimeHeading_.setBounds(timeX,25,timeWidth,15);
    loopTimeHeading_.setBounds(timeX,29,timeWidth,18);
    waveName_.setBounds(7,5,53,20);
    placementSource_.setBounds(timeX,5,pageWidth-timeX-9,19);
    for(std::size_t i=0;i<timeColumns.size();++i){
        const auto x=timeX+static_cast<int>(i)*columnWidth;
        waveTimeColumns_[i].setBounds(x,25,columnWidth,15);
        loopTimeColumns_[i].setBounds(x,29,columnWidth,18);
        compactSourceEnd_[i].setBounds(x,77,columnWidth,15);
        compactSourceLength_[i].setBounds(x,113,columnWidth,15);
    }
    constexpr std::array rows{41,60,96,132};
    for(std::size_t i=0;i<rows.size();++i){
        labels_[i].setBounds(7,rows[i],55,19);
        times_[i]->setBounds(timeX,rows[i],timeWidth,18);
    }
    endLock_.setBounds(272,59,22,20);
    lengthLock_.setBounds(272,95,22,20);
    waveSamplesDivider_.setBounds(samplesX-7,25,2,125);
    waveSamplesHeading_.setBounds(samplesX,25,70,15);
    lengthSamples_.setBounds(samplesX,96,70,18);
    offsetSamples_.setBounds(samplesX,132,70,18);
    sourceEnd_.setBounds(timeX,77,pageWidth-timeX-7,17);
    sourceLength_.setBounds(7,114,pageWidth-14,16);
    sourceEndCaption_.setBounds(16,77,45,15);
    sourceLengthCaption_.setBounds(16,113,45,15);
    sourceSamples_.setBounds(samplesX,113,70,15);
    useLoop_.setBounds(7,5,100,20);
    constexpr int loopTimeX=57,loopTimeWidth=211,loopSamplesX=309,loopSampleWidth=67;
    samplesHeading_.setBounds(loopSamplesX+7,29,62,18);
    loopSamplesDivider_.setBounds(loopSamplesX-7,30,2,122);
    for(std::size_t col=0;col<timeColumns.size();++col)
        loopTimeColumns_[col].setBounds(loopTimeX+static_cast<int>(col)*loopTimeWidth/4,29,loopTimeWidth/4,18);
    for(const auto id:{loopStart,loopEnd,loopLength}){
        const auto i=static_cast<std::size_t>(id-loopStart);
        const auto y=47+static_cast<int>(i)*36;
        labels_[id].setBounds(7,y,55,19);
        if(id==loopEnd)labels_[id].setText("End",juce::dontSendNotification);
        times_[id]->setBounds(loopTimeX,y,loopTimeWidth,18);
        fields_[id].setBounds(loopSamplesX,y,loopSampleWidth-13,18);
        increaseLoopSamples_[i].setBounds(loopSamplesX+loopSampleWidth-13,y,13,9);
        decreaseLoopSamples_[i].setBounds(loopSamplesX+loopSampleWidth-13,y+9,13,9);
        for(std::size_t col=0;col<timeColumns.size();++col)
            sourceLoopTimes_[i][col].setBounds(loopTimeX+static_cast<int>(col)*loopTimeWidth/4,y+18,loopTimeWidth/4,14);
        sourceLoopSamples_[i].setBounds(loopSamplesX,y+18,loopSampleWidth,14);
    }
    loopLengthLock_.setBounds(274,118,22,20);
    constexpr std::array performanceFields{attenuation,volumeRange,fineTune,pitchRange};
    const std::array labels{"Attenuation","Range","Fine Tune","Range"};
    const std::array units{&volumeUnit_,&volumeRangeUnit_,&pitchUnit_,&pitchRangeUnit_};
    for(std::size_t i=0;i<performanceFields.size();++i){
        const auto id=performanceFields[i];
        const auto y=5+static_cast<int>(i)*21;
        labels_[id].setText(labels[i],juce::dontSendNotification);
        labels_[id].setBounds(12,y,71,18);
        performanceSliders_[i].setBounds(83,y,164,18);
        fields_[id].setBounds(265,y,44,18);
        increasePerformance_[i].setBounds(309,y,14,9);
        decreasePerformance_[i].setBounds(309,y+9,14,9);
        units[i]->setBounds(327,y,48,18);
    }
    noInvalidate_.setBounds(13,96,96,19);
    ignoreLoops_.setBounds(108,96,223,19);
    labels_[belongsTo].setBounds(12,137,71,18);
    belongsBar_.setBounds(82,119,46,17);
    belongsBeat_.setBounds(131,119,46,17);
    times_[belongsTo]->setBounds(82,137,98,18);
    streamEvent_.setBounds(13,157,205,18);
    variationName_.setBounds(20,12,134,19);
    variationCaption_.setBounds(160,12,pageWidth-162,19);
    constexpr int cell=38;
    for(std::size_t i=0;i<variations_.size();++i)
        variations_[i].setBounds(17+static_cast<int>(i%8)*cell,59+static_cast<int>(i/8)*24,cell,19);
}

WaveTrackProperties::WaveTrackProperties(std::shared_ptr<producer::project::Document> source,dm::WavePartAddress part)
    :DocumentEditor(std::move(source)),address(part),
     playback_{ProducerCheckBox{"Enable Play"},ProducerCheckBox{"Enable Control"},
         ProducerCheckBox{"Send Notifications"},ProducerCheckBox{"Use Clocktime"},ProducerCheckBox{"Audition (Design) Only"}},
     control_{ProducerCheckBox{"Override Primary"},ProducerCheckBox{"Override All"},ProducerCheckBox{"Fallback"},
         ProducerCheckBox{"Controlling Segment: Override Primary"},ProducerCheckBox{"Controlling Segment: Override Notification"}},
     compose_{ProducerCheckBox{"Recompose on Play"},ProducerCheckBox{"Recompose on Loop"}}{
    static WavePropertiesTabLook tabLook;
    static WavePropertiesSliderLook sliderLook;
    addAndMakeVisible(tabs_);
    tabs_.setLookAndFeel(&tabLook);
    tabs_.setColour(juce::TabbedComponent::backgroundColourId, juce::Colours::transparentBlack);
    tabs_.setTabBarDepth(23);
    const auto surface=juce::Colour(0xffededed);
    tabs_.addTab(TRANS("Track Group Assignment"),surface,&groupPage_,false);
    tabs_.addTab(TRANS("Flags"),surface,&flagsPage_,false);
    tabs_.addTab(TRANS("Wave Track"),surface,&trackPage_,false);
    tabs_.addTab(TRANS("Wave Part"),surface,&partPage_,false);
    tabs_.setCurrentTabIndex(3);

    const auto label=[](juce::Component& page,juce::Label& item,const char* title){
        page.addAndMakeVisible(item);
        item.setText(title,juce::dontSendNotification);
        item.setFont(juce::FontOptions(12));
    };
    groupPage_.addAndMakeVisible(groupFrame_);
    groupPage_.addAndMakeVisible(group_);
    label(groupPage_,groupLabel_,"Track Group:");
    label(groupPage_,groupNotice_,"(Wave Tracks can belong to only a single\nTrack Group at any given time.)");
    for(int group=1;group<=32;++group)group_.addItem(juce::String(group),group);
    group_.setTitle("Track Group");
    group_.onChange=[this]{
        if(const auto value=group_.getSelectedId();value>0)
            commit("Wave Track Group",[&](auto& root){dm::setTrackGroups(root,address.track,std::uint32_t{1}<<(value-1));});
    };
    for(auto* frame:{&playbackFrame_,&controlFrame_,&composeFrame_})flagsPage_.addAndMakeVisible(*frame);
    for(auto* controls:{&playback_,&control_})for(auto& box:*controls){
        flagsPage_.addAndMakeVisible(box);
        box.setEnabled(false);
    }
    for(auto& box:compose_){flagsPage_.addAndMakeVisible(box);box.setEnabled(false);}

    trackPage_.addAndMakeVisible(trackFlagsFrame_);
    trackPage_.addAndMakeVisible(sync_);
    trackPage_.addAndMakeVisible(reset_);
    sync_.onClick=[this]{
        commit("Lock Wave Variations",[this](auto& root){dm::setWaveTrackSyncVariations(root,address.track,sync_.getToggleState());});
    };
    reset_.onClick=[this]{
        commit("Reset Wave Variation Order",[this](auto& root){dm::setWaveTrackPersistControl(root,address.track,!reset_.getToggleState());});
    };
    trackPage_.setFocusContainerType(juce::Component::FocusContainerType::keyboardFocusContainer);
    partPage_.setFocusContainerType(juce::Component::FocusContainerType::keyboardFocusContainer);
    label(trackPage_,trackGainLabel_,"Attenuation:");
    label(trackPage_,trackUnit_,"dB");
    label(partPage_,partNameLabel_,"Name:");
    label(partPage_,pchannelLabel_,"PChannel:");
    label(partPage_,partGainLabel_,"Attenuation:");
    label(partPage_,partUnit_,"dB");
    label(partPage_,playLabel_,"Play:");
    label(partPage_,lockLabel_,"Lock ID:");
    for(auto* component:std::initializer_list<juce::Component*>{&partName_,&pchannel_,&channelUp_,&channelDown_,&pchannelName_,&variationFrame_,&play_,&lock_})
        partPage_.addAndMakeVisible(*component);
    partName_.setTitle("Wave Part Name");
    pchannel_.setTitle("Wave Part PChannel");
    pchannelName_.setTitle("Project PChannel Name");
    const auto editPart=[this](const std::string& name,const std::function<void(dm::WavePart&)>& edit){
        commit(name,[&](auto& root){
            auto parts=dm::inspectWaveParts(root);
            const auto part=std::ranges::find(parts,address,&dm::WavePart::address);
            if(part==parts.end())return;
            edit(*part);
            dm::changeWavePart(root,address,part->settings,part->variation);
        });
    };
    partName_.onReturnKey=partName_.onFocusLost=[this]{
        if(!isShowing())return;
        if(partName_.getText()==partName_.getDescription())return;
        commit("Wave Part Name",[this](auto& root){dm::setWavePartName(root,address,partName_.getText().toStdString());});
    };
    const auto setChannel=[this,editPart](int delta){
        try{
            const auto value=whole(pchannel_,1,0xfffffffcu)+delta;
            if(value<1||value>0xfffffffcu){refreshDocument();return;}
            editPart("Wave Part PChannel",[&](auto& part){part.settings.pchannel=static_cast<std::uint32_t>(value-1);});
        }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
    };
    pchannel_.onReturnKey=pchannel_.onFocusLost=[this,setChannel]{
        if(isShowing()&&pchannel_.getText()!=pchannel_.getDescription())setChannel(0);
    };
    pchannelName_.onReturnKey=pchannelName_.onFocusLost=[this]{
        if(!isShowing()||!renamePChannel||pchannelName_.getText()==pchannelName_.getDescription())return;
        try {
            const auto channel=whole(pchannel_.getDescription(),1,0xfffffffcu)-1;
            renamePChannel(static_cast<std::uint32_t>(channel),pchannelName_.getText());
            refreshDocument();
        }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
    };
    channelUp_.setTitle("Increase Wave Part PChannel");
    channelDown_.setTitle("Decrease Wave Part PChannel");
    channelUp_.onClick=[setChannel]{setChannel(1);};
    channelDown_.onClick=[setChannel]{setChannel(-1);};
    play_.setTitle("Wave Part Play order");
    play_.addItem(TRANS("in random order"),2);
    play_.addItem(TRANS("in order from first"),1);
    play_.addItem(TRANS("in order from random"),3);
    play_.addItem(TRANS("with no repeats"),4);
    play_.addItem(TRANS("by shuffling"),5);
    play_.onChange=[this,editPart]{
        if(const auto value=play_.getSelectedId();value>=1&&value<=5)
            editPart("Wave Part Play Order",[&](auto& part){part.variation.mode=static_cast<std::uint32_t>(value-1);});
    };
    lock_.setTitle("Wave Part Lock ID");
    lock_.onChange=[this,editPart]{
        if(const auto value=lock_.getSelectedId();value>0&&value<=256)
            editPart("Wave Part Lock ID",[&](auto& part){part.variation.lock=static_cast<std::uint32_t>(value-1);});
    };
    for(auto* field:{&partName_,&pchannel_,&pchannelName_,&partGain_,&trackGain_}){
        field->setFont(juce::FontOptions(12));
        field->setSelectAllWhenFocused(true);
        field->onEscapeKey=[this]{refreshDocument();};
    }
    const auto setupGain=[&](juce::Component& page,juce::Slider& slider,juce::TextEditor& field,
        ProducerSpinButton& up,ProducerSpinButton& down,bool& dragging,const char* name,std::function<void(std::int32_t)> set){
        page.addAndMakeVisible(slider);
        page.addAndMakeVisible(field);
        page.addAndMakeVisible(up);
        page.addAndMakeVisible(down);
        slider.setLookAndFeel(&sliderLook);
        slider.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        slider.setRange(-96,0,0.01);
        slider.setWantsKeyboardFocus(true);
        slider.setTitle(juce::String(name)+" slider");
        field.setTitle(name);
        slider.onDragStart=[&dragging]{dragging=true;};
        slider.onValueChange=[&slider,&field,&dragging,set]{
            const auto value=static_cast<std::int32_t>(std::llround(slider.getValue()*100));
            if(dragging)field.setText(performanceText(value,value%10?2:1),false);
            else set(value);
        };
        slider.onDragEnd=[&slider,&dragging,set]{
            dragging=false;
            set(static_cast<std::int32_t>(std::llround(slider.getValue()*100)));
        };
        field.onReturnKey=field.onFocusLost=[this,&field,set]{
            if(!isShowing()||field.getText()==field.getDescription())return;
            try{set(static_cast<std::int32_t>(readPerformance(field,-9600,0,true)));}
            catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
        };
        for(const auto& [button,delta]:{std::pair{&up,10},std::pair{&down,-10}}){
            button->setTitle(juce::String(delta>0?"Increase ":"Decrease ")+name);
            button->onClick=[this,&field,set,delta]{
                try {
                    const auto value=readPerformance(field,-9600,0,true);
                    set(static_cast<std::int32_t>(std::clamp<std::int64_t>(value+delta,-9600,0)));
                }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
            };
        }
    };
    setupGain(partPage_,partSlider_,partGain_,partGainUp_,partGainDown_,partGainDragging_,"Wave Part Attenuation (dB)",[editPart](std::int32_t value){
        editPart("Wave Part Attenuation",[&](auto& part){part.settings.volume=value;});
    });
    setupGain(trackPage_,trackSlider_,trackGain_,trackGainUp_,trackGainDown_,trackGainDragging_,"Wave Track Attenuation (dB)",[this](std::int32_t value){
        commit("Wave Track Attenuation",[&](auto& root){dm::setWaveTrackAttenuation(root,address.track,value);});
    });
    const auto focusOrder=[](std::initializer_list<juce::Component*> controls){
        int index=1;
        for(auto* control:controls)control->setExplicitFocusOrder(index++);
    };
    focusOrder({&partName_,&pchannel_,&pchannelName_,&partSlider_,&partGain_,&play_,&lock_});
    focusOrder({&trackSlider_,&trackGain_,&sync_,&reset_});
    for(auto* spin:{&channelUp_,&channelDown_,&partGainUp_,&partGainDown_,&trackGainUp_,&trackGainDown_}){
        spin->setWantsKeyboardFocus(false);
        spin->setMouseClickGrabsKeyboardFocus(false);
    }
    setSize(391,211);
}

WaveTrackProperties::~WaveTrackProperties(){
    partSlider_.setLookAndFeel(nullptr);
    trackSlider_.setLookAndFeel(nullptr);
    tabs_.setLookAndFeel(nullptr);
}

void WaveTrackProperties::commit(const std::string& label,const std::function<void(producer::formats::Chunk&)>& edit){
    try{
        const bool edited=document->apply(label,edit);
        refreshDocument();
        if(edited&&changed)changed();
    }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
}

void WaveTrackProperties::selectPart(dm::WavePartAddress part){
    if(address==part)return;
    address=part;
    refreshDocument();
}

void WaveTrackProperties::refreshDocument(){
    const auto parts=dm::inspectWaveParts(document->root());
    const auto part=std::ranges::find(parts,address,&dm::WavePart::address);
    const auto& tracks=document->segment().tracks;
    const auto track=std::ranges::find(tracks,address.track,&dm::TrackInfo::index);
    const bool available=part!=parts.end()&&track!=tracks.end()&&track->classId==dm::waveTrackClass;
    tabs_.setEnabled(available);
    if(!available)return;
    const auto groups=track->groups;
    group_.setSelectedId(std::has_single_bit(groups)?std::countr_zero(groups)+1:0,juce::dontSendNotification);
    group_.setTextWhenNothingSelected("Multiple");
    partName_.setText(part->name.empty()?"Wave":juce::String(part->name),false);
    pchannel_.setText(juce::String(static_cast<juce::int64>(part->settings.pchannel)+1),false);
    pchannelName_.setText(pchannelName?pchannelName(part->settings.pchannel):juce::String{},false);
    pchannelName_.setReadOnly(!renamePChannel);
    for(auto* field:{&partName_,&pchannel_,&pchannelName_})field->setDescription(field->getText());
    const auto mode=static_cast<int>(part->variation.mode)+1;
    if(mode>5&&play_.indexOfItemId(mode)<0)play_.addItem("Unknown ("+juce::String(mode-1)+")",mode);
    play_.setSelectedId(mode,juce::dontSendNotification);
    std::set<unsigned> usedLocks;
    for(const auto& other:parts)if(other.variation.lock>0&&other.variation.lock<=255)
        usedLocks.insert(other.variation.lock);
    unsigned unused=1;
    while(usedLocks.contains(unused))++unused;
    if(unused<=255)usedLocks.insert(unused);
    lock_.clear(juce::dontSendNotification);
    lock_.addItem(TRANS("<None>"),1);
    for(const auto id:usedLocks)lock_.addItem(juce::String(id)+(id==unused?" - create":""),static_cast<int>(id)+1);
    lock_.setSelectedId(part->variation.lock<=255?static_cast<int>(part->variation.lock)+1:0,juce::dontSendNotification);
    if(part->variation.lock>255)lock_.setText(juce::String(static_cast<juce::int64>(part->variation.lock)),juce::dontSendNotification);
    const auto showGain=[](juce::Slider& slider,juce::TextEditor& field,std::int32_t value){
        slider.setValue(value/100.0,juce::dontSendNotification);
        field.setText(performanceText(value,value%10?2:1),false);
        field.setDescription(field.getText());
    };
    showGain(partSlider_,partGain_,part->settings.volume);
    showGain(trackSlider_,trackGain_,dm::waveTrackAttenuation(document->root(),address.track));
    sync_.setToggleState((part->trackFlags&dm::waveTrackSyncVariations)!=0,juce::dontSendNotification);
    reset_.setToggleState((part->trackFlags&dm::waveTrackPersistControl)==0,juce::dontSendNotification);
    const auto flags=dm::trackFlags(document->root(),address.track);
    constexpr std::array<std::uint32_t,5> playbackBits{
        dm::trackPlayEnabled,dm::trackControlEnabled,dm::trackNotificationEnabled,0x40u,0u};
    for(std::size_t i=0;i<playback_.size();++i)
        playback_[i].setToggleState((flags&playbackBits[i])!=0,juce::dontSendNotification);
}

void WaveTrackProperties::paint(juce::Graphics& output){
    desktop::paintClassicControl(output, getLocalBounds(), "Wave track property background", [](juce::Graphics& g) {
        g.fillAll(ProducerPropertyTabLook::windowColour());
    });
}

void WaveTrackProperties::resized(){
    tabs_.setBounds(getLocalBounds().reduced(6,4));
    const auto w=tabs_.getWidth()-2;
    groupFrame_.setBounds(8,9,w-16,92);
    groupLabel_.setBounds(18,26,80,18);
    group_.setBounds(101,26,59,19);
    groupNotice_.setBounds(17,47,w-34,43);
    trackGainLabel_.setBounds(10,14,75,20);
    trackSlider_.setBounds(85,14,172,20);
    trackGain_.setBounds(260,14,40,19);
    trackGainUp_.setBounds(300,14,12,10);
    trackGainDown_.setBounds(300,24,12,9);
    trackUnit_.setBounds(315,14,27,19);
    trackFlagsFrame_.setBounds(10,46,w-20,69);
    sync_.setBounds(24,61,w-44,19);
    reset_.setBounds(24,81,w-44,19);
    partNameLabel_.setBounds(10,13,62,19);
    partName_.setBounds(74,13,110,19);
    pchannelLabel_.setBounds(10,40,62,19);
    pchannel_.setBounds(74,40,33,19);
    channelUp_.setBounds(107,40,12,10);
    channelDown_.setBounds(107,50,12,9);
    pchannelName_.setBounds(124,40,116,19);
    partGainLabel_.setBounds(10,74,66,19);
    partSlider_.setBounds(76,74,172,19);
    partGain_.setBounds(259,74,40,19);
    partGainUp_.setBounds(299,74,12,10);
    partGainDown_.setBounds(299,84,12,9);
    partUnit_.setBounds(313,74,28,19);
    variationFrame_.setBounds(10,103,w-20,66);
    playLabel_.setBounds(53,124,38,20);
    play_.setBounds(91,124,111,20);
    lockLabel_.setBounds(212,124,48,20);
    lock_.setBounds(260,124,91,20);
    playbackFrame_.setBounds(6,4,140,101);
    controlFrame_.setBounds(151,4,w-157,101);
    composeFrame_.setBounds(6,108,140,54);
    for(std::size_t i=0;i<playback_.size();++i){
        const auto y=16+17*static_cast<int>(i);
        playback_[i].setBounds(12,y,129,17);
        control_[i].setBounds(157,y,w-166,17);
    }
    for(std::size_t i=0;i<compose_.size();++i)compose_[i].setBounds(12,119+17*static_cast<int>(i),130,17);
}
