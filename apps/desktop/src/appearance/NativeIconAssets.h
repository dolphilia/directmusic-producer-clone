#pragma once

#include <string>

namespace desktop {

namespace sequence { class Painter; struct Rect; }

enum class IconState { normal, disabled, disabledWithColour };

void paintTreeIcon(sequence::Painter&, sequence::Rect, const char* name, bool disabled = false, bool showOpenFlap = false);
void paintToolbarIcon(sequence::Painter&, sequence::Rect, const char* name, IconState);
void paintToolbarControl(sequence::Painter&, sequence::Rect, const char* icon, const std::string& caption,
                         bool enabled, bool hovered, bool pressed, bool focused);
void paintWaveZoom(sequence::Painter&, sequence::Rect, bool zoomIn, bool enabled, bool hovered, bool pressed, bool focused);

// Each function returns a retained NSCursor. Missing SVG assets return nullptr.
void* createAppKitAssetCursor(const char* asset, int width, int height, int hotspotX, int hotspotY);
void* createAppKitClosedHandCursor();

}
