#include "ReskiaRaster.h"

#include <capi/sk_canvas.h>
#include <capi/sk_gradient_shader.h>
#include <capi/sk_image.h>
#include <capi/sk_images.h>
#include <capi/sk_image_info.h>
#include <capi/sk_mask_filter.h>
#include <capi/sk_matrix.h>
#include <capi/sk_paint.h>
#include <capi/sk_path.h>
#include <capi/sk_path_builder.h>
#include <capi/sk_pixmap.h>
#include <capi/sk_rect.h>
#include <capi/sk_sampling_options.h>
#include <capi/sk_surface.h>
#include <capi/sk_surfaces.h>
#include <include/core/SkAlphaType.h>
#include <include/core/SkBlendMode.h>
#include <include/core/SkBlurTypes.h>
#include <include/core/SkClipOp.h>
#include <include/core/SkColorType.h>
#include <include/core/SkPathTypes.h>
#include <include/core/SkPoint.h>
#include <include/core/SkTileMode.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace desktop {
namespace {

static_assert(juce::PixelARGB::indexB == 0 && juce::PixelARGB::indexG == 1
              && juce::PixelARGB::indexR == 2 && juce::PixelARGB::indexA == 3);

template <typename T, void (*Delete)(T*)>
using SkiaPtr = std::unique_ptr<T, decltype(Delete)>;

sk_matrix_t makeMatrix(const juce::AffineTransform& transform) {
    return SkMatrix_MakeAll(transform.mat00, transform.mat01, transform.mat02,
                            transform.mat10, transform.mat11, transform.mat12, 0, 0, 1);
}

SkiaPtr<reskia_pixmap_t, SkPixmap_delete> makePixmap(const juce::Image::BitmapData& pixels) {
    const auto info = SkImageInfo_Make(pixels.width, pixels.height, kBGRA_8888_SkColorType, kPremul_SkAlphaType);
    const juce::ScopeGuard releaseInfo{[&] { static_sk_image_info_delete(info); }};
    return {SkPixmap_newWithImageInfoAddressAndRowBytes(
        static_cast<reskia_image_info_t*>(static_sk_image_info_get_ptr(info)), pixels.data,
        static_cast<std::size_t>(pixels.lineStride)), SkPixmap_delete};
}

sk_path_t makePath(const juce::Path& path, const juce::AffineTransform& transform) {
    const auto fillType = static_cast<int>(path.isUsingNonZeroWinding()
        ? SkPathFillType::kWinding : SkPathFillType::kEvenOdd);
    // Build the contour once. The SkPath editing calls in this Reskia release
    // rebuild the path for each verb, which is expensive for keyboard labels.
    SkiaPtr<reskia_path_builder_t, SkPathBuilder_delete> builder(
        SkPathBuilder_newWithFillType(fillType), SkPathBuilder_delete);
    if (!builder)
        return 0;
    for (juce::Path::Iterator iterator(path); iterator.next();) {
        switch (iterator.elementType) {
            case juce::Path::Iterator::startNewSubPath:
                transform.transformPoint(iterator.x1, iterator.y1);
                SkPathBuilder_moveToPoint(builder.get(), iterator.x1, iterator.y1);
                break;
            case juce::Path::Iterator::lineTo:
                transform.transformPoint(iterator.x1, iterator.y1);
                SkPathBuilder_lineToPoint(builder.get(), iterator.x1, iterator.y1);
                break;
            case juce::Path::Iterator::quadraticTo:
                transform.transformPoints(iterator.x1, iterator.y1, iterator.x2, iterator.y2);
                SkPathBuilder_quadToCoordinates(builder.get(), iterator.x1, iterator.y1, iterator.x2, iterator.y2);
                break;
            case juce::Path::Iterator::cubicTo:
                transform.transformPoints(iterator.x1, iterator.y1, iterator.x2, iterator.y2,
                                          iterator.x3, iterator.y3);
                SkPathBuilder_cubicToCoordinates(builder.get(), iterator.x1, iterator.y1, iterator.x2, iterator.y2,
                                                 iterator.x3, iterator.y3);
                break;
            case juce::Path::Iterator::closePath:
                SkPathBuilder_close(builder.get());
                break;
        }
    }
    return SkPathBuilder_detach(builder.get());
}

bool forceSurfaceFailure() {
    static const bool enabled =
        juce::SystemStats::getEnvironmentVariable("PRODUCER_RESKIA_TEST_SURFACE_FAILURE", {}) == "1";
    return enabled;
}

class RasterSurface {
public:
    explicit RasterSurface(const juce::Image& image)
        : pixels_(image, juce::Image::BitmapData::writeOnly), surface_(wrap(pixels_)) {}

    ~RasterSurface() { static_sk_surface_delete(surface_); }

    reskia_canvas_t* canvas() const {
        return surface_ ? SkSurface_getCanvas(static_cast<reskia_surface_t*>(static_sk_surface_get_ptr(surface_)))
                        : nullptr;
    }

private:
    static sk_surface_t wrap(const juce::Image::BitmapData& pixels) {
        const auto info = SkImageInfo_Make(pixels.width, pixels.height, kBGRA_8888_SkColorType, kPremul_SkAlphaType);
        const juce::ScopeGuard releaseInfo{[&] { static_sk_image_info_delete(info); }};
        if (!info)
            return {};
        return SkSurfaces_WrapPixels(static_cast<reskia_image_info_t*>(static_sk_image_info_get_ptr(info)),
                                     pixels.data, static_cast<std::size_t>(pixels.lineStride), nullptr);
    }

    const juce::Image::BitmapData pixels_;
    const sk_surface_t surface_;
};

class RasterContext : public juce::LowLevelGraphicsContext {
public:
    RasterContext(reskia_canvas_t& canvas, float scale)
        : canvas_(&canvas), scale_(scale) {
        if (!paint_ || !rectangle_)
            failure = "could not create Reskia paint or rectangle";
    }

    bool isVectorDevice() const override { return false; }
    void setOrigin(juce::Point<int> offset) override {
        SkCanvas_translate(canvas_, static_cast<float>(offset.x), static_cast<float>(offset.y));
    }
    void addTransform(const juce::AffineTransform& transform) override {
        const auto matrix = makeMatrix(transform);
        if (!matrix) {
            failure = "could not create a Reskia transform";
            return;
        }
        SkCanvas_concatMatrix(canvas_, static_cast<reskia_matrix_t*>(static_sk_matrix_get_ptr(matrix)));
        static_sk_matrix_delete(matrix);
    }
    float getPhysicalPixelScaleFactor() const override { return scale_; }

    bool clipToRectangle(const juce::Rectangle<int>& rectangle) override {
        if (auto* skRect = setRectangle(rectangle.toFloat()))
            SkCanvas_clipRect(canvas_, skRect, false);
        return !isClipEmpty();
    }
    bool clipToRectangleList(const juce::RectangleList<int>& rectangles) override {
        if (rectangles.isEmpty())
            return clipToRectangle({});
        juce::Path path;
        for (const auto& rectangle : rectangles)
            path.addRectangle(rectangle);
        clipToPath(path, {});
        return !isClipEmpty();
    }
    void excludeClipRectangle(const juce::Rectangle<int>& rectangle) override {
        if (auto* skRect = setRectangle(rectangle.toFloat()))
            SkCanvas_clipRectWithOp(canvas_, skRect, differenceClip);
    }
    void clipToPath(const juce::Path& path, const juce::AffineTransform& transform) override {
        const auto clip = makePath(path, transform);
        const juce::ScopeGuard releaseClip{[&] { static_sk_path_delete(clip); }};
        auto* clipPath = static_cast<reskia_path_t*>(static_sk_path_get_ptr(clip));
        if (!clipPath) {
            failure = "could not create a Reskia clip path";
            return;
        }
        SkCanvas_clipPath(canvas_, clipPath, true);
    }
    void clipToImageAlpha(const juce::Image& image, const juce::AffineTransform& transform) override {
        if (failure)
            return;
        if (!image.isValid() || transform.isSingularity()) {
            clipToRectangle({});
            return;
        }
        const auto bounds = image.getBounds().toFloat().transformedBy(transform).getSmallestIntegerContainer();
        if (!clipToRectangle(bounds))
            return;

        // The canvas retains the clip shader beyond the lifetime of BitmapData.
        const auto argb = image.convertedToFormat(juce::Image::ARGB);
        const juce::Image::BitmapData pixels(argb, juce::Image::BitmapData::readOnly);
        const auto pixmap = makePixmap(pixels);
        const auto bitmap = SkImages_RasterFromPixmapCopy(pixmap.get());
        const juce::ScopeGuard releaseImage{[&] { static_sk_image_delete(bitmap); }};
        const auto matrix = makeMatrix(transform);
        const juce::ScopeGuard releaseMatrix{[&] { static_sk_matrix_delete(matrix); }};
        SkiaPtr<reskia_sampling_options_t, SkSamplingOptions_delete> sampling(
            SkSamplingOptions_newWithFilterMode(state_.interpolation == juce::Graphics::lowResamplingQuality ? 0 : 1),
            SkSamplingOptions_delete);
        if (!bitmap || !matrix || !sampling) {
            failure = "could not create a Reskia alpha clip";
            return;
        }
        const auto decal = static_cast<int>(SkTileMode::kDecal);
        const auto shader = SkImage_makeShader(
            static_cast<reskia_image_t*>(static_sk_image_get_ptr(bitmap)), decal, decal,
            sampling.get(), static_cast<reskia_matrix_t*>(static_sk_matrix_get_ptr(matrix)));
        if (!shader) {
            failure = "could not create a Reskia alpha clip shader";
            return;
        }
        SkCanvas_clipShader(canvas_, shader, static_cast<int>(SkClipOp::kIntersect));
        static_sk_shader_delete(shader);
    }
    bool clipRegionIntersects(const juce::Rectangle<int>& rectangle) override {
        return getClipBounds().intersects(rectangle);
    }
    juce::Rectangle<int> getClipBounds() const override {
        auto* rectangle = static_cast<reskia_rect_t*>(static_sk_rect_get_ptr(rectangle_));
        if (!rectangle || !SkCanvas_getLocalClipBoundsInto(canvas_, rectangle))
            return {};
        return juce::Rectangle<float>::leftTopRightBottom(SkRect_left(rectangle), SkRect_top(rectangle),
            SkRect_right(rectangle), SkRect_bottom(rectangle)).getSmallestIntegerContainer();
    }
    bool isClipEmpty() const override { return SkCanvas_isClipEmpty(canvas_); }

    void saveState() override {
        saved_.push_back(state_);
        SkCanvas_save(canvas_);
    }
    void restoreState() override {
        SkCanvas_restore(canvas_);
        state_ = std::move(saved_.back());
        saved_.pop_back();
        updatePaint();
    }
    void beginTransparencyLayer(float opacity) override {
        saved_.push_back(state_);
        SkCanvas_saveLayerAlphaf(canvas_, nullptr, opacity);
    }
    void endTransparencyLayer() override { restoreState(); }

    void setFill(const juce::FillType& fill) override {
        state_.fill = fill;
        updatePaint();
    }
    void setOpacity(float opacity) override {
        state_.fill.setOpacity(opacity);
        SkPaint_setAlphaf(paint_.get(), opacity);
    }
    void setImageBlendMode(juce::BlendMode mode) override {
        if (mode != juce::BlendMode::sourceOver)
            failure = "image blend mode";
    }
    void setInterpolationQuality(juce::Graphics::ResamplingQuality quality) override {
        state_.interpolation = quality;
    }

    void fillRect(const juce::Rectangle<int>& rectangle, bool replace) override {
        if (replace)
            SkPaint_setBlendMode(paint_.get(), static_cast<int>(SkBlendMode::kSrc));
        drawRectangle(rectangle.toFloat(), false);
        if (replace)
            SkPaint_setBlendMode(paint_.get(), static_cast<int>(SkBlendMode::kSrcOver));
    }
    void fillRect(const juce::Rectangle<float>& rectangle) override {
        drawRectangle(rectangle, true);
    }
    void fillRectList(const juce::RectangleList<float>& rectangles) override {
        for (const auto& rectangle : rectangles)
            fillRect(rectangle);
    }
    void fillPath(const juce::Path& path, const juce::AffineTransform& transform) override {
        if (failure || path.isEmpty())
            return;
        const auto outline = makePath(path, transform);
        const juce::ScopeGuard releaseOutline{[&] { static_sk_path_delete(outline); }};
        auto* outlinePath = static_cast<reskia_path_t*>(static_sk_path_get_ptr(outline));
        if (!outlinePath) {
            failure = "could not create a Reskia path";
            return;
        }
        SkPaint_setAntiAlias(paint_.get(), true);
        SkCanvas_drawPath(canvas_, outlinePath, paint_.get());
    }

    void drawPathShadow(const juce::Path& path, const juce::DropShadow& shadow) {
        if (failure || path.isEmpty())
            return;

        const auto padding = shadow.radius + 1;
        const auto area = (path.getBounds().getSmallestIntegerContainer() + shadow.offset).expanded(padding);
        if (!clipRegionIntersects(area))
            return;

        const auto outline = makePath(path, juce::AffineTransform::translation(shadow.offset.toFloat()));
        const juce::ScopeGuard releaseOutline{[&] { static_sk_path_delete(outline); }};
        auto* outlinePath = static_cast<reskia_path_t*>(static_sk_path_get_ptr(outline));
        SkiaPtr<reskia_paint_t, SkPaint_delete> shadowPaint(SkPaint_new(), SkPaint_delete);
        // The classic shadow applies 2 * radius three-pixel box passes on each axis.
        const auto sigma = std::sqrt(4.0f * static_cast<float>(shadow.radius) / 3.0f);
        const auto blur = SkMaskFilter_MakeBlur(kNormal_SkBlurStyle, sigma, true);
        const juce::ScopeGuard releaseBlur{[&] { static_sk_mask_filter_delete(blur); }};
        if (!outlinePath || !shadowPaint || !blur) {
            failure = "could not create a Reskia path shadow";
            return;
        }

        SkPaint_setColor(shadowPaint.get(), shadow.colour.getARGB());
        SkPaint_setAntiAlias(shadowPaint.get(), true);
        SkPaint_setMaskFilter(shadowPaint.get(), blur);
        SkCanvas_save(canvas_);
        if (clipToRectangle(area))
            SkCanvas_drawPath(canvas_, outlinePath, shadowPaint.get());
        SkCanvas_restore(canvas_);
    }

    void drawImage(const juce::Image& image, const juce::AffineTransform& transform) override {
        if (failure || !image.isValid())
            return;
        const auto argb = image.convertedToFormat(juce::Image::ARGB);
        const juce::Image::BitmapData pixels(argb, juce::Image::BitmapData::readOnly);
        const auto pixmap = makePixmap(pixels);
        const auto bitmap = SkImages_RasterFromPixmap(pixmap.get(), nullptr, nullptr);
        if (!bitmap) {
            failure = "could not wrap a JUCE bitmap";
            return;
        }
        const juce::ScopeGuard releaseImage{[&] { static_sk_image_delete(bitmap); }};
        const auto destination = SkRect_MakeWH(static_cast<float>(pixels.width), static_cast<float>(pixels.height));
        const juce::ScopeGuard releaseRect{[&] { static_sk_rect_delete(destination); }};
        SkiaPtr<reskia_paint_t, SkPaint_delete> imagePaint(SkPaint_new(), SkPaint_delete);
        if (!destination || !imagePaint) {
            failure = "could not create a Reskia image destination";
            return;
        }
        SkPaint_setAlphaf(imagePaint.get(), state_.fill.getOpacity());
        SkiaPtr<reskia_sampling_options_t, SkSamplingOptions_delete> sampling(
            SkSamplingOptions_newWithFilterMode(state_.interpolation == juce::Graphics::lowResamplingQuality ? 0 : 1),
            SkSamplingOptions_delete);
        if (!sampling) {
            failure = "could not create Reskia image sampling options";
            return;
        }
        SkCanvas_save(canvas_);
        addTransform(transform);
        SkCanvas_drawImageRect(canvas_, bitmap, static_cast<reskia_rect_t*>(static_sk_rect_get_ptr(destination)),
                               sampling.get(), imagePaint.get());
        SkCanvas_restore(canvas_);
    }
    void drawLine(const juce::Line<float>& line) override {
        drawLineWithThickness(line, 1);
    }

    void setFont(const juce::Font& font) override { state_.font = font; }
    const juce::Font& getFont() override { return state_.font; }
    void drawGlyphs(juce::Span<const std::uint16_t> glyphs, juce::Span<const juce::Point<float>> positions,
                    const juce::AffineTransform& transform) override {
        if (failure)
            return;
        auto face = state_.font.getTypefacePtr();
        if (!face)
            return;
        const auto height = state_.font.getHeightInPoints();
        const auto scale = juce::AffineTransform::scale(height * state_.font.getHorizontalScale(), height);
        if (separateGlyphs_ && drawSeparatedGlyphs(*face, glyphs, positions, scale, transform))
            return;

        juce::Path text;
        for (std::size_t i = 0; i < glyphs.size(); ++i) {
            juce::Path outline;
            face->getOutlineForGlyph(glyphs[i], outline);
            text.addPath(outline, scale.translated(positions[i].x, positions[i].y));
        }
        fillPath(text, transform);
    }

    void paintWithSeparatedGlyphs(const std::function<void()>& paint) {
        const juce::ScopedValueSetter separate(separateGlyphs_, true);
        paint();
    }

    std::unique_ptr<juce::ImageType> getPreferredImageTypeForTemporaryImages() const override {
        return std::make_unique<juce::SoftwareImageType>();
    }
    juce::uint64 getFrameId() const override { return 0; }

    const char* failure = nullptr;

private:
    bool drawSeparatedGlyphs(juce::Typeface& face, juce::Span<const std::uint16_t> glyphs,
                             juce::Span<const juce::Point<float>> positions,
                             const juce::AffineTransform& scale, const juce::AffineTransform& transform) {
        const auto matrix = SkCanvas_getTotalMatrix(canvas_);
        const juce::ScopeGuard releaseMatrix{[&] { static_sk_matrix_delete(matrix); }};
        auto* native = static_cast<reskia_matrix_t*>(static_sk_matrix_get_ptr(matrix));
        if (!native || !SkMatrix_isScaleTranslate(native) || !SkMatrix_isFinite(native))
            return false;
        const auto scaleX = std::abs(SkMatrix_getScaleX(native));
        if (scaleX <= 0.0f)
            return false;

        struct Outline {
            juce::Path path;
            float leftmostRemaining, right;
        };
        std::vector<Outline> outlines;
        outlines.reserve(glyphs.size());
        for (std::size_t i = 0; i < glyphs.size(); ++i) {
            juce::Path glyph;
            face.getOutlineForGlyph(glyphs[i], glyph);
            if (glyph.isEmpty())
                continue;
            glyph.applyTransform(scale.translated(positions[i].x, positions[i].y));
            const auto bounds = glyph.getBoundsTransformed(transform);
            outlines.push_back({std::move(glyph), bounds.getX(), bounds.getRight()});
        }
        for (auto i = outlines.size(); i > 1; --i)
            outlines[i - 2].leftmostRemaining = std::min(outlines[i - 2].leftmostRemaining,
                                                       outlines[i - 1].leftmostRemaining);

        // Keep overlapping contours together and split only across a clear device pixel.
        const auto pixel = 1.0f / scaleX;
        juce::Path text;
        for (std::size_t first = 0; first < outlines.size() && !failure;) {
            auto right = outlines[first].right;
            auto end = first;
            do {
                right = std::max(right, outlines[end].right);
                text.addPath(outlines[end].path);
                ++end;
            } while (end < outlines.size() && outlines[end].leftmostRemaining < right + pixel);
            fillPath(text, transform);
            text.clear();
            first = end;
        }
        return true;
    }

    // SkClipOp::kDifference is zero in the pinned Skia headers.
    static constexpr int differenceClip = 0;

    struct State {
        juce::FillType fill;
        juce::Font font{juce::FontOptions{}};
        juce::Graphics::ResamplingQuality interpolation = juce::Graphics::mediumResamplingQuality;
    };
    bool separateGlyphs_ = false;

    reskia_rect_t* setRectangle(const juce::Rectangle<float>& rectangle) const {
        auto* skRect = static_cast<reskia_rect_t*>(static_sk_rect_get_ptr(rectangle_));
        if (skRect)
            SkRect_setXYWH(skRect, rectangle.getX(), rectangle.getY(), rectangle.getWidth(), rectangle.getHeight());
        return skRect;
    }
    void drawRectangle(const juce::Rectangle<float>& rectangle, bool antialias) {
        if (failure || rectangle.isEmpty())
            return;
        setRectangle(rectangle);
        SkPaint_setAntiAlias(paint_.get(), antialias);
        SkCanvas_drawRect(canvas_, rectangle_, paint_.get());
    }
    void updateTiledPaint() {
        const auto argb = state_.fill.image.convertedToFormat(juce::Image::ARGB);
        const juce::Image::BitmapData pixels(argb, juce::Image::BitmapData::readOnly);
        const auto pixmap = makePixmap(pixels);
        const auto bitmap = SkImages_RasterFromPixmapCopy(pixmap.get());
        const juce::ScopeGuard releaseImage{[&] { static_sk_image_delete(bitmap); }};
        const auto matrix = makeMatrix(state_.fill.transform);
        const juce::ScopeGuard releaseMatrix{[&] { static_sk_matrix_delete(matrix); }};
        // The classic tracks use a logical-pixel pattern, including on Retina.
        SkiaPtr<reskia_sampling_options_t, SkSamplingOptions_delete> sampling(
            SkSamplingOptions_newWithFilterMode(0), SkSamplingOptions_delete);
        if (!bitmap || !matrix || !sampling) {
            failure = "could not create a Reskia tile";
            return;
        }
        const auto repeat = static_cast<int>(SkTileMode::kRepeat);
        const auto shader = SkImage_makeShader(
            static_cast<reskia_image_t*>(static_sk_image_get_ptr(bitmap)), repeat, repeat,
            sampling.get(), static_cast<reskia_matrix_t*>(static_sk_matrix_get_ptr(matrix)));
        if (!shader) {
            failure = "could not create a Reskia tile shader";
            return;
        }
        SkPaint_setShader(paint_.get(), shader);
        static_sk_shader_delete(shader);
    }
    void updatePaint() {
        if (failure)
            return;
        SkPaint_setShader(paint_.get(), 0);
        SkPaint_setColor(paint_.get(), state_.fill.colour.getARGB());
        const auto* gradient = state_.fill.gradient.get();
        if (!gradient) {
            if (state_.fill.isTiledImage())
                updateTiledPaint();
            return;
        }
        const auto start = gradient->point1.transformedBy(state_.fill.transform);
        const auto end = gradient->point2.transformedBy(state_.fill.transform);
        const SkPoint points[] = {{start.x, start.y}, {end.x, end.y}};
        std::vector<reskia_color_t> colours;
        std::vector<float> stops;
        for (int i = 0; i < gradient->getNumColours(); ++i) {
            colours.push_back(gradient->getColour(i).getARGB());
            stops.push_back(static_cast<float>(gradient->getColourPosition(i)));
        }
        const auto tile = static_cast<int>(SkTileMode::kClamp);
        const auto shader = gradient->isRadial
            ? SkGradientShader_MakeRadial(reinterpret_cast<const reskia_point_t*>(points), start.getDistanceFrom(end),
                colours.data(), stops.data(), gradient->getNumColours(), tile, 0, nullptr)
            : SkGradientShader_MakeLinear(reinterpret_cast<const reskia_point_t*>(points),
                colours.data(), stops.data(), gradient->getNumColours(), tile, 0, nullptr);
        if (!shader) {
            failure = "could not create a Reskia gradient";
            return;
        }
        SkPaint_setShader(paint_.get(), shader);
        static_sk_shader_delete(shader);
    }

    reskia_canvas_t* canvas_;
    float scale_;
    SkiaPtr<reskia_paint_t, SkPaint_delete> paint_{SkPaint_new(), SkPaint_delete};
    const sk_rect_t rectangle_ = SkRect_MakeEmpty();
    State state_;
    std::vector<State> saved_;

public:
    ~RasterContext() override { static_sk_rect_delete(rectangle_); }
};

class FrameContext final : public RasterContext {
public:
    FrameContext(reskia_canvas_t& canvas, std::unique_ptr<RasterSurface> surface,
                 std::function<void(const char*)> paintFailed, juce::Rectangle<int> pixelBounds)
        : RasterContext(canvas, 1.0f), canvas_(canvas), surface_(std::move(surface)),
          paintFailed_(std::move(paintFailed)), pixelBounds_(pixelBounds) {}

    ~FrameContext() override {
        if (!painting)
            return;
        if (failure) {
            paintFailed_(failure);
            return;
        }
        static bool reported = false;
        if (!reported) {
            juce::Logger::writeToLog("AppKit frame: Reskia CPU raster in AppKit backing image");
            reported = true;
        }
        static const bool profile =
            juce::SystemStats::getEnvironmentVariable("PRODUCER_APPKIT_RESKIA_PROFILE", {}) == "1";
        if (profile)
            juce::Logger::writeToLog("AppKit frame raster: " + juce::String(pixelBounds_.getWidth()) + "x"
                + juce::String(pixelBounds_.getHeight()) + " px, "
                + juce::String(juce::Time::getMillisecondCounterHiRes() - start_, 3) + " ms");
    }

    float getPhysicalPixelScaleFactor() const override {
        const auto matrix = SkCanvas_getTotalMatrix(&canvas_);
        const juce::ScopeGuard releaseMatrix{[&] { static_sk_matrix_delete(matrix); }};
        if (auto* native = static_cast<reskia_matrix_t*>(static_sk_matrix_get_ptr(matrix)))
            return SkMatrix_getMaxScale(native);
        return 1.0f;
    }

    bool painting = false;

private:
    reskia_canvas_t& canvas_;
    std::unique_ptr<RasterSurface> surface_;
    std::function<void(const char*)> paintFailed_;
    juce::Rectangle<int> pixelBounds_;
    double start_ = juce::Time::getMillisecondCounterHiRes();
};

}

bool isReskiaRaster(juce::Graphics& graphics) {
    return dynamic_cast<RasterContext*>(&graphics.getInternalContext()) != nullptr;
}

void paintWithSeparatedReskiaGlyphs(juce::Graphics& graphics, const std::function<void()>& paint) {
    if (auto* raster = dynamic_cast<RasterContext*>(&graphics.getInternalContext()))
        raster->paintWithSeparatedGlyphs(paint);
    else
        paint();
}

void drawReskiaPathShadow(juce::Graphics& graphics, const juce::Path& path,
                          const juce::DropShadow& shadow, const char* description) {
    auto* raster = dynamic_cast<RasterContext*>(&graphics.getInternalContext());
    if (raster == nullptr)
        return;

    raster->drawPathShadow(path, shadow);
    if (raster->failure == nullptr)
        traceReskiaPaint(graphics, description);
}

void traceReskiaPaint(juce::Graphics& graphics, const char* description, bool composedImage) {
    static const bool enabled =
        juce::SystemStats::getEnvironmentVariable("PRODUCER_RESKIA_TRACE", {}) == "1";
    if (!enabled)
        return;

    const auto* context = &graphics.getInternalContext();
    const char* route;
    if (dynamic_cast<const FrameContext*>(context))
        route = "Reskia in AppKit backing";
    else if (dynamic_cast<const RasterContext*>(context))
        route = "Reskia in offscreen image";
    else
        route = composedImage ? "Reskia image composited by JUCE" : "JUCE drawing";

    static thread_local std::set<std::pair<std::string, std::string>> reported;
    if (reported.emplace(description, route).second)
        juce::Logger::writeToLog(juce::String("Drawing route: ") + description + " — " + route);
}

bool appKitReskiaFrameRequested() {
    static const bool enabled = juce::SystemStats::getEnvironmentVariable("PRODUCER_APPKIT_RESKIA_FRAME", {}) == "1";
    return enabled;
}

std::unique_ptr<juce::LowLevelGraphicsContext> createReskiaFrameContext(
    const juce::Image& image, juce::Point<int> origin, const juce::RectangleList<int>& clip,
    const char*& failure, std::function<void(const char*)> paintFailed) {
    if (forceSurfaceFailure()) {
        failure = "test surface failure";
        return {};
    }
    // Exercise recovery on the next AppKit paint without restarting the application.
    static bool failNextFrame =
        juce::SystemStats::getEnvironmentVariable("PRODUCER_RESKIA_TEST_FRAME_FAILURE_ONCE", {}) == "1";
    if (std::exchange(failNextFrame, false)) {
        failure = "test one-time frame surface failure";
        return {};
    }
    if (!image.isValid() || image.getFormat() != juce::Image::ARGB) {
        failure = "AppKit backing image is not ARGB";
        return {};
    }
    auto surface = std::make_unique<RasterSurface>(image);
    auto* canvas = surface->canvas();
    if (!canvas) {
        failure = "could not wrap the AppKit backing image";
        return {};
    }
    SkCanvas_clearColor(canvas, 0);
    auto context = std::make_unique<FrameContext>(*canvas, std::move(surface), std::move(paintFailed), image.getBounds());
    context->clipToRectangleList(clip);
    context->setOrigin(origin);
    if (context->failure) {
        failure = context->failure;
        return {};
    }
    context->painting = true;
    return context;
}

const char* rasteriseReskiaImage(juce::Image& image, juce::Rectangle<int> bounds, float scale,
                                const std::function<void(juce::Graphics&)>& paint) {
    if (forceSurfaceFailure())
        return "test surface failure";

    const auto deviceBounds = (bounds.toFloat() * scale).getSmallestIntegerContainer();
    juce::SoftwareImageType software;
    image = juce::Image(juce::Image::ARGB, deviceBounds.getWidth(), deviceBounds.getHeight(), false, software);
    if (!image.isValid())
        return "could not allocate a Reskia image";

    {
        const RasterSurface surface(image);
        auto* canvas = surface.canvas();
        if (!canvas)
            return "could not wrap the Reskia pixels";
        SkCanvas_clearColor(canvas, 0);
        SkCanvas_translate(canvas, -static_cast<float>(deviceBounds.getX()), -static_cast<float>(deviceBounds.getY()));
        SkCanvas_scale(canvas, scale, scale);
        RasterContext context(*canvas, scale);
        if (context.failure)
            return context.failure;
        juce::Graphics graphics(context);
        graphics.reduceClipRegion(bounds);
        paint(graphics);
        if (context.failure)
            return context.failure;
    }
    return nullptr;
}

const char* renderReskiaRaster(juce::Graphics& output, juce::Rectangle<int> bounds,
                              const std::function<void(juce::Graphics&)>& paint,
                              double* compositeMilliseconds) {
    bounds = bounds.getIntersection(output.getClipBounds());
    if (bounds.isEmpty())
        return nullptr;
    const auto scale = output.getInternalContext().getPhysicalPixelScaleFactor();
    const auto deviceBounds = (bounds.toFloat() * scale).getSmallestIntegerContainer();
    auto font = output.getCurrentFont();
    juce::Image image;
    if (const auto* failure = rasteriseReskiaImage(image, bounds, scale, [&](juce::Graphics& graphics) {
            graphics.setFont(font);
            paint(graphics);
            font = graphics.getCurrentFont();
        })) return failure;
    output.setFont(font);

    const auto start = compositeMilliseconds ? juce::Time::getMillisecondCounterHiRes() : 0.0;
    {
        const juce::Graphics::ScopedSaveState saved(output);
        output.reduceClipRegion(bounds);
        output.setOpacity(1);
        output.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
        output.drawImage(image, deviceBounds.toFloat() / scale);
    }
    if (compositeMilliseconds)
        *compositeMilliseconds += juce::Time::getMillisecondCounterHiRes() - start;
    return nullptr;
}

}
