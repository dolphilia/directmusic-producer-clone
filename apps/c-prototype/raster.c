#include "raster.h"

#include <CoreText/CoreText.h>
#include <TargetConditionals.h>
#include <stdlib.h>
#include <string.h>

#include "capi/sk_canvas.h"
#include "capi/sk_image_info.h"
#include "capi/sk_memory_stream.h"
#include "capi/sk_paint.h"
#include "capi/sk_paragraph_builder.h"
#include "capi/sk_paragraph_font_collection.h"
#include "capi/sk_paragraph_style.h"
#include "capi/sk_paragraph_text_style.h"
#include "capi/sk_paragraph_typeface_font_provider.h"
#include "capi/sk_path_builder.h"
#include "capi/sk_rect.h"
#include "capi/sk_surface.h"
#include "capi/sk_surfaces.h"
#include "capi/sk_svg_dom.h"
#include "capi/sk_typeface_mac.h"

struct PrototypePainter {
    reskia_paint_t *paint;
    reskia_paragraph_font_collection_t *fonts;
    reskia_paragraph_style_t *paragraph_style;
    reskia_paragraph_text_style_t *text_style;
    reskia_svg_dom_t *preview_icon;
    sk_path_t preview_curve;
};

/* These are the enum values of SkColorType and SkAlphaType in the fixed Skia headers. */
enum { skia_rgba_8888 = 4, skia_alpha_premultiplied = 2 };

bool prototype_raster_resize(PrototypeRaster *raster, int width, int height)
{
    if (raster->surface && width == raster->width && height == raster->height)
        return true;
    if (width <= 0 || height <= 0 || (size_t)width > SIZE_MAX / 4)
        return false;
    const size_t row_bytes = (size_t)width * 4;
    if ((size_t)height > SIZE_MAX / row_bytes)
        return false;

    uint8_t *pixels = malloc(row_bytes * (size_t)height);
    if (!pixels)
        return false;
    const sk_image_info_t info = SkImageInfo_Make(width, height, skia_rgba_8888, skia_alpha_premultiplied);
    const sk_surface_t surface = SkSurfaces_WrapPixels(static_sk_image_info_get_ptr(info), pixels, row_bytes, NULL);
    static_sk_image_info_delete(info);
    if (!surface) {
        free(pixels);
        return false;
    }
    prototype_raster_dispose(raster);
    *raster = (PrototypeRaster){width, height, row_bytes, pixels, surface};
    return true;
}

void prototype_raster_dispose(PrototypeRaster *raster)
{
    if (raster->surface)
        static_sk_surface_delete(raster->surface);
    free(raster->pixels);
    *raster = (PrototypeRaster){0};
}

reskia_canvas_t *prototype_raster_canvas(const PrototypeRaster *raster)
{
    return SkSurface_getCanvas(static_sk_surface_get_ptr(raster->surface));
}

static void register_system_font(reskia_paragraph_typeface_font_provider_t *provider,
                                 CFStringRef name, const char *alias)
{
    CTFontRef font = CTFontCreateWithName(name, 13, NULL);
    if (!font)
        return;
    const sk_typeface_t typeface = Mac_SkMakeTypefaceFromCTFont((const reskia_ct_font_t *)font);
    if (typeface) {
        SkParagraph_TypefaceFontProvider_registerTypefaceWithAlias(provider, typeface, alias);
        static_sk_typeface_delete(typeface);
    }
    CFRelease(font);
}

PrototypePainter *prototype_painter_create(void)
{
    PrototypePainter *painter = calloc(1, sizeof(*painter));
    if (!painter)
        return NULL;
    painter->paint = SkPaint_new();
    painter->fonts = SkParagraph_FontCollection_new();
    painter->paragraph_style = SkParagraph_ParagraphStyle_new();
    painter->text_style = SkParagraph_TextStyle_new();
    reskia_paragraph_typeface_font_provider_t *provider = SkParagraph_TypefaceFontProvider_new();
    if (!provider || !painter->paint || !painter->fonts || !painter->paragraph_style || !painter->text_style) {
        SkParagraph_TypefaceFontProvider_release(provider);
        prototype_painter_destroy(painter);
        return NULL;
    }

    register_system_font(provider, CFSTR("Helvetica"), "Producer Latin");
    register_system_font(provider, CFSTR("Menlo"), "Producer Code");
    register_system_font(provider, CFSTR("Hiragino Kaku Gothic ProN"), "Producer Japanese");
    const char *families[] = {"Producer Latin", "Producer Japanese"};
    const sk_font_mgr_t manager = SkParagraph_TypefaceFontProvider_refFontMgr(provider);
    bool fonts_ready = manager && SkParagraph_FontCollection_setDefaultFontManagerWithFamilyNames(painter->fonts, manager, families, 2);
    if (manager)
        static_sk_font_mgr_delete(manager);
    SkParagraph_TypefaceFontProvider_release(provider);
    fonts_ready = fonts_ready && SkParagraph_TextStyle_setFontFamilies(painter->text_style, families, 2);
    if (!fonts_ready) {
        prototype_painter_destroy(painter);
        return NULL;
    }
    SkParagraph_TextStyle_setFontSize(painter->text_style, 13);
    SkPaint_setAntiAlias(painter->paint, true);

    const char icon[] = "<svg xmlns='http://www.w3.org/2000/svg' width='16' height='16'>"
                        "<path fill='#244c86' d='M2 1h8l4 4v10H2z'/>"
                        "<path stroke='white' d='M5 7h6m-6 3h6'/></svg>";
    reskia_memory_stream_t *stream = SkMemoryStream_newWithDataAndCopyFlag((const uint8_t *)icon, sizeof(icon) - 1, false);
    if (stream) {
        painter->preview_icon = SkSVGDOM_MakeFromStream((reskia_stream_t *)stream);
        SkMemoryStream_delete(stream);
    }
    reskia_path_builder_t *curve = SkPathBuilder_new();
    if (curve) {
        SkPathBuilder_moveToPoint(curve, 0, 42);
        SkPathBuilder_quadToCoordinates(curve, 48, -10, 104, 24);
        SkPathBuilder_quadToCoordinates(curve, 160, 53, 224, 9);
        painter->preview_curve = SkPathBuilder_detach(curve);
        SkPathBuilder_delete(curve);
    }
    if (!painter->preview_icon || !painter->preview_curve) {
        prototype_painter_destroy(painter);
        return NULL;
    }
    return painter;
}

void prototype_painter_destroy(PrototypePainter *painter)
{
    if (!painter)
        return;
    if (painter->preview_curve)
        static_sk_path_delete(painter->preview_curve);
    SkSVGDOM_release(painter->preview_icon);
    SkParagraph_TextStyle_delete(painter->text_style);
    SkParagraph_ParagraphStyle_delete(painter->paragraph_style);
    SkParagraph_FontCollection_release(painter->fonts);
    SkPaint_delete(painter->paint);
    free(painter);
}

static reskia_paragraph_t *make_paragraph(PrototypePainter *painter, const char *text, size_t length,
                                         float width, uint32_t color, bool source)
{
    if (length > INT32_MAX || width <= 0)
        return NULL;
    const char *families[] = {source ? "Producer Code" : "Producer Latin", "Producer Japanese"};
    if (!SkParagraph_TextStyle_setFontFamilies(painter->text_style, families, 2))
        return NULL;
    SkParagraph_ParagraphStyle_setMaxLines(painter->paragraph_style, source ? 1 : SIZE_MAX);
    SkParagraph_TextStyle_setColor(painter->text_style, color);
    if (!SkParagraph_ParagraphStyle_setTextStyle(painter->paragraph_style, painter->text_style))
        return NULL;
    reskia_paragraph_builder_t *builder = SkParagraph_ParagraphBuilder_make(painter->paragraph_style, painter->fonts);
    if (!builder)
        return NULL;
    reskia_paragraph_t *paragraph = NULL;
    if (SkParagraph_ParagraphBuilder_addTextUtf8(builder, text, (int32_t)length))
        paragraph = SkParagraph_ParagraphBuilder_Build(builder);
    SkParagraph_ParagraphBuilder_delete(builder);
    if (paragraph && !SkParagraph_Paragraph_layout(paragraph, width)) {
        SkParagraph_Paragraph_delete(paragraph);
        return NULL;
    }
    return paragraph;
}

static reskia_paragraph_t *make_label(PrototypePainter *painter, const char *text, float width, uint32_t color)
{
    return make_paragraph(painter, text, strlen(text), width, color, false);
}

PrototypeTextLine *prototype_painter_source_line(PrototypePainter *painter, const char *text, size_t length)
{
    return make_paragraph(painter, text, length, 1.0e9f, 0xff16171a, true);
}

void prototype_text_line_destroy(PrototypeTextLine *line)
{
    if (line)
        SkParagraph_Paragraph_delete(line);
}

float prototype_text_line_width(PrototypeTextLine *line)
{
    return line ? SkParagraph_Paragraph_getMaxIntrinsicWidth(line) : 0;
}

size_t prototype_text_line_hit(PrototypeTextLine *line, float x)
{
    reskia_paragraph_position_with_affinity_t hit;
    return line && SkParagraph_Paragraph_getGlyphPositionAtCoordinate(line, x, 7, &hit) &&
        hit.position >= 0 ? (size_t)hit.position : 0;
}

float prototype_text_line_caret(PrototypeTextLine *line, size_t index, size_t next)
{
    if (!line || !next)
        return 0;
    reskia_paragraph_text_box_t box;
    if (SkParagraph_Paragraph_getRectsForRange(line, (uint32_t)index, (uint32_t)next,
            RESKIA_PARAGRAPH_RECT_HEIGHT_STYLE_MAX, RESKIA_PARAGRAPH_RECT_WIDTH_STYLE_TIGHT, &box, 1) > 0)
        return box.direction == RESKIA_PARAGRAPH_TEXT_DIRECTION_RTL ? box.right : box.left;
    return prototype_text_line_width(line);
}

void prototype_text_line_draw(PrototypeTextLine *line, reskia_canvas_t *canvas, float x, float y)
{
    if (line)
        SkParagraph_Paragraph_paint(line, canvas, x, y);
}

float prototype_painter_label_width(PrototypePainter *painter, const char *text)
{
    reskia_paragraph_t *paragraph = make_label(painter, text, 4096, 0xff16171a);
    if (!paragraph)
        return 0;
    const float width = SkParagraph_Paragraph_getMaxIntrinsicWidth(paragraph);
    SkParagraph_Paragraph_delete(paragraph);
    return width;
}

void prototype_painter_label(PrototypePainter *painter, reskia_canvas_t *canvas,
                             PrototypeRect bounds, const char *text, uint32_t color)
{
    reskia_paragraph_t *paragraph = make_label(painter, text, bounds.width, color);
    if (!paragraph)
        return;
    const sk_rect_t clip = SkRect_MakeXYWH(bounds.x, bounds.y, bounds.width, bounds.height);
    SkCanvas_save(canvas);
    SkCanvas_clipRect(canvas, static_sk_rect_get_ptr(clip), false);
    SkParagraph_Paragraph_paint(paragraph, canvas, bounds.x, bounds.y);
    SkCanvas_restore(canvas);
    static_sk_rect_delete(clip);
    SkParagraph_Paragraph_delete(paragraph);
}

void prototype_painter_rect(PrototypePainter *painter, reskia_canvas_t *canvas,
                            PrototypeRect bounds, uint32_t color)
{
    const sk_rect_t rect = SkRect_MakeXYWH(bounds.x, bounds.y, bounds.width, bounds.height);
    SkPaint_setColor(painter->paint, color);
    SkCanvas_drawRect(canvas, rect, painter->paint);
    static_sk_rect_delete(rect);
}

void prototype_painter_line(PrototypePainter *painter, reskia_canvas_t *canvas,
                            float x, float y, float end_x, float end_y, uint32_t color)
{
    SkPaint_setColor(painter->paint, color);
    SkPaint_setStrokeWidth(painter->paint, 1);
    SkCanvas_drawLineXY(canvas, x, y, end_x, end_y, painter->paint);
}

void prototype_painter_preview(PrototypePainter *painter, reskia_canvas_t *canvas, float x, float y)
{
    SkCanvas_save(canvas);
    SkCanvas_translate(canvas, x, y);
    SkSVGDOM_render(painter->preview_icon, canvas);
    SkCanvas_translate(canvas, 0, 66);
    SkPaint_setColor(painter->paint, 0xff244c86);
    SkPaint_setStrokeWidth(painter->paint, 2);
    SkPaint_setStroke(painter->paint, true);
    SkCanvas_drawPath(canvas, static_sk_path_get_ptr(painter->preview_curve), painter->paint);
    SkPaint_setStroke(painter->paint, false);
    SkCanvas_restore(canvas);
}
