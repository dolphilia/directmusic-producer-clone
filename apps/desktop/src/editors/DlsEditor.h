#pragma once
#include "DocumentEditor.h"
#include "EditCommands.h"
#include "../appearance/ProducerLook.h"
#include "../playback/DlsPlayback.h"
#include <juce_gui_basics/juce_gui_basics.h>
class DlsEditor final:public juce::Component,public DocumentEditor,private juce::ScrollBar::Listener {
public:
    explicit DlsEditor(std::shared_ptr<producer::project::Document>);
    ~DlsEditor() override;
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
    void bindPcmCommands(juce::ApplicationCommandManager&);
    bool canPcmCommand(int,const EditorClipboard&) const;
    void performPcmCommand(int,EditorClipboard&);
    void refreshDocument() override;
    void refreshAuditionNotice();
    void resized() override;
    void paint(juce::Graphics&) override;
    std::string title() const override;
private:
    class Canvas;std::unique_ptr<Canvas> canvas_;
    class InstrumentPanel;std::unique_ptr<InstrumentPanel> instrumentPanel_;
    juce::Viewport instrumentViewport_;
    juce::ComboBox instruments_,regions_,waves_,page_;
    juce::TextButton tone_{"Add Tone"},import_{"Import Wave..."},add_{"Add Instrument"},preview_{"Audition"},stop_{"Stop"},inherit_{"Inherit Wave"};
    juce::TextButton addProjectWave_{"Add Project Wave..."},extractWave_{"Create Wave Document"};
    juce::TextButton addRegion_{"Add Region"},duplicateRegion_{"Duplicate Region"},deleteRegion_{"Delete Region"},trim_{"Trim to Range"},scale_{"Scale PCM"};
    std::array<juce::TextButton,4> pcmButtons_{juce::TextButton{"Cut"},juce::TextButton{"Copy"},juce::TextButton{"Paste"},juce::TextButton{"Delete"}};
    juce::Label notice_;
    ProducerScrollBar waveScroll_{false};
    ProducerToolbarButton waveZoomIn_{"Zoom In",ProducerToolbarButton::Icon::zoomIn},
        waveZoomOut_{"Zoom Out",ProducerToolbarButton::Icon::zoomOut};
    std::array<juce::Label,10> labels_;std::array<juce::TextEditor,10> fields_;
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
    void selectWave(std::size_t);
    void trimPcm();void scalePcm();
    std::size_t pcmInsertion() const;
    void updateWaveScroll();
    void scrollBarMoved(juce::ScrollBar*,double first) override;
    std::pair<std::size_t,std::size_t> pcmSelection() const;
    void setPcmSelection(std::size_t begin,std::size_t end,std::size_t insertion);
    bool change(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
};
