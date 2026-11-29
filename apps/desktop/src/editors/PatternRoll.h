#pragma once

#include "../appearance/ProducerLook.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/formats/style.h>
#include <map>
#include <set>

class PatternRoll final:public juce::Component,private juce::ScrollBar::Listener {
public:
    struct NoteSelection {
        producer::formats::directmusic::StyleNote note;
        producer::formats::directmusic::StyleMeter meter;
        std::uint8_t pitch;
        unsigned measures;
        bool embedded;
    };
    explicit PatternRoll(bool classicPitchRail = false);
    ~PatternRoll() override;
    void showPart(const producer::formats::directmusic::StylePart*,unsigned subChordLevel,std::uint32_t visibleVariations,
                  producer::formats::directmusic::StyleNoteColours colours={},bool keepView=false,
                  std::shared_ptr<const producer::music::HarmonyTimeline> harmony={});
    void selectOnly(std::size_t);
    void selectAll();
    void clearSelection();
    void mirrorSelection(const std::set<std::size_t>&);
    bool hasVisibleNotes() const;
    std::optional<NoteSelection> selectedNote() const;
    void setNotePitch(producer::formats::directmusic::StyleNote&,std::uint8_t) const;
    void zoomBy(double);
    bool canZoomPitch(bool in) const noexcept;
    void zoomPitch(bool in);
    void setGridSnap(bool enabled);
    static constexpr int stylePianoWidth=82;
    static constexpr int timelinePitchRailWidth=16;
    static constexpr int minimumPitchRowHeight=7;
    void setStylePatternEditing(bool enabled);
    void setStylePlaybackPosition(std::optional<producer::music::Tick>);
    bool canInsertAtPatternCursor() const;
    void insertAtPatternCursor();
    bool canInsertAtCursor(producer::music::Tick) const;
    void insertAtCursor(producer::music::Tick);
    void followTimeline(producer::music::Tick first,double ticksPerPixel,int gutterWidth,producer::music::Tick end,
                        producer::music::Tick patternLength);
    void followMotifTimeline(producer::music::Tick first,double ticksPerPixel,producer::music::Tick length);
    void setInstrumentName(juce::String);
    void paintNoteSummary(juce::Graphics&,juce::Rectangle<int>,producer::music::Tick first,double ticksPerPoint) const;
    const std::set<std::size_t>& selection() const noexcept{return selected_;}
    std::function<void(std::optional<std::size_t>)> selectionChanged;
    std::function<void(producer::formats::directmusic::StyleNote)> insert;
    std::function<void(const std::map<std::size_t,producer::formats::directmusic::StyleNote>&,bool resize)> edit;
    std::function<void()> openProperties,deleteSelected;
    std::function<void(producer::music::Tick)> moveTimelineCursor;
    std::function<bool()> timelineActive;
    std::function<std::optional<producer::music::Tick>()> insertionMarker;
    std::function<void(juce::Point<int>)> showTimelineMenu;
    std::function<void(const std::string&)> failure;
    std::function<juce::String(int)> pianoKeyLabel;

    void resized() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;
private:
    void paintRoll(juce::Graphics&);
    using Note=producer::formats::directmusic::StyleNote;
    using Tick=producer::music::Tick;
    struct DrawNote {Note value;int pitch;};
    enum class Gesture {none,move,resizeStart,resizeEnd,lasso};
    const producer::formats::directmusic::StylePart* part_=nullptr;
    std::shared_ptr<const producer::music::HarmonyTimeline> harmony_;
    std::optional<producer::formats::Guid> identity_;
    unsigned level_=0;
    std::uint32_t mask_=UINT32_MAX;
    producer::formats::directmusic::StyleNoteColours noteColours_;
    juce::ScrollBar horizontal_{false};
    std::unique_ptr<juce::ScrollBar> vertical_;
    const int pitchRailWidth_;
    ProducerZoomButton pitchIn_{true},pitchOut_{false};
    Tick left_=0;
    std::optional<Tick> timelineEnd_;
    Tick patternLength_=0;
    double zoom_=1;
    int timelineGutter_=0;
    bool gridSnap_=false,stylePatternEditing_=false;
    bool motifTimeline_=false;
    std::optional<Tick> patternCursor_;
    std::optional<Tick> stylePlaybackPosition_;
    int topPitch_=72,keyHeight_=13,cursorPitch_=72;
    Gesture gesture_=Gesture::none;
    std::set<std::size_t> selected_,originalSelection_;
    std::map<std::size_t,DrawNote> originalNotes_,preview_;
    std::vector<std::optional<int>> pitches_;
    std::optional<std::size_t> anchorNote_;
    juce::Point<float> anchor_;
    juce::Rectangle<float> lasso_;

    juce::Rectangle<int> gridBounds() const;
    int gridTop() const;
    int gridLeft() const;
    float x(Tick) const;
    Tick time(float x) const;
    int pitchAt(float y) const;
    juce::Rectangle<float> bounds(const DrawNote&) const;
    std::optional<std::size_t> hit(juce::Point<float>) const;
    Gesture noteGesture(std::size_t,float x) const;
    void updateNoteCursor(juce::Point<float>);
    bool visible(std::size_t) const;
    std::uint8_t playMode(const Note&) const;
    const producer::music::HarmonyTimeline& encodingHarmony() const;
    void resetPitchView(int defaultTopPitch);
    void sync();
    void notify(std::optional<std::size_t> primary={});
    std::optional<std::int32_t> insertionGrid(Tick) const;
    void insertNoteAt(Tick,int pitch);
    void contextMenu(juce::Point<int>);
    void scrollBarMoved(juce::ScrollBar*,double) override;
};
