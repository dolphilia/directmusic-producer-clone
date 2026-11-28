#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProducerPrototype ProducerPrototype;
typedef enum PrototypeMicrophoneAccess {
    PROTOTYPE_MICROPHONE_PENDING = 0,
    PROTOTYPE_MICROPHONE_AUTHORIZED = 1,
    PROTOTYPE_MICROPHONE_DENIED = 2,
    PROTOTYPE_MICROPHONE_RESTRICTED = 3,
} PrototypeMicrophoneAccess;

PrototypeMicrophoneAccess prototype_request_microphone_access(void);
void prototype_deactivate_ime(void* native_view);
bool prototype_system_prefers_japanese(void);
void prototype_route_quit_to_window(void* native_view);
void prototype_attach_palette(void* owner_view, void* palette_view);
void prototype_detach_palette(void* palette_view);
uint32_t prototype_macos_output_stream_latency(const char* device_uid);
typedef struct PrototypeExternalOutput PrototypeExternalOutput;

enum { PROTOTYPE_DOCUMENT_SCRIPT = 8 };

// Session and document calls run on the application thread. Project replacement
// or document removal invalidates the affected handles. Use ID and index values
// from the current list after an edit.
// List queries accept a null output to obtain the count. The caller owns the
// result array and copies borrowed strings before issuing another query in the
// same group. Input buffers remain valid for the duration of the call.
// A false status leaves a diagnostic in prototype_error. Playback preparation
// snapshots documents and keeps their material alive on the engine side.
// The external audio handle must stop receiving callbacks before it is closed.
typedef struct {
    uint64_t id;
    const char* name;
    const char* path;
    bool segment;
    bool dirty;
    bool can_undo;
    bool can_redo;
    uint8_t kind;
} PrototypeDocumentInfo;

typedef struct {
    int64_t tick;
    int64_t length;
    uint64_t track;
    uint64_t index;
    uint32_t channel;
    uint8_t pitch;
    uint8_t velocity;
} PrototypeNote;

typedef struct {
    uint64_t track, event;
    uint8_t scope;
} PrototypeBandAddress;

typedef struct {
    PrototypeBandAddress address;
    int64_t logical, physical;
    uint32_t groups;
    const char* name;
} PrototypeBandEvent;

typedef struct {
    uint32_t patch, pchannel, flags, priority;
    uint32_t keys[4];
    int16_t transpose;
    uint8_t pan, volume;
    const char* name;
} PrototypeBandInstrument;

typedef struct {
    uint64_t index;
    uint32_t bank, program;
    const char* name;
} PrototypeDlsInstrument;
/* Returned name pointers are borrowed until the next DLS catalog query. */
bool prototype_dls_instruments(ProducerPrototype*, uint64_t document, PrototypeDlsInstrument*,
                               size_t capacity, size_t* total);
typedef struct {
    uint64_t index, wave;
    uint32_t condition, loop_start, loop_length;
    uint16_t key_low, key_high, velocity_low, velocity_high, unity_note, options, key_group;
    const char* wave_name;
} PrototypeDlsRegion;
bool prototype_new_dls(ProducerPrototype*, const char* name, uint64_t* document);
bool prototype_dls_waves(ProducerPrototype*, uint64_t document, const char** names,
                          size_t capacity, size_t* total);
bool prototype_dls_import_wave(ProducerPrototype*, uint64_t document, const char* path, uint64_t* wave);
bool prototype_dls_add_instrument(ProducerPrototype*, uint64_t document, uint64_t wave,
                                   bool from_tree, uint64_t* instrument);
/* Names from a Region query are borrowed until the next DLS catalog or Region query. */
bool prototype_dls_regions(ProducerPrototype*, uint64_t document, uint64_t instrument,
                           uint32_t audition_rate, PrototypeDlsRegion*, size_t capacity, size_t* total);
bool prototype_dls_edit_regions(ProducerPrototype*, uint64_t document, uint64_t instrument,
                                 uint8_t operation, uint64_t region_or_wave, uint64_t* selected);
bool prototype_dls_set_range(ProducerPrototype*, uint64_t document, uint64_t instrument,
                             uint64_t region, uint16_t key_low, uint16_t key_high,
                             uint16_t velocity_low, uint16_t velocity_high);
bool prototype_dls_set_loop(ProducerPrototype*, uint64_t document, uint64_t instrument,
                            uint64_t region, uint32_t start, uint32_t length);
bool prototype_dls_audition(ProducerPrototype*, uint64_t document, uint64_t instrument,
                            const uint64_t* region, uint8_t pitch, uint32_t audition_rate,
                            bool* sounding);
bool prototype_stop_audition(ProducerPrototype*);
bool prototype_document_undo(ProducerPrototype*, uint64_t document, bool redo);
typedef struct {
    uint64_t frames;
    uint32_t sample_rate, loop_start, loop_length;
    uint16_t channels, bits;
} PrototypeWaveInfo;
typedef struct { int64_t read_ahead; bool streaming, no_preroll; } PrototypeWaveStreaming;
typedef struct { float left_low, left_high, right_low, right_high; } PrototypeWavePoint;
bool prototype_wave_info(ProducerPrototype*, uint64_t document, const uint64_t* pool_wave,
                         PrototypeWaveInfo*);
bool prototype_wave_get_streaming(ProducerPrototype*, uint64_t document, PrototypeWaveStreaming*);
bool prototype_wave_set_streaming(ProducerPrototype*, uint64_t document, PrototypeWaveStreaming);
bool prototype_wave_plot(ProducerPrototype*, uint64_t document, const uint64_t* pool_wave,
                         uint64_t begin, uint64_t end, PrototypeWavePoint*, size_t count);
bool prototype_dls_extract_wave(ProducerPrototype*, uint64_t collection, uint64_t pool_wave,
                                uint64_t* document);
bool prototype_wave_import(ProducerPrototype*, const char* path, uint64_t* document);
bool prototype_wave_edit_pcm(ProducerPrototype*, uint64_t document, const uint64_t* pool_wave,
                             const uint32_t* percent, uint64_t begin, uint64_t end);
bool prototype_wave_pcm_clipboard(ProducerPrototype*, uint64_t document, const uint64_t* pool_wave,
                                  uint8_t operation, uint64_t begin, uint64_t end);
bool prototype_wave_pcm_can_paste(ProducerPrototype*, uint64_t document, const uint64_t* pool_wave);
bool prototype_wave_copy_to_dls(ProducerPrototype*, uint64_t wave, uint64_t collection, uint64_t* pool_wave);
bool prototype_wave_set_loop(ProducerPrototype*, uint64_t document, uint64_t begin, uint64_t end);
bool prototype_wave_snap(ProducerPrototype*, uint64_t document, const uint64_t* pool_wave, uint64_t* begin, uint64_t* end);
bool prototype_wave_loop_tool(ProducerPrototype*, uint64_t document, uint8_t operation, uint64_t begin, uint64_t end);
bool prototype_wave_audition(ProducerPrototype*, uint64_t document, const uint64_t* pool_wave,
                             uint64_t begin, uint64_t end, bool loop);

typedef struct { uint64_t track, part; } PrototypeWavePartAddress;
typedef struct { PrototypeWavePartAddress part; uint64_t item; } PrototypeWaveAddress;
typedef struct { PrototypeWavePartAddress part; uint32_t visible_variations; } PrototypeWaveAudition;
typedef struct {
    PrototypeWavePartAddress address;
    uint32_t pchannel, variations, layers;
    bool clock_time;
} PrototypeWavePart;
typedef struct {
    PrototypeWavePartAddress address;
    uint32_t pchannel, variations, layers;
    bool clock_time;
    uint32_t visible_variations;
} PrototypeWavePartView;
typedef struct {
    PrototypeWaveAddress address;
    int64_t start_tick, end_tick;
    uint32_t layer, variations;
    char name[256];
} PrototypeWaveEvent;
typedef struct {
    uint64_t source;
    int64_t start, duration, offset;
    int32_t logical, volume, pitch;
    uint32_t loop_start, loop_end, variations, part_variations, flags;
    uint16_t volume_range, pitch_range;
    bool clock_time;
} PrototypeWaveItemSettings;
/* Property durations represent the displayed range. The bridge preserves its
   exact saved length when the displayed Start and End are unchanged. */
bool prototype_wave_item_settings(ProducerPrototype*, uint64_t segment, PrototypeWaveAddress, PrototypeWaveItemSettings*);
bool prototype_wave_set_item_settings(ProducerPrototype*, uint64_t segment, PrototypeWaveAddress, const PrototypeWaveItemSettings*);
bool prototype_wave_music_time(ProducerPrototype*, uint64_t segment, uint64_t track, bool distance,
                               bool offset, int64_t fields[4], bool write, int64_t* value);
bool prototype_wave_step_music_time(ProducerPrototype*, uint64_t segment, uint64_t track, bool distance,
                                    bool logical, int64_t fields[4], uint8_t column, bool increase);
bool prototype_wave_length_reference(ProducerPrototype*, uint64_t segment, int64_t start,
                                     int64_t duration, int64_t* reference);
enum { PROTOTYPE_WAVE_LOOP_START, PROTOTYPE_WAVE_LOOP_END, PROTOTYPE_WAVE_LOOP_LENGTH };
/* Loop time columns express offsets into the media using the placement tempo.
   Samples, including an inclusive End, are the authoritative edit values. */
bool prototype_wave_loop_music_time(ProducerPrototype*, uint64_t segment, uint64_t track,
                                    int64_t start, uint32_t first_sample, uint32_t sample_rate,
                                    uint8_t field, int64_t fields[4], bool write, int64_t* samples);
bool prototype_wave_parts(ProducerPrototype*, uint64_t segment, PrototypeWavePart*, size_t, size_t*);
bool prototype_wave_part_views(ProducerPrototype*, uint64_t segment, PrototypeWavePartView*, size_t, size_t*);
bool prototype_wave_part_set_visibility(ProducerPrototype*, uint64_t segment, PrototypeWaveAudition);
bool prototype_wave_events(ProducerPrototype*, uint64_t segment, PrototypeWaveEvent*, size_t, size_t*);
bool prototype_wave_place(ProducerPrototype*, uint64_t segment, uint64_t wave,
                          const PrototypeWavePartAddress*, uint32_t layer, uint32_t variations,
                          int64_t tick, uint64_t begin, uint64_t end, bool from_tree, PrototypeWaveAddress*);
bool prototype_wave_add_part(ProducerPrototype*, uint64_t segment, uint64_t track, uint32_t pchannel);
bool prototype_wave_add_layer(ProducerPrototype*, uint64_t segment, PrototypeWavePartAddress, uint32_t before);
bool prototype_wave_move(ProducerPrototype*, uint64_t segment, PrototypeWaveAddress,
                         PrototypeWavePartAddress, uint32_t layer, int64_t tick, bool resize,
                         bool preserve_subtick, PrototypeWaveAddress*);
bool prototype_wave_delete(ProducerPrototype*, uint64_t segment, PrototypeWaveAddress);
bool prototype_wave_select_variation(ProducerPrototype*, uint8_t choice, uint64_t sounding);

// The embedded_track member is UINT64_MAX for standalone Style documents.
typedef struct { uint64_t document, embedded_track; } PrototypeStyleSource;
typedef struct {
    uint64_t index;
    uint32_t measures, groove_low, groove_high, parts;
    bool motif;
    char name[256];
} PrototypeStylePattern;
typedef struct {
    uint64_t reference, part;
    uint32_t pchannel, measures, beats, denominator, grids;
    uint32_t unselected_colour, selected_colour;
    uint32_t choices[32];
    uint8_t identity[16];
    bool shared;
    char name[256];
} PrototypeStylePart;
typedef struct { uint32_t unselected_colour, selected_colour, variations; } PrototypeStyleDisplay;
typedef struct {
    uint64_t index;
    int64_t tick;
    int32_t duration;
    uint32_t variations;
    uint8_t pitch, velocity;
} PrototypeStyleNote;
bool prototype_style_tracks(ProducerPrototype*, uint64_t document, uint64_t*, size_t, size_t*);
bool prototype_style_patterns(ProducerPrototype*, PrototypeStyleSource, PrototypeStylePattern*, size_t, size_t*);
bool prototype_style_parts(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern, PrototypeStylePart*, size_t, size_t*);
bool prototype_style_displays(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern, uint64_t reference,
                              PrototypeStyleDisplay*, size_t capacity, size_t* count);
bool prototype_pattern_add_display(ProducerPrototype*, PrototypeStyleSource, uint64_t reference, uint32_t variations);
bool prototype_pattern_remove_display(ProducerPrototype*, PrototypeStyleSource, uint64_t reference, uint64_t display);
bool prototype_style_set_note_colour(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern,
                                     uint64_t reference, uint64_t display, bool selected, uint32_t rgb);
bool prototype_style_notes(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern, uint64_t part,
                           PrototypeStyleNote*, size_t, size_t*);
bool prototype_style_create(ProducerPrototype*, const char* name, uint64_t* document);
bool prototype_style_add_pattern(ProducerPrototype*, uint64_t document, const char* name, bool motif, uint64_t* pattern);
bool prototype_style_unshare_part(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern, uint64_t reference);
bool prototype_style_set_variation(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern, uint64_t reference,
                                   uint8_t row, uint32_t choices);
bool prototype_style_update_note(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern, uint64_t reference,
                                 uint8_t operation, const PrototypeStyleNote*, bool snap, uint64_t* index);
// Edge 0 moves the note, 1 resizes its start, and 2 resizes its end.
bool prototype_style_drag_timing(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern, uint64_t reference,
                                uint64_t index, int64_t delta, uint8_t edge, bool free_length,
                                int64_t* tick, int32_t* duration);
bool prototype_style_audition(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern, uint8_t variation, bool loop);

typedef struct {
    uint64_t style, chord_map, harmony, output, band, motif;
    uint32_t seed;
    uint16_t measures, motif_measure;
    uint8_t shape, activity, variation;
    bool intro, ending;
} PrototypeStylePlayer;
bool prototype_style_player_settings(ProducerPrototype*, uint64_t selected, PrototypeStylePlayer*);
bool prototype_style_player_compose(ProducerPrototype*, const char* name, const PrototypeStylePlayer*,
                                    bool audition, uint64_t* output);
typedef struct { int64_t tick, length; bool playing, motif_playing; } PrototypeStylePlayerPreview;
bool prototype_style_player_replay(ProducerPrototype*, uint64_t saved_output);
bool prototype_style_player_motif_preview(ProducerPrototype*, uint64_t style, uint64_t pattern, uint64_t band);
bool prototype_style_player_stop_preview(ProducerPrototype*, bool motif, bool clear);
bool prototype_style_player_preview_status(ProducerPrototype*, PrototypeStylePlayerPreview*);
typedef struct { uint64_t index; char name[256]; } PrototypeStyleBand;
bool prototype_style_bands(ProducerPrototype*, uint64_t document, PrototypeStyleBand*, size_t, size_t*);
typedef struct { int64_t start, loop_start, loop_end; uint32_t repeats, resolution; } PrototypeMotifTiming;
bool prototype_style_motif_timing(ProducerPrototype*, uint64_t document, uint64_t pattern, PrototypeMotifTiming*);
bool prototype_style_set_motif_timing(ProducerPrototype*, uint64_t document, uint64_t pattern, PrototypeMotifTiming);
bool prototype_style_set_motif_boundary(ProducerPrototype*, uint64_t document, uint64_t pattern, uint8_t mode);
bool prototype_style_add_band(ProducerPrototype*, uint64_t document, const char* name, PrototypeBandAddress*);
bool prototype_style_default_band(ProducerPrototype*, uint64_t document, uint64_t band);
const char* prototype_owned_band_name(ProducerPrototype*, uint64_t document, PrototypeBandAddress);
bool prototype_style_set_groove(ProducerPrototype*, PrototypeStyleSource, uint64_t pattern, uint32_t low, uint32_t high);
bool prototype_motif_launch(ProducerPrototype*, uint64_t style, uint64_t pattern, uint64_t host,
                            int64_t cursor, uint8_t variation, uint64_t* token);
bool prototype_motif_stop(ProducerPrototype*, uint64_t token);

enum { PROTOTYPE_HARMONY_CHORD, PROTOTYPE_HARMONY_SIGNPOST, PROTOTYPE_HARMONY_MAP, PROTOTYPE_HARMONY_STYLE };
typedef struct { uint64_t index; uint8_t kind; } PrototypeHarmonyTrack;
typedef struct {
    uint64_t index;
    int64_t time;
    uint32_t mask;
    char name[256];
} PrototypeHarmonyEvent;
typedef struct { uint32_t chord, scale, inversions, levels; uint8_t root, scale_root; } PrototypeSubChord;
bool prototype_harmony_tracks(ProducerPrototype*, uint64_t segment, PrototypeHarmonyTrack*, size_t, size_t*);
bool prototype_harmony_events(ProducerPrototype*, uint64_t segment, PrototypeHarmonyTrack,
                              PrototypeHarmonyEvent*, size_t, size_t*);
bool prototype_harmony_chord(ProducerPrototype*, uint64_t segment, uint64_t track, uint64_t event,
                             uint8_t level, PrototypeSubChord*);
bool prototype_harmony_edit_chord(ProducerPrototype*, uint64_t segment, uint64_t track, uint64_t event,
                                  int64_t time, const char* name, const PrototypeSubChord levels[4], uint8_t changed);
bool prototype_harmony_signpost(ProducerPrototype*, uint64_t segment, uint64_t track, uint64_t event,
                                int64_t time, uint32_t groups);
bool prototype_harmony_assign(ProducerPrototype*, uint64_t segment, PrototypeHarmonyTrack, uint64_t event,
                              int64_t time, uint64_t source);
bool prototype_harmony_delete(ProducerPrototype*, uint64_t segment, PrototypeHarmonyTrack, uint64_t event);
bool prototype_harmony_compose(ProducerPrototype*, uint64_t segment, uint64_t signpost_track, uint32_t seed);
bool prototype_style_track_seed(ProducerPrototype*, uint64_t segment, uint64_t track, bool enabled, uint32_t seed);

typedef struct {
    uint16_t id;
    uint32_t flags;
    int32_t x, y;
    bool positioned;
    char name[256];
} PrototypeChordMapNode;
typedef struct { uint16_t target, weight, min_beats, max_beats; uint32_t flags; } PrototypeChordMapEdge;
bool prototype_chordmap_new(ProducerPrototype*, const char* name, uint64_t* output);
bool prototype_chordmap_nodes(ProducerPrototype*, uint64_t document, PrototypeChordMapNode*, size_t, size_t*);
bool prototype_chordmap_edges(ProducerPrototype*, uint64_t document, uint16_t node,
                              PrototypeChordMapEdge*, size_t, size_t*);
bool prototype_chordmap_add_node(ProducerPrototype*, uint64_t document, uint16_t palette, uint16_t* output);
bool prototype_chordmap_move_node(ProducerPrototype*, uint64_t document, uint16_t node, int32_t x, int32_t y);
bool prototype_chordmap_delete_node(ProducerPrototype*, uint64_t document, uint16_t node);
bool prototype_chordmap_set_edge(ProducerPrototype*, uint64_t document, uint16_t origin, uint64_t index, PrototypeChordMapEdge);
bool prototype_chordmap_delete_edge(ProducerPrototype*, uint64_t document, uint16_t origin, uint64_t index);
bool prototype_chordmap_signpost(ProducerPrototype*, uint64_t document, uint16_t node, uint32_t groups,
                                 const uint16_t* cadence, uint64_t* output);

enum { PROTOTYPE_TIMED_COMMAND, PROTOTYPE_TIMED_LYRIC, PROTOTYPE_TIMED_MARKER, PROTOTYPE_TIMED_MUTE,
       PROTOTYPE_TIMED_TRIGGER, PROTOTYPE_TIMED_SCRIPT };
typedef struct { uint64_t index; uint8_t kind; } PrototypeTimedTrack;
typedef struct {
    uint64_t index;
    int64_t time, logical;
    uint32_t a, b, c, d;
    const char* text;
    uint64_t reference;
    const char* referenceName;
    int64_t anchor;
} PrototypeTimedEvent;
// Reference events use a for timing/play flags, b for trigger item flags, and text for the
// routine or Motif. reference is a document ID, 0 for empty, or UINT64_MAX for a stored link
// whose target is unavailable. A stored reference is retained when its ID is unchanged.
bool prototype_timed_tracks(ProducerPrototype*, uint64_t segment, PrototypeTimedTrack*, size_t, size_t*);
bool prototype_timed_events(ProducerPrototype*, uint64_t segment, PrototypeTimedTrack, PrototypeTimedEvent*, size_t, size_t*);
bool prototype_timed_edit(ProducerPrototype*, uint64_t segment, PrototypeTimedTrack, const PrototypeTimedEvent*);
bool prototype_timed_delete(ProducerPrototype*, uint64_t segment, PrototypeTimedTrack, uint64_t event);
bool prototype_timed_place(ProducerPrototype*, uint64_t segment, PrototypeTimedTrack,
                            uint64_t* events, size_t count, int64_t delta, bool copy, bool* changed);
// Indices are borrowed for the call. The bridge owns the copied Trigger records and
// their source path. A paste writes the new selection into the caller's output buffer.
bool prototype_copy_triggers(ProducerPrototype*, uint64_t segment, uint64_t track,
                             const uint64_t* events, size_t count, bool cut);
size_t prototype_trigger_paste_count(ProducerPrototype*, uint64_t segment, uint64_t track, int64_t beat);
bool prototype_paste_triggers(ProducerPrototype*, uint64_t segment, uint64_t track, int64_t beat,
                              bool overwrite, uint64_t* events, size_t capacity);
// Script copies retain the source Project and the selected row's length when requested.
// As with Trigger pastes, the returned selection belongs to the caller.
bool prototype_copy_script_routines(ProducerPrototype*, uint64_t segment, uint64_t track,
                                    const uint64_t* events, size_t count, bool wholeRow);
size_t prototype_script_paste_count(ProducerPrototype*, uint64_t segment, uint64_t track, int64_t beat);
// Copy the borrowed missing name before calling back into the paste workflow.
// A null path clears the reference; a null missing name signals a ready paste.
bool prototype_prepare_script_paste(ProducerPrototype*, uint64_t segment, uint64_t track, int64_t beat,
                                    const char** missing);
bool prototype_resolve_script_paste(ProducerPrototype*, const char* path, uint64_t* imported,
                                    const char** missing);
bool prototype_paste_script_routines(ProducerPrototype*, uint64_t segment, uint64_t track, int64_t beat,
                                     bool overwrite, uint64_t* events, size_t capacity);
bool prototype_marker_range(ProducerPrototype*, uint64_t segment, uint64_t track, bool enter,
                            int64_t begin, int64_t end, uint8_t pulse, bool mark);
bool prototype_mute_interval(ProducerPrototype*, uint64_t segment, uint64_t track,
                             uint32_t pchannel, int64_t begin, int64_t end, uint32_t target);
bool prototype_lyric_status(ProducerPrototype*, int64_t* time, const char** text);

typedef struct { uint64_t track, object, parameter; } PrototypeParamAddress;
typedef struct {
    PrototypeParamAddress address;
    uint32_t stage, channel, parameterIndex;
    uint8_t kind; // 0 Track header, 1 Velocity Gain, 2 Echo, 3 retained parameter, 4 WavesReverb InGain
    bool referenceTime, clockTime, playEnabled;
} PrototypeParamLane;
typedef struct {
    uint32_t groups;
    bool playEnabled, clockTime;
    const char *object, *channels, *address, *timeFormat, *issue;
} PrototypeParamTrackProperties;
typedef struct {
    uint64_t index;
    int64_t start, end;
    float from, to;
    uint32_t shape, flags;
} PrototypeParamCurve;
typedef struct { int64_t ticks; double value; } PrototypeParamMove;
typedef struct {
    uint32_t stage, channel, buffer, index, parameter;
    uint8_t kind; // 0 insert a Velocity Tool, 1 existing Velocity Tool, 2 Echo, 3 unavailable
    const char* name;
} PrototypeParamDestination;
bool prototype_param_lanes(ProducerPrototype*, uint64_t document, PrototypeParamLane*, size_t, size_t*);
// Strings are borrowed until the next parameter track properties read on this session.
bool prototype_param_track_properties(ProducerPrototype*, uint64_t document, PrototypeParamAddress,
                                      PrototypeParamTrackProperties*);
bool prototype_param_track_group(ProducerPrototype*, uint64_t document, uint64_t track, uint32_t group);
bool prototype_param_track_flag(ProducerPrototype*, uint64_t document, uint64_t track, bool clockTime, bool enabled);
bool prototype_param_targets(ProducerPrototype*, uint64_t document, PrototypeParamDestination*, size_t, size_t*);
bool prototype_param_delete_lane(ProducerPrototype*, uint64_t document, PrototypeParamAddress);
bool prototype_param_default_curve(ProducerPrototype*, uint64_t document, uint64_t track, int64_t tick, PrototypeParamCurve*);
bool prototype_param_add(ProducerPrototype*, uint64_t document, uint64_t track, PrototypeParamDestination);
bool prototype_param_curves(ProducerPrototype*, uint64_t document, PrototypeParamAddress, PrototypeParamCurve*, size_t, size_t*);
bool prototype_param_set_curve(ProducerPrototype*, uint64_t document, PrototypeParamAddress, PrototypeParamCurve);
bool prototype_param_delete_curve(ProducerPrototype*, uint64_t document, PrototypeParamAddress, uint64_t index);
PrototypeParamMove prototype_preview_echo_move(PrototypeParamCurve*, size_t, PrototypeParamMove);
bool prototype_move_echo_curves(ProducerPrototype*, uint64_t document, PrototypeParamAddress,
                                const size_t* indices, size_t, PrototypeParamMove, bool copy);
// 0: flip vertically, 1: use the stored start value, 2: start from the current value.
bool prototype_edit_echo_group(ProducerPrototype*, uint64_t document, PrototypeParamAddress,
                               const size_t* indices, size_t, uint8_t operation);
double prototype_param_value(PrototypeParamCurve, double fraction);

typedef struct { const char* name; const char* issue; uint64_t line; } PrototypeScriptRoutine;
typedef struct {
    uint64_t sequence;
    int64_t time;
    uint64_t frame;
    const char* text;
    bool error;
} PrototypeScriptMessage;
bool prototype_script_create(ProducerPrototype*, const char* name, uint64_t* output);
bool prototype_script_source(ProducerPrototype*, uint64_t script, const char** text);
bool prototype_script_set_source(ProducerPrototype*, uint64_t script, const char* text);
bool prototype_script_routines(ProducerPrototype*, uint64_t script, PrototypeScriptRoutine*, size_t, size_t*);
bool prototype_script_call(ProducerPrototype*, uint64_t script, const char* routine);
bool prototype_script_call_with_transport(ProducerPrototype*, uint64_t script, const char* routine, bool* queued_primary);
bool prototype_script_messages(ProducerPrototype*, PrototypeScriptMessage*, size_t, size_t*);
void prototype_clear_script_messages(ProducerPrototype*);
bool prototype_script_primary(ProducerPrototype*, uint64_t* token, uint64_t* document);

typedef struct { uint64_t document; uint8_t scope; } PrototypeExtensionAddress;
// Kind values are the native document kinds: AudioPath 7, Container 9, ToolGraph 10.
// Scope 0 uses the standalone document, scope 1 uses an embedded object, and scope 2 uses a Segment's AudioPath ToolGraph.
bool prototype_extension_create(ProducerPrototype*, uint8_t kind, const char* name, uint64_t*);
bool prototype_extension_embed(ProducerPrototype*, PrototypeExtensionAddress destination, uint8_t kind, uint64_t source);
bool prototype_extension_exists(ProducerPrototype*, PrototypeExtensionAddress, uint8_t kind);
bool prototype_export_runtime(ProducerPrototype*, uint64_t document, const char* path);

typedef struct {
    uint64_t index, source;
    const char* name;
    const char* alias;
    const char* filename;
    uint8_t kind;
    bool reference, embedded, keep;
} PrototypeContainerEntry;
bool prototype_container_entries(ProducerPrototype*, PrototypeExtensionAddress, PrototypeContainerEntry*, size_t, size_t*);
typedef struct {
    uint64_t index, source;
    const char* alias;
    uint8_t operation; // 0 add design link, 1 change properties, 2 remove, 3 embed actual data
    bool reference, keep;
} PrototypeContainerChange;
bool prototype_container_edit(ProducerPrototype*, PrototypeExtensionAddress, const PrototypeContainerChange*, size_t);
bool prototype_container_resolve(ProducerPrototype*, PrototypeExtensionAddress, uint64_t index);
bool prototype_container_play(ProducerPrototype*, PrototypeExtensionAddress, const char* alias);

typedef struct {
    uint64_t index;
    const char* name;
    float gain;
    bool velocity, enabled;
} PrototypeTool;
bool prototype_tool_graph(ProducerPrototype*, PrototypeExtensionAddress, PrototypeTool*, size_t, size_t*);
// group UINT64_MAX returns the indexed Tool's channels. For group enumeration, index is ignored
// and group UINT64_MAX-1 returns the number of explicit or inferred groups.
bool prototype_tool_channels(ProducerPrototype*, PrototypeExtensionAddress, uint64_t index, uint64_t group,
                             uint32_t*, size_t, size_t*);
bool prototype_tool_groups(ProducerPrototype*, PrototypeExtensionAddress, uint64_t group, const uint32_t*, size_t);
bool prototype_tool_assign(ProducerPrototype*, PrototypeExtensionAddress, uint64_t index, const uint32_t*, size_t, bool enabled);
bool prototype_tool_add(ProducerPrototype*, PrototypeExtensionAddress, const uint32_t*, size_t);
bool prototype_tool_edit(ProducerPrototype*, PrototypeExtensionAddress, uint64_t index, const char* name, const float* gain);
bool prototype_tool_move(ProducerPrototype*, PrototypeExtensionAddress, uint64_t from, uint64_t to);
bool prototype_tool_remove(ProducerPrototype*, PrototypeExtensionAddress, uint64_t index);

typedef struct {
    uint64_t index, port;
    const char* name;
    uint32_t channels, flags;
    int32_t volume, pan;
} PrototypePathBuffer;
typedef struct {
    uint64_t port, route;
    uint32_t base, count;
} PrototypePathRoute;
typedef struct {
    uint64_t index, target;
    const char* name;
    int32_t attenuation;
    uint8_t kind; // 0 retained, 1 WAV Reverb, 2 Echo, 3 FileOutput, 4 Send
} PrototypePathEffect;
bool prototype_audio_path_buffers(ProducerPrototype*, PrototypeExtensionAddress, PrototypePathBuffer*, size_t, size_t*);
bool prototype_audio_path_routes(ProducerPrototype*, PrototypeExtensionAddress, PrototypePathRoute*, size_t, size_t*);
bool prototype_audio_path_effects(ProducerPrototype*, PrototypeExtensionAddress, uint64_t buffer, PrototypePathEffect*, size_t, size_t*);
// Return input buses when buffer is set, or the buffer indices for the selected port and route.
bool prototype_audio_path_indices(ProducerPrototype*, PrototypeExtensionAddress, uint64_t buffer, uint64_t port,
                                   uint64_t route, uint32_t*, size_t, size_t*);
typedef enum {
    PROTOTYPE_PATH_ADD_BUFFER, PROTOTYPE_PATH_DELETE_BUFFER, PROTOTYPE_PATH_LEVELS, PROTOTYPE_PATH_BUSES,
    PROTOTYPE_PATH_ADD_PORT, PROTOTYPE_PATH_PORT_RANGE, PROTOTYPE_PATH_ROUTE, PROTOTYPE_PATH_DELETE_ROUTE,
    PROTOTYPE_PATH_INSERT_EFFECT, PROTOTYPE_PATH_EFFECT_NAME, PROTOTYPE_PATH_MOVE_EFFECT, PROTOTYPE_PATH_DELETE_EFFECT,
    PROTOTYPE_PATH_NEW_SEND, PROTOTYPE_PATH_SET_SEND
} PrototypeAudioPathOperation;
typedef struct {
    uint64_t index, item, target;
    int32_t first, second;
    uint32_t operation;
    const char* name;
    const uint32_t* indices;
    size_t count;
} PrototypeAudioPathChange;
bool prototype_audio_path_edit(ProducerPrototype*, PrototypeExtensionAddress, PrototypeAudioPathChange);

size_t prototype_band_event_count(ProducerPrototype*, uint64_t document);
bool prototype_band_event(ProducerPrototype*, uint64_t document, size_t offset, PrototypeBandEvent*);
size_t prototype_band_instrument_count(ProducerPrototype*, uint64_t document, PrototypeBandAddress);
bool prototype_band_instrument(ProducerPrototype*, uint64_t document, PrototypeBandAddress,
                               size_t offset, PrototypeBandInstrument*);
bool prototype_band_set_mix(ProducerPrototype*, uint64_t document, PrototypeBandAddress,
                            uint32_t pchannel, uint8_t pan, uint8_t volume);
bool prototype_band_set_channels(ProducerPrototype*, uint64_t document, PrototypeBandAddress,
                                 const uint32_t* channels, size_t count);
bool prototype_band_set_keys(ProducerPrototype*, uint64_t document, PrototypeBandAddress,
                             uint32_t pchannel, const uint32_t keys[4]);
bool prototype_band_assign_dls(ProducerPrototype*, uint64_t document, PrototypeBandAddress,
                               uint32_t pchannel, uint64_t collection, uint64_t instrument);
bool prototype_band_set_patch(ProducerPrototype*, uint64_t document, PrototypeBandAddress,
                              uint32_t pchannel, uint32_t patch);
/* The name is borrowed until the next bridge operation. */
const char* prototype_band_patch_name(ProducerPrototype*, uint32_t patch);

typedef struct {
    uint64_t track;
    uint32_t channel;
    uint32_t groups;
} PrototypeSequencePart;

typedef struct {
    uint8_t type;
    uint8_t data;
    uint16_t parameter;
} PrototypeController;

typedef struct {
    uint64_t track;
    uint64_t index;
    int64_t tick;
    int64_t length;
    int64_t reset_length;
    uint32_t channel;
    PrototypeController controller;
    int16_t start;
    int16_t end;
    int16_t reset;
    int16_t offset;
    uint8_t shape;
    uint8_t flags;
    uint16_t merge;
    bool supported;
} PrototypeCurve;

typedef struct {
    uint64_t track;
    int64_t index;
    int64_t time;
    int64_t measure;
    int64_t tick;
    double bpm;
    uint32_t groups;
    int32_t beat;
} PrototypeTempoEntry;

typedef struct {
    uint64_t track;
    int64_t index;
    int64_t time;
    int64_t measure;
    uint32_t groups;
    uint8_t beats;
    uint8_t denominator;
    uint16_t grids;
} PrototypeMeterEntry;

typedef struct {
    int64_t tick;
    int64_t measure;
    uint8_t level;
} PrototypeGridLine;

typedef enum {
    PROTOTYPE_ADD_SEQUENCE = 1,
    PROTOTYPE_ADD_TEMPO = 2,
    PROTOTYPE_ADD_METER = 4,
    PROTOTYPE_ADD_WAVE = 8,
    PROTOTYPE_ADD_PATTERN = 16,
    PROTOTYPE_ADD_CHORD = 32,
    PROTOTYPE_ADD_SIGNPOST = 64,
    PROTOTYPE_ADD_CHORDMAP = 128,
    PROTOTYPE_ADD_STYLE = 256,
    PROTOTYPE_ADD_COMMAND = 512,
    PROTOTYPE_ADD_LYRIC = 1024,
    PROTOTYPE_ADD_MARKER = 2048,
    PROTOTYPE_ADD_MUTE = 4096,
    PROTOTYPE_ADD_TRIGGER = 8192,
    PROTOTYPE_ADD_SCRIPT = 16384,
    PROTOTYPE_ADD_PARAM = 32768,
} PrototypeTrackChoices;

typedef struct {
    int64_t tick;
    uint64_t callbacks;
    uint64_t frames;
    uint64_t nonzero_frames;
    uint64_t dls_frames;
    uint64_t wave_frames;
    uint64_t midi_monitor_drops;
    uint64_t deadline_misses;
    uint64_t external_callback_drops;
    double maximum_callback_seconds;
    double sample_rate;
    float last_peak;
    uint32_t block_frames;
    bool ready;
    bool playing;
    uint64_t transport_run;
    uint64_t transport_loops;
    double transport_elapsed;
    double transport_offset;
    bool transport_ended;
    uint64_t secondary_sample_frames;
    double current_tempo;
    bool control_secondary;
    uint64_t wave_stream_misses;
} PrototypeAudioStatus;

typedef struct {
    uint64_t token;
    int64_t tick;
    bool waiting;
    bool active;
    bool stopping;
} PrototypeSecondaryStatus;

typedef enum {
    PROTOTYPE_SECONDARY_SAVED = 0,
    PROTOTYPE_SECONDARY_IMMEDIATE,
    PROTOTYPE_SECONDARY_GRID,
    PROTOTYPE_SECONDARY_BEAT,
    PROTOTYPE_SECONDARY_MEASURE,
    PROTOTYPE_SECONDARY_END,
    PROTOTYPE_SECONDARY_ALIGN_BEAT,
    PROTOTYPE_SECONDARY_ALIGN_MEASURE,
    PROTOTYPE_SECONDARY_ALIGN_END,
    PROTOTYPE_SECONDARY_QUEUE
} PrototypeSecondaryBoundary;

typedef struct {
    uint8_t boundary, valid_start, cut_off;
    bool marker, prepare, controlling;
} PrototypeSecondaryOptions;

bool prototype_secondary_motif(ProducerPrototype*, uint64_t style, uint64_t pattern, uint64_t host,
                               int64_t cursor, size_t slot, const PrototypeSecondaryOptions*, uint64_t* token);

typedef struct {
    uint64_t source;
    uint64_t destination;
    uint64_t bridge;
    uint8_t boundary;
    uint8_t invalidation;
} PrototypeTransition;

typedef struct {
    int64_t tick;
    uint32_t channel;
    uint8_t status;
    uint8_t data1;
    uint8_t data2;
} PrototypeMidiEvent;

ProducerPrototype* prototype_create(void);
void prototype_destroy(ProducerPrototype*);
const char* prototype_error(const ProducerPrototype*);
bool prototype_open(ProducerPrototype*, const char* path, const char* segment);
bool prototype_open_project(ProducerPrototype*, const char* path);
bool prototype_open_segment(ProducerPrototype*, const char* path, uint64_t* id);
bool prototype_open_asset(ProducerPrototype*, const char* path, uint64_t* id);
typedef struct { uint64_t reference; const char* path; const char* issue; } PrototypeProjectIssue;
bool prototype_project_issues(ProducerPrototype*, PrototypeProjectIssue*, size_t, size_t*);
bool prototype_project_retry(ProducerPrototype*, uint64_t reference, uint64_t* id);
bool prototype_new_project(ProducerPrototype*, const char* name);
bool prototype_close_project(ProducerPrototype*);
bool prototype_project_dirty(const ProducerPrototype*);
const char* prototype_project_name(ProducerPrototype*);
size_t prototype_document_count(const ProducerPrototype*);
bool prototype_document_info(ProducerPrototype*, size_t offset, PrototypeDocumentInfo*);
bool prototype_audio_path_guid(ProducerPrototype*, uint64_t document, uint8_t guid[16], bool* present);
bool prototype_select_default_audio_path(ProducerPrototype*, uint8_t preset, uint64_t document);
uint64_t prototype_active_document(ProducerPrototype*);
bool prototype_activate_document(ProducerPrototype*, uint64_t id, bool opening);
bool prototype_new_segment(ProducerPrototype*, const char* name, uint64_t* id);
bool prototype_save_project(ProducerPrototype*, const char* path);
bool prototype_save_document(ProducerPrototype*, uint64_t id, const char* path);
bool prototype_save_segment_copy(ProducerPrototype*, uint64_t id, const char* path,
                                 bool replace, uint64_t* copy_id);
bool prototype_discard_document(ProducerPrototype*, uint64_t id);
const char* prototype_document_subject(ProducerPrototype*, uint64_t id);
bool prototype_set_document_field(ProducerPrototype*, uint64_t id, bool subject, const char* text);
typedef struct {
    int64_t music[8]; /* Bar, beat, grid and tick for Start followed by End. */
    uint64_t clock[2]; /* Start and End in 100 ns units. */
    uint64_t save_serial;
    uint32_t repeats;
    bool clock_enabled;
} PrototypeSegmentLoop;

/* Copies values for a live Segment id. Edits use its own history and never activate it. */
bool prototype_segment_loop(ProducerPrototype*, uint64_t id, PrototypeSegmentLoop*);
bool prototype_edit_segment_loop(ProducerPrototype*, uint64_t id, uint8_t field, int64_t value);
void prototype_clear_loop_confirmation(ProducerPrototype*);
typedef struct {
    int64_t start[4]; /* Bar, beat, grid, tick. */
    double initial_tempo;
    uint32_t measures;
    uint32_t meter_group;
    uint64_t length_ms;
    int32_t extension_bars; /* -1 when the Parts have mixed nonzero values. */
    bool clock_length;
    bool extend_primary_meter;
    bool has_audio_path;
    bool new_audio_path_instance;
    bool display_pickup;
} PrototypeSegmentTiming;

bool prototype_segment_timing(ProducerPrototype*, uint64_t id, PrototypeSegmentTiming*, bool length_details);
bool prototype_edit_segment_start(ProducerPrototype*, uint64_t id, uint8_t column,
                                  int64_t value, int32_t delta);
typedef struct {
    uint32_t measures;
    int32_t extension_bars; /* -1 keeps the existing values. */
    uint64_t length_ms;
    int8_t display_pickup; /* -1 keeps the existing values. */
    bool clock_length;
} PrototypeSegmentLength;
bool prototype_preview_segment_length(ProducerPrototype*, uint64_t id, const PrototypeSegmentLength*,
                                      PrototypeSegmentLength* result, bool apply);
typedef struct {
    uint32_t mode_flags;
    int32_t mode, valid_start, cut_off; /* -1 indicates a saved value outside the choices. */
    bool align, marker, after_prepare, use_default, mode_editable, marker_editable, valid_start_editable;
} PrototypeSegmentBoundary;
bool prototype_segment_boundary(ProducerPrototype*, uint64_t id, PrototypeSegmentBoundary*);
bool prototype_edit_segment_boundary(ProducerPrototype*, uint64_t id, uint8_t field, uint8_t choice);
bool prototype_play_document(ProducerPrototype*, uint64_t id, const int64_t* cursor);
bool prototype_play_document_with_wave_audition(ProducerPrototype*, uint64_t id, const int64_t* cursor,
                                                 const PrototypeWaveAudition* audition);
bool prototype_audition_sequence_key(ProducerPrototype*, uint32_t channel, uint32_t groups,
                                     uint8_t pitch, int64_t cursor);
const char* prototype_name(const ProducerPrototype*);
bool prototype_rename(ProducerPrototype*, const char* name);
int64_t prototype_length(const ProducerPrototype*);
size_t prototype_note_count(const ProducerPrototype*);
bool prototype_note(const ProducerPrototype*, size_t offset, PrototypeNote*);
bool prototype_sequence_parts(ProducerPrototype*, PrototypeSequencePart*, size_t capacity, size_t* count);
bool prototype_timeline_track_order(ProducerPrototype*, uint64_t document, uint64_t* tracks,
                                    size_t capacity, size_t* count);
bool prototype_add_sequence_part(ProducerPrototype*, uint32_t groups, uint32_t channel,
                                 PrototypeSequencePart*);
bool prototype_sequence_controllers(ProducerPrototype*, uint64_t track, uint32_t channel,
                                    PrototypeController*, size_t capacity, size_t* count);
bool prototype_add_sequence_controller(ProducerPrototype*, uint64_t track, uint32_t channel,
                                       PrototypeController);
bool prototype_sequence_curves(ProducerPrototype*, uint64_t track, uint32_t channel,
                               PrototypeCurve*, size_t capacity, size_t* count);
bool prototype_write_sequence_curve(ProducerPrototype*, PrototypeCurve*, bool insert);
bool prototype_curve_time_fields(ProducerPrototype*, const PrototypeCurve*, uint8_t row,
                                 int64_t fields[4], bool write, int64_t* tick);
bool prototype_add_tracks(ProducerPrototype*, uint32_t choices);
bool prototype_tempo_entries(ProducerPrototype*, PrototypeTempoEntry*, size_t capacity, size_t* count);
bool prototype_insert_tempo(ProducerPrototype*, uint64_t track, int64_t time, int64_t* index);
bool prototype_edit_tempo(ProducerPrototype*, const PrototypeTempoEntry*);
bool prototype_meter_entries(ProducerPrototype*, PrototypeMeterEntry*, size_t capacity, size_t* count);
bool prototype_insert_meter(ProducerPrototype*, uint64_t track, int64_t time, int64_t* index);
bool prototype_edit_meter(ProducerPrototype*, const PrototypeMeterEntry*);
bool prototype_grid_lines(ProducerPrototype*, uint64_t document, uint64_t track,
                          int64_t begin, int64_t end, int64_t minimum_gap,
                          PrototypeGridLine*, size_t capacity, size_t* count);
typedef enum {
    PROTOTYPE_SNAP_NONE,
    PROTOTYPE_SNAP_GRID,
    PROTOTYPE_SNAP_BEAT,
    PROTOTYPE_SNAP_BAR,
    PROTOTYPE_SNAP_QUARTER,
    PROTOTYPE_SNAP_EIGHTH,
    PROTOTYPE_SNAP_SIXTEENTH,
    PROTOTYPE_SNAP_THIRTY_SECOND,
    PROTOTYPE_SNAP_EIGHTH_TRIPLET,
} PrototypeSnapMode;
bool prototype_insert_sequence_note(ProducerPrototype*, uint64_t track, uint32_t channel,
                                    int64_t tick, uint8_t pitch, uint8_t snap,
                                    int64_t* next_tick, uint64_t* index);
bool prototype_move_note(ProducerPrototype*, uint64_t track, uint64_t index, int64_t tick, uint64_t* new_index);
bool prototype_snap_sequence(ProducerPrototype*, uint64_t track, int64_t tick, uint8_t snap, int64_t* snapped);
bool prototype_change_sequence_notes(ProducerPrototype*, uint64_t track, uint32_t channel,
                                     PrototypeNote* changes, size_t count);
/* Replaces the selected indices with their new positions in the Part after reordering. */
bool prototype_quantize_sequence_notes(ProducerPrototype*, uint64_t track, uint32_t channel,
                                       uint8_t snap, uint64_t* indices, size_t count);
typedef struct {
    uint8_t target;
    bool velocity, limit, percent, starts, durations;
    int32_t start, end, minimum, maximum, divisions, strength;
} PrototypeNoteBatch;
bool prototype_apply_note_batch(ProducerPrototype*, uint64_t track, uint32_t channel,
                                const PrototypeNoteBatch*, uint64_t* indices, size_t count);
bool prototype_clipboard_can_paste(const ProducerPrototype*);
/* Text is borrowed until the next command that reads or updates the bridge's string storage. */
const char* prototype_text_clipboard_read(ProducerPrototype*);
bool prototype_text_clipboard_write(ProducerPrototype*, const char* text);
bool prototype_copy_sequence_notes(ProducerPrototype*, uint64_t track, uint32_t channel,
                                   const uint64_t* indices, size_t count, bool cut);
bool prototype_delete_sequence_notes(ProducerPrototype*, uint64_t track, uint32_t channel,
                                     const uint64_t* indices, size_t count);
bool prototype_paste_sequence(ProducerPrototype*, uint64_t track, uint32_t channel, int64_t tick, bool overwrite);
size_t prototype_pasted_note_count(const ProducerPrototype*);
uint64_t prototype_pasted_note(const ProducerPrototype*, size_t offset);
bool prototype_undo(ProducerPrototype*);
bool prototype_redo(ProducerPrototype*);
bool prototype_save(ProducerPrototype*);
bool prototype_play(ProducerPrototype*);
bool prototype_stop(ProducerPrototype*);
bool prototype_stop_transport(ProducerPrototype*, bool stop_followers);
typedef enum {
    PROTOTYPE_STOP_BEAT = 1,
    PROTOTYPE_STOP_MEASURE = 2,
    PROTOTYPE_STOP_CONFIGURED = 3
} PrototypeStopBoundary;
bool prototype_stop_at_boundary(ProducerPrototype*, uint8_t boundary, bool stop_followers);
bool prototype_start_secondary(ProducerPrototype*, uint64_t id, uint64_t host, size_t slot,
                               const PrototypeSecondaryOptions*, uint64_t* token);
bool prototype_stop_secondary(ProducerPrototype*, size_t slot, bool immediate);
bool prototype_secondary_status(ProducerPrototype*, size_t slot, PrototypeSecondaryStatus*);
bool prototype_request_transition(ProducerPrototype*, const PrototypeTransition*, uint64_t* token,
                                  bool* appended);
bool prototype_transition_status(ProducerPrototype*, uint64_t token, uint8_t* phase);
bool prototype_configure_juce_output(ProducerPrototype*, int frames, const char* device);
bool prototype_configure_juce_rate(ProducerPrototype*, double rate, int frames, const char* device);
bool prototype_configure_synthesizer(ProducerPrototype*, unsigned voices, const char* soundfont);
// MIDI names are borrowed until the next MIDI device list call.
bool prototype_midi_devices(ProducerPrototype*, bool output, const char**, size_t, size_t*);
bool prototype_use_core_midi(ProducerPrototype*);
bool prototype_configure_midi(ProducerPrototype*, const char* input, const char* output,
                              bool echo, bool allow_missing);
bool prototype_configure_midi_io(ProducerPrototype*, const char* input, const char* output,
                                 bool echo, bool thru, bool allow_missing);
bool prototype_poll_midi_connections(ProducerPrototype*, bool* disconnected, bool* reconnected);
typedef struct {
    uint64_t received, sent, ignored, input_drops, output_drops;
    double maximum_output_lateness;
    bool input_connected, output_connected;
} PrototypeMidiIoStatus;
bool prototype_midi_io_status(ProducerPrototype*, PrototypeMidiIoStatus*);
/* UI-thread MIDI overdub. The take retains its original Project document until poll completes. */
bool prototype_midi_record_ready(const ProducerPrototype*);
bool prototype_begin_midi_record(ProducerPrototype*, uint64_t document, const uint64_t* track,
                                 int64_t cursor);
/* Pending takes return document 0. A completed take returns its document and the drop flag. */
bool prototype_poll_midi_record(ProducerPrototype*, uint64_t* document, bool* dropped);
bool prototype_recorded_sequence(ProducerPrototype*, uint64_t document, PrototypeNote* notes,
                                 size_t capacity, size_t* count);
bool prototype_panic(ProducerPrototype*);
typedef struct {
    double cpu, peak_cpu, peak_cpu_seconds, peak_voices_seconds, latency_ms;
    uint64_t loaded_pcm_bytes;
    uint32_t voices, peak_voices;
} PrototypeSynthMeter;
typedef struct {
    uint32_t pchannel;
    float peak;
    bool muted, solo, blocked;
} PrototypeOutputMeter;
bool prototype_synth_meter(ProducerPrototype*, PrototypeSynthMeter*);
bool prototype_reset_synth_meter(ProducerPrototype*);
bool prototype_output_meters(ProducerPrototype*, PrototypeOutputMeter*, size_t capacity, size_t*);
bool prototype_output_mute(ProducerPrototype*, uint32_t pchannel, bool solo);
bool prototype_output_unmute_all(ProducerPrototype*);
bool prototype_output_all_notes_off(ProducerPrototype*);
bool prototype_audio_status(ProducerPrototype*, PrototypeAudioStatus*);
bool prototype_score_seconds(ProducerPrototype*, uint64_t id, int64_t tick, double* seconds);
bool prototype_score_ticks(ProducerPrototype*, uint64_t id, double seconds, int64_t* tick);
// Converts the buffer in place between integer milliseconds and score ticks.
bool prototype_convert_score_clock(ProducerPrototype*, uint64_t id, int64_t* values, size_t count, bool toTicks);
typedef struct { int64_t tick, seconds; } PrototypeClockMark;
// Writes evenly spaced elapsed-time marks using the document's tempo map.
bool prototype_clock_marks(ProducerPrototype*, uint64_t document, int64_t begin, int64_t end,
                           size_t maximum, PrototypeClockMark*, size_t capacity, size_t* count);
void prototype_enable_callback_profiling(ProducerPrototype*);
size_t prototype_callback_timing(ProducerPrototype*, uint64_t* bucket_counts, size_t capacity);
bool prototype_select_midi_input(ProducerPrototype*, const char* name);
bool prototype_select_midi_output(ProducerPrototype*, const char* name);
size_t prototype_drain_midi_input(ProducerPrototype*, PrototypeMidiEvent* events, size_t capacity);
bool prototype_arm_midi_capture(ProducerPrototype*, const char* path);
bool prototype_finish_midi_capture(ProducerPrototype*);
bool prototype_arm_wave_capture(ProducerPrototype*, const char* path);
bool prototype_arm_file_output(ProducerPrototype*, uint64_t primary, const char* path);
bool prototype_finish_wave_capture(ProducerPrototype*);
typedef enum {
    PROTOTYPE_CAPTURE_IDLE = 0,
    PROTOTYPE_CAPTURE_ARMED,
    PROTOTYPE_CAPTURE_RECORDING,
    PROTOTYPE_CAPTURE_FINALIZING,
    PROTOTYPE_CAPTURE_SAVED,
    PROTOTYPE_CAPTURE_CANCELLED
} PrototypeCapturePhase;
bool prototype_end_capture(ProducerPrototype*, bool wave, bool cancel);
bool prototype_poll_capture(ProducerPrototype*, bool wave, uint8_t* phase);
bool prototype_begin_audio_export(ProducerPrototype*, uint64_t id, const char* path,
                                  int64_t begin, int64_t end, double rate);
bool prototype_cancel_audio_export(ProducerPrototype*);
bool prototype_poll_audio_export(ProducerPrototype*, uint8_t* phase, double* fraction);
PrototypeExternalOutput* prototype_open_external_output(
    ProducerPrototype*, double sample_rate, int maximum_frames, const char* device);
PrototypeExternalOutput* prototype_create_external_output(ProducerPrototype*);
// The caller stops its previous device callback before suspending or preparing the player again.
void prototype_suspend_external_output(PrototypeExternalOutput*);
bool prototype_prepare_external_output(ProducerPrototype*, PrototypeExternalOutput*,
                                       double sample_rate, int maximum_frames, const char* device);
void prototype_close_external_output(ProducerPrototype*);
void prototype_destroy_external_output(PrototypeExternalOutput*);
void prototype_render_external_output(
    const PrototypeExternalOutput*, float* left, float* right, int frames, double playback_lead_seconds);
void prototype_render_external_output_at(
    const PrototypeExternalOutput*, float* left, float* right, int frames,
    double playback_lead_seconds, double output_host_seconds);
bool prototype_probe_plugin(ProducerPrototype*, const char* identifier, const char* state_file);
const char* prototype_plugin_result(const ProducerPrototype*);

typedef struct {
    uint32_t channel;
    bool ready, has_editor;
    const char* name;
    const char* format;
    const char* problem;
} PrototypeInstrument;

// Main thread. Project and audio stream own assignments and live voices. Row
// strings are valid until the next list call or destruction of the session.
bool prototype_plugin_instruments(ProducerPrototype*, bool installed, PrototypeInstrument*, size_t, size_t*);
bool prototype_plugin_scan(ProducerPrototype*);
bool prototype_plugin_assign(ProducerPrototype*, uint32_t channel, size_t instrument);
bool prototype_plugin_remove(ProducerPrototype*, uint32_t channel);
bool prototype_plugin_edit(ProducerPrototype*, uint32_t channel);
/* Called on the UI thread after the editor is closed by the user. */
bool prototype_plugin_edit_with_focus(ProducerPrototype*, uint32_t channel, void (*return_focus)(void*), void* context);
bool prototype_plugin_status(ProducerPrototype*, bool* pending, const char** status);
// Select blocking AUv2/VST3 creation before opening a Project in a CLI process.
bool prototype_plugin_use_cli_loading(ProducerPrototype*);
bool prototype_export_wave(ProducerPrototype*, const char* path, int64_t begin, int64_t end, double sample_rate);

#ifdef __cplusplus
}
#endif
