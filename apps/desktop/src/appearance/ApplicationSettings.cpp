#include "ApplicationSettings.h"
#include "NativeApplicationCommands.h"
#include "NativeSettingsWindow.h"

namespace desktop {
namespace {

constexpr auto languageKey = "application-language";
constexpr auto reopenKey = "application-reopen-last-project";
constexpr auto verticalKey = "application-enable-vertical";
constexpr auto playbackKey = "application-vertical-playback";
constexpr auto workspaceToolbarKey = "application-enable-workspace-toolbar";
constexpr auto sequenceToolbarKey = "application-enable-sequence-toolbar";

const juce::LocalisedStrings& japaneseTranslations() {
    static const juce::LocalisedStrings translations{juce::String::fromUTF8(
#include "JapaneseText.inc"
    ), false};
    return translations;
}



} // namespace

ApplicationSettings loadApplicationSettings(juce::PropertiesFile& file) {
    ApplicationSettings settings;
    const bool existingProfile = file.getFile().existsAsFile();
    if (existingProfile) settings.language = DisplayLanguage::english;
    const int language = file.getIntValue(languageKey, static_cast<int>(settings.language));
    if (language >= static_cast<int>(DisplayLanguage::system) && language <= static_cast<int>(DisplayLanguage::japanese))
        settings.language = static_cast<DisplayLanguage>(language);
    settings.reopenLastProject = file.getBoolValue(reopenKey, true);
    settings.verticalEnabled = file.getBoolValue(verticalKey, existingProfile);
    if (file.getIntValue(playbackKey) == static_cast<int>(VerticalPlaybackDisplay::pageTurn))
        settings.verticalPlayback = VerticalPlaybackDisplay::pageTurn;
    settings.workspaceToolbarEnabled = file.getBoolValue(workspaceToolbarKey, existingProfile);
    settings.sequenceToolbarEnabled = file.getBoolValue(sequenceToolbarKey, existingProfile);
    // Record the profile's initial defaults before other preferences create the file.
    file.setValue(languageKey, static_cast<int>(settings.language));
    file.setValue(verticalKey, settings.verticalEnabled);
    file.setValue(workspaceToolbarKey, settings.workspaceToolbarEnabled);
    file.setValue(sequenceToolbarKey, settings.sequenceToolbarEnabled);
    return settings;
}

void saveApplicationSettings(juce::PropertiesFile& file, const ApplicationSettings& settings) {
    file.setValue(languageKey, static_cast<int>(settings.language));
    file.setValue(reopenKey, settings.reopenLastProject);
    file.setValue(verticalKey, settings.verticalEnabled);
    file.setValue(playbackKey, static_cast<int>(settings.verticalPlayback));
    file.setValue(workspaceToolbarKey, settings.workspaceToolbarEnabled);
    file.setValue(sequenceToolbarKey, settings.sequenceToolbarEnabled);
}

static bool useJapanese(DisplayLanguage language) {
    return language == DisplayLanguage::japanese ||
           (language == DisplayLanguage::system && juce::SystemStats::getDisplayLanguage().startsWithIgnoreCase("ja"));
}

bool configureApplicationLanguage(DisplayLanguage language) {
    const bool japanese = useJapanese(language);
    juce::LocalisedStrings::setCurrentMappings(japanese ? new juce::LocalisedStrings(japaneseTranslations()) : nullptr);
    return japanese;
}

juce::String applicationText(bool japanese, juce::StringRef english) {
    return japanese ? japaneseTranslations().translate(english) : juce::String(english);
}

ApplicationSettingsWindow::ApplicationSettingsWindow(void* ownerView, const NativeApplicationCommands& manager,
                                                     AudioOptions audioOptions, const ApplicationSettings& settings,
                                                     bool japanese) {
    std::vector<NativeSettingsWindow::Shortcut> commands;
    commands.reserve(manager.registeredCommands().size());
    for (const auto& command : manager.registeredCommands()) {
        juce::StringArray keys;
        for (const auto& key : command.defaultKeypresses)
            keys.add(key.captionWithIcons);
        commands.push_back({command.shortName.toStdString(), keys.joinIntoString(", ").toStdString()});
    }
    native_ = std::make_unique<NativeSettingsWindow>(ownerView, japanese,
        [japanese](std::string_view label) {
            return applicationText(japanese, juce::String::fromUTF8(label.data(), static_cast<int>(label.size()))).toStdString();
        }, settings, std::move(commands),
        [this](const ApplicationSettings& next) { if (onChange) onChange(next); },
        [this] { if (onClose) onClose(); },
        std::move(audioOptions));
}

ApplicationSettingsWindow::~ApplicationSettingsWindow() = default;

bool ApplicationSettingsWindow::isVisible() const { return native_->isVisible(); }
void ApplicationSettingsWindow::show() { native_->show(); }

juce::String ApplicationSettingsWindow::windowState() {
    const auto bounds = native_->placement();
    juce::String state;
    state << juce::roundToInt(bounds.x) << ' ' << juce::roundToInt(bounds.y) << ' '
          << juce::roundToInt(bounds.width) << ' ' << juce::roundToInt(bounds.height);
    return state;
}

void ApplicationSettingsWindow::restorePlacement(const juce::String& state) {
    juce::StringArray coordinates;
    coordinates.addTokens(state.trimStart(), ",; \t\r\n", "");
    native_->restorePlacement({
        static_cast<float>(coordinates[0].getIntValue()), static_cast<float>(coordinates[1].getIntValue()),
        static_cast<float>(coordinates[2].getIntValue()), static_cast<float>(coordinates[3].getIntValue())
    });
}

bool ApplicationSettingsWindow::snapshot(const juce::File& file) const {
    return isVisible() && file.getParentDirectory().createDirectory()
        && native_->snapshot(file.getFullPathName().toRawUTF8());
}

} // namespace desktop
