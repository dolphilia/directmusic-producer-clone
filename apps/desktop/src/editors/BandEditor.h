#pragma once
#include "DocumentEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>

class PChannelListDialog;

class BandEditor final:public juce::Component,public DocumentEditor,private juce::TableListBoxModel {
public:
    BandEditor(std::shared_ptr<producer::project::Document>,producer::formats::directmusic::BandAddress={});
    ~BandEditor() override;
    producer::formats::directmusic::BandAddress address;
    bool available() const noexcept{return valid_;}
    std::size_t selectedInstrument() const noexcept{return selected_;}
    void selectPChannel(std::uint32_t);
    const juce::String& mixStatus() const noexcept{return mixStatus_;}
    juce::Component::SafePointer<juce::Component> returnTo;
    std::function<void()> requestProperties,assignDls;
    std::function<juce::String(std::uint32_t)> pchannelName;
    std::function<juce::String(const producer::formats::directmusic::BandInstrument&)> dlsPatchName;
    std::function<void(const producer::formats::Chunk&)> insertInPrimary;
    void refreshDocument() override;
    std::string title() const override;
    bool isRootEditor() const noexcept override{return address.standalone();}
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    class Mixer;
    class Keyboard;
    class ChannelTable;
    juce::Component content_;
    juce::Viewport viewport_;
    std::unique_ptr<Mixer> mixer_;
    std::unique_ptr<Keyboard> keyboard_;
    std::unique_ptr<ChannelTable> list_;
    std::unique_ptr<PChannelListDialog> channels_;
    juce::TextButton add_{"Add/Remove PChannels"},properties_{"Properties"},insert_{"Insert in Primary"},assign_{"Assign DLS..."};
    juce::TextButton allKeys_{"All Keys"},noKeys_{"No Keys"};
    juce::Label notice_,downloadKeysLabel_{"","DLS Download Keys (0-127)"};
    juce::String mixStatus_;
    producer::formats::directmusic::BandView band_;
    std::vector<juce::String> instrumentLabels_;
    std::string motifName_;
    std::optional<producer::formats::Guid> identity_;
    std::size_t selected_=0;
    bool valid_=false,updating_=false,channelHighlighted_;
    int getNumRows() override;
    juce::String cellText(std::size_t row,int column) const;
    juce::String rowName(int) const;
    void paintRowBackground(juce::Graphics&,int,int,int,bool) override;
    void paintCell(juce::Graphics&,int,int,int,int,bool) override;
    juce::String getCellTooltip(int,int) override;
    void cellClicked(int,int,const juce::MouseEvent&) override;
    void cellDoubleClicked(int,int,const juce::MouseEvent&) override;
    void backgroundClicked(const juce::MouseEvent&) override;
    void returnKeyPressed(int) override;
    void deleteKeyPressed(int) override;
    void selectedRowsChanged(int) override;
    void showChannelMenu(juce::Point<int> screenPosition);
    void showChannels();
    void updateMixReadout(std::optional<std::pair<int,int>> values={});
    void highlightChannel();
    void commit(const std::string&,const std::function<void(producer::formats::Chunk&)>&);
};
