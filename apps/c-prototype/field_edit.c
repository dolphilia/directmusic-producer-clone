#include "field_edit.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct PrototypeTextSnapshot {
    char *text;
    PrototypeTextRange selection;
    PrototypeTextSnapshot *next;
};

static void clear_history(PrototypeTextSnapshot **head)
{
    while (*head) {
        PrototypeTextSnapshot *snapshot = *head;
        *head = snapshot->next;
        free(snapshot->text);
        free(snapshot);
    }
}

static void record_edit(PrototypeFieldEdit *field, char *previous, PrototypeTextRange selection)
{
    if (!strcmp(previous, field->text)) {
        free(previous);
        return;
    }
    clear_history(&field->redo);
    PrototypeTextSnapshot *snapshot = malloc(sizeof(*snapshot));
    if (!snapshot) {
        free(previous);
        return;
    }
    *snapshot = (PrototypeTextSnapshot){previous, selection, field->undo};
    field->undo = snapshot;
}

static char *copy_text(const char *text)
{
    const size_t bytes = strlen(text) + 1;
    char *copy = malloc(bytes);
    if (copy)
        memcpy(copy, text, bytes);
    return copy;
}

static bool text_range_valid(const char *text, PrototypeTextRange range)
{
    const size_t size = strlen(text);
    if (range.start > size || range.length > size - range.start)
        return false;
    /* Reject offsets in a UTF-8 continuation byte. The platform validates input encoding. */
    return ((unsigned char)text[range.start] & 0xc0) != 0x80 &&
           ((unsigned char)text[range.start + range.length] & 0xc0) != 0x80;
}

bool prototype_field_begin(PrototypeFieldEdit *field, const char *text)
{
    char *copy = copy_text(text);
    if (!copy)
        return false;
    prototype_field_end(field);
    field->text = copy;
    field->selection = (PrototypeTextRange){strlen(copy), 0};
    return true;
}

void prototype_field_end(PrototypeFieldEdit *field)
{
    free(field->text);
    free(field->before_composition);
    clear_history(&field->undo);
    clear_history(&field->redo);
    *field = (PrototypeFieldEdit){0};
}

void prototype_field_unmark(PrototypeFieldEdit *field)
{
    if (field->before_composition)
        record_edit(field, field->before_composition, field->before_selection);
    field->before_composition = NULL;
    field->marked = (PrototypeTextRange){0};
}

bool prototype_field_cancel_composition(PrototypeFieldEdit *field)
{
    if (!field->before_composition)
        return false;
    free(field->text);
    field->text = field->before_composition;
    field->selection = field->before_selection;
    field->before_composition = NULL;
    field->marked = (PrototypeTextRange){0};
    return true;
}

static PrototypeTextRange replacement_range(const PrototypeFieldEdit *field, const PrototypeTextRange *range)
{
    if (range)
        return *range;
    return field->before_composition ? field->marked : field->selection;
}

static char *replace_text(const char *base, PrototypeTextRange range, const char *text, size_t inserted)
{
    if (!base || !text_range_valid(base, range))
        return NULL;
    const size_t kept = strlen(base) - range.length;
    if (inserted >= SIZE_MAX - kept)
        return NULL;
    char *updated = malloc(kept + inserted + 1);
    if (!updated)
        return NULL;
    memcpy(updated, base, range.start);
    memcpy(updated + range.start, text, inserted);
    memcpy(updated + range.start + inserted, base + range.start + range.length, kept - range.start + 1);
    return updated;
}

bool prototype_field_insert(PrototypeFieldEdit *field, const char *text, const PrototypeTextRange *replacement)
{
    const PrototypeTextRange range = replacement_range(field, replacement);
    const size_t inserted = strlen(text);
    char *updated = replace_text(field->text, range, text, inserted);
    if (!updated)
        return false;
    char *previous = field->text;
    field->text = updated;
    if (field->before_composition) {
        free(previous);
        prototype_field_unmark(field);
    } else {
        record_edit(field, previous, field->selection);
    }
    field->selection = (PrototypeTextRange){range.start + inserted, 0};
    return true;
}

bool prototype_field_mark(PrototypeFieldEdit *field, const char *text, const PrototypeTextRange *replacement,
                          PrototypeTextRange selection_in_marked_text)
{
    if (!field->text || !text_range_valid(text, selection_in_marked_text))
        return false;
    if (!*text && field->before_composition)
        return prototype_field_cancel_composition(field);
    const PrototypeTextRange range = replacement_range(field, replacement);
    const bool first = field->before_composition == NULL;
    const size_t inserted = strlen(text);
    char *updated = replace_text(field->text, range, text, inserted);
    if (!updated)
        return false;
    if (first) {
        field->before_composition = field->text;
        field->before_selection = field->selection;
    } else {
        free(field->text);
    }
    field->text = updated;
    field->marked = (PrototypeTextRange){range.start, inserted};
    field->selection = (PrototypeTextRange){range.start + selection_in_marked_text.start, selection_in_marked_text.length};
    return true;
}

bool prototype_field_select(PrototypeFieldEdit *field, PrototypeTextRange selection)
{
    if (!field->text || !text_range_valid(field->text, selection))
        return false;
    field->selection = selection;
    return true;
}

bool prototype_field_history(PrototypeFieldEdit *field, bool redo)
{
    if (field->before_composition)
        return false;
    PrototypeTextSnapshot **from = redo ? &field->redo : &field->undo;
    PrototypeTextSnapshot **to = redo ? &field->undo : &field->redo;
    PrototypeTextSnapshot *snapshot = *from;
    if (!snapshot)
        return false;
    *from = snapshot->next;
    char *text = snapshot->text;
    const PrototypeTextRange selection = snapshot->selection;
    *snapshot = (PrototypeTextSnapshot){field->text, field->selection, *to};
    *to = snapshot;
    field->text = text;
    field->selection = selection;
    return true;
}
