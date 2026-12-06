#include "SequenceRaster.h"

#include <CoreText/CoreText.h>

#include "capi/sk_canvas.h"
#include "capi/sk_color_space.h"
#include "capi/sk_dash_path_effect.h"
#include "capi/sk_gradient_shader.h"
#include "capi/sk_image.h"
#include "capi/sk_image_info.h"
#include "capi/sk_images.h"
#include "capi/sk_matrix.h"
#include "capi/sk_memory_stream.h"
#include "capi/sk_paint.h"
#include "capi/sk_paragraph_builder.h"
#include "capi/sk_paragraph_font_collection.h"
#include "capi/sk_paragraph_style.h"
#include "capi/sk_paragraph_text_style.h"
#include "capi/sk_paragraph_typeface_font_provider.h"
#include "capi/sk_path_builder.h"
#include "capi/sk_pixmap.h"
#include "capi/sk_rect.h"
#include "capi/sk_sampling_options.h"
#include "capi/sk_surface.h"
#include "capi/sk_surfaces.h"
#include "capi/sk_svg_dom.h"
#include "capi/sk_typeface_mac.h"
#include "include/core/SkAlphaType.h"
#include "include/core/SkBlendMode.h"
#include "include/core/SkColorType.h"
#include "include/core/SkPoint.h"
#include "include/core/SkTileMode.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <new>
#include <utility>
#include <vector>

namespace desktop::sequence {
namespace {

template <class T, void (*release)(T*)>
using Owner = std::unique_ptr<T, decltype(release)>;

constexpr int rgba8888 = 4;
constexpr int premultiplied = 2;

struct PixelRect {
    int left, top, right, bottom;
    int width() const { return right - left; }
    int height() const { return bottom - top; }
};

PixelRect toPixels(Rect bounds, double scale) {
    return {static_cast<int>(std::floor(bounds.x * scale)),
            static_cast<int>(std::floor(bounds.y * scale)),
            static_cast<int>(std::ceil(bounds.right() * scale)),
            static_cast<int>(std::ceil(bounds.bottom() * scale))};
}

struct FontMetrics {
    float ascent = 0.8f;
    float descent = 0.2f;
};
using FontSet = std::array<FontMetrics, 9>;

FontMetrics registerFont(reskia_paragraph_typeface_font_provider_t* provider, CFStringRef name, const char* alias) {
    const auto font = CTFontCreateWithName(name, 1, nullptr);
    if (!font)
        return {};
    const auto typeface = Mac_SkMakeTypefaceFromCTFont(reinterpret_cast<const reskia_ct_font_t*>(font));
    if (typeface) {
        SkParagraph_TypefaceFontProvider_registerTypefaceWithAlias(provider, typeface, alias);
        static_sk_typeface_delete(typeface);
    }
    const FontMetrics metrics{static_cast<float>(CTFontGetAscent(font)), static_cast<float>(CTFontGetDescent(font))};
    CFRelease(font);
    return metrics;
}

reskia_paragraph_font_collection_t* makeFonts(FontSet& metrics) {
    Owner<reskia_paragraph_typeface_font_provider_t, SkParagraph_TypefaceFontProvider_release> provider(
        SkParagraph_TypefaceFontProvider_new(), SkParagraph_TypefaceFontProvider_release);
    Owner<reskia_paragraph_font_collection_t, SkParagraph_FontCollection_release> fonts(
        SkParagraph_FontCollection_new(), SkParagraph_FontCollection_release);
    if (!provider || !fonts)
        return nullptr;
    metrics[0] = registerFont(provider.get(), CFSTR("Lucida Grande"), "Caption");
    metrics[1] = registerFont(provider.get(), CFSTR("Menlo"), "Pitch");
    metrics[2] = registerFont(provider.get(), CFSTR("LucidaGrande-Bold"), "CaptionBold");
    metrics[3] = registerFont(provider.get(), CFSTR("TimesNewRomanPS-BoldMT"), "TimingBold");
    metrics[4] = registerFont(provider.get(), CFSTR("TimesNewRomanPS-ItalicMT"), "TimingItalic");
    metrics[5] = registerFont(provider.get(), CFSTR("Tahoma"), "Dialog");
    metrics[6] = registerFont(provider.get(), CFSTR("Tahoma-Bold"), "DialogBold");
    metrics[7] = registerFont(provider.get(), CFSTR("Helvetica-BoldOblique"), "CaptionBoldItalic");
    metrics[8] = registerFont(provider.get(), CFSTR("TimesNewRomanPSMT"), "Serif");
    registerFont(provider.get(), CFSTR("Hiragino Kaku Gothic ProN"), "Japanese");
    registerFont(provider.get(), CFSTR("HiraginoSans-W3"), "HiraginoSans-W3");
    registerFont(provider.get(), CFSTR("HiraginoSans-W6"), "HiraginoSans-W6");
    const auto manager = SkParagraph_TypefaceFontProvider_refFontMgr(provider.get());
    if (!manager)
        return nullptr;
    const char* families[] = {"Caption", "Japanese"};
    const auto ready = SkParagraph_FontCollection_setDefaultFontManagerWithFamilyNames(fonts.get(), manager, families, 2);
    static_sk_font_mgr_delete(manager);
    return ready ? fonts.release() : nullptr;
}

using Paragraph = Owner<reskia_paragraph_t, SkParagraph_Paragraph_delete>;

float emSize(const FontMetrics& metrics, float size) {
    return size / std::max(0.01f, metrics.ascent + metrics.descent);
}

bool isJapaneseCharacter(std::string_view character) {
    if (character.size() < 3) return false;
    const auto first = static_cast<unsigned char>(character.front());
    const auto length = static_cast<unsigned int>(character.size());
    auto codePoint = first & (0x7fu >> length);
    for (const auto next : character.substr(1))
        codePoint = (codePoint << 6) | (static_cast<unsigned char>(next) & 0x3f);
    return (codePoint >= 0x3000 && codePoint <= 0x30ff) || (codePoint >= 0x3400 && codePoint <= 0x9fff)
        || (codePoint >= 0xf900 && codePoint <= 0xfaff) || (codePoint >= 0xff00 && codePoint <= 0xffef)
        || (codePoint >= 0x20000 && codePoint <= 0x323af);
}

bool addParagraphRuns(reskia_paragraph_builder_t* builder, std::string_view utf8,
                      const reskia_paragraph_text_style_t* japanese) {
    const auto characterSize = [&](std::size_t position) {
        const auto first = static_cast<unsigned char>(utf8[position]);
        return std::min(utf8.size() - position, static_cast<std::size_t>(std::clamp(std::countl_one(first), 1, 4)));
    };
    std::size_t begin = 0;
    while (begin < utf8.size()) {
        auto end = begin + characterSize(begin);
        const auto isJapanese = isJapaneseCharacter(utf8.substr(begin, end - begin));
        while (end < utf8.size()) {
            const auto length = characterSize(end);
            if (isJapaneseCharacter(utf8.substr(end, length)) != isJapanese) break;
            end += length;
        }
        if (isJapanese && !SkParagraph_ParagraphBuilder_pushStyle(builder, japanese)) return false;
        const auto added = SkParagraph_ParagraphBuilder_addTextUtf8(builder, utf8.data() + begin,
                                                                    static_cast<int>(end - begin));
        if (isJapanese) SkParagraph_ParagraphBuilder_pop(builder);
        if (!added) return false;
        begin = end;
    }
    return true;
}

Paragraph layoutText(std::string_view utf8, Font font, float em, std::uint32_t argb,
                     reskia_paragraph_font_collection_t* fonts, float width, bool wrap, bool ellipsize = false,
                     TextAlignment alignment = TextAlignment::left, float lineHeight = 0,
                     TextDecoration decoration = TextDecoration::none) {
    Paragraph result(nullptr, SkParagraph_Paragraph_delete);
    if (!fonts || utf8.empty() || em <= 0 || utf8.size() > INT32_MAX) return result;
    Owner<reskia_paragraph_style_t, SkParagraph_ParagraphStyle_delete> style(
        SkParagraph_ParagraphStyle_new(), SkParagraph_ParagraphStyle_delete);
    Owner<reskia_paragraph_text_style_t, SkParagraph_TextStyle_delete> textStyle(
        SkParagraph_TextStyle_new(), SkParagraph_TextStyle_delete);
    if (!style || !textStyle) return result;
    constexpr const char* names[] = {"Caption", "Pitch", "CaptionBold", "TimingBold", "TimingItalic",
                                     "Dialog", "DialogBold", "CaptionBoldItalic", "Serif"};
    const char* families[] = {names[static_cast<std::size_t>(font)], "Japanese"};
    if (!SkParagraph_TextStyle_setFontFamilies(textStyle.get(), families, 2)) return result;
    SkParagraph_TextStyle_setColor(textStyle.get(), argb);
    SkParagraph_TextStyle_setFontSize(textStyle.get(), em);
    if (decoration == TextDecoration::underline)
        SkParagraph_TextStyle_setDecoration(textStyle.get(), RESKIA_PARAGRAPH_TEXT_DECORATION_UNDERLINE);
    if (alignment == TextAlignment::centre)
        SkParagraph_ParagraphStyle_setTextAlign(style.get(), RESKIA_PARAGRAPH_TEXT_ALIGN_CENTER);
    else if (alignment == TextAlignment::right)
        SkParagraph_ParagraphStyle_setTextAlign(style.get(), RESKIA_PARAGRAPH_TEXT_ALIGN_RIGHT);
    if (!wrap) SkParagraph_ParagraphStyle_setMaxLines(style.get(), 1);
    if (ellipsize) SkParagraph_ParagraphStyle_setEllipsis(style.get(), "…");
    if (!SkParagraph_ParagraphStyle_setTextStyle(style.get(), textStyle.get())) return result;
    if (lineHeight > 0) {
        // Hiragino's font leading is larger than the article's line spacing.
        Owner<reskia_paragraph_strut_style_t, SkParagraph_StrutStyle_delete> strut(
            SkParagraph_StrutStyle_new(), SkParagraph_StrutStyle_delete);
        if (!strut || !SkParagraph_StrutStyle_setFontFamilies(strut.get(), families, 1)) return result;
        SkParagraph_StrutStyle_setFontSize(strut.get(), em);
        SkParagraph_StrutStyle_setStrutEnabled(strut.get(), true);
        SkParagraph_StrutStyle_setForceStrutHeight(strut.get(), true);
        if (!SkParagraph_ParagraphStyle_setStrutStyle(style.get(), strut.get())) return result;
    }
    Owner<reskia_paragraph_builder_t, SkParagraph_ParagraphBuilder_delete> builder(
        SkParagraph_ParagraphBuilder_make(style.get(), fonts), SkParagraph_ParagraphBuilder_delete);
    if (!builder) return result;
    if (lineHeight > 0) {
        Owner<reskia_paragraph_text_style_t, SkParagraph_TextStyle_delete> japanese(
            SkParagraph_TextStyle_copy(textStyle.get()), SkParagraph_TextStyle_delete);
        const char* japaneseFamily[] = {font == Font::captionBold ? "HiraginoSans-W6" : "HiraginoSans-W3"};
        if (!japanese || !SkParagraph_TextStyle_setFontFamilies(japanese.get(), japaneseFamily, 1)) return result;
        SkParagraph_TextStyle_setFontSize(japanese.get(), lineHeight);
        if (!addParagraphRuns(builder.get(), utf8, japanese.get())) return result;
    } else if (!SkParagraph_ParagraphBuilder_addTextUtf8(builder.get(), utf8.data(), static_cast<int>(utf8.size()))) {
        return result;
    }
    result.reset(SkParagraph_ParagraphBuilder_Build(builder.get()));
    if (result && !SkParagraph_Paragraph_layout(result.get(), wrap || ellipsize ? width : std::numeric_limits<float>::infinity()))
        result.reset();
    return result;
}

struct LayoutFonts {
    FontSet metrics;
    Owner<reskia_paragraph_font_collection_t, SkParagraph_FontCollection_release> collection{
        makeFonts(metrics), SkParagraph_FontCollection_release};
};

const LayoutFonts& layoutFonts() {
    static thread_local const LayoutFonts fonts;
    return fonts;
}

}

struct ParagraphLayout::Storage {
    Paragraph paragraph{nullptr, SkParagraph_Paragraph_delete};
};

ParagraphLayout::ParagraphLayout() : storage_(std::make_unique<Storage>()) {}
ParagraphLayout::~ParagraphLayout() = default;

void ParagraphLayout::setText(std::string_view utf8, Font font, float lineHeight, float width, std::uint32_t argb,
                              TextDecoration decoration) {
    const auto& fonts = layoutFonts();
    const auto em = emSize(fonts.metrics[static_cast<std::size_t>(font)], lineHeight);
    storage_->paragraph = layoutText(utf8, font, em, argb, fonts.collection.get(), width, true, false,
                                     TextAlignment::left, lineHeight, decoration);
}

float ParagraphLayout::height() const {
    return storage_->paragraph ? SkParagraph_Paragraph_getHeight(storage_->paragraph.get()) : 0.0f;
}

float measureText(std::string_view utf8, Font font, float size) {
    const auto& fonts = layoutFonts();
    const auto em = emSize(fonts.metrics[static_cast<std::size_t>(font)], size);
    const auto paragraph = layoutText(utf8, font, em, 0xff000000, fonts.collection.get(), 0, false);
    return paragraph ? SkParagraph_Paragraph_getMaxIntrinsicWidth(paragraph.get()) : 0;
}

float measureParagraphWidth(std::string_view utf8, Font font, float size, float wrappingWidth) {
    const auto& fonts = layoutFonts();
    const auto em = emSize(fonts.metrics[static_cast<std::size_t>(font)], size);
    const auto paragraph = layoutText(utf8, font, em, 0xff000000, fonts.collection.get(), wrappingWidth, true);
    return paragraph ? SkParagraph_Paragraph_getLongestLine(paragraph.get()) : 0;
}

float measureParagraphHeight(std::string_view utf8, Font font, float size, float width) {
    const auto& fonts = layoutFonts();
    const auto em = emSize(fonts.metrics[static_cast<std::size_t>(font)], size);
    const auto paragraph = layoutText(utf8, font, em, 0xff000000, fonts.collection.get(), width, true);
    return paragraph ? SkParagraph_Paragraph_getHeight(paragraph.get()) : 0;
}

float textHeightForPointSize(Font font, float points) {
    const auto& metrics = layoutFonts().metrics[static_cast<std::size_t>(font)];
    return points * (metrics.ascent + metrics.descent);
}

struct Raster::Storage {
    ~Storage() {
        if (surface)
            static_sk_surface_delete(surface);
        if (rectangle)
            static_sk_rect_delete(rectangle);
    }

    bool allocate(int width, int height, double factor) {
        if (width <= 0 || height <= 0 || !std::isfinite(factor) || factor <= 0
            || std::max(width, height) * factor >= std::numeric_limits<int>::max())
            return false;
        logical = {0, 0, static_cast<float>(width), static_cast<float>(height)};
        backingScale = factor;
        const auto size = toPixels(logical, factor);
        stride = static_cast<std::size_t>(size.width()) * 4;
        if (static_cast<std::size_t>(size.height()) > pixels.max_size() / stride)
            return false;
        try {
            pixels.resize(stride * static_cast<std::size_t>(size.height()));
        } catch (const std::bad_alloc&) {
            return false;
        }

        const auto colourSpace = SkColorSpace_MakeSRGB();
        const auto info = SkImageInfo_MakeWithColorSpace(size.width(), size.height(), rgba8888, premultiplied, colourSpace);
        if (colourSpace)
            static_sk_color_space_delete(colourSpace);
        if (!info)
            return false;
        surface = SkSurfaces_WrapPixels(static_cast<const reskia_image_info_t*>(static_sk_image_info_get_ptr(info)),
                                       pixels.data(), stride, nullptr);
        static_sk_image_info_delete(info);
        rectangle = SkRect_MakeEmpty();
        return surface && rectangle && paint && fonts;
    }

    Rect logical;
    double backingScale = 1.0;
    std::size_t stride = 0;
    std::vector<std::uint8_t> pixels;
    sk_surface_t surface = 0;
    sk_rect_t rectangle = 0;
    Owner<reskia_paint_t, SkPaint_delete> paint{SkPaint_new(), SkPaint_delete};
    FontSet metrics;
    Owner<reskia_paragraph_font_collection_t, SkParagraph_FontCollection_release> fonts{
        makeFonts(metrics), SkParagraph_FontCollection_release};
};

struct Painter::State {
    Rect dirty;
    reskia_canvas_t* canvas;
    reskia_paint_t* paint;
    reskia_paragraph_font_collection_t* fonts;
    const FontSet& metrics;
    sk_rect_t rect;
    PixelRect pixelDirty;
    std::uint8_t* pixels;
    std::size_t stride;
    double scale;

    reskia_rect_t* setRect(Rect bounds) const {
        auto* result = static_cast<reskia_rect_t*>(static_sk_rect_get_ptr(rect));
        SkRect_setXYWH(result, bounds.x, bounds.y, bounds.width, bounds.height);
        return result;
    }
};

Rect Painter::dirty() const { return state.dirty; }

void Painter::clip(Rect bounds, const std::function<void()>& paint) {
    const auto visible = bounds.intersect(state.dirty);
    if (visible.empty())
        return;
    const auto previous = std::exchange(state.dirty, visible);
    const auto saved = SkCanvas_save(state.canvas);
    struct Restore {
        State& state;
        Rect previous;
        int saved;
        ~Restore() {
            state.dirty = previous;
            SkCanvas_restoreToCount(state.canvas, saved);
        }
    } restore{state, previous, saved};
    SkCanvas_clipRect(state.canvas, state.setRect(bounds), false);
    paint();
}

void Painter::withOpacity(Rect bounds, float alpha, const std::function<void()>& paint) {
    clip(bounds, [&] {
        const auto saved = SkCanvas_saveLayerAlphaf(state.canvas, state.setRect(bounds), alpha);
        struct Restore {
            reskia_canvas_t* canvas;
            int saved;
            ~Restore() { SkCanvas_restoreToCount(canvas, saved); }
        } restore{state.canvas, saved};
        paint();
    });
}

void Painter::fadeOutside(Rect bounds, Point origin, float innerRadius, float outerRadius) {
    if (bounds.intersect(dirty()).empty() || outerRadius <= 0 || innerRadius >= outerRadius) return;
    const SkPoint centre{origin.x, origin.y};
    const std::uint32_t colours[]{0xffffffff, 0xffffffff, 0x00ffffff};
    const float stops[]{0, innerRadius / outerRadius, 1};
    const auto shader = SkGradientShader_MakeRadial(reinterpret_cast<const reskia_point_t*>(&centre),
        outerRadius, colours, stops, 3, 0, 0, nullptr);
    if (!shader) return;
    SkPaint_setColor(state.paint, 0xffffffff);
    SkPaint_setAntiAlias(state.paint, false);
    SkPaint_setShader(state.paint, shader);
    static_sk_shader_delete(shader);
    SkPaint_setBlendMode(state.paint, static_cast<int>(SkBlendMode::kDstIn));
    state.setRect(bounds);
    SkCanvas_drawRect(state.canvas, state.rect, state.paint);
    SkPaint_setBlendMode(state.paint, static_cast<int>(SkBlendMode::kSrcOver));
    SkPaint_setShader(state.paint, 0);
}

void Painter::fill(Rect bounds, std::uint32_t argb, bool antialias) {
    if (bounds.intersect(dirty()).empty())
        return;
    SkPaint_setShader(state.paint, 0);
    SkPaint_setColor(state.paint, argb);
    SkPaint_setAntiAlias(state.paint, antialias);
    state.setRect(bounds);
    SkCanvas_drawRect(state.canvas, state.rect, state.paint);
}

void Painter::fillDiagonalHatch(std::span<const Rect> boxes, Point origin, std::uint32_t background,
                               std::uint32_t line, bool crossed, int period) {
    constexpr int maxPeriod = 8;
    if (period <= 0 || period > maxPeriod ||
        std::ranges::none_of(boxes, [&](Rect box) { return !box.intersect(dirty()).empty(); })) return;
    std::array<std::uint32_t, maxPeriod * maxPeriod> pixels;
    for (int y = 0; y < period; ++y)
        for (int x = 0; x < period; ++x)
            pixels[static_cast<std::size_t>(y * period + x)] = (x == y || (crossed && x + y == period - 1)) ? line : background;

    const auto info = SkImageInfo_Make(period, period, kBGRA_8888_SkColorType, kUnpremul_SkAlphaType);
    if (!info) return;
    const Owner<reskia_pixmap_t, SkPixmap_delete> pixmap(SkPixmap_newWithImageInfoAddressAndRowBytes(
        static_cast<reskia_image_info_t*>(static_sk_image_info_get_ptr(info)), pixels.data(), period * sizeof(pixels[0])),
        SkPixmap_delete);
    static_sk_image_info_delete(info);
    if (!pixmap) return;
    const auto image = SkImages_RasterFromPixmapCopy(pixmap.get());
    if (!image) return;
    const auto matrix = SkMatrix_MakeAll(1, 0, origin.x, 0, 1, origin.y, 0, 0, 1);
    const Owner<reskia_sampling_options_t, SkSamplingOptions_delete> sampling(
        SkSamplingOptions_newWithFilterMode(0), SkSamplingOptions_delete);
    const auto repeat = static_cast<int>(SkTileMode::kRepeat);
    const auto shader = matrix && sampling ? SkImage_makeShader(static_cast<reskia_image_t*>(static_sk_image_get_ptr(image)),
        repeat, repeat, sampling.get(), static_cast<reskia_matrix_t*>(static_sk_matrix_get_ptr(matrix))) : 0;
    if (matrix) static_sk_matrix_delete(matrix);
    static_sk_image_delete(image);
    if (!shader) return;
    SkPaint_setShader(state.paint, shader);
    static_sk_shader_delete(shader);
    SkPaint_setColor(state.paint, 0xffffffff);
    SkPaint_setAntiAlias(state.paint, false);
    for (const auto box : boxes) {
        if (box.intersect(dirty()).empty()) continue;
        state.setRect(box);
        SkCanvas_drawRect(state.canvas, state.rect, state.paint);
    }
    SkPaint_setShader(state.paint, 0);
}

void Painter::ellipse(Rect bounds, std::uint32_t argb) {
    if (bounds.intersect(dirty()).empty()) return;
    SkPaint_setShader(state.paint, 0);
    SkPaint_setColor(state.paint, argb);
    SkPaint_setAntiAlias(state.paint, true);
    SkCanvas_drawOval(state.canvas,state.setRect(bounds),state.paint);
}

void Painter::outline(Rect bounds, std::uint32_t argb) {
    if (bounds.intersect(dirty()).empty()) return;
    fill({bounds.x,bounds.y,bounds.width,1},argb);
    fill({bounds.x,bounds.bottom()-1,bounds.width,1},argb);
    fill({bounds.x,bounds.y+1,1,bounds.height-2},argb);
    fill({bounds.right()-1,bounds.y+1,1,bounds.height-2},argb);
}

void Painter::roundedOutline(Rect bounds, float radius, float width, std::uint32_t argb) {
    if (bounds.empty()) return;
    const auto half = width / 2;
    const Rect ink{bounds.x - half, bounds.y - half, bounds.width + width, bounds.height + width};
    if (ink.intersect(dirty()).empty()) return;
    SkPaint_setShader(state.paint, 0);
    SkPaint_setColor(state.paint, argb);
    SkPaint_setAntiAlias(state.paint, true);
    SkPaint_setStyle(state.paint, 1);
    SkPaint_setStrokeWidth(state.paint, width);
    SkCanvas_drawRoundRect(state.canvas, state.setRect(bounds), radius, radius, state.paint);
    SkPaint_setStyle(state.paint, 0);
}

void Painter::verticalGradient(Rect bounds, std::uint32_t top, std::uint32_t bottom) {
    gradient(bounds, {bounds.x, bounds.bottom()}, top, bottom);
}

void Painter::horizontalGradient(Rect bounds, std::uint32_t left, std::uint32_t right) {
    gradient(bounds, {bounds.right(), bounds.y}, left, right);
}

void Painter::rectangleShadow(Rect target, float radius, Point offset, std::uint32_t argb) {
    const auto inset = radius / 2;
    const auto falloff = radius + inset;
    const Rect inner{target.x + inset + offset.x, target.y + inset + offset.y,
        target.width - radius, target.height - radius};
    if (radius <= 0 || inner.empty()) return;
    const Rect extent{inner.x - falloff, inner.y - falloff, inner.width + 2 * falloff, inner.height + 2 * falloff};
    if (extent.intersect(dirty()).empty()) return;

    // Match the classic rectangular shadow's quadratic opacity falloff.
    const auto rgb = argb & 0x00ffffff;
    const auto alpha = static_cast<float>(argb >> 24);
    std::array<float, 12> stops{0, 0.05f, 0.15f, 0.25f, 0.35f, 0.45f, 0.55f, 0.65f, 0.75f, 0.85f, 0.95f, 1};
    std::array<std::uint32_t, 12> colours;
    std::ranges::transform(stops, colours.begin(), [=](float position) {
        const auto remaining = 1 - position;
        return rgb | (static_cast<std::uint32_t>(std::lround(alpha * remaining * remaining)) << 24);
    });
    const auto shade = [&](Rect area, Point start, Point end, bool corner) {
        if (area.intersect(dirty()).empty()) return;
        const SkPoint endpoints[] = {{start.x, start.y}, {end.x, end.y}};
        const auto* points = reinterpret_cast<const reskia_point_t*>(endpoints);
        const auto shader = corner
            ? SkGradientShader_MakeRadial(points, falloff, colours.data(), stops.data(), colours.size(), 0, 0, nullptr)
            : SkGradientShader_MakeLinear(points, colours.data(), stops.data(), colours.size(), 0, 0, nullptr);
        if (!shader) return;
        SkPaint_setColor(state.paint, 0xffffffff);
        SkPaint_setAntiAlias(state.paint, false);
        SkPaint_setShader(state.paint, shader);
        static_sk_shader_delete(shader);
        state.setRect(area);
        SkCanvas_drawRect(state.canvas, state.rect, state.paint);
        SkPaint_setShader(state.paint, 0);
    };
    const auto left = inner.x, right = inner.right();
    const auto top = inner.y, bottom = inner.bottom();
    shade({extent.x, extent.y, falloff, falloff}, {left, top}, {}, true);
    shade({right, extent.y, falloff, falloff}, {right, top}, {}, true);
    shade({extent.x, bottom, falloff, falloff}, {left, bottom}, {}, true);
    shade({right, bottom, falloff, falloff}, {right, bottom}, {}, true);
    shade({left, extent.y, inner.width, falloff}, {left, top}, {left, extent.y}, false);
    shade({left, bottom, inner.width, falloff}, {left, bottom}, {left, extent.bottom()}, false);
    shade({extent.x, top, falloff, inner.height}, {left, top}, {extent.x, top}, false);
    shade({right, top, falloff, inner.height}, {right, top}, {extent.right(), top}, false);
    fill(inner, argb);
}

void Painter::gradient(Rect bounds, Point end, std::uint32_t start, std::uint32_t finish) {
    if (bounds.intersect(dirty()).empty())
        return;
    const SkPoint points[] = {{bounds.x, bounds.y}, {end.x, end.y}};
    const std::uint32_t colours[] = {start, finish};
    const auto shader = SkGradientShader_MakeLinear(reinterpret_cast<const reskia_point_t*>(points),
        colours, nullptr, 2, 0, 0, nullptr);
    if (!shader)
        return;
    SkPaint_setColor(state.paint, 0xffffffff);
    SkPaint_setAntiAlias(state.paint, false);
    SkPaint_setShader(state.paint, shader);
    static_sk_shader_delete(shader);
    state.setRect(bounds);
    SkCanvas_drawRect(state.canvas, state.rect, state.paint);
    SkPaint_setShader(state.paint, 0);
}

void Painter::stroke(std::span<const Point> points, float width, std::uint32_t argb, std::span<const float> dashes) {
    if (points.size() < 2 || width <= 0)
        return;
    drawPath(points, width, argb, dashes);
}

void Painter::fillPolygon(std::span<const Point> points, std::uint32_t argb) {
    if (points.size() < 3) return;
    drawPath(points, 0, argb, {});
}

void Painter::drawPath(std::span<const Point> points, float width, std::uint32_t argb, std::span<const float> dashes) {
    Owner<reskia_path_builder_t, SkPathBuilder_delete> builder(SkPathBuilder_new(), SkPathBuilder_delete);
    if (!builder)
        return;
    SkPathBuilder_moveToPoint(builder.get(), points.front().x, points.front().y);
    for (const auto point : points.subspan(1))
        SkPathBuilder_lineToPoint(builder.get(), point.x, point.y);
    if (width == 0) SkPathBuilder_close(builder.get());
    const auto path = SkPathBuilder_detach(builder.get());
    if (!path)
        return;
    SkPaint_setShader(state.paint, 0);
    SkPaint_setColor(state.paint, argb);
    SkPaint_setAntiAlias(state.paint, true);
    SkPaint_setStyle(state.paint, width > 0 ? 1 : 0);
    if (width > 0) SkPaint_setStrokeWidth(state.paint, width);
    const auto dash = dashes.empty() ? 0 : SkDashPathEffect_Make(dashes.data(), static_cast<int>(dashes.size()), 0);
    if (dash) SkPaint_setPathEffect(state.paint, dash);
    SkCanvas_drawPath(state.canvas, static_cast<reskia_path_t*>(static_sk_path_get_ptr(path)), state.paint);
    if (dash) {
        SkPaint_setPathEffect(state.paint, 0);
        static_sk_path_effect_delete(dash);
    }
    SkPaint_setStyle(state.paint, 0);
    static_sk_path_delete(path);
}

bool Painter::svg(Rect bounds, std::string_view bytes) {
    if (bounds.intersect(dirty()).empty() || bytes.empty()) return false;
    Owner<reskia_memory_stream_t, SkMemoryStream_delete> stream(SkMemoryStream_newWithDataAndCopyFlag(
        reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size(), false), SkMemoryStream_delete);
    if (!stream) return false;
    Owner<reskia_svg_dom_t, SkSVGDOM_release> dom(
        SkSVGDOM_MakeFromStream(reinterpret_cast<reskia_stream_t*>(stream.get())), SkSVGDOM_release);
    if (!dom) return false;
    SkSVGDOM_setContainerSize(dom.get(), bounds.width, bounds.height);
    clip(bounds, [&] {
        SkCanvas_translate(state.canvas, bounds.x, bounds.y);
        SkSVGDOM_render(dom.get(), state.canvas);
    });
    return true;
}

float Painter::text(Rect bounds, std::string_view utf8, Font font, float size, std::uint32_t argb,
                    TextAlignment alignment, float minimumHorizontalScale, bool ellipsize, TextBaseline baseline) {
    return drawText(bounds, utf8, font, size, argb, alignment, false, false, minimumHorizontalScale, ellipsize, baseline);
}

float Painter::textWidth(std::string_view utf8, Font font, float size) {
    return drawText({}, utf8, font, size, 0xff000000, TextAlignment::left, false, true);
}

void Painter::paragraph(Rect bounds, std::string_view utf8, Font font, float size, std::uint32_t argb, TextAlignment alignment) {
    drawText(bounds, utf8, font, size, argb, alignment, true);
}

void Painter::paragraph(Rect bounds, const ParagraphLayout& layout) {
    if (auto* paragraph = layout.storage_->paragraph.get())
        clip(bounds, [&] { SkParagraph_Paragraph_paint(paragraph, state.canvas, bounds.x, bounds.y); });
}

float Painter::drawText(Rect bounds, std::string_view utf8, Font font, float size, std::uint32_t argb,
                        TextAlignment alignment, bool wrap, bool measure, float minimumHorizontalScale, bool ellipsize,
                        TextBaseline baselineAlignment) {
    if (!measure && bounds.empty()) return 0;
    const auto& metrics = state.metrics[static_cast<std::size_t>(font)];
    const auto em = emSize(metrics, size);
    const auto layoutWidth = !wrap && ellipsize && minimumHorizontalScale > 0
        ? bounds.width / minimumHorizontalScale : bounds.width;
    const auto paragraph = layoutText(utf8, font, em, argb, state.fonts, layoutWidth, wrap, ellipsize,
                                      wrap ? alignment : TextAlignment::left);
    if (!paragraph) return 0;
    const auto width = SkParagraph_Paragraph_getMaxIntrinsicWidth(paragraph.get());
    if (!measure && !bounds.intersect(dirty()).empty()) {
        SkCanvas_save(state.canvas);
        SkCanvas_clipRect(state.canvas, state.setRect(bounds), false);
        auto baseline = bounds.y + (wrap ? 0 : (bounds.height - size) / 2) + metrics.ascent * em;
        if (baselineAlignment == TextBaseline::nearestPoint) baseline = std::round(baseline);
        const auto top = baseline - SkParagraph_Paragraph_getAlphabeticBaseline(paragraph.get());
        const auto ratio = width > 0 ? std::clamp(bounds.width / width, minimumHorizontalScale, 1.0f) : 1.0f;
        const auto remaining = bounds.width - width * ratio;
        auto left = bounds.x;
        if (!wrap && alignment == TextAlignment::centre) left += remaining / 2;
        if (!wrap && alignment == TextAlignment::right) left += remaining;
        if (ratio < 1) {
            SkCanvas_translate(state.canvas, left, top);
            SkCanvas_scale(state.canvas, ratio, 1);
            SkParagraph_Paragraph_paint(paragraph.get(), state.canvas, 0, 0);
        } else {
            SkParagraph_Paragraph_paint(paragraph.get(), state.canvas, left, top);
        }
        SkCanvas_restore(state.canvas);
    }
    return width;
}

void Painter::positionLine(Rect bounds) {
    const auto visible = bounds.intersect(dirty());
    if (visible.empty())
        return;
    const auto pixels = toPixels(visible, state.scale);
    for (int y = std::max(pixels.top, state.pixelDirty.top); y < std::min(pixels.bottom, state.pixelDirty.bottom); ++y) {
        auto* row = state.pixels + static_cast<std::size_t>(y) * state.stride;
        for (int x = std::max(pixels.left, state.pixelDirty.left); x < std::min(pixels.right, state.pixelDirty.right); ++x) {
            auto* sample = row + static_cast<std::size_t>(x) * 4;
            // For a premultiplied pixel, alpha minus the channel equals its inverted straight colour.
            sample[1] = static_cast<std::uint8_t>(sample[3] - sample[1]);
            sample[2] = static_cast<std::uint8_t>(sample[3] - sample[2]);
        }
    }
}

Raster::Raster() = default;
Raster::~Raster() = default;

bool Raster::update(int width, int height, double factor, Rect dirty,
                    const std::function<void(Painter&)>& paint, bool failSurfaceCreation) {
    const auto previous = bounds();
    const auto replace = !storage || previous.width != static_cast<float>(width)
                                 || previous.height != static_cast<float>(height) || scale() != factor;
    if (replace) {
        if (failSurfaceCreation)
            return false;
        auto next = std::make_unique<Storage>();
        if (!next->allocate(width, height, factor))
            return false;
        storage = std::move(next);
        dirty = storage->logical;
    }
    dirty = dirty.intersect(storage->logical);
    if (dirty.empty())
        return true;
    const auto pixels = toPixels(dirty, factor);
    const auto toPoints = [factor](int n) { return static_cast<float>(n / factor); };
    const Rect aligned{toPoints(pixels.left), toPoints(pixels.top), toPoints(pixels.width()), toPoints(pixels.height())};
    auto* canvas = SkSurface_getCanvas(static_cast<reskia_surface_t*>(static_sk_surface_get_ptr(storage->surface)));
    Painter::State state{aligned, canvas, storage->paint.get(), storage->fonts.get(), storage->metrics, storage->rectangle,
                         pixels, storage->pixels.data(), storage->stride, factor};
    const auto saved = SkCanvas_save(canvas);
    SkCanvas_clipRect(canvas, state.setRect({static_cast<float>(pixels.left), static_cast<float>(pixels.top),
                                            static_cast<float>(pixels.width()), static_cast<float>(pixels.height())}), false);
    SkCanvas_clearColor(canvas, 0);
    SkCanvas_scale(canvas, static_cast<float>(factor), static_cast<float>(factor));
    Painter painter(state);
    paint(painter);
    SkCanvas_restoreToCount(canvas, saved);
    return true;
}

Rect Raster::bounds() const { return storage ? storage->logical : Rect{}; }

double Raster::scale() const { return storage ? storage->backingScale : 1; }

Raster::Pixels Raster::pixels() const {
    return storage ? Pixels{storage->pixels, storage->stride} : Pixels{};
}

CGImageRef Raster::copyImage(Rect region) const {
    const auto visible = region.intersect(bounds());
    if (visible.empty())
        return nullptr;
    const auto pixels = toPixels(visible, scale());
    const auto rowBytes = static_cast<std::size_t>(pixels.width()) * 4;
    const auto byteCount = rowBytes * static_cast<std::size_t>(pixels.height());
    auto* data = new (std::nothrow) std::uint8_t[byteCount];
    if (!data)
        return nullptr;
    const auto* source = storage->pixels.data() + static_cast<std::size_t>(pixels.top) * storage->stride
                                               + static_cast<std::size_t>(pixels.left) * 4;
    for (int y = 0; y < pixels.height(); ++y)
        std::memcpy(data + static_cast<std::size_t>(y) * rowBytes,
                    source + static_cast<std::size_t>(y) * storage->stride, rowBytes);
    const auto provider = CGDataProviderCreateWithData(nullptr, data, byteCount,
        [](void*, const void* bytes, std::size_t) { delete[] static_cast<const std::uint8_t*>(bytes); });
    if (!provider) {
        delete[] data;
        return nullptr;
    }
    const auto colourSpace = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    const auto image = colourSpace ? CGImageCreate(pixels.width(), pixels.height(), 8, 32, rowBytes, colourSpace,
        kCGBitmapByteOrder32Big | static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast),
        provider, nullptr, false, kCGRenderingIntentDefault) : nullptr;
    if (colourSpace)
        CGColorSpaceRelease(colourSpace);
    CGDataProviderRelease(provider);
    return image;
}

}
