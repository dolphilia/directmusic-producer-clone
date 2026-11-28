#pragma once

#include <stdbool.h>
#include <stddef.h>

typedef struct { size_t start, length; } PrototypeTextRange;
typedef struct PrototypeTextSnapshot PrototypeTextSnapshot;

typedef struct {
    char *text;
    PrototypeTextRange selection;
    PrototypeTextRange marked;
    char *before_composition;
    PrototypeTextRange before_selection;
    PrototypeTextSnapshot *undo;
    PrototypeTextSnapshot *redo;
} PrototypeFieldEdit;

bool prototype_field_begin(PrototypeFieldEdit *field, const char *text);
void prototype_field_end(PrototypeFieldEdit *field);
void prototype_field_unmark(PrototypeFieldEdit *field);
bool prototype_field_cancel_composition(PrototypeFieldEdit *field);
bool prototype_field_insert(PrototypeFieldEdit *field, const char *text, const PrototypeTextRange *replacement);
bool prototype_field_mark(PrototypeFieldEdit *field, const char *text, const PrototypeTextRange *replacement,
                          PrototypeTextRange selection_in_marked_text);
bool prototype_field_select(PrototypeFieldEdit *field, PrototypeTextRange selection);
bool prototype_field_history(PrototypeFieldEdit *field, bool redo);
