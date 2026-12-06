#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class AppKitMainMenu {
public:
    struct Shortcut {
        std::string key;
        bool command = false;
        bool shift = false;
        bool option = false;
        bool control = false;
    };

    struct Item {
        std::string title;
        std::vector<Item> children;
        std::function<void()> action;
        Shortcut shortcut;
        bool enabled = true;
        bool checked = false;
        bool separator = false;
        bool submenu = false;
    };

    struct Group {
        std::string title;
        std::vector<Item> items;
    };

    struct ApplicationMenu {
        std::string name;
        Item settings;
        std::string services;
        std::string hide;
        std::string hideOthers;
        std::string showAll;
        std::string quit;
    };

    using ItemsForGroup = std::function<std::vector<Item>(const std::string&)>;
    using TrackingChanged = std::function<void(bool)>;

    AppKitMainMenu(const ApplicationMenu& application, ItemsForGroup items, TrackingChanged tracking);
    ~AppKitMainMenu();

    void update(std::vector<Group> groups);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace desktop
