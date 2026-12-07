#pragma once
#include "DocumentEditor.h"

#include "../appearance/AppKitDocumentViewport.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../appearance/DesignerControls.h"
#include "../appearance/DirectEditorPresentation.h"
namespace desktop { class ClassicContextMenu; class PChannelListWindow; }

class BandEditor final : public DocumentEditor, public desktop::DirectEditorPresentation
{
public:
    BandEditor(std::shared_ptr<producer::project::Document>,producer::formats::directmusic::BandAddress={});
    ~BandEditor() override;
    producer::formats::directmusic::BandAddress address;
    bool available() const noexcept{return valid_;}
    std::size_t selectedInstrument() const noexcept{return selected_;}
    void selectPChannel(std::uint32_t);
    const juce::String& mixStatus() const noexcept{return mixStatus_;}
    juce::WeakReference<desktop::DirectEditorPresentation> returnTo;
    using Reference = juce::WeakReference<BandEditor>;
    std::function<void()> requestProperties,assignDls,assignHalion;
    std::function<bool(std::uint32_t)> canChooseHalionProgram;
    std::function<juce::String(std::uint32_t)> pchannelName;
    std::function<juce::String(const producer::formats::directmusic::BandInstrument&)> dlsPatchName;
    std::function<juce::String(const producer::formats::directmusic::BandInstrument&)> gmPatchName;
    std::function<void(const producer::formats::Chunk&)> insertInPrimary;
    void refreshDocument() override;
    std::string title() const override;
    bool isRootEditor() const noexcept override{return address.standalone();}
    desktop::sequence::Point preferredEditorSize() const override { return {760, 460}; }
    void resizeEditor(int width, int height) override;
    std::string editorWindowTitle() const override { return title(); }
    void* directEditorView() const override { return directView_; }
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    bool scrollDirectEditor(desktop::sequence::Point, float x, float y, bool shift) override;
    bool hasNativeDesigner() const;
    bool snapshotContextMenu(const juce::File&) const;
    bool snapshotPChannelChoices(const juce::File&) const;
private:
    class Mixer;
    class Keyboard;
    class ChannelTable;
    class Chrome;
    using PanelButton = desktop::DesignerControls::Button;
    using MenuPoint = desktop::sequence::Point;
    JUCE_DECLARE_WEAK_REFERENCEABLE(BandEditor)
    std::unique_ptr<Mixer> mixer_;
    std::unique_ptr<Keyboard> keyboard_;
    std::unique_ptr<ChannelTable> list_;
    std::unique_ptr<desktop::PChannelListWindow> channels_;
    std::unique_ptr<desktop::ClassicContextMenu> channelMenu_;
    PanelButton add_{"Add/Remove PChannels"},properties_{"Properties"},insert_{"Insert in Primary"},assign_{"Assign DLS..."};
    PanelButton allKeys_{"All Keys"},noKeys_{"No Keys"};
    std::string notice_;
    std::unique_ptr<Chrome> chrome_;
    desktop::AppKitDocumentViewport viewport_;
    void* directView_ = nullptr;
    desktop::sequence::Rect bounds_, contentBounds_, viewportBounds_, tableBounds_, mixerBounds_, keyboardBounds_,
        noticeBounds_, downloadKeysBounds_, verticalBounds_, horizontalBounds_;
    int offsetX_ = 0, offsetY_ = 0;
    void placeNativeControls();
    void setViewportOffset(int x, int y);
    desktop::AppKitVerticalScrollbar vertical_;
    desktop::AppKitHorizontalScrollbar horizontal_;
    juce::String mixStatus_;
    producer::formats::directmusic::BandView band_;
    std::vector<juce::String> instrumentLabels_;
    std::string motifName_;
    std::optional<producer::formats::Guid> identity_;
    std::size_t selected_=0;
    bool valid_=false,updating_=false,channelHighlighted_;
    int channelCount() const;
    juce::String cellText(std::size_t row, int column) const;
    juce::String rowName(int) const;
    void selectChannelRow(int);
    void activateChannelRow(int);
    void deleteChannelRow(int);
    void showChannelMenu(MenuPoint screenPosition);
    void setNotice(std::string);
    void showChannels();
    void updateMixReadout(std::optional<std::pair<int,int>> values={});
    void highlightChannel();
    void commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
};
