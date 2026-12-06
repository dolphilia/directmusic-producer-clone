#pragma once

#include "SequenceGeometry.h"
#include <CoreGraphics/CoreGraphics.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string_view>

namespace desktop::sequence {

enum class Font { caption, pitch, captionBold, timingBold, timingItalic, dialog, dialogBold, captionBoldItalic, serif };
enum class TextAlignment { left, centre, right };
enum class TextDecoration { none, underline };
enum class TextBaseline { fractional, nearestPoint };

float measureText(std::string_view utf8, Font font, float size);
float measureParagraphWidth(std::string_view utf8, Font font, float size, float wrappingWidth);
float measureParagraphHeight(std::string_view utf8, Font font, float size, float width);
float textHeightForPointSize(Font font, float points);

class ParagraphLayout {
public:
    ParagraphLayout();
    ~ParagraphLayout();
    void setText(std::string_view utf8, Font font, float lineHeight, float width, std::uint32_t argb,
                 TextDecoration decoration = TextDecoration::none);
    float height() const;

private:
    friend class Painter;
    struct Storage;
    std::unique_ptr<Storage> storage_;
};

class Painter {
public:
    Rect dirty() const;
    void clip(Rect bounds, const std::function<void()>& paint);
    void withOpacity(Rect bounds, float alpha, const std::function<void()>& paint);
    void fadeOutside(Rect bounds, Point origin, float innerRadius, float outerRadius);
    void fill(Rect bounds, std::uint32_t argb, bool antialias = false);
    void fillDiagonalHatch(std::span<const Rect>, Point origin, std::uint32_t background,
                           std::uint32_t line, bool crossed, int period = 8);
    void ellipse(Rect bounds, std::uint32_t argb);
    void outline(Rect bounds, std::uint32_t argb);
    void roundedOutline(Rect bounds, float radius, float width, std::uint32_t argb);
    void rectangleShadow(Rect target, float radius, Point offset, std::uint32_t argb);
    void verticalGradient(Rect bounds, std::uint32_t top, std::uint32_t bottom);
    void horizontalGradient(Rect bounds, std::uint32_t left, std::uint32_t right);
    void stroke(std::span<const Point> points, float width, std::uint32_t argb, std::span<const float> dashes = {});
    void fillPolygon(std::span<const Point> points, std::uint32_t argb);
    bool svg(Rect bounds, std::string_view bytes);
    float text(Rect bounds, std::string_view utf8, Font font, float size, std::uint32_t argb,
               TextAlignment alignment = TextAlignment::left, float minimumHorizontalScale = 1,
               bool ellipsize = false, TextBaseline baseline = TextBaseline::fractional);
    float textWidth(std::string_view utf8, Font font, float size);
    void paragraph(Rect bounds, std::string_view utf8, Font font, float size, std::uint32_t argb,
                   TextAlignment alignment = TextAlignment::left);
    void paragraph(Rect bounds, const ParagraphLayout& layout);
    void positionLine(Rect bounds);

private:
    friend class Raster;
    struct State;
    explicit Painter(State& state) : state(state) {}
    float drawText(Rect, std::string_view, Font, float, std::uint32_t, TextAlignment, bool wrap,
                   bool measure = false, float minimumHorizontalScale = 1, bool ellipsize = false,
                   TextBaseline baseline = TextBaseline::fractional);
    void drawPath(std::span<const Point>, float width, std::uint32_t, std::span<const float> dashes);
    void gradient(Rect bounds, Point end, std::uint32_t start, std::uint32_t finish);
    State& state;
};

class Raster {
public:
    struct Pixels {
        std::span<const std::uint8_t> rgba;
        std::size_t stride;
    };

    Raster();
    ~Raster();

    // A failed surface replacement leaves the last complete raster available for presentation.
    bool update(int width, int height, double scale, Rect dirty,
                const std::function<void(Painter&)>& paint, bool failSurfaceCreation = false);
    Rect bounds() const;
    double scale() const;
    // Top-down premultiplied sRGB RGBA8, borrowed until the next update.
    Pixels pixels() const;

    // The returned image owns a copy of this region and may outlive the raster.
    CGImageRef copyImage(Rect region) const;

private:
    struct Storage;
    std::unique_ptr<Storage> storage;
};

}
