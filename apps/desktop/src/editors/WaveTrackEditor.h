#pragma once
#include "DocumentEditor.h"
#include <producer/formats/wave_edit.h>
#include <producer/formats/wave_track.h>
#include "WavePlacementControls.h"
#include "../appearance/DirectEditorPresentation.h"
class WaveTrackEditor final : public DocumentEditor, public desktop::DirectEditorPresentation {
public:
    WaveTrackEditor(std::shared_ptr<producer::project::Document>,std::size_t track,bool propertiesOnly=false);
    ~WaveTrackEditor() override;
    const std::size_t track;
    bool isRootEditor() const noexcept override{return false;}
    std::string title() const override{return (TRANS("Wave Track")+": "+document->name()).toStdString();}
    std::function<std::vector<std::shared_ptr<producer::project::Document>>()> catalog;
    std::function<juce::String()> projectName;
    std::function<void(std::shared_ptr<producer::project::Document>,producer::formats::directmusic::WavePartAddress)> insertWave;
    std::function<void(const producer::formats::directmusic::WaveItem&)> openSource;
    struct SourceInfo {
        juce::String name;
        producer::formats::directmusic::PcmInfo pcm;
        std::optional<producer::formats::directmusic::WaveLoopRange> loop;
    };
    std::function<std::optional<SourceInfo>(const producer::formats::directmusic::WaveItem&)> describeSource;
    std::function<bool(const producer::formats::directmusic::WaveItem&)> hasSessionLoopRange;
    std::function<void(const producer::formats::directmusic::WaveItem&)> rememberSessionLoopRange;
    std::function<void(const producer::formats::Chunk&)> validateEdit;
    std::function<void()> partStructureChanged;
    void selectEvent(producer::formats::directmusic::WaveAddress);
    void showMultipleSelection(producer::formats::directmusic::WavePartAddress);
    int selectedPage() const {return selectedPage_;}
    void selectPage(int page);
    void refreshDocument() override;
    desktop::sequence::Point preferredEditorSize() const override {
        return propertiesOnly_ ? desktop::sequence::Point{391, 246} : desktop::sequence::Point{760, 520};
    }
    void resizeEditor(int, int) override;
    std::string editorWindowTitle() const override { return title(); }
    void* directEditorView() const override { return directEditorView_; }
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    bool snapshotPlacementSourceChoices(const juce::File&) const;
    bool snapshotDocumentChoices(const juce::File&) const;
    bool hasNativeSurface() const;
    bool hasNativeInputFocus() const;
    void* attachProperties(void* host);
    void detachProperties();
    std::function<bool(desktop::NativeWaveItemProperties::Key)> propertiesCommandKey;
    std::function<void()> nativeInputFocusChanged;
private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(WaveTrackEditor)
    using Reference = juce::WeakReference<WaveTrackEditor>;
    using Control = desktop::wave_placement::Control;
    using Page = desktop::wave_placement::Group;
    using Choice = desktop::wave_placement::Choice;
    using Label = desktop::wave_placement::Label;
    using Input = desktop::wave_placement::Input;
    using Button = desktop::wave_placement::Button;
    using Toggle = desktop::wave_placement::Check;
    using Check = desktop::wave_placement::Check;
    using Spin = desktop::wave_placement::Spin;
    using PerformanceSlider = desktop::wave_placement::Slider;
    using RangeLockButton = desktop::wave_placement::Lock;
    using Geometry = desktop::sequence::Rect;
    Page body_;
    int width_ = 760, height_ = 520;
    void resized();
    Page& body();
    const bool propertiesOnly_;
    Choice parts_{22}, items_{22}, sources_{22};
    Choice placementSource_{13};
    Label notice_;
    Button apply_{"Apply Placement"},revert_{"Revert Placement"},insert_{"Insert at Cursor"},remove_{"Delete Event"},source_{"Open Wave"};
    Button addPart_{"Add Part"},applyPart_{"Apply Settings"},removePart_{"Delete Empty Part"};
    std::array<Label,3> partLabels_;
    std::array<Input,3> partFields_;
    Label lockLabel_,modeLabel_;
    Input variationLock_;
    Choice variationMode_{22};
    Toggle persistVariations_{"Persist Selection"};
    Toggle syncVariations_{"Sync to Pattern"};
    Check ignoreLoops_{"Loop Independent of Segment"},noInvalidate_{"Don't Cut Off"};
    Check streamEvent_{"Stream this event"};
    enum Field {start, end, length, offset, loopStart, loopEnd, loopLength,
                attenuation, fineTune, volumeRange, pitchRange, belongsTo, fieldCount};
    class TimeField;
    std::array<Label,fieldCount> labels_;
    std::array<Input,fieldCount> fields_;
    std::array<std::unique_ptr<TimeField>,fieldCount> times_;
    std::array<Check,32> variations_;
    std::array<PerformanceSlider,4> performanceSliders_;
    std::array<Spin,4> increasePerformance_{Spin{true},Spin{true},Spin{true},Spin{true}};
    std::array<Spin,4> decreasePerformance_{Spin{false},Spin{false},Spin{false},Spin{false}};
    Label variationCaption_,sourceEndCaption_,sourceLengthCaption_,sourceSamples_,belongsBar_,belongsBeat_;
    Label volumeUnit_,volumeRangeUnit_,pitchUnit_,pitchRangeUnit_;
    Label waveName_,sourceEnd_,sourceLength_,waveTimeHeading_,loopTimeHeading_,samplesHeading_,waveSamplesHeading_;
    using InsetLabel = Label;
    InsetLabel lengthSamples_,offsetSamples_,variationName_;
    std::array<Label,4> compactSourceEnd_,compactSourceLength_;
    std::array<Label,4> waveTimeColumns_,loopTimeColumns_;
    RangeLockButton endLock_{"Lock End"},lengthLock_{"Lock Length"},loopLengthLock_{"Lock Loop Length"};
    Check useLoop_{"Loop"};
    std::array<Spin,3> increaseLoopSamples_{Spin{true},Spin{true},Spin{true}};
    std::array<Spin,3> decreaseLoopSamples_{Spin{false},Spin{false},Spin{false}};
    Label waveSamplesDivider_,loopSamplesDivider_;
    std::array<std::array<Label,4>,3> sourceLoopTimes_;
    std::array<Label,3> sourceLoopSamples_;
    Page wavePage_,loopPage_,performancePage_,variationsPage_;
    const std::array<Page*,4> pages_{&wavePage_,&loopPage_,&performancePage_,&variationsPage_};
    Geometry tabsBounds_;
    int selectedPage_=0;
    std::optional<SourceInfo> sourceInfo_;
    std::optional<producer::music::TempoMap> tempo_;
    std::optional<producer::music::MeterMap> meter_;
    std::vector<producer::formats::directmusic::WaveItem> values_;std::vector<std::shared_ptr<producer::project::Document>> sourcesList_;
    std::vector<producer::formats::directmusic::WavePart> partValues_;
    std::optional<producer::formats::directmusic::WavePartAddress> multiplePart_;
    std::size_t selectedPart_=0,selected_=0;bool updating_=false;
    int currentSourceId_=0;
    std::shared_ptr<producer::project::Document> pendingSource() const;
    void updatePlacementSource();
    void updateEmptyRange();
    std::array<juce::String,4> stepMusicalTime(Field,const std::array<juce::String,4>&,std::size_t column,int direction) const;
    void choosePart(std::size_t);
    enum class PartAction {add,apply,remove};
    void changePart(PartAction);
    void changeVariations(std::size_t);
    std::int64_t readTime(Field) const;
    std::int64_t readLoop(Field) const;
    std::array<juce::String,4> timeFields(Field,std::int64_t,std::int64_t loopFirstSample=0) const;
    void showTime(Field,std::int64_t);
    void updateLoopSamples(Field);
    void updateLoopSampleText(Field);
    void commitClockLoopSampleText(Field);
    void stepLoopSamples(Field,int);
    void refreshLoopTimes();
    void updateRange(Field);
    void updateLoop();
    void showLoopRange(producer::formats::directmusic::WaveLoopRange);
    void updateSourceLabels();
    void setTimeHeadings(bool clockTime);
    void configureMultipleSelection(bool clockTime);
    bool compactClock() const noexcept { return propertiesOnly_&&!tempo_; }
    bool tabFromLoopSample(Field, bool backwards);
    void layoutFloatingPages(int pageWidth);
    void configure();void change(bool remove);
    void* directEditorView_ = nullptr;
    std::unique_ptr<desktop::NativeWaveItemProperties> nativePlacement_;
    void* attachNativePlacement(void* host);
    void* bindNativePlacement(void* host);
    desktop::NativeWaveItemProperties::Content nativePlacementContent(int width,int height);
};

#include "NativeWaveTrackProperties.h"

class WaveTrackProperties final : public DocumentEditor {
public:
    WaveTrackProperties(std::shared_ptr<producer::project::Document>, producer::formats::directmusic::WavePartAddress);
    void selectPart(producer::formats::directmusic::WavePartAddress);
    std::function<juce::String(std::uint32_t)> pchannelName;
    std::function<void(std::uint32_t,const juce::String&)> renamePChannel;
    std::function<void()> nativeInputFocusChanged, closeRequested;
    std::function<bool(desktop::NativeWaveTrackProperties::Key)> commandKey;
    std::string title() const override { return TRANS("Wave Track Properties").toStdString(); }
    void refreshDocument() override;
    bool hasNativeInputFocus() const { return pane_.hasInputFocus(); }
    bool snapshotChoices(const juce::File&) const;
    void* attach(void* host) { return pane_.attach(host); }
    void detach() { pane_.detach(); }

private:
    using Field = desktop::NativeWaveTrackProperties::Field;
    using Choice = desktop::NativeWaveTrackProperties::Choice;
    producer::formats::directmusic::WavePartAddress address_;
    desktop::NativeWaveTrackProperties pane_;
    void commit(const std::string&, const std::function<void(producer::formats::Chunk&)>&);
    void editPart(const std::string&, const std::function<void(producer::formats::directmusic::WavePart&)>&);
    void edit(Field, const std::string&, int delta);
    void choose(Choice, int);
    void gain(bool part, std::int32_t);
    void toggle(bool sync, bool checked);
};
