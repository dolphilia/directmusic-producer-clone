#include <producer/project/reference_path.h>

#include <stdbool.h>
#include <ctype.h>
#include <stdint.h>
#include <string.h>

ProducerReferencePathKind producer_reference_path_normalize(char *filename, size_t size)
{
    if (!size || memchr(filename, '\0', size)) return PRODUCER_REFERENCE_PATH_INVALID;
    for (size_t i = 0; i < size; ++i)
        if (filename[i] == '\\') filename[i] = '/';

    if (size >= 2 && ((isalpha((unsigned char)filename[0]) && filename[1] == ':') ||
        (filename[0] == '/' && filename[1] == '/')))
        return PRODUCER_REFERENCE_PATH_WINDOWS_ABSOLUTE;
    return filename[0] == '/' ? PRODUCER_REFERENCE_PATH_NATIVE_ABSOLUTE
                              : PRODUCER_REFERENCE_PATH_RELATIVE;
}

typedef struct PathComponent {
    const char *begin;
    size_t length;
} PathComponent;

static const char *first_component(const char *path)
{
    while (*path == '/') ++path;
    return *path ? path : NULL;
}

static PathComponent next_component(const char **cursor)
{
    const char *begin = *cursor;
    if (!begin) return (PathComponent){0};
    const char *end = begin;
    while (*end && *end != '/') ++end;
    if (*end == '/') {
        const char *next = end;
        while (*next == '/') ++next;
        *cursor = next; // Retain a final empty component for a trailing separator.
    } else {
        *cursor = NULL;
    }
    return (PathComponent){begin, (size_t)(end - begin)};
}

static size_t relative_size(size_t parents, PathComponent part, const char *cursor)
{
    if (parents > SIZE_MAX / 3) return 0;
    size_t size = parents ? parents * 3 - 1 : 0;
    for (; part.begin; part = next_component(&cursor)) {
        if (size) {
            if (size == SIZE_MAX) return 0;
            ++size;
        }
        if (part.length > SIZE_MAX - size) return 0;
        size += part.length;
    }
    return size < SIZE_MAX ? size + 1 : 0;
}

size_t producer_reference_path_relative(const char *target, const char *base,
    char *output, size_t capacity)
{
    if ((*target == '/') != (*base == '/')) return 0;

    const char *target_cursor = first_component(target);
    const char *base_cursor = first_component(base);
    PathComponent target_part = next_component(&target_cursor);
    PathComponent base_part = next_component(&base_cursor);
    while (target_part.begin && base_part.begin && target_part.length == base_part.length &&
           !memcmp(target_part.begin, base_part.begin, target_part.length)) {
        target_part = next_component(&target_cursor);
        base_part = next_component(&base_cursor);
    }

    size_t named = 0, dot_dot = 0;
    for (; base_part.begin; base_part = next_component(&base_cursor)) {
        if (base_part.length == 2 && !memcmp(base_part.begin, "..", 2)) ++dot_dot;
        else if (base_part.length && !(base_part.length == 1 && *base_part.begin == '.')) ++named;
    }
    if (dot_dot > named) return 0;
    const size_t parents = named - dot_dot;
    if (!parents && !target_part.length) {
        if (output && capacity >= 2) memcpy(output, ".", 2);
        return 2;
    }

    const size_t size = relative_size(parents, target_part, target_cursor);
    if (!size || !output || capacity < size) return size;
    char *cursor = output;
    for (size_t i = 0; i < parents; ++i) {
        if (cursor != output) *cursor++ = '\\';
        memcpy(cursor, "..", 2);
        cursor += 2;
    }
    for (; target_part.begin; target_part = next_component(&target_cursor)) {
        if (cursor != output) *cursor++ = '\\';
        memcpy(cursor, target_part.begin, target_part.length);
        cursor += target_part.length;
    }
    *cursor = '\0';
    return size;
}
