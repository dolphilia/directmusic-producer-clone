#pragma once

#include "HarmonyKeyboard.h"
#include "StyleEditor.h"
#include "../appearance/ProducerLook.h"
#include <producer/formats/chord_map.h>

class ChordMapEditor final:public juce::Component,public DocumentEditor,private juce::ScrollBar::Listener {
public:
    explicit ChordMapEditor(std::shared_ptr<producer::project::Document>);
    ~ChordMapEditor() override;
    void refreshDocument() override;
    void resized() override;
    void paint(juce::Graphics&) override;
    juce::PopupMenu chordMapMenu();
    std::optional<producer::formats::directmusic::ChordMapChordAddress> selectedChordForProperties() const;
    bool hasSelectedSignpostGroup() const;
    using ConnectionAddress=std::pair<std::uint16_t,std::size_t>;
    struct ConnectionSelection {
        ConnectionAddress address;
        producer::formats::directmusic::ChordMapConnection connection;
    };
    std::optional<ConnectionSelection> selectedPathConnection() const;
    void editPathConnection(ConnectionAddress,producer::formats::directmusic::ChordMapConnection);
    std::function<void(bool open)> propertySelectionChanged;
    std::function<void()> showMapProperties;
private:
    void paintPathRuler(juce::Graphics&);
    class Graph;
    class Palette;
    class SignpostTable;
    class PathViewport final : public juce::Viewport {
    public:
        explicit PathViewport(juce::ScrollBar& horizontal) : horizontal_(horizontal) {}
        std::function<void()> scrolled;
    private:
        juce::ScrollBar* createScrollBarComponent(bool vertical) override;
        void visibleAreaChanged(const juce::Rectangle<int>&) override { if(scrolled)scrolled(); }
        bool keyPressed(const juce::KeyPress&) override;
        juce::ScrollBar& horizontal_;
    };
    std::unique_ptr<Graph> graph_;
    std::unique_ptr<Palette> pathPalette_;
    std::unique_ptr<SignpostTable> signpostTable_;
    ProducerScrollBar pathHorizontal_{false};
    PathViewport graphViewport_{pathHorizontal_};
    juce::Viewport formViewport_;
    juce::Component pathPane_;
    juce::StretchableLayoutManager paneLayout_;
    juce::StretchableLayoutResizerBar paneDivider_{&paneLayout_,1,true};
    juce::Rectangle<int> pathRuler_,paletteHeading_;
    StyleForm form_;
    HarmonyKeyboard chordKeys_{"ChordMap Chord",4},scaleKeys_{"ChordMap Scale",1};
    juce::Label chordKeysLabel_,scaleKeysLabel_;
    juce::ComboBox palette_,node_,page_,record_,layer_,destination_,cadence_;
    juce::Label status_;
    juce::TextButton addNode_{"Add Chord"},apply_{"Apply"},add_{"Add"},remove_{"Delete"},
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
    void scrollBarMoved(juce::ScrollBar*,double start) override;
    void apply();
    producer::formats::directmusic::ChordMapConnection connectionFromForm() const;
    void addItem();
    void removeItem();
    bool commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
};
