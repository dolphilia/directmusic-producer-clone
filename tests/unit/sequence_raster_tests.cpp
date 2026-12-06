#include "SequenceRaster.h"
#include "SequenceScene.h"
#include "ClassicButtonPaint.h"
#include "ProgressPaint.h"
#include "PropertyFrame.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <utility>

using namespace desktop::sequence;

namespace {
using Pixel = std::array<std::uint8_t, 4>;

Pixel pixel(CGImageRef image, int x, int y) {
    const auto data = CGDataProviderCopyData(CGImageGetDataProvider(image));
    Pixel result;
    CFDataGetBytes(data, CFRangeMake(y * CGImageGetBytesPerRow(image) + x * 4, result.size()), result.data());
    CFRelease(data);
    return result;
}

bool verify(double scale) {
    Raster raster;
    bool painted = false;
    const auto paint = [&](Painter& painter) {
        painter.fill({0, 0, 32, 20}, 0xffffffff);
        painter.fill({12, 4, 5, 4}, 0xff336699);
        painter.fill({12, 4, 3, 4}, 0x80000000);
        painter.positionLine({12, 0, 1, 20});
        painter.verticalGradient({0, 0, 4, 20}, 0xffc0c0c0, 0xffffffff);
        painted = painter.text({0, 1, 12, 16}, "C5", Font::pitch, 8, 0xff000000) > 1
            && painter.text({20, 1, 12, 16}, "拍", Font::caption, 8, 0xff000000) > 1;
    };
    if (raster.update(32, 20, scale, {0, 0, 32, 20}, paint, true) || !raster.bounds().empty())
        return false;
    if (!raster.update(32, 20, scale, {0, 0, 32, 20}, paint) || !painted)
        return false;
    auto original = raster.copyImage(raster.bounds());
    if (!original)
        return false;
    const auto column = static_cast<int>(12 * scale);
    const auto row = static_cast<int>(5 * scale);
    const auto before = pixel(original, column, row);
    const bool geometry = CGImageGetWidth(original) == 32 * scale
        && before == Pixel{25, 204, 179, 255}
        && pixel(original, static_cast<int>(16 * scale), row) == Pixel{51, 102, 153, 255};
    const auto replace = [](Painter& painter) { painter.fill({0, 0, 32, 24}, 0xffabc123); };
    const auto resizeFailed = !raster.update(32, 24, scale, {0, 0, 32, 24}, replace, true);
    const auto kept = raster.bounds().height == 20;
    const auto updated = raster.update(32, 20, scale, {12, 5, 1, 1}, replace);
    auto changed = raster.copyImage(raster.bounds());
    auto crop = raster.copyImage({12, 5, 1, 1});
    const bool partial = changed && crop && CGImageGetWidth(crop) == scale
        && pixel(crop, 0, 0) == Pixel{171, 193, 35, 255}
        && pixel(changed, column + static_cast<int>(scale), row)
           == pixel(original, column + static_cast<int>(scale), row)
        && pixel(changed, column, row - 1) == pixel(original, column, row - 1);
    if (crop)
        CGImageRelease(crop);
    if (changed)
        CGImageRelease(changed);
    const auto recovered = raster.update(32, 24, scale, {0, 0, 1, 1}, replace);
    const bool lifetime = pixel(original, column, row) == before;
    CGImageRelease(original);
    return geometry && resizeFailed && kept && updated && partial && recovered
        && raster.bounds().height == 24 && lifetime;
}

bool verifySequencePreview() {
    Scene scene;
    scene.positionLine = {11, 0, 1, 24};
    scene.insertion = {13, 7, 4, 2};
    Part part;
    part.keyboard = part.keyboardClip = {0, 0, 6, 24};
    part.keys = {{{{0, 0, 6, 12}, false}, false, 0, {}},
                 {{{0, 12, 6, 12}, true}, false, 0, {}}};
    Score score{};
    score.area = score.grid = {6, 0, 26, 24};
    score.leadInEnd = score.grid.x;
    score.extensionStart = score.grid.right();
    score.visibleRegions.push_back(score.area);
    score.pitches = {{{6, 0, 26, 12}, false}, {{6, 12, 26, 12}, true}};
    part.score = score;
    scene.parts.push_back(part);
    Raster raster;
    const auto paint = [&](Painter& painter) { paintScene(painter, scene); };
    const desktop::sequence::Rect whole{0, 0, 32, 24};
    if (!raster.update(32, 24, 1, whole, paint))
        return false;
    const auto white = raster.copyImage(whole);
    scene.insertion.y = 16;
    scene.parts.front().keys[1].pressed = true;
    const auto partial = raster.update(32, 24, 1, {0, 7, 17, 12}, paint);
    const auto sharp = raster.copyImage(whole);
    if (!white || !sharp) {
        if (white) CGImageRelease(white);
        if (sharp) CGImageRelease(sharp);
        return false;
    }
    const bool sameColumn = pixel(white, 11, 8) == pixel(sharp, 11, 8)
        && pixel(white, 11, 16) == pixel(sharp, 11, 16);
    const bool moved = pixel(white, 13, 8) == Pixel{127, 127, 127, 255}
        && pixel(sharp, 13, 8) == Pixel{255, 255, 255, 255}
        && pixel(sharp, 13, 16) == Pixel{115, 115, 115, 255}
        && pixel(sharp, 12, 16) == Pixel{230, 230, 230, 255}
        && pixel(sharp, 17, 16) == Pixel{230, 230, 230, 255}
        && pixel(sharp, 2, 16) == Pixel{134, 167, 218, 255};
    CGImageRelease(white);
    CGImageRelease(sharp);
    return partial && sameColumn && moved;
}

bool verifyPropertyFaces() {
    Raster raster;
    const desktop::sequence::Rect region{0, 0, 32, 16};
    const auto paint = [](Painter& painter) {
        desktop::paintPropertyNumberBevel(painter, {0, 0, 16, 16}, true);
        desktop::paintPropertySpin(painter, {16, 0, 16, 8}, true, true, false);
        desktop::paintPropertySpin(painter, {16, 8, 16, 8}, false, false, true);
    };
    if (!raster.update(32, 16, 1, region, paint))
        return false;
    const auto image = raster.copyImage(region);
    if (!image)
        return false;
    const bool verified = pixel(image, 0, 2) == Pixel{115, 115, 115, 255}
        && pixel(image, 1, 2) == Pixel{255, 255, 255, 255}
        && pixel(image, 16, 2) == Pixel{255, 255, 255, 255}
        && pixel(image, 16, 10) == Pixel{128, 128, 128, 255}
        && pixel(image, 24, 3) == Pixel{32, 32, 32, 255}
        && pixel(image, 23, 11) == Pixel{160, 160, 160, 255};
    CGImageRelease(image);
    return verified;
}

bool verifyMixedPropertyCheck(double scale) {
    Raster raster;
    const desktop::sequence::Rect region{0, 0, 60, 16};
    const auto paint = [](Painter& painter) {
        desktop::paintPropertyCheck(painter, {0, 0, 20, 16}, {}, 11, true, false, false, false);
        desktop::paintPropertyCheck(painter, {20, 0, 20, 16}, {}, 11, true, false, false, false, true);
        desktop::paintPropertyCheck(painter, {40, 0, 20, 16}, {}, 11, true, true, false, false);
    };
    if (!raster.update(60, 16, scale, region, paint)) return false;
    const auto image = raster.copyImage(region);
    if (!image) return false;
    const auto darkestCheckPixel = [&](int left) {
        std::uint8_t darkest = 255;
        for (int y = static_cast<int>(4 * scale); y < static_cast<int>(12 * scale); ++y)
            for (int x = static_cast<int>((left + 6) * scale); x < static_cast<int>((left + 14) * scale); ++x)
                darkest = std::min(darkest, pixel(image, x, y)[0]);
        return darkest;
    };
    const auto unchecked = darkestCheckPixel(0);
    const auto mixed = darkestCheckPixel(20);
    const auto checked = darkestCheckPixel(40);
    CGImageRelease(image);
    return unchecked == 255 && mixed < unchecked && checked < mixed;
}

bool verifyProgress() {
    Raster raster;
    const desktop::sequence::Rect region{0, 0, 40, 16};
    const Pixel background{239, 239, 239, 255};
    const Pixel fill{0, 0, 128, 255};
    desktop::ProgressPaint state{0.5};
    const auto paint = [&](Painter& painter) { desktop::paintClassicProgress(painter, region, state, {}); };
    if (!raster.update(40, 16, 2, region, paint))
        return false;
    const auto determinate = raster.copyImage(region);
    if (!determinate)
        return false;
    const bool half = pixel(determinate, 39, 8) == fill && pixel(determinate, 40, 8) == background;
    CGImageRelease(determinate);
    state.fraction = -1;
    state.animationStep = 2;
    if (!raster.update(40, 16, 2, region, paint))
        return false;
    const auto indeterminate = raster.copyImage(region);
    if (!indeterminate)
        return false;
    const bool stripes = pixel(indeterminate, 7, 8) == background && pixel(indeterminate, 8, 8) == fill
        && pixel(indeterminate, 19, 8) == fill && pixel(indeterminate, 20, 8) == background;
    CGImageRelease(indeterminate);
    return half && stripes;
}

bool verifyClassicButton() {
    Raster raster;
    const desktop::sequence::Rect bounds{0, 0, 40, 22};
    desktop::ClassicButtonState state;
    state.label = "OK";
    state.preferred = true;
    state.focused = true;
    const auto paint = [&](Painter& painter) { desktop::paintClassicButton(painter, bounds, state); };
    const auto matches = [&](Pixel edge, Pixel bevel, Pixel face) {
        if (!raster.update(40, 22, 2, bounds, paint)) return false;
        const auto image = raster.copyImage(bounds);
        if (!image) return false;
        const bool result = pixel(image, 0, 0) == edge && pixel(image, 2, 2) == bevel
            && pixel(image, 10, 10) == face
            && (!state.focused || pixel(image, 8, 6) == Pixel{0, 0, 0, 255});
        CGImageRelease(image);
        return result;
    };
    const Pixel preferred{32, 32, 32, 255};
    const Pixel white{255, 255, 255, 255};
    if (!matches(preferred, white, {237, 237, 237, 255})) return false;
    state.hovered = true;
    if (!matches(preferred, white, {245, 245, 245, 255})) return false;
    state.pressed = true;
    if (!matches(preferred, {119, 119, 119, 255}, {218, 218, 218, 255})) return false;
    state.enabled = state.pressed = state.focused = false;
    return matches({160, 160, 160, 255}, white, {237, 237, 237, 255});
}

bool verifyControllerLane() {
    Scene scene;
    ControllerLane lane;
    lane.area = lane.grid = lane.clip = {0, 0, 40, 24};
    lane.focused = true;
    ControllerCurve curve;
    curve.edge = {{6, 5}, {30, 9}};
    curve.baseline = 18;
    curve.colour = 0xffff0000;
    curve.selected = true;
    curve.outlineFollowsBaseline = true;
    lane.curves.push_back(std::move(curve));
    scene.controllers.push_back(std::move(lane));
    Raster raster;
    const desktop::sequence::Rect bounds{0, 0, 40, 24};
    const auto paint = [&](Painter& painter) { paintScene(painter, scene); };
    if (!raster.update(40, 24, 2, bounds, paint)) return false;
    auto image = raster.copyImage(bounds);
    if (!image) return false;
    const auto fill = pixel(image, 24, 26);
    const auto handle = pixel(image, 12, 10);
    const bool fillAndHandles = fill == Pixel{255, 0, 0, 255} && handle == Pixel{0, 0, 0, 255};
    CGImageRelease(image);
    scene.positionLine = {12, 0, 1, 24};
    if (!raster.update(40, 24, 2, scene.positionLine, paint)) return false;
    image = raster.copyImage(bounds);
    if (!image) return false;
    const auto position = pixel(image, 24, 26);
    const auto neighbour = pixel(image, 26, 26);
    const bool part = position == Pixel{255, 255, 255, 255} && neighbour == Pixel{255, 0, 0, 255};
    CGImageRelease(image);
    if (!fillAndHandles || !part) {
        std::cerr << "Controller lane fill, handle, position and adjacent pixels";
        for (const auto sample : {fill, handle, position, neighbour})
            for (const auto channel : sample) std::cerr << ' ' << static_cast<int>(channel);
        std::cerr << '\n';
    }
    return fillAndHandles && part;
}

bool verifyTimeSignatureRow() {
    Raster raster;
    const desktop::sequence::Rect bounds{0, 0, 64, 22};
    Scene scene;
    TimingRow row;
    row.area = row.clip = row.grid = bounds;
    row.bottomRule = 2;
    row.selectedCell = {24, 1, 32, 20};
    row.selectedBeats.push_back({31, true, true});
    row.previous = TimingLabel{{-35, 1, 35, 16}, "6/8"};
    row.inherited = TimingLabel{{1, 1, 22, 16}, "6/8", 0xff999999};
    scene.timing.push_back(std::move(row));
    const auto paint = [&](Painter& painter) { paintScene(painter, scene); };
    if (!raster.update(64, 22, 2, bounds, paint)) return false;
    auto image = raster.copyImage(bounds);
    if (!image) return false;
    const auto painted = pixel(image, 3, 6) == Pixel{218, 218, 218, 255}
        && pixel(image, 62, 20) == Pixel{255, 255, 255, 255}
        && pixel(image, 20, 40) == Pixel{0, 0, 0, 255};
    CGImageRelease(image);
    return painted;
}
}

int main() {
    if (verify(1) && verify(2) && verifySequencePreview() && verifyPropertyFaces() && verifyProgress()
        && verifyMixedPropertyCheck(1) && verifyMixedPropertyCheck(2)
        && verifyClassicButton() && verifyControllerLane() && verifyTimeSignatureRow())
        return 0;
    std::cerr << "Sequence raster verification failed\n";
    return 1;
}
