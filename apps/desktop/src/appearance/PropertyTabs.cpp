#include "PropertyTabs.h"
#include "PropertyFrame.h"
#include "SequenceRaster.h"

#include <algorithm>
#include <cmath>

namespace desktop {

void PropertyTabs::add(const juce::String& source) {
    auto caption = TRANS(source);
    if (caption.isEmpty()) return;
    captions_.push_back(std::move(caption));
    if (current_ < 0) current_ = 0;
}

void PropertyTabs::clearTabs() {
    captions_.clear();
    current_ = -1;
}

void PropertyTabs::select(int index) {
    current_ = index >= 0 && std::cmp_less(index, captions_.size()) ? index : -1;
}

juce::String PropertyTabs::tabCaption(int index) const {
    return index >= 0 && std::cmp_less(index, captions_.size()) ? captions_[static_cast<std::size_t>(index)] : juce::String{};
}

int PropertyTabs::preferredTabWidth(int index) const {
    const auto caption = tabCaption(index);
    if (caption.isEmpty()) return 0;
    if (const auto width = fixedPropertyTabWidth(style_, caption, index)) return *width;
    const auto height = producerJapaneseTextHeight(caption, 12.0f, propertyTabJapaneseHeight);
    const auto text = sequence::measureText(caption.toRawUTF8(), sequence::Font::caption, height);
    return std::max(42, static_cast<int>(std::ceil(text)) + 2 * propertyTabCaptionInset(style_) + 3);
}

}
