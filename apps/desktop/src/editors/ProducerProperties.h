#pragma once
#include "Timeline.h"
#include "HarmonyKeyboard.h"
#include "../appearance/ProducerLook.h"
#include <producer/formats/chord_map.h>
#include <producer/formats/style.h>
#include <array>
#include <map>
class DlsEditor;
class WaveEditor;
class PatternEditor;
class ChordMapEditor;

class ProducerProperties final : public juce::Component {
public:
    ProducerProperties();
    ~ProducerProperties() override;
    std::function<void()> changed;
    std::function<void(const producer::project::Document&,std::size_t)> styleSeedApplied;
    std::function<void()> tabLayoutChanged;
    std::function<void(const std::string&)> failure;
    std::function<void(const producer::project::Document&,std::uint32_t,producer::music::Tick,std::uint64_t,bool)> auditionChord;
    std::function<bool(producer::project::Document&,const producer::formats::Guid&)> changeGuid;
    std::function<void(const std::shared_ptr<producer::project::Document>&)> containerFiles;
    std::function<void(const std::shared_ptr<producer::project::Document>&,producer::formats::directmusic::BandAddress,std::size_t)> chooseBandDls;
    using ChordMapChoice=std::pair<producer::formats::directmusic::StylePlayerSource,juce::String>;
    std::function<std::vector<ChordMapChoice>(const producer::project::Document&)> chordMapSources;
    using StyleChoice=std::pair<producer::formats::directmusic::StylePlayerSource,juce::String>;
    std::function<std::vector<StyleChoice>(const producer::project::Document&)> styleSources;
    std::function<void(Timeline&,const producer::formats::directmusic::StylePlayerSource&)> assignStyleSource;
    void bind(std::shared_ptr<producer::project::Document>,Timeline*,PatternEditor* = nullptr,
              std::optional<producer::formats::directmusic::ChordMapChordAddress> mapChord = {},
              bool embeddedContainer = false, bool segmentTimingEditable = true);
    void bindBand(std::shared_ptr<producer::project::Document>,producer::formats::directmusic::BandAddress,std::size_t instrument);
    void bindMotif(std::shared_ptr<producer::project::Document>,std::size_t pattern);
    void bindDlsRegion(std::shared_ptr<producer::project::Document>,std::size_t instrument,std::size_t region);
    void bindDlsWave(DlsEditor&,std::size_t wave);
    void bindWave(std::shared_ptr<producer::project::Document>,WaveEditor*);
    void refreshWaveSelection();
    void previewWaveLoop(WaveEditor&,const producer::formats::directmusic::Region&);
    void bindProject(const juce::String& name,const juce::String& path);
    void bindFile(const juce::String& title,const juce::File& design,
                         const juce::String& runtimePath,const juce::File& runtime);
    juce::Component& bindChordConnection(ChordMapEditor&);
    juce::Component& bindChordMap(const std::shared_ptr<producer::project::Document>&);
    juce::Component& bindEmbeddedAudioPath(const producer::formats::Chunk&,bool openOnFirstTab);
    juce::String windowTitle() const;
    bool showsPChannelProperties() const noexcept;
    bool showsMotifProperties() const noexcept {return motifIndex_.has_value();}
    bool showsSegmentLoopProperties() const noexcept;
    void discardLoopConfirmation();
    bool showsPatternTrackProperties() const noexcept;
    bool showsPatternNoteProperties() const noexcept;
    bool showsPatternCurveProperties() const noexcept {return timeline_&&patternCurveTabs_;}
    bool showsPatternSwitchProperties() const noexcept {return timeline_&&lastKind_==Timeline::Selection::patternSwitch;}
    bool showsStyleTrackProperties() const noexcept {return timeline_&&lastKind_==Timeline::Selection::styleRef&&!styleReferenceTab_;}
    bool showsParameterTrackProperties() const noexcept {return timeline_&&parameterTrackTabs_;}
    bool showsSegmentTriggerTrackProperties() const noexcept {return timeline_&&segmentTriggerTrackTabs_;}
    bool showsScriptTrackProperties() const noexcept {return timeline_&&scriptTrackTabs_;}
    bool showsSequencePropertiesAfterTriggerDrag() const noexcept {return timeline_&&timeline_->sequenceSelectedByTriggerDrag();}
    bool showsEchoParameterCurveProperties() const noexcept {return timeline_&&parameterCurveName_.isNotEmpty();}
    bool showsStyleReferenceProperties() const noexcept {return timeline_&&styleReferenceTab_;}
    bool showsGrooveLevelProperties() const noexcept {return timeline_&&grooveEventTab_;}
    bool showsMarkerProperties() const noexcept {return timeline_&&markerEventTab_;}
    bool showsLyricProperties() const noexcept {return timeline_&&lyricEventTab_;}
    Timeline* segmentTriggerView() const {
        const auto* event=timeline_?timeline_->selectedSegmentRef():nullptr;
        if((event&&event->issue.empty())||
            (timeline_&&timeline_->hasEmptySegmentTriggerProperties()&&timeline_->selectedSegmentRefTrack()))
            return timeline_.getComponent();
        return nullptr;
    }
    Timeline* scriptRoutineView() const {
        const auto* track=timeline_?timeline_->selectedScriptTrack():nullptr;
        if(!track||track->referenceTime||!track->issue.empty()||showsScriptTrackProperties())return nullptr;
        const auto* event=timeline_->selectedScriptCall();
        return !event||event->issue.empty()?timeline_.getComponent():nullptr;
    }
    bool showsSignpostProperties() const noexcept {
        return timeline_&&(signpostGroupTab_||signpostTrackTabs_);
    }
    bool showsChordProperties() const;
    bool showsDlsRegionProperties() const noexcept;
    bool showsWaveProperties() const noexcept;
    bool showsStandaloneWaveProperties() const noexcept {return standaloneWave_;}
    void showPChannelPage();
    void focusInitialProperty();
    void resized() override;
    void paint(juce::Graphics&) override;
private:
    bool usesTrackPropertiesPanel() const noexcept;
    class Tabs;
    class Row;
    class ChordRow;
    class ChordInversionPanel;
    class TrackPropertiesPanel;
    class GuidDialog;
    class StyleSeedDialog;
    class StartPanel;
    class NotePanel;
    class CurvePanel;
    class SwitchPointPanel;
    class GroovePanel;
    class LyricPanel;
    class ParameterObjectPanel;
    class ParameterCurvePanel;
    class BandPanel;
    class PChannelPanel;
    class LoopPanel;
    class MotifPanel;
    class PatternTrackPanel;
    class FilePanel;
    class DlsRegionPanel;
    class DlsWavePanel;
    class DlsWaveInfoPanel;
    class DlsWaveCompressionPanel;
    class BoundaryRadioGroup;
    class BoundarySettingsPanel;
    class ConnectionPanel;
    class ChordMapPanel;
    class EmbeddedAudioPathPanel;
    std::unique_ptr<Tabs> tabs_;
    std::unique_ptr<ConnectionPanel> connectionPanel_;
    std::unique_ptr<ChordMapPanel> chordMapPanel_;
    std::unique_ptr<EmbeddedAudioPathPanel> embeddedAudioPathPanel_;
    juce::Viewport viewport_;
    juce::Component content_;
    void revealViewportBounds(juce::Rectangle<int>);
    juce::Label notice_;
    ProducerGroupFrame singleTrackGroup_{TRANS("Track Group Assignment")},styleSeedGroup_{TRANS("Seed Variations for Audition")};
    juce::Label singleTrackGroupLabel_{"",TRANS("Track Group:")},singleTrackGroupHint_;
    ProducerListComboBox singleTrackGroupChoice_{11,8};
    ProducerCheckBox styleSeedEnabled_{TRANS("Enable")};
    ProducerDialogButton generateStyleSeed_{TRANS("Generate New Seed")},editStyleSeed_{TRANS("Edit Seed...")};
    juce::TextButton editTimedEvent_;
    juce::TextButton containerFiles_{TRANS("Add/Remove Files...")};
    juce::Label scriptLanguageLabel_{"",TRANS("Language")};
    ProducerListComboBox scriptLanguage_{13,2};
    juce::ToggleButton scriptLoadAll_{TRANS("Load all content when script is loaded")},
        scriptDownloadAll_{TRANS("Download all segments when script is loaded")};
    juce::TextButton flipParamVertical_{TRANS("Flip Vertical")},flipParamHorizontal_{TRANS("Flip Horizontal")};
    std::unique_ptr<StyleSeedDialog> styleSeedDialog_;
    juce::Label chordMapLabel_{"", "Chordmap:"};
    ProducerListComboBox chordMapSource_{11,5};
    juce::Label styleSourceLabel_{"", "Style:"},styleMeasureLabel_{"", TRANS("Measure:")};
    ProducerListComboBox styleSource_{11,5};
    ProducerInsetTextEditor styleMeasure_;
    ProducerSpinButton styleMeasureUp_{true},styleMeasureDown_{false};
    std::vector<StyleChoice> styleChoices_;
    ProducerListComboBox signpostGroup_{11,8};
    ProducerCheckBox signpostCadence_{TRANS("Precede Signpost with Cadence")};
    bool signpostGroupTab_=false;
    bool signpostTrackTabs_=false;
    std::vector<ChordMapChoice> chordMapChoices_;
    std::vector<std::unique_ptr<Row>> rows_;
    std::array<std::unique_ptr<ChordRow>,4> chordRows_;
    std::unique_ptr<ChordInversionPanel> chordInversionPanel_;
    std::unique_ptr<TrackPropertiesPanel> trackPropertiesPanel_;
    juce::Label versionLabel_;
    juce::TextButton editGuid_{TRANS("Edit GUID...")};
    std::unique_ptr<GuidDialog> guidDialog_;
    std::unique_ptr<StartPanel> startPanel_;
    std::unique_ptr<NotePanel> notePanel_;
    std::unique_ptr<CurvePanel> curvePanel_;
    std::unique_ptr<SwitchPointPanel> switchPointPanel_;
    std::unique_ptr<GroovePanel> groovePanel_;
    std::unique_ptr<LyricPanel> lyricPanel_;
    std::unique_ptr<ParameterObjectPanel> parameterObjectPanel_;
    std::unique_ptr<ParameterCurvePanel> parameterCurvePanel_;
    std::unique_ptr<BandPanel> bandPanel_;
    std::unique_ptr<PChannelPanel> pchannelPanel_;
    std::unique_ptr<LoopPanel> loopPanel_;
    std::unique_ptr<MotifPanel> motifPanel_;
    std::unique_ptr<PatternTrackPanel> patternTrackPanel_;
    std::unique_ptr<FilePanel> filePanel_;
    std::unique_ptr<DlsRegionPanel> dlsRegionPanel_;
    std::unique_ptr<DlsWavePanel> dlsWavePanel_;
    std::unique_ptr<DlsWaveInfoPanel> dlsWaveInfoPanel_;
    std::unique_ptr<DlsWaveCompressionPanel> dlsWaveCompressionPanel_;
    std::unique_ptr<BoundaryRadioGroup> cutOffGroup_, timingGroup_;
    std::unique_ptr<BoundarySettingsPanel> boundaryPanel_;
    juce::Label lengthLabel_;
    juce::TextButton lengthButton_;
    bool segmentTimingEditable_=true;
    std::unique_ptr<juce::DialogWindow> lengthDialog_;
    std::unique_ptr<juce::AlertWindow> motifLengthDialog_;
    juce::Label partNameLabel_{"", TRANS("Name:")}, partChannelLabel_{"", "PChannel:"};
    ProducerInsetTextEditor partName_, partChannel_;
    ProducerGroupFrame extraBarsGroup_{TRANS("Extra Bars")};
    juce::Label pickupBars_, extensionBars_;
    ProducerDialogButton changeExtraBars_{TRANS("Change")};
    std::unique_ptr<juce::DialogWindow> extraBarsDialog_;
    juce::Label meterLabel_{"", TRANS("Time Signature:")};
    ProducerDialogButton changeMeter_{TRANS("Change Time Signature")};
    std::unique_ptr<juce::DialogWindow> meterDialog_;
    std::array<std::uint32_t,16> patternCustomNoteColours_{};
    std::unique_ptr<juce::DialogWindow> patternTrackLayoutDialog_;
    juce::String startError_;
    juce::String loopError_;
    struct FiniteLoopRepeat {
        std::uint64_t saveSerial=0;
        std::optional<std::uint32_t> value;
    };
    std::map<std::weak_ptr<producer::project::Document>,FiniteLoopRepeat,std::owner_less<>> finiteLoopRepeats_;
    HarmonyKeyboard trackScale_{"Track Key Scale",1};
    juce::Label root_;
    std::unique_ptr<juce::TextEditor> signpostRoot_;
    ProducerSpinButton lowerRoot_{false},raiseRoot_{true};
    ProducerRadioButton sharps_{TRANS("Sharps")},flatsChoice_{TRANS("Flats")};
    ProducerDialogButton playSignpostChord_{""};
    bool flats_=false;
    juce::String projectName_,projectPath_,fileTitle_;
    std::shared_ptr<producer::project::Document> document_;
    bool embeddedContainer_=false;
    std::optional<producer::formats::directmusic::BandAddress> bandAddress_;
    std::optional<std::size_t> motifIndex_;
    std::optional<std::pair<std::size_t,std::size_t>> dlsRegion_;
    juce::Component::SafePointer<DlsEditor> dlsWaveEditor_;
    std::size_t dlsWave_=0;
    bool standaloneWave_=false;
    juce::Component::SafePointer<WaveEditor> waveEditor_;
    void setupWaveTabs();
    void clearWaveBinding();
    std::size_t bandInstrument_=0;
    juce::Component::SafePointer<Timeline> timeline_;
    juce::Component::SafePointer<PatternEditor> patternEditor_;
    Timeline::Selection lastKind_=Timeline::Selection::segment;
    struct TempoEntryText {
        const producer::project::Document* document;
        std::size_t track,index;
        double bpm;
        juce::String text;
    };
    std::optional<TempoEntryText> tempoEntryText_;
    bool sequenceTrackTabs_=false,timingTrackTabs_=false,patternCurveTabs_=false,styleReferenceTab_=false,chordEventTabs_=false;
    bool chordTrackTabs_=false,parameterTrackTabs_=false,segmentTriggerTrackTabs_=false;
    bool scriptTrackTabs_=false,markerTrackTabs_=false;
    juce::String parameterCurveName_;
    bool grooveEventTab_=false,markerEventTab_=false,lyricEventTab_=false;
    bool patternNoteTabs_=false;
    std::optional<std::pair<std::size_t,std::size_t>> patternTrackPart_;
    bool updating_=false;
    int page_=0,segmentPage_=0,curvePage_=3,signpostTrackPage_=5;
    unsigned chordLevel_=0;
    std::optional<producer::formats::directmusic::ChordMapChordAddress> mapChord_;
    std::optional<producer::formats::directmusic::ChordMapChord> mapChordValue() const;
    bool showsMapChord() const;
    std::optional<producer::formats::directmusic::ChordEvent> mapChordEvent() const;
    void editChordLevel(unsigned,std::size_t,const producer::music::SubChord&);
    std::vector<int> pages_{0,1,4,17,5};
    void refresh(bool preserveFocusedText=false);
    std::size_t propertyTrack() const;
    void apply(const std::string&,const juce::String&);
    void showGuidDialog();
    void showDlsWaveGuidDialog();
    void showLengthDialog();
    void showMotifLengthDialog();
    void showPatternTrackLayoutDialog(bool length);
    void showPatternPartLengthDialog();
    void showPatternNoteColourDialog(producer::formats::directmusic::StyleNoteColour);
    void editPatternTrack(int page,const char* label,const std::function<void(producer::formats::Chunk&)>& edit);
    producer::music::HarmonyTimeline patternTrackHarmony() const;
    std::optional<producer::formats::directmusic::SequencePart> selectedSequencePart() const;
    void showSequenceExtraBarsDialog();
    void showMeterDialog();
    void showBandPatchMenu();
    void submitBandTime(std::size_t,const juce::String&,int);
    void submitLyricTime(std::size_t,const juce::String&,int);
    void submitStart(std::size_t,const juce::String&,int delta);
    void submitNoteField(std::size_t,const juce::String&,int delta);
    void submitPatternNoteField(std::size_t,const juce::String&,int delta);
    std::optional<PatternRoll::NoteSelection> selectedPatternNote() const;
    void editSelectedPatternNote(producer::formats::directmusic::StyleNote,std::optional<std::uint8_t> pitch={});
    void submitCurveField(std::size_t,const juce::String&,int delta,bool live);
    void submitParameterCurveField(std::size_t,const juce::String&,int delta);
    void editLoop(const std::function<void(producer::formats::directmusic::SegmentLoopSettings&,const producer::formats::directmusic::SegmentView&)>&);
    void toggleChordTone(unsigned level,unsigned note,bool scale);
    void transposeChord(int);
    void editDocument(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
    void updateStyleSeed(std::optional<std::uint32_t> value);
    void flipParamCurve(bool horizontal);
    void showStyleSeedDialog();
};
