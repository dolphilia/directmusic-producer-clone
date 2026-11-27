#pragma once
#include "DocumentEditor.h"
#include "EditCommands.h"
#include "../playback/WavePlayback.h"
#include "../appearance/ProducerLook.h"
#include <producer/formats/wave_edit.h>
#include <juce_gui_basics/juce_gui_basics.h>
class WaveEditor final:public juce::Component,public DocumentEditor,private juce::ScrollBar::Listener {
public:
    WaveEditor(std::shared_ptr<producer::project::Document>,bool snapToZero);
    ~WaveEditor() override;
    std::function<void(producer::engine::WaveClip)> audition;
    std::function<void()> stopAudition;
    std::function<void(std::size_t,std::size_t)> insertInPrimary;
    std::function<void(const producer::formats::Chunk&)> validateEdit;
    std::function<void()> selectionChanged,showProperties;
    std::function<void(bool)> snapToZeroChanged;
    std::function<void(const producer::formats::directmusic::Region&)> loopPreviewChanged;
    // A drag reports its previous loop. Other edits publish the current source.
    std::function<void(std::optional<producer::formats::directmusic::WaveLoopRange>)> sourceEdited;
    void bindPcmCommands(juce::ApplicationCommandManager&);
    bool canPcmCommand(int,const EditorClipboard&) const;
    void performPcmCommand(int,EditorClipboard&);
    bool canAudition() const noexcept {return valid_&&info_.frames>0;}
    bool canZoom(bool in) const noexcept;
    void zoom(bool in);
    juce::String zoomStatus() const;
    juce::String formatStatus() const;
    struct Selection {std::size_t start,end,length;};
    Selection selectionRange() const noexcept;
    bool hasSelection() const noexcept {return showSelection_&&begin_<end_;}
    bool showsSelectionStatus() const noexcept {return !toolsVisible_&&(hasSelection()||showCursorStatus_);}
    void editSelection(std::size_t start,std::size_t end);
    void editSample(const producer::formats::directmusic::Region&,std::optional<std::uint32_t> options={});
    void setStreaming(const producer::formats::directmusic::WaveStreaming&);
    bool loopLengthLocked() const noexcept {return loopLengthLocked_;}
    void setLoopLengthLocked(bool locked) noexcept {loopLengthLocked_=locked;}
    bool selectionLengthLocked() const noexcept {return selectionLengthLocked_;}
    void setSelectionLengthLocked(bool locked) noexcept {selectionLengthLocked_=locked;}
    void setPlaybackFrame(std::optional<std::size_t>);
    void recenterAfterLoopSearchUndo();
    void refreshDocument() override;void resized() override;void paint(juce::Graphics&) override;
private:
    bool snapToZero_;
    class Canvas;std::unique_ptr<Canvas> canvas_;
    juce::ComboBox page_;juce::Label notice_;
    juce::TextButton tone_{"Generate Tone"},apply_{"Apply Sample"},trim_{"Trim to Range"},scale_{"Scale PCM"},play_{"Audition"},stop_{"Stop"},insert_{"Insert in Primary"},export_{"Export PCM..."};
    ProducerToolbarButton zoomIn_{"Zoom waveform in",ProducerToolbarButton::Icon::zoomIn},
        zoomOut_{"Zoom waveform out",ProducerToolbarButton::Icon::zoomOut};
    juce::TextButton fit_{"Fit"};
    ProducerDialogButton tools_{"Hide Wave Tools"};
    juce::TextButton setLoop_{"Set Loop From Selection"};
    juce::TextButton loopTools_{"Loop Tools..."};
    juce::TextButton streaming_{"Streaming..."};
    juce::Label visibleRange_;
    ProducerScrollBar scroll_{false};
    std::array<juce::TextButton,4> pcmButtons_{juce::TextButton{"Cut"},juce::TextButton{"Copy"},juce::TextButton{"Paste"},juce::TextButton{"Delete"}};
    std::array<juce::Label,5> labels_;std::array<juce::TextEditor,5> fields_;
    producer::formats::directmusic::PcmInfo info_;producer::formats::directmusic::PcmAudio pcm_;
    producer::formats::directmusic::Region sample_;
    std::size_t begin_=0,end_=0,insertion_=0;bool valid_=false,configuring_=false;int used_=0;
    bool showSelection_=false;
    bool showCursorStatus_=false;
    std::optional<std::size_t> playbackFrame_;
    juce::ApplicationCommandManager* commands_=nullptr;
    std::size_t firstFrame_=0,visibleFrames_=0;
    double framesPerPoint_=64.0;
    bool toolsVisible_=false;
    bool loopLengthLocked_=false;
    bool selectionLengthLocked_=false;
    std::unique_ptr<juce::FileChooser> chooser_;
    std::unique_ptr<juce::AlertWindow> streamingDialog_;
    void configure();void selection();void applySample();void trim();void scale();void exportPcm();
    std::pair<std::size_t,std::size_t> pcmSelection() const;
    std::pair<std::size_t,std::size_t> loopSelection() const;
    std::pair<std::size_t,std::size_t> snapSelection(std::pair<std::size_t,std::size_t>) const;
    std::size_t snapFrame(std::size_t) const;
    std::size_t pcmInsertion() const;
    void setPcmSelection(std::size_t begin,std::size_t end,std::size_t insertion,bool showCursorStatus=false);
    void setViewport(std::size_t first,std::size_t count);
    std::size_t viewportCapacity() const;
    std::size_t viewportLimit() const;
    void showTools(bool);
    void editStreaming();
    void scrollBarMoved(juce::ScrollBar*,double start) override;
    void editLoopFromSelection(bool clear);
    void findBestLoopEnd();
    void cloneLoop();
    void showLoopTools(juce::Component& target,std::optional<juce::Point<int>> screenPosition={});
    bool changeLoop(const std::string&,const std::function<void(producer::formats::Chunk&)>&,
                std::optional<producer::formats::directmusic::WaveLoopRange> loopBeforeDrag={});
    bool change(const std::string&,const std::function<void(producer::formats::Chunk&)>&,
                std::optional<producer::formats::directmusic::WaveLoopRange> loopBeforeDrag={},
                producer::project::Document::HistoryOnSave=producer::project::Document::HistoryOnSave::retain);
};
class WaveTrackEditor final:public juce::Component,public DocumentEditor {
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
    int selectedPage() const {return tabs_.getCurrentTabIndex();}
    void selectPage(int page) {tabs_.setCurrentTabIndex(page);}
    void refreshDocument() override;void resized() override;void paint(juce::Graphics&) override;
private:
    const bool propertiesOnly_;
    juce::ComboBox parts_,items_,sources_;
    ProducerClassicComboBox placementSource_{13};
    juce::Label notice_;
    juce::TextButton apply_{"Apply Placement"},revert_{"Revert Placement"},insert_{"Insert at Cursor"},remove_{"Delete Event"},source_{"Open Wave"};
    juce::TextButton addPart_{"Add Part"},applyPart_{"Apply Settings"},removePart_{"Delete Empty Part"};
    std::array<juce::Label,3> partLabels_;
    std::array<juce::TextEditor,3> partFields_;
    juce::Label lockLabel_,modeLabel_;
    juce::TextEditor variationLock_;
    juce::ComboBox variationMode_;
    juce::ToggleButton persistVariations_{"Persist Selection"};
    juce::ToggleButton syncVariations_{"Sync to Pattern"};
    ProducerCheckBox ignoreLoops_{"Loop Independent of Segment"},noInvalidate_{"Don't Cut Off"};
    ProducerCheckBox streamEvent_{"Stream this event"};
    enum Field {start, end, length, offset, loopStart, loopEnd, loopLength,
                attenuation, fineTune, volumeRange, pitchRange, belongsTo, fieldCount};
    class TimeField;
    std::array<juce::Label,fieldCount> labels_;
    std::array<ProducerInsetTextEditor,fieldCount> fields_;
    std::array<std::unique_ptr<TimeField>,fieldCount> times_;
    std::array<ProducerCheckBox,32> variations_;
    class PerformanceSlider final : public juce::Slider {
    public:
        std::function<void()> resetToDefault;
    private:
        void mouseDown(const juce::MouseEvent& event) override {
            if(event.mods.isCtrlDown()&&resetToDefault)resetToDefault();
            else juce::Slider::mouseDown(event);
        }
    };
    std::array<PerformanceSlider,4> performanceSliders_;
    std::array<ProducerSpinButton,4> increasePerformance_{ProducerSpinButton{true},ProducerSpinButton{true},ProducerSpinButton{true},ProducerSpinButton{true}};
    std::array<ProducerSpinButton,4> decreasePerformance_{ProducerSpinButton{false},ProducerSpinButton{false},ProducerSpinButton{false},ProducerSpinButton{false}};
    juce::Label variationCaption_,sourceEndCaption_,sourceLengthCaption_,sourceSamples_,belongsBar_,belongsBeat_;
    juce::Label volumeUnit_,volumeRangeUnit_,pitchUnit_,pitchRangeUnit_;
    juce::Label waveName_,sourceEnd_,sourceLength_,waveTimeHeading_,loopTimeHeading_,samplesHeading_,waveSamplesHeading_;
    class InsetLabel final : public juce::Label {
    public:
        bool inset=false;
    private:
        void paintOverChildren(juce::Graphics& g) override {
            if(inset)drawProducerInsetTextFrame(g,getLocalBounds(),true);
        }
    };
    InsetLabel lengthSamples_,offsetSamples_,variationName_;
    std::array<juce::Label,4> compactSourceEnd_,compactSourceLength_;
    std::array<juce::Label,4> waveTimeColumns_,loopTimeColumns_;
    class RangeLockButton final : public juce::ToggleButton {
    public:
        explicit RangeLockButton(const juce::String& name) : juce::ToggleButton(name) {}
        void setCompact(bool compact){compact_=compact;}
    private:
        void paintButton(juce::Graphics&,bool,bool) override;
        bool compact_=false;
    };
    RangeLockButton endLock_{"Lock End"},lengthLock_{"Lock Length"},loopLengthLock_{"Lock Loop Length"};
    ProducerCheckBox useLoop_{"Loop"};
    std::array<ProducerSpinButton,3> increaseLoopSamples_{ProducerSpinButton{true},ProducerSpinButton{true},ProducerSpinButton{true}};
    std::array<ProducerSpinButton,3> decreaseLoopSamples_{ProducerSpinButton{false},ProducerSpinButton{false},ProducerSpinButton{false}};
    juce::Label waveSamplesDivider_,loopSamplesDivider_;
    std::array<std::array<juce::Label,4>,3> sourceLoopTimes_;
    std::array<juce::Label,3> sourceLoopSamples_;
    juce::Component wavePage_,loopPage_,performancePage_,variationsPage_;
    juce::TabbedComponent tabs_{juce::TabbedButtonBar::TabsAtTop};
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
    bool keyPressed(const juce::KeyPress&) override;
    void layoutFloatingPages(int pageWidth);
    void configure();void change(bool remove);
};

class WaveTrackProperties final : public juce::Component,public DocumentEditor {
public:
    WaveTrackProperties(std::shared_ptr<producer::project::Document>,producer::formats::directmusic::WavePartAddress);
    ~WaveTrackProperties() override;
    void selectPart(producer::formats::directmusic::WavePartAddress);
    std::function<juce::String(std::uint32_t)> pchannelName;
    std::function<void(std::uint32_t,const juce::String&)> renamePChannel;
    std::function<void(const std::string&)> failure;
    std::string title() const override {return TRANS("Wave Track Properties").toStdString();}
    void refreshDocument() override;
    void resized() override;
    void paint(juce::Graphics&) override;
private:
    producer::formats::directmusic::WavePartAddress address;
    void commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
    juce::Component groupPage_,flagsPage_,trackPage_,partPage_;
    juce::TabbedComponent tabs_{juce::TabbedButtonBar::TabsAtTop};
    ProducerGroupFrame groupFrame_{"Track Group Assignment"},trackFlagsFrame_{"Flags"},variationFrame_{"Variations"};
    ProducerGroupFrame playbackFrame_{"Playback"},controlFrame_{"Control"},composeFrame_{"Compose"};
    juce::Label groupLabel_,groupNotice_,partNameLabel_,pchannelLabel_,partGainLabel_,trackGainLabel_;
    juce::Label playLabel_,lockLabel_,partUnit_,trackUnit_;
    ProducerInsetTextEditor partName_,pchannel_,pchannelName_,partGain_,trackGain_;
    juce::Slider partSlider_,trackSlider_;
    bool partGainDragging_=false,trackGainDragging_=false;
    ProducerSpinButton channelUp_{true},channelDown_{false};
    ProducerSpinButton partGainUp_{true},partGainDown_{false},trackGainUp_{true},trackGainDown_{false};
    ProducerClassicComboBox group_{15},play_{15},lock_{15};
    ProducerCheckBox sync_{"Lock variations to pattern track"},reset_{"Reset variation order on play"};
    std::array<ProducerCheckBox,5> playback_;
    std::array<ProducerCheckBox,5> control_;
    std::array<ProducerCheckBox,2> compose_;
};
