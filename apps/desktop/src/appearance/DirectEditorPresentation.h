#pragma once

#include "../editors/ProjectTreeDrag.h"
#include <string>

namespace desktop {

class DirectEditorPresentation {
public:
    virtual ~DirectEditorPresentation() = default;
    virtual void* directEditorView() const = 0;
    virtual void setDirectEditorView(void*) = 0;
    virtual sequence::Point preferredEditorSize() const { return {}; }
    virtual void resizeEditor(int, int) {}
    virtual std::string editorWindowTitle() const { return {}; }
    virtual bool focusDirectEditor() { return false; }
    virtual bool scrollDirectEditor(sequence::Point, float, float, bool) { return false; }
    virtual ProjectTreeDropHit projectTreeDropAt(sequence::Point, const juce::var&) { return {}; }

private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(DirectEditorPresentation)
};

}
