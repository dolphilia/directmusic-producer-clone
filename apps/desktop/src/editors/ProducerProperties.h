#pragma once
#include "Timeline.h"
#include <producer/formats/chord_map.h>
#include <producer/formats/style.h>
#include <array>
#include <map>
#include "../appearance/AppKitContentSheet.h"
#include "../appearance/GuidDialogContent.h"
#include "../appearance/StyleSeedContent.h"
#include "NativeChordConnectionProperties.h"
#include "NativeChordMapProperties.h"
#include "NativeEmbeddedAudioPathProperties.h"
#include "NativeGrooveProperties.h"
#include "NativeLyricProperties.h"
#include "NativeMarkerProperties.h"
#include "NativeScriptProperties.h"
#include "NativeStyleReferenceProperties.h"
#include "NativeParameterCurveProperties.h"
#include "NativeEchoCurveProperties.h"
#include "NativeSegmentLoopProperties.h"
#include "NativeDocumentInfoProperties.h"
#include "NativeWaveInfoProperties.h"
#include "NativeWaveCompressionProperties.h"
#include "NativeWaveSampleProperties.h"
#include "NativeDlsPlaybackProperties.h"
#include "NativeDlsRegionProperties.h"
#include "NativeMotifProperties.h"
#include "NativePatternTrackPatternProperties.h"
#include "NativePatternTrackPartProperties.h"
#include "NativeSegmentBoundaryProperties.h"
#include "NativeSegmentOverviewProperties.h"
#include "NativePropertyRows.h"
#include "NativeStyleSeedProperties.h"
#include "NativeChordTrackKeyProperties.h"
#include "NativeChordInversionProperties.h"
#include "NativeChordScaleProperties.h"
#include "NativeBandEventProperties.h"
#include "NativeBandInstrumentProperties.h"
#include "NativeTimingProperties.h"
#include "NativeSwitchPointProperties.h"
#include "NativePatternVariationProperties.h"
#include "NativeNoteProperties.h"
#include "NativeCurveResetProperties.h"
#include "NativeCurveProperties.h"
#include "NativeSignpostProperties.h"
#include "NativeTimedTrackProperties.h"
class DlsEditor;
class WaveEditor;
class PatternEditor;
class ChordMapEditor;
namespace producer::formats::directmusic { enum class DlsWaveInfoField; struct DlsSamplePlayback; struct DlsWaveLink; }
namespace desktop {
class AppKitTextEntrySheet;
class ClassicContextMenu;
class PatternLengthDialog;
class NativeNoteColourWindow;
class TimeSignatureDialog;
class SegmentLengthDialog;
}

class ProducerProperties final {
public:
    ProducerProperties();
    ~ProducerProperties();
    std::function<void()> changed;
    std::function<void(const producer::project::Document&,std::size_t)> styleSeedApplied;
    std::function<void()> tabLayoutChanged;
    std::function<void(const std::string&)> failure;
    std::function<void(const producer::project::Document&,std::uint32_t,producer::music::Tick,std::uint64_t,bool)> auditionChord;
    std::function<bool(producer::project::Document&,const producer::formats::Guid&)> changeGuid;
    std::function<void(const std::shared_ptr<producer::project::Document>&)> containerFiles;
    std::function<void(const std::shared_ptr<producer::project::Document>&,producer::formats::directmusic::BandAddress,std::size_t)> chooseBandDls;
    std::function<void(const std::shared_ptr<producer::project::Document>&,producer::formats::directmusic::BandAddress,std::size_t)> chooseBandHalion;
    std::function<bool(std::uint32_t)> canChooseHalionProgram;
    std::function<std::map<std::uint8_t,juce::String>(std::uint32_t)> bandGmSounds;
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
    void renameChordMap(producer::project::Document&,const juce::String&);
    void changeChordMapMode(producer::project::Document&,bool variable);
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
    bool showsMarkerTrackProperties() const noexcept {return timeline_&&markerTrackTabs_;}
    bool showsLyricProperties() const noexcept {return timeline_&&lyricEventTab_;}
    Timeline* segmentTriggerView() const {
        const auto* event=timeline_?timeline_->selectedSegmentRef():nullptr;
        if((event&&event->issue.empty())||
            (timeline_&&timeline_->hasEmptySegmentTriggerProperties()&&timeline_->selectedSegmentRefTrack()))
            return static_cast<Timeline*>(timeline_);
        return nullptr;
    }
    Timeline* scriptRoutineView() const {
        const auto* track=timeline_?timeline_->selectedScriptTrack():nullptr;
        if(!track||track->referenceTime||!track->issue.empty()||showsScriptTrackProperties())return nullptr;
        const auto* event=timeline_->selectedScriptCall();
        return !event||event->issue.empty()?static_cast<Timeline*>(timeline_):nullptr;
    }
    bool showsSignpostProperties() const noexcept {
        return timeline_&&(signpostGroupTab_||signpostTrackTabs_);
    }
    bool showsSignpostTrackProperties() const noexcept { return timeline_&&signpostTrackTabs_; }
    bool showsChordProperties() const;
    void changeChordInversion(unsigned level,std::uint32_t allowed);
    void auditionChordInversion(std::uint64_t tones);
    bool showsDlsRegionProperties() const noexcept;
    bool showsWaveProperties() const noexcept;
    bool showsStandaloneWaveProperties() const noexcept {return standaloneWave_;}
    void showPChannelPage();
    void focusInitialProperty();
    bool snapshotGuid(const juce::File&) const;
    static desktop::NativeChordConnectionProperties::Labels nativeChordConnectionLabels();
    static desktop::NativeChordConnectionProperties::Values nativeChordConnectionState(const ChordMapEditor&);
    static void editNativeChordConnection(ChordMapEditor&,std::pair<std::uint16_t,std::size_t>,
        desktop::NativeChordConnectionProperties::Field,const std::string&,int);
    static desktop::NativeChordMapProperties::Labels nativeChordMapLabels();
    static desktop::NativeChordMapProperties::State nativeChordMapState(const producer::project::Document&);
    static desktop::NativeEmbeddedAudioPathProperties::Labels nativeEmbeddedAudioPathLabels();
    static std::array<std::string,2> nativeEmbeddedAudioPathValues(const producer::formats::Chunk&);
    std::shared_ptr<producer::project::Document> nativeScriptDocument() const;
    static desktop::NativeScriptProperties::Labels nativeScriptLabels();
    desktop::NativeScriptProperties::State nativeScriptState() const;
    void changeNativeScript(std::string_view field,const std::string& value);
    Timeline* nativeStyleReferenceView() const;
    static desktop::NativeStyleReferenceProperties::Labels nativeStyleReferenceLabels();
    desktop::NativeStyleReferenceProperties::State nativeStyleReferenceState();
    void chooseNativeStyleReference(std::size_t index);
    void changeNativeStyleReferenceMeasure(const std::string& value);
    void stepNativeStyleReferenceMeasure(int delta);
    Timeline* nativeParameterCurveView() const;
    static desktop::NativeParameterCurveProperties::Labels nativeParameterCurveLabels();
    desktop::NativeParameterCurveProperties::State nativeParameterCurveState() const;
    void changeNativeParameterCurve(std::size_t field,const std::string& value);
    void chooseNativeParameterCurve(std::size_t group,int choice);
    void flipNativeParameterCurve(bool horizontal);
    void openNativeParameterCurveTab(std::size_t tab);
    Timeline* nativeEchoCurveView() const;
    static desktop::NativeEchoCurveProperties::Labels nativeEchoCurveLabels();
    desktop::NativeEchoCurveProperties::State nativeEchoCurveState();
    void changeNativeEchoCurve(std::size_t field,const std::string& value,int delta);
    void cancelNativeEchoCurve();
    void chooseNativeEchoShape(int choice);
    void changeNativeEchoMode(std::size_t mode,bool enabled);
    void flipNativeEchoCurve(bool horizontal);
    std::shared_ptr<producer::project::Document> nativeSegmentLoopDocument() const;
    desktop::NativeSegmentLoopProperties::Labels nativeSegmentLoopLabels() const;
    desktop::NativeSegmentLoopProperties::State nativeSegmentLoopState();
    void changeNativeSegmentLoop(std::size_t field,const std::string& value,int delta);
    void cancelNativeSegmentLoop();
    void setNativeSegmentLoopInfinite(bool);
    void setNativeSegmentLoopClock(bool);
    void resetNativeSegmentLoop();
    void openNativeSegmentLoopTab(std::size_t,bool keepTabFocus);
    std::function<void()> focusNativeSegmentLoop;
    std::shared_ptr<producer::project::Document> nativeDocumentInfoDocument() const;
    desktop::NativeDocumentInfoProperties::Labels nativeDocumentInfoLabels() const;
    desktop::NativeDocumentInfoProperties::State nativeDocumentInfoState() const;
    void changeNativeDocumentInfo(std::size_t field,const std::string& value);
    void openNativeDocumentInfoTab(std::size_t,bool keepTabFocus);
    void openNativeDocumentInfoGuid(void* owner,std::function<void()> restoreFocus);
    std::function<void()> focusNativeDocumentInfo;
    struct NativeWaveTarget {
        std::shared_ptr<producer::project::Document> document;
        std::size_t wave;
        bool standalone;
    };
    std::optional<NativeWaveTarget> nativeWaveTarget() const;
    std::optional<NativeWaveTarget> nativeWaveInfoTarget() const;
    std::optional<NativeWaveTarget> nativeWaveCompressionTarget() const;
    std::optional<NativeWaveTarget> nativeWaveSampleTarget() const;
    desktop::NativeWaveSampleProperties::Labels nativeWaveSampleLabels() const;
    desktop::NativeWaveSampleProperties::State nativeWaveSampleState(const producer::formats::directmusic::Region* preview=nullptr) const;
    void changeNativeWaveSampleNumber(desktop::NativeWaveSampleProperties::Field,const std::string&,int delta);
    void changeNativeWaveSampleCheck(desktop::NativeWaveSampleProperties::Check,bool);
    void changeNativeWaveSampleLevel(desktop::NativeWaveSampleProperties::Field,double);
    void changeNativeWaveSamplePlayback(unsigned);
    void openNativeWaveSampleTab(std::size_t,bool keepTabFocus);
    std::function<void(const producer::formats::directmusic::Region*)> nativeWaveSampleChanged;
    using NativeDlsPropertyTarget = std::pair<std::shared_ptr<producer::project::Document>,std::pair<std::size_t,std::size_t>>;
    std::optional<NativeDlsPropertyTarget> nativeDlsPlaybackTarget() const;
    desktop::NativeDlsPlaybackProperties::Labels nativeDlsPlaybackLabels() const;
    desktop::NativeDlsPlaybackProperties::State nativeDlsPlaybackState() const;
    void changeNativeDlsPlaybackCheck(desktop::NativeDlsPlaybackProperties::Check,bool);
    void changeNativeDlsPlaybackMode(unsigned);
    void changeNativeDlsPlaybackNumber(std::size_t,const std::string&,int delta);
    void openNativeDlsPlaybackTab(std::size_t,bool keepTabFocus);
    std::optional<NativeDlsPropertyTarget> nativeDlsRegionTarget() const;
    desktop::NativeDlsRegionProperties::Labels nativeDlsRegionLabels() const;
    desktop::NativeDlsRegionProperties::State nativeDlsRegionState() const;
    void changeNativeDlsRegionCheck(desktop::NativeDlsRegionProperties::Check,bool);
    void changeNativeDlsRegionField(desktop::NativeDlsRegionProperties::Field,const std::string&,int delta);
    void changeNativeDlsRegionLevel(desktop::NativeDlsRegionProperties::Field,double);
    void changeNativeDlsRegionChannel(unsigned);
    void openNativeDlsRegionTab(std::size_t,bool keepTabFocus);
    using NativeMotifTarget=std::pair<std::shared_ptr<producer::project::Document>,std::size_t>;
    std::optional<NativeMotifTarget> nativeMotifTarget() const;
    desktop::NativeMotifProperties::Labels nativeMotifLabels() const;
    desktop::NativeMotifProperties::State nativeMotifState() const;
    void changeNativeMotifName(const std::string&);
    void changeNativeMotifResetOrder(bool);
    void changeNativeMotifInfinite(bool);
    void resetNativeMotifLoop();
    void changeNativeMotifRepeats(const std::string&,int delta);
    void changeNativeMotifTime(std::size_t,std::size_t,const desktop::NativeMotifProperties::Position&,int delta);
    void openNativeMotifLength(void* owner,std::function<void()> restoreFocus);
    void openNativeMotifTab(std::size_t,bool keepTabFocus);
    std::function<void()> focusNativeMotif;
    std::optional<NativeMotifTarget> nativeMotifBoundaryTarget() const;
    desktop::NativeSegmentBoundaryProperties::Labels nativeMotifBoundaryLabels() const;
    desktop::NativeSegmentBoundaryProperties::State nativeMotifBoundaryState() const;
    void changeNativeMotifBoundary(desktop::NativeSegmentBoundaryProperties::Field,int);
    std::function<void()> focusNativeMotifBoundary;
    using NativePatternTrackTarget=std::pair<std::shared_ptr<producer::project::Document>,std::size_t>;
    std::optional<NativePatternTrackTarget> nativePatternTrackPatternTarget() const;
    desktop::NativePatternTrackPatternProperties::Labels nativePatternTrackPatternLabels() const;
    desktop::NativePatternTrackPatternProperties::State nativePatternTrackPatternState() const;
    void changeNativePatternTrackName(const std::string&);
    void changeNativePatternTrackResetOrder(bool);
    void openNativePatternTrackLayout(bool length,void* owner,std::function<void()> restoreFocus);
    void openNativePatternTrackTab(std::size_t,bool keepTabFocus);
    std::function<void()> focusNativePatternTrackPattern;
    using NativePatternTrackPartTarget=std::pair<std::shared_ptr<producer::project::Document>,std::pair<std::size_t,std::size_t>>;
    std::optional<NativePatternTrackPartTarget> nativePatternTrackPartTarget() const;
    desktop::NativePatternTrackPartProperties::Labels nativePatternTrackPartLabels() const;
    desktop::NativePatternTrackPartProperties::State nativePatternTrackPartState() const;
    void changeNativePatternTrackPartNumber(desktop::NativePatternTrackPartProperties::Number,const std::string&,int delta);
    void changeNativePatternTrackPartText(desktop::NativePatternTrackPartProperties::Text,const std::string&);
    void changeNativePatternTrackPartChoice(desktop::NativePatternTrackPartProperties::Choice,int);
    void changeNativePatternTrackPartAutomatic(bool);
    void openNativePatternTrackPartAction(desktop::NativePatternTrackPartProperties::Button,void* owner,std::function<void()> restoreFocus);
    std::function<void()> focusNativePatternTrackPart;
    desktop::NativeWaveInfoProperties::Labels nativeWaveInfoLabels() const;
    desktop::NativeWaveInfoProperties::State nativeWaveInfoState() const;
    void changeNativeWaveInfo(std::size_t,const std::string&);
    void openNativeWaveInfoTab(std::size_t,bool keepTabFocus);
    void openNativeWaveInfoGuid(void*,std::function<void()> restoreFocus);
    desktop::NativeWaveCompressionProperties::Labels nativeWaveCompressionLabels() const;
    desktop::NativeWaveCompressionProperties::State nativeWaveCompressionState() const;
    void changeNativeWaveStreaming(bool changePreroll,bool enabled);
    void changeNativeWaveReadAhead(const std::string&,int delta);
    void openNativeWaveCompressionTab(std::size_t,bool keepTabFocus);
    desktop::NativeWavePropertyTabs nativeWaveTabsLabels() const;
    std::shared_ptr<producer::project::Document> nativeSegmentBoundaryDocument() const;
    desktop::NativeSegmentBoundaryProperties::Labels nativeSegmentBoundaryLabels() const;
    desktop::NativeSegmentBoundaryProperties::State nativeSegmentBoundaryState() const;
    void changeNativeSegmentBoundary(desktop::NativeSegmentBoundaryProperties::Field,int value);
    void openNativeSegmentBoundaryTab(std::size_t,bool keepTabFocus);
    std::function<void()> focusNativeSegmentBoundary;
    std::shared_ptr<producer::project::Document> nativeSegmentOverviewDocument() const;
    desktop::NativeSegmentOverviewProperties::Labels nativeSegmentOverviewLabels() const;
    desktop::NativeSegmentOverviewProperties::State nativeSegmentOverviewState() const;
    void changeNativeSegmentOverviewText(bool name,const std::string&);
    void changeNativeSegmentOverviewNumber(std::size_t,const std::string&,int delta);
    void cancelNativeSegmentOverview();
    void setNativeSegmentOverviewExtend(bool);
    void setNativeSegmentOverviewAudioPath(bool);
    void openNativeSegmentOverviewLength(void* owner,std::function<void()> restoreFocus);
    void openNativeSegmentOverviewTab(std::size_t,bool keepTabFocus);
    enum class NativeRowsPage { boundary, track, parameterObject, trackPlay, sequencePart, bandDetails, namedObject,
        embeddedContainerInfo, mute, chordMapReference, fallback, count };
    std::optional<NativeRowsPage> nativeRowsPage() const;
    bool nativeFallbackRowsAvailable() const noexcept { return nativeFallbackRowsAvailable_; }
    std::shared_ptr<producer::project::Document> nativeRowsDocument() const;
    desktop::NativePropertyRows::Labels nativeRowsLabels(bool allowTabless = false) const;
    desktop::NativePropertyRows::State nativeRowsState(NativeRowsPage) const;
    void changeNativeRow(NativeRowsPage,const std::string& key,const std::string& value);
    void openNativeRowsTab(std::size_t,bool keepTabFocus);
    void showSequenceExtraBarsDialog(void* owner,std::function<void()> restoreFocus);
    std::function<void()> focusNativeTrackGroup;
    std::function<void()> focusNativeTrackFlags;
    bool showsNativeStyleSeed() const noexcept;
    desktop::NativeStyleSeedProperties::Labels nativeStyleSeedLabels() const;
    desktop::NativeStyleSeedProperties::State nativeStyleSeedState() const;
    void changeNativeStyleSeedEnabled(bool);
    void generateNativeStyleSeed();
    void showStyleSeedDialog(void* owner,std::function<void()> restoreFocus);
    void openNativeStyleSeedTab(std::size_t,bool keepTabFocus);
    std::function<void()> focusNativeStyleSeed;
    using ChordTrackKeyTarget = std::pair<std::shared_ptr<producer::project::Document>,std::size_t>;
    std::optional<ChordTrackKeyTarget> nativeChordTrackKeyTarget() const;
    desktop::NativeChordTrackKeyProperties::Labels nativeChordTrackKeyLabels() const;
    desktop::NativeChordTrackKeyProperties::State nativeChordTrackKeyState() const;
    void editNativeChordTrackKey(std::size_t,const std::string&,int delta);
    void changeNativeChordTrackKeySpelling(bool flats);
    void toggleNativeChordTrackKeyTone(unsigned);
    void openNativeChordTrackKeyTab(std::size_t,bool keepTabFocus);
    std::function<void()> focusNativeChordTrackKey;
    using TimingTarget = std::pair<std::shared_ptr<producer::project::Document>,desktop::NativeTimingProperties::Kind>;
    std::optional<TimingTarget> nativeTimingTarget() const;
    desktop::NativeTimingProperties::Labels nativeTimingLabels(desktop::NativeTimingProperties::Kind) const;
    desktop::NativeTimingProperties::State nativeTimingState(desktop::NativeTimingProperties::Kind);
    void changeNativeTiming(desktop::NativeTimingProperties::Kind,std::size_t,const std::string&,int delta);
    void openNativeTimingMeter(void* owner,std::function<void()> restoreFocus);
    Timeline* nativeSwitchPointView() const;
    desktop::NativeSwitchPointProperties::Labels nativeSwitchPointLabels() const;
    desktop::NativeSwitchPointProperties::State nativeSwitchPointState() const;
    void changeNativeSwitchPoint(std::size_t,bool enabled);
    enum class PatternVariationKind { note, curve };
    using PatternVariationTarget = std::pair<std::shared_ptr<producer::project::Document>,PatternVariationKind>;
    std::optional<PatternVariationTarget> nativePatternVariationTarget() const;
    desktop::NativePatternVariationProperties::State nativePatternVariationState(PatternVariationKind) const;
    void changeNativePatternVariations(PatternVariationKind,std::uint32_t mask);
    void openNativePatternVariationTab(std::size_t,bool keepTabFocus);
    enum class NativeNoteKind { pattern, sequence };
    using NativeNoteTarget = std::pair<std::shared_ptr<producer::project::Document>,NativeNoteKind>;
    std::optional<NativeNoteTarget> nativeNoteTarget() const;
    desktop::NativeNoteProperties::Labels nativeNoteLabels(NativeNoteKind) const;
    desktop::NativeNoteProperties::State nativeNoteState(NativeNoteKind) const;
    void changeNativeNoteField(NativeNoteKind,std::size_t,const std::string&,int delta);
    void changeNativeNoteExtra(std::size_t,const std::string&);
    void openNativeNoteTab(std::size_t,bool keepTabFocus);
    std::shared_ptr<producer::project::Document> nativeCurveResetDocument() const;
    desktop::NativeCurveResetProperties::Labels nativeCurveResetLabels() const;
    desktop::NativeCurveResetProperties::State nativeCurveResetState() const;
    void changeNativeCurveResetEnabled(bool enabled);
    void changeNativeCurveResetField(std::size_t,const std::string&,int delta);
    void openNativeCurveResetTab(std::size_t,bool keepTabFocus);
    std::shared_ptr<producer::project::Document> nativeCurveDocument() const;
    desktop::NativeCurveProperties::Labels nativeCurveLabels() const;
    desktop::NativeCurveProperties::State nativeCurveState() const;
    void changeNativeCurveField(std::size_t,const std::string&,int delta,bool live);
    void changeNativeCurveController(const std::string& key,const std::string& value);
    void changeNativeCurveShape(std::size_t index);
    void flipNativeCurve(bool vertical);
    void openNativeCurveTab(std::size_t,bool keepTabFocus);
    std::shared_ptr<producer::project::Document> nativeChordInversionDocument() const;
    desktop::NativeChordInversionProperties::Labels nativeChordInversionLabels() const;
    desktop::NativeChordInversionProperties::State nativeChordInversionState() const;
    void openNativeChordInversionTab(std::size_t,bool keepTabFocus);
    std::shared_ptr<producer::project::Document> nativeChordScaleDocument() const;
    desktop::NativeChordScaleProperties::Labels nativeChordScaleLabels() const;
    desktop::NativeChordScaleProperties::State nativeChordScaleState() const;
    void changeNativeChordScaleField(const std::string& key,const std::string& value);
    void setNativeChordSpelling(bool flats);
    void transposeNativeChord(int delta);
    void toggleNativeChordScaleTone(unsigned level,unsigned note,bool scale);
    void playNativeMapChord();
    void openNativeChordScaleTab(std::size_t,bool keepTabFocus);
    using NativeBandEventTarget = std::pair<std::shared_ptr<producer::project::Document>,producer::formats::directmusic::BandAddress>;
    std::optional<NativeBandEventTarget> nativeBandEventTarget() const;
    desktop::NativeBandEventProperties::Labels nativeBandEventLabels() const;
    desktop::NativeBandEventProperties::State nativeBandEventState() const;
    void renameNativeBandEvent(const std::string& name);
    void changeNativeBandEventPosition(std::size_t field,const std::string& value,int delta);
    struct NativeBandInstrumentTarget {
        std::shared_ptr<producer::project::Document> document;
        producer::formats::directmusic::BandAddress address;
        std::size_t instrument;
    };
    std::optional<NativeBandInstrumentTarget> nativeBandInstrumentTarget() const;
    std::optional<producer::formats::directmusic::BandAddress> nativeBandDetailsAddress() const;
    desktop::NativeBandInstrumentProperties::Labels nativeBandInstrumentLabels() const;
    desktop::NativeBandInstrumentProperties::State nativeBandInstrumentState() const;
    void changeNativeBandInstrumentField(std::size_t field,const std::string& value,int delta);
    void changeNativeBandInstrumentFlag(std::size_t flag,bool enabled);
    void chooseNativeBandPatch(void* owner,desktop::sequence::Rect anchor);
    bool nativeBandPatchMenuVisible() const;
    void closeNativeBandPatchMenu();
    void openNativeBandInstrumentTab(std::size_t,bool keepTabFocus);
    Timeline* nativeLyricView() const;
    desktop::NativeLyricProperties::State nativeLyricState() const;
    static desktop::NativeLyricProperties::Labels nativeLyricLabels();
    void changeNativeLyricText(const std::string&);
    void changeNativeLyricTiming(std::uint32_t);
    void changeNativeLyricPosition(std::size_t, const std::string&, int);
    Timeline* nativeMarkerView() const;
    desktop::NativeMarkerProperties::State nativeMarkerState() const;
    static desktop::NativeMarkerProperties::Labels nativeMarkerLabels();
    void changeNativeMarkerPosition(std::size_t, const std::string&);
    Timeline* nativeGrooveView() const;
    desktop::NativeGrooveProperties::State nativeGrooveState() const;
    static desktop::NativeGrooveProperties::Labels nativeGrooveLabels();
    void changeNativeGroove(desktop::NativeGrooveProperties::Field,const std::string&);
    std::optional<desktop::NativeSignpostProperties::State> nativeSignpostState() const;
    static desktop::NativeSignpostProperties::Settings nativeSignpostSettings();
    void changeSignpostGroup(std::uint32_t);
    void changeSignpostCadence(bool);
    std::optional<desktop::NativeTimedTrackProperties::State> timedTrackPropertiesState() const;
    desktop::NativeTimedTrackProperties::Labels timedTrackPropertiesLabels() const;
    void openNativeTrackTab(std::size_t,bool keepTabFocus);
    void changeTimedTrackGroups(std::uint32_t);
    void changeTimedTrackFlag(desktop::NativeTimedTrackProperties::Flag, bool);
    void changeTimedTrackActivity(std::size_t);
    std::size_t nativeSignpostTrackPage() const;
    void rememberNativeSignpostTrackPage(std::size_t);
    bool showsStandaloneTrackFlags() const noexcept;
    bool showsStandaloneTrackGroups() const noexcept;
    bool snapshotBandPatchMenu(const juce::File&) const;
    bool snapshotSegmentLength(const juce::File&) const;
    bool snapshotMotifLength(const juce::File&) const;
    bool snapshotStyleSeed(const juce::File&) const;
    bool snapshotNoteColour(const juce::File&) const;
private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(ProducerProperties)
    using Reference = juce::WeakReference<ProducerProperties>;
    void selectPropertyTabFromNative(std::size_t,bool keepTabFocus);
    bool usesTrackPropertiesPanel() const noexcept;
    class Tabs;
    void addPropertyTab(const juce::String&);
    void selectPropertyTab(int);
    class Row;
    class ChordRow;
    class ChordInversionPanel;
    class TrackPropertiesPanel;
    class DocumentInfoForm;
    class NotePanel;
    class CurvePanel;
    class StyleReferencePanel;
    class PropertyCaption;
    class LyricPanel;
    std::optional<std::pair<juce::String,juce::String>> parameterDmoObjectReadouts() const;
    class ParameterCurvePanel;
    struct EchoCurveTiming;
    class BandPanel;
    class PChannelPanel;
    class LoopPanel;
    class BoundaryRadioGroup;
    void applyChordMapChange(producer::project::Document&,const char*,
        const std::function<void(producer::formats::Chunk&)>&);
    std::unique_ptr<Tabs> tabs_;
    desktop::NativePropertyRows::State nativeFallbackRows_;
    bool nativeFallbackRowsAvailable_ = false;
    desktop::AppKitContentSheet<desktop::StyleSeedContent, std::uint32_t> styleSeedSheet_;
    std::vector<StyleChoice> styleChoices_;
    bool signpostGroupTab_=false;
    bool signpostTrackTabs_=false;
    std::unique_ptr<TrackPropertiesPanel> trackPropertiesPanel_;
    desktop::AppKitContentSheet<desktop::GuidDialogContent, desktop::GuidDialogContent::Value> guidSheet_;
    std::unique_ptr<EchoCurveTiming> echoCurveTiming_;
    std::unique_ptr<desktop::ClassicContextMenu> bandPatchMenu_;
    struct LoopTiming;
    std::unique_ptr<LoopTiming> loopTiming_;
    bool segmentTimingEditable_=true;
    std::unique_ptr<desktop::SegmentLengthDialog> lengthDialog_;
    std::unique_ptr<desktop::SegmentLengthDialog> extraBarsDialog_;
    std::unique_ptr<desktop::AppKitTextEntrySheet> motifLengthDialog_;
    std::array<std::uint32_t,16> patternCustomNoteColours_{};
    std::unique_ptr<desktop::PatternLengthDialog> nativePatternLength_;
    std::unique_ptr<desktop::TimeSignatureDialog> nativeTimeSignature_;
    std::unique_ptr<desktop::NativeNoteColourWindow> nativeNoteColour_;
    juce::String startError_;
    juce::String loopError_;
    struct FiniteLoopRepeat {
        std::uint64_t saveSerial=0;
        std::optional<std::uint32_t> value;
    };
    std::map<std::weak_ptr<producer::project::Document>,FiniteLoopRepeat,std::owner_less<>> finiteLoopRepeats_;
    bool flats_=false;
    juce::String projectName_,projectPath_,fileTitle_;
    std::shared_ptr<producer::project::Document> document_;
    bool embeddedContainer_=false;
    std::optional<producer::formats::directmusic::BandAddress> bandAddress_;
    std::optional<std::size_t> motifIndex_;
    std::uint32_t motifFiniteRepeats_=0;
    void editNativeMotifSettings(const char*,const std::function<void(producer::formats::directmusic::StyleMotifSettings&)>&);
    std::optional<std::pair<std::size_t,std::size_t>> dlsRegion_;
    juce::WeakReference<DlsEditor> dlsWaveEditor_;
    std::size_t dlsWave_=0;
    bool standaloneWave_=false;
    juce::WeakReference<WaveEditor> waveEditor_;
    void setupWaveTabs();
    void clearWaveBinding();
    std::size_t bandInstrument_=0;
    Timeline::Reference timeline_;
    juce::WeakReference<PatternEditor> patternEditor_;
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
    void setChordSpelling(bool flats);
    void playMapChord();
    std::vector<int> pages_{0,1,4,17,5};
    void refresh(bool preserveFocusedText=false);
    std::size_t propertyTrack() const;
    std::optional<std::pair<std::size_t,bool>> simpleTrackPlayState() const;
    void apply(const std::string&,const juce::String&);
    void changeWaveInfo(producer::formats::directmusic::DlsWaveInfoField,const std::string&);
    void applyBoundWaveSample(const producer::formats::directmusic::Region&,std::optional<std::uint32_t> options={});
    void switchBoundDlsPlaybackOverride(bool);
    void applyBoundDlsPlayback(bool,producer::formats::directmusic::DlsSamplePlayback);
    void editBoundDlsWaveLink(const std::function<void(producer::formats::directmusic::DlsWaveLink&)>&);
    void editBoundDlsRegionSample(const std::function<void(producer::formats::directmusic::Region&)>&);
    std::array<bool,3> dlsRegionPendingOverrides_{};
    void showMotifLengthDialog(void* owner=nullptr,std::function<void()> restoreFocus={});
    void editMotif(const std::string&,const std::function<void(producer::formats::Chunk&,std::size_t)>&);
    void showPatternTrackLayoutDialog(bool length,void* ownerView=nullptr,std::function<void()> restoreFocus={});
    void showPatternPartLengthDialog(void* ownerView=nullptr,std::function<void()> restoreFocus={});
    void showPatternNoteColourDialog(producer::formats::directmusic::StyleNoteColour,void* ownerView=nullptr,std::function<void()> restoreFocus={});
    void editPatternTrack(int page,const char* label,const std::function<void(producer::formats::Chunk&)>& edit);
    void changePatternTrackGroups(std::uint32_t);
    void changePatternTrackFlag(std::uint32_t,bool);
    void openPatternTrackPart();
    void renamePatternTrackPart(const std::string&);
    void changePatternTrackPartChannel(const juce::String&,int);
    void renamePatternTrackChannel(std::uint32_t,const juce::String&);
    void changePatternTrackPartVariation(bool lock,std::uint8_t value);
    void changePatternTrackPartMode(std::uint8_t mode);
    void changePatternTrackPartChordLevel(std::uint8_t level);
    void changePatternTrackPartInversion(producer::formats::directmusic::StyleInversionSettings);
    producer::music::HarmonyTimeline patternTrackHarmony() const;
    std::optional<producer::formats::directmusic::SequencePart> selectedSequencePart() const;
    void showMeterDialog(void* owner = nullptr,std::function<void()> restoreFocus = {});
    void showBandPatchMenu(void* owner = nullptr, desktop::sequence::Rect anchor = {});
    void submitBandTime(std::size_t,const juce::String&,int);
    void renameBandEvent(const juce::String& name);
    void changeLyricPosition(std::size_t,const juce::String&,int);
    void submitStart(std::size_t,const juce::String&,int delta);
    void editStartOption(const std::string&,const std::function<void(producer::formats::Chunk&)>&,bool requiresTiming = true);
    void submitNoteField(std::size_t,const juce::String&,int delta);
    void submitPatternNoteField(std::size_t,const juce::String&,int delta);
    std::optional<PatternRoll::NoteSelection> selectedPatternNote() const;
    void editSelectedPatternNote(producer::formats::directmusic::StyleNote,std::optional<std::uint8_t> pitch={});
    void changePatternNoteVariations(const juce::String&);
    void submitCurveField(std::size_t,const juce::String&,int delta,bool live);
    void submitParameterCurveField(std::size_t,const juce::String&,int delta);
    void editLoop(const std::function<void(producer::formats::directmusic::SegmentLoopSettings&,const producer::formats::directmusic::SegmentView&)>&);
    void toggleChordTone(unsigned level,unsigned note,bool scale);
    void toggleTrackKeyScaleTone(unsigned note);
    void transposeChord(int);
    void editDocument(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
    void updateStyleSeed(std::optional<std::uint32_t> value,std::optional<bool> enabled={});
    void generateStyleSeed();
    void flipParamCurve(bool horizontal);
};
