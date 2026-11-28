#include "script_view.h"

#include "capi/sk_canvas.h"
#include "capi/sk_paragraph_builder.h"
#include "capi/sk_rect.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct PrototypeScriptLine {
    size_t start, length;
    PrototypeTextLine *layout;
};

static const float line_height = 19, gutter_width = 42, header_height = 27, padding = 5;

void prototype_script_view_dispose(PrototypeScriptView *view)
{
    for (size_t i = view->visible_first; i < view->visible_limit; ++i)
        prototype_text_line_destroy(view->lines[i].layout);
    free(view->lines);
    free(view->source);
    *view = (PrototypeScriptView){0};
}

bool prototype_script_view_text(PrototypeScriptView *view, PrototypePainter *painter, const char *source)
{
    if (view->source && !strcmp(view->source, source))
        return true;
    const size_t length = strlen(source);
    size_t count = 1;
    for (size_t i = 0; i < length; ++i) {
        if (source[i] == '\n' || (source[i] == '\r' && source[i + 1] != '\n'))
            ++count;
    }

    PrototypeScriptView next = {
        .source = malloc(length + 1), .lines = calloc(count, sizeof(*next.lines)),
        .painter = painter, .scroll_x = view->scroll_x, .scroll_y = view->scroll_y, .body = view->body
    };
    if (!next.source || !next.lines) {
        prototype_script_view_dispose(&next);
        return false;
    }
    memcpy(next.source, source, length + 1);
    size_t start = 0;
    for (size_t i = 0; i <= length; ++i) {
        if (source[i] && source[i] != '\n' && source[i] != '\r')
            continue;
        next.lines[next.count++] = (PrototypeScriptLine){.start = start, .length = i - start};
        if (source[i] == '\r' && source[i + 1] == '\n')
            ++i;
        start = i + 1;
    }
    prototype_script_view_dispose(view);
    *view = next;
    view->scroll_y = fminf(view->scroll_y, fmaxf(0, (float)view->count * line_height - view->body.height));
    return true;
}

void prototype_script_view_layout(PrototypeScriptView *view, PrototypeRect bounds)
{
    view->body = (PrototypeRect){bounds.x + gutter_width, bounds.y + header_height,
        fmaxf(1, bounds.width - gutter_width), fmaxf(1, bounds.height - header_height)};
    const float max_y = fmaxf(0, (float)view->count * line_height - view->body.height);
    view->scroll_y = fminf(view->scroll_y, max_y);
}

static PrototypeTextLine *shape_line(PrototypeScriptView *view, const PrototypeScriptLine *line)
{
    PrototypeTextLine *layout = line->layout;
    if (!layout && line->length)
        layout = prototype_painter_source_line(view->painter, view->source + line->start, line->length);
    view->width = fmaxf(view->width, prototype_text_line_width(layout));
    return layout;
}

void prototype_script_view_scroll(PrototypeScriptView *view, float dx, float dy)
{
    const float max_x = fmaxf(0, view->width + 2 * padding - view->body.width);
    const float max_y = fmaxf(0, (float)view->count * line_height - view->body.height);
    view->scroll_x = fmaxf(0, fminf(max_x, view->scroll_x + dx));
    view->scroll_y = fmaxf(0, fminf(max_y, view->scroll_y + dy));
}

/* SkParagraph reports UTF-16 positions. The project and editor keep UTF-8 offsets. */
static size_t utf8_bytes(unsigned char lead)
{
    if (lead < 0x80)
        return 1;
    if (lead < 0xe0)
        return 2;
    return lead < 0xf0 ? 3 : 4;
}

static size_t utf16_offset(const char *text, size_t bytes)
{
    size_t index = 0;
    for (size_t i = 0; i < bytes;) {
        const size_t width = utf8_bytes((unsigned char)text[i]);
        i += width;
        index += width == 4 ? 2 : 1;
    }
    return index;
}

static size_t byte_offset(const char *text, size_t bytes, size_t utf16)
{
    size_t index = 0;
    while (index < bytes && utf16 > 0) {
        const size_t width = utf8_bytes((unsigned char)text[index]);
        const size_t units = width == 4 ? 2 : 1;
        if (units > utf16)
            break;
        utf16 -= units;
        index += width;
    }
    return index;
}

static size_t line_at_offset(const PrototypeScriptView *view, size_t offset)
{
    size_t first = 0;
    size_t last = view->count;
    while (last - first > 1) {
        const size_t mid = first + (last - first) / 2;
        if (offset < view->lines[mid].start)
            last = mid;
        else
            first = mid;
    }
    return first;
}

static float line_caret(const PrototypeScriptView *view, const PrototypeScriptLine *line, size_t offset)
{
    const size_t index = offset - line->start;
    if (index >= line->length)
        return prototype_text_line_width(line->layout);
    const char *text = view->source + line->start;
    const size_t utf16 = utf16_offset(text, index);
    const size_t next = (unsigned char)text[index] >= 0xf0 ? 2 : 1;
    return prototype_text_line_caret(line->layout, utf16, utf16 + next);
}

PrototypeRect prototype_script_view_caret(PrototypeScriptView *view, size_t offset)
{
    if (!view->count)
        return (PrototypeRect){padding, 0, 1, line_height};
    const size_t index = line_at_offset(view, offset);
    const PrototypeScriptLine *stored = &view->lines[index];
    PrototypeScriptLine line = *stored;
    line.layout = shape_line(view, stored);
    const float x = padding + line_caret(view, &line, offset) - view->scroll_x;
    if (!stored->layout)
        prototype_text_line_destroy(line.layout);
    return (PrototypeRect){x, (float)index * line_height - view->scroll_y, 1, line_height};
}

void prototype_script_view_reveal(PrototypeScriptView *view, size_t offset)
{
    const PrototypeRect caret = prototype_script_view_caret(view, offset);
    const float dx = caret.x < padding ? caret.x - padding :
        fmaxf(0, caret.x + padding - view->body.width);
    const float dy = caret.y < 0 ? caret.y :
        fmaxf(0, caret.y + line_height - view->body.height);
    prototype_script_view_scroll(view, dx, dy);
}

size_t prototype_script_view_hit(PrototypeScriptView *view, float x, float y)
{
    if (!view->count)
        return 0;
    const size_t index = (size_t)fmaxf(0, fminf((float)(view->count - 1), floorf((y + view->scroll_y) / line_height)));
    const PrototypeScriptLine *line = &view->lines[index];
    PrototypeTextLine *layout = shape_line(view, line);
    const size_t position = prototype_text_line_hit(layout, x + view->scroll_x - padding);
    if (!line->layout)
        prototype_text_line_destroy(layout);
    return line->start + byte_offset(view->source + line->start, line->length, position);
}

PrototypeTextRange prototype_script_view_word(PrototypeScriptView *view, size_t index)
{
    if (!view->count)
        return (PrototypeTextRange){0};
    const PrototypeScriptLine *line = &view->lines[line_at_offset(view, index)];
    if (index - line->start >= line->length)
        return (PrototypeTextRange){index, 0};
    const char *text = view->source + line->start;
    const size_t utf16 = utf16_offset(text, index - line->start);
    reskia_paragraph_range_t word;
    PrototypeTextLine *layout = shape_line(view, line);
    const bool found = layout && SkParagraph_Paragraph_getWordBoundary(layout, (uint32_t)utf16, &word);
    if (!line->layout)
        prototype_text_line_destroy(layout);
    if (!found)
        return (PrototypeTextRange){index, 0};
    const size_t start = byte_offset(text, line->length, word.start);
    const size_t end = byte_offset(text, line->length, word.end);
    return (PrototypeTextRange){line->start + start, end - start};
}

static void draw_range(const PrototypeScriptView *view, const PrototypeScriptLine *line,
                       PrototypePainter *painter, reskia_canvas_t *canvas, float y,
                       PrototypeTextRange range, bool marked)
{
    const size_t end = range.start + range.length;
    const size_t line_end = line->start + line->length;
    if (!range.length || end <= line->start || range.start > line_end)
        return;
    const float x = view->body.x + padding - view->scroll_x;
    const float left = x + line_caret(view, line, range.start < line->start ? line->start : range.start);
    const float right = x + line_caret(view, line, end > line_end ? line_end : end) +
        (end > line_end ? padding : 0);
    if (marked)
        prototype_painter_line(painter, canvas, left, y + line_height - 2, right, y + line_height - 2, 0xff2c4e74);
    else
        prototype_painter_rect(painter, canvas, (PrototypeRect){fminf(left, right), y + 1, fabsf(right - left), line_height - 2}, 0xffc7dfed);
}

void prototype_script_view_draw(PrototypeScriptView *view, PrototypePainter *painter,
                                reskia_canvas_t *canvas, PrototypeRect bounds, const PrototypeFieldEdit *field)
{
    prototype_painter_rect(painter, canvas, bounds, 0xfffafaf8);
    prototype_painter_rect(painter, canvas, (PrototypeRect){bounds.x, bounds.y, bounds.width, header_height}, 0xffddded9);
    prototype_painter_label(painter, canvas,
        (PrototypeRect){bounds.x + 8, bounds.y + 5, bounds.width - 16, 20}, "Script Source", 0xff16171a);

    const PrototypeRect body = view->body;
    prototype_painter_rect(painter, canvas, (PrototypeRect){bounds.x, body.y, gutter_width, body.height}, 0xffe7e8e3);
    const size_t first = (size_t)(view->scroll_y / line_height);
    const size_t count = (size_t)ceilf(body.height / line_height) + 1;
    const size_t limit = first + count < view->count ? first + count : view->count;
    for (size_t i = view->visible_first; i < view->visible_limit; ++i) {
        if (i < first || i >= limit) {
            prototype_text_line_destroy(view->lines[i].layout);
            view->lines[i].layout = NULL;
        }
    }
    view->visible_first = first;
    view->visible_limit = limit;
    for (size_t i = first; i < limit; ++i)
        view->lines[i].layout = shape_line(view, &view->lines[i]);
    prototype_script_view_scroll(view, 0, 0);
    for (size_t i = first; i < limit; ++i) {
        const float y = body.y + (float)i * line_height - view->scroll_y;
        char label[24];
        snprintf(label, sizeof(label), "%zu", i + 1);
        const float top = fmaxf(body.y, y + 2);
        if (top <= y + 3 && y + line_height < body.y + body.height)
            prototype_painter_label(painter, canvas,
                (PrototypeRect){bounds.x + 5, top, gutter_width - 8, line_height - 2}, label, 0xff555750);
    }

    const sk_rect_t clip = SkRect_MakeXYWH(body.x, body.y, body.width, body.height);
    SkCanvas_save(canvas);
    SkCanvas_clipRect(canvas, static_sk_rect_get_ptr(clip), false);
    for (size_t i = first; i < limit; ++i) {
        const PrototypeScriptLine *line = &view->lines[i];
        const float y = body.y + (float)i * line_height - view->scroll_y;
        if (field)
            draw_range(view, line, painter, canvas, y, field->selection, false);
        prototype_text_line_draw(line->layout, canvas, body.x + padding - view->scroll_x, y + 1);
        if (field && field->before_composition)
            draw_range(view, line, painter, canvas, y, field->marked, true);
    }
    if (field && !field->selection.length) {
        const PrototypeRect caret = prototype_script_view_caret(view, field->selection.start);
        const float x = body.x + caret.x, y = body.y + caret.y;
        prototype_painter_line(painter, canvas, x, y + 2, x, y + line_height - 2, 0xff16171a);
    }
    SkCanvas_restore(canvas);
    static_sk_rect_delete(clip);
}
