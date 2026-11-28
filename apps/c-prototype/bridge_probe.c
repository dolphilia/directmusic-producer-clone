#include "bridge.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool nonnegative_integer(const char *text, int64_t *value)
{
    char *end;
    errno = 0;
    const intmax_t parsed = strtoimax(text, &end, 10);
    if (end == text || *end != '\0' || errno || parsed < 0 || parsed > INT64_MAX)
        return false;
    *value = (int64_t)parsed;
    return true;
}

static bool inspect(const ProducerPrototype *project)
{
    for (size_t offset = 0; offset < prototype_note_count(project); ++offset) {
        PrototypeNote note;
        if (!prototype_note(project, offset, &note)) {
            fprintf(stderr, "Cannot read note %zu\n", offset);
            return false;
        }
        printf("track=%" PRIu64 " index=%" PRIu64 " tick=%" PRId64 " duration=%" PRId64
               " channel=%" PRIu32 " pitch=%u velocity=%u\n",
               note.track, note.index, note.tick, note.length, note.channel,
               (unsigned)note.pitch, (unsigned)note.velocity);
    }
    return true;
}

static bool find_unique_note(const ProducerPrototype *project, int64_t tick, uint8_t pitch,
                             PrototypeNote *match)
{
    bool found = false;
    for (size_t offset = 0; offset < prototype_note_count(project); ++offset) {
        PrototypeNote note;
        if (!prototype_note(project, offset, &note))
            return false;
        if (note.tick != tick || note.pitch != pitch)
            continue;
        if (found)
            return false;
        *match = note;
        found = true;
    }
    return found;
}

static bool check_note(const ProducerPrototype *project, const PrototypeNote *original, int64_t tick)
{
    PrototypeNote actual;
    if (!find_unique_note(project, tick, original->pitch, &actual) ||
        actual.track != original->track || actual.channel != original->channel ||
        actual.length != original->length || actual.velocity != original->velocity) {
        fprintf(stderr, "Unexpected note at tick %" PRId64 "\n", tick);
        return false;
    }
    return true;
}

static bool move_and_save(ProducerPrototype *project, int64_t from, uint8_t pitch, int64_t to)
{
    PrototypeNote original;
    if (!find_unique_note(project, from, pitch, &original)) {
        fprintf(stderr, "Expected one note at tick %" PRId64 " with pitch %u\n", from, (unsigned)pitch);
        return false;
    }
    uint64_t new_index;
    if (!prototype_move_note(project, original.track, original.index, to, &new_index) ||
        !check_note(project, &original, to) ||
        !prototype_undo(project) || !check_note(project, &original, from) ||
        !prototype_redo(project) || !check_note(project, &original, to) ||
        !prototype_save(project))
        return false;

    printf("Move, undo, redo and save succeeded\n");
    return inspect(project);
}

int main(int argc, char **argv)
{
    const bool read_only = argc == 4 && strcmp(argv[1], "inspect") == 0;
    const bool move = argc == 7 && strcmp(argv[1], "move-and-save") == 0;
    int64_t from = 0, pitch = 0, to = 0;
    if ((!read_only && !move) || (move &&
        (!nonnegative_integer(argv[4], &from) || !nonnegative_integer(argv[5], &pitch) ||
         !nonnegative_integer(argv[6], &to) || pitch > 127 || from == to))) {
        fprintf(stderr, "Usage: %s inspect PROJECT SEGMENT\n"
                        "       %s move-and-save PROJECT_COPY SEGMENT FROM_TICK PITCH TO_TICK\n",
                argv[0], argv[0]);
        return EXIT_FAILURE;
    }

    ProducerPrototype *project = prototype_create();
    if (!project) {
        fprintf(stderr, "Cannot initialize the project bridge\n");
        return EXIT_FAILURE;
    }
    bool ok = prototype_open(project, argv[2], argv[3]);
    if (ok) {
        printf("Project: %s\n", prototype_project_name(project));
        ok = read_only ? inspect(project) : move_and_save(project, from, (uint8_t)pitch, to);
    }
    if (!ok)
        fprintf(stderr, "%s\n", prototype_error(project));
    prototype_destroy(project);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
