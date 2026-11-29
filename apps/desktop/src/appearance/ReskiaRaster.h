#pragma once

#include <functional>
#include <juce_graphics/juce_graphics.h>

namespace desktop {

bool isReskiaRaster(juce::Graphics& graphics);
void paintWithSeparatedReskiaGlyphs(juce::Graphics&, const std::function<void()>&);
void drawReskiaPathShadow(juce::Graphics&, const juce::Path&, const juce::DropShadow&, const char* description);
bool appKitReskiaFrameRequested();
// Reports each visible drawing destination once when the integration trace is enabled.
void traceReskiaPaint(juce::Graphics& graphics, const char* description, bool composedImage = false);
std::unique_ptr<juce::LowLevelGraphicsContext> createReskiaFrameContext(
    const juce::Image& image, juce::Point<int> origin, const juce::RectangleList<int>& clip,
    const char*& failure, std::function<void(const char*)> paintFailed);

const char* rasteriseReskiaImage(juce::Image& image, juce::Rectangle<int> bounds, float scale,
                                const std::function<void(juce::Graphics&)>& paint);

// A null result means the visible region was composed successfully (or was empty).
// Otherwise the caller can repaint that region with its original JUCE painter.
const char* renderReskiaRaster(juce::Graphics& output, juce::Rectangle<int> bounds,
                              const std::function<void(juce::Graphics&)>& paint,
                              double* compositeMilliseconds = nullptr);

template <typename Painter>
void paintWithOptionalReskia(juce::Graphics& output, juce::Rectangle<int> bounds, const char* environmentFlag,
                             const char* description, const Painter& paint) {
    static const bool enabled = juce::SystemStats::getEnvironmentVariable(environmentFlag, {}) == "1";
    if (enabled && isReskiaRaster(output)) {
        const juce::Graphics::ScopedSaveState clipped(output);
        if (output.reduceClipRegion(bounds)) {
            traceReskiaPaint(output, description);
            paint(output);
        }
        return;
    }
    if (enabled && !output.isVectorDevice() && output.clipRegionIntersects(bounds)) {
        static bool reported = false;
        static const char* previousFailure = nullptr;
        const auto* failure = renderReskiaRaster(output, bounds, paint);
        if (!reported || failure != previousFailure) {
            const auto status = failure ? juce::String(": using JUCE after Reskia failure: ") + failure
                                        : juce::String(": Reskia CPU raster");
            juce::Logger::writeToLog(juce::String(description) + status);
            reported = true;
            previousFailure = failure;
        }
        if (failure == nullptr) {
            traceReskiaPaint(output, description, true);
            return;
        }
        traceReskiaPaint(output, description);
    }
    paint(output);
}

template <typename Painter>
void paintClassicControl(juce::Graphics& output, juce::Rectangle<int> bounds,
                         const char* description, const Painter& paint) {
#if PRODUCER_DESKTOP_RESKIA
    paintWithOptionalReskia(output, bounds, "PRODUCER_RESKIA_CONTROLS", description, paint);
#else
    juce::ignoreUnused(bounds, description);
    paint(output);
#endif
}

template <typename Painter>
void paintEditorRegion(juce::Graphics& output, juce::Rectangle<int> bounds,
                       const char* description, const Painter& paint) {
#if PRODUCER_DESKTOP_RESKIA
    paintWithOptionalReskia(output, bounds, "PRODUCER_RESKIA_EDITORS", description, paint);
#else
    juce::ignoreUnused(bounds, description);
    paint(output);
#endif
}

}
