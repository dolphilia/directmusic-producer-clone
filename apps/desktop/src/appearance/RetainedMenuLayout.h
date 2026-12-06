#pragma once

#include <uicomponents/core.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Lay out the complete column. The retained viewport handles scrolling and clipping. */
bool producer_layout_menu_rows(float width, const float *heights, size_t count, UicRect *bounds);

#ifdef __cplusplus
}
#endif
