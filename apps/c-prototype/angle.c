#include "angle.h"

#include <stdio.h>

#if PRODUCER_C_PROTOTYPE_GLES

#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <EGL/eglext_angle.h>
#include <GLES3/gl3.h>

#include "capi/sk_color_space.h"
#include "capi/sk_gpu_context.h"
#include "capi/sk_surface.h"
#include "capi/sk_surface_gpu.h"

struct PrototypeAngle {
    GLFWwindow *window;
    void *layer;
    void *library;
    EGLDisplay display;
    EGLContext context;
    EGLSurface drawable;
    reskia_direct_context_t *ganesh;
    sk_surface_t surface;
    sk_color_space_t color_space;
    int width, height;
    PFNEGLGETERRORPROC get_error;
    PFNEGLGETPROCADDRESSPROC get_proc;
    PFNEGLMAKECURRENTPROC make_current;
    PFNEGLQUERYSURFACEPROC query_surface;
    PFNEGLSWAPBUFFERSPROC swap_buffers;
    PFNEGLDESTROYCONTEXTPROC destroy_context;
    PFNEGLDESTROYSURFACEPROC destroy_surface;
    PFNEGLTERMINATEPROC terminate;
    PFNEGLRELEASETHREADPROC release_thread;
    PFNGLCLEARPROC clear;
    PFNGLGETINTEGERVPROC get_integer;
    PFNGLBINDFRAMEBUFFERPROC bind_framebuffer;
};

static reskia_gles_proc_t resolve_gles(void *context, const char *name)
{
    const PrototypeAngle *angle = context;
    return angle->get_proc(name);
}

static void egl_error(PrototypeAngle *angle, char *error, size_t size, const char *message)
{
    if (angle && angle->get_error)
        snprintf(error, size, "%s (EGL 0x%04x)", message, (unsigned)angle->get_error());
    else
        snprintf(error, size, "%s", message);
}

PrototypeAngle *prototype_angle_open(GLFWwindow *window, const char *egl_path, char *error, size_t error_size)
{
    PrototypeAngle *angle = calloc(1, sizeof(*angle));
    if (!angle) {
        egl_error(NULL, error, error_size, "Cannot allocate ANGLE rendering state");
        return NULL;
    }
    angle->window = window;
    angle->library = dlopen(egl_path, RTLD_NOW | RTLD_LOCAL);
    if (!angle->library) {
        egl_error(NULL, error, error_size, dlerror());
        prototype_angle_close(angle);
        return NULL;
    }

#define EGL_PROC(type, name) (type)dlsym(angle->library, #name)
    angle->get_error = EGL_PROC(PFNEGLGETERRORPROC, eglGetError);
    angle->get_proc = EGL_PROC(PFNEGLGETPROCADDRESSPROC, eglGetProcAddress);
    angle->make_current = EGL_PROC(PFNEGLMAKECURRENTPROC, eglMakeCurrent);
    angle->query_surface = EGL_PROC(PFNEGLQUERYSURFACEPROC, eglQuerySurface);
    angle->swap_buffers = EGL_PROC(PFNEGLSWAPBUFFERSPROC, eglSwapBuffers);
    angle->destroy_context = EGL_PROC(PFNEGLDESTROYCONTEXTPROC, eglDestroyContext);
    angle->destroy_surface = EGL_PROC(PFNEGLDESTROYSURFACEPROC, eglDestroySurface);
    angle->terminate = EGL_PROC(PFNEGLTERMINATEPROC, eglTerminate);
    angle->release_thread = EGL_PROC(PFNEGLRELEASETHREADPROC, eglReleaseThread);
    const PFNEGLINITIALIZEPROC initialize = EGL_PROC(PFNEGLINITIALIZEPROC, eglInitialize);
    const PFNEGLBINDAPIPROC bind_api = EGL_PROC(PFNEGLBINDAPIPROC, eglBindAPI);
    const PFNEGLCHOOSECONFIGPROC choose_config = EGL_PROC(PFNEGLCHOOSECONFIGPROC, eglChooseConfig);
    const PFNEGLCREATECONTEXTPROC create_context = EGL_PROC(PFNEGLCREATECONTEXTPROC, eglCreateContext);
    const PFNEGLCREATEWINDOWSURFACEPROC create_surface = EGL_PROC(PFNEGLCREATEWINDOWSURFACEPROC, eglCreateWindowSurface);
#undef EGL_PROC
    if (!angle->get_proc || !angle->make_current || !angle->query_surface || !angle->swap_buffers ||
        !angle->destroy_context || !angle->destroy_surface || !angle->terminate || !angle->release_thread ||
        !initialize || !bind_api || !choose_config || !create_context || !create_surface) {
        egl_error(angle, error, error_size, "ANGLE EGL exports are incomplete");
        goto failed;
    }

    const PFNEGLGETPLATFORMDISPLAYEXTPROC platform = (PFNEGLGETPLATFORMDISPLAYEXTPROC)angle->get_proc("eglGetPlatformDisplayEXT");
    const EGLint platform_options[] = {EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE, EGL_NONE};
    if (platform)
        angle->display = platform(EGL_PLATFORM_ANGLE_ANGLE, (void *)EGL_DEFAULT_DISPLAY, platform_options);
    if (angle->display == EGL_NO_DISPLAY || !initialize(angle->display, NULL, NULL) || !bind_api(EGL_OPENGL_ES_API)) {
        egl_error(angle, error, error_size, "Cannot initialize ANGLE Metal");
        goto failed;
    }

    const EGLint config_options[] = {EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_SAMPLE_BUFFERS, 0, EGL_NONE};
    EGLConfig config;
    EGLint count;
    if (!choose_config(angle->display, config_options, &config, 1, &count) || count != 1) {
        egl_error(angle, error, error_size, "Cannot choose an RGBA8 ANGLE window format");
        goto failed;
    }
    const EGLint context_options[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    angle->context = create_context(angle->display, config, EGL_NO_CONTEXT, context_options);
    if (angle->context != EGL_NO_CONTEXT)
        angle->layer = prototype_macos_attach_metal_layer(window);
    if (angle->layer)
        angle->drawable = create_surface(angle->display, config, (EGLNativeWindowType)angle->layer, NULL);
    if (angle->drawable == EGL_NO_SURFACE || !angle->make_current(angle->display, angle->drawable, angle->drawable, angle->context)) {
        egl_error(angle, error, error_size, "Cannot bind the ANGLE window surface");
        goto failed;
    }

    const PFNGLGETSTRINGPROC get_string = (PFNGLGETSTRINGPROC)angle->get_proc("glGetString");
    angle->clear = (PFNGLCLEARPROC)angle->get_proc("glClear");
    angle->get_integer = (PFNGLGETINTEGERVPROC)angle->get_proc("glGetIntegerv");
    angle->bind_framebuffer = (PFNGLBINDFRAMEBUFFERPROC)angle->get_proc("glBindFramebuffer");
    const char *renderer = get_string ? (const char *)get_string(GL_RENDERER) : NULL;
    if (!renderer || !strstr(renderer, "ANGLE") || !strstr(renderer, "Metal") ||
        !angle->clear || !angle->get_integer || !angle->bind_framebuffer) {
        egl_error(angle, error, error_size, "ANGLE Metal renderer not available");
        goto failed;
    }
    fprintf(stderr, "GL_RENDERER=%s\nGL_VERSION=%s\n", renderer, (const char *)get_string(GL_VERSION));
    angle->ganesh = Reskia_GaneshContext_MakeGLES(resolve_gles, angle);
    angle->color_space = SkColorSpace_MakeSRGB();
    if (!angle->ganesh || !angle->color_space) {
        egl_error(angle, error, error_size, "Cannot initialize Reskia Ganesh for ANGLE");
        goto failed;
    }
    return angle;

failed:
    prototype_angle_close(angle);
    return NULL;
}

static void release_surface(PrototypeAngle *angle)
{
    if (angle->surface) {
        Reskia_DirectContext_FlushAndSubmit(angle->ganesh, true);
        static_sk_surface_delete(angle->surface);
        angle->surface = 0;
    }
}

reskia_canvas_t *prototype_angle_canvas(PrototypeAngle *angle, int width, int height, char *error, size_t error_size)
{
    if (angle->surface && angle->width == width && angle->height == height)
        return SkSurface_getCanvas(static_sk_surface_get_ptr(angle->surface));

    release_surface(angle);
    prototype_macos_sync_metal_layer(angle->window, angle->layer);
    angle->bind_framebuffer(GL_FRAMEBUFFER, 0);
    /* ANGLE refreshes the drawable size when it acquires a new Metal drawable. */
    angle->clear(GL_COLOR_BUFFER_BIT);
    EGLint actual_width = 0, actual_height = 0;
    if (!angle->query_surface(angle->display, angle->drawable, EGL_WIDTH, &actual_width) ||
        !angle->query_surface(angle->display, angle->drawable, EGL_HEIGHT, &actual_height) ||
        actual_width != width || actual_height != height) {
        snprintf(error, error_size, "ANGLE framebuffer size %dx%d differs from GLFW %dx%d",
                 actual_width, actual_height, width, height);
        return NULL;
    }
    reskia_gpu_gl_framebuffer_t framebuffer = {0, width, height, GL_RGBA8, 0, 0};
    angle->get_integer(GL_SAMPLES, &framebuffer.sample_count);
    angle->get_integer(GL_STENCIL_BITS, &framebuffer.stencil_bits);
    GrDirectContext_resetContext(angle->ganesh, UINT32_MAX);
    const reskia_image_info_color_type_t rgba8888 = 4;
    const reskia_gpu_surface_status_t status = Reskia_GaneshSurface_WrapGLFramebuffer(angle->ganesh, &framebuffer,
        RESKIA_GPU_SURFACE_ORIGIN_BOTTOM_LEFT, rgba8888, angle->color_space, NULL, &angle->surface);
    if (status != RESKIA_GPU_SURFACE_STATUS_OK || !angle->surface) {
        snprintf(error, error_size, "Cannot wrap ANGLE framebuffer 0 (Reskia status %d)", (int)status);
        return NULL;
    }
    angle->width = width;
    angle->height = height;
    fprintf(stderr, "ANGLE framebuffer %dx%d\n", width, height);
    return SkSurface_getCanvas(static_sk_surface_get_ptr(angle->surface));
}

bool prototype_angle_present(PrototypeAngle *angle, char *error, size_t error_size)
{
    if (GrDirectContext_flushAndSubmitWithResult(angle->ganesh, false).success &&
        angle->swap_buffers(angle->display, angle->drawable))
        return true;
    egl_error(angle, error, error_size, "Cannot present the ANGLE window surface");
    return false;
}

void prototype_angle_close(PrototypeAngle *angle)
{
    if (!angle)
        return;
    release_surface(angle);
    if (angle->color_space)
        static_sk_color_space_delete(angle->color_space);
    Reskia_DirectContext_Release(angle->ganesh);
    if (angle->display != EGL_NO_DISPLAY) {
        angle->make_current(angle->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (angle->drawable != EGL_NO_SURFACE)
            angle->destroy_surface(angle->display, angle->drawable);
        if (angle->context != EGL_NO_CONTEXT)
            angle->destroy_context(angle->display, angle->context);
        angle->terminate(angle->display);
        angle->release_thread();
    }
    prototype_macos_detach_metal_layer(angle->layer);
    if (angle->library)
        dlclose(angle->library);
    free(angle);
}

#else

PrototypeAngle *prototype_angle_open(GLFWwindow *window, const char *egl_path, char *error, size_t error_size)
{
    (void)window;
    (void)egl_path;
    snprintf(error, error_size, "This build uses a CPU-only Reskia configuration");
    return NULL;
}

void prototype_angle_close(PrototypeAngle *angle) { (void)angle; }

reskia_canvas_t *prototype_angle_canvas(PrototypeAngle *angle, int width, int height, char *error, size_t error_size)
{
    (void)angle;
    (void)width;
    (void)height;
    snprintf(error, error_size, "ANGLE is unavailable");
    return NULL;
}

bool prototype_angle_present(PrototypeAngle *angle, char *error, size_t error_size)
{
    (void)angle;
    snprintf(error, error_size, "ANGLE is unavailable");
    return false;
}

#endif
