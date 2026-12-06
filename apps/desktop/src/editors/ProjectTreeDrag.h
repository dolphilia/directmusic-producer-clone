#pragma once

#include <juce_core/juce_core.h>
#include <producer/project/document.h>

#include "../sequence/SequenceRaster.h"

struct ProjectTreeDrag final : juce::ReferenceCountedObject {
    ProjectTreeDrag(const std::shared_ptr<producer::project::Document>& source,bool fromFileRow)
        :document(source),fileRow(fromFileRow){}
    std::weak_ptr<producer::project::Document> document;
    bool fileRow;
};

namespace desktop {

class ProjectTreeDropTarget {
public:
    struct SourceDetails {
        juce::var description;
        sequence::Point localPosition;
    };

    virtual ~ProjectTreeDropTarget() = default;
    virtual bool isInterestedInDragSource(const SourceDetails&) = 0;
    virtual void itemDragEnter(const SourceDetails&) {}
    virtual void itemDragMove(const SourceDetails&) = 0;
    virtual void itemDragExit(const SourceDetails&) = 0;
    virtual void itemDropped(const SourceDetails&) = 0;

private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(ProjectTreeDropTarget)
};

struct ProjectTreeDropHit {
    juce::WeakReference<ProjectTreeDropTarget> target;
    sequence::Point local{};
};

}
