#pragma once

#include "SequenceRaster.h"

#include <optional>
#include <string>
#include <vector>

namespace desktop::sequence {

struct Beat {
    float x;
    bool measure;
    bool selected;
};

struct RulerMark {
    Beat beat;
    std::string label;
};

struct Ruler {
    Rect area;
    Rect music;
    Rect selection;
    bool active = false;
    bool showMeasures = true;
    std::vector<RulerMark> measures;
    std::vector<RulerMark> seconds;
};

struct PitchBand {
    Rect bounds;
    bool sharp;
};

struct Key {
    PitchBand band;
    bool pressed;
    float labelHeight;
    std::string label;
};

struct Note {
    Rect bounds;
    bool selected;
};

struct Score {
    Rect area;
    Rect grid;
    Rect selection;
    float leadInEnd;
    float extensionStart;
    bool active;
    std::vector<Rect> visibleRegions;
    std::vector<PitchBand> pitches;
    std::vector<float> snapLines;
    std::vector<Beat> beats;
    std::vector<Note> notes;
    bool compact = false;
    float bottomRule = 1;
};

struct Part {
    Rect keyboard;
    Rect keyboardClip;
    std::vector<Key> keys;
    std::optional<Score> score;
};

struct ControllerCurve {
    std::vector<Point> edge;
    float baseline = 0;
    std::uint32_t colour = 0xff0b09ff;
    bool selected = false;
    bool outlineFollowsBaseline = false;
    bool preview = false;
    Rect instant;
};

void paintControllerCurve(Painter&, const ControllerCurve&);

struct ControllerLane {
    Rect area;
    Rect clip;
    Rect grid;
    Rect selection;
    std::optional<float> zeroLine;
    bool focused = false;
    float bottomRule = 1;
    std::vector<float> snapLines;
    std::vector<Beat> beats;
    std::vector<ControllerCurve> curves;
    std::vector<Rect> movingCurves;
};

struct TimingLabel {
    Rect bounds;
    std::string text;
    std::uint32_t colour = 0xff000000;
    Font font = Font::timingBold;
    float minimumHorizontalScale = 1;
    float size = 12;
    std::optional<std::uint32_t> rangeColour = std::nullopt;
};

struct ControllerSummary {
    Rect area;
    Rect clip;
    Rect leading;
    Rect grid;
    Rect selection;
    Rect caption;
    std::string text;
    bool focused;
    float bottomRule = 1;
};

struct MarkerBlock {
    Rect bounds;
    std::uint32_t colour;
};

struct LyricCaption {
    Rect bounds;
    std::string text;
    float beatEnd;
    bool selected;
    bool stacked;
};

struct BandCaption {
    Rect cell;
    Rect label;
    std::string text;
    bool selected;
};

struct MuteCaption {
    Rect beat;
    std::uint32_t colour;
    std::optional<std::uint32_t> destination;
};

struct MuteBody {
    std::string summary;
    std::string issue;
    float channelHeight;
    std::vector<float> rules;
    std::vector<MuteCaption> captions;
    std::vector<Rect> selected;
    std::vector<Rect> drag;
};

struct TimingHatch {
    Rect bounds;
    float origin;
};

struct TriggerCaption {
    Rect beat;
    float limit;
    std::string text;
    bool selected;
    bool stacked;
    bool invalid;
    std::vector<float> beatEnds;
};

struct ScriptCaption {
    Rect beat;
    float limit;
    std::string text;
    bool selected;
    bool stacked;
    bool fit;
};

struct ParameterCurve {
    Rect background;
    std::uint32_t backgroundColour;
    std::uint32_t lineColour;
    float baseline;
    std::vector<Point> edge;
    std::vector<Rect> handles;
    std::optional<Rect> echoExtent = std::nullopt;
    bool echoSelected = false;
};

struct Disclosure {
    Rect bounds;
    bool expanded;
    bool down;
    bool focused;
    std::optional<Rect> clip = std::nullopt;
};

struct ClockLabel {
    float column;
    float right;
    std::string text;
    std::uint32_t colour;
};

struct WaveItem {
    Rect clip;
    Rect preview;
    Rect resizeHandle;
    Rect focus;
    Rect outline;
    TimingLabel label;
    std::uint32_t colour;
    std::vector<Rect> peaks;
};

struct WaveDrop {
    Rect bounds;
    float position;
};

struct TimingRow {
    Rect area;
    Rect clip;
    Rect grid;
    Rect range;
    Rect selectedCell;
    std::optional<Rect> labelClip;
    std::uint32_t selectionTop = 0xff080826;
    std::uint32_t selectionBottom = 0xff000000;
    bool focused = false;
    bool selectionOutline = false;
    bool skipHeaderBeat = true;
    float bottomRule = 1;
    std::vector<Beat> beats;
    std::vector<Beat> selectedBeats;
    std::vector<float> snapLines;
    std::vector<MarkerBlock> markers;
    std::vector<LyricCaption> lyrics;
    std::vector<BandCaption> bands;
    std::optional<MuteBody> mute;
    std::optional<TimingHatch> hatch;
    std::vector<TriggerCaption> triggers;
    bool invertTriggerCaption = false;
    std::vector<Rect> selectedScriptBeats;
    std::vector<ScriptCaption> scripts;
    std::vector<ParameterCurve> parameters;
    std::vector<Rect> parameterPreviews;
    std::optional<Rect> parameterClip;
    std::optional<Disclosure> parameterDisclosure;
    std::vector<ClockLabel> clockLabels;
    std::vector<float> waveLayerRules;
    std::vector<WaveItem> waves;
    std::optional<WaveDrop> waveDrop;
    std::vector<TimingLabel> labels;
    std::optional<TimingLabel> previous;
    std::optional<TimingLabel> inherited;
    std::vector<std::string> labelsBesideInherited;
};

struct Scene {
    Ruler ruler;
    std::vector<Part> parts;
    Rect positionLine;
    Rect insertion;
    Rect selection;
    std::vector<ControllerLane> controllers;
    std::vector<TimingRow> timing;
    std::vector<Disclosure> disclosures;
    std::vector<ControllerSummary> controllerSummaries;
};

void paintScene(Painter& painter, const Scene& scene);

struct VerticalGridLine {
    enum class Kind { measure, beat, subdivision };
    float y;
    Kind kind;
};

struct VerticalRulerMark {
    VerticalGridLine line;
    std::optional<TimingLabel> label;
};

struct VerticalBoundary {
    Point base;
    float tip;
    std::uint32_t colour;
};

struct VerticalRuler {
    Rect area;
    Rect selection;
    Rect loop;
    bool active = false;
    std::vector<VerticalRulerMark> marks;
    std::vector<TimingLabel> seconds;
    std::vector<VerticalBoundary> boundaries;
};

struct VerticalScore {
    Rect roll;
    Rect keyboard;
    Rect clip;
    Rect range;
    Rect lasso;
    bool active = false;
    std::vector<PitchBand> pitches;
    std::vector<Key> keys;
    std::vector<VerticalGridLine> lines;
    std::vector<Note> notes;
};

struct VerticalEvent {
    Rect background;
    std::uint32_t colour;
    TimingLabel label;
    TextAlignment alignment = TextAlignment::left;
};

struct VerticalCurve {
    Rect background;
    std::uint32_t backgroundColour = 0;
    std::vector<Point> points;
    std::vector<Rect> handles;
    std::uint32_t colour;
};

struct VerticalWave {
    Rect bounds;
    Rect caption;
    TimingLabel label;
    bool selected;
    std::vector<Rect> peaks;
};

struct VerticalColumn {
    Rect area;
    Rect clip;
    Rect range;
    bool active = false;
    std::vector<VerticalGridLine> lines;
    std::vector<VerticalEvent> events;
    std::vector<Rect> previews;
    std::vector<VerticalCurve> curves;
    std::vector<VerticalWave> waves;
    std::optional<float> waveDrop;
};

struct VerticalHeaderButton {
    Rect bounds;
    Rect icon;
    std::string_view svg;
    std::optional<TimingLabel> label;
    TextAlignment alignment = TextAlignment::left;
};

struct VerticalHeader {
    Rect area;
    Rect clip;
    Rect selector;
    TimingLabel label;
    bool active;
    bool selected;
    bool ruler;
    std::vector<VerticalHeaderButton> buttons;
};

void paintVerticalHeader(Painter& painter, const VerticalHeader& header);
void paintVerticalRuler(Painter& painter, const VerticalRuler& ruler, Rect position, bool playing);
void paintVerticalScore(Painter& painter, const VerticalScore& score, Rect position, bool playing);
void paintVerticalColumn(Painter& painter, const VerticalColumn& column, Rect position, bool playing);

}
