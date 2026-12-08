#pragma once

#include <producer/music/parameter.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace desktop {

class ParameterTake {
public:
    using Tick = producer::music::Tick;
    using Curve = producer::music::ParameterCurve;
    using Shape = producer::music::ParameterShape;

    void beginGesture() noexcept { touching_ = true; newStroke_ = true; }
    void endGesture() noexcept { touching_ = false; newStroke_ = true; }
    bool empty() const noexcept { return strokes_.empty(); }

    bool add(Tick tick, std::uint64_t loop, float value) {
        if (count_ >= 16384) return false;
        if (strokes_.empty() || newStroke_ || loop != loop_ || tick < strokes_.back().back().tick)
            strokes_.emplace_back();
        auto& stroke = strokes_.back();
        if (!stroke.empty() && stroke.back().tick == tick)
            stroke.back().value = value;
        else {
            stroke.push_back({tick, value});
            ++count_;
        }
        loop_ = loop;
        newStroke_ = !touching_;
        return true;
    }

    struct Edit {
        std::vector<Curve> curves;
        std::vector<std::size_t> replace;
    };
    Edit edit(const std::vector<Curve>& existing, float initial, bool discrete) const {
        Edit result;
        for (const auto& stroke : strokes_) {
            const auto start = stroke.front().tick, end = stroke.back().tick;
            std::vector<Curve> tails;
            for (auto& curve : result.curves) {
                if (curve.start > end || curve.end < start) continue;
                // A later pass wins at the positions it wrote. Each stroke
                // contributes a separate interval, including single clicks.
                if (curve.start < start && curve.end > end) {
                    const auto tail = slice(curve, end + 1, curve.end);
                    curve = slice(curve, curve.start, start - 1);
                    // Keep this tail separate until this pass has been processed.
                    tails.push_back(tail);
                } else if (curve.start < start) curve = slice(curve, curve.start, start - 1);
                else if (curve.end > end) curve = slice(curve, end + 1, curve.end);
                else curve.end = curve.start - 1;
            }
            std::erase_if(result.curves, [](const Curve& c) { return c.end < c.start; });
            result.curves.insert(result.curves.end(), tails.begin(), tails.end());
            if (!discrete && stroke.size() > 1) {
                for (std::size_t i = 1; i < stroke.size(); ++i) {
                    const auto& a = stroke[i - 1];
                    const auto& b = stroke[i];
                    result.curves.push_back({a.tick, b.tick, a.value, b.value, Shape::linear});
                }
            } else {
                for (const auto& point : stroke)
                    result.curves.push_back({point.tick, point.tick, point.value, point.value, Shape::jump});
            }
            for (std::size_t i = 0; i < existing.size(); ++i)
                if (existing[i].start <= end && existing[i].end >= start)
                    result.replace.push_back(i);
        }
        std::ranges::sort(result.replace);
        result.replace.erase(std::unique(result.replace.begin(), result.replace.end()), result.replace.end());
        std::stable_sort(result.curves.begin(), result.curves.end(),
            [](const Curve& a, const Curve& b) { return a.start < b.start; });
        if (existing.empty() && !result.curves.empty() && result.curves.front().start > 0)
            result.curves.insert(result.curves.begin(), {0, 0, initial, initial, Shape::jump});
        return result;
    }

private:
    struct Point { Tick tick; float value; };
    static Curve slice(const Curve& curve, Tick start, Tick end) noexcept {
        const auto fraction = [&](Tick tick) { return double(tick - curve.start) / (curve.end - curve.start); };
        return {start, end, std::lerp(curve.from, curve.to, static_cast<float>(fraction(start))),
            std::lerp(curve.from, curve.to, static_cast<float>(fraction(end))), curve.shape};
    }
    std::vector<std::vector<Point>> strokes_;
    std::size_t count_ = 0;
    std::uint64_t loop_ = 0;
    bool touching_ = false, newStroke_ = true;
};

}
