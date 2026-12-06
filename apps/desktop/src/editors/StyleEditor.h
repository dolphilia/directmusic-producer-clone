#pragma once

#include "DocumentEditor.h"
#include "StyleForm.h"
#include "../appearance/DirectEditorPresentation.h"

class StyleEditor final : public DocumentEditor, public desktop::DirectEditorPresentation {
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
    using Reference = juce::WeakReference<StyleEditor>;
    bool snapshotBandChoices(const juce::File&) const;
    bool snapshotContextMenu(const juce::File&) const;
    bool hasNativeContent() const;
    bool hasNativeInputFocus() const;
    std::function<void()> nativeInputFocusChanged;
    void* directEditorView() const override { return directView_; }
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    void resizeEditor(int width,int height) override;
    desktop::sequence::Point preferredEditorSize() const override { return {760,550}; }
    std::string editorWindowTitle() const override { return title(); }
private:
    const std::function<juce::String()> displayName_;
    class List;
    std::unique_ptr<List> patterns_,motifs_;
    StyleForm form_;
    JUCE_DECLARE_WEAK_REFERENCEABLE(StyleEditor)
    using MenuAnchor = desktop::sequence::Rect;
    desktop::ClassicTextInput tempo_;
    desktop::AppKitEditorChoice bands_{11,desktop::AppKitEditorChoice::Placement::preferOwner};
    class ChromeFace;
    std::unique_ptr<ChromeFace> chrome_;
    std::unique_ptr<desktop::ClassicChoicePopup> bandActions_;
    void* directView_=nullptr;
    desktop::sequence::Rect bounds_,settingsBounds_,applyBounds_,tempoBounds_,tempoUpBounds_,tempoDownBounds_,
        tempoLabelBounds_,bandLabelBounds_,defaultBandBounds_;
    void layout();
    producer::formats::directmusic::StyleView view_;
    std::vector<producer::formats::directmusic::StyleBand> bandValues_;
    std::optional<std::size_t> selectedPattern_;
    bool settingsVisible_=false;
    void selected(std::size_t);
    void updateBandControls();
    void makeDefaultBand();
    void showBandActions(MenuAnchor anchor);
    juce::String tempoText() const;
    void stepTempo(int step);
    void applyTempo();
    void applyStyle();
    void duplicatePattern();
    void removePattern();
    void removeBand();
    bool commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&,bool ownership=false);
};
