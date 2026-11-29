#pragma once

namespace juce {
class Component;
}

namespace desktop {

// Register once per native peer. Removing the peer also removes its observer.
void observeWindowBackingChanges(juce::Component&);

}
