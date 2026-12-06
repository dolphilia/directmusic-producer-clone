#include "WaveformPaint.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace desktop::sequence {
namespace {

constexpr std::uint32_t black = 0xff000000;

void paintChannel(Painter& painter, Rect plot, std::span<const float> pcm, int centre, int amplitude,
                  double framesPerPoint, bool showTools) {
    const auto width = static_cast<int>(plot.width);
    const auto count = pcm.size();
    const auto dirty = plot.intersect(painter.dirty());
    if (dirty.empty()) return;
    const auto begin = std::max(0,static_cast<int>(std::floor(dirty.x - plot.x)) - 2);
    const auto end = std::min(width,static_cast<int>(std::ceil(dirty.right() - plot.x)) + 2);
    painter.fill({plot.x,static_cast<float>(centre),plot.width,1},black);
    if (!showTools && framesPerPoint >= 1) {
        std::vector<Point> line;
        line.reserve(end - begin);
        for (auto x = begin; x < end; ++x) {
            const auto frame = std::min(count - 1,static_cast<std::size_t>(x * framesPerPoint));
            line.push_back({plot.x+x,centre-pcm[frame]*amplitude});
        }
        painter.stroke(line,1,black);
    } else if (count <= static_cast<std::size_t>(width)) {
        std::vector<Point> line;
        line.reserve(count);
        for (std::size_t frame = 0; frame < count; ++frame) {
            const auto x = plot.x + static_cast<float>(frame / framesPerPoint);
            line.push_back({x,centre-pcm[frame]*amplitude});
        }
        painter.stroke(line,1,black);
        if (width / count >= 3)
            for (const auto point : line) painter.ellipse({point.x-1,point.y-1,3,3},black);
    } else {
        for (auto x = begin; x < end; ++x) {
            const auto start = pcm.begin() + std::size_t(x)*count/width;
            const auto stop = pcm.begin() + std::size_t(x+1)*count/width;
            const auto [low,high] = std::minmax_element(start,stop);
            painter.fill({plot.x+x,centre-*high*amplitude,1,(*high-*low)*amplitude + 1},black);
        }
    }
}

}

void paintWaveform(Painter& painter, const Waveform& wave) {
    painter.fill(wave.canvas,0xffeeeeee);
    const auto plot = wave.plot;
    painter.fill(plot,0xffffffff);
    const auto first = wave.firstFrame;
    const auto count = wave.frameCount;
    if (plot.empty() || count == 0 || wave.framesPerPoint <= 0 || first > wave.left.size() ||
        count > wave.left.size() - first ||
        (!wave.right.empty() && (first > wave.right.size() || count > wave.right.size() - first)))
        return;
    const auto end = first + count;
    const auto xAt = [&](std::size_t frame) {
        return plot.x + static_cast<float>((frame-first)/wave.framesPerPoint);
    };
    if (wave.selection) {
        const auto left = std::max(wave.selection->first,first);
        const auto right = std::min(wave.selection->second,end);
        if (left < right) painter.fill({xAt(left),plot.y,xAt(right)-xAt(left),plot.height},0xffff0000);
    }
    const auto n = wave.right.empty() ? 1 : 2;
    const auto height = static_cast<int>(plot.height)/n;
    const auto amplitude = std::max(0,height/2 - 3);
    const auto centre = static_cast<int>(plot.y) + height/2;
    paintChannel(painter,plot,wave.left.subspan(first,count),centre,amplitude,wave.framesPerPoint,wave.showTools);
    if (n == 2)
        paintChannel(painter,plot,wave.right.subspan(first,count),centre+height,amplitude,wave.framesPerPoint,wave.showTools);
    const auto marker = [&](std::size_t frame,std::uint32_t colour) {
        if (frame < first || frame > end) return;
        const auto x = std::min(plot.right()-1,std::floor(xAt(frame)));
        painter.fill({x,plot.y,1,plot.height},colour);
    };
    constexpr std::uint32_t start = 0xff19752d, finish = 0xff193da2;
    if (wave.loop) {
        marker(wave.loop->first,start);
        marker(wave.loop->second,finish);
    } else if (!wave.showTools) {
        const auto edge = [&](std::size_t frame,std::uint32_t colour) {
            if (frame < first || frame > end) return;
            const auto x = std::min(plot.right()-1,xAt(frame));
            constexpr float dashes[]{2,2};
            const Point line[]{{x,0},{x,plot.bottom()}};
            painter.stroke(line,1,colour,dashes);
        };
        edge(0,start);
        edge(wave.left.size(),finish);
    }
    if (wave.insertion) marker(*wave.insertion,wave.insertionColour);
    if (wave.playback) marker(*wave.playback,black);
}

void paintPoolWaveform(Painter& painter, const PoolWaveform& wave) {
    painter.fill(wave.canvas, 0xffefefef);
    const auto plot = wave.plot;
    const auto first = wave.firstFrame;
    if (plot.empty() || first >= wave.samples.size() || wave.framesPerPoint <= 0) return;
    painter.fill(plot, 0xffffffff);

    const auto xAt = [&](std::size_t frame) {
        return plot.x + static_cast<float>((frame - first) / wave.framesPerPoint);
    };
    const auto [begin, end] = wave.selection;
    if (end > begin + 1 && (begin != 0 || end != wave.samples.size()) && end > first) {
        const auto left = xAt(std::max(begin, first));
        const auto right = std::min(plot.right(), xAt(end));
        painter.fill({left, plot.y, right - left, plot.height}, 0xffc4d7ef, true);
    }

    const auto height = static_cast<int>(plot.height);
    const auto centre = plot.y + height / 2;
    const auto amplitude = std::max(0, height * 2 / 5 - 2);
    painter.fill({plot.x, centre, plot.width, 1}, 0xffa0a0a0);
    std::vector<Point> trace;
    const auto stride = static_cast<std::size_t>(std::max(1.0, wave.framesPerPoint));
    for (auto frame = first; frame < wave.samples.size() && xAt(frame) < plot.right(); frame += stride)
        trace.push_back({xAt(frame), centre - wave.samples[frame] * amplitude});
    painter.stroke(trace, 1, black);

    const auto marker = [&](std::size_t frame, std::uint32_t colour, bool dashed) {
        if (frame < first || xAt(frame) > plot.right()) return;
        const auto x = std::min(wave.canvas.right() - 1, std::floor(xAt(frame)));
        if (dashed) {
            constexpr float dashes[]{2, 2};
            const Point line[]{{x + 0.5f, plot.y}, {x + 0.5f, plot.bottom()}};
            painter.stroke(line, 1, colour, dashes);
        } else {
            painter.fill({x, plot.y, 1, plot.height}, colour);
        }
    };
    if (wave.loop) {
        marker(wave.loop->first, 0xff00853f, false);
        marker(wave.loop->second - 1, 0xff193da2, false);
    } else {
        marker(0, 0xff19752d, true);
        marker(wave.samples.size(), 0xff193da2, true);
    }
}

}
