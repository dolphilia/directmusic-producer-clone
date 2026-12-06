#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace desktop {

class PChannelListValues {
public:
    PChannelListValues(std::vector<std::uint32_t> channels, std::vector<std::uint32_t> occupied, std::uint32_t limit)
        : initial(std::move(channels)), values(initial), limit(limit), occupied_(std::move(occupied)) {
        std::ranges::sort(occupied_);
    }

    std::optional<std::uint32_t> candidate(std::int64_t number) const {
        if (number < 1 || number > limit) return {};
        const auto channel = static_cast<std::uint32_t>(number - 1);
        return available(channel) ? std::optional(channel) : std::nullopt;
    }

    std::uint32_t next(std::uint32_t start) const {
        const auto find = [this](std::uint32_t from, std::uint32_t end) {
            while (from < end && !available(from)) ++from;
            return from;
        };
        const auto following = find(start, limit);
        if (following < limit || start == 0) return following;
        const auto first = find(0, start);
        return first == start ? limit : first;
    }

    int add(std::uint32_t value) {
        const auto position = std::ranges::lower_bound(values, value);
        const auto row = position - values.begin();
        values.insert(position, value);
        return static_cast<int>(row);
    }

    int addBlock(std::uint32_t first, bool selectLast) {
        auto last = first;
        const auto end = blockEnd(first);
        for (auto channel = first; channel < end; ++channel) {
            if (!available(channel)) continue;
            add(channel);
            last = channel;
        }
        return static_cast<int>(std::ranges::lower_bound(values, selectLast ? last : first) - values.begin());
    }

    std::uint32_t blockEnd(std::uint32_t first) const { return first + std::min(16u, limit - first); }

    void remove(std::span<const int> selected) {
        for (auto row = selected.rbegin(); row != selected.rend(); ++row)
            values.erase(values.begin() + *row);
    }

    const std::vector<std::uint32_t> initial;
    std::vector<std::uint32_t> values;
    const std::uint32_t limit;

private:
    bool available(std::uint32_t value) const {
        return !std::ranges::binary_search(occupied_, value) && !std::ranges::binary_search(values, value);
    }

    std::vector<std::uint32_t> occupied_;
};

}
