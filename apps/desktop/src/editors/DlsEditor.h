#pragma once
#include "DocumentEditor.h"
#include "EditCommands.h"
#include "../appearance/MenuCommandBinding.h"
#include "../playback/DlsPlayback.h"
#include "../appearance/AppKitEditorChoice.h"
#include "../appearance/DirectEditorPresentation.h"
class DlsEditor final : public DocumentEditor, public desktop::DirectEditorPresentation {
public:
    explicit DlsEditor(std::shared_ptr<producer::project::Document>);
    ~DlsEditor() override;
    using Reference = juce::WeakReference<DlsEditor>;
    std::function<void(std::vector<producer::engine::Sample>,int)> audition;
    std::function<void()> stopAudition;
    std::function<producer::formats::directmusic::DlsQueries()> auditionQueries;
    std::function<void()> chooseWaveFile;
    std::function<void()> chooseProjectWave;
    std::function<void(producer::formats::Chunk)> createWaveDocument;
    std::function<void(std::size_t instrument,std::size_t region)> requestRegionProperties;
    std::function<void(std::optional<std::size_t>)> poolWaveViewChanged;
    std::function<void()> waveZoomChanged;
    void addWave(const producer::formats::Chunk&,const std::string& fallbackName={});
    void openPoolWave(std::size_t);
    void openInstrument(std::size_t,std::size_t region=0);
    void openCollection();
    std::optional<std::size_t> openedPoolWave() const noexcept;
    juce::String waveZoomStatus() const;
    juce::String waveFormatStatus() const;
    bool canZoomWave(bool in) const noexcept;
    void zoomWave(bool in);
    void bindPcmCommands(desktop::ApplicationCommands&);
    bool canPcmCommand(int,const EditorClipboard&) const;
    void performPcmCommand(int,EditorClipboard&);
    void refreshDocument() override;
    void refreshAuditionNotice();
    std::string title() const override;
    bool hasNativeContent() const;
    desktop::sequence::Point preferredEditorSize() const override { return {760, 520}; }
    void resizeEditor(int, int) override;
    std::string editorWindowTitle() const override { return title(); }
    void* directEditorView() const override { return directView_; }
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    bool scrollDirectEditor(desktop::sequence::Point, float x, float y, bool shift) override;
    bool snapshotRegionWaveChoices(const juce::File&) const;
    bool snapshotCollectionChoices(const juce::File&) const;
    bool snapshotContextMenu(const juce::File&) const;
private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(DlsEditor)
    void* directView_ = nullptr;
    bool instrumentPanelVisible() const;
    void layout();
    class Canvas;std::unique_ptr<Canvas> canvas_;
    class InstrumentPanel;std::unique_ptr<InstrumentPanel> instrumentPanel_;
    desktop::AppKitEditorChoice instruments_{22}, regions_{22}, waves_{22}, page_{22};
    using Rect = desktop::sequence::Rect;
    Rect bounds_;
    struct CollectionButton {
        explicit CollectionButton(juce::String text) : caption(std::move(text)) {}
        void setBounds(float x, float y, float width, float height) { frame = {x, y, width, height}; }
        Rect bounds() const { return frame; }
        void setVisible(bool value) { visible = value; }
        void setEnabled(bool value) { enabled = value; }
        bool isVisible() const { return visible; }
        bool isEnabled() const { return enabled; }
        void setTooltip(juce::String value) { tooltip = std::move(value); }
        const juce::String caption;
        juce::String tooltip;
        Rect frame;
        std::function<void()> onClick;
        bool visible = true, enabled = true;
    };
    struct Notice {
        void setText(const juce::String& value, juce::NotificationType) { text = value; }
        void paint(desktop::sequence::Painter&) const;
        juce::String text;
        Rect bounds;
    };
    class CollectionFace;
    class PoolFace;
    class InstrumentViewportFace;
    Notice notice_;
    std::unique_ptr<InstrumentViewportFace> instrumentViewportFace_;
    void presentCollectionViews();
    void scrollWaveTo(double first);
    CollectionButton tone_{"Add Tone"},import_{"Import Wave..."},add_{"Add Instrument"},preview_{"Audition"},stop_{"Stop"},inherit_{"Inherit Wave"};
    CollectionButton addProjectWave_{"Add Project Wave..."},extractWave_{"Create Wave Document"};
    CollectionButton addRegion_{"Add Region"},duplicateRegion_{"Duplicate Region"},deleteRegion_{"Delete Region"},trim_{"Trim to Range"},scale_{"Scale PCM"};
    class CollectionField;
    std::array<std::unique_ptr<CollectionField>,6> fields_;
    std::unique_ptr<CollectionFace> collectionFace_;
    std::unique_ptr<PoolFace> poolFace_;
    producer::formats::directmusic::DlsView view_;
    std::size_t instrument_=0,wave_=0;std::optional<std::size_t> region_;
    std::optional<std::pair<std::size_t,std::size_t>> waveformLoop_;
    bool showPoolWave_=false;
    std::size_t waveFirst_=0;
    double waveFramesPerPoint_=1.0;
    juce::String waveFormat_;
    bool updating_=false,valid_=false,showInstrumentPanel_=false;int fieldsUsed_=0;
    void selectRegion(std::optional<std::size_t>);
    producer::formats::directmusic::Region sampleValue() const;
    bool auditionUsesWave() const;
    void configure();void commit();void play(int key);
    void repaintWaveform();
    void selectWave(std::size_t);
    void trimPcm();void scalePcm();
    std::size_t pcmInsertion() const;
    void updateWaveScroll();
    std::pair<std::size_t,std::size_t> pcmSelection() const;
    void setPcmSelection(std::size_t begin,std::size_t end,std::size_t insertion);
    bool change(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
};
