#pragma once

#include "macos_window.h"

typedef struct PrototypeAngle PrototypeAngle;

PrototypeAngle *prototype_angle_open(GLFWwindow *window, const char *egl_path, char *error, size_t error_size);
void prototype_angle_close(PrototypeAngle *angle);
reskia_canvas_t *prototype_angle_canvas(PrototypeAngle *angle, int width, int height, char *error, size_t error_size);
bool prototype_angle_present(PrototypeAngle *angle, char *error, size_t error_size);
