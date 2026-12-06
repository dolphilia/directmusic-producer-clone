#pragma once

#include "HarmonyKeyboard.h"
#include "DocumentEditor.h"
#include "../appearance/MenuModel.h"
#include "NativeStyleForm.h"
#include "../appearance/AppKitEditorChoice.h"
#include "../appearance/DirectEditorPresentation.h"
#include <producer/formats/chord_map.h>

class ChordMapEditor final : public DocumentEditor, public desktop::DirectEditorPresentation {
public:
    explicit ChordMapEditor(std::shared_ptr<producer::project::Document>);
    ~ChordMapEditor() override;
    void refreshDocument() override;
    using Reference = juce::WeakReference<ChordMapEditor>;
    desktop::sequence::Point preferredEditorSize() const override { return {780,570}; }
    std::string editorWindowTitle() const override { return title(); }
    void resizeEditor(int width,int height) override;
    desktop::MenuModel chordMapMenu();
    std::optional<producer::formats::directmusic::ChordMapChordAddress> selectedChordForProperties() const;
    bool hasSelectedSignpostGroup() const;
    using ConnectionAddress=std::pair<std::uint16_t,std::size_t>;
    struct ConnectionSelection {
        ConnectionAddress address;
        producer::formats::directmusic::ChordMapConnection connection;
    };
    std::optional<ConnectionSelection> selectedPathConnection() const;
    void editPathConnection(ConnectionAddress,producer::formats::directmusic::ChordMapConnection);
    bool snapshotDetailChoices(const juce::File&) const;
    bool snapshotContextMenu(const juce::File&) const;
    bool hasNativeGraph() const;
    bool hasNativeInputFocus() const;
    std::function<void()> nativeInputFocusChanged;
    void* directEditorView() const override { return directView_; }
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    bool scrollDirectEditor(desktop::sequence::Point, float x, float y, bool shift) override;
    std::function<void(bool open)> propertySelectionChanged;
    std::function<void()> showMapProperties;
private:
    class RulerFace;
    class ChromeFace;
    std::unique_ptr<RulerFace> rulerFace_;
    std::unique_ptr<ChromeFace> chromeFace_;
    void* directView_=nullptr;
    JUCE_DECLARE_WEAK_REFERENCEABLE(ChordMapEditor)
    desktop::sequence::Rect bounds_, pathRuler_, paletteHeading_, dividerFrame_, signpostFrame_;
    desktop::sequence::Rect chordKeyFrame_, scaleKeyFrame_;
    std::optional<double> signpostRatio_;
    void layout();
    void placeHarmonyKeyboards();
    bool dropPaletteChord(std::size_t,desktop::sequence::Point screen);
    void repaintPathRuler();
    class Graph;
    class Palette;
    class SignpostTable;
    std::unique_ptr<Graph> graph_;
    std::unique_ptr<Palette> pathPalette_;
    std::unique_ptr<SignpostTable> signpostTable_;
    class PathViewport;
    std::unique_ptr<PathViewport> graphViewport_;
    StyleForm form_;
    HarmonyKeyboard chordKeys_{"ChordMap Chord",4},scaleKeys_{"ChordMap Scale",1};
    struct DetailsLabel {
        juce::String text;
        desktop::sequence::Rect bounds;
        bool visible = true;
        bool isVisible() const { return visible; }
        void setVisible(bool v) { visible = v; }
        void setText(juce::String caption,juce::NotificationType) { text = std::move(caption); }
        void setBounds(desktop::sequence::Rect area) { bounds = area; }
    };
    struct DetailsButton {
        explicit DetailsButton(juce::String text) : label(std::move(text)) {}
        juce::String label;
        std::function<void()> onClick;
        desktop::sequence::Rect bounds;
        bool enabled = true, visible = true;
        bool isVisible() const { return visible; }
        bool isEnabled() const { return enabled; }
        void setVisible(bool value) { visible = value; }
        void setEnabled(bool value) { enabled = value; }
        const juce::String& getButtonText() const { return label; }
        void setButtonText(juce::String caption) { label = std::move(caption); }
        void setBounds(desktop::sequence::Rect area) { bounds = area; }
    };
    DetailsLabel chordKeysLabel_,scaleKeysLabel_,status_;
    desktop::AppKitEditorChoice palette_{24},node_{24},page_{23},record_{22},layer_{22},destination_{22},cadence_{23};
    DetailsButton addNode_{"Add Chord"},apply_{"Apply"},add_{"Add"},remove_{"Delete"},
        addCadence_{"Add Cadence"},removeCadence_{"Delete Cadence"};
    producer::formats::directmusic::ChordMapView view_;
    std::optional<std::uint16_t> selected_;
    std::size_t paletteIndex_=0,connection_=0,signpost_=0,layerIndex_=0,cadenceIndex_=0;
    bool configuring_=false,detailsVisible_=false,syncingPathScroll_=false;
    const producer::formats::directmusic::ChordMapNode* selectedNode() const;
    struct ChordSelection {
        producer::formats::directmusic::ChordMapChordAddress address;
        const producer::formats::directmusic::ChordMapChord* chord;
    };
    std::optional<ChordSelection> selectedChord() const;
    void toggleChordTone(unsigned note,bool scale);
    void selectNode(std::uint16_t,bool showChord);
    void moveNode(std::uint16_t,producer::formats::directmusic::ChordMapPosition);
    void clearPathPropertySelection();
    void configure();
    void showDetails(int page);
    void addPathChord();
    void insertSignpost();
    void insertSignpostPair(std::size_t signpost);
    void layoutDesigner();
    void apply();
    producer::formats::directmusic::ChordMapConnection connectionFromForm() const;
    void addItem();
    void removeItem();
    bool commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
};
