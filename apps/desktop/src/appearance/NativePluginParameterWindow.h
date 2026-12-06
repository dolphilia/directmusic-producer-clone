#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativePluginParameterWindow final {
public:
    enum class Kind { group, slider, toggle, radio, menu };
    enum class Change { begin, value, end, choice };

    struct Item {
        Kind kind;
        int depth;
        std::string title;
        std::vector<std::string> choices;
        double interval = 0;
        double defaultValue = 0;
    };

    struct Reading {
        std::string title;
        std::string unit;
        std::string text;
        double value;
        int selection;
    };

    using Edit = std::function<void(std::size_t, Change, double)>;

    static sequence::Rect initialSize(const std::vector<Item>&);
    NativePluginParameterWindow(void* owner, sequence::Rect placement, std::string title,
                                std::vector<Item>, Edit, std::function<void()> closed);
    ~NativePluginParameterWindow();
    bool isVisible() const;
    void raise();
    void update(std::size_t item, Reading);
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
