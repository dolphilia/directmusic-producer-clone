#pragma once

#include "ApplicationSettingsState.h"

#include <juce_data_structures/juce_data_structures.h>

namespace desktop {

class NativeApplicationCommands;
class NativeSettingsWindow;

ApplicationSettings loadApplicationSettings(juce::PropertiesFile&);
void saveApplicationSettings(juce::PropertiesFile&, const ApplicationSettings&);
bool configureApplicationLanguage(DisplayLanguage);
juce::String applicationText(bool japanese, juce::StringRef english);

class ApplicationSettingsWindow final
{
public:
    using AudioOptions = std::function<void(void*)>;
    ApplicationSettingsWindow(void* ownerView, const NativeApplicationCommands&,
                              AudioOptions, const ApplicationSettings&, bool japanese);
    ~ApplicationSettingsWindow();
    bool isVisible() const;
    bool snapshot(const juce::File&) const;

    std::function<void(const ApplicationSettings&)> onChange;
    std::function<void()> onClose;
    void show();
    juce::String windowState();
    void restorePlacement(const juce::String&);

private:
    std::unique_ptr<NativeSettingsWindow> native_;
};

}
