#pragma once

#include "SequenceRaster.h"

#include <cstddef>
#include <optional>
#include <utility>

namespace desktop::sequence {

struct Waveform {
    Rect canvas;
    Rect plot;
    double framesPerPoint;
    std::size_t firstFrame;
    std::size_t frameCount;
    std::span<const float> left;
    std::span<const float> right;
    bool showTools;
    std::optional<std::pair<std::size_t,std::size_t>> selection;
    std::optional<std::pair<std::size_t,std::size_t>> loop;
    std::optional<std::size_t> insertion;
    std::optional<std::size_t> playback;
    std::uint32_t insertionColour;
};

void paintWaveform(Painter& painter, const Waveform& waveform);

struct PoolWaveform {
    Rect canvas;
    Rect plot;
    double framesPerPoint;
    std::size_t firstFrame;
    std::span<const float> samples;
    std::pair<std::size_t, std::size_t> selection;
    std::optional<std::pair<std::size_t, std::size_t>> loop;
};

void paintPoolWaveform(Painter&, const PoolWaveform&);

}
