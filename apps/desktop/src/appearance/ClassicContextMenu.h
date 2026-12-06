#pragma once

#include "ClassicChoicePopup.h"
#include "MenuModel.h"
#include "ProducerText.h"
#include "SequenceView.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <span>
#include <utility>
#include <vector>

namespace desktop {

class ClassicContextMenu {
public:
    struct Item {
        int id;
        juce::String label;
        bool enabled = true;
        juce::String shortcut{};
        bool checked = false;
        std::vector<Item> submenu{};
        std::string icon{};

        static Item separator() { return {0, {}, false}; }
        static Item heading(juce::String label) { return {0, std::move(label), false}; }
    };
    struct Style {
        bool embed = false;
        bool standard = false;
        int minimumWidth = 0;
        float fontHeight = 0;
        int submenuMinimumWidth = 0;
        bool submenuChevron = false;
        int padding = 2;
        int submenuPadding = 2;
        bool openedOnMouseDown = false;
        bool muteParentHighlight = false;
        bool escapeClosesMenu = false;
        std::string_view (*iconForItem)(int) = nullptr;
        bool retained = false;
        bool bridgeAccessibility = false;
    };

    void openOnScreen(void* host, sequence::Rect anchor, const MenuModel& model, const char* name,
                      const char* failureVariable, Style style, std::function<bool()> sourceAvailable,
                      std::function<void(int)> perform = {});

    void openNative(void* host, sequence::Rect anchor, const MenuModel& model, const char* name, const char* failureVariable,
                    Style style, std::function<bool()> sourceAvailable, std::function<void(int)> perform = {},
                    ClassicMenuBarNavigation menuBarNavigation = {}) {
        std::vector<Command> commands;
        const auto items = copyItems(model, commands, style);
        present(host, anchor, items, name, failureVariable, style,
            [available = std::move(sourceAvailable), commands = std::move(commands), perform = std::move(perform)](int id) {
                if (available && !available()) return;
                if (id <= 0 || std::cmp_greater(id, commands.size())) {
                    if (perform) perform(0);
                    return;
                }
                const auto& command = commands[static_cast<std::size_t>(id - 1)];
                if (command.invoke) command.invoke();
                if (perform) perform(command.id);
                if (command.action) command.action();
            }, std::move(menuBarNavigation));
    }

    void openOnScreen(void* host, sequence::Point position, std::span<const Item> items, const char* name,
                      const char* failureVariable, Style style, std::function<void(int)> perform);

    void openOnScreen(void* host, sequence::Point position, std::initializer_list<Item> items, const char* name,
                      const char* failureVariable, Style style, std::function<void(int)> perform) {
        openOnScreen(host, position, std::span<const Item>(items), name, failureVariable, style, std::move(perform));
    }

    void openNative(void* host, sequence::Rect anchor, std::span<const Item> items, const char* name,
                    const char* failureVariable, Style style, std::function<void(int)> perform) {
        present(host, anchor, items, name, failureVariable, style, std::move(perform));
    }

    bool snapshot(const juce::File& file) const {
        return popup_.visible() && file.getParentDirectory().createDirectory()
            && popup_.writePNG(file.getFullPathName().toRawUTF8());
    }

    bool visible() const { return popup_.visible(); }
    void* accessibilityFocusedItem() const { return popup_.accessibilityFocusedItem(); }
    void close() { popup_.close(); }

private:
    void present(void* host, sequence::Rect anchor, std::span<const Item> items,
                 const char* name, const char* failureVariable, Style style, std::function<void(int)> perform,
                 ClassicMenuBarNavigation menuBarNavigation = {}) {
        if (!host || popup_.visible()) return;

        int width = style.minimumWidth;
        auto rows = layout(items, style, width);
        ClassicPopupOptions options{anchor, style.standard ? 22 : 17, width, 0,
            style.standard ? 0xff0067b8u : 0xff2d91e8u, failureVariable,
            style.standard ? ClassicPopupStyle::standardMenu : ClassicPopupStyle::compactMenu};
        options.embedWhenFits = style.embed;
        options.surfaceName = name;
        options.accessibilityLabel = name;
        options.checkedTitle = TRANS("On").toStdString();
        options.submenuChevron = style.submenuChevron;
        if (style.fontHeight > 0) options.shortcutTextHeight = std::max(1.0f, style.fontHeight - 1);
        options.menuPadding = style.padding;
        options.submenuPadding = style.submenuPadding;
        options.openedOnMouseDown = style.openedOnMouseDown;
        options.muteParentHighlight = style.muteParentHighlight;
        options.escapeClosesMenu = style.escapeClosesMenu;
        options.menuBarNavigation = std::move(menuBarNavigation);
        options.retainedMenu = style.retained;
        options.bridgeMenuAccessibility = style.bridgeAccessibility;
        popup_.open(host, options, std::move(rows), std::move(perform));
    }

    struct Command {
        int id;
        std::function<void()> action;
        std::function<void()> invoke;
    };

    static Item copyCommand(const MenuModel::Item& row, std::vector<Command>& commands, const Style& style) {
        commands.push_back({row.itemID, row.action, row.invokeCommand});
        Item item{static_cast<int>(commands.size()), row.text, row.isEnabled, row.shortcutKeyDescription, row.isTicked};
        if (row.subMenu) item.submenu = copyItems(*row.subMenu, commands, style);
        if (style.iconForItem) item.icon = sequence::bundledControlSvg(style.iconForItem(row.itemID));
        return item;
    }

    static std::vector<Item> copyItems(const MenuModel& model, std::vector<Command>& commands, const Style& style) {
        std::vector<Item> items;
        items.reserve(model.items().size());
        for (const auto& row : model.items()) {
            if (row.isSeparator) items.push_back(Item::separator());
            else items.push_back(copyCommand(row, commands, style));
        }
        return items;
    }

    static std::vector<ClassicPopupItem> layout(std::span<const Item> items, const Style& style, int& width) {
        const auto minimumWidth = width;
        std::vector<ClassicPopupItem> rows;
        rows.reserve(items.size());
        for (const auto& item : items) {
            if (item.id == 0 && item.label.isEmpty()) {
                rows.push_back({.id=0,.caption={},.textHeight=0,.enabled=false,.separator=true});
                continue;
            }
            const auto fontHeight = style.fontHeight > 0 ? style.fontHeight : style.standard ? 13.0f : 12.0f;
            const auto textHeight = producerJapaneseTextHeight(item.label, fontHeight, 11.0f);
            const auto measure = item.shortcut.isEmpty() ? item.label : item.label + "   " + item.shortcut;
            const auto textWidth = sequence::measureText(measure.toRawUTF8(), sequence::Font::caption, textHeight);
            const auto rowWidth = std::max(minimumWidth, static_cast<int>(std::ceil(textWidth)) + (style.standard ? 87 : 39));
            const bool heading = item.id == 0;
            width = std::max(width, heading ? rowWidth + (rowWidth - 4) / 4 : rowWidth);
            auto row = ClassicPopupItem{item.id, item.label.toStdString(), textHeight, item.enabled};
            row.shortcut = item.shortcut.replace(juce::String::charToString(0x21e7), "Shift+").toStdString();
            row.heading = heading;
            row.checked = item.checked;
            row.icon = item.icon;
            if (!item.submenu.empty()) {
                row.submenuWidth = style.submenuMinimumWidth;
                row.submenu = layout(item.submenu, style, row.submenuWidth);
            }
            rows.push_back(std::move(row));
        }
        return rows;
    }

    ClassicChoicePopup popup_;
};

}
