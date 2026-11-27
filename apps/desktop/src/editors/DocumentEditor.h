#pragma once
#include <producer/formats/project.h>
#include <producer/project/document.h>
#include <juce_core/juce_core.h>
#include <functional>
#include <memory>

enum class PatternEditorPage { roll, part, variations };

inline std::string documentDesignFileName(const producer::project::Document& document) {
    return document.path().empty()
        ? document.name()+producer::formats::directmusic::authoringExtension(document.kind())
        : document.path().filename().string();
}

// Common document ownership for internal windows. The JUCE Component remains
// in each concrete editor; music and project modules do not depend on it.
class DocumentEditor {
public:
    explicit DocumentEditor(std::shared_ptr<producer::project::Document> source):document(std::move(source)){}
    virtual ~DocumentEditor()=default;
    std::shared_ptr<producer::project::Document> document;
    std::function<void()> changed,selectionChanged;
    std::function<void(const std::string&)> failure;
    virtual void refreshDocument()=0;
    virtual std::string title() const {
        const auto kind = juce::String(producer::formats::directmusic::kindName(document->kind()));
        return (TRANS(kind) + ": " + document->name()).toStdString();
    }
    virtual bool isRootEditor() const noexcept{return true;}
};
