#pragma once

#include "DocumentEditor.h"
#include "../appearance/AppKitProjectTreeDockControl.h"
#include "../appearance/DesignerControls.h"
#include "../appearance/DirectEditorPresentation.h"
namespace desktop { class ClassicContextMenu; }
#include "../appearance/AudioPathBusesContent.h"
#include "../appearance/InsertEffectContent.h"
#include "../appearance/TextChoiceContent.h"
#include <producer/formats/audio_path.h>

class AudioPathEditor final : public DocumentEditor, public desktop::DirectEditorPresentation
{
public:
    AudioPathEditor(std::shared_ptr<producer::project::Document>,bool embedded);
    ~AudioPathEditor() override;
    void refreshDocument() override;
    std::string title() const override;
    bool isRootEditor() const noexcept override{return !embedded_;}
    desktop::sequence::Point preferredEditorSize() const override { return {900, 480}; }
    void resizeEditor(int width, int height) override;
    std::string editorWindowTitle() const override { return title(); }
    void* directEditorView() const override { return directView_; }
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    void setDocumentActive(bool);
    bool hasNativeDesigner() const;
    bool snapshotForm(const juce::File&) const;
    bool snapshotChoices(const juce::File&) const;
    bool snapshotPaletteDrag(const juce::File&) const;
    bool snapshotEffectCellDrag(const juce::File&) const;
    bool snapshotContextMenu(const juce::File&) const;
    std::function<void()> assignToPrimary;
private:
    class MixTable;
    class EffectPalette;
    using Button = desktop::DesignerControls::Button;
    using Reference = juce::WeakReference<AudioPathEditor>;
    JUCE_DECLARE_WEAK_REFERENCEABLE(AudioPathEditor)
    struct MixRow {
        std::optional<std::size_t> port,route,buffer;
        juce::String group;
    };
    using Edit=std::function<void(producer::formats::Chunk&)>;

    bool embedded_,valid_=false;
    std::string pathName_;
    producer::formats::directmusic::AudioPathView path_;
    std::vector<MixRow> mixRows_;
    std::optional<std::size_t> port_,route_,buffer_,effect_;
    std::unique_ptr<MixTable> mix_;
    std::unique_ptr<EffectPalette> palette_;
    std::string notice_;
    desktop::AppKitTextChoiceSheet choiceSheet_;
    desktop::AppKitContentSheet<desktop::AudioPathBusesContent, desktop::AudioPathBusesContent::Value> busesSheet_;
    desktop::AppKitContentSheet<desktop::InsertEffectContent, desktop::InsertEffectContent::Choice> insertEffectSheet_;
    Button addPort_{"Add Port..."},addRoute_{"Add Route..."},editRoute_{"Route Properties..."},deleteRoute_{"Remove Route"};
    Button addBuffer_{"Add Buffer..."},editBuffer_{"Buffer Properties..."},deleteBuffer_{"Remove Buffer"};
    Button addSend_{"Insert Send..."},addEffect_{"Insert Effect..."},editEffect_{"Effect Properties..."};
    Button deleteEffect_{"Delete Effect"},effectUp_{"Move Earlier"},effectDown_{"Move Later"};
    Button assign_{"Assign to Primary"};
    std::unique_ptr<desktop::DesignerControls> chrome_;
    std::unique_ptr<desktop::ClassicContextMenu> cellMenu_;
    void* directView_ = nullptr;
    desktop::sequence::Rect bounds_, mixFrame_, dividerFrame_, paletteFrame_;
    struct DividerDrag { float start; int width; double fraction; };
    std::optional<DividerDrag> dividerDrag_;
    double paletteFraction_ = 0.22;
    int paletteWidth_ = 0, maximumPaletteWidth_ = 0;
    bool dividerHighlighted_ = false;
    std::unique_ptr<desktop::AppKitPaneControl> dividerInput_;
    void* nativePresentationAnchor() const;
    void placeNativeControls();
    void restoreFocusIfDisabled(const Button&);
    void setPaletteWidth(int);

    void setNotice(std::string);
    void commit(const std::string&,const Edit&);
    void rename(const std::string&);
    void showChoiceForm(desktop::TextChoiceContent::Form, std::vector<desktop::TextChoiceContent::Field>,
                        std::function<void(AudioPathEditor&, const desktop::TextChoiceContent::Value&)>);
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
