#include "NativeApplicationCommands.h"

#include <algorithm>
#include <utility>

namespace desktop {
namespace {

char16_t normalizedKey(char16_t key) {
    return static_cast<char16_t>(juce::CharacterFunctions::toLowerCase(key));
}

std::pair<juce::String, juce::String> keyLabels(char16_t key) {
    switch (key) {
        case u' ': return {"spacebar", juce::String::charToString(0x2423)};
        case u'\x1b': return {"escape", "escape"};
        case u'\r': return {"return", juce::String::charToString(0x21b5)};
        case u'\x7f': return {"backspace", juce::String::charToString(0x232b)};
        case u'\uf727': return {"insert", "insert"};
        case u'\uf728': return {"delete", juce::String::charToString(0x2326)};
        default:
            if (key >= u'\uf704' && key <= u'\uf726') {
                const auto label = "F" + juce::String(static_cast<int>(key - u'\uf704') + 1);
                return {label, label};
            }
            const auto label = juce::String::charToString(juce::CharacterFunctions::toUpperCase(key));
            return {label, label};
    }
}

}

void NativeApplicationCommands::Description::setInfo(const juce::String& title, const juce::String& help,
                                                     juce::StringRef, int options) {
    shortName = title;
    description = help;
    flags = options;
}

void NativeApplicationCommands::Description::setActive(bool active) {
    if (active) flags &= ~isDisabled;
    else flags |= isDisabled;
}

void NativeApplicationCommands::Description::setTicked(bool ticked) {
    if (ticked) flags |= isTicked;
    else flags &= ~isTicked;
}

void NativeApplicationCommands::Description::addDefaultKeypress(NativeAppKitWindow::KeyStroke key) {
    key.character = normalizedKey(key.character);
    if (!key.character || std::ranges::find(defaultKeypresses, key, &Shortcut::key) != defaultKeypresses.end()) return;
    defaultKeypresses.push_back(shortcutForKey(key));
}

NativeApplicationCommands::Shortcut NativeApplicationCommands::shortcutForKey(KeyStroke key) {
    key.character = normalizedKey(key.character);
    juce::String caption, icons;
    const auto appendModifier = [&](bool used, const char* name, juce::juce_wchar symbol) {
        if (used) {
            caption << name << " + ";
            icons += symbol;
        }
    };
    appendModifier(key.control, "ctrl", 0x2303);
    appendModifier(key.shift, "shift", 0x21e7);
    appendModifier(key.option, "option", 0x2325);
    appendModifier(key.command, "command", 0x2318);
    const auto [label, icon] = keyLabels(key.character);

    MenuModel::KeyEquivalent menuKey;
    if (key.character != u'\x7f' && key.character != u'\uf728')
        menuKey = {juce::String::charToString(key.character).toStdString(), key.command, key.shift, key.option, key.control};
    return {key, caption + label, icons + icon, std::move(menuKey)};
}

NativeApplicationCommands::~NativeApplicationCommands() {
    disconnect();
}

void NativeApplicationCommands::registerCommands(const juce::Array<int>& ids, Describe describe,
                                                 Perform perform, std::function<void()> statusChanged) {
    describe_ = std::move(describe);
    perform_ = std::move(perform);
    statusChanged_ = std::move(statusChanged);
    commands_.clear();
    commands_.reserve(static_cast<std::size_t>(ids.size()));
    for (const auto id : ids) {
        if (registeredCommand(id)) continue;
        describe_(id, commands_.emplace_back(id));
    }
}

void NativeApplicationCommands::disconnect() {
    cancelPendingUpdate();
    statusChanged_ = {};
    perform_ = {};
    describe_ = {};
}

void NativeApplicationCommands::commandStatusChanged() {
    if (statusChanged_) triggerAsyncUpdate();
}

void NativeApplicationCommands::handleAsyncUpdate() {
    listeners_.call([](Listener& listener) { listener.commandStatusChanged(); });
    if (statusChanged_) statusChanged_();
}

const NativeApplicationCommands::Description* NativeApplicationCommands::registeredCommand(int id) const {
    const auto found = std::ranges::find(commands_, id, &Description::commandID);
    return found == commands_.end() ? nullptr : &*found;
}

std::optional<NativeApplicationCommands::Description> NativeApplicationCommands::commandInfo(int id) const {
    if (!describe_ || !registeredCommand(id)) return std::nullopt;
    Description info(id);
    describe_(id, info);
    return info;
}

bool NativeApplicationCommands::canPerform(int id) const {
    const auto info = commandInfo(id);
    return info && (info->flags & Description::isDisabled) == 0;
}

bool NativeApplicationCommands::invoke(const Invocation& invocation, bool asynchronously) {
    if (!perform_) return false;
    const auto info = commandInfo(invocation.commandID);
    if (!info) return false;
    bool accepted = false;
    if ((info->flags & Description::isDisabled) == 0) {
        if (asynchronously) {
            accepted = juce::MessageManager::callAsync([safe = juce::WeakReference(this), invocation] {
                if (safe && safe->perform_ && safe->canPerform(invocation.commandID)) safe->perform_(invocation);
            });
        } else {
            accepted = perform_(invocation);
        }
    }
    commandStatusChanged();
    return accepted;
}

bool NativeApplicationCommands::invokeDirectly(int id, bool asynchronously) {
    return invoke(Invocation(id), asynchronously);
}

bool NativeApplicationCommands::keyPressed(NativeAppKitWindow::KeyStroke key, bool alertOnDisabled) {
    if (!perform_) return false;
    key.character = normalizedKey(key.character);
    bool disabled = false;
    for (const auto& command : commands_) {
        if (std::ranges::find(command.defaultKeypresses, key, &Shortcut::key) == command.defaultKeypresses.end()) continue;
        if (canPerform(command.commandID)) {
            invoke(Invocation(command.commandID, Invocation::fromKeyPress), false);
            return true;
        }
        disabled = true;
    }
    if (disabled && alertOnDisabled) NativeAppKitWindow::playAlertSound();
    return false;
}

}
