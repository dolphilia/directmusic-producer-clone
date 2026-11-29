#include "ApplicationSettings.h"
#include "ProducerLook.h"
#include "ReskiaRaster.h"

#include <array>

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


constexpr int panelInset = 12;
constexpr int fieldHeight = 24;
const auto face = juce::Colour(0xffefefef);
const auto selection = juce::Colour(0xff0066b8);

class SettingsLabel final : public juce::Label {
    void paint(juce::Graphics& output) override {
        paintClassicControl(output, getLocalBounds(), "Settings page labels", [this](juce::Graphics& g) {
            juce::Label::paint(g);
        });
    }
};

void styleLabel(juce::Label& label, const juce::String& text) {
    label.setText(text, juce::dontSendNotification);
    label.setColour(juce::Label::textColourId, juce::Colours::black);
    label.setFont(juce::FontOptions(producerJapaneseTextHeight(text, 13.0f, 11.0f)));
    label.setBorderSize({});
}

class ShortcutModel final : public juce::TableListBoxModel {
public:
    explicit ShortcutModel(juce::ApplicationCommandManager& manager) : manager(manager) {
        for (int index = 0; index < manager.getNumCommands(); ++index)
            ids.add(manager.getCommandForIndex(index)->commandID);
    }

    int getNumRows() override { return ids.size(); }
    juce::String getCellTooltip(int row, int column) override { return cellText(row, column); }

    void paintRowBackground(juce::Graphics& output, int, int width, int height, bool selected) override {
        paintClassicControl(output, {0, 0, width, height}, "Settings shortcut row background", [&](juce::Graphics& g) {
            g.fillAll(selected ? selection : juce::Colours::white);
        });
    }

    void paintCell(juce::Graphics& output, int row, int column, int width, int height, bool selected) override {
        const auto value = cellText(row, column);
        paintClassicControl(output, {0, 0, width, height}, "Settings shortcut cells", [&](juce::Graphics& g) {
            g.setColour(selected ? juce::Colours::white : juce::Colours::black);
            g.setFont(juce::FontOptions(producerJapaneseTextHeight(value, 12.0f, 11.0f)));
            g.drawText(value, 5, 0, width - 10, height, juce::Justification::centredLeft);
        });
    }

private:
    juce::String cellText(int row, int column) const {
        if (!juce::isPositiveAndBelow(row, ids.size())) return {};
        const auto id = ids[row];
        if (column == 1) return manager.getNameOfCommand(id);
        juce::StringArray keys;
        for (const auto& key : manager.getKeyMappings()->getKeyPressesAssignedToCommand(id))
            keys.add(key.getTextDescriptionWithIcons());
        return keys.joinIntoString(", ");
    }

    juce::ApplicationCommandManager& manager;
    juce::Array<juce::CommandID> ids;
};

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

class ApplicationSettingsWindow::Content final : public juce::Component, private juce::ListBoxModel {
public:
    Content(ApplicationSettingsWindow& window, juce::ApplicationCommandManager& manager,
            juce::CommandID audioOptions, const ApplicationSettings& settings, bool japanese)
        : categories("Settings categories", this), shortcutModel(manager),
          shortcutTable("Keyboard shortcuts", &shortcutModel) {
        const auto tr = [japanese](juce::StringRef text) { return applicationText(japanese, text); };
        names = {tr("General"), tr("Experimental Features"), tr("Keyboard Shortcuts"), tr("Audio / MIDI")};
        for (auto* button : {&close, &assign, &remove, &defaults, &audioOptionsButton})
            button->useJapaneseTextSize = japanese;
        for (auto* checkbox : {&reopen, &vertical, &workspaceToolbar, &sequenceToolbar})
            checkbox->useJapaneseTextSize = japanese;
        languageChoice.useJapaneseTextSize = japanese;
        playbackChoice.useJapaneseTextSize = japanese;

        categories.setRowHeight(24);
        categories.setColour(juce::ListBox::backgroundColourId, juce::Colours::white);
        addAndMakeVisible(categories);
        addAndMakeVisible(close);
        close.setButtonText(tr("Close"));
        close.onClick = [&window] { window.closeButtonPressed(); };

        styleLabel(languageLabel, tr("Display language:"));
        languageChoice.setTitle(tr("Display language:"));
        languageChoice.addItem(tr("Follow System"), static_cast<int>(DisplayLanguage::system));
        languageChoice.addItem("English", static_cast<int>(DisplayLanguage::english));
        languageChoice.addItem(juce::String::fromUTF8("日本語"), static_cast<int>(DisplayLanguage::japanese));
        languageChoice.setSelectedId(static_cast<int>(settings.language), juce::dontSendNotification);
        styleLabel(restartHint, tr("Language changes take effect after restart."));
        reopen.setButtonText(tr("Reopen the last project at startup"));
        reopen.setToggleState(settings.reopenLastProject, juce::dontSendNotification);
        for (auto* control : std::array<juce::Component*, 4>{&languageLabel, &languageChoice, &restartHint, &reopen})
            general.addAndMakeVisible(control);

        vertical.setButtonText(tr("Enable Vertical mode"));
        vertical.setToggleState(settings.verticalEnabled, juce::dontSendNotification);
        styleLabel(playbackLabel, tr("Initial playback display:"));
        playbackChoice.setTitle(tr("Initial playback display:"));
        playbackChoice.addItem(tr("Keyboard Follow"), static_cast<int>(VerticalPlaybackDisplay::keyboardFollow));
        playbackChoice.addItem(tr("Page Turn"), static_cast<int>(VerticalPlaybackDisplay::pageTurn));
        playbackChoice.setSelectedId(static_cast<int>(settings.verticalPlayback), juce::dontSendNotification);
        styleLabel(playbackHint, tr("Applies when a Segment first opens in Vertical mode."));
        workspaceToolbar.setButtonText(tr("Enable Workspace Toolbar"));
        workspaceToolbar.setToggleState(settings.workspaceToolbarEnabled, juce::dontSendNotification);
        sequenceToolbar.setButtonText(tr("Enable Sequence Toolbar"));
        sequenceToolbar.setToggleState(settings.sequenceToolbarEnabled, juce::dontSendNotification);
        for (auto* control : std::array<juce::Component*, 6>{
                 &vertical, &playbackLabel, &playbackChoice, &playbackHint, &workspaceToolbar, &sequenceToolbar})
            experiments.addAndMakeVisible(control);

        const auto changed = [this, &window] {
            playbackLabel.setEnabled(vertical.getToggleState());
            playbackChoice.setEnabled(vertical.getToggleState());
            playbackHint.setEnabled(vertical.getToggleState());
            if (window.onChange) window.onChange({
                .language = static_cast<DisplayLanguage>(languageChoice.getSelectedId()),
                .reopenLastProject = reopen.getToggleState(),
                .verticalEnabled = vertical.getToggleState(),
                .verticalPlayback = static_cast<VerticalPlaybackDisplay>(playbackChoice.getSelectedId()),
                .workspaceToolbarEnabled = workspaceToolbar.getToggleState(),
                .sequenceToolbarEnabled = sequenceToolbar.getToggleState()
            });
        };
        languageChoice.onChange = changed;
        reopen.onClick = changed;
        vertical.onClick = changed;
        playbackChoice.onChange = changed;
        workspaceToolbar.onClick = changed;
        sequenceToolbar.onClick = changed;
        changed();

        shortcutTable.setRowHeight(19);
        shortcutTable.setHeaderHeight(21);
        shortcutTable.setColour(juce::ListBox::backgroundColourId, juce::Colours::white);
        shortcutTable.setColour(juce::ListBox::outlineColourId, juce::Colour(0xff808080));
        shortcutTable.setOutlineThickness(1);
        shortcutTable.getHeader().setLookAndFeel(&headerLook);
        shortcutTable.getHeader().addColumn(tr("Command"), 1, 256, 160, -1, juce::TableHeaderComponent::visible);
        shortcutTable.getHeader().addColumn(tr("Shortcut"), 2, 120, 82, -1, juce::TableHeaderComponent::visible);
        shortcutTable.getHeader().setStretchToFitActive(true);
        styleLabel(shortcutHint, tr("Current assignments are shown here."));
        assign.setButtonText(tr("Assign..."));
        remove.setButtonText(tr("Remove"));
        defaults.setButtonText(tr("Restore Defaults"));
        for (auto* button : {&assign, &remove, &defaults}) {
            button->setEnabled(false);
            shortcuts.addAndMakeVisible(button);
        }
        shortcuts.addAndMakeVisible(shortcutTable);
        shortcuts.addAndMakeVisible(shortcutHint);

        styleLabel(audioHint, tr("Choose the audio device, buffer size and MIDI devices."));
        audioOptionsButton.setButtonText(tr("MIDI/Performance Options..."));
        audioOptionsButton.setCommandToTrigger(&manager, audioOptions, false);
        audio.addAndMakeVisible(audioHint);
        audio.addAndMakeVisible(audioOptionsButton);

        for (auto* page : pages()) addChildComponent(page);
        categories.updateContent();
        categories.selectRow(0);
        setSize(614, 310);
    }

    ~Content() override {
        shortcutTable.getViewport()->getVerticalScrollBar().setLookAndFeel(nullptr);
        shortcutTable.getHeader().setLookAndFeel(nullptr);
        shortcutTable.setModel(nullptr);
        categories.setModel(nullptr);
    }

    void focusCategory() { categories.grabKeyboardFocus(); }

    void applyClassicScrollbar() {
        if (auto* look = dynamic_cast<ProducerLook*>(&getLookAndFeel())) {
            auto& viewport = *shortcutTable.getViewport();
            viewport.setScrollBarThickness(ProducerLook::classicScrollbarThickness);
            look->useClassicScrollbar(viewport.getVerticalScrollBar());
        }
    }

private:
    int getNumRows() override { return names.size(); }
    juce::String getNameForRow(int row) override { return names[row]; }

    void paintListBoxItem(int row, juce::Graphics& output, int width, int height, bool selected) override {
        if (!juce::isPositiveAndBelow(row, names.size())) return;
        paintClassicControl(output, {0, 0, width, height}, "Settings category rows", [&](juce::Graphics& g) {
            g.fillAll(selected ? selection : juce::Colours::white);
            g.setColour(selected ? juce::Colours::white : juce::Colours::black);
            g.setFont(juce::FontOptions(producerJapaneseTextHeight(names[row], 13.0f, 11.0f)));
            g.drawText(names[row], 6, 0, width - 12, height, juce::Justification::centredLeft);
        });
    }

    auto pages() -> std::array<juce::Component*, 4> { return {&general, &experiments, &shortcuts, &audio}; }

    void selectedRowsChanged(int selected) override {
        const auto items = pages();
        for (int index = 0; index < static_cast<int>(items.size()); ++index)
            items[static_cast<std::size_t>(index)]->setVisible(index == selected);
    }

    void paint(juce::Graphics& output) override {
        paintClassicControl(output, getLocalBounds(), "Settings page background and frame", [&](juce::Graphics& g) {
            g.fillAll(face);
            drawProducerBevelEdges(g, categories.getBounds().expanded(1), juce::Colour(0xff808080), juce::Colours::white);
            drawProducerBevelEdges(g, general.getBounds().expanded(panelInset), juce::Colours::white, juce::Colour(0xff909090));
        });
    }

    void resized() override {
        auto area = getLocalBounds().reduced(12);
        close.setBounds(area.removeFromBottom(26).removeFromRight(90));
        area.removeFromBottom(12);
        categories.setBounds(area.removeFromLeft(153).reduced(1));
        area.removeFromLeft(12);
        const auto panel = area.reduced(panelInset);
        for (auto* page : pages()) page->setBounds(panel);

        area = general.getLocalBounds();
        auto row = area.removeFromTop(fieldHeight);
        languageLabel.setBounds(row.removeFromLeft(140));
        languageChoice.setBounds(row.removeFromLeft(168));
        restartHint.setBounds(area.removeFromTop(28));
        area.removeFromTop(12);
        reopen.setBounds(area.removeFromTop(fieldHeight));

        area = experiments.getLocalBounds();
        vertical.setBounds(area.removeFromTop(fieldHeight));
        area.removeFromTop(6);
        row = area.removeFromTop(fieldHeight).withTrimmedLeft(17);
        playbackLabel.setBounds(row.removeFromLeft(150));
        playbackChoice.setBounds(row.removeFromLeft(155));
        playbackHint.setBounds(area.removeFromTop(30).withTrimmedLeft(17));
        area.removeFromTop(12);
        workspaceToolbar.setBounds(area.removeFromTop(fieldHeight));
        sequenceToolbar.setBounds(area.removeFromTop(fieldHeight));

        area = shortcuts.getLocalBounds();
        row = area.removeFromBottom(fieldHeight);
        defaults.setBounds(row.removeFromRight(120));
        row.removeFromRight(6);
        remove.setBounds(row.removeFromRight(85));
        row.removeFromRight(6);
        assign.setBounds(row.removeFromRight(88));
        shortcutHint.setBounds(area.removeFromBottom(26));
        shortcutTable.setBounds(area);

        area = audio.getLocalBounds();
        audioHint.setBounds(area.removeFromTop(fieldHeight));
        area.removeFromTop(8);
        audioOptionsButton.setBounds(area.removeFromTop(fieldHeight).removeFromLeft(208));
    }

    juce::StringArray names;
    juce::ListBox categories;
    juce::Component general, experiments, shortcuts, audio;
    SettingsLabel languageLabel, restartHint, playbackLabel, playbackHint, shortcutHint, audioHint;
    ProducerClassicComboBox languageChoice{20}, playbackChoice{20};
    ProducerCheckBox reopen, vertical, workspaceToolbar, sequenceToolbar;
    ProducerDialogButton close{""}, assign{""}, remove{""}, defaults{""}, audioOptionsButton{""};
    ProducerTableHeaderLook headerLook;
    ShortcutModel shortcutModel;
    juce::TableListBox shortcutTable;
};

ApplicationSettingsWindow::ApplicationSettingsWindow(juce::Component& owner, juce::ApplicationCommandManager& manager,
                                                     juce::CommandID audioOptions, const ApplicationSettings& settings,
                                                     bool japanese)
    : DocumentWindow(applicationText(japanese, "Settings"), face, closeButton, false),
      content(std::make_unique<Content>(*this, manager, audioOptions, settings, japanese)) {
    setAssociatedComponent(&owner);
    setLookAndFeel(&owner.getLookAndFeel());
    setUsingNativeTitleBar(true);
    setContentNonOwned(content.get(), true);
    content->applyClassicScrollbar();
    centreAroundComponent(&owner, getWidth(), getHeight());
    desktop::addAppOwnedWindowToDesktop(*this, "Application settings");
}

ApplicationSettingsWindow::~ApplicationSettingsWindow() {
    clearContentComponent();
    setLookAndFeel(nullptr);
}

void ApplicationSettingsWindow::show() {
    if (isVisible()) {
        toFront(true);
        return;
    }
    setVisible(true);
    toFront(true);
    content->focusCategory();
}

void ApplicationSettingsWindow::closeButtonPressed() {
    setVisible(false);
    if (onClose) onClose();
}

bool ApplicationSettingsWindow::keyPressed(const juce::KeyPress& key) {
    if (key.isKeyCode(juce::KeyPress::escapeKey) ||
        key == juce::KeyPress('w', juce::ModifierKeys::commandModifier, 0)) {
        closeButtonPressed();
        return true;
    }
    return DocumentWindow::keyPressed(key);
}

} // namespace desktop
