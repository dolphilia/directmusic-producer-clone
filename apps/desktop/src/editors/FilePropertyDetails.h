#pragma once

#include "../appearance/ProducerLook.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace producer::desktop {
class FilePropertyDetails final : public juce::Component {
public:
    FilePropertyDetails() {
        for(std::size_t i=0;i<captions.size();++i){
            captions[i].setText(TRANS(labels[i]),juce::dontSendNotification);
            captions[i].setFont(juce::FontOptions(12.0f));
            addAndMakeVisible(captions[i]);
        }
        path.setTitle(TRANS("File"));
        path.setReadOnly(true);
        path.setFont(juce::FontOptions(12.0f));
        path.setColour(juce::TextEditor::textColourId,juce::Colours::black);
        useReskiaTextEditor(path);
        addAndMakeVisible(path);
        for(auto& field:metadata){
            field.setFont(juce::FontOptions(12.0f));
            addAndMakeVisible(field);
        }
    }
    void update(const juce::String& filePath,const juce::File& file) {
        const bool exists=file.existsAsFile();
        const auto unknown=TRANS("<Unknown>");
        const auto date=[&](juce::Time time){return exists&&time.toMilliseconds()!=0?time.toString(true,true,true):unknown;};
        path.setText(filePath.isEmpty()?unknown:filePath,false);
        path.setTooltip(filePath);
        metadata[0].setText(date(file.getCreationTime()),juce::dontSendNotification);
        metadata[1].setText(date(file.getLastModificationTime()),juce::dontSendNotification);
        const auto bytes=file.getSize();
        auto size=exists?juce::File::descriptionOfSizeInBytes(bytes):unknown;
        if(exists&&bytes>=1024)size+=" ("+juce::String(bytes)+" bytes)";
        metadata[2].setText(size,juce::dontSendNotification);
    }
    void resized() override {
        auto body=getLocalBounds().reduced(6);
        auto row=body.removeFromTop(21);
        captions[0].setBounds(row.removeFromLeft(56));
        path.setBounds(row);
        body.removeFromTop(6);
        for(std::size_t i=0;i<metadata.size();++i){
            row=body.removeFromTop(19);
            captions[i+1].setBounds(row.removeFromLeft(56));
            metadata[i].setBounds(row);
        }
    }
private:
    static constexpr const char* labels[]{"File:","Created:","Modified:","Size:"};
    std::array<juce::Label,4> captions;
    std::array<juce::Label,3> metadata;
    juce::TextEditor path;
};
}
