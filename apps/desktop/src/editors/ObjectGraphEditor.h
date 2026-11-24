#pragma once

#include "DocumentEditor.h"
#include <producer/formats/container.h>
#include <juce_gui_basics/juce_gui_basics.h>

class ObjectGraphEditor final : public juce::Component, public DocumentEditor, private juce::ListBoxModel {
public:
    enum class Location { standalone, segmentContainer, scriptContainer };
    using Documents=std::vector<std::shared_ptr<producer::project::Document>>;

    ObjectGraphEditor(std::shared_ptr<producer::project::Document>, Location);
    ~ObjectGraphEditor() override;
    void refreshDocument() override;
    std::string title() const override;
    bool isRootEditor() const noexcept override {return location==Location::standalone;}
    void resized() override;
    const Location location;
    std::function<Documents()> projectDocuments;
    std::function<void()> assignToPrimary,exportContainer;
    std::function<void(const std::string&)> playAlias;
    std::function<void(std::size_t)> locateObject;
    std::function<void(std::size_t)> containerFilesApplied;
    void addObject();
    static std::unique_ptr<juce::AlertWindow> openFilesDialog(
        juce::Component&,std::shared_ptr<producer::project::Document>,
        const producer::formats::Chunk&,Documents,
        std::function<void(const producer::formats::Chunk&,std::optional<std::size_t>)>,std::function<void(const std::string&)>);
    static std::unique_ptr<juce::TabbedComponent> modelessReferenceProperties(
        const producer::project::Document&,const producer::formats::directmusic::ContainedObject&,
        const juce::File& designFile,int tab,std::function<void(bool)>);
    void selectContainerObject(std::size_t,bool showProperties=false);
    void changeContentIdentifier();

private:
    using Chunk=producer::formats::Chunk;
    using Mutation=std::function<void(Chunk&)>;
    using DialogAction=std::function<void(ObjectGraphEditor&,const juce::AlertWindow&)>;
    bool valid_=false,updating_=false;
    std::optional<std::size_t> selected_;
    std::string nameText_;
    juce::StringArray rows_;
    juce::String alias_;
    juce::ListBox list_;
    juce::TextEditor name_;
    juce::Label notice_;
    juce::ToggleButton noLoads_{"No Loads"};
    juce::TextButton add_,properties_{"Properties..."},remove_{"Remove"};
    juce::TextButton embed_{"Embed Copy"},resolve_{"Resolve"},play_{"Play Alias"},assign_{"Assign to Primary"};
    juce::TextButton locate_{"Locate in Tree"},export_{"Export Runtime..."};
    std::unique_ptr<juce::AlertWindow> dialog_;

    const Chunk* content(const Chunk&) const;
    bool commit(const std::string&,const Mutation&);
    void show(const juce::String&,const juce::String&,const std::function<void(juce::AlertWindow&)>&,DialogAction);
    void properties();
    void resolve(bool embed);
    void sync();
    int getNumRows() override;
    juce::String getNameForRow(int row) override;
    void selectedRowsChanged(int row) override;
    void listBoxItemDoubleClicked(int row,const juce::MouseEvent&) override;
    void paintListBoxItem(int row,juce::Graphics&,int width,int height,bool selected) override;
};
