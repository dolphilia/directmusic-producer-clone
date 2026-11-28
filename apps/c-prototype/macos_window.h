#pragma once

#include "raster.h"
#include "field_edit.h"

typedef struct GLFWwindow GLFWwindow;
typedef enum { prototype_close_save, prototype_close_discard, prototype_close_cancel } PrototypeCloseAction;
typedef enum { prototype_text_save, prototype_text_save_project, prototype_text_close } PrototypeTextCommand;
typedef struct PrototypeMacTextInput PrototypeMacTextInput;
typedef struct {
    PrototypeFieldEdit *field;
    void *context;
    void (*changed)(void *context);
    void (*finish)(void *context, bool apply);
    PrototypeRect (*caret)(void *context, size_t offset);
    size_t (*hit)(void *context, float x, float y);
    void (*command)(void *context, PrototypeTextCommand command);
    bool multiline;
} PrototypeTextCallbacks;

bool prototype_macos_present(GLFWwindow *window, const PrototypeRaster *raster);
void *prototype_macos_attach_metal_layer(GLFWwindow *window);
void prototype_macos_sync_metal_layer(GLFWwindow *window, void *layer);
void prototype_macos_detach_metal_layer(void *layer);
char *prototype_macos_choose_project(GLFWwindow *window);
char *prototype_macos_choose_capture(GLFWwindow *window, bool wave);
void prototype_macos_choose_pchannel(GLFWwindow *window, uint32_t *channel);
PrototypeCloseAction prototype_macos_confirm_close(GLFWwindow *window, const char *document_name);
PrototypeMacTextInput *prototype_macos_begin_text_input(GLFWwindow *window, PrototypeRect rect,
                                                        PrototypeTextCallbacks callbacks);
void prototype_macos_update_text_input(PrototypeMacTextInput *input, PrototypeRect rect);
void prototype_macos_end_text_input(PrototypeMacTextInput *input);
