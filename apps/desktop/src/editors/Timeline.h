#pragma once
#include <juce_core/juce_core.h>
#include <producer/project/document.h>
#include <producer/formats/wave_track.h>
#include <producer/formats/style.h>
#include <producer/formats/style_player.h>
#include <array>
#include <set>
#include <map>
#include <span>
#include "../playback/WavePlayback.h"
#include "../playback/SegmentPlayback.h"
#include "DocumentEditor.h"
#include "EditCommands.h"
#include "BandInstruments.h"
#include "NoteBatchDialog.h"
#include "PatternRoll.h"
#include "../sequence/SequenceGeometry.h"

#include "../appearance/DirectEditorPresentation.h"
#include "../appearance/NativeAppKitWindow.h"
namespace desktop { class ClassicContextMenu; class SequencePartWindow; }
class Timeline final : public DocumentEditor, public desktop::DirectEditorPresentation
{
public:
    using Reference = juce::WeakReference<Timeline>;
    explicit Timeline(std::shared_ptr<producer::project::Document>);
    ~Timeline() override;
    static constexpr int sequenceToolbarWidth = 392;
    static constexpr int sequenceToolbarMinimumWidth = 176;
    static int sequenceToolbarHeightForWidth(int width);
    bool hasSequenceToolbar() const;
    void attachSequenceToolbar(void*, desktop::sequence::Rect frame, desktop::sequence::Rect clip, bool floating);
    std::function<void()> sequenceToolbarAvailabilityChanged;
    std::function<juce::String(std::uint32_t)> pchannelName;
    std::function<void(std::uint32_t,const juce::String&)> renamePChannel;
    std::function<desktop::BandDlsPatchDisplay(const producer::formats::directmusic::BandInstrument&)> dlsPatchDisplay;
    std::function<desktop::BandSoundNames(std::uint32_t)> bandGmSounds;
    std::function<bool(std::uint32_t)> canChooseHalionProgram;
    desktop::ChooseHalionProgram chooseHalionProgram;
    void refreshPChannelNames();
    bool snapshotNativeSequence(const juce::File& path) const;
    void refreshDirectEditorView();
    bool snapshotContextMenu(const juce::File& path) const;
    bool snapshotSequenceController(const juce::File& path) const;
    bool snapshotNoteBatch(const juce::File& path) const;
    bool snapshotQuantizeDivisions(const juce::File& path) const;
    static bool snapshotPatternPartDisplayChoices(const juce::File& path);
    bool snapshotMuteRemap(const juce::File& path) const;
    bool snapshotPChannelChoices(const juce::File& path) const;
    bool hasNativeSequenceView() const;
    bool hasNativeSequenceToolbarDisplay() const;
    bool hasAppKitKeyboardFocus() const;
    void* directEditorView() const override { return directView_; }
    void setDirectEditorView(void*) override;
    void resizeEditor(int width, int height) override;
    desktop::sequence::Point preferredEditorSize() const override { return {760,560}; }
    std::string editorWindowTitle() const override;
    bool isShowing() const;
    void setEnabled(bool enabled);
    bool focusDirectEditor() override;
    bool scrollDirectEditor(desktop::sequence::Point, float, float, bool) override;
    desktop::ProjectTreeDropHit projectTreeDropAt(desktop::sequence::Point, const juce::var&) override;
    std::function<bool(desktop::NativeAppKitWindow::KeyStroke)> nativeEditorCommand;
    std::function<void()> requestProperties;
    std::function<void(bool triggerRowClick)> selectSegmentTransport;
    std::function<std::uint64_t(const producer::music::Note&,std::uint32_t groups)> startPointerAudition;
    std::function<void(std::uint64_t)> releasePointerAudition;
    std::function<void(producer::formats::directmusic::BandAddress,std::optional<std::uint32_t>)> openBand;
    using DlsInstrumentSelected=std::function<void(const producer::formats::Chunk&,std::size_t)>;
    std::function<void(std::uint32_t patch,DlsInstrumentSelected)> chooseDlsInstrument;

    std::function<void(std::size_t,std::optional<producer::formats::directmusic::WaveAddress>)> openWaveTrack;
    std::function<void(const producer::formats::directmusic::WaveItem&)> openWaveSource;
    std::function<void(producer::formats::directmusic::WavePartAddress,std::uint32_t,std::uint32_t,producer::music::Tick)> insertEmptyWave;
    std::function<void(const std::shared_ptr<producer::project::Document>&,
        producer::formats::directmusic::WavePartAddress,std::uint32_t,std::uint32_t,producer::music::Tick)> dropWaveSource;
    void appendWaveDropDiagnostics(juce::DynamicObject&) const;
    std::function<void(std::size_t)> addWavePart;
    struct WaveThumbnail {
        juce::String name;
        std::vector<std::pair<float,float>> peaks;
        std::size_t frames=0;
        std::uint32_t rate=0;
    };
    std::function<const WaveThumbnail*(const producer::formats::directmusic::CollectionReference&)> waveThumbnail;
    using WaveReferenceLoops=std::map<std::weak_ptr<producer::project::Document>,
        producer::formats::directmusic::WaveLoopRange,std::owner_less<>>;
    // Only drawing and properties use these ranges. Playback uses the item's own loop.
    WaveReferenceLoops waveReferenceLoops;
    std::function<void(std::size_t,std::optional<std::size_t>)> assignSegmentRef;
    std::function<juce::String(const producer::formats::directmusic::SegmentTrigger&)> segmentRefName;
    std::function<void(std::size_t)> addParameter;
    std::function<bool(producer::formats::directmusic::ParamAddress)> knobRecordingArmed;
    std::function<void(producer::formats::directmusic::ParamAddress)> toggleKnobRecording;
    std::function<void(std::size_t)> composeChords;
    std::function<void(std::size_t,std::size_t,PatternEditorPage)> openPatternTrack;
    std::function<void(std::size_t)> deletePatternTrack;
    std::function<void(std::size_t,std::optional<std::size_t>)> assignScriptCall;
    std::function<void(const producer::formats::directmusic::ScriptTrackEvent&)> callScriptRoutine;
    using ScriptPasteCompletion=std::function<void(CopiedScriptRoutines,bool)>;
    std::function<std::filesystem::path()> scriptPasteProject;
    std::function<void(CopiedScriptRoutines,ScriptPasteCompletion)> resolveScriptPaste;
    std::function<void(int)> invokeCommand;
    std::function<const EditorClipboard&()> clipboard;
    std::function<void(const producer::formats::Chunk&)> validateWaveEdit;
    producer::music::Tick cursor=0;
    double zoom=0.375;
    enum class Selection {segment,trackHeader,note,curve,tempo,meter,wave,chord,signpost,command,marker,lyric,mute,parameter,segmentRef,styleRef,scriptCall,band,chordMapRef,chordMapHeader,patternSwitch};
    Selection selectionKind() const noexcept {return kind_;}
    std::optional<producer::formats::directmusic::NoteRef> selected() const;
    std::optional<producer::music::Tick> noteStatusTime() const;
    using PatternNoteSelection=PatternRoll::NoteSelection;
    std::optional<PatternNoteSelection> selectedPatternNote() const;
    void editSelectedPatternNote(producer::formats::directmusic::StyleNote,std::optional<std::uint8_t> pitch={});
    juce::String notePointer() const;
    std::vector<producer::formats::directmusic::NoteRef> selectedNotes() const;
    std::optional<producer::formats::directmusic::CurveRef> selectedCurve() const;
    std::vector<producer::formats::directmusic::CurveRef> selectedCurves() const;
    void flipSelectedSequenceCurves(bool horizontal);
    bool hasPatternCCFocus() const;
    producer::music::MeterMap curveMeter() const;
    std::optional<std::uint32_t> selectedPatternCurveVariations() const;
    void editPatternCurveVariations(std::uint32_t);
    std::vector<producer::formats::directmusic::StyleSwitchPoint> selectedPatternSwitches() const;
    std::optional<producer::music::Tick> patternSwitchStatusTime() const;
    void editPatternSwitches(const std::vector<producer::formats::directmusic::StyleSwitchPoint>&);
    std::optional<producer::music::Controller> focusedController() const;
    juce::String curveDrawStatus() const;
    std::optional<producer::formats::directmusic::TempoRef> selectedTempo() const;
    std::optional<producer::formats::directmusic::MeterRef> selectedMeter() const;
    std::optional<producer::formats::directmusic::BandAddress> selectedBand() const;
    std::optional<std::size_t> selectedTimingTrack() const noexcept;
    const producer::formats::directmusic::ChordTrack* selectedChordTrack() const;
    const producer::formats::directmusic::ChordEvent* selectedChord() const;
    bool chordFlats() const noexcept {return chordFlats_;}
    void setChordFlats(bool);
    const producer::formats::directmusic::SignpostTrack* selectedSignpostTrack() const;
    const producer::formats::directmusic::SignpostEvent* selectedSignpost() const;
    std::optional<std::uint32_t> signpostPropertiesFlags() const;
    void setComposedSignpostCadenceDisplay(bool);
    const producer::formats::directmusic::CommandTrack* selectedCommandTrack() const;
    const producer::formats::directmusic::CommandEvent* selectedCommand() const;
    const producer::formats::directmusic::MarkerTrack* selectedMarkerTrack() const;
    const producer::formats::directmusic::MarkerEvent* selectedMarker() const;
    std::optional<std::pair<std::size_t,std::size_t>> selectedMarkerAddress() const {return selectedMarker()?event_:std::nullopt;}
    bool multipleMarkersSelected() const;
    const producer::formats::directmusic::LyricTrack* selectedLyricTrack() const;
    const producer::formats::directmusic::LyricEvent* selectedLyric() const;
    std::optional<std::pair<std::size_t,std::size_t>> selectedLyricAddress() const {return selectedLyric()?event_:std::nullopt;}
    const producer::formats::directmusic::MuteTrack* selectedMuteTrack() const;
    const producer::formats::directmusic::MuteEvent* selectedMute() const;
    std::uint32_t selectedMuteChannel() const noexcept {return muteChannel_;}
    const producer::formats::directmusic::ParamTrack* selectedParamTrack() const;
    const producer::formats::directmusic::ParamObject* selectedParamObject() const;
    const producer::formats::directmusic::ParamLane* selectedParamLane() const;
    const producer::music::ParameterCurve* selectedParamCurve() const;
    const producer::music::ParameterCurve* parameterCurveForProperties() const;
    const producer::music::ParameterCurve* displayedParameterCurve() const;
    std::optional<std::array<std::size_t,4>> selectedParamCurveAddress() const;
    std::vector<producer::music::ParameterCurve> selectedParamCurveGroup() const;
    bool canEditSelectedEchoParamCurveGroup() const;
    static constexpr auto flipParameterCurvesVerticallyLabel="Flip Parameter Curves Vertically";
    void flipSelectedParamCurvesVertically();
    void setSelectedParamStartFromCurrent(bool);
    juce::String selectedEchoParameterName() const;
    const producer::formats::directmusic::SegmentTriggerTrack* selectedSegmentRefTrack() const;
    const producer::formats::directmusic::SegmentTrigger* selectedSegmentRef() const;
    std::optional<std::pair<std::size_t,std::size_t>> selectedSegmentRefAddress() const;
    bool hasEmptySegmentTriggerProperties() const noexcept;
    bool sequenceSelectedByTriggerDrag() const noexcept;
    producer::music::Tick segmentTriggerInsertionTime(std::size_t track) const;
    void editSegmentRef(const producer::formats::directmusic::SegmentTrigger&,bool moveCursor=false);
    void selectSegmentRef(std::size_t track,std::size_t index,bool moveCursor=true);
    const producer::formats::directmusic::ScriptTrack* selectedScriptTrack() const;
    const producer::formats::directmusic::ScriptTrackEvent* selectedScriptCall() const;
    std::optional<std::pair<std::size_t,std::size_t>> selectedScriptCallAddress() const;
    producer::music::Tick scriptEditTime() const noexcept {return emptyScriptCell_.value_or(cursor);}
    bool multipleScriptRoutinesSelected() const noexcept;
    void editScriptCall(const producer::formats::directmusic::ScriptTrackEvent&,bool followCursor=false);
    static constexpr auto editScriptCallLabel="Script Track Event";
    static constexpr auto pasteScriptRoutinesLabel="Paste Routine(s)";
    bool showsScriptTrackAfterPaste() const noexcept {return showScriptTrackAfterPaste_;}
    void selectScriptCall(std::size_t track,std::size_t index,bool followCursor=true);
    void showTimedEventProperties();
    const producer::formats::directmusic::TimedStyleReference* selectedStyleRef() const;
    std::optional<std::size_t> selectedStyleTrack() const;
    void selectStyleRef(std::size_t track,std::size_t index);
    void editStyleRefTime(producer::music::Tick);
    const producer::formats::directmusic::TimedStyleReference* selectedChordMapRef() const;
    void editChordMapReference(const producer::formats::directmusic::StylePlayerSource&);
    std::uint32_t newNoteChannel() const noexcept {return newChannel_;}
    std::optional<producer::formats::directmusic::WaveItem> selectedWave() const;
    void selectWave(producer::formats::directmusic::WaveAddress);
    void revealWavePart(producer::formats::directmusic::WavePartAddress);
    std::size_t selectedWaveCount() const noexcept{return waves_.size();}
    std::optional<producer::formats::directmusic::WavePartAddress> selectedWavePart() const noexcept{return wavePart_;}
    std::optional<desktop::WavePartAudition> wavePartAudition(
        std::optional<producer::formats::directmusic::WavePartAddress> part = {}) const;
    void editWaveTime(std::int64_t start,std::int64_t duration);
    std::size_t selectedCount() const noexcept {return selection_.notes.size()+selection_.curves.size();}
    std::size_t activeTrack() const noexcept {return track_;}
    std::uint32_t activePartChannel() const noexcept {return partChannel_;}
    std::optional<std::size_t> selectedTrackHeader() const noexcept {return header_;}
    std::optional<std::pair<std::size_t,std::size_t>> selectedPatternPart() const;
    std::size_t selectedPatternDisplay() const;
    void refreshDocument() override;
    void clearSelection(bool notify=true);
    void clearSelectionForHistory(bool notify=true);
    static constexpr auto cutSegmentTriggerLabel="Cut Segment Trigger";
    static constexpr auto pasteSegmentTriggerLabel="Paste Segment Trigger";
    static constexpr auto overwriteSegmentTriggerLabel="Overwrite Segment Trigger";
    void segmentTriggerEditUndone();
    bool showsEmptyPropertiesAfterSegmentTriggerUndo() const noexcept { return segmentTriggerEditUndone_; }
    void chordCompositionFinished(std::size_t signpostTrack);
    void editSelected(const std::string&,const std::function<void(producer::music::Note&)>&);
    void setOwnership(producer::music::Tick);
    void setOffset(std::int16_t);
    void editCurve(producer::music::Curve);
    static juce::String controllerName(producer::music::Controller,bool abbreviated=false);
    void editTempo(producer::music::Tempo);
    void editMeter(producer::music::Meter);
    void editChord(producer::formats::directmusic::ChordEvent);
    void editChordLevel(unsigned,producer::music::SubChord);
    void editSignpost(producer::formats::directmusic::SignpostEvent);
    void editCommand(producer::formats::directmusic::CommandEvent);
    void editMarker(producer::formats::directmusic::MarkerEvent);
    void editLyric(producer::formats::directmusic::LyricEvent);
    void editMute(producer::formats::directmusic::MuteEvent);
    void showMuteChannel(std::uint32_t);
    void addParamTarget(std::uint32_t);
    void selectParamLane(producer::formats::directmusic::ParamAddress,bool openProperties);
    void editParamCurve(const producer::music::ParameterCurve&,std::optional<producer::music::Tick> cursorAnchor={},
        const char* historyLabel="Parameter Curve Properties");
    void insertParamCurve(const producer::music::ParameterCurve&, std::optional<producer::music::Tick> cursorAnchor={});
    bool canCommand(int,const EditorClipboard&) const;
    void perform(int,EditorClipboard&);
    void setNoteBatchSettings(juce::PropertySet& settings) { noteBatchSettings_=&settings; }
    void setPlayhead(std::optional<producer::music::Tick>,bool follow=false);
    void showWavePlaybackVariations(const desktop::WaveVariations*,std::uint64_t loop);
    void showPatternPlaybackVariations(const desktop::PreparedPatternAudition*,producer::music::Tick,std::uint64_t loop);
    std::optional<producer::music::Tick> playhead() const noexcept {return playhead_;}
    void revealStart(producer::music::Tick);
    void zoomTime(bool in);
    void focusEditor();
    bool isVertical() const noexcept { return vertical_; }
    bool verticalPages() const noexcept { return verticalPages_; }
    bool hasVerticalLayout() const noexcept { return verticalCanvas_!=nullptr; }
    void setVertical(bool);
    void setVerticalAvailable(bool);
    void setVerticalPages(bool);
    static constexpr double ticksPerZoomPoint=768.0/64.0;
    struct ViewState {
        struct Part {
            int track;
            std::uint32_t channel;
            bool expanded;
            int pitch,controller;
            bool ccExpanded=false;
            int keyHeight=11;
            std::optional<int> pianoHeight;
            std::map<int,int> controllerLaneHeights;
        };
        struct WavePart {
            int track;
            std::uint32_t channel,index;
            std::optional<std::uint32_t> legacyVisible;
            std::uint32_t firstLayer;
            bool expanded;
            std::optional<int> layerHeight;
        };
        struct MuteTrack {int track;std::uint32_t firstChannel;bool expanded;};
        struct PatternPart {
            int track,reference,display,pianoHeight;
            std::map<int,int> controllerLaneHeights;
        };
        producer::music::Tick left=0,cursor=0;
        double zoom=0.375;
        int topPitch=84,track=-1,snap=2,controller=1,vertical=0;
        std::optional<std::uint32_t> channel;
        std::vector<Part> parts;
        std::vector<PatternPart> patternParts;
        std::vector<WavePart> waveParts;
        std::vector<MuteTrack> muteTracks;
        std::set<std::size_t> chordFunctionality;
        bool chordFlats=false;
        bool verticalView=false, verticalPages=false, hasVerticalLayout=false;
        struct VerticalColumn { juce::String key; int width, pitch; };
        std::vector<VerticalColumn> verticalColumns;
        std::set<std::pair<std::size_t,std::uint32_t>> verticalFoldedControllers;
        producer::music::Tick verticalOrigin=0;
        double verticalZoom=61.0;
        int verticalColumnsOffset=0;
        bool verticalMusic=true, verticalClock=false;
    };
    ViewState viewState() const;
    void restoreViewState(const ViewState&, std::optional<std::pair<std::size_t,std::size_t>> scriptCall={});
private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(Timeline)
    void* directView_ = nullptr;
    class ControlLayout;
    std::unique_ptr<ControlLayout> controlLayout_;
    bool isEnabled() const;
    int getWidth() const;
    int getHeight() const;
    int getViewWidth() const;
    int getViewHeight() const;
    int getViewPositionY() const;
    int getMaximumVisibleHeight() const;
    int getScrollBarThickness() const;
    void setVerticalPosition(int position);
    void visibleAreaChanged();
    void resized();
    void layoutVerticalScrollBar();
    class Canvas;
    std::set<std::size_t> chordFunctionality_;
    std::unique_ptr<desktop::ClassicContextMenu> nativeContextMenu_;
    bool chordFlats_=false;
    bool vertical_=false, verticalPages_=false, verticalRequested_=false, verticalAvailable_=true;
    std::unique_ptr<Canvas> canvas_;
    class VerticalCanvas;
    std::unique_ptr<VerticalCanvas> verticalCanvas_;
    void updateVerticalView();
    Selection kind_=Selection::segment;
    bool sequenceKeyboardSelected_=false;
    std::size_t track_=SIZE_MAX;
    std::optional<std::size_t> header_;
    producer::formats::directmusic::SequenceSelection selection_;
    std::optional<std::size_t> statusNoteIndex_;
    std::optional<producer::music::Tick> cutNoteStart_;
    std::optional<std::pair<std::size_t,std::size_t>> event_;
    std::optional<std::size_t> composedSignpostTrack_;
    std::optional<std::uint32_t> composedSignpostFlags_;
    std::vector<producer::formats::directmusic::TimedStyleReference> styles_;
    std::vector<producer::formats::directmusic::TimedStyleReference> chordMaps_;
    std::string styleIssue_;
    std::string chordMapIssue_;
    std::uint64_t styleRevision_=UINT64_MAX;
    std::optional<producer::formats::directmusic::ParamAddress> param_;
    struct ParamCurveGroupSelection {
        std::uint64_t revision;
        std::optional<std::size_t> priorCurveIndex;
        std::vector<std::size_t> indices;
    };
    std::optional<ParamCurveGroupSelection> paramCurveGroup_;
    enum class ParamProperties { selection,track,clearedCurve };
    ParamProperties paramProperties_=ParamProperties::selection;
    producer::formats::directmusic::MarkerKind markerKind_=producer::formats::directmusic::MarkerKind::play;
    std::uint32_t muteChannel_=0;
    std::vector<producer::formats::directmusic::WaveAddress> waves_;
    std::optional<producer::formats::directmusic::WavePartAddress> wavePart_;
    std::optional<std::pair<producer::music::Tick,producer::music::Tick>> range_;
    std::set<std::size_t> selectedStrips_;
    PastedTrackRange pastedTrackRange_;
    std::uint64_t pastedTrackRangeRevision_=0;
    enum class TriggerCellHighlight {none,beat,measure};
    struct SegmentTriggerCell {producer::music::Tick position;TriggerCellHighlight highlight;};
    std::optional<SegmentTriggerCell> segmentTriggerCell_;
    std::optional<producer::music::Tick> segmentTriggerRangeAnchor_;
    std::vector<std::size_t> selectedSegmentTriggers_;
    // Keep the last item's highlight while Properties targets its track header.
    std::optional<std::pair<std::size_t,std::size_t>> segmentTriggerHeaderCaption_;
    // Front captions are view state, independent of the current item selection.
    std::map<std::pair<std::size_t,producer::music::Tick>,std::size_t> segmentTriggerFronts_;
    std::map<std::size_t,std::vector<producer::formats::directmusic::SegmentTrigger>> segmentTriggerFrontItems_;
    std::uint64_t segmentTriggerFrontRevision_=UINT64_MAX;
    void refreshSegmentTriggerFronts();
    std::optional<std::size_t> segmentTriggerFront(std::size_t,producer::music::Tick) const;
    std::map<std::pair<std::size_t,producer::music::Tick>,std::size_t> scriptRoutineFronts_;
    std::uint64_t scriptRoutineFrontRevision_=UINT64_MAX;
    std::optional<std::size_t> scriptRoutineFront(std::size_t,producer::music::Tick) const;
    struct ScriptRoutineGroup {
        std::vector<std::size_t> events;
        std::uint64_t revision;
        bool wholeRow;
        std::optional<std::pair<producer::music::Tick,producer::music::Tick>> range={};
        std::vector<producer::music::Tick> toggledBeats={};
    };
    std::optional<ScriptRoutineGroup> scriptRoutineGroup_;
    std::optional<producer::music::Tick> scriptRoutineAnchor_;
    // Transport can move the position line while this cell remains selected.
    std::optional<producer::music::Tick> emptyScriptCell_;
    bool showScriptTrackAfterPaste_=false;
    void pasteScriptRoutines(int id,const CopiedScriptRoutines&,bool crossProject,bool showTrackProperties);
    const ScriptRoutineGroup* selectedScriptRoutineGroup() const noexcept;
    bool segmentTriggerEditUndone_=false;
    bool sequenceSelectedByTriggerDrag_=false;
    bool rulerSelected_=false;
    // The gutter can change the selected range without activating the ruler.
    bool rulerActive_=false;
    std::optional<producer::music::Tick> playhead_;
    bool followingPlayhead_=false;
    producer::music::Tick left_=0,snap_=-1;
    std::uint32_t partChannel_=0,newChannel_=0;
    producer::music::Controller controller_;
    std::optional<producer::formats::directmusic::NoteRef> noteForStatus() const;
    bool hasParamCurveGroup() const;
    std::vector<std::size_t> paramCurveSelection() const;
    void setParamCurveSelection(std::vector<std::size_t>,std::optional<std::size_t> prior={});
    void moveSelectedParamCurves(producer::formats::directmusic::ParamCurveMove,producer::music::Tick cursorAnchor,bool copy);
    void notifySelection();
    void commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&,
        std::optional<std::uint64_t> previousRevision={});
    void changedNotes(const std::string&,const std::vector<producer::formats::directmusic::NoteChange>&);
    void editSequenceCurves(const std::vector<producer::formats::directmusic::CurveChange>&,const char* label);
    void insertTempo(std::optional<std::size_t> track = {});
    void insertMeter(std::optional<std::size_t> track = {});
    void insertChord();
    void insertSignpost();
    const producer::formats::directmusic::CommandTrack* commandTrackForInsertion() const;
    void insertCommand();
    void insertMarker();
    const producer::formats::directmusic::LyricTrack* lyricTrackForInsertion() const;
    void insertLyric();
    void selectMute(std::size_t track,std::uint32_t channel,producer::music::Tick);
    void toggleMuteBeats(std::size_t track,std::uint32_t channel,
        std::span<const std::pair<producer::music::Tick,producer::music::Tick>> beats,producer::music::Tick position);
    void insertMute();
    void insertParamCurve();
    void insertSegmentRef(bool placeholder=false);
    void insertScriptCall(bool placeholder=false);
    void insertStyleRef();
    void insertChordMapReference();
    void revealVerticalBand(std::size_t track, producer::music::Tick at);
    void insertCurve(producer::music::Tick,int);
    void insertCurve(producer::music::Curve,bool showProperties);
    void showAddSequenceParts();
    bool auditionPointerNote(const producer::music::Note&,std::uint32_t groups);
    void finishPointerAudition();
    std::uint64_t pointerAudition_=0;
    std::unique_ptr<desktop::SequencePartWindow> partDialog_;
    std::unique_ptr<desktop::NoteBatchDialog> noteBatchDialog_;
    juce::PropertySet* noteBatchSettings_=nullptr;
    bool quantizeStarts_=false,quantizeDurations_=false;
    void openNoteBatch(desktop::NoteBatchAction);
    void applyNoteBatch(desktop::NoteBatchAction,const desktop::NoteBatchOptions&);
    enum class ContextMenuTarget { track, sequence, afterSequenceEnd, ruler };
    void contextMenu(desktop::sequence::Point position,
                     ContextMenuTarget target=ContextMenuTarget::sequence);
    void showChordMenu(desktop::sequence::Point screenPosition);
    void addPasteMenu(desktop::MenuModel&,const EditorClipboard&,const juce::String& shortcut={}) const;
    std::pair<producer::music::Tick,producer::music::Tick> segmentTriggerPasteCell(std::size_t track) const;
    void selectSegmentTriggers(std::size_t track,std::vector<std::size_t>,producer::music::Tick position);
    void pasteSegmentTriggers(const CopiedSegmentTriggers&,bool overwrite);
    producer::music::Tick scriptPasteBeat(const producer::formats::directmusic::ScriptTrack&) const;
    producer::music::Tick snapped(producer::music::Tick,std::size_t track=SIZE_MAX) const;
};
