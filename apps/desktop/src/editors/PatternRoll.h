#pragma once

#include "../sequence/SequenceGeometry.h"
#include <producer/formats/style.h>
#include <juce_core/juce_core.h>
#include <array>
#include <map>
#include <set>

namespace desktop { class AppKitEditorPointer; class ClassicContextMenu; }
namespace desktop::sequence { class Painter; }
class PatternRoll final {
public:
    struct NoteSelection {
        producer::formats::directmusic::StyleNote note;
        producer::formats::directmusic::StyleMeter meter;
        std::uint8_t pitch;
        unsigned measures;
        bool embedded;
    };
    explicit PatternRoll(bool classicPitchRail = false);
    ~PatternRoll();
    void showPart(const producer::formats::directmusic::StylePart*,unsigned subChordLevel,std::uint32_t visibleVariations,
                  producer::formats::directmusic::StyleNoteColours colours={},bool keepView=false,
                  std::shared_ptr<const producer::music::HarmonyTimeline> harmony={});
    void selectOnly(std::size_t);
    void selectAll();
    void clearSelection();
    void mirrorSelection(const std::set<std::size_t>&);
    bool hasVisibleNotes() const;
    bool hasResizeHandle(desktop::sequence::Point) const;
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
    void paintNoteSummary(desktop::sequence::Painter&, desktop::sequence::Rect,
                          producer::music::Tick first, double ticksPerPoint) const;
    void paintNativeRoll(desktop::sequence::Painter&, desktop::sequence::Point origin) const;
    bool snapshotContextMenu(const juce::File&) const;
    void present(void* host, desktop::sequence::Rect clip);
    void setBounds(int x, int y, int width, int height);
    void setVisible(bool);
    bool isVisible() const { return visible_; }
    bool isShowing() const;
    int getBottom() const { return static_cast<int>(frame_.bottom()); }
    desktop::sequence::Rect presentationBounds() const { return frame_; }
    void appendIndependentKeyViews(std::vector<void*>&) const;
    void placeEmbeddedInput(void* host, desktop::sequence::Rect frame, desktop::sequence::Rect clip);
    void dismissContextMenu();
    desktop::sequence::Rect pitchScrollbarBounds() const { return pitchBounds_; }
    void repaint();
    std::function<void()> repaintEmbeddedRoll;
    std::function<bool(desktop::sequence::Point, float, float, bool)> scrollEmbeddedTimeline;
    void focusInput();
    bool hasInputFocus() const;
    const std::set<std::size_t>& selection() const noexcept{return selected_;}
    std::function<void(std::optional<std::size_t>)> selectionChanged;
    std::function<void(producer::formats::directmusic::StyleNote)> insert;
    std::function<void(const std::map<std::size_t,producer::formats::directmusic::StyleNote>&,bool resize)> edit;
    std::function<void()> openProperties,deleteSelected;
    std::function<void(producer::music::Tick)> moveTimelineCursor;
    std::function<bool()> timelineActive;
    std::function<std::optional<producer::music::Tick>()> insertionMarker;
    std::function<void(desktop::sequence::Point)> showTimelineMenu;
    std::function<void(const std::string&)> failure;
    std::function<juce::String(int)> pianoKeyLabel;

private:
    using Point = desktop::sequence::Point;
    using Rect = desktop::sequence::Rect;
    enum class Key { escape, insert, enter, remove };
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
    JUCE_DECLARE_WEAK_REFERENCEABLE(PatternRoll)
    class NativeFace;
    std::unique_ptr<NativeFace> face_;
    class EmbeddedInput;
    std::unique_ptr<EmbeddedInput> embeddedInput_;
    std::unique_ptr<desktop::ClassicContextMenu> contextMenu_;
    Rect frame_, timeBounds_, pitchBounds_;
    std::array<Rect, 2> zoomBounds_{};
    double timeStart_ = 0, timeLength_ = 0, timeExtent_ = 1, pitchExtent_ = 1;
    bool visible_ = true;
    void setTimeOffset(double);
    void setPitchOffset(double);
    int getWidth() const { return static_cast<int>(frame_.width); }
    int getHeight() const { return static_cast<int>(frame_.height); }
    const int pitchRailWidth_;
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
    Point anchor_{};
    Rect lasso_;

    Rect gridBounds() const;
    int gridTop() const;
    int gridLeft() const;
    float x(Tick) const;
    Tick time(float x) const;
    int pitchAt(float y) const;
    Rect bounds(const DrawNote&) const;
    std::optional<std::size_t> hit(Point) const;
    Gesture noteGesture(std::size_t,float x) const;
    bool beginGesture(Point,bool extend,bool context);
    void doubleClickAt(Point);
    void dragGesture(Point,bool moved,bool fine);
    void finishGesture();
    bool cancelGesture();
    bool scroll(float x,float y,bool shift);
    bool visible(std::size_t) const;
    std::uint8_t playMode(const Note&) const;
    const producer::music::HarmonyTimeline& encodingHarmony() const;
    void resetPitchView(int defaultTopPitch);
    void sync();
    void notify(std::optional<std::size_t> primary={});
    std::optional<std::int32_t> insertionGrid(Tick) const;
    void insertNoteAt(Tick,int pitch);
    void contextMenu(Point);
    bool handleKey(Key, bool option = false);
    template<typename Line>
    void visitNoteSummary(Rect,producer::music::Tick,double,Line) const;
};
