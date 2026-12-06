#pragma once

#include "MenuModel.h"

namespace juce { class ApplicationCommandManager; }

namespace desktop {

class NativeApplicationCommands;
using ApplicationCommands = NativeApplicationCommands;
void bindMenuCommand(MenuModel::Item&, NativeApplicationCommands&);
void addMenuCommand(MenuModel&, NativeApplicationCommands&, int id, juce::String label = {});

}
