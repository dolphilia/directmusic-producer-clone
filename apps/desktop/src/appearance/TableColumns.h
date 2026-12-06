#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

namespace desktop {

class TableColumns final {
public:
    struct Column {
        juce::String title;
        int preferredWidth;
        int minimumWidth;
        int maximumWidth = std::numeric_limits<int>::max();
        bool resizable = false;
    };

    struct State { std::vector<int> widths, preferred; };

    explicit TableColumns(std::vector<Column> columns) : columns_(std::move(columns)) {
        for (const auto& column : columns_) state_.widths.push_back(column.preferredWidth);
        state_.preferred = state_.widths;
    }

    auto begin() const { return columns_.begin(); }
    auto end() const { return columns_.end(); }
    std::size_t size() const { return columns_.size(); }
    const Column& operator[](std::size_t index) const { return columns_[index]; }
    const State& state() const { return state_; }
    void restore(State state) { state_ = std::move(state); }

    int start(int index) const {
        return std::accumulate(state_.widths.begin(), state_.widths.begin() + index, 0);
    }
    int width(int index) const { return state_.widths[static_cast<std::size_t>(index)]; }
    int width() const { return start(static_cast<int>(size())); }

    void fit(int available) {
        fittedWidth_ = available;
        fitTrailing(0, available);
    }

    bool resize(int column, int proposed) {
        const auto index = static_cast<std::size_t>(column);
        const int left = start(column);
        const int trailingMinimum = std::accumulate(columns_.begin() + column + 1, columns_.end(), 0,
            [](int sum, const Column& item) { return sum + item.minimumWidth; });
        const auto& limits = columns_[index];
        const int maximum = std::max(limits.minimumWidth,
            std::min(limits.maximumWidth, fittedWidth_ - left - trailingMinimum));
        const int target = std::clamp(proposed, limits.minimumWidth, maximum);
        if (state_.widths[index] == target) return false;
        state_.widths[index] = state_.preferred[index] = target;
        fitTrailing(index + 1, fittedWidth_ - left - target);
        return true;
    }

private:
    void fitTrailing(std::size_t first, int available) {
        double preferred = 0, minimum = 0, maximum = 0;
        for (auto column = first; column < size(); ++column) {
            preferred += state_.preferred[column];
            minimum += columns_[column].minimumWidth;
            maximum += columns_[column].maximumWidth;
        }

        const auto target = std::clamp(static_cast<double>(available), minimum, maximum);
        const bool growing = target >= preferred;
        const auto totalSlack = growing ? maximum - preferred : preferred - minimum;
        const auto fraction = totalSlack > 0
            ? (growing ? target - preferred : target - minimum) / totalSlack : 1.0;

        for (auto column = first; column < size(); ++column) {
            const auto& limits = columns_[column];
            const double base = state_.preferred[column];
            const double next = growing ? base + (limits.maximumWidth - base) * fraction
                                        : limits.minimumWidth + (base - limits.minimumWidth) * fraction;
            state_.widths[column] = static_cast<int>(std::clamp(next, static_cast<double>(limits.minimumWidth),
                                                               static_cast<double>(limits.maximumWidth)));
        }
    }

    std::vector<Column> columns_;
    State state_;
    int fittedWidth_ = 0;
};

}
