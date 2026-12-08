#pragma once

#include <producer/music/note_expression.h>
#include <functional>
#include <memory>

namespace desktop {
class SequenceNoteExpressionWindow {
public:
    struct Note {
        std::size_t index;
        producer::music::Note note;
        std::vector<producer::music::NoteExpressionPoint> points;
        bool changed=false;
    };
    using Complete=std::function<void(std::vector<Note>)>;
    SequenceNoteExpressionWindow(std::vector<Note>,std::size_t selected);
    ~SequenceNoteExpressionWindow();
    bool active() const;
    bool show(void* owner,Complete);

private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
