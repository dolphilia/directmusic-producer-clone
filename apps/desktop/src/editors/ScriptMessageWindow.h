#pragma once

#include "../appearance/ProducerLook.h"
#include <deque>

class ScriptMessageWindow final : public juce::DocumentWindow, private juce::ListBoxModel {
public:
    explicit ScriptMessageWindow(juce::Component& owner);
    ~ScriptMessageWindow() override;
    void show();
    void append(juce::String message, bool selectMessage = false);
    void clear();
    void closeButtonPressed() override;
    void resized() override;
    std::function<void()> closed;

private:
    class MessageList final : public juce::ListBox {
    public:
        using ListBox::ListBox;
    private:
        void paint(juce::Graphics&) override;
    };
    class MessageLabel final : public juce::Label {
    public:
        using Label::Label;
    private:
        void paint(juce::Graphics&) override;
    };
    void paint(juce::Graphics&) override;
    int getNumRows() override;
    juce::String getNameForRow(int row) override;
    juce::String getTooltipForRow(int row) override;
    void paintListBoxItem(int row,juce::Graphics&,int width,int height,bool selected) override;

    std::deque<juce::String> messages_;
    juce::Component content_;
    MessageList list_{"Messages",this};
    MessageLabel label_{"Messages","Messages"};
    ProducerDialogButton clear_{"Clear"};
};
