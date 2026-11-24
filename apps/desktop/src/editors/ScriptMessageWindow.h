#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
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
    int getNumRows() override;
    juce::String getNameForRow(int row) override;
    juce::String getTooltipForRow(int row) override;
    void paintListBoxItem(int row,juce::Graphics&,int width,int height,bool selected) override;

    std::deque<juce::String> messages_;
    juce::Component content_;
    juce::ListBox list_{"Messages",this};
    juce::Label label_{"Messages","Messages"};
    juce::TextButton clear_{"Clear"};
};
