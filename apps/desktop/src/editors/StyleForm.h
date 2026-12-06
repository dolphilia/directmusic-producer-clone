#pragma once

#include <juce_core/juce_core.h>
#include <producer/formats/style.h>
#include <charconv>
#include <span>
#include <stdexcept>

#include "NativeStyleForm.h"

namespace styleform {

inline long long integer(const juce::String& text,long long low,long long high) {
    const auto input=text.trim().toStdString();long long value=0;
    const auto result=std::from_chars(input.data(),input.data()+input.size(),value);
    if(result.ec!=std::errc{}||result.ptr!=input.data()+input.size()||value<low||value>high)
        throw std::runtime_error("Enter a whole number within the field's range");
    return value;
}
inline producer::formats::directmusic::StyleMeter meter(const StyleForm& form,std::size_t first) {
    return {static_cast<unsigned>(integer(form.value(first),1,255)),static_cast<unsigned>(integer(form.value(first+1),1,256)),
        static_cast<unsigned>(integer(form.value(first+2),1,65535))};
}
inline void addMeter(StyleForm& form,producer::formats::directmusic::StyleMeter value) {
    form.add("Beats per Measure",juce::String(value.beats));form.add("Beat Denominator",juce::String(value.denominator));
    form.add("Grids per Beat",juce::String(value.grids));
}

} // namespace styleform
