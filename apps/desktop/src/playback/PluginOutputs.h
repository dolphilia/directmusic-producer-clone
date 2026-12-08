#pragma once

#include <string>

namespace desktop {
struct PluginOutputRoute {
    unsigned index;
    std::string name,label;
    bool monitor,exportWave;
    bool operator==(const PluginOutputRoute&) const=default;
};
struct PluginOutputRow {
    PluginOutputRoute route;
    bool available;
};
}
