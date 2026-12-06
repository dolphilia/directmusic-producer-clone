#pragma once

#include "ClassicWarningPaint.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

struct ClassicMessageOptions {
    struct Button {
        std::string label;
        int result;
        bool destructive = false;
    };

    std::string title, message;
    MessageBoxIcon icon;
    std::vector<Button> buttons;
    std::size_t preferred = 0;
    std::optional<int> cancelled;
    bool centreOnDisplay = false;
    bool compactButtons = false;
};

// A notice is owned by its presentation until it closes. Call on the AppKit thread.
bool showMessageWindow(void* ownerView, ClassicMessageOptions, std::function<void(int)> completed = {},
                       std::function<void()>* dismiss = nullptr);
bool showClassicMessageWindow(void* ownerView, ClassicMessageOptions, std::function<void(int)> completed,
                              std::function<void()>* dismiss);
bool showSystemMessageWindow(void* ownerView, ClassicMessageOptions, std::function<void(int)> completed,
                             std::function<void()>* dismiss);
bool snapshotClassicMessageWindow(const char* path);

}
