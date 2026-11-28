#include "bridge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char edited_subject[] = "日本語の演奏メモ";

#define REQUIRE(condition)                                                        \
    do {                                                                          \
        if (!(condition)) {                                                       \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);        \
            if (app) fprintf(stderr, "Project bridge: %s\n", prototype_error(app)); \
            exit(EXIT_FAILURE);                                                   \
        }                                                                         \
    } while (0)

static PrototypeDocumentInfo find_segment(ProducerPrototype* app, const char* name) {
    for (size_t offset = 0; offset < prototype_document_count(app); ++offset) {
        PrototypeDocumentInfo info;
        REQUIRE(prototype_document_info(app, offset, &info));
        if (info.segment && strcmp(info.name, name) == 0) return info;
    }
    fprintf(stderr, "Missing Segment: %s\n", name);
    exit(EXIT_FAILURE);
}

static void seed_segment(ProducerPrototype* app, const char* name, int64_t tick, uint8_t pitch) {
    uint64_t document;
    PrototypeSequencePart part;
    int64_t next_tick;
    uint64_t index;
    REQUIRE(prototype_new_segment(app, name, &document));
    REQUIRE(prototype_activate_document(app, document, true));
    REQUIRE(prototype_add_sequence_part(app, 1, 0, &part));
    REQUIRE(prototype_insert_sequence_note(app, part.track, part.channel, tick, pitch,
                                           PROTOTYPE_SNAP_GRID, &next_tick, &index));
}

static PrototypeNote expect_note(ProducerPrototype* app, int64_t tick, uint8_t pitch) {
    PrototypeNote note;
    REQUIRE(prototype_note_count(app) == 1);
    REQUIRE(prototype_note(app, 0, &note));
    REQUIRE(note.tick == tick && note.pitch == pitch);
    REQUIRE(note.length == 191 && note.channel == 0 && note.velocity == 100);
    return note;
}

static void seed_meter_change(ProducerPrototype* app) {
    PrototypeMeterEntry meters[4];
    size_t count;
    REQUIRE(prototype_meter_entries(app, meters, 4, &count) && count >= 1);
    PrototypeMeterEntry change = meters[0];
    change.time = 3072;
    change.measure = 2;
    change.beats = 6;
    change.denominator = 8;
    change.grids = 3;
    REQUIRE(prototype_insert_meter(app, change.track, change.time, &change.index));
    REQUIRE(prototype_edit_meter(app, &change));
}

static void expect_mixed_meter(ProducerPrototype* app, uint64_t document, uint64_t track) {
    const PrototypeGridLine expected[] = {
        {2880, 1, 0}, {3072, 2, 2}, {3200, 2, 0}, {3328, 2, 0}, {3456, 2, 1}, {3584, 2, 0}
    };
    PrototypeGridLine lines[12];
    size_t count;
    REQUIRE(prototype_grid_lines(app, document, track, 2800, 3600, 1,
                                 lines, sizeof(lines) / sizeof(lines[0]), &count));
    REQUIRE(count == sizeof(expected) / sizeof(expected[0]));
    for (size_t i = 0; i < count; ++i) {
        REQUIRE(lines[i].tick == expected[i].tick && lines[i].measure == expected[i].measure &&
                lines[i].level == expected[i].level);
        int64_t snapped;
        REQUIRE(prototype_snap_sequence(app, track, lines[i].tick + 1, PROTOTYPE_SNAP_GRID, &snapped));
        REQUIRE(snapped == lines[i].tick);
    }

    REQUIRE(prototype_grid_lines(app, document, track, 2800, 3600, 200,
                                 lines, sizeof(lines) / sizeof(lines[0]), &count));
    REQUIRE(count == 3 && lines[0].tick == 2880 && lines[1].tick == 3072 && lines[2].tick == 3456);
    REQUIRE(prototype_grid_lines(app, document, track, 2800, 3600, INT64_MAX,
                                 lines, sizeof(lines) / sizeof(lines[0]), &count));
    REQUIRE(count == 1 && lines[0].tick == 2880);

    int64_t snapped;
    REQUIRE(prototype_snap_sequence(app, track, 3455, PROTOTYPE_SNAP_BEAT, &snapped) && snapped == 3072);
    REQUIRE(prototype_snap_sequence(app, track, 5375, PROTOTYPE_SNAP_BAR, &snapped) && snapped == 3072);
    REQUIRE(prototype_snap_sequence(app, track, 5376, PROTOTYPE_SNAP_BAR, &snapped) && snapped == 5376);
    REQUIRE(prototype_snap_sequence(app, track, -128, PROTOTYPE_SNAP_EIGHTH_TRIPLET, &snapped) && snapped == 0);
    REQUIRE(!prototype_snap_sequence(app, track, INT64_MAX, PROTOTYPE_SNAP_SIXTEENTH, &snapped));
}

static void expect_subject(ProducerPrototype* app, uint64_t document, const char* expected) {
    const char* subject = prototype_document_subject(app, document);
    REQUIRE(subject != NULL && strcmp(subject, expected) == 0);
}

static void edit_project(ProducerPrototype* app, const char* blocked_path) {
    const uint64_t alpha = find_segment(app, "Alpha").id;
    const uint64_t beta = find_segment(app, "Beta").id;
    REQUIRE(prototype_activate_document(app, alpha, true));
    const PrototypeNote original = expect_note(app, 192, 60);
    uint64_t new_index;
    REQUIRE(prototype_move_note(app, original.track, original.index, 384, &new_index));
    expect_note(app, 384, 60);

    REQUIRE(prototype_activate_document(app, beta, true));
    REQUIRE(prototype_set_document_field(app, beta, true, edited_subject));
    REQUIRE(prototype_document_undo(app, alpha, false));
    REQUIRE(prototype_active_document(app) == beta);
    expect_subject(app, beta, edited_subject);
    expect_note(app, 768, 67);

    REQUIRE(prototype_activate_document(app, alpha, true));
    expect_note(app, 192, 60);
    REQUIRE(prototype_document_undo(app, alpha, true));
    expect_note(app, 384, 60);

    /* A rejected save to the sibling path must leave both documents editable. */
    const char* alpha_path = find_segment(app, "Alpha").path;
    char* destination = malloc(strlen(alpha_path) + 1);
    REQUIRE(destination != NULL);
    strcpy(destination, alpha_path);
    const bool saved_to_sibling = prototype_save_document(app, beta, destination);
    free(destination);
    REQUIRE(!saved_to_sibling);
    REQUIRE(!prototype_save_document(app, beta, blocked_path));
    REQUIRE(find_segment(app, "Beta").dirty);
    expect_subject(app, beta, edited_subject);
    REQUIRE(prototype_save_document(app, beta, NULL));
    REQUIRE(!find_segment(app, "Beta").dirty);
    REQUIRE(find_segment(app, "Alpha").dirty);
    REQUIRE(prototype_save_document(app, alpha, NULL));
}

static void verify_project(ProducerPrototype* app) {
    REQUIRE(prototype_document_count(app) == 2);
    const PrototypeDocumentInfo alpha = find_segment(app, "Alpha");
    REQUIRE(!alpha.dirty);
    REQUIRE(prototype_activate_document(app, alpha.id, true));
    expect_subject(app, alpha.id, "");
    expect_note(app, 384, 60);

    const PrototypeDocumentInfo beta = find_segment(app, "Beta");
    REQUIRE(!beta.dirty);
    REQUIRE(prototype_activate_document(app, beta.id, true));
    expect_subject(app, beta.id, edited_subject);
    const PrototypeNote note = expect_note(app, 768, 67);
    expect_mixed_meter(app, beta.id, note.track);
}

static void recover_reference(ProducerPrototype* app, const char* hidden, const char* destination) {
    REQUIRE(prototype_document_count(app) == 2);
    const uint64_t alpha = find_segment(app, "Alpha").id;
    REQUIRE(prototype_activate_document(app, alpha, true));
    expect_note(app, 384, 60);

    PrototypeProjectIssue issue;
    size_t count;
    REQUIRE(prototype_project_issues(app, &issue, 1, &count));
    REQUIRE(count == 1 && strcmp(issue.path, "Beta.sgp") == 0 && issue.issue[0] != '\0');
    const uint64_t reference = issue.reference;
    uint64_t beta;
    REQUIRE(!prototype_project_retry(app, reference, &beta));
    PrototypeDocumentInfo unavailable;
    REQUIRE(prototype_document_info(app, 1, &unavailable));
    REQUIRE(unavailable.id == 0 && !unavailable.segment);
    REQUIRE(!prototype_project_dirty(app));

    REQUIRE(rename(hidden, destination) == 0);
    REQUIRE(prototype_project_retry(app, reference, &beta));
    REQUIRE(prototype_project_issues(app, NULL, 0, &count));
    REQUIRE(count == 0 && prototype_active_document(app) == alpha);
    REQUIRE(find_segment(app, "Beta").id == beta);
    REQUIRE(!prototype_project_dirty(app));
    verify_project(app);
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s seed|edit|verify|recover PROJECT [PATH ...]\n", argv[0]);
        return EXIT_FAILURE;
    }
    ProducerPrototype* app = prototype_create();
    REQUIRE(app != NULL);
    if (strcmp(argv[1], "seed") == 0) {
        REQUIRE(argc == 3);
        REQUIRE(prototype_new_project(app, "Roundtrip"));
        seed_segment(app, "Alpha", 192, 60);
        seed_segment(app, "Beta", 768, 67);
        seed_meter_change(app);
        REQUIRE(prototype_save_project(app, argv[2]));
    } else {
        REQUIRE(prototype_open_project(app, argv[2]));
        if (strcmp(argv[1], "edit") == 0) {
            REQUIRE(argc == 4);
            edit_project(app, argv[3]);
        } else if (strcmp(argv[1], "recover") == 0) {
            REQUIRE(argc == 5);
            recover_reference(app, argv[3], argv[4]);
        } else {
            REQUIRE(argc == 3 && strcmp(argv[1], "verify") == 0);
            verify_project(app);
        }
    }
    prototype_destroy(app);
    return EXIT_SUCCESS;
}
