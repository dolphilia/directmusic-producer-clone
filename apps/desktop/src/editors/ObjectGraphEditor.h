#pragma once

#include "DocumentEditor.h"
#include <producer/formats/container.h>
#include "../appearance/AppKitContentSheet.h"
#include "../appearance/ContainerReferenceContent.h"
#include "../appearance/DirectEditorPresentation.h"
namespace desktop { class AppKitTextEntrySheet; class ClassicChoiceList; class ContainerFilesSession; class NativeFileProperties; }

class ProducerPropertyPages;

class ObjectGraphEditor final : public DocumentEditor, public desktop::DirectEditorPresentation
{
public:
    enum class Location { standalone, segmentContainer, scriptContainer };
    using Documents=std::vector<std::shared_ptr<producer::project::Document>>;

    ObjectGraphEditor(std::shared_ptr<producer::project::Document>, Location);
    ~ObjectGraphEditor() override;
    void refreshDocument() override;
    std::string title() const override;
    bool isRootEditor() const noexcept override {return location==Location::standalone;}
    static constexpr int preferredWidth = 720, preferredHeight = 380;
    desktop::sequence::Point preferredEditorSize() const override { return {preferredWidth, preferredHeight}; }
    void resizeEditor(int width, int height) override;
    std::string editorWindowTitle() const override { return title(); }
    const Location location;
    std::function<Documents()> projectDocuments;
    std::function<void()> assignToPrimary,exportContainer;
    std::function<void(const std::string&)> playAlias;
    std::function<void(std::size_t)> locateObject;
    std::function<void(std::size_t)> containerFilesApplied;
    void addObject(void* ownerView = nullptr);
    static std::shared_ptr<desktop::ContainerFilesSession> openFilesDialog(
        void* ownerView, std::shared_ptr<producer::project::Document>,
        const producer::formats::Chunk&, Documents,
        std::function<void(const producer::formats::Chunk&,std::optional<std::size_t>)>, std::function<void(const std::string&)>);
    void* directEditorView() const override { return directEditorView_; }
    void setDirectEditorView(void*) override;
    bool focusDirectEditor() override;
    void setDocumentActive(bool);
    bool hasNativeDesigner() const;
    static bool snapshotContainerFiles(const juce::File&);
    static bool snapshotContainerFileChoices(const juce::File&);
    bool snapshotReferenceForm(const juce::File&) const;
    bool snapshotContentIdentifier(const juce::File&) const;
    static std::unique_ptr<::desktop::NativeFileProperties> modelessReferenceProperties(
        const producer::project::Document&,const producer::formats::directmusic::ContainedObject&,
        const juce::File& designFile,int tab,std::function<void(bool)>);
    void selectContainerObject(std::size_t,bool showProperties=false);
    void changeContentIdentifier();

private:
    using Chunk=producer::formats::Chunk;
    using Mutation=std::function<void(Chunk&)>;
    bool valid_=false;
    std::optional<std::size_t> selected_;
    std::string nameText_;
    juce::StringArray rows_;
    juce::String alias_;
    class Controls;
    desktop::sequence::Rect objectListBounds_;
    std::string notice_;
    bool noLoads_ = false;
    int width_ = preferredWidth, height_ = preferredHeight;
    std::unique_ptr<Controls> chrome_;
    JUCE_DECLARE_WEAK_REFERENCEABLE(ObjectGraphEditor)
    std::unique_ptr<desktop::ClassicChoiceList> nativeObjects_;
    void* directEditorView_ = nullptr;
    void* nativeObjectsHost_ = nullptr;
    std::unique_ptr<desktop::AppKitTextEntrySheet> identifierSheet_;
    desktop::AppKitContentSheet<desktop::ContainerReferenceContent, desktop::ContainerReferenceContent::Value> referenceSheet_;
    std::shared_ptr<desktop::ContainerFilesSession> dialog_;

    const Chunk* content(const Chunk&) const;
    bool commit(const std::string&,const Mutation&);
    void rename(const juce::String&);
    void properties();
    void removeSelectedObject();
    bool canEditSelectedObject() const;
    void resolve(bool embed);
    void sync();
    void selectObjectRow(int row);
    void updateNativeObjectList();
    void syncNativeObjectRows();
};
