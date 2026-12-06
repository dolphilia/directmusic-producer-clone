#pragma once

#include "../sequence/SequenceRaster.h"

namespace desktop {
inline constexpr float propertyTabJapaneseHeight = 12.9f;

struct PropertyTabFace {
    std::string_view caption;
    float textHeight;
    float captionInset;
    bool selected;
    bool enabled;
    bool pressed;
    bool focused;
    bool wave;
};

void paintPropertyTab(sequence::Painter&, sequence::Rect bounds, const PropertyTabFace&);
void paintWaveDocumentTab(sequence::Painter&, sequence::Rect bounds, const PropertyTabFace&,
                          float indent, std::uint32_t fill, std::uint32_t edge);
void paintPropertyTabOverflow(sequence::Painter&, sequence::Rect bounds, bool highlighted);
void paintPropertyPage(sequence::Painter&, sequence::Rect bounds);
void paintPropertyFrame(sequence::Painter& painter, sequence::Rect bounds, std::string_view title);
void paintPropertySpin(sequence::Painter& painter, sequence::Rect bounds, bool up, bool enabled, bool pressed);
void paintInsetTextFrame(sequence::Painter&, sequence::Rect bounds, bool enabled);
void paintPropertyNumberBevel(sequence::Painter& painter, sequence::Rect bounds, bool enabled,
                              std::uint32_t disabledFill = 0xffe9e9e9);
void paintTimedPositionNumber(sequence::Painter&, sequence::Rect, std::string_view text, float fontSize, bool focused);
enum class PropertySliderAppearance { standard, standardWithFocus, compact };
void paintPropertySlider(sequence::Painter&, sequence::Rect track, float position,
                         PropertySliderAppearance, bool enabled, bool focused);
void paintPropertyRangeLock(sequence::Painter&, sequence::Rect bounds, std::string_view artwork,
                            bool enabled, bool pressed, bool focused);
void paintPropertyCheck(sequence::Painter& painter, sequence::Rect bounds, std::string_view caption,
                        float labelHeight, bool enabled, bool checked, bool pressed, bool focused, bool mixed = false,
                        bool useEnabledColoursWhenDisabled = false);
void paintBoundaryFrame(sequence::Painter&, sequence::Rect bounds, std::string_view title,
                        float titleHeight, std::uint32_t background);
void paintPropertyRadioIndicator(sequence::Painter&, sequence::Rect circle, bool enabled, bool checked, bool pressed);
void paintPropertyRadioButton(sequence::Painter&, sequence::Rect bounds, std::string_view label,
                              float labelHeight, bool enabled, bool checked, bool pressed, bool focused);
void paintPropertyRadio(sequence::Painter&, sequence::Rect bounds, std::string_view label,
                        float labelHeight, float labelWidth, bool enabled, bool checked, bool pressed, bool focused);
}
