#pragma once
#include "DocumentEditor.h"
#include "EditCommands.h"
#include "../appearance/MenuCommandBinding.h"
#include "../playback/WavePlayback.h"
#include <producer/formats/wave_edit.h>

#include "../appearance/DesignerControls.h"
#include "../appearance/DirectEditorPresentation.h"
#include "../appearance/TextChoiceContent.h"
namespace desktop { class AppKitFilePanel; class ClassicContextMenu; }
class WaveEditor final : public DocumentEditor, public desktop::DirectEditorPresentation {
public:
    WaveEditor(std::shared_ptr<producer::project::Document>,bool snapToZero);
    ~WaveEditor() override;
    using Reference = juce::WeakReference<WaveEditor>;
    std::function<void(producer::engine::WaveClip)> audition;
    std::function<void()> stopAudition;
    std::function<void(std::size_t,std::size_t)> insertInPrimary;
    std::function<void(const producer::formats::Chunk&)> validateEdit;
    std::function<void()> selectionChanged,showProperties;
    std::function<void(bool)> snapToZeroChanged;
    std::function<void(const producer::formats::directmusic::Region&)> loopPreviewChanged;
    // A drag reports its previous loop. Other edits publish the current source.
    std::function<void(std::optional<producer::formats::directmusic::WaveLoopRange>)> sourceEdited;
    void bindPcmCommands(desktop::ApplicationCommands&);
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
    void refreshDocument() override;
    bool hasNativeInputFocus() const;
    bool nativeWaveformActive() const;
    bool snapshotNativeWaveform(const juce::File&) const;
    desktop::sequence::Point preferredEditorSize() const override {return {760, 500};}
    void resizeEditor(int, int) override;
    std::string editorWindowTitle() const override {return title();}
    void* directEditorView() const override {return directView_;}
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    bool snapshotPropertyPageChoices(const juce::File&) const;
    bool snapshotStreamingForm(const juce::File&) const;
    bool snapshotStreamingChoices(const juce::File&) const;
    bool snapshotContextMenu(const juce::File&) const;
private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(WaveEditor)
    using Rect = desktop::sequence::Rect;
    using TextButton = desktop::DesignerControls::Button;
    struct Label {
        void setVisible(bool value) { visible = value; }
        juce::String text;
        Rect bounds;
        bool visible = false;
    };
    class Controls;
    class Field;
    std::array<std::unique_ptr<Field>, 5> fields_;
    std::unique_ptr<Controls> controls_;
    std::array<Label, 5> labels_;
    Label notice_, visibleRange_;
    TextButton zoomIn_{"Zoom waveform in"}, zoomOut_{"Zoom waveform out"}, tools_{"Hide Wave Tools"};
    Rect bounds_, pageBounds_, scrollBounds_;
    int page_ = 1;
    void layout();
    bool samplePage() const { return page_ == 1; }
    void selectPage(int page);
    bool snapToZero_;
    class Canvas;
    std::unique_ptr<Canvas> canvas_;
    TextButton tone_{"Generate Tone"},apply_{"Apply Sample"},trim_{"Trim to Range"},scale_{"Scale PCM"},play_{"Audition"},stop_{"Stop"},insert_{"Insert in Primary"},export_{"Export PCM..."};
    TextButton fit_{"Fit"};
    TextButton setLoop_{"Set Loop From Selection"},loopTools_{"Loop Tools..."},streaming_{"Streaming..."};
    juce::String fieldText(std::size_t index) const;
    void setFieldText(std::size_t index, const juce::String&);
    producer::formats::directmusic::PcmInfo info_;producer::formats::directmusic::PcmAudio pcm_;
    producer::formats::directmusic::Region sample_;
    std::size_t begin_=0,end_=0,insertion_=0;bool valid_=false,configuring_=false;int used_=0;
    bool showSelection_=false;
    bool showCursorStatus_=false;
    std::optional<std::size_t> playbackFrame_;
    desktop::ApplicationCommands* commands_=nullptr;
    std::size_t firstFrame_=0,visibleFrames_=0;
    double framesPerPoint_=64.0;
    bool toolsVisible_=false;
    bool loopLengthLocked_=false;
    bool selectionLengthLocked_=false;
    std::unique_ptr<desktop::AppKitFilePanel> chooser_;
    desktop::AppKitTextChoiceSheet streamingSheet_;
    std::unique_ptr<desktop::ClassicContextMenu> loopMenu_;
    void* directView_=nullptr;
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
    void confirmStreaming(const juce::String& readAhead, bool streaming, bool loadOnDemand);
    void scrollTo(double start);
    void editLoopFromSelection(bool clear);
    void findBestLoopEnd();
    void cloneLoop();
    void showLoopTools(Rect anchor, std::optional<desktop::sequence::Point> screenPosition = {});
    bool changeLoop(const std::string&,const std::function<void(producer::formats::Chunk&)>&,
                std::optional<producer::formats::directmusic::WaveLoopRange> loopBeforeDrag={});
    bool change(const std::string&,const std::function<void(producer::formats::Chunk&)>&,
                std::optional<producer::formats::directmusic::WaveLoopRange> loopBeforeDrag={},
                producer::project::Document::HistoryOnSave=producer::project::Document::HistoryOnSave::retain);
};
