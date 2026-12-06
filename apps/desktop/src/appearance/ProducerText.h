#pragma once

#include <juce_core/juce_core.h>

inline float producerJapaneseTextHeight(juce::StringRef text, float defaultHeight, float japaneseHeight) {
    for (auto characters = text.text; !characters.isEmpty();) {
        const auto ch = characters.getAndAdvance();
        if ((ch >= 0x3040 && ch <= 0x30ff) || (ch >= 0x3400 && ch <= 0x9fff) ||
            (ch >= 0xf900 && ch <= 0xfaff) || (ch >= 0xff66 && ch <= 0xff9f))
            return japaneseHeight;
    }
    return defaultHeight;
}

inline float producerActionTextHeight(juce::StringRef text) {
    return juce::LocalisedStrings::getCurrentMappings() ? producerJapaneseTextHeight(text, 12.0f, 9.0f) : 12.0f;
}
