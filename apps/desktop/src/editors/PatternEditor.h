#pragma once

#include "DocumentEditor.h"
#include "EditCommands.h"
#include "PatternRoll.h"
#include "StyleForm.h"
#include "../playback/StylePlayback.h"
#include "../appearance/AppKitEditorChoice.h"
#include "../appearance/DirectEditorPresentation.h"

class PatternVariationTable;
class EmbeddedVariationChoices;
class PatternEditor final : public DocumentEditor, public desktop::DirectEditorPresentation
{
public:
    PatternEditor(std::shared_ptr<producer::project::Document>,std::size_t,std::optional<std::size_t> track,
                  bool choicesWindow,std::function<juce::String(std::uint32_t)> channelName);
    ~PatternEditor() override;
    const std::size_t pattern;
    const std::optional<std::size_t> embeddedTrack;
    std::function<void(producer::formats::directmusic::BandAddress)> openBand;
    std::function<void()> chooseMotifBand;
    std::function<void()> requestMotifProperties;
    std::function<void()> requestNoteProperties;
    std::function<void(const desktop::StylePreviewOptions&,unsigned)> audition;
    std::function<void()> selectPatternTransport;
    std::function<void()> stopAudition;
    std::function<EditorClipboard&()> variationClipboard;
    juce::WeakReference<desktop::DirectEditorPresentation> returnTo;
    bool canCommand(int) const;
    void perform(int);
    void clearSelection();
    void focusEditor();
    std::optional<PatternRoll::NoteSelection> selectedPatternNote() const;
    void editSelectedPatternNote(producer::formats::directmusic::StyleNote,std::optional<std::uint8_t> pitch);
    juce::String notePropertiesTitle() const;
    void showPartPage(std::size_t reference,PatternEditorPage page);
    desktop::StylePreviewOptions auditionOptions() const;
    void setPatternPlayback(std::span<const std::uint32_t>,std::optional<producer::music::Tick>);
    void setAuditionActive(bool active);
    bool hasPatternKeyboardFocus() const;
    bool isRootEditor() const noexcept override{return false;}
    bool isVariationChoices() const noexcept{return bool(embeddedChoices_);}
    bool isMotif() const noexcept;
    std::string title() const override;
    void refreshDocument() override;
    bool snapshotChoices(const juce::File&) const;
    bool snapshotContextMenu(const juce::File&) const;
    bool hasNativeContent() const;
    bool hasNativeInputFocus() const;
    void* directEditorView() const override {return directView_;}
    void setDirectEditorView(void*) override;
    void resizeEditor(int width, int height) override;
    desktop::sequence::Point preferredEditorSize() const override;
    std::string editorWindowTitle() const override { return title(); }
    bool focusDirectEditor() override;
    bool scrollDirectEditor(desktop::sequence::Point,float x,float y,bool shift) override;
    std::function<void()> nativeInputFocusChanged;
private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(PatternEditor)
    using Rect = desktop::sequence::Rect;
    struct Control {
        Rect bounds;
        bool visible = true;
        bool isVisible() const { return visible; }
        void setVisible(bool value) { visible = value; }
        void setBounds(float x, float y, float width, float height) { bounds = {x,y,width,height}; }
    };
    struct ActionButton : Control {
        explicit ActionButton(juce::String label = {}) : caption(std::move(label)) {}
        juce::String caption, title, description;
        std::function<void()> onClick;
        bool enabled = true, checked = false;
        void setButtonText(juce::String value) { caption = std::move(value); }
        void setTitle(juce::String value) { title = std::move(value); }
        void setDescription(juce::String value) { description = std::move(value); }
        void setEnabled(bool value) { enabled = value; }
        bool isEnabled() const { return enabled; }
        bool getToggleState() const { return checked; }
        void setToggleState(bool value, juce::NotificationType) { checked = value; }
    };
    using Toggle = ActionButton;
    struct VariationButton : ActionButton {
        bool hasNotes = false, playbackDisabled = false, playing = false;
        void setPatternContent(bool notes, bool disabled) { hasNotes = notes; playbackDisabled = disabled; }
        void setPlaying(bool value) { playing = value; }
    };
    struct Caption : Control {
        explicit Caption(juce::String text = {}, float height = 15) : text(std::move(text)), height(height) {}
        juce::String text;
        float height;
        void setText(juce::String value, juce::NotificationType) { text = std::move(value); }
    };
    struct MotifScroll : Control {
        juce::Range<double> limits{0,1}, range{0,1};
        double getCurrentRangeStart() const { return range.getStart(); }
    };
    desktop::AppKitEditorChoice page_{22}, part_{22}, note_{22}, visibleVariation_{22};
    desktop::AppKitEditorChoice previewVariation_{22}, previewBand_{22}, boundary_{22};
    void* directView_=nullptr;
    int width_ = 0, height_ = 0;
    bool enabled_ = true;
    Rect localBounds() const { return {0,0,static_cast<float>(width_),static_cast<float>(height_)}; }
    int getWidth() const { return width_; }
    int getHeight() const { return height_; }
    class ChromeFace;
    std::unique_ptr<ChromeFace> chrome_;
    MotifScroll motifScroll_;
    Rect motifTimelineBounds() const;
    void moveMotifScroll(double offset);
    StyleForm form_;
    PatternRoll roll_;
    std::unique_ptr<PatternVariationTable> variationTable_;
    std::unique_ptr<EmbeddedVariationChoices> embeddedChoices_;
    Caption status_;
    Caption motifSwitchCaption_{"Var Switch Point",11},motifCCSummary_{{},11};
    juce::String motifPartCaption_;
    std::function<juce::String(std::uint32_t)> channelName_;
    ActionButton apply_{"Apply"},unique_{"Make Part Unique"},addNote_{"Add Note"},cloneNote_{"Clone Note"},deleteNote_{"Delete Note"};
    ActionButton assignBand_{"Copy Band..."},editBand_{"Open Motif Band"};
    ActionButton motifProperties_{"Properties"};
    ActionButton audition_{"Audition"},stop_{"Stop"};
    ActionButton noteProperties_{"Note Properties"},zoomIn_{"Zoom In"},zoomOut_{"Zoom Out"};
    ActionButton partProperties_{"Part Properties"},partDisclosure_{"Expand Pattern Part"},styleVariationChoices_{"?"};
    std::array<VariationButton,32> styleVariations_;
    Caption membershipLabel_;
    ActionButton allowAll_{"Allow All"},disableVariation_{"Disable"},convertChoices_{"Use DirectMusic Flags"};
    std::array<Toggle,32> membership_;
    Toggle loop_{"Loop"};
    Toggle resetVariation_{"Reset Variation Order on Play"},enablePlay_{"Enable Play"},notifications_{"Send Notifications"};
    producer::formats::directmusic::StyleView view_;
    std::vector<producer::formats::directmusic::BandAddress> previewBands_;
    std::size_t reference_=0,noteIndex_=0,variationIndex_=0;
    std::uint32_t trackFlags_=0;
    std::uint32_t styleVariationMask_=UINT32_MAX;
    std::optional<bool> partExpanded_;
    bool configuring_=false,stylePattern_=false,motifRoll_=false,collapsedMotif_=false;
    int motifVariationCount_=16;
    double motifTicksPerPoint_=8;
    producer::music::Tick motifFirstTick_=0;
    void repaintChrome();
    void layout();
    int motifPartHeaderHeight() const;
    int motifKeyboardHeight() const;
    void layoutMotifTimeline();
    void zoomRoll(double factor);
    void configure();void apply();void notes(int action);
    void changeVisibleVariation(std::size_t,bool solo);
    void changeChoices(std::size_t,std::uint32_t);
    void setRollSelection(std::optional<std::size_t>);
    void openNoteProperties();
    const producer::formats::Chunk& content() const;
    std::size_t selectedPart() const;
    void editSelectedPart(producer::formats::Chunk&,const std::function<void(producer::formats::Chunk&,std::size_t)>&);
    bool commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
};
