#pragma once

namespace desktop {

enum class DisplayLanguage { system = 1, english, japanese };
enum class VerticalPlaybackDisplay { keyboardFollow = 1, pageTurn };

struct ApplicationSettings {
    DisplayLanguage language = DisplayLanguage::system;
    bool reopenLastProject = true;
    bool verticalEnabled = false;
    VerticalPlaybackDisplay verticalPlayback = VerticalPlaybackDisplay::keyboardFollow;
    bool workspaceToolbarEnabled = false;
    bool sequenceToolbarEnabled = false;
};

}
