#include "MenuCommandBinding.h"

#include "NativeApplicationCommands.h"

namespace desktop {

void bindMenuCommand(MenuModel::Item& item, NativeApplicationCommands& manager) {
    const auto id = item.itemID;
    const auto* command = manager.registeredCommand(id);
    if (!command) return;
    item.invokeCommand = [&manager, id] {
        using Invocation = NativeApplicationCommands::Invocation;
        manager.invoke(Invocation(id, Invocation::fromMenu), true);
    };
    const auto& keys = command->defaultKeypresses;
    if (item.shortcutKeyDescription.isEmpty()) {
        juce::StringArray descriptions;
        for (const auto& key : keys) {
            const auto& caption = key.captionWithIcons;
            descriptions.add(caption.length() == 1 && caption[0] < 128 ? "shortcut: '" + caption + "'" : caption);
        }
        item.shortcutKeyDescription = descriptions.joinIntoString(", ");
    }
    if (!keys.empty()) item.keyEquivalent = keys.front().menuKey;
}

void addMenuCommand(MenuModel& menu, NativeApplicationCommands& manager, int id, juce::String label) {
    const auto info = manager.commandInfo(id);
    if (!info) return;
    MenuModel::Item item(label.isNotEmpty() ? std::move(label) : info->shortName);
    item.itemID = id;
    item.isEnabled = (info->flags & NativeApplicationCommands::Description::isDisabled) == 0;
    item.isTicked = (info->flags & NativeApplicationCommands::Description::isTicked) != 0;
    bindMenuCommand(item, manager);
    menu.addItem(std::move(item));
}

}
