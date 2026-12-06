#pragma once

#include "ApplicationSettingsState.h"
#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace desktop {

class NativeSettingsWindow final {
public:
    struct Shortcut {
        std::string command, keys;
    };

    using Localize = std::function<std::string(std::string_view)>;
    using SettingsChanged = std::function<void(const ApplicationSettings&)>;
    using AudioOptions = std::function<void(void*)>;

    NativeSettingsWindow(void* ownerView, bool japanese, Localize, const ApplicationSettings&,
                         std::vector<Shortcut>, SettingsChanged, std::function<void()> closed,
                         AudioOptions audioOptions);
    ~NativeSettingsWindow();

    bool isVisible() const;
    void show();
    sequence::Rect placement() const;
    void restorePlacement(sequence::Rect);
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
