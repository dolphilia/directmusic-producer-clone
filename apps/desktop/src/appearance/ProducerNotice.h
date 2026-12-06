#pragma once

#include "ClassicMessageWindow.h"
#include <juce_core/juce_core.h>

namespace desktop {

inline void showProducerNotice(MessageBoxIcon icon, const juce::String& title,
                               const juce::String& message, void* ownerView = nullptr) {
    ClassicMessageOptions options{title.toStdString(), message.toStdString(), icon,
        {{juce::translate("OK").toStdString(), 1}}, 0, 1, ownerView == nullptr};
    if (!showMessageWindow(ownerView, std::move(options))) juce::Logger::writeToLog(title + " — " + message);
}

}
