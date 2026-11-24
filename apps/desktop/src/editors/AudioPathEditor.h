#pragma once

#include "DocumentEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/formats/audio_path.h>

class AudioPathEditor final : public juce::Component,public juce::DragAndDropContainer,public DocumentEditor {
public:
    AudioPathEditor(std::shared_ptr<producer::project::Document>,bool embedded);
    ~AudioPathEditor() override;
    void refreshDocument() override;
    std::string title() const override;
    bool isRootEditor() const noexcept override{return !embedded_;}
    void resized() override;
    std::function<void()> assignToPrimary;
private:
    class MixTable;
    class EffectPalette;
    struct MixRow {
        std::optional<std::size_t> port,route,buffer;
        juce::String group;
    };
    using Edit=std::function<void(producer::formats::Chunk&)>;
    using Apply=std::function<void(AudioPathEditor&,const juce::AlertWindow&)>;

    bool embedded_,valid_=false;
    std::string pathName_;
    producer::formats::directmusic::AudioPathView path_;
    std::vector<MixRow> mixRows_;
    std::optional<std::size_t> port_,route_,buffer_,effect_;
    std::unique_ptr<MixTable> mix_;
    std::unique_ptr<EffectPalette> palette_;
    juce::StretchableLayoutManager split_;
    juce::StretchableLayoutResizerBar divider_{&split_,1,true};
    std::unique_ptr<juce::AlertWindow> dialog_;
    std::unique_ptr<juce::DialogWindow> insertEffectDialog_;
    juce::TextEditor name_;
    juce::Label paletteLabel_,notice_;
    juce::TextButton addPort_{"Add Port..."},addRoute_{"Add Route..."},editRoute_{"Route Properties..."},deleteRoute_{"Remove Route"};
    juce::TextButton addBuffer_{"Add Buffer..."},editBuffer_{"Buffer Properties..."},deleteBuffer_{"Remove Buffer"};
    juce::TextButton addSend_{"Insert Send..."},addEffect_{"Insert Effect..."},editEffect_{"Effect Properties..."};
    juce::TextButton deleteEffect_{"Delete Effect"},effectUp_{"Move Earlier"},effectDown_{"Move Later"};
    juce::TextButton assign_{"Assign to Primary"};

    void commit(const std::string&,const Edit&);
    void show(std::string title,std::string instruction,const std::function<void(juce::AlertWindow&)>&,Apply);
    void editPort(bool add);
    void editRoute(bool add);
    void addBuffer();
    void editBuffer();
    void editBuses();
    void editSend(bool add);
    void insertEffect(std::optional<int> paletteItem={});
    void editEffect();
    void reorderEffect(int delta);
    void selectMixRow(int row,std::optional<std::size_t> effect={});
    void showCellMenu(int column);
    bool bufferEditable() const;
    bool busesEditable() const;
    void syncRows();
    void syncControls();
    juce::String bufferName(std::size_t) const;
    juce::String effectName(std::size_t,std::size_t) const;
    juce::String busName(std::size_t) const;
};
