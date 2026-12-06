#pragma once

#include "SequenceGeometry.h"

#include <cmath>

namespace desktop::sequence {

struct IntPoint {
    int x = 0, y = 0;

    IntPoint operator+(IntPoint other) const { return {x + other.x, y + other.y}; }
    IntPoint operator-(IntPoint other) const { return {x - other.x, y - other.y}; }
    bool operator==(const IntPoint&) const = default;
    bool isOrigin() const { return x == 0 && y == 0; }
    double getDistanceFrom(IntPoint other) const { return std::hypot(double(x) - other.x, double(y) - other.y); }
    Point toFloat() const { return {static_cast<float>(x), static_cast<float>(y)}; }
};

struct IntRect {
    int x = 0, y = 0, width = 0, height = 0;

    constexpr IntRect() = default;
    constexpr IntRect(int width, int height) : width(width), height(height) {}
    constexpr IntRect(int x, int y, int width, int height) : x(x), y(y), width(width), height(height) {}
    IntRect(IntPoint a, IntPoint b)
        : IntRect(std::min(a.x, b.x), std::min(a.y, b.y), std::abs(a.x - b.x), std::abs(a.y - b.y)) {}

    bool isEmpty() const { return width <= 0 || height <= 0; }
    int getX() const { return x; }
    int getY() const { return y; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    int getRight() const { return x + width; }
    int getBottom() const { return y + height; }
    int getCentreX() const { return x + width / 2; }
    int getCentreY() const { return y + height / 2; }
    IntPoint getCentre() const { return {getCentreX(), getCentreY()}; }
    IntPoint getPosition() const { return {x, y}; }
    IntPoint getBottomLeft() const { return {x, getBottom()}; }
    bool contains(IntPoint point) const {
        return containsX(point.x) && point.y >= y && point.y < getBottom();
    }
    bool containsX(int coordinate) const { return coordinate >= x && coordinate < getRight(); }
    bool containsRect(IntRect other) const {
        return other.x >= x && other.y >= y && other.getRight() <= getRight() && other.getBottom() <= getBottom();
    }
    IntPoint constrainedPoint(IntPoint point) const {
        return {std::clamp(point.x, x, getRight()), std::clamp(point.y, y, getBottom())};
    }
    bool operator==(const IntRect&) const = default;

    void setPosition(IntPoint point) { x = point.x; y = point.y; }
    void setWidth(int value) { width = value; }
    void setHeight(int value) { height = value; }
    void translate(int dx, int dy) { x += dx; y += dy; }
    IntRect translated(int dx, int dy) const { return {x + dx, y + dy, width, height}; }
    IntRect operator+(IntPoint point) const { return translated(point.x, point.y); }
    IntRect operator-(IntPoint point) const { return translated(-point.x, -point.y); }
    IntRect withX(int value) const { return {value, y, width, height}; }
    IntRect withY(int value) const { return {x, value, width, height}; }
    IntRect withHeight(int value) const { return {x, y, width, std::max(0, value)}; }
    IntRect withWidth(int value) const { return {x, y, std::max(0, value), height}; }
    IntRect withSize(int w, int h) const { return {x, y, std::max(0, w), std::max(0, h)}; }
    IntRect withRight(int right) const { return {std::min(x, right), y, std::max(0, right - x), height}; }
    IntRect withLeft(int left) const { return {left, y, std::max(0, getRight() - left), height}; }
    IntRect withTop(int top) const { return {x, top, width, std::max(0, getBottom() - top)}; }
    IntRect withBottom(int bottom) const { return {x, std::min(y, bottom), width, std::max(0, bottom - y)}; }
    IntRect withPosition(IntPoint point) const { return {point.x, point.y, width, height}; }
    IntRect withZeroOrigin() const { return {width, height}; }
    IntRect withCentre(IntPoint centre) const { return {centre.x - width / 2, centre.y - height / 2, width, height}; }
    IntRect withTrimmedLeft(int extent) const { return {x + extent, y, std::max(0, width - extent), height}; }
    IntRect withTrimmedRight(int extent) const { return withWidth(width - extent); }
    IntRect withTrimmedTop(int extent) const { return withTop(y + extent); }
    IntRect withTrimmedBottom(int extent) const { return withHeight(height - extent); }

    IntRect expanded(int dx, int dy) const {
        return {x - dx, y - dy, std::max(0, width + 2 * dx), std::max(0, height + 2 * dy)};
    }
    IntRect expanded(int extent) const { return expanded(extent, extent); }
    IntRect reduced(int dx, int dy) const { return expanded(-dx, -dy); }
    IntRect reduced(int extent) const { return reduced(extent, extent); }

    IntRect removeFromLeft(int extent) {
        extent = std::min(extent, width);
        const IntRect part{x, y, extent, height};
        x += extent;
        width -= extent;
        return part;
    }
    IntRect removeFromRight(int extent) {
        extent = std::min(extent, width);
        width -= extent;
        return {getRight(), y, extent, height};
    }
    IntRect removeFromTop(int extent) {
        extent = std::min(extent, height);
        const IntRect part{x, y, width, extent};
        y += extent;
        height -= extent;
        return part;
    }
    IntRect removeFromBottom(int extent) {
        extent = std::min(extent, height);
        height -= extent;
        return {x, getBottom(), width, extent};
    }

    IntRect getIntersection(IntRect other) const {
        const auto left = std::max(x, other.x), top = std::max(y, other.y);
        const auto w = std::min(getRight(), other.getRight()) - left;
        const auto h = std::min(getBottom(), other.getBottom()) - top;
        return w >= 0 && h >= 0 ? IntRect{left, top, w, h} : IntRect{};
    }
    bool intersects(IntRect other) const { return !getIntersection(other).isEmpty(); }
    IntRect getUnion(IntRect other) const {
        if (other.isEmpty()) return *this;
        if (isEmpty()) return other;
        const auto left = std::min(x, other.x), top = std::min(y, other.y);
        return {left, top, std::max(getRight(), other.getRight()) - left,
            std::max(getBottom(), other.getBottom()) - top};
    }
    IntRect constrainedWithin(IntRect area) const {
        const auto rightmost = area.x + std::max(0, area.width - width);
        const auto bottommost = area.y + std::max(0, area.height - height);
        return {std::clamp(x, area.x, rightmost), std::clamp(y, area.y, bottommost),
            std::min(width, area.width), std::min(height, area.height)};
    }

    Rect toFloat() const {
        return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height)};
    }
};

inline IntPoint roundedPoint(Point point) {
    return {static_cast<int>(std::nearbyint(point.x)), static_cast<int>(std::nearbyint(point.y))};
}

inline IntRect roundedBounds(Rect rect) {
    const auto origin = roundedPoint(rect.origin());
    const auto size = roundedPoint({rect.width, rect.height});
    return {origin.x, origin.y, size.x, size.y};
}

inline IntRect containedIntegerBounds(Rect rect) {
    const auto x = static_cast<int>(std::ceil(rect.x));
    const auto y = static_cast<int>(std::ceil(rect.y));
    return {x, y, std::max(0, static_cast<int>(std::floor(rect.right())) - x),
        std::max(0, static_cast<int>(std::floor(rect.bottom())) - y)};
}

} // namespace desktop::sequence
