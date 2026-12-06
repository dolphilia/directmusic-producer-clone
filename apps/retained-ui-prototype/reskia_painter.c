#include "reskia_painter.h"

#include <CoreText/CoreText.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "capi/sk_canvas.h"
#include "capi/sk_font.h"
#include "capi/sk_image_info.h"
#include "capi/sk_paint.h"
#include "capi/sk_rect.h"
#include "capi/sk_surface.h"
#include "capi/sk_surfaces.h"
#include "capi/sk_typeface_mac.h"

/* Values from the pinned Skia headers for the integer-based C API. */
enum { SKIA_RGBA_8888 = 4, SKIA_PREMULTIPLIED = 2, SKIA_UTF8 = 0 };

struct ReskiaPainter {
    sk_surface_t surface;
    uint8_t *bytes;
    int width, height;
    reskia_canvas_t *canvas;
    reskia_paint_t *paint;
    reskia_font_t *font;
    reskia_font_t *japanese_font;
    sk_rect_t rect;
};

static reskia_font_t *make_font(CTFontRef font)
{
    if (!font) return NULL;
    sk_typeface_t typeface = Mac_SkMakeTypefaceFromCTFont((const reskia_ct_font_t *)font);
    if (!typeface) return NULL;
    reskia_font_t *result = SkFont_newWithTypefaceAndSize(typeface, 13);
    static_sk_typeface_delete(typeface);
    return result;
}

ReskiaPainter *reskia_painter_create(void)
{
    ReskiaPainter *painter = calloc(1, sizeof(*painter));
    if (!painter) return NULL;
    CTFontRef system_font = CTFontCreateUIFontForLanguage(kCTFontUIFontSystem, 13, NULL);
    if (system_font) {
        painter->font = make_font(system_font);
        CTFontRef japanese = CTFontCreateForStringWithLanguage(system_font, CFSTR("ツ"),
            CFRangeMake(0, 1), CFSTR("ja"));
        if (japanese) {
            painter->japanese_font = make_font(japanese);
            CFRelease(japanese);
        }
        CFRelease(system_font);
    }
    painter->paint = SkPaint_new();
    painter->rect = SkRect_MakeXYWH(0, 0, 0, 0);
    if (painter->font && painter->paint && painter->rect) {
        SkPaint_setAntiAlias(painter->paint, true);
        return painter;
    }
    reskia_painter_destroy(painter);
    return NULL;
}

void reskia_painter_destroy(ReskiaPainter *painter)
{
    if (!painter) return;
    if (painter->surface) static_sk_surface_delete(painter->surface);
    if (painter->rect) static_sk_rect_delete(painter->rect);
    SkPaint_delete(painter->paint);
    SkFont_delete(painter->font);
    if (painter->japanese_font) SkFont_delete(painter->japanese_font);
    free(painter->bytes);
    free(painter);
}

static reskia_font_t *font_for(const ReskiaPainter *painter, const char *text)
{
    if (painter->japanese_font)
        for (const unsigned char *byte = (const unsigned char *)text; *byte; ++byte)
            if (*byte >= 0x80) return painter->japanese_font;
    return painter->font;
}

bool reskia_painter_has_glyphs(const ReskiaPainter *painter, const char *text)
{
    const size_t length = strlen(text);
    if (!length || length > INT_MAX || length > SIZE_MAX / sizeof(uint16_t)) return false;
    uint16_t *glyphs = malloc(length * sizeof(*glyphs));
    if (!glyphs) return false;
    const int count = SkFont_textToGlyphs(font_for(painter, text), (const uint8_t *)text, length,
                                         SKIA_UTF8, glyphs, (int)length);
    bool supported = count > 0 && (size_t)count <= length;
    for (int i = 0; supported && i < count; ++i) supported = glyphs[i] != 0;
    free(glyphs);
    return supported;
}

static bool resize(ReskiaPainter *painter, int width, int height)
{
    if (width <= 0 || height <= 0 || (size_t)width > SIZE_MAX / 4 / (size_t)height) return false;
    if (painter->width == width && painter->height == height) return true;
    const size_t stride = (size_t)width * 4;
    uint8_t *bytes = malloc(stride * (size_t)height);
    if (!bytes) return false;
    const sk_image_info_t info = SkImageInfo_Make(width, height, SKIA_RGBA_8888, SKIA_PREMULTIPLIED);
    const sk_surface_t surface = info ? SkSurfaces_WrapPixels(static_sk_image_info_get_ptr(info), bytes, stride, NULL) : 0;
    if (info) static_sk_image_info_delete(info);
    if (!surface) {
        free(bytes);
        return false;
    }
    reskia_canvas_t *canvas = SkSurface_getCanvas(static_sk_surface_get_ptr(surface));
    if (!canvas) {
        static_sk_surface_delete(surface);
        free(bytes);
        return false;
    }
    if (painter->surface) static_sk_surface_delete(painter->surface);
    free(painter->bytes);
    painter->surface = surface;
    painter->bytes = bytes;
    painter->width = width;
    painter->height = height;
    painter->canvas = canvas;
    return true;
}

static reskia_rect_t *set_rect(ReskiaPainter *painter, UiRect bounds)
{
    reskia_rect_t *rect = static_sk_rect_get_ptr(painter->rect);
    SkRect_setXYWH(rect, bounds.x, bounds.y, bounds.width, bounds.height);
    return rect;
}

static void fill(void *context, UiRect bounds, UiRect clip, uint32_t argb)
{
    if (bounds.width <= 0 || bounds.height <= 0) return;
    ReskiaPainter *painter = context;
    const int saved = SkCanvas_save(painter->canvas);
    SkCanvas_clipRect(painter->canvas, set_rect(painter, clip), false);
    SkPaint_setColor(painter->paint, argb);
    set_rect(painter, bounds);
    SkCanvas_drawRect(painter->canvas, painter->rect, painter->paint);
    SkCanvas_restoreToCount(painter->canvas, saved);
}

static void label(void *context, UiRect bounds, UiRect clip, const char *text, float size, uint32_t argb)
{
    ReskiaPainter *painter = context;
    const int saved = SkCanvas_save(painter->canvas);
    SkCanvas_clipRect(painter->canvas, set_rect(painter, clip), false);
    SkCanvas_clipRect(painter->canvas, set_rect(painter, bounds), false);
    reskia_font_t *font = font_for(painter, text);
    SkFont_setSize(font, size);
    SkPaint_setColor(painter->paint, argb);
    const float baseline = bounds.y + bounds.height * 0.5f + size * 0.33f;
    SkCanvas_drawSimpleText(painter->canvas, text, strlen(text), SKIA_UTF8, bounds.x, baseline,
                            font, painter->paint);
    SkCanvas_restoreToCount(painter->canvas, saved);
}

bool reskia_painter_render(ReskiaPainter *painter, const UiFrame *frame, bool overlay,
                           int width, int height, float scale, RasterImage *image)
{
    if (!painter || !resize(painter, width, height)) return false;
    SkCanvas_clearColor(painter->canvas, 0);
    const int saved = SkCanvas_save(painter->canvas);
    SkCanvas_scale(painter->canvas, scale, scale);
    const ScenePainter target = {painter, fill, label};
    scene_paint(frame, overlay, &target);
    SkCanvas_restoreToCount(painter->canvas, saved);
    *image = (RasterImage){painter->bytes, width, height, (size_t)width * 4};
    return true;
}
