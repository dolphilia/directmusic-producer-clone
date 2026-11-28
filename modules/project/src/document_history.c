#include <producer/project/document_history.h>

#include <stdlib.h>
#include <string.h>

static ProducerHistoryStack *stack_for(ProducerDocumentHistory *history, bool redo)
{
    return redo ? &history->redo : &history->undo;
}

static const ProducerHistoryStack *read_stack(const ProducerDocumentHistory *history, bool redo)
{
    return redo ? &history->redo : &history->undo;
}

static bool bytes_equal(ProducerHistoryBytes lhs, ProducerHistoryBytes rhs)
{
    return lhs.size == rhs.size && (!lhs.size || !memcmp(lhs.data, rhs.data, lhs.size));
}

static void release_entry(ProducerHistoryEntry entry)
{
    free((void *)entry.bytes.data);
    free((void *)entry.label);
}

static void clear_stack(ProducerHistoryStack *stack)
{
    for (size_t i = 0; i < stack->count; ++i) release_entry(stack->entries[i]);
    stack->count = 0;
}

void producer_document_history_clear(ProducerDocumentHistory *history)
{
    clear_stack(&history->undo);
    clear_stack(&history->redo);
    history->reset_on_save = false;
}

void producer_document_history_dispose(ProducerDocumentHistory *history)
{
    producer_document_history_clear(history);
    free(history->undo.entries);
    free(history->redo.entries);
    *history = (ProducerDocumentHistory){0};
}

void producer_document_history_saved(ProducerDocumentHistory *history)
{
    if (history->reset_on_save) producer_document_history_clear(history);
}

static bool reserve(ProducerHistoryStack *stack, size_t capacity)
{
    if (capacity <= stack->capacity) return true;
    if (capacity > SIZE_MAX / sizeof(*stack->entries)) return false;
    ProducerHistoryEntry *entries = realloc(stack->entries, capacity * sizeof(*entries));
    if (!entries) return false;
    stack->entries = entries;
    stack->capacity = capacity;
    return true;
}

static bool copy_bytes(ProducerHistoryBytes source, ProducerHistoryBytes *destination)
{
    uint8_t *data = NULL;
    if (source.size) {
        data = malloc(source.size);
        if (!data) return false;
        memcpy(data, source.data, source.size);
    }
    *destination = (ProducerHistoryBytes){data, source.size};
    return true;
}

static bool push(ProducerHistoryStack *stack, ProducerHistoryEntry entry)
{
    if (entry.label_size == SIZE_MAX) return false;
    char *label = malloc(entry.label_size + 1);
    if (!label) return false;
    if (entry.label_size) memcpy(label, entry.label, entry.label_size);
    label[entry.label_size] = '\0';
    if (!copy_bytes(entry.bytes, &entry.bytes)) {
        free(label);
        return false;
    }
    entry.label = label;
    if (stack->count == stack->capacity) {
        const size_t capacity = stack->capacity ? stack->capacity : 4;
        if (capacity > SIZE_MAX / 2 || !reserve(stack, capacity * 2)) {
            release_entry(entry);
            return false;
        }
    }
    stack->entries[stack->count++] = entry;
    return true;
}

static bool copy_stack(ProducerHistoryStack *destination, const ProducerHistoryStack *source)
{
    if (!reserve(destination, source->count)) return false;
    for (size_t i = 0; i < source->count; ++i)
        if (!push(destination, source->entries[i])) return false;
    return true;
}

bool producer_document_history_copy(ProducerDocumentHistory *destination,
    const ProducerDocumentHistory *source)
{
    ProducerDocumentHistory copy = {0};
    if (!copy_stack(&copy.undo, &source->undo) || !copy_stack(&copy.redo, &source->redo)) {
        producer_document_history_dispose(&copy);
        return false;
    }
    copy.reset_on_save = source->reset_on_save;
    producer_document_history_dispose(destination);
    *destination = copy;
    return true;
}

const ProducerHistoryEntry *producer_document_history_at(const ProducerDocumentHistory *history,
    bool redo, size_t index)
{
    const ProducerHistoryStack *stack = read_stack(history, redo);
    return index < stack->count ? &stack->entries[index] : NULL;
}

const ProducerHistoryEntry *producer_document_history_top(const ProducerDocumentHistory *history, bool redo)
{
    const ProducerHistoryStack *stack = read_stack(history, redo);
    return stack->count ? &stack->entries[stack->count - 1] : NULL;
}

bool producer_document_history_replace(ProducerDocumentHistory *history, bool redo, size_t index,
    ProducerHistoryBytes bytes)
{
    ProducerHistoryStack *stack = stack_for(history, redo);
    if (index >= stack->count) return false;
    ProducerHistoryBytes replacement;
    if (!copy_bytes(bytes, &replacement)) return false;
    free((void *)stack->entries[index].bytes.data);
    stack->entries[index].bytes = replacement;
    return true;
}

static void trim_undo(ProducerHistoryStack *undo)
{
    const size_t byte_limit = 128 * 1024 * 1024;
    size_t first = undo->count - 1;
    size_t retained = undo->entries[first].bytes.size;

    // Always retain the newest revision. Drop old entries in one compaction.
    while (first && undo->count - first < 100 && retained <= byte_limit) {
        const size_t size = undo->entries[first - 1].bytes.size;
        if (size > byte_limit - retained) break;
        retained += size;
        --first;
    }
    if (!first) return;
    for (size_t i = 0; i < first; ++i) release_entry(undo->entries[i]);
    undo->count -= first;
    memmove(undo->entries, undo->entries + first, undo->count * sizeof(*undo->entries));
}

bool producer_document_history_edit(ProducerDocumentHistory *history,
    ProducerHistoryBytes current, ProducerHistoryBytes edited, const char *label, size_t label_size,
    bool continues_revision, bool affects_playback, bool reset_on_save, size_t *wave_clone_frames)
{
    const ProducerHistoryEntry *previous = producer_document_history_top(history, false);
    const bool continues = continues_revision && !history->redo.count && previous &&
        previous->label_size == label_size && (!label_size || !memcmp(previous->label, label, label_size)) &&
        previous->affects_playback == affects_playback;
    if (!continues) {
        const ProducerHistoryEntry entry = {current, label, label_size, *wave_clone_frames, affects_playback};
        if (!push(&history->undo, entry)) return false;
        clear_stack(&history->redo);
        trim_undo(&history->undo);
    }

    history->reset_on_save |= reset_on_save;
    *wave_clone_frames = 0;
    if (continues && bytes_equal(edited, previous->bytes)) {
        *wave_clone_frames = previous->wave_clone_frames;
        release_entry(*previous);
        --history->undo.count;
    }
    return true;
}

bool producer_document_history_exchange(ProducerDocumentHistory *history, bool redo,
    ProducerHistoryBytes current, size_t *wave_clone_frames)
{
    ProducerHistoryStack *source = stack_for(history, redo);
    ProducerHistoryStack *destination = stack_for(history, !redo);
    if (!source->count) return false;
    const ProducerHistoryEntry previous = source->entries[source->count - 1];
    ProducerHistoryEntry next = previous;
    next.bytes = current;
    next.wave_clone_frames = *wave_clone_frames;
    if (!push(destination, next)) return false;
    *wave_clone_frames = previous.wave_clone_frames;
    release_entry(previous);
    --source->count;
    if (redo) trim_undo(&history->undo);
    return true;
}

bool producer_document_checkpoint_dirty(ProducerHistoryBytes current, ProducerHistoryBytes saved,
    const ProducerHistoryBytes *saved_as_copy)
{
    return !bytes_equal(current, saved) && (!saved_as_copy || !bytes_equal(current, *saved_as_copy));
}
