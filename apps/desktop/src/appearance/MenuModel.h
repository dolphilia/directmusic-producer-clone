#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace desktop {

class MenuModel {
public:
    struct KeyEquivalent {
        std::string key;
        bool command = false;
        bool shift = false;
        bool option = false;
        bool control = false;
    };

    struct Item {
        Item() = default;
        explicit Item(juce::String label) : text(std::move(label)), itemID(-1) {}

        Item&& setID(int id) && { itemID = id; return std::move(*this); }
        Item&& setEnabled(bool enabled) && { isEnabled = enabled; return std::move(*this); }

        juce::String text, shortcutKeyDescription;
        std::shared_ptr<MenuModel> subMenu;
        std::function<void()> action;
        std::function<void()> invokeCommand;
        KeyEquivalent keyEquivalent;
        int itemID = 0;
        bool isEnabled = true;
        bool isTicked = false;
        bool isSeparator = false;
    };

    void addItem(Item item) { items_.push_back(std::move(item)); }

    void addItem(int id, juce::String label, bool enabled = true, bool ticked = false) {
        auto& item = items_.emplace_back(std::move(label));
        item.itemID = id;
        item.isEnabled = enabled;
        item.isTicked = ticked;
    }

    void addItem(juce::String label, bool enabled, bool ticked, std::function<void()> action) {
        auto& item = items_.emplace_back(std::move(label));
        item.isEnabled = enabled;
        item.isTicked = ticked;
        item.action = std::move(action);
    }

    void addItem(juce::String label, std::function<void()> action) {
        addItem(std::move(label), true, false, std::move(action));
    }

    void addSubMenu(juce::String label, MenuModel submenu, bool enabled = true) {
        auto& item = items_.emplace_back(std::move(label));
        item.itemID = 0;
        item.isEnabled = enabled && submenu.getNumItems() > 0;
        item.subMenu = std::make_shared<MenuModel>(std::move(submenu));
    }

    void addSeparator() {
        if (!items_.empty() && !items_.back().isSeparator)
            items_.emplace_back().isSeparator = true;
    }

    int getNumItems() const {
        return static_cast<int>(std::count_if(items_.begin(), items_.end(), [](const auto& item) { return !item.isSeparator; }));
    }

    bool containsAnyActiveItems() const {
        return std::any_of(items_.begin(), items_.end(), [](const auto& item) {
            return item.subMenu ? item.subMenu->containsAnyActiveItems() : !item.isSeparator && item.isEnabled;
        });
    }

    std::span<const Item> items() const { return items_; }

private:
    std::vector<Item> items_;
};

}
