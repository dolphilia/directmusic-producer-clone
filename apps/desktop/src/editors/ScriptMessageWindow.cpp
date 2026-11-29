#include "../appearance/ProducerLook.h"
#include "ScriptMessageWindow.h"
#include "../appearance/ReskiaRaster.h"

void ScriptMessageWindow::MessageList::paint(juce::Graphics& output) {
    desktop::paintEditorRegion(output, getLocalBounds(), "Script message list background",
                               [this](juce::Graphics& g) { ListBox::paint(g); });
}

void ScriptMessageWindow::MessageLabel::paint(juce::Graphics& output) {
    desktop::paintEditorRegion(output, getLocalBounds(), "Script message pane label",
                               [this](juce::Graphics& g) { Label::paint(g); });
}

void ScriptMessageWindow::paint(juce::Graphics& output) {
    desktop::paintEditorRegion(output, getLocalBounds(), "Script message window background",
                               [this](juce::Graphics& g) { DocumentWindow::paint(g); });
}

ScriptMessageWindow::ScriptMessageWindow(juce::Component& owner)
    :DocumentWindow("Message Window",juce::Colour(0xffc0c0c0),closeButton,false) {
    setAssociatedComponent(&owner);
    setLookAndFeel(&owner.getLookAndFeel());
    setUsingNativeTitleBar(true);
    setResizable(true,false);
    setResizeLimits(350,160,1200,800);
    content_.addAndMakeVisible(label_);
    content_.addAndMakeVisible(clear_);
    content_.addAndMakeVisible(list_);
    list_.setTitle("Messages");
    list_.setRowHeight(22);
    clear_.onClick=[this]{clear();};
    setContentNonOwned(&content_,false);
    const auto area=owner.getScreenBounds();
    setBounds(area.getX()+220,area.getY()+210,670,275);
}
ScriptMessageWindow::~ScriptMessageWindow() {
    clearContentComponent();
    list_.setModel(nullptr);
    setLookAndFeel(nullptr);
}
void ScriptMessageWindow::resized() {
    DocumentWindow::resized();
    auto area=content_.getLocalBounds().reduced(8);
    auto header=area.removeFromTop(26);
    clear_.setBounds(header.removeFromRight(64).reduced(2));
    label_.setBounds(header);
    list_.setBounds(area);
}
void ScriptMessageWindow::show() {
    if(!isOnDesktop())desktop::addAppOwnedWindowToDesktop(*this, "Script Message Window");
    setVisible(true);
    toFront(true);
}
void ScriptMessageWindow::closeButtonPressed() {
    clear();
    setVisible(false);
    if(closed)closed();
}
void ScriptMessageWindow::append(juce::String message, bool selectMessage) {
    constexpr std::size_t limit=512;
    const auto selected=list_.getSelectedRow();
    const bool evict=messages_.size()==limit;
    if(evict)messages_.pop_front();
    messages_.push_back(std::move(message));
    list_.updateContent();
    if(selectMessage){
        list_.selectRow(getNumRows()-1);
    }else if(evict&&selected>=0){
        list_.deselectAllRows();
        if(selected>0)list_.selectRow(selected-1,true);
    }
    if(list_.getSelectedRow()<0)list_.scrollToEnsureRowIsOnscreen(getNumRows()-1);
    list_.repaint();
}
void ScriptMessageWindow::clear() {
    messages_.clear();
    list_.deselectAllRows();
    list_.updateContent();
}
int ScriptMessageWindow::getNumRows() {return static_cast<int>(messages_.size());}
juce::String ScriptMessageWindow::getNameForRow(int row) {
    return juce::isPositiveAndBelow(row,getNumRows())?messages_[static_cast<std::size_t>(row)]:juce::String{};
}
juce::String ScriptMessageWindow::getTooltipForRow(int row) {return getNameForRow(row);}
void ScriptMessageWindow::paintListBoxItem(int row,juce::Graphics& output,int w,int h,bool selected) {
    desktop::paintEditorRegion(output, {0, 0, w, h}, "Script message rows", [&](juce::Graphics& g) {
        g.fillAll(selected?juce::Colour(0xff000080):juce::Colour(0xfff4f4f4));
        g.setColour(selected?juce::Colours::white:juce::Colours::black);
        g.setFont(juce::FontOptions(12));
        g.drawText(getNameForRow(row),5,0,w-10,h,juce::Justification::centredLeft);
    });
}
