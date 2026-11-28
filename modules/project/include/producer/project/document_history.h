#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProducerHistoryBytes {
    const uint8_t *data;
    size_t size;
} ProducerHistoryBytes;

typedef struct ProducerHistoryEntry {
    ProducerHistoryBytes bytes;
    const char *label;
    size_t label_size;
    size_t wave_clone_frames;
    bool affects_playback;
} ProducerHistoryEntry;

typedef struct ProducerHistoryStack {
    ProducerHistoryEntry *entries;
    size_t count;
    size_t capacity;
} ProducerHistoryStack;

/* A zero-initialized value owns an empty history. Use copy for a second
   owner and dispose to release the allocation. Entry views are borrowed. */
typedef struct ProducerDocumentHistory {
    ProducerHistoryStack undo;
    ProducerHistoryStack redo;
    bool reset_on_save;
} ProducerDocumentHistory;

bool producer_document_history_copy(ProducerDocumentHistory *destination,
    const ProducerDocumentHistory *source);
void producer_document_history_dispose(ProducerDocumentHistory *history);
void producer_document_history_clear(ProducerDocumentHistory *history);
void producer_document_history_saved(ProducerDocumentHistory *history);

const ProducerHistoryEntry *producer_document_history_at(const ProducerDocumentHistory *history,
    bool redo, size_t index);
const ProducerHistoryEntry *producer_document_history_top(const ProducerDocumentHistory *history, bool redo);
bool producer_document_history_replace(ProducerDocumentHistory *history, bool redo, size_t index,
    ProducerHistoryBytes bytes);

/* The document validates the edited revision before recording it. On
   allocation failure, the history and wave clone frame count are unchanged. */
bool producer_document_history_edit(ProducerDocumentHistory *history,
    ProducerHistoryBytes current, ProducerHistoryBytes edited, const char *label, size_t label_size,
    bool continues_revision, bool affects_playback, bool reset_on_save, size_t *wave_clone_frames);

/* Validate and copy the top revision before exchanging it for the current one. */
bool producer_document_history_exchange(ProducerDocumentHistory *history, bool redo,
    ProducerHistoryBytes current, size_t *wave_clone_frames);

bool producer_document_checkpoint_dirty(ProducerHistoryBytes current, ProducerHistoryBytes saved,
    const ProducerHistoryBytes *saved_as_copy);

#ifdef __cplusplus
}
#endif
