#include "angle.h"
#include "bridge.h"
#include "instrument_panel.h"
#include "macos_hal.h"
#include "macos_window.h"
#include "raster.h"
#include "script_view.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <yoga/Yoga.h>

#include "capi/sk_canvas.h"
#include "capi/sk_rect.h"

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    open_project, save_document, undo_edit, redo_edit, play, stop, save_project, capture_wave,
    capture_midi, plug_in_instruments, action_count
} Action;
typedef enum { automatic_backend, cpu_backend, gpu_backend } BackendChoice;

static const char *const action_names[action_count] = {
    "Open Project", "Save", "Undo", "Redo", "Play", "Stop", "Save Project", "Capture WAV", "Capture MIDI", "Instruments"
};
static const float ruler_width = 44, ruler_height = 24, row_height = 12, tabs_height = 25;

typedef struct {
    YGNodeRef root, toolbar, body, tree, splitter, timeline, properties, status, buttons[action_count];
} Layout;

typedef struct {
    bool active;
    PrototypeNote note;
    double pointer_x;
    int64_t preview_tick;
    uint64_t document;
} NoteDrag;

typedef struct {
    uint64_t id;
    float zoom;
    double scroll_ticks;
    float source_x, source_y;
} DocumentView;

typedef struct {
    bool active, started, finishing;
} Capture;

typedef struct {
    GLFWwindow *window;
    ProducerPrototype *project;
    PrototypePainter *painter;
    PrototypeHalOutput *hal;
    PrototypeAngle *angle;
    PrototypeRaster raster;
    Layout layout;
    PrototypeRect tree, splitter, tabs, timeline, properties, name_field, buttons[action_count];
    DocumentView *views;
    size_t view_count, view_capacity;
    Capture captures[2];
    NoteDrag drag;
    PrototypeFieldEdit text_edit;
    PrototypeMacTextInput *text_input;
    PrototypeScriptView script_view;
    PrototypeInstrumentPanel instruments;
    uint64_t tree_document, primary_document, last_tree_click;
    double last_tree_click_time, last_source_click_time;
    size_t script_selection_anchor, last_source_offset;
    uint64_t editing_document;
    uint64_t playing_document;
    uint64_t requested_after_run, ended_at_callback;
    bool open, redraw, splitter_drag, playing, stopping, audio_log, frame_log;
    bool watch_midi;
    bool active_script, editing_script, script_selecting;
    bool starting, settling;
    bool gpu_required, graphics_failed;
    float tree_width, zoom;
    double scroll_ticks, next_midi_poll, next_hal_poll;
    char status[320];
} App;

static size_t view_index(const App *app, uint64_t id);
static bool apply_pending_text(App *app);
static void close_document_view(App *app, GLFWwindow *window, size_t index);
static void activate(App *app, GLFWwindow *window, Action action);

static YGNodeRef child(YGNodeRef parent, size_t position)
{
    YGNodeRef node = YGNodeNew();
    YGNodeInsertChild(parent, node, position);
    return node;
}

static void initialize_layout(App *app)
{
    Layout *layout = &app->layout;
    layout->root = YGNodeNew();
    YGNodeStyleSetFlexDirection(layout->root, YGFlexDirectionColumn);
    layout->toolbar = child(layout->root, 0);
    YGNodeStyleSetFlexDirection(layout->toolbar, YGFlexDirectionRow);
    YGNodeStyleSetFlexWrap(layout->toolbar, YGWrapWrap);
    YGNodeStyleSetPadding(layout->toolbar, YGEdgeAll, 6);
    YGNodeStyleSetGap(layout->toolbar, YGGutterAll, 5);
    for (size_t i = 0; i < action_count; ++i) {
        layout->buttons[i] = child(layout->toolbar, i);
        YGNodeStyleSetWidth(layout->buttons[i], ceilf(prototype_painter_label_width(app->painter, action_names[i])) + 23);
        YGNodeStyleSetHeight(layout->buttons[i], 27);
    }
    layout->body = child(layout->root, 1);
    YGNodeStyleSetFlexDirection(layout->body, YGFlexDirectionRow);
    YGNodeStyleSetFlexGrow(layout->body, 1);
    layout->tree = child(layout->body, 0);
    layout->splitter = child(layout->body, 1);
    YGNodeStyleSetWidth(layout->splitter, 6);
    layout->timeline = child(layout->body, 2);
    YGNodeStyleSetFlexGrow(layout->timeline, 1);
    layout->properties = child(layout->body, 3);
    YGNodeStyleSetWidth(layout->properties, 196);
    layout->status = child(layout->root, 2);
    YGNodeStyleSetHeight(layout->status, 24);
}

static PrototypeRect layout_rect(YGNodeRef node, float x, float y)
{
    return (PrototypeRect){x + YGNodeLayoutGetLeft(node), y + YGNodeLayoutGetTop(node),
                           YGNodeLayoutGetWidth(node), YGNodeLayoutGetHeight(node)};
}

static void arrange(App *app, float width, float height)
{
    Layout *layout = &app->layout;
    YGNodeStyleSetWidth(layout->tree, fminf(app->tree_width, width - 365));
    YGNodeCalculateLayout(layout->root, width, height, YGDirectionLTR);
    const PrototypeRect body = layout_rect(layout->body, 0, 0);
    const PrototypeRect toolbar = layout_rect(layout->toolbar, 0, 0);
    for (size_t i = 0; i < action_count; ++i)
        app->buttons[i] = layout_rect(layout->buttons[i], toolbar.x, toolbar.y);
    app->tree = layout_rect(layout->tree, body.x, body.y);
    app->splitter = layout_rect(layout->splitter, body.x, body.y);
    app->timeline = layout_rect(layout->timeline, body.x, body.y);
    app->tabs = (PrototypeRect){app->timeline.x, app->timeline.y, app->timeline.width, app->open ? tabs_height : 0};
    app->timeline.y += app->tabs.height;
    app->timeline.height -= app->tabs.height;
    if (app->active_script)
        prototype_script_view_layout(&app->script_view, app->timeline);
    app->properties = layout_rect(layout->properties, body.x, body.y);
    app->name_field = (PrototypeRect){app->properties.x + 8, app->properties.y + 73,
                                     app->properties.width - 16, 22};
}

static bool contains(PrototypeRect rect, double x, double y)
{
    return x >= rect.x && y >= rect.y && x < rect.x + rect.width && y < rect.y + rect.height;
}

static float note_x(const App *app, int64_t tick)
{
    return app->timeline.x + ruler_width + (float)(((double)tick - app->scroll_ticks) * app->zoom);
}

static PrototypeRect note_bounds(const App *app, PrototypeNote note)
{
    return (PrototypeRect){note_x(app, note.tick),
        app->timeline.y + ruler_height + (72 - (int)note.pitch) * row_height + 1,
        fmaxf((float)note.length * app->zoom, 2), row_height - 2};
}

static void message(App *app, const char *text)
{
    snprintf(app->status, sizeof(app->status), "%s", text);
    fprintf(stderr, "%s\n", app->status);
    app->redraw = true;
}

static bool document_info(App *app, uint64_t id, PrototypeDocumentInfo *info)
{
    for (size_t i = 0; i < prototype_document_count(app->project); ++i) {
        if (prototype_document_info(app->project, i, info) && info->id == id)
            return true;
    }
    return false;
}

static const char *document_name(App *app, uint64_t id)
{
    PrototypeDocumentInfo info;
    return document_info(app, id, &info) ? info.name : NULL;
}

static bool can_open_document(const PrototypeDocumentInfo *info)
{
    return info->segment || info->kind == PROTOTYPE_DOCUMENT_SCRIPT;
}

static void text_changed(void *context)
{
    App *app = context;
    if (app->editing_script &&
        prototype_script_view_text(&app->script_view, app->painter, app->text_edit.text))
        prototype_script_view_reveal(&app->script_view, app->text_edit.selection.start + app->text_edit.selection.length);
    app->redraw = true;
}

static float name_caret_x(void *context, size_t offset)
{
    App *app = context;
    if (!app->text_edit.text || offset == 0)
        return 3;
    const size_t length = strlen(app->text_edit.text);
    if (offset > length)
        return 3;
    char *prefix = malloc(offset + 1);
    if (!prefix)
        return 3;
    memcpy(prefix, app->text_edit.text, offset);
    prefix[offset] = '\0';
    const float width = prototype_painter_label_width(app->painter, prefix);
    free(prefix);
    return fminf(width + 3, app->name_field.width - 3);
}

static PrototypeRect text_caret(void *context, size_t offset)
{
    App *app = context;
    if (app->editing_script)
        return prototype_script_view_caret(&app->script_view, offset);
    return (PrototypeRect){name_caret_x(app, offset), 0, 1, app->name_field.height};
}

static size_t source_hit(void *context, float x, float y)
{
    App *app = context;
    return prototype_script_view_hit(&app->script_view, x, y);
}

static void text_command(void *context, PrototypeTextCommand command)
{
    App *app = context;
    if (!apply_pending_text(app))
        return;
    if (command == prototype_text_close)
        close_document_view(app, app->window, view_index(app, prototype_active_document(app->project)));
    else
        activate(app, app->window, command == prototype_text_save ? save_document : save_project);
}

static void finish_text_edit(void *context, bool apply)
{
    App *app = context;
    if (!app->text_edit.text)
        return;
    if (apply) {
        const char *original = NULL;
        if (app->editing_script)
            prototype_script_source(app->project, app->editing_document, &original);
        else
            original = document_name(app, app->editing_document);
        bool saved = original != NULL;
        if (saved && strcmp(original, app->text_edit.text)) {
            saved = app->editing_script
                ? prototype_script_set_source(app->project, app->editing_document, app->text_edit.text)
                : prototype_set_document_field(app->project, app->editing_document, false, app->text_edit.text);
        }
        if (!saved) {
            message(app, prototype_error(app->project));
            return;
        }
    }
    prototype_macos_end_text_input(app->text_input);
    app->text_input = NULL;
    prototype_field_end(&app->text_edit);
    app->editing_script = false;
    app->script_selecting = false;
    app->redraw = true;
}

static void begin_text_input(App *app, PrototypeRect rect)
{
    const PrototypeTextCallbacks callbacks = {
        .field = &app->text_edit, .context = app, .changed = text_changed,
        .finish = finish_text_edit, .caret = text_caret,
        .hit = app->editing_script ? source_hit : NULL, .command = text_command, .multiline = app->editing_script
    };
    app->text_input = prototype_macos_begin_text_input(app->window, rect, callbacks);
    if (!app->text_input) {
        finish_text_edit(app, false);
        message(app, "Cannot focus the text editor");
    }
    app->redraw = true;
}

static void edit_name(App *app)
{
    if (app->text_edit.text && !app->editing_script)
        return;
    if (!apply_pending_text(app))
        return;
    PrototypeDocumentInfo info;
    if (!document_info(app, app->tree_document, &info) || !info.segment ||
        !prototype_field_begin(&app->text_edit, info.name))
        return;
    prototype_field_select(&app->text_edit, (PrototypeTextRange){0, strlen(app->text_edit.text)});
    app->editing_document = app->tree_document;
    begin_text_input(app, app->name_field);
}

static void select_source(App *app, size_t offset)
{
    const size_t anchor = app->script_selection_anchor;
    const PrototypeTextRange range = offset < anchor ? (PrototypeTextRange){offset, anchor - offset}
                                                     : (PrototypeTextRange){anchor, offset - anchor};
    if (prototype_field_select(&app->text_edit, range))
        app->redraw = true;
}

static void edit_source(App *app, float x, float y, bool extend)
{
    const PrototypeRect body = app->script_view.body;
    if (!app->editing_script) {
        if (!apply_pending_text(app) || !app->script_view.source)
            return;
        if (!prototype_field_begin(&app->text_edit, app->script_view.source)) {
            message(app, "Cannot open the Script source editor");
            return;
        }
        app->editing_document = prototype_active_document(app->project);
        app->editing_script = true;
        begin_text_input(app, body);
        if (!app->editing_script)
            return;
        extend = false;
    }
    if (app->text_edit.before_composition)
        return;

    const size_t index = prototype_script_view_hit(&app->script_view, x - body.x, y - body.y);
    const double now = glfwGetTime();
    if (!extend && index == app->last_source_offset && now - app->last_source_click_time < 0.45 &&
        app->last_source_click_time > 0) {
        const PrototypeTextRange word = prototype_script_view_word(&app->script_view, index);
        prototype_field_select(&app->text_edit, word);
        app->script_selection_anchor = word.start;
        app->last_source_click_time = 0;
    } else {
        app->script_selection_anchor = extend ? app->text_edit.selection.start : index;
        select_source(app, index);
        app->last_source_offset = index;
        app->last_source_click_time = now;
        app->script_selecting = true;
    }
    prototype_macos_update_text_input(app->text_input, body);
    app->redraw = true;
}

static size_t view_index(const App *app, uint64_t id)
{
    for (size_t i = 0; i < app->view_count; ++i) {
        if (app->views[i].id == id)
            return i;
    }
    return app->view_count;
}

static bool display_document(App *app, uint64_t id)
{
    PrototypeDocumentInfo info = {0};
    if (id && (!document_info(app, id, &info) || !can_open_document(&info)))
        return false;
    const size_t current = view_index(app, prototype_active_document(app->project));
    const size_t next = view_index(app, id);
    const bool opening = id != 0 && next == app->view_count;
    if (opening && app->view_count == app->view_capacity) {
        const size_t capacity = app->view_capacity ? app->view_capacity * 2 : 4;
        DocumentView *views = realloc(app->views, capacity * sizeof(*views));
        if (!views) {
            message(app, "Cannot allocate a document view");
            return false;
        }
        app->views = views;
        app->view_capacity = capacity;
    }
    app->drag.active = false;
    if (!prototype_activate_document(app->project, id, opening && id != prototype_active_document(app->project))) {
        message(app, prototype_error(app->project));
        return false;
    }
    if (current < app->view_count) {
        app->views[current].zoom = app->zoom;
        app->views[current].scroll_ticks = app->scroll_ticks;
        if (app->active_script) {
            app->views[current].source_x = app->script_view.scroll_x;
            app->views[current].source_y = app->script_view.scroll_y;
        }
    }
    if (opening) {
        app->views[next] = (DocumentView){.id = id, .zoom = 0.35f};
        ++app->view_count;
    }
    if (id != 0) {
        app->tree_document = id;
        if (info.segment)
            app->primary_document = id;
        app->zoom = app->views[next].zoom;
        app->scroll_ticks = app->views[next].scroll_ticks;
        app->script_view.scroll_x = app->views[next].source_x;
        app->script_view.scroll_y = app->views[next].source_y;
    }
    app->active_script = info.kind == PROTOTYPE_DOCUMENT_SCRIPT;
    app->last_source_click_time = 0;
    app->redraw = true;
    return true;
}

static void load_project(App *app, const char *path, const char *segment)
{
    const bool loaded = segment ? prototype_open(app->project, path, segment) : prototype_open_project(app->project, path);
    if (!loaded) {
        message(app, prototype_error(app->project));
        return;
    }
    app->open = true;
    app->view_count = 0;
    app->tree_document = 0;
    app->primary_document = 0;
    app->active_script = false;
    prototype_script_view_dispose(&app->script_view);
    app->instruments = (PrototypeInstrumentPanel){.choice = SIZE_MAX};
    prototype_instrument_poll(&app->instruments, app->project);
    app->last_tree_click = 0;
    app->playing = false;
    app->stopping = false;
    app->starting = false;
    app->settling = false;
    app->playing_document = 0;
    app->scroll_ticks = 0;
    const uint64_t active = prototype_active_document(app->project);
    if (active) {
        display_document(app, active);
    } else {
        for (size_t i = 0; i < prototype_document_count(app->project); ++i) {
            PrototypeDocumentInfo info;
            if (prototype_document_info(app->project, i, &info) && can_open_document(&info)) {
                display_document(app, info.id);
                break;
            }
        }
    }
    message(app, prototype_project_name(app->project));
}

static bool apply_pending_text(App *app)
{
    if (app->text_edit.before_composition)
        return false;
    finish_text_edit(app, true);
    return !app->text_edit.text;
}

static bool can_leave_project(App *app, GLFWwindow *window)
{
    if (!apply_pending_text(app))
        return false;
    if (app->captures[0].active || app->captures[1].active) {
        message(app, "Finish the performance captures before closing the Project");
        return false;
    }
    if (!app->open || !prototype_project_dirty(app->project))
        return true;
    switch (prototype_macos_confirm_close(window, NULL)) {
    case prototype_close_discard:
        return true;
    case prototype_close_save:
        if (prototype_save_project(app->project, NULL))
            return true;
        message(app, prototype_error(app->project));
        return false;
    default:
        return false;
    }
}

static void close_document_view(App *app, GLFWwindow *window, size_t index)
{
    if (index >= app->view_count || !apply_pending_text(app))
        return;
    const uint64_t id = app->views[index].id;
    PrototypeDocumentInfo info;
    if (!document_info(app, id, &info))
        return;

    if (info.dirty) {
        const PrototypeCloseAction choice = prototype_macos_confirm_close(window, info.name);
        if (choice == prototype_close_cancel)
            return;
        const bool ok = choice == prototype_close_save ? prototype_save_document(app->project, id, NULL)
                                                       : prototype_discard_document(app->project, id);
        if (!ok) {
            message(app, prototype_error(app->project));
            return;
        }
    }

    if (prototype_active_document(app->project) == id) {
        uint64_t next = 0;
        if (index + 1 < app->view_count)
            next = app->views[index + 1].id;
        else if (index > 0)
            next = app->views[index - 1].id;
        if (!display_document(app, next))
            return;
    }
    --app->view_count;
    memmove(app->views + index, app->views + index + 1, (app->view_count - index) * sizeof(*app->views));
    app->redraw = true;
}

static void log_midi(const App *app, const char *phase)
{
    PrototypeMidiIoStatus status;
    if (!app->watch_midi || !app->audio_log || !prototype_midi_io_status(app->project, &status))
        return;
    fprintf(stderr, "MIDI %s: input=%d output=%d received=%" PRIu64 " sent=%" PRIu64
            " ignored=%" PRIu64 " input_drops=%" PRIu64 " output_drops=%" PRIu64
            " max_output_lateness_ms=%.4f\n", phase, (int)status.input_connected, (int)status.output_connected,
            status.received, status.sent, status.ignored, status.input_drops, status.output_drops,
            status.maximum_output_lateness * 1000);
}

static void poll_midi(App *app)
{
    const double now = glfwGetTime();
    if (!app->watch_midi || now < app->next_midi_poll)
        return;
    app->next_midi_poll = now + 0.2;
    bool disconnected, reconnected;
    if (!prototype_poll_midi_connections(app->project, &disconnected, &reconnected)) {
        message(app, prototype_error(app->project));
        return;
    }
    if (disconnected) {
        // The bridge requests a stop before reconnecting routes.
        if (app->playing) {
            app->playing = app->starting = app->settling = false;
            app->stopping = true;
        }
        message(app, "MIDI endpoint disconnected");
        log_midi(app, "disconnected");
    }
    if (reconnected) {
        message(app, "MIDI endpoint connected");
        log_midi(app, "connected");
    }
}

static void log_audio(const App *app, const char *phase)
{
    PrototypeAudioStatus status;
    if (!app->audio_log || !prototype_audio_status(app->project, &status))
        return;
    fprintf(stderr, "Audio %s: rate=%.0f block=%" PRIu32 " callbacks=%" PRIu64
            " frames=%" PRIu64 " nonzero=%" PRIu64 " playing=%d peak=%.8g"
            " max_callback_ms=%.4f deadline_misses=%" PRIu64 " midi_drops=%" PRIu64
            " wave_misses=%" PRIu64 " external_drops=%" PRIu64 " hal_drops=%" PRIu64
            " hal_last_onset_ns=%" PRIu64 "\n",
            phase, status.sample_rate, status.block_frames, status.callbacks, status.frames,
            status.nonzero_frames, (int)status.playing, (double)status.last_peak,
            status.maximum_callback_seconds * 1000, status.deadline_misses, status.midi_monitor_drops,
            status.wave_stream_misses, status.external_callback_drops, prototype_hal_dropped_blocks(app->hal),
            prototype_hal_last_onset_ns(app->hal));
    log_midi(app, phase);
}

static void poll_hal(App *app)
{
    const double now = glfwGetTime();
    if (!app->hal || now < app->next_hal_poll)
        return;
    app->next_hal_poll = now + 0.2;
    const char *changed = prototype_hal_poll(app->hal, app->project);
    if (!changed)
        return;
    if (app->playing) {
        app->playing = app->starting = app->settling = false;
        app->stopping = true;
    }
    message(app, changed);
    log_audio(app, "device-change");
}

static void finish_capture(App *app, bool wave)
{
    Capture *capture = &app->captures[wave];
    if (!capture->active || capture->finishing)
        return;
    if (!prototype_end_capture(app->project, wave, !capture->started)) {
        message(app, prototype_error(app->project));
        return;
    }
    capture->finishing = true;
    app->redraw = true;
}

static void toggle_capture(App *app, GLFWwindow *window, bool wave)
{
    Capture *capture = &app->captures[wave];
    if (capture->active) {
        finish_capture(app, wave);
        return;
    }
    char *path = prototype_macos_choose_capture(window, wave);
    if (!path)
        return;
    const bool armed = wave ? prototype_arm_wave_capture(app->project, path) : prototype_arm_midi_capture(app->project, path);
    free(path);
    if (!armed) {
        message(app, prototype_error(app->project));
        return;
    }
    *capture = (Capture){true, app->playing, false};
    message(app, wave ? "WAV capture armed" : "MIDI capture armed");
}

static void poll_captures(App *app)
{
    for (size_t i = 0; i < sizeof(app->captures) / sizeof(app->captures[0]); ++i) {
        Capture *capture = &app->captures[i];
        if (!capture->active)
            continue;
        const bool wave = i != 0;
        uint8_t phase;
        if (!prototype_poll_capture(app->project, wave, &phase)) {
            *capture = (Capture){0};
            message(app, prototype_error(app->project));
        } else if (phase == PROTOTYPE_CAPTURE_SAVED || phase == PROTOTYPE_CAPTURE_CANCELLED) {
            *capture = (Capture){0};
            if (phase == PROTOTYPE_CAPTURE_SAVED)
                message(app, wave ? "WAV capture saved" : "MIDI capture saved");
            else
                message(app, wave ? "WAV capture cancelled" : "MIDI capture cancelled");
        }
    }
}

static void activate(App *app, GLFWwindow *window, Action action)
{
    if (action == open_project) {
        char *path = prototype_macos_choose_project(window);
        if (path) {
            if (can_leave_project(app, window))
                load_project(app, path, NULL);
            free(path);
        }
        return;
    }
    if (!app->open)
        return;
    if (action == plug_in_instruments) {
        app->instruments.visible = true;
        prototype_instrument_poll(&app->instruments, app->project);
        app->redraw = true;
        return;
    }
    if (action == capture_wave || action == capture_midi) {
        toggle_capture(app, window, action == capture_wave);
        return;
    }

    PrototypeAudioStatus before_play;
    bool ok = false;
    switch (action) {
    case save_document: ok = prototype_save_document(app->project, prototype_active_document(app->project), NULL); break;
    case save_project: ok = prototype_save_project(app->project, NULL); break;
    case undo_edit: ok = prototype_undo(app->project); break;
    case redo_edit: ok = prototype_redo(app->project); break;
    case play:
        if (!prototype_audio_status(app->project, &before_play))
            break;
        app->requested_after_run = before_play.transport_run;
        ok = prototype_play_document(app->project, app->primary_document, NULL);
        break;
    case stop: ok = prototype_stop(app->project); break;
    default: return;
    }
    if (ok && (action == play || action == stop)) {
        app->playing = action == play;
        app->stopping = action == stop;
        app->starting = action == play;
        app->settling = false;
        if (action == play) {
            for (size_t i = 0; i < sizeof(app->captures) / sizeof(app->captures[0]); ++i) {
                if (app->captures[i].active && !app->captures[i].finishing)
                    app->captures[i].started = true;
            }
            app->playing_document = app->primary_document;
            const char *name = document_name(app, app->playing_document);
            if (name)
                fprintf(stderr, "Playing document: %s\n", name);
        }
        log_audio(app, action == play ? "start-request" : "stop-request");
    }
    message(app, ok ? action_names[action] : prototype_error(app->project));
}

static void poll_playback(App *app)
{
    PrototypeAudioStatus status;
    if ((!app->playing && !app->stopping) || !prototype_audio_status(app->project, &status))
        return;
    if (app->starting && status.ready && status.transport_run == app->requested_after_run)
        return;
    app->starting = false;
    if (status.playing) {
        app->settling = false;
        return;
    }
    // The renderer publishes transport before the device callback pushes its final audio block.
    if (!app->settling) {
        app->settling = true;
        app->ended_at_callback = status.callbacks;
    }
    if (status.ready && status.callbacks == app->ended_at_callback)
        return;

    const bool stopped = app->stopping;
    app->playing = false;
    app->stopping = false;
    app->settling = false;
    app->playing_document = 0;
    log_audio(app, stopped ? "stopped" : "ended");
    message(app, stopped ? "Stopped" : "Playback finished");
    if (app->captures[0].started)
        finish_capture(app, false);
    if (app->captures[1].started)
        finish_capture(app, true);
}

static PrototypeRect tab_bounds(const App *app, size_t index)
{
    const float width = fminf(150, floorf(app->tabs.width / app->view_count));
    return (PrototypeRect){app->tabs.x + width * index, app->tabs.y, width, app->tabs.height};
}

static PrototypeRect tab_close_bounds(PrototypeRect tab)
{
    const float width = fminf(22, tab.width / 2);
    return (PrototypeRect){tab.x + tab.width - width, tab.y, width, tab.height};
}

static void draw_tabs(App *app, reskia_canvas_t *canvas)
{
    if (!app->open)
        return;
    prototype_painter_rect(app->painter, canvas, app->tabs, 0xffbfc3be);
    const uint64_t active = prototype_active_document(app->project);
    for (size_t i = 0; i < app->view_count; ++i) {
        const PrototypeRect tab = tab_bounds(app, i);
        if (tab.width < 2)
            break;
        const PrototypeRect close = tab_close_bounds(tab);
        const uint64_t id = app->views[i].id;
        PrototypeDocumentInfo info;
        if (!document_info(app, id, &info))
            continue;
        char label[256];
        snprintf(label, sizeof(label), "%s%s", info.dirty ? "* " : "", info.name);
        const uint32_t text = id == active ? 0xffffffff : 0xff16171a;
        prototype_painter_rect(app->painter, canvas,
            (PrototypeRect){tab.x, tab.y, tab.width - 1, tab.height}, id == active ? 0xff244c86 : 0xffe7e8e3);
        if (close.x - tab.x > 12)
            prototype_painter_label(app->painter, canvas,
                (PrototypeRect){tab.x + 6, tab.y + 4, close.x - tab.x - 8, tab.height - 5}, label, text);
        if (close.width >= 16)
            prototype_painter_label(app->painter, canvas,
                (PrototypeRect){close.x + 4, close.y + 4, close.width - 5, close.height - 5}, "×", text);
    }
}

static void draw_timeline(App *app, reskia_canvas_t *canvas)
{
    if (app->active_script) {
        const char *source = app->editing_script ? app->text_edit.text : NULL;
        if (!source)
            prototype_script_source(app->project, prototype_active_document(app->project), &source);
        if (source && prototype_script_view_text(&app->script_view, app->painter, source)) {
            prototype_script_view_draw(&app->script_view, app->painter, canvas, app->timeline,
                                       app->editing_script ? &app->text_edit : NULL);
            if (app->editing_script)
                prototype_macos_update_text_input(app->text_input, app->script_view.body);
        }
        return;
    }
    const PrototypeRect timeline = app->timeline;
    const sk_rect_t clip = SkRect_MakeXYWH(timeline.x, timeline.y, timeline.width, timeline.height);
    SkCanvas_save(canvas);
    SkCanvas_clipRect(canvas, static_sk_rect_get_ptr(clip), false);
    prototype_painter_rect(app->painter, canvas, timeline, 0xfff7f7f5);
    prototype_painter_rect(app->painter, canvas, (PrototypeRect){timeline.x, timeline.y, timeline.width, ruler_height}, 0xffddded9);
    const uint64_t active = prototype_active_document(app->project);
    if (!active) {
        prototype_painter_preview(app->painter, canvas, timeline.x + 16, timeline.y + 40);
        prototype_painter_label(app->painter, canvas,
            (PrototypeRect){timeline.x + 40, timeline.y + 40, timeline.width - 55, 24},
            app->open ? "文書を開く" : "プロジェクトを開く", 0xff16171a);
    } else {
        const float right = timeline.x + timeline.width;
        for (float y = timeline.y + ruler_height; y < timeline.y + timeline.height; y += row_height)
            prototype_painter_line(app->painter, canvas, timeline.x + ruler_width, y, right, y, 0xffe3e4e0);
        const int64_t first = (int64_t)app->scroll_ticks;
        const int64_t span = (int64_t)(timeline.width / app->zoom) + 1;
        const int64_t last = first > INT32_MAX - span ? INT32_MAX : first + span;
        PrototypeNote first_note;
        const uint64_t track = prototype_note(app->project, 0, &first_note) ? first_note.track : 0;
        PrototypeGridLine lines[512];
        size_t count = 0;
        if (prototype_grid_lines(app->project, active, track, first, last, (int64_t)(5 / app->zoom),
                                 lines, sizeof(lines) / sizeof(lines[0]), &count)) {
            for (size_t i = 0; i < count; ++i) {
                const float x = note_x(app, lines[i].tick);
                prototype_painter_line(app->painter, canvas, x, timeline.y + ruler_height, x,
                    timeline.y + timeline.height, lines[i].level ? 0xffc7c9c6 : 0xffe1e2df);
            }
        }
        for (size_t i = 0; i < prototype_note_count(app->project); ++i) {
            PrototypeNote note;
            if (!prototype_note(app->project, i, &note))
                continue;
            const bool dragged = app->drag.active && note.track == app->drag.note.track && note.index == app->drag.note.index;
            if (dragged)
                note.tick = app->drag.preview_tick;
            prototype_painter_rect(app->painter, canvas, note_bounds(app, note), dragged ? 0xff794d1d : 0xff28548c);
        }
    }
    static_sk_rect_delete(clip);
    SkCanvas_restore(canvas);
}

static void graphics_failure(App *app, GLFWwindow *window, const char *error)
{
    prototype_angle_close(app->angle);
    app->angle = NULL;
    if (app->gpu_required) {
        app->graphics_failed = true;
        message(app, error);
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else {
        char status[320];
        snprintf(status, sizeof(status), "CPU raster: %.290s", error);
        message(app, status);
    }
}

static void draw(App *app, GLFWwindow *window)
{
    int width, height, pixel_width, pixel_height;
    glfwGetWindowSize(window, &width, &height);
    glfwGetFramebufferSize(window, &pixel_width, &pixel_height);
    app->redraw = false;
    if (width <= 0 || height <= 0 || pixel_width <= 0 || pixel_height <= 0)
        return;
    const double began = app->frame_log ? glfwGetTime() : 0;
    char error[256];
    reskia_canvas_t *canvas;
    if (app->angle) {
        canvas = prototype_angle_canvas(app->angle, pixel_width, pixel_height, error, sizeof(error));
        if (!canvas) {
            graphics_failure(app, window, error);
            return;
        }
    } else {
        if (!prototype_raster_resize(&app->raster, pixel_width, pixel_height)) {
            fprintf(stderr, "Cannot resize the raster surface to %d x %d\n", pixel_width, pixel_height);
            return;
        }
        canvas = prototype_raster_canvas(&app->raster);
    }
    arrange(app, (float)width, (float)height);
    SkCanvas_clearColor(canvas, 0xffc6c8c3);
    SkCanvas_save(canvas);
    SkCanvas_scale(canvas, (float)pixel_width / width, (float)pixel_height / height);
    for (size_t i = 0; i < action_count; ++i) {
        const PrototypeRect button = app->buttons[i];
        const bool capturing = (i == capture_wave && app->captures[1].active) ||
                               (i == capture_midi && app->captures[0].active);
        prototype_painter_rect(app->painter, canvas, button, capturing ? 0xffdabe9c : 0xffeeefe9);
        prototype_painter_label(app->painter, canvas,
            (PrototypeRect){button.x + 10, button.y + 5, button.width - 12, button.height - 5}, action_names[i], 0xff16171a);
    }

    prototype_painter_rect(app->painter, canvas, app->tree, 0xffe7e8e3);
    prototype_painter_label(app->painter, canvas,
        (PrototypeRect){app->tree.x + 8, app->tree.y + 5, app->tree.width - 16, 20}, "Project Tree", 0xff16171a);
    float row = app->tree.y + 27;
    for (size_t i = 0; i < prototype_document_count(app->project) && row + 20 < app->tree.y + app->tree.height; ++i) {
        PrototypeDocumentInfo info;
        if (!prototype_document_info(app->project, i, &info) || !can_open_document(&info))
            continue;
        const bool selected = info.id == app->tree_document;
        if (selected)
            prototype_painter_rect(app->painter, canvas, (PrototypeRect){app->tree.x + 2, row, app->tree.width - 4, 21}, 0xff244c86);
        prototype_painter_label(app->painter, canvas,
            (PrototypeRect){app->tree.x + 9, row + 2, app->tree.width - 16, 18}, info.name, selected ? 0xffffffff : 0xff16171a);
        row += 21;
    }

    prototype_painter_rect(app->painter, canvas, app->properties, 0xffe7e8e3);
    prototype_painter_label(app->painter, canvas,
        (PrototypeRect){app->properties.x + 8, app->properties.y + 5, app->properties.width - 16, 20}, "Properties", 0xff16171a);
    if (app->tree_document) {
        prototype_painter_label(app->painter, canvas,
            (PrototypeRect){app->properties.x + 8, app->properties.y + 52, app->properties.width - 16, 20}, "Name", 0xff16171a);
        prototype_painter_rect(app->painter, canvas, app->name_field, 0xfffafaf8);
        const PrototypeRect field = app->name_field;
        const bool editing_name = app->text_edit.text && !app->editing_script;
        const char *name = editing_name ? app->text_edit.text : document_name(app, app->tree_document);
        if (editing_name) {
            prototype_macos_update_text_input(app->text_input, field);
            const PrototypeTextRange selection = app->text_edit.selection;
            const float left = name_caret_x(app, selection.start);
            const float right = name_caret_x(app, selection.start + selection.length);
            if (selection.length)
                prototype_painter_rect(app->painter, canvas,
                    (PrototypeRect){field.x + left, field.y + 2, right - left, 17}, 0xffc7dfed);
            else
                prototype_painter_line(app->painter, canvas, field.x + left, field.y + 3, field.x + left, field.y + 19, 0xff16171a);
            if (app->text_edit.before_composition) {
                const PrototypeTextRange marked = app->text_edit.marked;
                prototype_painter_line(app->painter, canvas, field.x + name_caret_x(app, marked.start), field.y + 19,
                    field.x + name_caret_x(app, marked.start + marked.length), field.y + 19, 0xff2c4e74);
            }
        }
        if (name)
            prototype_painter_label(app->painter, canvas,
                (PrototypeRect){field.x + 3, field.y + 2, field.width - 6, 19}, name, 0xff16171a);
    }
    draw_tabs(app, canvas);
    draw_timeline(app, canvas);
    char status[640];
    const char *playing = app->playing_document ? document_name(app, app->playing_document) : NULL;
    if (playing)
        snprintf(status, sizeof(status), "%s   |   Playing: %s", app->status, playing);
    else
        snprintf(status, sizeof(status), "%s", app->status);
    prototype_painter_label(app->painter, canvas,
        (PrototypeRect){8, height - 20, width - 16, 20}, status, 0xff16171a);
    if (app->instruments.visible)
        prototype_instrument_draw(&app->instruments, app->project, app->painter, canvas, (float)width, (float)height);
    SkCanvas_restore(canvas);
    if (app->angle) {
        if (!prototype_angle_present(app->angle, error, sizeof(error))) {
            graphics_failure(app, window, error);
            return;
        }
    } else if (!prototype_macos_present(window, &app->raster)) {
        fprintf(stderr, "Cannot present the raster surface\n");
        return;
    }
    if (app->frame_log)
        fprintf(stderr, "Frame: renderer=%s pt=%dx%d pixels=%dx%d playing=%d wall_ms=%.4f\n",
                app->angle ? "angle" : "cpu", width, height, pixel_width, pixel_height,
                (int)app->playing, (glfwGetTime() - began) * 1000);
}

static void frame_changed(GLFWwindow *window, int width, int height)
{
    (void)width;
    (void)height;
    App *app = glfwGetWindowUserPointer(window);
    app->redraw = true;
}

static void refresh(GLFWwindow *window)
{
    App *app = glfwGetWindowUserPointer(window);
    app->redraw = true;
}

static void request_close(GLFWwindow *window)
{
    App *app = glfwGetWindowUserPointer(window);
    if (!can_leave_project(app, window))
        glfwSetWindowShouldClose(window, GLFW_FALSE);
}

static void mouse_button(GLFWwindow *window, int button, int action, int modifiers)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT)
        return;
    App *app = glfwGetWindowUserPointer(window);
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    if (action == GLFW_RELEASE) {
        app->splitter_drag = false;
        app->script_selecting = false;
        if (app->drag.active && app->drag.document == prototype_active_document(app->project) &&
            app->drag.preview_tick != app->drag.note.tick) {
            uint64_t new_index;
            if (prototype_move_note(app->project, app->drag.note.track, app->drag.note.index, app->drag.preview_tick, &new_index)) {
                char text[80];
                snprintf(text, sizeof(text), "Note moved to tick %" PRId64, app->drag.preview_tick);
                message(app, text);
            } else {
                message(app, prototype_error(app->project));
            }
        }
        app->drag.active = false;
        app->redraw = true;
        return;
    }
    if (app->instruments.visible) {
        prototype_instrument_click(&app->instruments, app->project, window, (float)x, (float)y);
        app->redraw = true;
        return;
    }
    if (contains(app->name_field, x, y) && app->tree_document) {
        edit_name(app);
        return;
    }
    if (app->active_script && contains(app->script_view.body, x, y)) {
        edit_source(app, (float)x, (float)y, (modifiers & GLFW_MOD_SHIFT) != 0);
        return;
    }
    if (contains(app->splitter, x, y)) {
        app->splitter_drag = true;
        return;
    }
    if (!apply_pending_text(app))
        return;
    for (size_t i = 0; i < action_count; ++i) {
        if (contains(app->buttons[i], x, y)) {
            activate(app, window, (Action)i);
            return;
        }
    }
    if (contains(app->tree, x, y)) {
        float row = app->tree.y + 27;
        for (size_t i = 0; i < prototype_document_count(app->project); ++i) {
            PrototypeDocumentInfo info;
            if (!prototype_document_info(app->project, i, &info) || !can_open_document(&info))
                continue;
            if (y >= row && y < row + 21) {
                const double now = glfwGetTime();
                if (app->last_tree_click == info.id && now - app->last_tree_click_time < 0.45) {
                    app->last_tree_click = 0;
                    display_document(app, info.id);
                } else {
                    app->tree_document = info.id;
                    if (info.segment)
                        app->primary_document = info.id;
                    app->last_tree_click = info.id;
                    app->last_tree_click_time = now;
                    app->redraw = true;
                }
                return;
            }
            row += 21;
        }
    } else if (contains(app->tabs, x, y)) {
        for (size_t i = 0; i < app->view_count; ++i) {
            const PrototypeRect tab = tab_bounds(app, i);
            if (contains(tab_close_bounds(tab), x, y)) {
                close_document_view(app, window, i);
                return;
            }
            if (contains(tab, x, y)) {
                display_document(app, app->views[i].id);
                return;
            }
        }
    } else if (!app->active_script && contains(app->timeline, x, y) && x >= app->timeline.x + ruler_width) {
        for (size_t i = 0; i < prototype_note_count(app->project); ++i) {
            PrototypeNote note;
            if (prototype_note(app->project, i, &note) && contains(note_bounds(app, note), x, y)) {
                app->drag = (NoteDrag){true, note, x, note.tick, prototype_active_document(app->project)};
                return;
            }
        }
    }
}

static void pointer_moved(GLFWwindow *window, double x, double y)
{
    App *app = glfwGetWindowUserPointer(window);
    if (app->splitter_drag) {
        app->tree_width = (float)fmax(120, x);
        app->redraw = true;
    }
    if (app->script_selecting && app->editing_script && !app->text_edit.before_composition) {
        const PrototypeRect body = app->script_view.body;
        select_source(app, prototype_script_view_hit(&app->script_view, (float)x - body.x, (float)y - body.y));
    }
    if (app->drag.active) {
        const int64_t proposed = (int64_t)round(fmax(0, app->drag.note.tick + (x - app->drag.pointer_x) / app->zoom));
        int64_t snapped;
        if (prototype_snap_sequence(app->project, app->drag.note.track, proposed, PROTOTYPE_SNAP_GRID, &snapped)) {
            app->drag.preview_tick = snapped;
            app->redraw = true;
        }
    }
}

static void scroll(GLFWwindow *window, double x_delta, double y_delta)
{
    App *app = glfwGetWindowUserPointer(window);
    if (app->instruments.visible) {
        double x, y;
        glfwGetCursorPos(window, &x, &y);
        prototype_instrument_scroll(&app->instruments, (float)x, (float)y, y_delta);
        app->redraw = true;
        return;
    }
    if (app->active_script) {
        const bool horizontal = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                                glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
        prototype_script_view_scroll(&app->script_view, (float)(horizontal ? -y_delta : -x_delta) * 20,
                                     horizontal ? 0 : (float)-y_delta * 38);
        app->redraw = true;
        return;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_SUPER) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_SUPER) == GLFW_PRESS) {
        app->zoom = fmaxf(0.08f, fminf(1.6f, app->zoom * (float)pow(1.08, y_delta)));
    } else {
        const double delta = fabs(x_delta) > fabs(y_delta) ? x_delta : y_delta;
        app->scroll_ticks = fmax(0, fmin(INT32_MAX, app->scroll_ticks - delta * 72));
    }
    app->redraw = true;
}

static void key(GLFWwindow *window, int keycode, int scancode, int action, int modifiers)
{
    (void)scancode;
    if (action != GLFW_PRESS)
        return;
    App *app = glfwGetWindowUserPointer(window);
    if (app->instruments.visible) {
        if (keycode == GLFW_KEY_ESCAPE) {
            app->instruments.visible = false;
            app->redraw = true;
        } else if (keycode == GLFW_KEY_S && (modifiers & GLFW_MOD_SUPER) && (modifiers & GLFW_MOD_SHIFT)) {
            activate(app, window, save_project);
        }
        return;
    }
    if (keycode == GLFW_KEY_ESCAPE && app->drag.active) {
        app->drag.active = false;
        app->redraw = true;
    } else if (keycode == GLFW_KEY_SPACE) {
        activate(app, window, app->playing ? stop : play);
    } else if (modifiers & GLFW_MOD_SUPER) {
        if (keycode == GLFW_KEY_O)
            activate(app, window, open_project);
        else if (keycode == GLFW_KEY_S)
            activate(app, window, (modifiers & GLFW_MOD_SHIFT) ? save_project : save_document);
        else if (keycode == GLFW_KEY_Z)
            activate(app, window, (modifiers & GLFW_MOD_SHIFT) ? redo_edit : undo_edit);
        else if (keycode == GLFW_KEY_W)
            close_document_view(app, window, view_index(app, prototype_active_document(app->project)));
    }
}

static void window_error(int code, const char *description)
{
    fprintf(stderr, "GLFW %d: %s\n", code, description);
}

int main(int argc, char **argv)
{
    int width = 900;
    int arg = 1;
    bool audio_log = false;
    bool frame_log = false;
    bool use_hal = true;
    bool juce_midi = false;
    bool midi_echo = false;
    bool midi_thru = false;
    unsigned buffer_frames = 0;
    const char *hal_device = NULL;
    const char *midi_input = NULL;
    const char *midi_output = NULL;
    BackendChoice backend = automatic_backend;
    const char *egl_path = "@loader_path/../Frameworks/libEGL.dylib";
    while (arg < argc) {
        if (strcmp(argv[arg], "--wide") == 0)
            width = 1280;
        else if (strcmp(argv[arg], "--audio-log") == 0)
            audio_log = true;
        else if (strcmp(argv[arg], "--frame-log") == 0)
            frame_log = true;
        else if (strcmp(argv[arg], "--hal") == 0)
            use_hal = true;
        else if (strcmp(argv[arg], "--juce-audio") == 0)
            use_hal = false;
        else if (strcmp(argv[arg], "--hal-device") == 0 && arg + 1 < argc) {
            hal_device = argv[++arg];
            use_hal = true;
        }
        else if (strcmp(argv[arg], "--juce-midi") == 0)
            juce_midi = true;
        else if (strcmp(argv[arg], "--midi-echo") == 0)
            midi_echo = true;
        else if (strcmp(argv[arg], "--midi-thru") == 0)
            midi_thru = true;
        else if (strcmp(argv[arg], "--midi-in") == 0 && arg + 1 < argc)
            midi_input = argv[++arg];
        else if (strcmp(argv[arg], "--midi-out") == 0 && arg + 1 < argc)
            midi_output = argv[++arg];
        else if (strcmp(argv[arg], "--buffer-frames") == 0 && arg + 1 < argc) {
            char *end;
            const char *value = argv[++arg];
            const unsigned long frames = strtoul(value, &end, 10);
            if (end == value || *end || frames < 1 || frames > 8192) {
                fprintf(stderr, "Invalid audio buffer frame count: %s\n", value);
                return EXIT_FAILURE;
            }
            buffer_frames = (unsigned)frames;
        } else if (strcmp(argv[arg], "--cpu") == 0)
            backend = cpu_backend;
        else if (strcmp(argv[arg], "--gpu") == 0)
            backend = gpu_backend;
        else if (strcmp(argv[arg], "--angle-library") == 0 && arg + 1 < argc)
            egl_path = argv[++arg];
        else
            break;
        ++arg;
    }
    if (argc - arg > 2 || (arg < argc && argv[arg][0] == '-')) {
        fprintf(stderr, "Usage: %s [--wide] [--audio-log] [--frame-log] [--hal|--hal-device UID|--juce-audio]"
                        " [--buffer-frames FRAMES] [--cpu|--gpu]"
                        " [--angle-library FILE] [--juce-midi] [--midi-in NAME] [--midi-out NAME] [--midi-echo] [--midi-thru]"
                        " [PROJECT [SEGMENT]]\n", argv[0]);
        return EXIT_FAILURE;
    }

    glfwSetErrorCallback(window_error);
    if (!glfwInit())
        return EXIT_FAILURE;
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow *window = glfwCreateWindow(width, 640, "Producer C Prototype", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwSetWindowSizeLimits(window, 600, 400, GLFW_DONT_CARE, GLFW_DONT_CARE);

    App app = {.window = window, .project = prototype_create(), .painter = prototype_painter_create(),
               .tree_width = 202, .zoom = 0.35f, .redraw = true, .audio_log = audio_log, .frame_log = frame_log,
               .gpu_required = backend == gpu_backend};
    if (!app.project || !app.painter) {
        fprintf(stderr, "Cannot initialize the project bridge or the Reskia painter\n");
        prototype_painter_destroy(app.painter);
        prototype_destroy(app.project);
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
    initialize_layout(&app);
    glfwSetWindowUserPointer(window, &app);
    glfwSetFramebufferSizeCallback(window, frame_changed);
    glfwSetWindowSizeCallback(window, frame_changed);
    glfwSetWindowRefreshCallback(window, refresh);
    glfwSetWindowCloseCallback(window, request_close);
    glfwSetMouseButtonCallback(window, mouse_button);
    glfwSetCursorPosCallback(window, pointer_moved);
    glfwSetScrollCallback(window, scroll);
    glfwSetKeyCallback(window, key);
    if (app.audio_log)
        prototype_enable_callback_profiling(app.project);
    if (backend == cpu_backend) {
        message(&app, "CPU raster");
    } else {
        char error[256];
        app.angle = prototype_angle_open(window, egl_path, error, sizeof(error));
        if (app.angle)
            message(&app, "ANGLE Metal");
        else
            graphics_failure(&app, window, error);
    }
    bool audio_opened = true;
    if (!app.graphics_failed) {
        audio_opened = juce_midi || prototype_use_core_midi(app.project);
        if (!audio_opened)
            message(&app, prototype_error(app.project));
    }
    if (!app.graphics_failed && audio_opened) {
        if (use_hal) {
            char status[256];
            app.hal = prototype_hal_open(app.project, hal_device, buffer_frames, audio_log, status, sizeof(status));
            audio_opened = app.hal != NULL;
            message(&app, status);
        } else if (buffer_frames) {
            audio_opened = prototype_configure_juce_output(app.project, (int)buffer_frames, NULL);
            if (!audio_opened)
                message(&app, prototype_error(app.project));
        }
    }
    // A restored rack binds to the current audio player.
    if (!app.graphics_failed && audio_opened && arg < argc)
        load_project(&app, argv[arg], arg + 1 == argc ? NULL : argv[arg + 1]);
    if (!app.graphics_failed && audio_opened && (midi_input || midi_output)) {
        audio_opened = prototype_configure_midi_io(app.project, midi_input, midi_output, midi_echo, midi_thru, true);
        if (audio_opened) {
            app.watch_midi = true;
            fprintf(stderr, "MIDI backend: %s\n", juce_midi ? "JUCE" : "Core MIDI");
            log_midi(&app, "configured");
        } else {
            message(&app, prototype_error(app.project));
        }
    }
    if (!audio_opened)
        glfwSetWindowShouldClose(window, GLFW_TRUE);

    while (!glfwWindowShouldClose(window)) {
        if (app.redraw)
            draw(&app, window);
        if (app.redraw || glfwWindowShouldClose(window))
            continue;
        const bool active = app.playing || app.stopping || app.captures[0].active ||
            app.captures[1].active || app.instruments.pending;
        if (active || app.watch_midi || app.hal) {
            glfwWaitEventsTimeout(active ? 0.05 : 0.2);
            poll_hal(&app);
            poll_midi(&app);
            poll_playback(&app);
            poll_captures(&app);
            if (app.instruments.pending && prototype_instrument_poll(&app.instruments, app.project))
                app.redraw = true;
        } else {
            glfwWaitEvents();
        }
    }
    prototype_angle_close(app.angle);
    prototype_raster_dispose(&app.raster);
    free(app.views);
    YGNodeFreeRecursive(app.layout.root);
    finish_text_edit(&app, false);
    prototype_script_view_dispose(&app.script_view);
    prototype_painter_destroy(app.painter);
    const bool hal_closed = prototype_hal_close(app.hal, app.project);
    if (!hal_closed)
        fprintf(stderr, "Cannot release the Core Audio HAL callback\n");
    prototype_destroy(app.project);
    glfwDestroyWindow(window);
    glfwTerminate();
    return hal_closed && audio_opened && !app.graphics_failed ? EXIT_SUCCESS : EXIT_FAILURE;
}
