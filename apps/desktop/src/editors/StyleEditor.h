#pragma once
#include "DocumentEditor.h"
#include "EditCommands.h"
#include "PatternRoll.h"
#include "../appearance/ProducerLook.h"
#include "../playback/StylePlayback.h"
#include <producer/formats/style.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <span>

class StylePaneLabel final : public juce::Label {
public:
    using Label::Label;
private:
    void paint(juce::Graphics&) override;
};

class StyleForm final:public juce::Component {
public:
    void clear();
    void add(const juce::String& title,const juce::String& value);
    void addChoice(const juce::String& title,std::span<const std::pair<int,juce::String>> choices,int value);
    juce::String value(std::size_t index) const;
    std::function<void()> apply,cancel;
    void resized() override;
private:
    struct Row {
        Row(const juce::String& title);
        StylePaneLabel label;
        juce::TextEditor text;
        std::unique_ptr<ProducerListComboBox> choice;
    };
    std::vector<std::unique_ptr<Row>> rows_;
};

class StyleEditor final:public juce::Component,public DocumentEditor {
public:
    StyleEditor(std::shared_ptr<producer::project::Document>,std::function<juce::String()> displayName);
    ~StyleEditor() override;
    std::string title() const override;
    std::function<void(std::size_t)> openPattern;
    std::function<void(std::size_t)> locatePattern;
    std::function<void(producer::formats::directmusic::BandAddress)> openBand;
    std::function<void()> ownershipChanged;
    void selectPattern(std::size_t);
    void addBand();
    void addPattern(bool motif);
    std::optional<std::size_t> selectedPattern() const{return selectedPattern_;}
    bool hasCommittedTempoFocus() const;
    void refreshDocument() override;
    void resized() override;void paint(juce::Graphics&) override;
private:
    const std::function<juce::String()> displayName_;
    class List;
    class BandChoice final : public ProducerClassicComboBox {
    public:
        std::function<void(juce::Rectangle<int>)> showActions;
    private:
        void mouseDown(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
        bool keyPressed(const juce::KeyPress&) override;
    };
    std::unique_ptr<List> patterns_,motifs_;
    StyleForm form_;
    StylePaneLabel tempoLabel_{"","Tempo:"},bandLabel_{"","Bands:"};
    ProducerInsetTextEditor tempo_;
    ProducerSpinButton tempoUp_{true},tempoDown_{false};
    BandChoice bands_;
    ProducerCheckBox defaultBand_{"Default"};
    ProducerDialogButton settings_{"4/4"},apply_{"Apply Style"};
    producer::formats::directmusic::StyleView view_;
    std::vector<producer::formats::directmusic::StyleBand> bandValues_;
    std::optional<std::size_t> selectedPattern_;
    bool settingsVisible_=false;
    void selected(std::size_t);
    void updateBandControls();
    void mouseUp(const juce::MouseEvent&) override;
    void showBandActions(juce::Rectangle<int> anchor);
    void stepTempo(int step);
    void applyTempo();
    void applyStyle();void duplicatePattern();void removePattern();void removeBand();
    bool commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&,bool ownership=false);
};

class PatternVariationTable;
class EmbeddedVariationChoices;
class PatternEditor final:public juce::Component,public DocumentEditor,private juce::ScrollBar::Listener {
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
    juce::Component::SafePointer<juce::Component> returnTo;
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
    void setAuditionActive(bool active){stop_.setEnabled(active);}
    bool isRootEditor() const noexcept override{return false;}
    bool isVariationChoices() const noexcept{return bool(embeddedChoices_);}
    bool isMotif() const noexcept;
    std::string title() const override;
    void refreshDocument() override;
    void resized() override;void paint(juce::Graphics&) override;
private:
    juce::ComboBox page_,part_,note_,visibleVariation_,previewVariation_,previewBand_,boundary_;
    juce::Viewport viewport_;
    ProducerScrollBar motifScroll_{false};
    StyleForm form_;
    PatternRoll roll_;
    std::unique_ptr<PatternVariationTable> variationTable_;
    std::unique_ptr<EmbeddedVariationChoices> embeddedChoices_;
    StylePaneLabel status_;
    StylePaneLabel motifSwitchCaption_{"","Var Switch Point"},motifCCSummary_;
    juce::String motifPartCaption_;
    std::function<juce::String(std::uint32_t)> channelName_;
    juce::TextButton apply_{"Apply"},unique_{"Make Part Unique"},addNote_{"Add Note"},cloneNote_{"Clone Note"},deleteNote_{"Delete Note"};
    juce::TextButton assignBand_{"Copy Band..."},editBand_{"Open Motif Band"};
    juce::TextButton motifProperties_{"Properties"};
    juce::TextButton audition_{"Audition"},stop_{"Stop"};
    juce::TextButton noteProperties_{"Note Properties"},zoomIn_{"Zoom In"},zoomOut_{"Zoom Out"};
    ProducerDialogButton partProperties_{"Part Properties"};
    ProducerDisclosureButton partDisclosure_{"Expand Pattern Part"};
    ProducerDialogButton styleVariationChoices_{"?"};
    std::array<ProducerVariationButton,32> styleVariations_;
    juce::TextButton allowAll_{"Allow All"},disableVariation_{"Disable"},convertChoices_{"Use DirectMusic Flags"};
    StylePaneLabel membershipLabel_;
    std::array<juce::ToggleButton,32> membership_;
    juce::ToggleButton loop_{"Loop"};
    juce::ToggleButton resetVariation_{"Reset Variation Order on Play"},enablePlay_{"Enable Play"},notifications_{"Send Notifications"};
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
    void paintMotifTimeline(juce::Graphics&,juce::Rectangle<int> rows);
    juce::Rectangle<int> motifTimelineBounds() const;
    int motifPartHeaderHeight() const;
    int motifKeyboardHeight() const;
    void layoutMotifTimeline();
    void zoomRoll(double factor);
    void scrollBarMoved(juce::ScrollBar*,double) override;
    void configure();void apply();void notes(int action);
    void changeChoices(std::size_t,std::uint32_t);
    void setRollSelection(std::optional<std::size_t>);
    void openNoteProperties();
    const producer::formats::Chunk& content() const;
    std::size_t selectedPart() const;
    void editSelectedPart(producer::formats::Chunk&,const std::function<void(producer::formats::Chunk&,std::size_t)>&);
    bool commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
};
