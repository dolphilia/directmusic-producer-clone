#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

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

ApplicationSettings loadApplicationSettings(juce::PropertiesFile&);
void saveApplicationSettings(juce::PropertiesFile&, const ApplicationSettings&);
bool configureApplicationLanguage(DisplayLanguage);
juce::String applicationText(bool japanese, juce::StringRef english);

class ApplicationSettingsWindow final : public juce::DocumentWindow {
public:
    ApplicationSettingsWindow(juce::Component& owner, juce::ApplicationCommandManager&,
                              juce::CommandID audioOptions, const ApplicationSettings&, bool japanese);
    ~ApplicationSettingsWindow() override;

    std::function<void(const ApplicationSettings&)> onChange;
    std::function<void()> onClose;
    void show();

private:
    void closeButtonPressed() override;
    bool keyPressed(const juce::KeyPress&) override;

    class Content;
    std::unique_ptr<Content> content;
};

}
