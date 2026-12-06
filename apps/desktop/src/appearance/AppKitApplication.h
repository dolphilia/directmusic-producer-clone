#pragma once

#include <functional>

namespace desktop {

int runAppKitApplication(std::function<void()> launch, std::function<void()> requestQuit,
                         std::function<int()> shutdown);
void stopAppKitApplication();
bool optionKeyIsDown();

} // namespace desktop
