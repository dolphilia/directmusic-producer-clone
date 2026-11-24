#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/project/document.h>

struct ProjectTreeDrag final : juce::ReferenceCountedObject {
    ProjectTreeDrag(const std::shared_ptr<producer::project::Document>& source,bool fromFileRow)
        :document(source),fileRow(fromFileRow){}
    std::weak_ptr<producer::project::Document> document;
    bool fileRow;
};
