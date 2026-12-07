#include "PerformanceOptionsWindow.h"

#include "AppKitFilePanel.h"
#include "AppKitModalWindow.h"
#include "ClassicButtonPaint.h"
#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "EchoRoutesWindow.h"
#include "PropertyFrame.h"
#include "PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <format>
#include <stdexcept>
#include <utility>

namespace desktop {
namespace {
namespace engine = producer::engine;
using sequence::Rect;
enum class Kind { choice, number, check, radio, spin, range, button };
enum Field : std::size_t {
    input, inputPort, echoInput, echoEnabled, advanced, echoRange, echoUp, echoDown, monitoring, outputPort,
    output, latency, latencyUp, latencyDown, resetLatency, persistLatency, voices, voicesUp, voicesDown,
    rate11, rate22, rate44, rate48, rate96, rateDefault, rateCustom, otherRate,
    synth, browse, audioOutput, buffer, ok, cancel, fieldCount
};
struct Face {
    Rect frame;
    const char* title;
    Kind kind;
};
constexpr Rect bounds{0, 0, 568, 335};
constexpr std::array<Face, fieldCount> faces{{
    {{25, 27, 225, 18}, "MIDI Input", Kind::choice},
    {{202, 48, 48, 18}, "Input Port", Kind::number},
    {{25, 109, 225, 18}, "Echo MIDI Input Device", Kind::choice},
    {{25, 129, 109, 17}, "Echo MIDI In", Kind::check},
    {{25, 150, 95, 21}, "Advanced", Kind::button},
    {{139, 151, 96, 18}, "Output PChannels", Kind::range},
    {{235, 151, 15, 9}, "Increase Output PChannels", Kind::spin},
    {{235, 160, 15, 9}, "Decrease Output PChannels", Kind::spin},
    {{25, 189, 112, 18}, "Input monitoring", Kind::choice},
    {{151, 189, 99, 18}, "Output Port", Kind::number},
    {{109, 209, 141, 18}, "MIDI Output", Kind::choice},
    {{25, 268, 49, 18}, "MIDI output offset (ms)", Kind::number},
    {{74, 268, 14, 9}, "Increase MIDI output offset (ms)", Kind::spin},
    {{74, 277, 14, 9}, "Decrease MIDI output offset (ms)", Kind::spin},
    {{130, 266, 108, 21}, "Set to Default", Kind::button},
    {{25, 287, 225, 17}, "Persist to all Audiopaths", Kind::check},
    {{419, 25, 40, 18}, "Number of Voices", Kind::number},
    {{459, 25, 14, 9}, "Increase Number of Voices", Kind::spin},
    {{459, 34, 14, 9}, "Decrease Number of Voices", Kind::spin},
    {{375, 50, 76, 16}, "11 kHz", Kind::radio},
    {{375, 66, 76, 16}, "22 kHz", Kind::radio},
    {{375, 82, 76, 16}, "44 kHz", Kind::radio},
    {{375, 98, 76, 16}, "48 kHz", Kind::radio},
    {{375, 114, 76, 16}, "96 kHz", Kind::radio},
    {{453, 98, 96, 16}, "Device Default", Kind::radio},
    {{453, 50, 92, 16}, "Other", Kind::radio},
    {{469, 68, 51, 17}, "Other Sample Rate (Hz)", Kind::number},
    {{293, 151, 250, 18}, "Default Synthesizer", Kind::choice},
    {{475, 150, 68, 20}, "Browse…", Kind::button},
    {{387, 176, 156, 18}, "Audio Output", Kind::choice},
    {{387, 197, 52, 17}, "Buffer frames", Kind::number},
    {{358, 303, 88, 21}, "OK", Kind::button},
    {{466, 303, 88, 21}, "Cancel", Kind::button},
}};

struct CaptionFace { Rect frame; const char* text; };
constexpr std::array<CaptionFace, 5> groups{{
    {{12, 9, 252, 64}, "MIDI Input"}, {{12, 81, 252, 151}, "Echo MIDI Input"},
    {{12, 244, 252, 81}, "Adjust Latency"}, {{281, 9, 275, 227}, "Audio Initialization Settings"},
    {{281, 244, 275, 46}, "Download Status"},
}};
enum Caption : std::size_t { inputPortLabel, echoInputLabel, echoRangeLabel, monitoringLabel, outputPortLabel, outputLabel,
    latencyLabel, milliseconds, measured, voicesLabel, rateLabel, hertz, synthLabel, deviceLabel, bufferLabel,
    activeStatus, download, path, captionCount };
constexpr std::array<CaptionFace, captionCount> labels{{
    {{25, 48, 86, 18}, "Input Port"}, {{25, 94, 225, 14}, "Echo MIDI Input Device"},
    {{139, 129, 111, 16}, "Output PChannels:"}, {{25, 173, 112, 15}, "Input Monitoring"},
    {{151, 173, 99, 15}, "Output Port"}, {{25, 209, 82, 17}, "MIDI Output"},
    {{25, 252, 225, 15}, "MIDI output offset"}, {{93, 268, 20, 18}, "ms"}, {{25, 305, 225, 16}, ""},
    {{291, 25, 123, 18}, "Number of Voices:"}, {{291, 51, 87, 15}, "Sample Rate:"}, {{525, 68, 22, 17}, "Hz"},
    {{291, 134, 256, 15}, "Default Synthesizer:"}, {{291, 176, 93, 18}, "Core Audio Output:"},
    {{291, 197, 93, 17}, "Buffer frames:"}, {{291, 217, 252, 15}, ""},
    {{291, 257, 252, 14}, ""}, {{291, 272, 252, 14}, ""},
}};
constexpr std::array sampleRates{11025, 22050, 44100, 48000, 96000, 0};
constexpr int customSynth = static_cast<int>(PerformanceOptions::Synthesizer::custom);

NSRect nativeRect(Rect frame) { return NSMakeRect(frame.x, frame.y, frame.width, frame.height); }

int parsedNumber(std::string_view input, int fallback) {
    const auto first = input.find_first_not_of(" \r\t\n");
    if (first == std::string_view::npos) return fallback;
    input = input.substr(first, input.find_last_not_of(" \r\t\n") - first + 1);
    int value = 0;
    const auto end = input.data() + input.size();
    const auto parsed = std::from_chars(input.data(), end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end ? value : fallback;
}

int integer(std::string_view field, std::string_view input, int minimum, int maximum) {
    const auto value = parsedNumber(input, minimum - 1);
    if (value < minimum || value > maximum)
        throw std::runtime_error(std::format("{} must be between {} and {}.", field, minimum, maximum));
    return value;
}

void paintNumberBorder(sequence::Painter& painter, Rect frame, bool enabled) {
    paintPropertyNumberBevel(painter, frame, enabled, 0xffffffff);
    if (enabled) painter.fill({frame.right() - 1, frame.y + 1, 1, frame.height - 2}, 0xff8b9497);
}

struct Menu {
    std::vector<ClassicPopupItem> items;
    std::vector<std::optional<std::string>> devices;
    int selected = 1;

    void add(std::string name, bool enabled = true) {
        const auto height = classicDialogCaptionHeight(name, 11, 10.6f);
        items.push_back({static_cast<int>(items.size() + 1), std::move(name), height, enabled});
    }

    void addDevice(std::string name, std::optional<std::string> id) {
        add(std::move(name));
        devices.push_back(std::move(id));
    }

    const std::optional<std::string>& device() const { return devices.at(static_cast<std::size_t>(selected - 1)); }

    std::string caption() const {
        if (selected <= 0 || static_cast<std::size_t>(selected) > items.size()) return {};
        return items[static_cast<std::size_t>(selected - 1)].caption;
    }

    void selectDevice(const std::optional<std::string>& id) {
        const auto found = std::ranges::find(devices, id);
        selected = found == devices.end() ? 1 : static_cast<int>(found - devices.begin() + 1);
    }
};

Menu deviceMenu(const std::vector<engine::MidiDevice>& devices, const std::string& selected,
                const char* defaultLabel, bool followsInput = false) {
    Menu menu;
    menu.addDevice(defaultLabel, std::string{});
    for (const auto& device : devices)
        menu.addDevice(device.name, device.id);
    const auto found = std::ranges::find(devices, selected, &engine::MidiDevice::id);
    if (!selected.empty() && found == devices.end()) menu.addDevice("Disconnected (saved device)", selected);
    if (followsInput) menu.addDevice("Same as MIDI Input", std::nullopt);
    menu.selectDevice(selected);
    return menu;
}
}

struct PerformanceOptionsWindow::Impl {
    Impl(PerformanceOptions original, std::vector<engine::MidiDevice> inputs, const std::vector<engine::MidiDevice>& outputs,
            const std::vector<engine::MidiDevice>& audioOutputs, const engine::AudioStats& stats,
            const std::string& audioPath, bool canChange, Translate translate)
        : inputDevices(std::move(inputs)), echoRoutes(original.midi.echoRoutes), translateLabel(std::move(translate)),
          canChangeAudio(canChange), activeRate(stats.sampleRate > 0 ? static_cast<int>(std::lround(stats.sampleRate)) : 44100),
          echoOn(original.midi.echo || original.midi.thru), keepLatency(original.persistLatency),
          soundFont(std::move(original.soundFontPath)), title(translateLabel("MIDI/Performance Options")),
          surface([this](auto& painter) { paint(painter); }, {.unavailableMessage = "MIDI/Performance Options unavailable",
              .failureVariable = "PRODUCER_PERFORMANCE_OPTIONS_SURFACE_FAILURE", .surfaceName = "MIDI/Performance Options",
              .stackBelowSubviews = true}) {
        menus[input] = deviceMenu(inputDevices, original.midi.inputId, "None");
        menus[output] = deviceMenu(outputs, original.midi.outputId, "None");
        menus[audioOutput] = deviceMenu(audioOutputs, original.audioDevice, "System Default");
        const auto& firstEcho = echoRoutes.front().inputId;
        menus[echoInput] = deviceMenu(inputDevices, firstEcho.value_or(""), "None",
            !inputDevices.empty() || (!firstEcho && !original.midi.inputId.empty()));
        if (firstEcho || !original.midi.inputId.empty()) menus[echoInput].selectDevice(firstEcho);
        for (const auto* mode : {"Internal synth", "MIDI Thru", "Synth + Thru"}) menus[monitoring].add(mode);
        menus[monitoring].selected = original.echoMode;
        for (const auto* name : {"Producer PCM and built-in tones", "Microsoft GS Wavetable Synth (Windows only)",
            "Microsoft MIDI Mapper (Windows only)", "Microsoft Synthesizer (Windows only)", "GeneralUser GS (SoundFont)",
            "SoundFont file…", "HALion 7 (VST3)", "HALion Sonic 7 (VST3)"}) menus[synth].add(name);
        for (int index = 1; index <= 3; ++index) menus[synth].items[static_cast<std::size_t>(index)].enabled = false;
        menus[synth].selected = static_cast<int>(original.synthesizer);
        selectedRate = static_cast<std::size_t>(std::ranges::find(sampleRates, original.rate) - sampleRates.begin());
        if (selectedRate == sampleRates.size()) customRate = std::to_string(original.rate);

        for (std::size_t index = 0; index < faces.size(); ++index) {
            const auto field = static_cast<Field>(index);
            fieldFrames[field] = faces[field].frame;
            captions[field] = translateLabel(faces[field].title);
            if (faces[field].kind == Kind::number) addNumber(field);
            else addButton(field);
        }
        setNumber(inputPort, original.midi.inputPort + 1);
        setNumber(outputPort, original.midi.outputPort + 1);
        setNumber(latency, original.midi.latencyAdjustmentMs);
        setNumber(voices, original.voices);
        setNumber(otherRate, original.rate ? original.rate : activeRate);
        setNumber(buffer, original.buffer);
        for (std::size_t index = 0; index < groups.size(); ++index) groupText[index] = translateLabel(groups[index].text);
        for (std::size_t index = 0; index < labels.size(); ++index) labelText[index] = translateLabel(labels[index].text);
        labelText[measured] = stats.outputReady && stats.sampleRate > 0
            ? std::format("Core Audio output latency: {:.1f} ms", 1000.0 * stats.synth.outputLatencySamples / stats.sampleRate)
            : translateLabel("Audio output unavailable");
        labelText[activeStatus] = canChangeAudio ? stats.outputReady
            ? std::format("Active: {:.0f} Hz / {} frames, {} voices", stats.sampleRate, stats.bufferFrames, stats.synth.voices)
            : translateLabel("0 frames uses the device default.")
            : translateLabel("Stop playback or capture to change audio settings.");
        labelText[download] = std::format("Loaded sample PCM: {:.1f} KiB", static_cast<double>(stats.synth.loadedPcmBytes) / 1024);
        labelText[path] = "AudioPath: " + audioPath;
        for (std::size_t index = 0; index < labels.size(); ++index)
            labelViews[index] = addClassicDialogLabel(root, labels[index].frame, labelText[index].c_str());
        const auto bufferHelp = translateLabel("0 uses the audio device's default buffer size");
        numbers[buffer]->setTooltip(bufferHelp);
        buttons[persistLatency].toolTip = [NSString stringWithUTF8String:
            translateLabel("Keep the MIDI output offset when the default AudioPath changes.").c_str()];
        refresh();
    }

    ~Impl() {
        filePanel.reset();
        advancedWindow.reset();
        window.close();
        [root release];
    }

    bool customSoundFont() const { return menus[synth].selected == customSynth; }

    void addNumber(Field field) {
        PropertyNumberInput::Actions actions;
        actions.cancel = [this] { window.finish(0); };
        actions.tab = [this, field](bool backwards) { advance(field, backwards); };
        actions.returnPressed = [this] { accept(); };
        actions.submitOnTab = false;
        actions.spinsWithArrowKeys = false;
        actions.handlesTabKey = true;
        actions.focusChanged = [this, field] { surface.invalidate(fieldFrames[field]); };
        actions.change = [this, field](const std::string&) {
            if (field == inputPort && !echoRoutes.front().port)
                echoRangeChanged();
        };
        numbers[field] = std::make_unique<PropertyNumberInput>(captions[field], 6, std::move(actions),
            field == latency ? "0123456789-" : "0123456789", 11, sequence::Point{2, 1},
            PropertyNumberInput::Selection::blue, false);
        numbers[field]->setDrawsUnfocusedText(false);
    }

    void addButton(Field field) {
        ProducerClassicDialogButton* control = nil;
        switch (faces[field].kind) {
        case Kind::choice: {
            auto* choice = [ProducerClassicDialogChoice new];
            choice->selectedCaption = [this, field] { return menus[field].caption(); };
            choice->openOnMouseDown = [this, field] { openChoices(field, true); };
            control = choice;
            break;
        }
        case Kind::check: control = [ProducerClassicDialogCheckBox new]; break;
        case Kind::radio: control = [ProducerClassicDialogRadio new]; break;
        case Kind::range: {
            auto* range = [ProducerClassicDialogReadout new];
            range->displayedValue = [this] { return echoPChannelRange(shownEchoPort()); };
            control = range;
            break;
        }
        case Kind::spin: {
            auto* spin = [ProducerClassicSpinButton new];
            spin.initialDelay = 0.45;
            spin.repeatInterval = 0.09;
            spin->preservesMouseFocus = YES;
            control = spin;
            break;
        }
        default: control = [ProducerClassicExactButton new]; break;
        }
        control.frame = nativeRect(fieldFrames[field]);
        control.title = [NSString stringWithUTF8String:captions[field].c_str()];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->redraw = [this, field] { surface.invalidate(fieldFrames[field]); };
        control->activate = [this, field] { activate(field); };
        buttons[field] = control;
        [root addSubview:control];
        [control release];
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        for (std::size_t index = 0; index < numbers.size(); ++index) {
            if (!numbers[index]) continue;
            const auto frame = fieldFrames[index];
            numbers[index]->attach(root, {frame.x + 1, frame.y + 1, frame.width - 2, frame.height - 2});
        }
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        focus(ok);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        advancedWindow.reset();
        filePanel.reset();
        for (auto field : {echoUp, echoDown, latencyUp, latencyDown, voicesUp, voicesDown})
            [static_cast<ProducerClassicSpinButton*>(buttons[field]) stopRepeating];
        for (auto& number : numbers)
            if (number) number->detach();
        surface.detach();
        [root removeFromSuperview];
    }

    bool enabled(Field field) const {
        switch (field) {
        case inputPort: return menus[input].selected > 1;
        case outputPort: return menus[output].selected > 1;
        case echoUp: return shownEchoPort() < 255;
        case echoDown: return shownEchoPort() > 0;
        case otherRate: return canChangeAudio && selectedRate == sampleRates.size();
        case voices: case voicesUp: case voicesDown: case synth: case browse: case audioOutput: case buffer:
            return canChangeAudio;
        default:
            return faces[field].kind != Kind::radio || canChangeAudio;
        }
    }

    bool checked(Field field) const {
        if (field == echoEnabled) return echoOn;
        if (field == persistLatency) return keepLatency;
        return faces[field].kind == Kind::radio && static_cast<std::size_t>(field - rate11) == selectedRate;
    }

    void refresh() {
        fieldFrames[synth].width = customSoundFont() ? 175 : faces[synth].frame.width;
        buttons[synth].frame = nativeRect(fieldFrames[synth]);
        buttons[browse].hidden = !customSoundFont();
        auto& custom = menus[synth].items[customSynth - 1];
        custom.caption = soundFont.empty() ? "SoundFont file…" : std::filesystem::path(soundFont).filename().string();
        for (std::size_t index = 0; index < faces.size(); ++index) {
            const auto field = static_cast<Field>(index);
            if (auto& number = numbers[field]) {
                number->update(number->text(), enabled(field), true);
            } else {
                auto* button = buttons[field];
                button.enabled = enabled(field);
                if (faces[field].kind == Kind::check || faces[field].kind == Kind::radio) {
                    const auto state = checked(field) ? NSControlStateValueOn : NSControlStateValueOff;
                    if (button.state != state) {
                        button.state = state;
                        NSAccessibilityPostNotification(button, NSAccessibilityValueChangedNotification);
                    }
                }
            }
        }
        surface.invalidate(bounds);
    }

    void setNumber(Field field, int value) { numbers[field]->update(std::to_string(value), enabled(field), true); }

    unsigned inputPortIndex() const {
        return static_cast<unsigned>(std::clamp(parsedNumber(numbers[inputPort]->text(), 1), 1, 256) - 1);
    }

    unsigned shownEchoPort() const { return echoRoutes.front().port.value_or(inputPortIndex()); }

    void echoRangeChanged() {
        buttons[echoUp].enabled = enabled(echoUp);
        buttons[echoDown].enabled = enabled(echoDown);
        NSAccessibilityPostNotification(buttons[echoRange], NSAccessibilityValueChangedNotification);
        surface.invalidate({139, 151, 111, 18});
    }

    void step(Field field, int delta) {
        if (field == echoRange) {
            const auto old = shownEchoPort();
            const auto port = static_cast<unsigned>(std::clamp(static_cast<int>(old) + delta, 0, 255));
            if (port == old) return;
            echoRoutes.front().port = port;
            selectRange = true;
            focus(echoRange);
            echoRangeChanged();
            return;
        }
        const auto current = parsedNumber(numbers[field]->text(), 0);
        const auto value = field == latency ? std::clamp(current + delta, -1000, 1000)
            : std::clamp(current + delta, 1, static_cast<int>(engine::maximumSynthVoices));
        setNumber(field, value);
        surface.invalidate(fieldFrames[field]);
    }

    void setRate(Field id) {
        if (selectedRate == sampleRates.size()) customRate = numbers[otherRate]->text();
        selectedRate = static_cast<std::size_t>(id - rate11);
        if (selectedRate == sampleRates.size()) {
            numbers[otherRate]->update(customRate.value_or(numbers[otherRate]->text()), enabled(otherRate), false);
        } else {
            const auto rate = sampleRates[selectedRate];
            setNumber(otherRate, rate ? rate : activeRate);
        }
        refresh();
    }

    engine::MidiEchoRoutes echoDraft() const {
        auto draft = echoRoutes;
        draft.front().inputId = menus[echoInput].device();
        return draft;
    }

    void showAdvanced() {
        EchoRoutesWindow::Routes routes;
        for (const auto& route : echoDraft()) routes.push_back({route.inputId, route.port});
        std::vector<EchoRoutesWindow::Device> devices;
        devices.reserve(inputDevices.size());
        for (const auto& inputDevice : inputDevices) devices.push_back({inputDevice.id, inputDevice.name});
        auto dialog = std::make_unique<EchoRoutesWindow>(std::move(routes), std::move(devices), inputPortIndex(),
            !inputDevices.empty() || !menus[input].device().value_or("").empty(), translateLabel);
        if (dialog->show(root, [this](std::optional<EchoRoutesWindow::Routes> changed) {
            if (changed) {
                for (std::size_t index = 0; index < echoRoutes.size(); ++index) {
                    auto& route = changed->at(index);
                    echoRoutes[index] = {std::move(route.inputId), route.port};
                }
                menus[echoInput].selectDevice(echoRoutes.front().inputId);
                echoRangeChanged();
                refresh();
            }
            focus(advanced);
        })) advancedWindow = std::move(dialog);
    }

    void chooseSoundFont() {
        if (filePanel) return;
        filePanel = std::make_unique<AppKitFilePanel>(AppKitFilePanel::Mode::open, AppKitFilePanel::Options{
            translateLabel("Choose a SoundFont"), soundFont, {"sf2"}, translateLabel("Choose a file with an allowed extension.")},
            [this](const auto& selection) {
                filePanel.reset();
                std::error_code error;
                if (!selection.paths.empty() && std::filesystem::is_regular_file(selection.paths.front(), error)) {
                    soundFont = selection.paths.front().string();
                    refresh();
                }
                focus(browse);
            });
    }

    void setExpanded(Field field, bool expanded) {
        [static_cast<ProducerClassicDialogChoice*>(buttons[field]) setChoiceExpanded:expanded];
        openField = expanded ? std::optional(field) : std::nullopt;
        NSAccessibilityPostNotification(buttons[field], NSAccessibilityLayoutChangedNotification);
        surface.invalidate(fieldFrames[field]);
    }

    void select(Field field, int id) {
        menus[field].selected = id;
        NSAccessibilityPostNotification(buttons[field], NSAccessibilityValueChangedNotification);
        refresh();
    }

    void openChoices(Field field, bool mouseDown = false) {
        if (popup.visible() || !enabled(field)) return;
        const auto& menu = menus[field];
        const auto frame = fieldFrames[field];
        auto width = static_cast<int>(frame.width);
        for (const auto& item : menu.items)
            width = std::max(width, 4 + static_cast<int>(std::ceil(
                sequence::measureText(item.caption, sequence::Font::caption, item.textHeight))));
        ClassicPopupOptions settings{frame, field == synth ? 12 : 11, width, menu.selected, 0xff0066b8,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        settings.accessibilityLabel = captions[field];
        settings.openedOnMouseDown = mouseDown;
        if (popup.open(root, std::move(settings), menu.items, [this, field](int id) {
            setExpanded(field, false);
            if (id > 0) select(field, id);
            focus(field);
        })) setExpanded(field, true);
    }

    void focus(Field field) {
        if (auto& number = numbers[field]) number->focus();
        else [root.window makeFirstResponder:buttons[field]];
    }

    void advance(Field id, bool backwards) {
        auto next = id == fieldCount ? (backwards ? 0u : static_cast<unsigned>(fieldCount - 1))
                                     : static_cast<unsigned>(id);
        do { next = (next + fieldCount + (backwards ? fieldCount - 1 : 1)) % fieldCount; }
        while (faces[next].kind == Kind::spin || (next == browse && !customSoundFont()) || !enabled(static_cast<Field>(next)));
        if (next == echoRange) selectRange = false;
        focus(static_cast<Field>(next));
    }

    void nudge(Field field, int delta) {
        if (field == echoRange) { step(field, delta); return; }
        if (faces[field].kind == Kind::radio) {
            const auto count = static_cast<int>(rateCustom - rate11 + 1);
            const auto next = static_cast<Field>(rate11 + (static_cast<int>(field - rate11) + delta + count) % count);
            setRate(next);
            focus(next);
        } else if (faces[field].kind == Kind::choice) {
            const auto& menu = menus[field];
            auto candidate = menu.selected;
            while ((candidate += delta) >= 1 && static_cast<std::size_t>(candidate) <= menu.items.size()) {
                if (menu.items[static_cast<std::size_t>(candidate - 1)].enabled) {
                    select(field, candidate);
                    break;
                }
            }
        }
    }

    void activate(Field field) {
        if (!enabled(field)) return;
        if (faces[field].kind == Kind::choice) { openChoices(field); return; }
        if (faces[field].kind == Kind::radio) { setRate(field); return; }
        switch (field) {
        case echoEnabled: echoOn = !echoOn; break;
        case persistLatency: keepLatency = !keepLatency; break;
        case echoRange: selectRange = false; surface.invalidate(fieldFrames[field]); return;
        case echoUp: step(echoRange, 1); return;
        case echoDown: step(echoRange, -1); return;
        case latencyUp: step(latency, 1); return;
        case latencyDown: step(latency, -1); return;
        case voicesUp: step(voices, 1); return;
        case voicesDown: step(voices, -1); return;
        case resetLatency: setNumber(latency, 0); break;
        case advanced: showAdvanced(); return;
        case browse: chooseSoundFont(); return;
        case cancel: window.finish(0); return;
        case ok: accept(); return;
        default: return;
        }
        refresh();
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        if (std::ranges::any_of(numbers, [](const auto& number) { return number && number->focused(); })) return event;
        const auto code = event.keyCode;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        auto* first = root.window.firstResponder;
        const auto found = std::ranges::find(buttons, first);
        const auto field = !first || found == buttons.end() ? fieldCount : static_cast<Field>(found - buttons.begin());
        const bool choice = field < fieldCount && faces[field].kind == Kind::choice;
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) advance(field, modifiers != 0);
        else if (code == 13 && modifiers == NSEventModifierFlagCommand) window.finish(0);
        else if (code == 125 && modifiers == NSEventModifierFlagOption && choice) openChoices(field);
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (choice && (code == 36 || code == 76 || code == 118)) openChoices(field);
        else if (code == 36 || code == 76) activate(field == cancel ? cancel : ok);
        else if (field < fieldCount && code == 49) activate(field);
        else if (field < fieldCount && code >= 123 && code <= 126) nudge(field, code == 124 || code == 125 ? 1 : -1);
        else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        for (std::size_t index = 0; index < groups.size(); ++index)
            paintPropertyFrame(painter, groups[index].frame, groupText[index]);
        for (std::size_t index = 0; index < labels.size(); ++index) {
            const auto& text = labelText[index];
            painter.text(labels[index].frame, text, sequence::Font::caption, classicDialogCaptionHeight(text),
                index == hertz && !enabled(otherRate) ? 0xff808080u : 0xff000000u);
        }
        const auto first = root.window.firstResponder;
        for (std::size_t index = 0; index < faces.size(); ++index) {
            const auto field = static_cast<Field>(index);
            if (field == browse && !customSoundFont()) continue;
            const auto frame = fieldFrames[field];
            const auto allowsInput = enabled(field);
            const auto* button = buttons[field];
            const auto focusOnControl = button && first == button;
            const auto down = button && button->pressed == YES;
            const auto& label = captions[field];
            switch (faces[field].kind) {
            case Kind::choice: {
                const auto value = menus[field].caption();
                paintClassicCombo(painter, frame, {.caption = value, .textHeight = classicDialogCaptionHeight(value, 11, 10.6f),
                    .background = allowsInput ? 0xffffffffu : 0xfff0f0f0u, .arrowInk = allowsInput ? 0xff000000u : 0xff808080u,
                    .enabled = allowsInput, .focused = allowsInput && focusOnControl, .popupOpen = openField == field});
                break;
            }
            case Kind::number: {
                paintNumberBorder(painter, frame, allowsInput);
                const auto inset = frame.height == 17 ? 0.5f : 1.0f;
                if (!numbers[field]->focused())
                    painter.text({frame.x + 4, frame.y - inset, frame.width - 8, frame.height}, numbers[field]->text(),
                        sequence::Font::caption, 11, allowsInput ? 0xff000000u : 0xff808080u);
                break;
            }
            case Kind::range: {
                const auto text = echoPChannelRange(shownEchoPort());
                const auto selected = focusOnControl && selectRange;
                const Rect textBounds{frame.x + 4, frame.y, frame.width - 8, frame.height - 2};
                paintNumberBorder(painter, frame, true);
                if (selected)
                    painter.fill({textBounds.x, textBounds.y + 1, sequence::measureText(text, sequence::Font::caption, 11),
                        textBounds.height - 2}, 0xff0a64ad);
                painter.text(textBounds, text, sequence::Font::caption, 11, selected ? 0xffffffffu : 0xff000000u);
                break;
            }
            case Kind::check: paintPropertyCheck(painter, frame, label, classicDialogCaptionHeight(label), allowsInput,
                checked(field), down, focusOnControl); break;
            case Kind::radio: paintPropertyRadioButton(painter, frame, label, classicDialogCaptionHeight(label), allowsInput,
                checked(field), down, focusOnControl); break;
            case Kind::spin: paintPropertySpin(painter, frame, field == echoUp || field == latencyUp || field == voicesUp,
                allowsInput, down); break;
            case Kind::button: paintClassicButton(painter, frame, {label, classicDialogCaptionHeight(label), allowsInput,
                false, down, field == ok ? first != buttons[cancel] : field == cancel && focusOnControl, focusOnControl});
            }
        }
    }

    PerformanceOptions values() const {
        PerformanceOptions result;
        result.echoMode = menus[monitoring].selected;
        const int mode = echoOn ? result.echoMode : 0;
        result.midi = {menus[input].device().value_or(""), menus[output].device().value_or(""),
            static_cast<unsigned>(integer("Input Port", numbers[inputPort]->text(), 1, 256) - 1),
            static_cast<unsigned>(integer("Output Port", numbers[outputPort]->text(), 1, 256) - 1),
            bool(mode & 1), bool(mode & 2), integer("MIDI output offset", numbers[latency]->text(), -1000, 1000), echoDraft()};
        result.audioDevice = menus[audioOutput].device().value_or("");
        result.persistLatency = keepLatency;
        result.rate = selectedRate == sampleRates.size()
            ? integer("Other Sample Rate", numbers[otherRate]->text(), 8000, 384000) : sampleRates[selectedRate];
        result.buffer = integer("Buffer", numbers[buffer]->text(), 0, 8192);
        if (result.buffer && result.buffer < 16) throw std::runtime_error("Buffer must be 0 or at least 16 frames.");
        result.voices = static_cast<unsigned>(integer("Number of Voices", numbers[voices]->text(), 1, engine::maximumSynthVoices));
        result.synthesizer = static_cast<PerformanceOptions::Synthesizer>(menus[synth].selected);
        result.soundFontPath = soundFont;
        if (customSoundFont() && soundFont.empty()) throw std::runtime_error("Choose a SoundFont (.sf2) file.");
        return result;
    }

    void accept() {
        try { result = values(); }
        catch (const std::exception& error) { result = std::string(error.what()); }
        window.finish(1);
    }

    std::vector<engine::MidiDevice> inputDevices;
    engine::MidiEchoRoutes echoRoutes;
    Translate translateLabel;
    const bool canChangeAudio;
    const int activeRate;
    bool echoOn, keepLatency, selectRange = false;
    std::size_t selectedRate = 0;
    std::optional<std::string> customRate;
    std::string soundFont;
    const std::string title;
    std::array<Menu, fieldCount> menus;
    std::array<Rect, fieldCount> fieldFrames;
    std::array<std::string, fieldCount> captions;
    std::array<std::string, groups.size()> groupText;
    std::array<std::string, captionCount> labelText;
    std::array<NSTextField*, captionCount> labelViews{};
    std::array<ProducerClassicDialogButton*, fieldCount> buttons{};
    std::array<std::unique_ptr<PropertyNumberInput>, fieldCount> numbers;
    std::optional<Field> openField;
    std::optional<Result> result;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    id monitor = nil;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
    std::unique_ptr<AppKitFilePanel> filePanel;
    std::unique_ptr<EchoRoutesWindow> advancedWindow;
};

PerformanceOptionsWindow::PerformanceOptionsWindow(PerformanceOptions options, std::vector<engine::MidiDevice> inputs,
    std::vector<engine::MidiDevice> outputs, std::vector<engine::MidiDevice> audioOutputs, const engine::AudioStats& stats,
    std::string audioPath, bool canChangeAudio, const Translate& translate)
    : impl_(std::make_unique<Impl>(std::move(options), std::move(inputs), outputs, audioOutputs, stats, audioPath,
        canChangeAudio, translate)) {}

PerformanceOptionsWindow::~PerformanceOptionsWindow() = default;

bool PerformanceOptionsWindow::show(void* owner, Apply apply) {
    auto* dialog = impl_.get();
    return dialog->window.show(hostForClassicDialog(static_cast<NSView*>(owner)), dialog->title.c_str(),
        static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [dialog](void* view) { return dialog->attach(static_cast<NSView*>(view)); },
        [dialog] { dialog->detach(); },
        [dialog, apply = std::move(apply)](int result) {
            if (result == 1 && dialog->result && apply) apply(std::move(*dialog->result));
        }, AppKitModalCaption::system);
}

bool PerformanceOptionsWindow::active() const { return impl_->window.active(); }

bool PerformanceOptionsWindow::snapshot(const char* path) const {
    if (!impl_->window.visible()) return false;
    if (impl_->advancedWindow && impl_->advancedWindow->snapshot(path)) return true;
    return impl_->popup.visible() ? impl_->popup.writePNG(path) : snapshotClassicDialogView(impl_->root, path);
}

}
