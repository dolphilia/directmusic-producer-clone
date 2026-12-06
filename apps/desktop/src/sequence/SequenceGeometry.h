#pragma once

#include <algorithm>
#include <cmath>

namespace desktop::sequence {

struct Point {
    float x = 0, y = 0;
    Point operator+(Point other) const { return {x + other.x, y + other.y}; }
    Point operator-(Point other) const { return {x - other.x, y - other.y}; }
    bool operator==(const Point&) const = default;
    float distanceTo(Point other) const { return std::hypot(x - other.x, y - other.y); }
};

struct Rect {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;

    bool empty() const { return width <= 0 || height <= 0; }
    Point origin() const { return {x, y}; }
    float right() const { return x + width; }
    float bottom() const { return y + height; }
    bool contains(Point point) const {
        return point.x >= x && point.x < right() && point.y >= y && point.y < bottom();
    }
    Rect intersect(Rect other) const {
        const auto left = std::max(x, other.x);
        const auto top = std::max(y, other.y);
        return {left, top, std::max(0.0f, std::min(right(), other.right()) - left),
            std::max(0.0f, std::min(bottom(), other.bottom()) - top)};
    }
    Rect translated(Point offset) const { return {x + offset.x, y + offset.y, width, height}; }
    Rect reduced(float amount) const {
        const auto dx = std::min(amount, width / 2);
        const auto dy = std::min(amount, height / 2);
        return {x + dx, y + dy, width - 2 * dx, height - 2 * dy};
    }
    Rect expanded(float amount) const {
        return {x - amount, y - amount, width + 2 * amount, height + 2 * amount};
    }
    Rect removeFromLeft(float extent) {
        extent = std::clamp(extent, 0.0f, std::max(0.0f, width));
        const Rect part{x, y, extent, height};
        x += extent;
        width -= extent;
        return part;
    }
    Rect removeFromRight(float extent) {
        extent = std::clamp(extent, 0.0f, std::max(0.0f, width));
        width -= extent;
        return {right(), y, extent, height};
    }
    Rect removeFromTop(float extent) {
        extent = std::clamp(extent, 0.0f, std::max(0.0f, height));
        const Rect part{x, y, width, extent};
        y += extent;
        height -= extent;
        return part;
    }
    Rect removeFromBottom(float extent) {
        extent = std::clamp(extent, 0.0f, std::max(0.0f, height));
        height -= extent;
        return {x, bottom(), width, extent};
    }
    bool operator==(const Rect&) const = default;
};

inline Rect boundsBetween(Point a, Point b) {
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::abs(a.x - b.x), std::abs(a.y - b.y)};
}

} // namespace desktop::sequence
