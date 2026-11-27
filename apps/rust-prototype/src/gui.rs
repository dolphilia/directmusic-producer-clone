use std::io::{BufWriter, Write};
use std::ops::Range;
use std::path::PathBuf;
use std::sync::Arc;
use std::time::{Duration, Instant};

use accesskit::{Action, Node, NodeId, Role, TreeId, TreeInfo, TreeUpdate};
use parley::editing::PlainEditor;
use parley::{FontContext, LayoutContext, StyleProperty};
use taffy::prelude::*;
use vello_gpu::kurbo::{Point, Rect};
use winit::application::ApplicationHandler;
use winit::dpi::{LogicalPosition, LogicalSize};
use winit::event::{ElementState, Ime, KeyEvent, MouseButton, MouseScrollDelta, WindowEvent};
use winit::event_loop::{ActiveEventLoop, ControlFlow, EventLoop, EventLoopProxy};
use winit::keyboard::{Key, ModifiersState, NamedKey};
use winit::window::{Window, WindowId};

use crate::bridge::{
    AudioExportPhase, AudioPathPreset, AudioStatus, BandAddress, BandInstrument, CapturePhase, Controller, Curve,
    DlsInstrument, DlsRegion, DocumentId, DocumentKind, HarmonyKind, MeterEntry, Note, NoteBatch,
    SECONDARY_SLOTS, SecondaryBoundary, SecondaryStatus, SequencePart, Session, SnapMode,
    StopBoundary, StyleSource, TempoEntry, TimedKind, Transition, TransitionPhase, WaveAddress,
    WavePartAddress,
};
use crate::classic::ScrollBar;
use crate::device::CpalOutput;
use crate::drawing::Drawing;
use crate::workspace::{
    self, ApplicationPreferences, Arrangement, KEY_HEIGHT, PropertiesPage, Workspace,
};

const BUTTONS: [&str; 7] = ["Open", "Save", "Undo", "Redo", "Play", "Stop", "Audio I/O"];
const NAME: usize = BUTTONS.len();
const TIMELINE: usize = NAME + 1;
const STATUS: usize = TIMELINE + 1;
const QUARTER: i64 = 768;
const MAX_PCHANNEL: u32 = 0xffff_fffc;
use crate::classic::INK;

mod application;
mod audio_paths;
mod band;
mod captures;
mod chord_map;
mod commands;
mod controllers;
mod dls;
mod extensions;
mod harmony;
mod help;
mod loop_properties;
mod meters;
mod midi_recording;
mod note_batch;
mod note_colour;
mod paint;
mod palette;
mod parameters;
mod performance;
mod plugins;
mod script;
mod secondary_options;
mod secondary_window;
mod segment_timing;
mod style;
mod style_player;
mod text_edit;
mod timed_tracks;
mod transitions;
mod vertical;
mod wave;
mod wave_properties;
mod wave_streaming;
mod wave_track;
use crate::bridge::{ExtensionAddress, ExtensionKind};
use application::{ApplicationCommand, ApplicationForm};
use audio_paths::{AudioPathEditor, PathCommand, PathField};
use band::{BandChannels, BandChild, BandMixDrag, DlsChoice};
use captures::{AudioRangeForm, CaptureKind, CaptureState, RANGE_FIELDS, RANGE_RATES, RangeExport};
use chord_map::{ChordMapCommand, ChordMapEditor};
use dls::{DLS_RANGE_FIELDS, DlsEditor};
use extensions::{ContainerFiles, ExtensionCommand, ExtensionEditor, ExtensionField};
use harmony::{HarmonyCommand, HarmonyForm, HarmonySpot};
use help::{HelpCommand, HelpPanel};
use meters::MeterCommand;
use note_batch::{BATCH_FIELDS, NoteBatchForm};
use note_colour::{ColourCommand, ColourForm};
use parameters::{
    AddParamForm, EchoDrag, EchoSelection, ParamChoice, ParamCommand, ParamDrag, ParamForm,
    ParamSpot, ParamTrackForm,
};
use performance::{PerformanceChoice, PerformanceCommand, PerformanceForm};
use plugins::{PluginCommand, PluginForm};
use script::{MESSAGE_LIST_ID, MESSAGE_ROWS, MessageHistory, ScriptCommand, ScriptEditor, message_row_id};
use secondary_options::AuditionForm;
use segment_timing::{LENGTH_FIELDS, SegmentLengthForm};
use style::{StyleCommand, StyleEditor};
use style_player::{PlayerChoice, PlayerCommand, PlayerField, StylePlayer};
use text_edit::{
    EditGroup, TextClick, TextCommand, TextDraft, TextFieldHit, TextMenu, TextSelectionDrag,
    text_action_at,
};
use timed_tracks::{
    TimedChoice, TimedCommand, TimedDrag, TimedField, TimedForm, TimedSelection, TimedSpot,
};
use transitions::{PendingTransition, TransitionForm};
use wave::{PcmCommand, WaveCommand, WaveEditor};
use wave_properties::{WaveProperties, WavePropertyCommand};
use wave_streaming::{StreamingOption, WaveStreamingCommand, WaveStreamingForm};
use wave_track::{WaveDrop, WaveTrackCommand};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Menu {
    File,
    Edit,
    View,
    NoteColours,
    PatternDisplays,
    StylePlayerWindow,
    Window,
    AddIns,
    Help,
    Performance(PerformanceChoice),
    Transport,
    DefaultAudioPath,
    SecondaryTarget(usize),
    SecondaryBoundary(usize),
    Properties,
    Tree(DocumentId),
    Timeline,
    Parts(DocumentId),
    Tempo(DocumentId, u64),
    Meter(DocumentId, u64),
    PartBand(DocumentId, SequencePart),
    BandPatch,
    BandPrograms(u8),
    DlsInstruments,
    DlsRates,
    DlsWaves,
    DlsRegionActions,
    WaveCollections,
    WaveLane(DocumentId, WavePartAddress, u32),
    WavePartVariations(DocumentId, WavePartAddress),
    WavePartVariationRange(DocumentId, WavePartAddress, u8),
    WaveVariations,
    WaveSources,
    EmbeddedPatterns(DocumentId),
    StyleNoteVariations,
    StyleNoteVariationRange(u8),
    Player(PlayerChoice),
    PlayerVariations(u8),
    HarmonyLane(HarmonySpot),
    HarmonySources(HarmonySpot),
    ChordRoot(bool),
    ChordPalette,
    StyleBands(bool),
    MotifBoundaries,
    TimedLane(TimedSpot),
    TimedOptions(TimedChoice),
    Parameter(ParamSpot),
    ParameterChoice(ParamChoice),
    ParameterStartMode,
    ParameterShape,
    EmbeddedExtensions(DocumentId),
    AudioPathAddBuffer,
    AudioPathBuffer(u64),
    AudioPathRoute(u64, u64),
    AudioPathEffect(u64, u64),
    ReferenceIssue(u64),
    MarkerRange(TimedSpot, bool),
    WaveCaptureSource,
    WaveStreaming(StreamingOption),
    WaveVariationRange(u8),
    PasteSequence,
    PasteTimed(TimedSpot),
    Snap,
    VerticalPlayback,
    VerticalRuler,
    Cc(Option<Controller>),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Command {
    Text(TextCommand),
    Application(ApplicationCommand),
    Help(HelpCommand),
    MeterStatus(MeterCommand),
    Performance(PerformanceCommand),
    Plugin(PluginCommand),
    RetryReference(u64),
    AudioPath(PathCommand),
    Parameter(ParamCommand),
    Extension(ExtensionCommand),
    NewExtension(ExtensionKind),
    Button(usize),
    Menu(Menu),
    Submenu(Menu),
    NewProject,
    NewSegment,
    NewDls,
    NewStyle,
    NewChordMap,
    NewScript,
    SaveProject,
    SaveAs,
    CloseProject,
    Exit,
    ShowProperties,
    FloatProperties,
    SelectTab(PropertiesPage),
    LoopField(u8),
    LoopStep(u8, bool),
    LoopInfinite,
    LoopClock,
    LoopReset,
    StartField(u8),
    StartStep(u8, bool),
    ExtendPrimaryMeter,
    UseEmbeddedAudioPath,
    OpenSegmentLength,
    LengthMode(bool),
    LengthField(u8),
    LengthStep(u8, bool),
    LengthPickup,
    BoundaryModes,
    BoundaryMode(u8),
    BoundaryMarker,
    BoundaryDefaults,
    BoundaryValidStart(u8),
    BoundaryTiming(bool),
    BoundaryCutOff(u8),
    SelectTree(DocumentId),
    ToggleTree,
    Window(DocumentId),
    Close(DocumentId),
    Minimize(DocumentId),
    Maximize(DocumentId),
    Arrange(Arrangement),
    Primary(DocumentId),
    ShowTransportOptions,
    DefaultAudioPathPreset(AudioPathPreset),
    DefaultAudioPathDocument(DocumentId),
    PlayCursor,
    RecordMidi,
    Panic,
    WaveStreaming(WaveStreamingCommand),
    ToggleVertical,
    VerticalPlayback(bool),
    CycleVerticalRuler(DocumentId),
    ToggleVerticalClock(bool),
    ResizeVerticalColumn(DocumentId, usize),
    StopBoundary(StopBoundary),
    FollowTransport,
    ShowSecondaries,
    FloatSecondaries,
    DockSecondaries,
    SecondaryCount,
    ScrollSecondaries(isize),
    SecondaryTarget(usize, Option<DocumentId>),
    SecondaryMotif(usize, DocumentId, u64),
    SecondaryBoundary(usize, SecondaryBoundary),
    PlaySecondary(usize),
    StopSecondary(usize),
    SecondaryAudition(usize),
    AuditionModes,
    AuditionMode(SecondaryBoundary),
    AuditionMarker,
    AuditionControlling,
    AuditionEntry(u8),
    AuditionCutOff(u8),
    AuditionPrepare(bool),
    ShowTransition,
    TransitionOptions(TransitionField),
    ChooseTransition(TransitionField, usize),
    ShowCaptures,
    ChooseCapture(CaptureKind),
    ToggleCapture(CaptureKind),
    CancelCapture(CaptureKind),
    OpenAudioRange,
    AudioRangeField(usize),
    AudioRangeRates,
    ChooseAudioRate(u32),
    CancelAudioExport,
    AddSequencePart,
    AddTracks,
    TrackChoice(usize),
    OpenTempo(DocumentId, u64, i64),
    TempoField(usize),
    OpenMeter(DocumentId, u64, i64),
    MeterField(usize),
    MeterOptions(MeterOptions),
    MeterOption(u8),
    MeterStep(bool),
    SelectPart(DocumentId, SequencePart),
    TogglePart(DocumentId, SequencePart),
    InsertNote,
    CopyNotes(bool),
    PasteNotes(bool),
    DeleteNotes,
    QuantizeToSnap,
    OpenNoteBatch(bool),
    OpenBand(DocumentId, BandAddress, Option<u32>),
    BandEvent(DocumentId, BandAddress),
    LocateBand(DocumentId, BandAddress),
    CloseBand,
    BandRow(u32),
    BandMix(u32),
    BandKeys(bool),
    BandPatchChoice(u32),
    ChooseDls,
    DlsCollections,
    DlsCollection(DocumentId),
    DlsInstrument(u64),
    OpenDls(DocumentId),
    CloseDls,
    DlsDesignerInstrument(u64),
    DlsRegion(u64),
    DlsRangeField(usize),
    DlsRate(u32),
    DlsKey(u8),
    DlsPreview,
    DlsStop,
    DlsImportWave(DocumentId),
    DlsAddInstrument(DocumentId, bool),
    DlsWave(u64),
    DlsEditRegions(u8),
    Wave(WaveCommand),
    WaveTrack(WaveTrackCommand),
    WaveProperty(WavePropertyCommand),
    Style(StyleCommand),
    NoteColour(ColourCommand),
    Player(PlayerCommand),
    Harmony(HarmonyCommand),
    ChordMap(ChordMapCommand),
    Timed(TimedCommand),
    Script(ScriptCommand),
    SelectWaveCaptureSource(bool),
    EditBandChannels,
    BandChannelInput,
    BandChannelAdd,
    BandChannelRemove,
    BandChannelSelect(u32),
    NoteBatchTarget(u8),
    NoteBatchChange(bool),
    NoteBatchLimit(bool),
    NoteBatchPercent(bool),
    NoteBatchField(usize),
    NoteBatchStep(usize, bool),
    NoteBatchDivisions,
    NoteBatchDivision(i32),
    SelectAllNotes,
    SelectSnap(SnapMode),
    ToggleCc(DocumentId),
    AddController,
    ControllerPopup,
    ChooseController(usize),
    ScrollControllers(i16),
    ArmCurve(Controller),
    CurveTab(bool),
    CurveField(u8),
    CurveStep(u8, bool),
    CurveOptions(bool),
    CurveShape(u8),
    CurveValueSource(bool),
    FlipCurve(bool),
    CurveReset,
    Zoom(Zoom),
    ZoomKeyboard(DocumentId, Zoom),
    Answer(Answer),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Zoom {
    In,
    Out,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Answer {
    Save,
    Discard,
    Cancel,
    Ok,
}

enum Pending {
    Close(DocumentId),
    CloseEditor(DocumentId),
    Replace(PathBuf),
    CloseProject,
    Exit,
    NewProject,
}

enum Dialog {
    ApplicationSettings(ApplicationForm),
    Help(HelpPanel),
    Performance(PerformanceForm),
    Plugins(PluginForm),
    Parameter(ParamForm),
    ParameterTrack(ParamTrackForm),
    AddParameter(AddParamForm),
    ContainerFiles(ContainerFiles),
    Confirm(Pending, String),
    DeletePatternDisplay {
        source: StyleSource,
        reference: u64,
        index: u64,
        multiple: bool,
    },
    Error(String),
    Input(InputKind),
    Tracks {
        chosen: u32,
        anchor: usize,
    },
    Tempo(TempoForm),
    Meter(MeterForm),
    Controller(ControllerForm),
    Transition(TransitionForm),
    AudioRange(AudioRangeForm),
    SegmentLength(SegmentLengthForm),
    Audition(AuditionForm),
    NoteBatch(NoteBatchForm),
    NoteColour(ColourForm),
    WaveStreaming(WaveStreamingForm),
    BandChannels(BandChannels),
    ChooseDls(DlsChoice),
    WaveProperties(WaveProperties),
    StylePlayer(StylePlayer),
    Harmony(HarmonyForm),
    Timed(TimedForm),
    ScriptSource(script::ScriptSourceDraft),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(usize)]
enum TransitionField {
    Destination,
    Start,
    Bridge,
    Invalidation,
}

const TEMPO_FIELDS: [&str; 4] = ["Tempo", "Measure", "Beat", "Tick"];

struct TempoForm {
    entry: TempoEntry,
    values: [String; 4],
    field: usize,
    error: Option<String>,
}

const METER_FIELDS: [&str; 4] = ["Beats Per Measure", "Beat", "Divide Beat into", "Measure"];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum MeterOptions {
    Beat,
    Grid,
}

struct MeterForm {
    entry: MeterEntry,
    values: [String; 4],
    field: usize,
    options: Option<MeterOptions>,
    error: Option<String>,
}

const CC_CHOICE_ROWS: usize = 17;

struct ControllerForm {
    choice: usize,
    offset: usize,
    popup: bool,
    error: Option<String>,
}

const TRACK_CHOICES: [(&str, u32); 17] = [
    ("Band Track", 0),
    ("Chord Track", 32),
    ("Chordmap Track", 128),
    ("Groove Track", 512),
    ("Lyric Track", 1024),
    ("Marker Track", 2048),
    ("Mute Track", 4096),
    ("Parameter Control Track", 32768),
    ("Pattern Track", 16),
    ("Script Track", 16384),
    ("Segment Trigger Track", 8192),
    ("Sequence Track", 1),
    ("Signpost Track", 64),
    ("Style Track", 256),
    ("Tempo Track", 2),
    ("TimeSig Track", 4),
    ("Wave Track", 8),
];
const FIRST_AVAILABLE_TRACK: usize = 11;

#[derive(Clone, Copy)]
enum InputKind {
    OutputChannel(u32),
    SecondaryCount,
    AudioPathField(PathField),
    Extension(ExtensionKind),
    ExtensionField(ExtensionField),
    Project,
    Segment,
    Dls,
    WaveScale,
    Style,
    StylePattern(StyleSource, bool),
    StyleChoices(StyleSource, u64, u64, u8),
    StyleGroove(StyleSource, u64),
    StyleBand(DocumentId),
    MotifSpan(DocumentId, u64),
    HarmonySeed(HarmonySpot, bool),
    ChordMap,
    ChordMapEdge(DocumentId, u16, u64, u32),
    ChordMapSignpost(DocumentId, u16),
    Script,
    WavePart(DocumentId, u64),
    SequencePart(u32),
}

impl InputKind {
    fn title(self) -> &'static str {
        match self {
            Self::OutputChannel(_) => "Rename PChannel",
            Self::SecondaryCount => "Secondary Segment Toolbar",
            Self::AudioPathField(_) => "AudioPath Properties",
            Self::Extension(ExtensionKind::Container) => "New Container",
            Self::Extension(ExtensionKind::ToolGraph) => "New ToolGraph",
            Self::Extension(ExtensionKind::AudioPath) => "New AudioPath",
            Self::ExtensionField(field) => field.label(),
            Self::Project => "New Project",
            Self::Segment => "New Segment",
            Self::Dls => "New DLS Collection",
            Self::WaveScale => "Scale PCM",
            Self::Style => "New Style",
            Self::StylePattern(_, true) => "New Motif",
            Self::StylePattern(_, false) => "New Pattern",
            Self::StyleChoices(..) => "Variation Choices",
            Self::StyleGroove(..) => "Pattern Groove Range",
            Self::StyleBand(_) => "New Style Band",
            Self::MotifSpan(..) => "Motif Start and Loop",
            Self::HarmonySeed(_, true) => "Style Track Seed",
            Self::HarmonySeed(_, false) => "Compose Chords",
            Self::ChordMap => "New ChordMap",
            Self::ChordMapEdge(..) => "ChordMap Connection",
            Self::ChordMapSignpost(..) => "ChordMap Signpost",
            Self::Script => "New Script",
            Self::WavePart(..) => "Add Wave Part(s)",
            Self::SequencePart(_) => "Add New Part",
        }
    }

    fn field(self) -> &'static str {
        match self {
            Self::OutputChannel(_) => "PChannel Name",
            Self::SecondaryCount => "Number of Secondary slots (1–99)",
            Self::AudioPathField(field) => field.label(),
            Self::Extension(_) => "Name",
            Self::ExtensionField(field) => field.label(),
            Self::SequencePart(_) | Self::WavePart(..) => "PChannel",
            Self::WaveScale => "Percent (0–400)",
            Self::StyleChoices(..) => "Choices (hexadecimal)",
            Self::StyleGroove(..) => "Low and High (0–100)",
            Self::StyleBand(_) => "Band Name",
            Self::MotifSpan(..) => "Start, Loop Start, End, Repeats",
            Self::HarmonySeed(..) => "Seed",
            Self::ChordMapEdge(..) => "To, Weight, Min, Max",
            Self::ChordMapSignpost(..) => "Group and cadence node",
            Self::Project
            | Self::Segment
            | Self::Dls
            | Self::Style
            | Self::ChordMap
            | Self::Script
            | Self::StylePattern(..) => "Name",
        }
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Widget {
    Button,
    Row,
    MessageRow(bool),
    Menu,
    Caption,
    Field,
    Slider(u16),
    Swatch(u32),
    Check,
    CheckMixed,
    Radio,
}

struct Control {
    command: Command,
    bounds: Rect,
    label: String,
    enabled: bool,
    selected: bool,
    widget: Widget,
}

impl Control {
    fn new(command: Command, bounds: Rect, label: impl Into<String>) -> Self {
        Self {
            command,
            bounds,
            label: label.into(),
            enabled: true,
            selected: false,
            widget: Widget::Button,
        }
    }

    fn row(mut self, selected: bool) -> Self {
        self.widget = Widget::Row;
        self.selected = selected;
        self
    }

    fn enabled(mut self, enabled: bool) -> Self {
        self.enabled = enabled;
        self
    }
}

pub fn run(
    project: Option<PathBuf>,
    segment: String,
    force_cpu: bool,
    use_cpal: bool,
    width: f64,
    plugin: Option<(String, Option<PathBuf>)>,
) -> Result<(), String> {
    let events = EventLoop::<accesskit_winit::Event>::with_user_event()
        .build()
        .map_err(|error| error.to_string())?;
    let mut app = Prototype {
        views: None,
        events: events.create_proxy(),
        initial_project: project,
        segment,
        force_cpu,
        use_cpal,
        width,
        plugin,
        failure: None,
    };
    events
        .run_app(&mut app)
        .map_err(|error| error.to_string())?;
    app.failure.map_or(Ok(()), Err)
}

struct Prototype {
    views: Option<Views>,
    events: EventLoopProxy<accesskit_winit::Event>,
    initial_project: Option<PathBuf>,
    segment: String,
    force_cpu: bool,
    use_cpal: bool,
    width: f64,
    plugin: Option<(String, Option<PathBuf>)>,
    failure: Option<String>,
}

impl ApplicationHandler<accesskit_winit::Event> for Prototype {
    fn resumed(&mut self, event_loop: &ActiveEventLoop) {
        if self.views.is_some() {
            return;
        }
        let saved_size = (self.initial_project.is_none() && self.plugin.is_none())
            .then(|| {
                workspace::Settings::read()
                    .ok()
                    .flatten()
                    .and_then(|saved| saved.window_size)
            })
            .flatten();
        let (width, height) = saved_size.unwrap_or((self.width, 520.0));
        let window = event_loop.create_window(
            Window::default_attributes()
                .with_title("DirectMusic Producer — Rust Prototype")
                .with_inner_size(LogicalSize::new(width, height))
                .with_min_inner_size(LogicalSize::new(500.0, 340.0))
                .with_visible(false),
        );
        let result = window
            .map_err(|error| error.to_string())
            .and_then(|window| {
                let access = accesskit_winit::Adapter::with_event_loop_proxy(
                    event_loop,
                    &window,
                    self.events.clone(),
                );
                let window = Arc::new(window);
                #[cfg(target_os = "macos")]
                crate::bridge::route_quit_to_window(&window);
                window.set_visible(true);
                let (drawing, fallback) = Drawing::new(window.clone(), self.force_cpu)?;
                let mut views = Views::new(window, access, drawing)?;
                views.use_cpal = self.use_cpal;
                if let Some(path) = self.initial_project.take() {
                    views.open(path, &self.segment);
                } else if self.plugin.is_none() {
                    if views.application.reopen {
                        let result = views.restore_workspace();
                        if let Err(error) = result {
                            views.report(Err(error), "");
                        }
                    } else {
                        views.workspace_suspended = true;
                    }
                }
                if let Some((identifier, state)) = self.plugin.take() {
                    views.session.probe_plugin(&identifier, state.as_deref())?;
                    views.plugin_pending = true;
                    views.status = "Loading plugin".into();
                }
                if let Some(error) = fallback {
                    views.status = format!("CPU fallback · {error}");
                }
                views.window.set_visible(true);
                views.window.request_redraw();
                Ok(views)
            });
        match result {
            Ok(views) => self.views = Some(views),
            Err(error) => {
                self.failure = Some(error);
                event_loop.exit();
            }
        }
    }

    fn window_event(&mut self, event_loop: &ActiveEventLoop, id: WindowId, event: WindowEvent) {
        let Some(views) = self.views.as_mut() else {
            return;
        };
        if views.quit {
            return;
        }
        if views.view_palette_event(id, &event) || views.secondary_window_event(id, &event) {
            if views.quit {
                event_loop.exit();
            }
            return;
        }
        if views.window.id() != id {
            return;
        }
        views.access.process_event(&views.window, &event);
        match event {
            WindowEvent::CloseRequested => views.request(Pending::Exit),
            WindowEvent::RedrawRequested => {
                if let Err(error) = views.paint() {
                    self.failure = Some(error);
                    event_loop.exit();
                    return;
                }
                views.update_accessibility();
                return;
            }
            WindowEvent::Resized(_)
            | WindowEvent::ScaleFactorChanged { .. }
            | WindowEvent::Occluded(false) => {}
            WindowEvent::CursorMoved { position, .. } => {
                let position = position.to_logical::<f64>(views.window.scale_factor());
                views.pointer = Point::new(position.x, position.y);
                if views.text_menu_in(id) {
                    views.hover_text_action(id, text_action_at(&views.controls, views.pointer));
                } else if !views.drag_text_field(id, views.pointer) {
                    views.drag_preview();
                }
                if views.menu.is_some()
                    && views.submenu.is_none()
                    && let Some(control) = views.controls.iter().find(|control| {
                        control.enabled
                            && control.bounds.contains(views.pointer)
                            && matches!(control.command, Command::Submenu(_))
                    })
                {
                    views.command(control.command);
                }
            }
            WindowEvent::ModifiersChanged(modifiers) => views.modifiers = modifiers.state(),
            WindowEvent::MouseInput {
                state,
                button: MouseButton::Left,
                ..
            } => {
                match state {
                    ElementState::Pressed if views.text_menu_in(id) => {
                        let hit = text_action_at(&views.controls, views.pointer);
                        views.text_menu_press(id, hit);
                        views.pressed = hit.map(Command::Text);
                    }
                    ElementState::Pressed
                        if cfg!(target_os = "macos")
                            && views.modifiers.control_key()
                            && views.main_text_context() => {}
                    ElementState::Pressed => views.press(),
                    ElementState::Released if views.text_menu_in(id) => {
                        let hit = text_action_at(&views.controls, views.pointer);
                        if let Some(Command::Text(action)) = views.pressed.take()
                            && Some(action) == hit
                        {
                            views.perform_text_action(action);
                        }
                    }
                    ElementState::Released if views.end_text_drag(id) => {}
                    ElementState::Released => views.release(),
                }
            }
            WindowEvent::MouseInput {
                state: ElementState::Pressed,
                button: MouseButton::Right,
                ..
            } => {
                if !views.close_text_menu(id) && !views.main_text_context() {
                    views.context_menu();
                }
            }
            WindowEvent::MouseWheel { delta, .. } => views.wheel(delta),
            WindowEvent::KeyboardInput { event, .. } if event.state == ElementState::Pressed => {
                if !views.text_menu_key(id, views.drawn_text_field, event.logical_key.as_ref()) {
                    views.key(event);
                }
            }
            WindowEvent::Ime(event) => views.ime(event),
            WindowEvent::Focused(false) => {
                views.close_text_menu(id);
                views.end_text_drag(id);
                views.release_script_scrollbar();
                views.last_text_click = None;
                views.cancel_composition();
                views.messages.drag = None;
                if !views.field_window_floating() {
                    views.property_focus_lost();
                }
                views.drag = None;
                views.timed_drag = None;
                views.vertical_column_drag = None;
                views.vertical_curve_drag = None;
                views.vertical_echo_drag = None;
                views.scroll_drag = None;
                views.secondary_scroll_drag = None;
                views.pitch_drag = None;
                views.pitch_button = None;
                views.pressed_key = None;
                views.marquee = None;
                views.pressed = None;
                views.window.set_ime_allowed(false);
            }
            WindowEvent::Focused(true) => {
                if views.field_window_floating() && views.focus == NAME {
                    views.focus(TIMELINE);
                }
                views.window.set_ime_allowed(
                    views.focus == NAME
                        && views.field_available()
                        && views.field_ime_allowed()
                        && !views.field_window_floating(),
                );
            }
            WindowEvent::DroppedFile(path) => views.open_file(path),
            _ => return,
        }
        if views.quit {
            event_loop.exit();
        }
        views.window.request_redraw();
        if let Some(panel) = &views.palette {
            panel.window.request_redraw();
        }
        if let Some(panel) = &views.secondary_window {
            panel.window.request_redraw();
        }
    }

    fn user_event(&mut self, events: &ActiveEventLoop, event: accesskit_winit::Event) {
        let Some(views) = self.views.as_mut() else {
            return;
        };
        if views.view_palette_access(&event) || views.secondary_window_access(&event) {
            return;
        }
        if views.window.id() != event.window_id {
            return;
        }
        match event.window_event {
            accesskit_winit::WindowEvent::InitialTreeRequested => views.update_accessibility(),
            accesskit_winit::WindowEvent::ActionRequested(request) => {
                let index = request.target_node.0.saturating_sub(1) as usize;
                if matches!(request.target_node, script::SCRIPT_SOURCE_SCROLL_ID | script::SCRIPT_SOURCE_HORIZONTAL_ID) {
                    if views.text_menu.is_none() {
                        let axis = if request.target_node == script::SCRIPT_SOURCE_SCROLL_ID {
                            script::SourceAxis::Vertical
                        } else {
                            script::SourceAxis::Horizontal
                        };
                        views.script_scroll_action(axis, &request);
                    }
                } else if request.target_node == MESSAGE_LIST_ID {
                    if views.script_messages_visible && views.dialog.is_none() && views.menu.is_none() {
                        match request.action {
                            Action::ScrollUp => views.scroll_messages(-(MESSAGE_ROWS as isize)),
                            Action::ScrollDown => views.scroll_messages(MESSAGE_ROWS as isize),
                            _ => {}
                        }
                    }
                } else if index < BUTTONS.len() && request.action == Action::Click {
                    views.focus(index);
                    views.button(index);
                } else if index <= TIMELINE {
                    views.focus(index);
                } else if let Some(control) = if request.target_node.0 >= message_row_id(0).0 {
                    views.controls.iter().find(|control| {
                        matches!(control.command, Command::Script(ScriptCommand::MessageRow(sequence))
                            if message_row_id(sequence) == request.target_node)
                    })
                } else {
                    index.checked_sub(STATUS + 1).and_then(|i| views.controls.get(i))
                } {
                    if control.enabled {
                        let command = control.command;
                        if let Command::Text(action) = command {
                            if request.action == Action::Click {
                                views.perform_text_action(action);
                            } else if request.action == Action::Focus {
                                views.focus_text_action(action);
                            }
                        } else if command.is_text_field() {
                            if matches!(request.action, Action::Focus | Action::Click) {
                                views.focus_text_control(command, control.bounds, views.drawn_text_field);
                            }
                        } else if let Command::WaveProperty(WavePropertyCommand::Slider(field)) =
                            command
                        {
                            views.focus_chrome(command);
                            if matches!(request.action, Action::Increment | Action::Decrement) {
                                views
                                    .adjust_wave_slider(field, request.action == Action::Increment);
                            }
                        } else if request.action == Action::Click {
                            views.focus_chrome(command);
                            views.command(command);
                        } else {
                            views.focus_chrome(command);
                        }
                    }
                }
                if views.quit {
                    events.exit();
                }
                views.window.request_redraw();
            }
            _ => {}
        }
    }

    fn about_to_wait(&mut self, events: &ActiveEventLoop) {
        if let Some(views) = self.views.as_mut() {
            if views.quit {
                return;
            }
            views.update_audio_export();
            views.update_captures();
            views.update_midi_connections();
            views.update_midi_recording();
            views.update_plugins();
            if views.quit {
                events.exit();
                return;
            }
            views.update_palette(events, &self.events, self.force_cpu);
            views.update_secondary_window(events, &self.events, self.force_cpu);
            views.check_audio_output();
            if let Some(mut exercise) = views.profile_exercise.take() {
                if exercise.advance(views) {
                    events.exit();
                } else {
                    events.set_control_flow(ControlFlow::WaitUntil(exercise.next));
                    views.profile_exercise = Some(exercise);
                }
                return;
            }
        }
        if let Some(views) = self.views.as_mut().filter(|views| views.plugin_pending) {
            if let Some(result) = views.session.plugin_result() {
                views.plugin_pending = false;
                println!("{result}");
                use std::io::Write;
                let _ = std::io::stdout().flush();
                views.status = result;
                views.window.request_redraw();
            } else {
                events.set_control_flow(ControlFlow::WaitUntil(
                    Instant::now() + Duration::from_millis(50),
                ));
                return;
            }
        }
        let preview_active = self
            .views
            .as_mut()
            .is_some_and(Views::update_style_player_preview);
        if let Some(views) = self.views.as_mut().filter(|views| {
            views.playing || views.has_secondaries() || !views.transitions.is_empty()
        }) {
            if Instant::now() >= views.next_playhead_frame {
                views.window.request_redraw();
                if let Some(panel) = &views.secondary_window {
                    panel.window.request_redraw();
                }
                views.next_playhead_frame = Instant::now() + Duration::from_millis(33);
            }
            events.set_control_flow(ControlFlow::WaitUntil(views.next_playhead_frame));
        } else if preview_active {
            events.set_control_flow(ControlFlow::WaitUntil(
                Instant::now() + Duration::from_millis(50),
            ));
        } else if self.views.as_ref().is_some_and(|views| {
            views.cpal.is_some()
                || views.midi_recording.is_some()
                || views.has_captures()
                || views.audio_export.is_some()
                || views.plugins_pending
        }) {
            events.set_control_flow(ControlFlow::WaitUntil(
                Instant::now() + Duration::from_millis(100),
            ));
        } else if let Some(views) = self
            .views
            .as_ref()
            .filter(|views| views.watch_midi_connections())
        {
            events.set_control_flow(ControlFlow::WaitUntil(views.next_midi_poll));
        } else {
            events.set_control_flow(ControlFlow::Wait);
        }
    }

    fn exiting(&mut self, _: &ActiveEventLoop) {
        if let Some(views) = self.views.as_mut() {
            views.cancel_composition();
            views.window.set_ime_allowed(false);
            #[cfg(target_os = "macos")]
            crate::bridge::deactivate_ime(&views.window);
            views.close_palette();
            views.secondary_window = None;
            if let Err(error) = views.write_frame_profile() {
                self.failure.get_or_insert(error);
            }
        }
    }
}

struct Views {
    window: Arc<Window>,
    access: accesskit_winit::Adapter,
    drawing: Drawing,
    cpal: Option<CpalOutput>,
    use_cpal: bool,
    output_device: Option<String>,
    midi_output: Option<String>,
    requested_output_frames: Option<u32>,
    requested_output_rate: u32,
    juce_configured: bool,
    session: Session,
    workspace: Workspace,
    application: ApplicationPreferences,
    japanese: bool,
    workspace_suspended: bool,
    band_child: Option<BandChild>,
    dls_editor: Option<DlsEditor>,
    wave_editor: Option<WaveEditor>,
    style_editor: Option<StyleEditor>,
    custom_note_colours: [u32; 16],
    chord_map: Option<ChordMapEditor>,
    script_editor: Option<ScriptEditor>,
    extension_editor: Option<ExtensionEditor>,
    script_messages_visible: bool,
    messages: MessageHistory,
    last_script_launch: u64,
    file_output_capture: bool,
    wave_drop: Option<WaveDrop>,
    wave_variation: u8,
    last_wave_click: Option<(DocumentId, WaveAddress, Instant)>,
    last_harmony_click: Option<(HarmonySpot, Instant)>,
    last_parameter_click: Option<(ParamSpot, Point, Instant)>,
    last_timed_click: Option<(TimedSpot, Instant)>,
    timed_selection: Option<TimedSelection>,
    timed_drag: Option<TimedDrag>,
    timed_fronts: std::collections::BTreeMap<(DocumentId, u64, i64), u64>,
    parameter_armed: Option<(DocumentId, crate::bridge::ParamAddress)>,
    parameter_drag: Option<ParamDrag>,
    echo_drag: Option<EchoDrag>,
    echo_selection: Option<EchoSelection>,
    band_drag: Option<BandMixDrag>,
    last_band_click: Option<(DocumentId, BandAddress, Instant)>,
    palette: Option<palette::PropertiesPanel>,
    secondary_window: Option<secondary_window::SecondaryWindow>,
    secondary_surface: Option<Rect>,
    controls: Vec<Control>,
    drawn_text_field: Option<Rect>,
    text_selection_drag: Option<TextSelectionDrag>,
    last_text_click: Option<TextClick>,
    text_menu: Option<TextMenu>,
    menu: Option<(Menu, Point)>,
    submenu: Option<(Menu, Rect)>,
    dialog: Option<Dialog>,
    chrome_focus: Option<Command>,
    pressed: Option<Command>,
    scroll_drag: Option<(f64, f64)>,
    pitch_drag: Option<(f64, f64)>,
    vertical_scroll_drag: Option<(bool, f64, f64)>,
    vertical_column_drag: Option<vertical::ColumnResize>,
    vertical_curve_drag: Option<vertical::VerticalCurveDrag>,
    vertical_echo_drag: Option<vertical::VerticalEchoDrag>,
    pitch_button: Option<bool>,
    pressed_key: Option<u8>,
    marquee: Option<Point>,
    armed_curve: Option<Controller>,
    curve_drag: Option<CurveDrag>,
    selected_curve: Option<u64>,
    curve_reset_tab: bool,
    curve_field: Option<u8>,
    curve_options: Option<bool>,
    loop_field: Option<u8>,
    start_field: Option<u8>,
    finite_loop_repeats: std::collections::BTreeMap<DocumentId, (u64, u32)>,
    boundary_popup: bool,
    last_tree_click: Option<(DocumentId, Instant)>,
    last_empty_click: Option<(DocumentId, Point, Instant)>,
    last_tempo_click: Option<(DocumentId, u64, Point, Instant)>,
    quit: bool,
    cursor: i64,
    cursor_pitch: u8,
    notes: Vec<Note>,
    has_document: bool,
    status: String,
    sections: Sections,
    focus: usize,
    pointer: Point,
    modifiers: ModifiersState,
    start_tick: f64,
    pixels_per_beat: f64,
    drag: Option<Drag>,
    playing: bool,
    midi_recording: Option<DocumentId>,
    after_midi_take: Option<Pending>,
    next_midi_poll: Instant,
    pending_start: Option<Instant>,
    pending_stop: Option<StopBoundary>,
    transport_status: AudioStatus,
    secondaries: [SecondaryStatus; SECONDARY_SLOTS],
    secondary_rows_playing: [Option<usize>; SECONDARY_SLOTS],
    secondary_scroll: usize,
    secondary_scroll_drag: Option<(f64, usize)>,
    transitions: Vec<PendingTransition>,
    captures: [CaptureState; 2],
    audio_export: Option<RangeExport>,
    after_output: Option<Pending>,
    playhead: i64,
    next_playhead_frame: Instant,
    editor: TextDraft,
    composition: Option<Composition>,
    ime_area: Option<Rect>,
    trace_ime: bool,
    plugin_pending: bool,
    plugins_pending: bool,
    plugins_status: Option<String>,
    first_output_meter: usize,
    visible_output_meters: usize,
    frame_profile: Option<FrameProfile>,
    profile_exercise: Option<ProfileExercise>,
    fonts: FontContext,
    layouts: LayoutContext<()>,
}

struct FrameProfile {
    destination: PathBuf,
    origin: Instant,
    latest_frame: Option<Instant>,
    frames: Vec<FrameSample>,
}

struct FrameSample {
    elapsed_us: u128,
    interval_us: u128,
    draw_us: u128,
    playing: bool,
    playhead: i64,
    secondary_waiting: u8,
    secondary_active: u8,
    secondary_stopping: u8,
    current_tempo: f64,
    control_secondary: bool,
    sounding_document: DocumentId,
    start_tick: f64,
    pixels_per_beat: f64,
    preview: crate::bridge::StylePlayerPreview,
}

struct ProfileExercise {
    next: Instant,
    step: usize,
}

impl ProfileExercise {
    fn advance(&mut self, views: &mut Views) -> bool {
        let now = Instant::now();
        if now < self.next {
            return false;
        }
        match self.step {
            0 | 60 => views.button(4),
            25 | 168 => views.button(5),
            110..=156 if self.step.is_multiple_of(2) => {
                let movement = (self.step - 110) / 2;
                views.pointer = views.sections.timeline.center();
                let previous = views.modifiers;
                views.modifiers = if movement >= 12 {
                    ModifiersState::CONTROL
                } else {
                    ModifiersState::empty()
                };
                let delta = if (movement / 6).is_multiple_of(2) {
                    -1.0
                } else {
                    1.0
                };
                views.wheel(MouseScrollDelta::LineDelta(0.0, delta));
                views.modifiers = previous;
            }
            175 => return true,
            _ => {}
        }
        self.step += 1;
        self.next = now + Duration::from_millis(33);
        views.window.request_redraw();
        false
    }
}

struct Composition {
    original: String,
    selection: Range<usize>,
}

fn restore_composition(
    editor: &mut PlainEditor<()>,
    composition: &mut Option<Composition>,
    fonts: &mut FontContext,
    layouts: &mut LayoutContext<()>,
) {
    if let Some(Composition {
        original,
        selection,
    }) = composition.take()
    {
        editor.driver(fonts, layouts).clear_compose();
        editor.set_text(&original);
        editor
            .driver(fonts, layouts)
            .select_byte_range(selection.start, selection.end);
    }
}

fn update_composition(
    editor: &mut PlainEditor<()>,
    composition: &mut Option<Composition>,
    fonts: &mut FontContext,
    layouts: &mut LayoutContext<()>,
    event: Ime,
) {
    match event {
        Ime::Preedit(text, cursor) if !text.is_empty() => {
            composition.get_or_insert_with(|| Composition {
                original: editor.text().to_string(),
                selection: editor.raw_selection().text_range(),
            });
            editor.driver(fonts, layouts).set_compose(&text, cursor);
        }
        Ime::Commit(text) => {
            restore_composition(editor, composition, fonts, layouts);
            editor
                .driver(fonts, layouts)
                .insert_or_replace_selection(&text);
        }
        Ime::Preedit(_, _) | Ime::Disabled => {
            restore_composition(editor, composition, fonts, layouts);
        }
        Ime::Enabled => {}
    }
}

struct Drag {
    reference: Note,
    part: SequencePart,
    origin: Point,
    kind: NoteDragKind,
    snap: SnapMode,
    originals: Vec<Note>,
    preview: Vec<Note>,
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum NoteDragKind {
    Move,
    Start,
    End,
}

struct CurveDrag {
    preview: Curve,
    start: Point,
    lane: Rect,
}

struct Sections {
    buttons: [Rect; BUTTONS.len()],
    tree: Rect,
    workspace: Rect,
    properties: Rect,
    transport: Rect,
    dialog: Rect,
    dialog_field: Rect,
    tempo_dialog: Rect,
    tempo_fields: [Rect; 4],
    controller_parameter: Rect,
    horizontal_scroll: Rect,
    name: Rect,
    timeline: Rect,
}

impl Sections {
    fn new(size: LogicalSize<f64>, additional_toolbars: usize) -> Self {
        let width = size.width;
        let height = size.height;
        let mut tree = TaffyTree::<()>::new();
        let header = tree
            .new_leaf(Style {
                size: Size {
                    width: percent(1.0),
                    height: length(80.0 + 28.0 * additional_toolbars as f32),
                },
                flex_shrink: 0.0,
                ..Default::default()
            })
            .unwrap();
        let timeline = tree
            .new_leaf(Style {
                flex_grow: 1.0,
                ..Default::default()
            })
            .unwrap();
        let footer = tree
            .new_leaf(Style {
                size: Size {
                    width: percent(1.0),
                    height: length(23.0),
                },
                flex_shrink: 0.0,
                ..Default::default()
            })
            .unwrap();
        let root = tree
            .new_with_children(
                Style {
                    display: Display::Flex,
                    flex_direction: FlexDirection::Column,
                    size: Size {
                        width: length(width as f32),
                        height: length(height as f32),
                    },
                    ..Default::default()
                },
                &[header, timeline, footer],
            )
            .unwrap();
        tree.compute_layout(
            root,
            Size {
                width: length(width as f32),
                height: length(height as f32),
            },
        )
        .unwrap();
        let bounds = tree.layout(timeline).unwrap();
        let upper = f64::from(bounds.location.y);
        let lower = upper + f64::from(bounds.size.height);
        let tree_width = 206.0;
        let properties = Rect::new(width - 338.0, upper + 31.0, width - 10.0, upper + 197.0);
        let dialog = Rect::from_origin_size(
            ((width - 420.0) / 2.0, (height - 146.0) / 2.0),
            (420.0, 146.0),
        );
        let tempo_dialog = Rect::new(dialog.x0, dialog.y0 - 38.0, dialog.x1, dialog.y1 + 38.0);
        Self {
            buttons: std::array::from_fn(|index| {
                let (x, y, width) = match index {
                    4 => (194.0, 54.0, 58.0),
                    5 => (319.0, 54.0, 51.0),
                    6 => (373.0, 54.0, 72.0),
                    _ => (5.0 + index as f64 * 62.0, 26.0, 58.0),
                };
                Rect::new(x, y, x + width, y + 22.0)
            }),
            tree: Rect::new(4.0, upper + 4.0, tree_width - 6.0, lower - 3.0),
            workspace: Rect::new(tree_width, upper, width, lower),
            properties,
            transport: Rect::new(5.0, 54.0, 190.0, 76.0),
            dialog,
            dialog_field: Rect::new(
                dialog.x0 + 66.0,
                dialog.y0 + 47.0,
                dialog.x1 - 15.0,
                dialog.y0 + 71.0,
            ),
            tempo_dialog,
            tempo_fields: std::array::from_fn(|index| {
                let y = tempo_dialog.y0 + 34.0 + index as f64 * 29.0;
                Rect::new(
                    tempo_dialog.x0 + 155.0,
                    y,
                    tempo_dialog.x0 + 264.0,
                    y + 24.0,
                )
            }),
            controller_parameter: Rect::new(
                dialog.x0 + 156.0,
                dialog.y0 + 89.0,
                dialog.x0 + 226.0,
                dialog.y0 + 110.0,
            ),
            horizontal_scroll: Rect::ZERO,
            name: Rect::new(
                properties.x0 + 76.0,
                properties.y0 + 55.0,
                properties.x1 - 10.0,
                properties.y0 + 79.0,
            ),
            timeline: Rect::ZERO,
        }
    }
}

impl Views {
    fn has_secondaries(&self) -> bool {
        self.secondaries.iter().any(|slot| slot.token != 0)
    }

    fn secondary_engine_slot(&self, row: usize) -> Option<usize> {
        self.secondary_rows_playing
            .iter()
            .position(|entry| *entry == Some(row))
    }

    fn secondary_activity(&self, row: usize) -> SecondaryStatus {
        self.secondary_engine_slot(row)
            .map_or_else(SecondaryStatus::default, |slot| self.secondaries[slot])
    }

    fn sync_secondaries(&mut self) -> Result<(), String> {
        for (slot, current) in self.secondaries.iter_mut().enumerate() {
            if current.token != 0 {
                let next = self.session.secondary_status(slot)?;
                if current.token == next.token {
                    *current = next;
                    if !(next.active || next.waiting) {
                        *current = SecondaryStatus::default();
                        self.secondary_rows_playing[slot] = None;
                    }
                }
            }
        }
        Ok(())
    }

    fn new(
        window: Arc<Window>,
        access: accesskit_winit::Adapter,
        drawing: Drawing,
    ) -> Result<Self, String> {
        let sections = Sections::new(window.inner_size().to_logical(window.scale_factor()), 0);
        let mut session = Session::new()?;
        let frame_profile = std::env::var_os("PRODUCER_PROTOTYPE_FRAME_LOG").map(|destination| {
            session.enable_callback_profiling();
            FrameProfile {
                destination: destination.into(),
                origin: Instant::now(),
                latest_frame: None,
                frames: Vec::new(),
            }
        });
        let profile_exercise = (frame_profile.is_some()
            && std::env::var_os("PRODUCER_PROTOTYPE_EXERCISE_TIMELINE").is_some())
        .then(|| ProfileExercise {
            next: Instant::now() + Duration::from_millis(300),
            step: 0,
        });
        let application = ApplicationPreferences::read()?;
        let mut workspace = Workspace::default();
        if let Some(saved) = workspace::Settings::read().ok().flatten() {
            workspace.project_audio_paths = saved.project_audio_paths;
            workspace.transport_options_visible = saved.transport_options_visible;
        }
        Ok(Self {
            window,
            access,
            drawing,
            cpal: None,
            use_cpal: false,
            output_device: std::env::var("PRODUCER_PROTOTYPE_OUTPUT_DEVICE")
                .ok()
                .filter(|name| !name.is_empty()),
            midi_output: std::env::var("PRODUCER_PROTOTYPE_MIDI_OUTPUT")
                .ok()
                .filter(|name| !name.is_empty()),
            requested_output_frames: crate::device::requested_output_frames()?,
            requested_output_rate: 48000,
            juce_configured: false,
            session,
            workspace,
            application,
            japanese: application::uses_japanese(application),
            workspace_suspended: false,
            palette: None,
            secondary_window: None,
            secondary_surface: None,
            controls: Vec::new(),
            drawn_text_field: None,
            text_selection_drag: None,
            last_text_click: None,
            text_menu: None,
            menu: None,
            submenu: None,
            dialog: None,
            chrome_focus: None,
            pressed: None,
            scroll_drag: None,
            pitch_drag: None,
            vertical_scroll_drag: None,
            vertical_column_drag: None,
            vertical_curve_drag: None,
            vertical_echo_drag: None,
            pitch_button: None,
            pressed_key: None,
            marquee: None,
            armed_curve: None,
            curve_drag: None,
            selected_curve: None,
            band_child: None,
            dls_editor: None,
            wave_editor: None,
            style_editor: None,
            custom_note_colours: [0; 16],
            chord_map: None,
            script_editor: None,
            extension_editor: None,
            script_messages_visible: false,
            messages: MessageHistory::default(),
            last_script_launch: 0,
            file_output_capture: false,
            wave_drop: None,
            wave_variation: 0,
            last_wave_click: None,
            last_harmony_click: None,
            last_parameter_click: None,
            last_timed_click: None,
            timed_selection: None,
            timed_drag: None,
            timed_fronts: std::collections::BTreeMap::new(),
            parameter_armed: None,
            parameter_drag: None,
            echo_drag: None,
            echo_selection: None,
            band_drag: None,
            last_band_click: None,
            curve_reset_tab: false,
            curve_field: None,
            loop_field: None,
            start_field: None,
            finite_loop_repeats: Default::default(),
            boundary_popup: false,
            curve_options: None,
            last_tree_click: None,
            last_empty_click: None,
            last_tempo_click: None,
            quit: false,
            cursor: 0,
            cursor_pitch: 60,
            notes: Vec::new(),
            has_document: false,
            status: "Open a Project to begin".into(),
            sections,
            focus: 0,
            pointer: Point::ZERO,
            modifiers: ModifiersState::empty(),
            start_tick: 0.0,
            pixels_per_beat: 44.0,
            drag: None,
            playing: false,
            midi_recording: None,
            after_midi_take: None,
            next_midi_poll: Instant::now(),
            pending_start: None,
            pending_stop: None,
            transport_status: AudioStatus::default(),
            secondaries: [SecondaryStatus::default(); SECONDARY_SLOTS],
            secondary_rows_playing: [None; SECONDARY_SLOTS],
            secondary_scroll: 0,
            secondary_scroll_drag: None,
            transitions: Vec::new(),
            captures: std::array::from_fn(|_| CaptureState::default()),
            audio_export: None,
            after_output: None,
            playhead: 0,
            next_playhead_frame: Instant::now(),
            editor: TextDraft::new(13.0),
            composition: None,
            ime_area: None,
            trace_ime: std::env::var_os("PRODUCER_PROTOTYPE_TRACE_IME").is_some(),
            plugin_pending: false,
            plugins_pending: false,
            plugins_status: None,
            first_output_meter: 0,
            visible_output_meters: 1,
            frame_profile,
            profile_exercise,
            fonts: FontContext::new(),
            layouts: LayoutContext::new(),
        })
    }

    fn x(&self, tick: f64) -> f64 {
        self.sections.timeline.x0 + (tick - self.start_tick) * self.pixels_per_beat / QUARTER as f64
    }

    fn note_rect(&self, note: Note, tick: i64) -> Rect {
        if let Some(bounds) = self.vertical_note_bounds(note, tick) {
            return bounds;
        }
        let lane = self.sections.timeline;
        let (top, height) = self.active_window().map_or((62, KEY_HEIGHT), |win| {
            (win.top_pitch(lane), win.key_height())
        });
        workspace::note_bounds(
            lane,
            top,
            height,
            note.pitch,
            self.x(tick as f64),
            self.x(tick.saturating_add(note.length) as f64),
        )
    }

    fn active_window(&self) -> Option<&workspace::DocumentWindow> {
        self.workspace
            .active
            .and_then(|id| self.workspace.window(id))
    }

    fn active_window_mut(&mut self) -> Option<&mut workspace::DocumentWindow> {
        self.workspace
            .active
            .and_then(|id| self.workspace.window_mut(id))
    }

    fn note_at_pointer(&self) -> Option<Note> {
        self.notes
            .iter()
            .rev()
            .copied()
            .find(|note| self.note_rect(*note, note.tick).contains(self.pointer))
    }

    fn marquee_rect(&self) -> Option<Rect> {
        self.marquee
            .filter(|origin| origin.distance(self.pointer) >= 4.0)
            .map(|origin| {
                Rect::from_points(origin, self.pointer).intersect(
                    self.vertical_selection_bounds()
                        .unwrap_or(self.sections.timeline),
                )
            })
    }

    fn position_editor_at_pointer(&mut self) {
        let lane = self.sections.timeline;
        self.cursor = self.tick_at_pointer(lane.x0);
        let row = ((self.pointer.y - lane.y0) / self.key_height())
            .floor()
            .max(0.0) as u8;
        self.cursor_pitch = self
            .active_window()
            .map_or(62, |window| window.top_pitch(lane))
            .saturating_sub(row);
    }

    fn key_height(&self) -> f64 {
        self.active_window()
            .map_or(KEY_HEIGHT, workspace::DocumentWindow::key_height)
    }

    fn tick_at_pointer(&self, left: f64) -> i64 {
        let distance = self.pointer.x - left;
        let tick = self.start_tick + distance * QUARTER as f64 / self.pixels_per_beat;
        (tick.floor() as i64).clamp(0, self.session.length().saturating_sub(1).max(0))
    }

    fn layout(&mut self) -> Vec<(DocumentId, Rect)> {
        self.sections = Sections::new(
            self.window
                .inner_size()
                .to_logical(self.window.scale_factor()),
            self.secondary_docked_rows()
                + usize::from(self.workspace.capture_visible)
                + usize::from(self.workspace.transport_options_visible),
        );
        let frames = self.workspace.window_rects(self.sections.workspace);
        if let Some((id, frame)) = frames
            .iter()
            .find(|(id, _)| Some(*id) == self.workspace.active)
        {
            self.set_timeline_frame(*id, *frame);
        }
        self.clamp_scroll();
        frames
    }

    fn horizontal_scroll(&self) -> ScrollBar {
        let lane = self.sections.timeline;
        ScrollBar::new(
            self.sections.horizontal_scroll,
            self.start_tick,
            self.session.length() as f64,
            lane.width() * QUARTER as f64 / self.pixels_per_beat,
        )
    }

    fn set_timeline_frame(&mut self, id: DocumentId, frame: Rect) {
        if let Some(window) = self.workspace.window(id) {
            let lane = window.timeline(frame);
            let bottom = workspace::timeline(frame).y1;
            self.sections.timeline = lane;
            self.sections.horizontal_scroll = Rect::new(lane.x0, bottom, lane.x1, bottom + 16.0);
        }
    }

    fn other_part_at_pointer(&self, id: DocumentId, frame: Rect) -> Option<SequencePart> {
        let win = self.workspace.window(id)?;
        win.part_rows(frame)
            .into_iter()
            .find(|row| {
                row.roll.is_some_and(|roll| {
                    Rect::new(row.header.x0, roll.y0, row.header.x1, roll.y1).contains(self.pointer)
                }) && Some((row.part.track, row.part.channel)) != win.selected_part
            })
            .map(|row| row.part)
    }

    fn set_pitch_scroll(&mut self, position: f64) {
        if let Some(win) = self
            .workspace
            .active
            .and_then(|id| self.workspace.window_mut(id))
        {
            win.scroll_pitch(self.sections.timeline, position);
        }
    }

    fn press_pitch_scroll(&mut self) -> bool {
        let lane = self.sections.timeline;
        let Some(win) = self.active_window().filter(|win| win.part().is_some()) else {
            return false;
        };
        let scroll = win.pitch_bar(lane);
        let at = f64::from(127 - win.top_pitch(lane));
        if scroll.left.contains(self.pointer) {
            self.pitch_button = Some(true);
            self.set_pitch_scroll(at - 1.0);
        } else if scroll.right.contains(self.pointer) {
            self.pitch_button = Some(false);
            self.set_pitch_scroll(at + 1.0);
        } else if scroll.thumb.contains(self.pointer) {
            self.pitch_drag = Some((self.pointer.y, at));
        } else if scroll.track.contains(self.pointer) {
            let stride = f64::from(win.visible_pitches(lane));
            self.set_pitch_scroll(
                at + if self.pointer.y < scroll.thumb.y0 {
                    -stride
                } else {
                    stride
                },
            );
        } else {
            return false;
        }
        true
    }

    fn field_available(&self) -> bool {
        match self.dialog {
            Some(
                Dialog::Input(_)
                | Dialog::Tempo(_)
                | Dialog::Meter(_)
                | Dialog::AudioRange(_)
                | Dialog::SegmentLength(_)
                | Dialog::BandChannels(_),
            ) => true,
            Some(Dialog::NoteBatch(ref form)) => form.field.is_some(),
            Some(Dialog::WaveProperties(ref form)) => form.field.is_some(),
            Some(Dialog::WaveStreaming(ref form)) => form.editing,
            Some(Dialog::NoteColour(ref form)) => form.field.is_some(),
            Some(Dialog::StylePlayer(ref form)) => form.field.is_some(),
            Some(Dialog::Plugins(ref form)) => form.editing,
            Some(Dialog::Performance(ref form)) => form.number.is_some(),
            Some(Dialog::Help(ref panel)) => panel.searching(),
            Some(Dialog::Harmony(ref form)) => form.spot.track.kind == HarmonyKind::Chord,
            Some(Dialog::Timed(ref form)) => form.field.is_some(),
            Some(Dialog::Parameter(ref form)) => form.field.is_some(),
            Some(Dialog::ScriptSource(_)) => true,
            Some(Dialog::Controller(ref form)) => !form.popup && matches!(form.choice, 3 | 4),
            Some(_) => false,
            None => {
                if self.wave_editor.is_some()
                    || self.style_editor.is_some()
                    || self.chord_map.is_some()
                    || self.script_editor.is_some()
                    || self.extension_editor.is_some()
                {
                    return false;
                }
                if let Some(editor) = &self.dls_editor {
                    return editor.field.is_some();
                }
                self.workspace.properties_visible
                    && if let Some(curve) = self.curve_for_properties() {
                        self.curve_field.is_some() && curve.supported
                    } else if self.workspace.properties_page == PropertiesPage::Loop {
                        self.workspace.properties.is_some() && self.loop_field.is_some()
                    } else if self.workspace.properties_page == PropertiesPage::Boundary {
                        false
                    } else {
                        self.workspace.properties.is_some()
                    }
            }
        }
    }

    fn field_window_floating(&self) -> bool {
        self.dialog.is_none()
            && self.media_document().is_none()
            && self.workspace.properties_floating
    }

    fn field_ime_allowed(&self) -> bool {
        if matches!(
            self.dialog,
            Some(Dialog::Parameter(_) | Dialog::Plugins(_) | Dialog::Performance(_))
        ) {
            return false;
        }
        if matches!(self.dialog, Some(Dialog::ScriptSource(_) | Dialog::Help(_))) {
            return true;
        }
        if let Some(Dialog::Timed(form)) = &self.dialog {
            return form.field == Some(TimedField::Text);
        }
        let name_form = matches!(
            self.dialog,
            Some(Dialog::Input(
                InputKind::Style | InputKind::StylePattern(..)
            ))
        ) || matches!(&self.dialog, Some(Dialog::StylePlayer(form)) if form.field == Some(PlayerField::Name));
        (self.media_document().is_none() || name_form)
            && !(self.dialog.is_none()
                && (self.curve_for_properties().is_some()
                    || self.workspace.properties_page == PropertiesPage::Loop
                    || self.start_field.is_some()))
            && !matches!(
                self.dialog,
                Some(
                    Dialog::Input(
                        InputKind::SequencePart(_)
                            | InputKind::WavePart(..)
                            | InputKind::WaveScale
                            | InputKind::StyleChoices(..)
                            | InputKind::StyleGroove(..)
                            | InputKind::HarmonySeed(..)
                    ) | Dialog::Tempo(_)
                        | Dialog::Meter(_)
                        | Dialog::Controller(_)
                        | Dialog::AudioRange(_)
                        | Dialog::SegmentLength(_)
                        | Dialog::NoteBatch(_)
                        | Dialog::BandChannels(_)
                        | Dialog::WaveProperties(_)
                        | Dialog::WaveStreaming(_)
                )
            )
    }

    fn field(&self) -> (&'static str, Rect) {
        if let Some(Dialog::Tempo(form)) = &self.dialog {
            (
                TEMPO_FIELDS[form.field],
                self.sections.tempo_fields[form.field],
            )
        } else if let Some(Dialog::Meter(form)) = &self.dialog {
            (
                METER_FIELDS[form.field],
                self.sections.tempo_fields[form.field],
            )
        } else if let Some(Dialog::AudioRange(form)) = &self.dialog {
            (
                RANGE_FIELDS[form.field],
                self.sections.tempo_fields[form.field],
            )
        } else if let Some(Dialog::SegmentLength(form)) = &self.dialog {
            (
                LENGTH_FIELDS[usize::from(form.field)],
                Self::length_field_rect(self.length_dialog_rect(), form.field),
            )
        } else if let Some(Dialog::NoteBatch(form)) = &self.dialog
            && let Some(field) = form.field
        {
            (
                BATCH_FIELDS[field],
                self.note_batch_field_rect(form.options.velocity, field),
            )
        } else if matches!(self.dialog, Some(Dialog::BandChannels(_))) {
            ("PChannel", self.band_channel_input_bounds())
        } else if matches!(self.dialog, Some(Dialog::Plugins(_))) {
            ("PChannel", self.plugin_channel_bounds())
        } else if matches!(self.dialog, Some(Dialog::Help(_))) {
            ("Search Help", self.help_search_bounds())
        } else if let Some(Dialog::Performance(form)) = &self.dialog
            && let Some(number) = form.number
        {
            (number.label(), self.performance_number_bounds(number))
        } else if matches!(self.dialog, Some(Dialog::Controller(_))) {
            ("RPN/NRPN Type", self.sections.controller_parameter)
        } else if matches!(self.dialog, Some(Dialog::ScriptSource(_))) {
            ("Script Source", self.script_source_field())
        } else if let Some(Dialog::Parameter(form)) = &self.dialog
            && let Some(field) = form.field
        {
            (form.field_label(field), self.param_field(field))
        } else if let Some(Dialog::Timed(form)) = &self.dialog
            && let Some(field) = form.field
        {
            let row = form
                .fields()
                .iter()
                .position(|item| *item == field)
                .unwrap_or_default();
            (field.label(), self.timed_field_bounds(row))
        } else if matches!(self.dialog, Some(Dialog::Harmony(_))) {
            ("Chord Name", self.harmony_name_bounds())
        } else if let Some(Dialog::StylePlayer(form)) = &self.dialog
            && let Some(field) = form.field
        {
            (field.label(), self.player_field_bounds(field))
        } else if let Some(Dialog::NoteColour(form)) = &self.dialog
            && let Some(field) = form.field
        {
            (field.label(), self.colour_field_bounds(field))
        } else if let Some(Dialog::WaveProperties(form)) = &self.dialog
            && let Some((field, column)) = form.field
        {
            let row = form
                .page
                .fields()
                .iter()
                .position(|item| *item == field)
                .unwrap_or_default();
            (
                field.label(),
                self.wave_property_field_bounds(row, field, column),
            )
        } else if matches!(self.dialog, Some(Dialog::WaveStreaming(_))) {
            ("Read-ahead (100 ns)", self.streaming_read_ahead_bounds())
        } else if let Some(Dialog::Input(kind)) = self.dialog {
            (kind.field(), self.sections.dialog_field)
        } else if let Some(field) = self.dls_editor.as_ref().and_then(|editor| editor.field) {
            (DLS_RANGE_FIELDS[field], self.dls_field_bounds(field))
        } else if let Some(field) = self.curve_field
            && self.curve_for_properties().is_some()
        {
            (
                Self::curve_field_label(field),
                Self::curve_field_rect(self.sections.properties, field),
            )
        } else if self.workspace.properties_page == PropertiesPage::Loop
            && let Some(field) = self.loop_field
        {
            (
                Self::loop_field_label(field),
                Self::loop_field_rect(self.sections.properties, field),
            )
        } else if self.workspace.properties_page == PropertiesPage::Info {
            ("Segment Subject", self.sections.name)
        } else if let Some(field) = self.start_field {
            (
                Self::start_field_label(field),
                Self::start_field_rect(self.sections.properties, field),
            )
        } else {
            ("Segment name", self.sections.name)
        }
    }

    fn press(&mut self) {
        if self.press_parameter_track_group_thumb()
            || self.press_script_scrollbar()
            || self.press_message_scrollbar()
        {
            return;
        }
        if self.dialog.is_none() && self.menu.is_none() && self.press_secondary_scrollbar() {
            return;
        }
        if let Some(hit) = self.main_text_hit()
            && self.press_text_field(self.window.id(), self.pointer, hit)
        {
            return;
        }
        self.pressed = self
            .controls
            .iter()
            .rev()
            .find(|control| control.bounds.contains(self.pointer))
            .filter(|control| control.enabled)
            .map(|control| control.command);
        if self.pressed.is_none() && self.close_parameter_track_group() {
            return;
        }
        if self.dialog.is_none()
            && self.menu.is_none()
            && self.sections.workspace.contains(self.pointer)
            && !matches!(self.pressed, Some(Command::Timed(_)))
        {
            self.timed_selection = None;
        }
        if self.dialog.is_none()
            && self.menu.is_none()
            && self.sections.workspace.contains(self.pointer)
            && !matches!(self.pressed, Some(Command::Parameter(_)))
            && !self.pointer_in_vertical_echo()
        {
            self.echo_selection = None;
        }
        if self.boundary_popup
            && !matches!(
                self.pressed,
                Some(Command::BoundaryModes | Command::BoundaryMode(_))
            )
        {
            self.boundary_popup = false;
        }
        if let Some(command) = self.pressed {
            self.focus_chrome(command);
            if let Command::ResizeVerticalColumn(id, column) = command {
                let result = self.begin_vertical_column_resize(id, column);
                self.report(result, "");
                return;
            }
            if !self.vertical_active()
                && let Command::Timed(
                    TimedCommand::Lane(id, track, _)
                    | TimedCommand::Edit(TimedSpot { id, track, .. }),
                ) = command
            {
                match self.press_timed_track(id, track) {
                    Ok(true) => return,
                    Ok(false) => {}
                    Err(error) => {
                        self.report(Err(error), "");
                        return;
                    }
                }
            }
            if let Command::NoteColour(action) = command
                && action.adjusts_with_pointer()
            {
                if self.commit_colour_field() {
                    self.focus_chrome(command);
                    self.point_note_colour(action);
                } else {
                    self.pressed = None;
                }
                return;
            }
            if let Command::WaveProperty(WavePropertyCommand::Slider(field)) = command {
                if self.commit_wave_property() {
                    self.focus_chrome(command);
                    let reset = self.modifiers.control_key()
                        && matches!(
                            field,
                            wave_properties::WaveField::Volume | wave_properties::WaveField::Pitch
                        );
                    self.move_wave_slider(field, reset);
                    if reset {
                        self.pressed = None;
                    }
                } else {
                    self.pressed = None;
                }
                return;
            }
            if !self.vertical_active()
                || !matches!(command, Command::WaveTrack(WaveTrackCommand::Select(_, _)))
            {
                self.press_wave_drop(command);
            }
            self.press_style_roll(command);
            self.press_chord_node(command);
            match self.press_parameter(command) {
                Ok(false) => {}
                Ok(true) => {
                    self.pressed = None;
                    return;
                }
                Err(error) => {
                    self.pressed = None;
                    self.report(Err(error), "");
                    return;
                }
            }
            if let Command::BandMix(channel) = command {
                self.start_band_mix(channel);
            }
            if matches!(
                command,
                Command::Wave(WaveCommand::Canvas | WaveCommand::Scroll)
            ) {
                let result = self.press_wave(command);
                if result.is_err() {
                    self.report(result, "");
                }
            }
            return;
        }
        if self.menu.take().is_some() {
            self.submenu = None;
            return;
        }
        if self.script_messages_visible && self.message_bounds().contains(self.pointer) {
            return;
        }
        if self.start_field.is_some()
            && self.dialog.is_none()
            && !self.field_window_floating()
            && self.sections.name.contains(self.pointer)
        {
            self.focus(TIMELINE);
            let hit = TextFieldHit {
                bounds: self.sections.name,
                activate: None,
            };
            self.press_text_field(self.window.id(), self.pointer, hit);
            return;
        }
        if self.dialog.is_some()
            || self.band_child.is_some() && self.band_child_bounds().contains(self.pointer)
            || self.dls_editor.is_some() && self.dls_editor_bounds().contains(self.pointer)
            || self.wave_editor.is_some() && self.wave_bounds().contains(self.pointer)
            || self.style_editor.is_some() && self.style_editor_bounds().contains(self.pointer)
            || self.chord_map.is_some() && self.style_editor_bounds().contains(self.pointer)
            || self.script_editor.is_some() && self.style_editor_bounds().contains(self.pointer)
            || self.extension_editor.is_some() && self.style_editor_bounds().contains(self.pointer)
            || (self.workspace.properties_visible
                && !self.workspace.properties_floating
                && self.properties_bounds().contains(self.pointer))
        {
            return;
        }
        let frames = self.workspace.window_rects(self.sections.workspace);
        let Some((id, frame)) = frames
            .into_iter()
            .rev()
            .find(|(_, frame)| frame.contains(self.pointer))
        else {
            return;
        };
        if self.workspace.active != Some(id) {
            if let Err(error) = self.activate(Some(id)) {
                self.report(Err(error), "");
                return;
            }
        } else {
            self.focus(TIMELINE);
            if self.workspace.properties != Some(id) {
                self.workspace.properties = Some(id);
                if let Err(error) = self.load_property_field() {
                    self.report(Err(error), "");
                    return;
                }
            }
        }
        self.set_timeline_frame(id, frame);
        self.select_wave_event(id, None);
        if self.vertical_active() {
            if let Err(error) = self.press_vertical(id) {
                self.report(Err(error), "");
            }
            return;
        }
        let base = workspace::timeline(frame);
        let ruler = Rect::new(base.x0, base.y0 - 22.0, self.sections.timeline.x1, base.y0);
        if ruler.contains(self.pointer) {
            self.cursor = self.tick_at_pointer(base.x0);
            self.replace_note_selection([]);
            self.selected_curve = None;
            self.curve_field = None;
            self.curve_options = None;
            return;
        }
        if let Some(part) = self.other_part_at_pointer(id, frame) {
            if let Err(error) = self.select_part(id, part) {
                self.report(Err(error), "");
                return;
            }
            self.set_timeline_frame(id, frame);
        }
        let Some(win) = self.workspace.window(id) else {
            return;
        };
        let tempo_row = win
            .tempo_rows(frame)
            .find(|(_, rect)| rect.contains(self.pointer));
        if let Some((track, rect)) = tempo_row {
            if self.pointer.x >= self.sections.timeline.x0 {
                self.cursor = self.tick_at_pointer(self.sections.timeline.x0);
                let now = Instant::now();
                let double = self
                    .last_tempo_click
                    .is_some_and(|(document, row, at, time)| {
                        id == document
                            && track.track == row
                            && at.distance(self.pointer) < 4.0
                            && now.duration_since(time) < Duration::from_millis(450)
                    });
                self.last_tempo_click = (!double).then_some((id, track.track, self.pointer, now));
                if double {
                    self.command(Command::OpenTempo(id, track.track, -1));
                }
            } else if rect.contains(self.pointer)
                && let Some(event) = win
                    .tempo
                    .iter()
                    .find(|item| item.track == track.track && item.index >= 0)
            {
                self.command(Command::OpenTempo(id, track.track, event.index));
            }
            return;
        }
        let meter_row = win
            .meter_rows(frame)
            .find(|(_, rect)| rect.contains(self.pointer));
        if let Some((track, _)) = meter_row {
            if self.pointer.x >= self.sections.timeline.x0 {
                self.cursor = self.tick_at_pointer(self.sections.timeline.x0);
                let now = Instant::now();
                let double = self
                    .last_tempo_click
                    .is_some_and(|(document, row, at, time)| {
                        id == document
                            && track.track == row
                            && at.distance(self.pointer) < 4.0
                            && now.duration_since(time) < Duration::from_millis(450)
                    });
                self.last_tempo_click = (!double).then_some((id, track.track, self.pointer, now));
                if double {
                    self.command(Command::OpenMeter(id, track.track, -1));
                }
            } else if let Some(event) = win
                .meter
                .iter()
                .find(|item| item.track == track.track && item.index >= 0)
            {
                self.command(Command::OpenMeter(id, track.track, event.index));
            }
            return;
        }
        let cc_row = win
            .cc_layout(frame)
            .and_then(|layout| layout.rows().find(|(_, row)| row.contains(self.pointer)));
        if let Some((controller, row)) = cc_row {
            self.press_curve(controller, row);
            return;
        }
        if self.press_pitch_scroll() {
            return;
        }
        let lane = self.sections.timeline;
        if Rect::new(frame.x0 + 4.0, lane.y0, lane.x0, lane.y1).contains(self.pointer) {
            if let Some(win) = self.active_window()
                && let Some(part) = win.part()
            {
                let row = ((self.pointer.y - lane.y0) / win.key_height()).floor() as u8;
                let pitch = win.top_pitch(lane).saturating_sub(row);
                self.selected_curve = None;
                self.curve_field = None;
                self.curve_options = None;
                self.pressed_key = Some(pitch);
                self.cursor_pitch = pitch;
                let result = self
                    .prepare_audio_output()
                    .and_then(|()| self.session.audition_sequence_key(part, pitch, self.cursor));
                self.report(result, "Keyboard audition");
            }
            return;
        }
        let scrollbar = self.horizontal_scroll();
        let visible = self.sections.timeline.width() * QUARTER as f64 / self.pixels_per_beat;
        if scrollbar.maximum > 0.0 {
            if scrollbar.left.contains(self.pointer) {
                self.start_tick -= QUARTER as f64;
            } else if scrollbar.right.contains(self.pointer) {
                self.start_tick += QUARTER as f64;
            } else if scrollbar.thumb.contains(self.pointer) {
                self.scroll_drag = Some((self.pointer.x, self.start_tick));
            } else if scrollbar.track.contains(self.pointer) {
                self.start_tick += if self.pointer.x < scrollbar.thumb.x0 {
                    -visible
                } else {
                    visible
                };
            }
            self.clamp_scroll();
        }
        if !self.sections.timeline.contains(self.pointer) {
            return;
        }
        self.selected_curve = None;
        self.curve_field = None;
        self.curve_options = None;
        if let Some(note) = self.note_at_pointer() {
            let left = self.x(note.tick as f64);
            let right = self
                .x(note.tick.saturating_add(note.length) as f64)
                .max(left + 3.0);
            let reach = ((right - left) / 3.0).min(5.0);
            let kind = if self.pointer.x - left < reach {
                NoteDragKind::Start
            } else if right - self.pointer.x < reach {
                NoteDragKind::End
            } else {
                NoteDragKind::Move
            };
            self.begin_note_drag(note, kind);
        } else {
            self.position_editor_at_pointer();
            if let Err(error) = self.press_empty_sequence(id) {
                self.report(Err(error), "");
            }
        }
    }

    fn begin_note_drag(&mut self, note: Note, kind: NoteDragKind) {
        self.last_empty_click = None;
        self.cursor_pitch = note.pitch;
        let toggle = self.modifiers.super_key()
            || self.modifiers.control_key()
            || self.modifiers.shift_key();
        if let Some(win) = self.active_window_mut() {
            if !toggle {
                if !win.selected_notes.contains(&note.index) {
                    win.selected_notes.clear();
                    win.selected_notes.insert(note.index);
                }
            } else if !win.selected_notes.remove(&note.index) {
                win.selected_notes.insert(note.index);
            }
        }
        if toggle {
            return;
        }
        if let Some(win) = self.active_window()
            && let Some(part) = win.part()
        {
            let originals: Vec<_> = self
                .notes
                .iter()
                .copied()
                .filter(|item| win.selected_notes.contains(&item.index))
                .collect();
            self.drag = Some(Drag {
                reference: note,
                part,
                origin: self.pointer,
                kind,
                snap: win.snap,
                preview: originals.clone(),
                originals,
            });
        }
    }

    fn press_empty_sequence(&mut self, id: DocumentId) -> Result<(), String> {
        let now = Instant::now();
        let double = self.last_empty_click.is_some_and(|(document, at, time)| {
            document == id
                && at.distance(self.pointer) < 4.0
                && now.duration_since(time) < Duration::from_millis(450)
        });
        self.last_empty_click = (!double).then_some((id, self.pointer, now));
        if double {
            self.insert_note(false)?;
            self.status = "Insert Note".into();
        } else {
            self.marquee = Some(self.pointer);
            if !self.modifiers.shift_key()
                && let Some(win) = self.active_window_mut()
            {
                win.selected_notes.clear();
            }
        }
        Ok(())
    }

    fn drag_preview(&mut self) {
        if self.drag_parameter_track_group_thumb() || self.drag_script_scrollbar() {
            return;
        }
        if self.drag_message_scrollbar() {
            return;
        }
        if self.vertical_column_drag.is_some() {
            return;
        }
        if self.vertical_curve_drag.is_some() {
            self.preview_vertical_curve();
            return;
        }
        if self.vertical_echo_drag.is_some() {
            if let Err(error) = self.preview_vertical_echo() {
                self.vertical_echo_drag = None;
                self.report(Err(error), "");
            }
            return;
        }
        if self.timed_drag.is_some() {
            self.preview_timed_drag();
            return;
        }
        if let Some(Command::NoteColour(action)) = self.pressed
            && action.adjusts_with_pointer()
        {
            self.point_note_colour(action);
            return;
        }
        if let Some(Command::WaveProperty(WavePropertyCommand::Slider(field))) = self.pressed {
            self.move_wave_slider(field, false);
            return;
        }
        self.preview_style_roll();
        let result = self.drag_wave();
        if result.is_err() {
            self.report(result, "");
        }
        self.update_curve_preview();
        if let Some((origin, position)) = self.pitch_drag
            && let Some(win) = self.active_window()
        {
            let scrollbar = win.pitch_bar(self.sections.timeline);
            let travel = scrollbar.track.height() - scrollbar.thumb.height();
            if travel > 0.0 {
                self.set_pitch_scroll(
                    position + (self.pointer.y - origin) * scrollbar.maximum / travel,
                );
            }
        }
        if let Some((origin, position)) = self.scroll_drag {
            let scrollbar = self.horizontal_scroll();
            let travel = scrollbar.track.width() - scrollbar.thumb.width();
            if travel > 0.0 {
                self.start_tick = position + (self.pointer.x - origin) * scrollbar.maximum / travel;
                self.clamp_scroll();
            }
        }
        if !self.workspace.secondary_floating {
            self.update_secondary_scroll_drag();
        }
        self.move_vertical_scroll();
        let key_height = self.key_height();
        let vertical = self.drag.as_ref().and_then(|drag| {
            self.vertical_drag_coordinates(drag.origin, drag.part)
                .zip(self.vertical_drag_coordinates(self.pointer, drag.part))
        });
        if let Some(drag) = &mut self.drag {
            let ticks_per_pt = QUARTER as f64 / self.pixels_per_beat;
            let from = (self.start_tick
                + (drag.origin.x - self.sections.timeline.x0) * ticks_per_pt)
                .round() as i64;
            let to = (self.start_tick + (self.pointer.x - self.sections.timeline.x0) * ticks_per_pt)
                .round() as i64;
            let (from, to, transpose) = vertical.map_or_else(
                || (from, to, -(self.pointer.y - drag.origin.y) / key_height),
                |((from, pitch), (to, next_pitch))| (from, to, next_pitch - pitch),
            );
            let raw = to - from;
            let snap = |tick| {
                self.session
                    .snap_sequence(drag.part.track, tick, drag.snap)
                    .unwrap_or(tick)
            };
            let delta = if raw == 0 || self.modifiers.alt_key() || drag.snap == SnapMode::None {
                raw
            } else {
                match drag.kind {
                    NoteDragKind::Move if drag.snap.follows_meter() => snap(to) - snap(from),
                    NoteDragKind::Move => snap(drag.reference.tick + raw) - drag.reference.tick,
                    NoteDragKind::Start => snap(drag.reference.tick + raw) - drag.reference.tick,
                    NoteDragKind::End if drag.snap == SnapMode::Grid => raw,
                    NoteDragKind::End => {
                        let end = drag.reference.tick + drag.reference.length;
                        snap(end + raw) - end
                    }
                }
            };
            let last_tick = self.session.length().saturating_sub(1).max(0);
            let maximum_length = i64::from(i32::MAX);
            let mut min_delta = i64::MIN;
            let mut max_delta = i64::MAX;
            let mut min_pitch = -127;
            let mut max_pitch = 127;
            for note in &drag.originals {
                let earliest = -note.tick.max(0);
                let (min, max) = match drag.kind {
                    NoteDragKind::Move => (earliest, last_tick.max(note.tick) - note.tick),
                    NoteDragKind::Start => (
                        earliest.max(note.length - maximum_length),
                        (note.length - 1).min(last_tick.max(note.tick) - note.tick),
                    ),
                    NoteDragKind::End => (1 - note.length, maximum_length - note.length),
                };
                min_delta = min_delta.max(min);
                max_delta = max_delta.min(max);
                min_pitch = min_pitch.max(-i16::from(note.pitch));
                max_pitch = max_pitch.min(127 - i16::from(note.pitch));
            }
            let delta = delta.clamp(min_delta, max_delta);
            let transpose = transpose.trunc() as i16;
            let transpose = transpose.clamp(min_pitch, max_pitch);
            for (preview, original) in drag.preview.iter_mut().zip(&drag.originals) {
                *preview = *original;
                match drag.kind {
                    NoteDragKind::Move => {
                        preview.tick += delta;
                        preview.pitch = (i16::from(preview.pitch) + transpose) as u8;
                    }
                    NoteDragKind::Start => {
                        preview.tick += delta;
                        preview.length -= delta;
                    }
                    NoteDragKind::End => preview.length += delta,
                }
            }
        }
    }

    fn release(&mut self) {
        if self.release_parameter_track_group_thumb()
            || self.release_script_scrollbar()
            || self.messages.drag.take().is_some()
        {
            return;
        }
        if self.finish_vertical_column_resize() {
            self.pressed = None;
            return;
        }
        if self.vertical_curve_drag.is_some() {
            let result = self.finish_vertical_curve();
            if let Err(error) = result {
                self.report(Err(error), "");
            }
            return;
        }
        if self.vertical_echo_drag.is_some() {
            if let Err(error) = self.finish_vertical_echo() {
                self.report(Err(error), "");
            }
            return;
        }
        match self.release_timed_drag() {
            Ok(true) => return,
            Ok(false) => {}
            Err(error) => {
                self.report(Err(error), "");
                return;
            }
        }
        if self.release_parameter() {
            self.pressed = None;
            return;
        }
        if self.release_chord_node() {
            self.pressed = None;
            return;
        }
        if self.release_style_roll() {
            self.pressed = None;
            return;
        }
        if self.release_wave_drop() {
            self.pressed = None;
            return;
        }
        if self.release_wave() {
            self.pressed = None;
            return;
        }
        if self.band_drag.is_some() {
            self.pressed = None;
            if let Err(error) = self.finish_band_mix() {
                self.report(Err(error), "");
            }
            return;
        }
        if let Some(drag) = self.curve_drag.take() {
            let result = self.commit_new_curve(drag);
            self.report(result, "Insert Controller");
            return;
        }
        if let Some(rect) = self.marquee_rect() {
            let enclosed: Vec<_> = self
                .notes
                .iter()
                .filter(|note| {
                    !rect
                        .intersect(self.note_rect(**note, note.tick))
                        .is_zero_area()
                })
                .map(|note| note.index)
                .collect();
            if let Some(win) = self.active_window_mut() {
                win.selected_notes.extend(enclosed);
            }
            self.last_empty_click = None;
        }
        self.marquee = None;
        self.scroll_drag = None;
        self.vertical_scroll_drag = None;
        self.secondary_scroll_drag = None;
        self.pitch_drag = None;
        self.pitch_button = None;
        self.pressed_key = None;
        if let Some(command) = self.pressed.take() {
            if self
                .controls
                .iter()
                .rev()
                .find(|control| control.bounds.contains(self.pointer))
                .is_some_and(|control| control.command == command && control.enabled)
            {
                self.command(command);
            }
            return;
        }
        if let Some(mut drag) = self
            .drag
            .take()
            .filter(|drag| drag.preview != drag.originals)
        {
            let result = self
                .session
                .change_sequence_notes(drag.part, &mut drag.preview)
                .and_then(|()| {
                    self.replace_note_selection(drag.preview.into_iter().map(|note| note.index));
                    self.reload()
                });
            self.report(result, "Edit Notes");
        }
    }

    fn wheel(&mut self, scroll: MouseScrollDelta) {
        if self.wheel_parameter_track_group(scroll)
            || self.scroll_script_draft(scroll)
            || self.message_wheel(scroll)
        {
            return;
        }
        if self.secondary_surface.is_none()
            && (self.scroll_script_source(scroll)
                || self.wheel_wave(scroll)
                || self.scroll_wave_rows(scroll)
                || self.scroll_dls_regions(scroll)
                || self.scroll_band_rows(scroll)
                || self.wheel_controller_choices(scroll))
        {
            return;
        }
        if self.dialog.is_some() || self.menu.is_some() {
            return;
        }
        let delta = match scroll {
            MouseScrollDelta::LineDelta(x, y) => f64::from(if x == 0.0 { y } else { x }) * 24.0,
            MouseScrollDelta::PixelDelta(p) => {
                (if p.x == 0.0 { p.y } else { p.x }) / self.window.scale_factor()
            }
        };
        if self.workspace.secondary_visible
            && (!self.workspace.secondary_floating || self.secondary_surface.is_some())
            && self.secondary_strip_bounds().contains(self.pointer)
        {
            self.scroll_secondaries((-delta / 24.0).round() as isize);
            return;
        }
        if self.secondary_surface.is_some() {
            return;
        }
        if self.sections.tree.contains(self.pointer) {
            let visible = ((self.sections.tree.height() - 26.0) / 19.0)
                .floor()
                .max(0.0) as usize;
            let maximum = (self.workspace.documents.len() + self.workspace.unavailable.len())
                .saturating_sub(visible);
            self.workspace.tree_scroll = (self.workspace.tree_scroll as f64 - delta / 12.0)
                .round()
                .clamp(0.0, maximum as f64) as usize;
            return;
        }
        if self.wheel_vertical(delta) {
            return;
        }
        let lane = self.sections.timeline;
        if let Some(win) = self.active_window()
            && let Some((_, frame)) = self
                .workspace
                .window_rects(self.sections.workspace)
                .into_iter()
                .find(|(id, _)| Some(*id) == self.workspace.active)
            && Rect::new(frame.x0 + 4.0, lane.y0, lane.x0, lane.y1).contains(self.pointer)
        {
            let at = f64::from(127 - win.top_pitch(lane));
            self.set_pitch_scroll(at - (delta / self.key_height()).round());
            return;
        }
        if !self.sections.timeline.contains(self.pointer) {
            return;
        }
        if self.modifiers.control_key() || self.modifiers.super_key() {
            let distance = self.pointer.x - self.sections.timeline.x0;
            let anchor = self.start_tick + distance * QUARTER as f64 / self.pixels_per_beat;
            self.pixels_per_beat =
                (self.pixels_per_beat * (delta * 0.005).exp()).clamp(12.0, 240.0);
            self.start_tick = anchor - distance * QUARTER as f64 / self.pixels_per_beat;
        } else {
            self.start_tick -= delta * QUARTER as f64 / self.pixels_per_beat;
        }
        self.clamp_scroll();
    }

    fn key(&mut self, event: KeyEvent) {
        if self.message_key(event.logical_key.as_ref()) {
            return;
        }
        if event.logical_key == Key::Named(NamedKey::Escape) && self.timed_drag.take().is_some() {
            self.pressed = None;
            return;
        }
        if self.dialog.is_none()
            && self.modifiers.super_key()
            && event.logical_key.as_ref() == Key::Character(",")
        {
            self.command(Command::Application(ApplicationCommand::Open));
            return;
        }
        if event.logical_key == Key::Named(NamedKey::F1) {
            self.command(Command::Help(HelpCommand::Open));
            return;
        }
        if event.logical_key == Key::Named(NamedKey::Escape)
            && matches!(self.dialog, Some(Dialog::Help(_)))
            && self.composition.is_none()
        {
            self.command(Command::Help(HelpCommand::Close));
            return;
        }
        if event.logical_key == Key::Named(NamedKey::Escape)
            && (self.echo_drag.take().is_some() || self.parameter_drag.take().is_some() || self.parameter_armed.is_some())
        {
            self.parameter_armed = None;
            self.pressed = None;
            return;
        }
        if event.logical_key == Key::Named(NamedKey::Escape) && self.band_drag.take().is_some() {
            self.pressed = None;
            return;
        }
        if self.boundary_popup && self.boundary_popup_key(event.logical_key.as_ref()) {
            return;
        }
        if self.audition_popup_key(event.logical_key.as_ref()) {
            return;
        }
        if self.application_popup_key(event.logical_key.as_ref()) {
            return;
        }
        if event.logical_key == Key::Named(NamedKey::Escape)
            && let Some(Dialog::ApplicationSettings(form)) = &mut self.dialog
            && std::mem::take(&mut form.choosing_language)
        {
            self.focus_chrome(Command::Application(ApplicationCommand::LanguageMenu));
            return;
        }
        if event.logical_key == Key::Named(NamedKey::Escape)
            && let Some(Dialog::ApplicationSettings(form)) = &mut self.dialog
            && std::mem::take(&mut form.choosing_playback)
        {
            self.focus_chrome(Command::Application(
                ApplicationCommand::VerticalPlaybackMenu,
            ));
            return;
        }
        if self.focus == NAME {
            if self.trace_ime {
                eprintln!(
                    "Name key: {:?}, composing: {}",
                    event.logical_key,
                    self.composition.is_some()
                );
            }
            self.edit_key(event);
            return;
        }
        let command = self.modifiers.super_key() || self.modifiers.control_key();
        let key = event.logical_key.as_ref();
        if matches!(self.dialog, Some(Dialog::ParameterTrack(_))) {
            match key {
                Key::Character("s") if command => {
                    self.button(1);
                    return;
                }
                Key::Character("z" | "Z") if command => {
                    let button = if self.modifiers.shift_key() { 3 } else { 2 };
                    if self.button_enabled(button) {
                        self.button(button);
                    }
                    return;
                }
                Key::Named(NamedKey::Escape) if self.close_parameter_track_group() => return,
                Key::Named(NamedKey::F4)
                    if self.chrome_focus
                        == Some(Command::Parameter(ParamCommand::TrackGroupList)) =>
                {
                    self.command(Command::Parameter(ParamCommand::TrackGroupList));
                    return;
                }
                Key::Named(NamedKey::Space) => {
                    if let Some(target @ Command::Parameter(_)) = self.chrome_focus {
                        self.command(target);
                        return;
                    }
                }
                Key::Named(key) if self.move_parameter_track_group(key) => return,
                _ => {}
            }
        }
        if self.colour_palette_key(&key) {
            return;
        }
        if let Some(Command::WaveProperty(WavePropertyCommand::Slider(field))) = self.chrome_focus
            && let Key::Named(
                direction @ (NamedKey::ArrowLeft
                | NamedKey::ArrowRight
                | NamedKey::ArrowDown
                | NamedKey::ArrowUp),
            ) = key
        {
            self.adjust_wave_slider(
                field,
                matches!(direction, NamedKey::ArrowRight | NamedKey::ArrowUp),
            );
            return;
        }
        if self.dialog.is_some() || self.menu.is_some() {
            match key {
                Key::Named(NamedKey::Escape) => {
                    if let Some((menu @ (Menu::ParameterChoice(_) | Menu::ParameterShape | Menu::ParameterStartMode), _)) = self.menu
                        && matches!(self.dialog, Some(Dialog::AddParameter(_) | Dialog::Parameter(_)))
                    {
                        self.menu = None;
                        self.focus_chrome(Command::Menu(menu));
                        return;
                    }
                    if let Some(Dialog::StylePlayer(form)) = &mut self.dialog
                        && std::mem::take(&mut form.about)
                    {
                        self.focus_chrome(Command::Menu(Menu::StylePlayerWindow));
                        return;
                    }
                    if matches!(
                        self.dialog,
                        Some(
                            Dialog::WaveProperties(_)
                                | Dialog::StylePlayer(_)
                                | Dialog::Harmony(_)
                                | Dialog::Performance(_)
                                | Dialog::WaveStreaming(_)
                        )
                    ) && self.menu.take().is_some()
                    {
                        return;
                    }
                    if self.close_controller_popup() {
                        return;
                    }
                    if let Some(Dialog::Transition(form)) = &mut self.dialog
                        && form.popup.take().is_some()
                    {
                        return;
                    }
                    if let Some(Dialog::AudioRange(form)) = &mut self.dialog
                        && std::mem::take(&mut form.popup)
                    {
                        return;
                    }
                    if let Some(Dialog::Meter(form)) = &mut self.dialog
                        && form.options.take().is_some()
                    {
                        return;
                    }
                    if let Some(Dialog::NoteBatch(form)) = &mut self.dialog
                        && std::mem::take(&mut form.popup)
                    {
                        self.focus_chrome(Command::NoteBatchDivisions);
                        return;
                    }
                    if let Some(Dialog::ChooseDls(form)) = &mut self.dialog
                        && std::mem::take(&mut form.popup)
                    {
                        self.focus_chrome(Command::DlsCollections);
                        return;
                    }
                    if let Some((menu, _)) = self.submenu.take() {
                        self.chrome_focus = Some(Command::Submenu(menu));
                        return;
                    }
                    let cancelled = if matches!(self.dialog, Some(Dialog::StylePlayer(_))) {
                        self.player_command(PlayerCommand::Cancel)
                    } else {
                        self.dismiss_dialog()
                    };
                    if let Err(error) = cancelled {
                        self.report(Err(error), "");
                    }
                    self.menu = None;
                    self.chrome_focus = None;
                }
                Key::Named(NamedKey::Enter) => {
                    if matches!(self.dialog, Some(Dialog::Error(_))) {
                        self.command(Command::Answer(Answer::Ok));
                    } else if let Some(target) = self.chrome_focus {
                        self.command(if matches!(target, Command::TrackChoice(_)) {
                            Command::Answer(Answer::Ok)
                        } else if matches!(self.dialog, Some(Dialog::NoteBatch(ref form)) if !form.popup)
                            && !matches!(target, Command::Answer(Answer::Cancel))
                        {
                            Command::Answer(Answer::Ok)
                        } else if matches!(self.dialog, Some(Dialog::ChooseDls(ref form)) if !form.popup)
                            && matches!(target, Command::DlsInstrument(_))
                        {
                            Command::Answer(Answer::Ok)
                        } else {
                            target
                        });
                    }
                }
                Key::Named(NamedKey::Space)
                    if matches!(
                        self.dialog,
                        Some(Dialog::Audition(_) | Dialog::NoteBatch(_) | Dialog::AddParameter(_))
                    ) =>
                {
                    if let Some(command) = self.chrome_focus {
                        self.command(command);
                    }
                }
                Key::Named(NamedKey::F4) if matches!(self.dialog, Some(Dialog::AddParameter(_))) => {
                    if let Some(command @ Command::Menu(Menu::ParameterChoice(_))) = self.chrome_focus {
                        self.command(command);
                    }
                }
                Key::Named(NamedKey::ArrowRight) => {
                    if let Some(command @ Command::Submenu(_)) = self.chrome_focus {
                        self.command(command);
                    }
                }
                Key::Named(NamedKey::ArrowLeft) => {
                    if let Some((menu, _)) = self.submenu.take() {
                        self.chrome_focus = Some(Command::Submenu(menu));
                    }
                }
                Key::Named(direction @ (NamedKey::ArrowDown | NamedKey::ArrowUp))
                    if matches!(self.dialog, Some(Dialog::Tracks { .. })) =>
                {
                    self.move_track_choice(direction == NamedKey::ArrowUp);
                }
                Key::Named(direction @ (NamedKey::ArrowDown | NamedKey::ArrowUp)) if matches!(self.dialog, Some(Dialog::NoteBatch(ref form)) if form.popup) =>
                {
                    self.move_note_batch_choice(direction == NamedKey::ArrowUp);
                }
                Key::Named(direction @ (NamedKey::ArrowDown | NamedKey::ArrowUp))
                    if matches!(self.dialog, Some(Dialog::ChooseDls(_))) =>
                {
                    self.move_dls_choice(direction == NamedKey::ArrowUp);
                }
                Key::Named(
                    direction @ (NamedKey::ArrowDown
                    | NamedKey::ArrowUp
                    | NamedKey::PageUp
                    | NamedKey::PageDown),
                ) if matches!(self.dialog, Some(Dialog::Controller(ref form)) if form.popup) => {
                    let change = match direction {
                        NamedKey::ArrowUp => -1,
                        NamedKey::ArrowDown => 1,
                        NamedKey::PageUp => -(CC_CHOICE_ROWS as i16),
                        _ => CC_CHOICE_ROWS as i16,
                    };
                    self.move_controller_choice(change);
                }
                Key::Named(NamedKey::Space)
                    if matches!(self.chrome_focus, Some(Command::TrackChoice(_))) =>
                {
                    if let Some(Command::TrackChoice(index)) = self.chrome_focus {
                        self.choose_track(index, false, true);
                    }
                }
                Key::Named(NamedKey::ArrowDown | NamedKey::ArrowUp | NamedKey::Tab) => {
                    let backwards =
                        matches!(key, Key::Named(NamedKey::ArrowUp)) || self.modifiers.shift_key();
                    self.cycle_focus(backwards);
                }
                _ => {}
            }
            return;
        }
        match key {
            Key::Named(NamedKey::Tab) if self.modifiers.control_key() => {
                let windows = &self.workspace.windows;
                if !windows.is_empty() {
                    let direction = if self.modifiers.shift_key() {
                        windows.len() - 1
                    } else {
                        1
                    };
                    let index = windows
                        .iter()
                        .position(|win| Some(win.id) == self.workspace.active)
                        .map_or(0, |index| (index + direction) % windows.len());
                    self.command(Command::Window(windows[index].id));
                }
            }
            Key::Named(NamedKey::Tab) => self.cycle_focus(self.modifiers.shift_key()),
            Key::Named(NamedKey::Escape) => {
                if self.vertical_curve_drag.take().is_some()
                    || self.vertical_echo_drag.take().is_some()
                {
                    self.armed_curve = None;
                    return;
                }
                if self.curve_options.take().is_some() {
                    return;
                }
                self.drag = None;
                self.wave_drop = None;
                self.marquee = None;
                self.curve_drag = None;
                self.armed_curve = None;
                self.replace_note_selection([]);
            }
            Key::Named(NamedKey::Enter) => match self.chrome_focus {
                Some(Command::SelectTree(id)) => self.command(Command::Window(id)),
                Some(action) => self.command(action),
                None if self.focus < NAME && self.button_enabled(self.focus) => {
                    self.button(self.focus)
                }
                _ => {}
            },
            Key::Named(NamedKey::F11) => {
                if let Some(selection) = &self.timed_selection {
                    self.command(Command::Timed(TimedCommand::Edit(selection.anchor)));
                } else if let Some(spot) = self.selected_echo_lane() {
                    self.command(Command::Parameter(ParamCommand::InspectEcho(spot)));
                } else {
                    self.command(Command::ShowProperties);
                }
            }
            Key::Named(NamedKey::Insert)
                if self.modifiers.control_key() && self.modifiers.shift_key() =>
            {
                self.command(Command::AddSequencePart)
            }
            Key::Named(NamedKey::Insert) if self.modifiers.control_key() => {
                self.command(Command::AddTracks)
            }
            Key::Named(NamedKey::Insert) => self.command(Command::InsertNote),
            Key::Character("e") if self.modifiers.control_key() => {
                self.command(Command::SelectSnap(SnapMode::None))
            }
            Key::Character("g") if self.modifiers.control_key() => {
                self.command(Command::SelectSnap(SnapMode::Grid))
            }
            Key::Character("t") if self.modifiers.control_key() => {
                self.command(Command::SelectSnap(SnapMode::Beat))
            }
            Key::Character("b") if self.modifiers.control_key() => {
                self.command(Command::SelectSnap(SnapMode::Bar))
            }
            Key::Character("q") if self.modifiers.control_key() => {
                self.command(Command::OpenNoteBatch(false))
            }
            Key::Character("l") if self.modifiers.control_key() => {
                self.command(Command::OpenNoteBatch(true))
            }
            Key::Character("r") if self.modifiers.control_key() => {
                self.command(Command::RecordMidi)
            }
            Key::Named(NamedKey::Delete | NamedKey::Backspace) if self.style_editor.is_some() => {
                self.command(Command::Style(StyleCommand::Delete))
            }
            Key::Named(NamedKey::Delete | NamedKey::Backspace) if self.wave_editor.is_some() => {
                if self.wave_pcm_enabled(PcmCommand::Delete) {
                    self.command(Command::Wave(WaveCommand::Pcm(PcmCommand::Delete)));
                }
            }
            Key::Named(NamedKey::Delete | NamedKey::Backspace) => {
                if self.media_document().is_none() {
                    if let Some((id, address)) = self
                        .active_window()
                        .and_then(|win| win.selected_wave.map(|address| (win.id, address)))
                    {
                        self.command(Command::WaveTrack(WaveTrackCommand::Delete(id, address)));
                    } else {
                        self.command(Command::DeleteNotes);
                    }
                }
            }
            Key::Named(NamedKey::Space) if self.wave_editor.is_some() => {
                self.command(Command::Wave(WaveCommand::Play))
            }
            Key::Named(NamedKey::Space) => self.button(if self.playing { 5 } else { 4 }),
            Key::Character("o") if command => self.button(0),
            Key::Character("s" | "S") if command && self.modifiers.shift_key() => {
                self.command(Command::SaveProject)
            }
            Key::Character("s") if command => self.button(1),
            Key::Character("w") if command => {
                if self.band_child.is_some() {
                    self.close_band_child();
                } else if let Some(editor) = &self.extension_editor {
                    self.request(Pending::CloseEditor(editor.address.document));
                } else if self.script_editor.is_some() {
                    self.command(Command::Script(ScriptCommand::Close));
                } else if self.chord_map.is_some() {
                    self.command(Command::ChordMap(ChordMapCommand::Close));
                } else if self.style_editor.is_some() {
                    self.command(Command::Style(StyleCommand::Close));
                } else if self.wave_editor.is_some() {
                    self.command(Command::Wave(WaveCommand::Close));
                } else if self.dls_editor.is_some() {
                    self.command(Command::CloseDls);
                } else if let Some(id) = self.workspace.active {
                    self.request(Pending::Close(id));
                }
            }
            Key::Character("q") if command => self.request(Pending::Exit),
            Key::Character("a") if command && self.wave_editor.is_some() => {
                self.command(Command::Wave(WaveCommand::SelectAll))
            }
            Key::Character(value @ ("c" | "x" | "v" | "V"))
                if command && self.wave_editor.is_some() =>
            {
                let edit = match value {
                    "c" => PcmCommand::Copy,
                    "x" => PcmCommand::Cut,
                    _ => PcmCommand::Paste,
                };
                if self.wave_pcm_enabled(edit) {
                    self.command(Command::Wave(WaveCommand::Pcm(edit)));
                }
            }
            Key::Character(value @ ("a" | "c" | "x" | "v" | "V"))
                if command && self.can_use_timed_clipboard() =>
            {
                let spot = self.timed_selection.as_ref().unwrap().anchor;
                let action = match value {
                    "a" => TimedCommand::SelectAllEvents(spot),
                    "c" | "x" => TimedCommand::CopyEvents(spot, value == "x"),
                    _ => TimedCommand::PasteEvents(spot, self.modifiers.shift_key()),
                };
                self.command(Command::Timed(action));
            }
            Key::Character("a") if command => self.command(Command::SelectAllNotes),
            Key::Character("c") if command => self.command(Command::CopyNotes(false)),
            Key::Character("x") if command => self.command(Command::CopyNotes(true)),
            Key::Character("v" | "V") if command => {
                self.command(Command::PasteNotes(self.modifiers.shift_key()))
            }
            Key::Character("z" | "Z") if command => {
                let index = if self.modifiers.shift_key() { 3 } else { 2 };
                if self.button_enabled(index) {
                    self.button(index);
                }
            }
            _ => {}
        }
    }

    fn cycle_focus(&mut self, backwards: bool) {
        if let Some(Dialog::Tempo(form)) = &self.dialog {
            let current = if self.focus == NAME {
                form.field
            } else if self.chrome_focus == Some(Command::Answer(Answer::Cancel)) {
                5
            } else {
                4
            };
            let next = (current + if backwards { 5 } else { 1 }) % 6;
            if next < TEMPO_FIELDS.len() {
                self.select_tempo_field(next);
            } else {
                self.focus_chrome(Command::Answer(if next == 4 {
                    Answer::Ok
                } else {
                    Answer::Cancel
                }));
            }
            return;
        }
        if let Some(Dialog::Meter(form)) = &self.dialog
            && form.options.is_none()
        {
            let current = if self.focus == NAME {
                form.field
            } else {
                match self.chrome_focus {
                    Some(Command::MeterOptions(MeterOptions::Beat)) => 1,
                    Some(Command::Answer(Answer::Cancel)) => 5,
                    _ => 4,
                }
            };
            let next = (current + if backwards { 5 } else { 1 }) % 6;
            match next {
                1 => self.focus_chrome(Command::MeterOptions(MeterOptions::Beat)),
                4 => self.focus_chrome(Command::Answer(Answer::Ok)),
                5 => self.focus_chrome(Command::Answer(Answer::Cancel)),
                field => self.select_meter_field(field),
            }
            return;
        }
        if matches!(self.dialog, Some(Dialog::SegmentLength(_))) {
            self.cycle_length_focus(backwards);
            return;
        }
        let mut targets: Vec<_> = self
            .controls
            .iter()
            .filter(|control| {
                control.enabled
                    && (!matches!(self.dialog, Some(Dialog::NoteBatch(ref form)) if form.popup)
                        || matches!(control.command, Command::NoteBatchDivision(_)))
                    && !matches!(
                        control.command,
                        Command::LoopStep(..)
                            | Command::StartStep(..)
                            | Command::NoteBatchStep(..)
                            | Command::WaveProperty(WavePropertyCommand::Step(..))
                    )
            })
            .map(|control| Some(control.command))
            .collect();
        if self.menu.is_none()
            && self.field_available()
            && !matches!(
                self.dialog,
                Some(Dialog::NoteBatch(_) | Dialog::BandChannels(_))
            )
            && self.dls_editor.is_none()
            && self.workspace.properties_page != PropertiesPage::Loop
        {
            targets.push(None);
        }
        self.focus_next(&targets, backwards);
    }

    fn focus_next(&mut self, targets: &[Option<Command>], backwards: bool) {
        if targets.is_empty() {
            return;
        }
        let current = if self.focus == NAME {
            if let Some(Dialog::Parameter(form)) = &self.dialog {
                form.field.and_then(|field| {
                    targets.iter().position(|target| {
                        *target == Some(Command::Parameter(ParamCommand::Field(field)))
                    })
                })
            } else if let Some(Dialog::Timed(form)) = &self.dialog {
                form.field.and_then(|field| {
                    targets.iter().position(|target| {
                        *target == Some(Command::Timed(TimedCommand::Field(field)))
                    })
                })
            } else if let Some(Dialog::StylePlayer(form)) = &self.dialog {
                form.field.and_then(|field| {
                    targets.iter().position(|target| {
                        *target == Some(Command::Player(PlayerCommand::Field(field)))
                    })
                })
            } else if let Some(Dialog::WaveProperties(form)) = &self.dialog {
                form.field.and_then(|(field, column)| {
                    targets.iter().position(|target| {
                        *target
                            == Some(Command::WaveProperty(WavePropertyCommand::Field(
                                field, column,
                            )))
                    })
                })
            } else if let Some(Dialog::NoteColour(form)) = &self.dialog {
                form.field.and_then(|field| {
                    targets.iter().position(|target| {
                        *target == Some(Command::NoteColour(ColourCommand::Field(field)))
                    })
                })
            } else if let Some(field) = self.dls_editor.as_ref().and_then(|editor| editor.field) {
                targets
                    .iter()
                    .position(|target| *target == Some(Command::DlsRangeField(field)))
            } else if matches!(self.dialog, Some(Dialog::BandChannels(_))) {
                targets
                    .iter()
                    .position(|target| *target == Some(Command::BandChannelInput))
            } else if let Some(Dialog::NoteBatch(form)) = &self.dialog {
                form.field.and_then(|field| {
                    targets
                        .iter()
                        .position(|target| *target == Some(Command::NoteBatchField(field)))
                })
            } else if let Some(field) = self.start_field {
                targets
                    .iter()
                    .position(|target| *target == Some(Command::StartField(field)))
            } else if self.workspace.properties_page == PropertiesPage::Loop
                && self.curve_for_properties().is_none()
            {
                self.loop_field.and_then(|field| {
                    targets
                        .iter()
                        .position(|target| *target == Some(Command::LoopField(field)))
                })
            } else {
                targets.iter().position(Option::is_none)
            }
        } else {
            self.chrome_focus
                .and_then(|command| targets.iter().position(|target| *target == Some(command)))
        };
        let index = current.map_or(if backwards { targets.len() - 1 } else { 0 }, |index| {
            if backwards {
                (index + targets.len() - 1) % targets.len()
            } else {
                (index + 1) % targets.len()
            }
        });
        if let Some(command) = targets[index] {
            if let Command::StartField(field) = command {
                self.command(Command::StartField(field));
                return;
            }
            if let Command::LoopField(field) = command {
                self.command(Command::LoopField(field));
                return;
            }
            if let Command::TempoField(field) = command {
                self.select_tempo_field(field);
            } else if let Command::AudioRangeField(field) = command {
                self.select_audio_range_field(field);
            } else if let Command::NoteBatchField(field) = command {
                self.select_note_batch_field(field);
            } else if command == Command::BandChannelInput {
                self.focus_band_channel_input();
            } else if let Command::DlsRangeField(field) = command {
                self.select_dls_range_field(field);
            } else if let Command::CurveField(field) = command {
                self.command(Command::CurveField(field));
            } else {
                self.focus_chrome(command);
            }
        } else {
            self.focus(NAME);
        }
    }

    fn edit_key(&mut self, event: KeyEvent) {
        if self.composition.is_some() {
            return;
        }
        match event.logical_key.as_ref() {
            Key::Named(NamedKey::ArrowUp | NamedKey::ArrowDown)
                if matches!(self.dialog, Some(Dialog::NoteBatch(_))) =>
            {
                if let Some(Dialog::NoteBatch(form)) = &self.dialog
                    && let Some(field) = form.field
                {
                    self.step_note_batch_field(
                        field,
                        event.logical_key == Key::Named(NamedKey::ArrowUp),
                    );
                }
                return;
            }
            Key::Named(NamedKey::ArrowUp | NamedKey::ArrowDown)
                if matches!(self.dialog, Some(Dialog::SegmentLength(_))) =>
            {
                let up = event.logical_key == Key::Named(NamedKey::ArrowUp);
                if let Some(Dialog::SegmentLength(form)) = &self.dialog {
                    self.step_length_field(form.field, up);
                }
                return;
            }
            Key::Named(NamedKey::ArrowUp | NamedKey::ArrowDown)
                if self.dialog.is_none() && self.start_field.is_some() =>
            {
                let field = self.start_field.unwrap();
                let up = event.logical_key == Key::Named(NamedKey::ArrowUp);
                let input = self.editor.text().to_string();
                if let Err(error) =
                    self.edit_start_field(field, Some(&input), if up { 1 } else { -1 })
                {
                    self.report(Err(error), "");
                }
                return;
            }
            Key::Named(NamedKey::Enter) => {
                if matches!(self.dialog, Some(Dialog::Parameter(_))) {
                    if let Err(error) = self.commit_parameter_field() {
                        self.report(Err(error), "");
                    }
                    return;
                }
                if matches!(self.dialog, Some(Dialog::ScriptSource(_))) {
                    if self.modifiers.super_key() || self.modifiers.control_key() {
                        self.command(Command::Script(ScriptCommand::ApplySource));
                    } else {
                        self.insert_draft_text("\n", None);
                    }
                    return;
                }
                if matches!(self.dialog, Some(Dialog::Timed(_))) {
                    if let Err(error) = self.commit_timed_field() {
                        self.report(Err(error), "");
                    }
                    return;
                }
                if matches!(self.dialog, Some(Dialog::Harmony(_))) {
                    self.commit_chord_name();
                    return;
                }
                if matches!(self.dialog, Some(Dialog::StylePlayer(_))) {
                    self.commit_player_field();
                    return;
                }
                if matches!(self.dialog, Some(Dialog::Plugins(_))) {
                    self.commit_plugin_channel();
                    return;
                }
                if matches!(self.dialog, Some(Dialog::Performance(_))) {
                    self.commit_performance_number();
                    return;
                }
                if matches!(self.dialog, Some(Dialog::Help(_))) {
                    self.help_open_search_result();
                    return;
                }
                if matches!(self.dialog, Some(Dialog::NoteColour(_))) {
                    self.commit_colour_field();
                    return;
                }
                if matches!(self.dialog, Some(Dialog::WaveProperties(_))) {
                    self.commit_wave_property();
                    return;
                }
                if matches!(self.dialog, Some(Dialog::WaveStreaming(_))) {
                    self.command(Command::WaveStreaming(WaveStreamingCommand::Apply));
                    return;
                }
                if matches!(self.dialog, Some(Dialog::BandChannels(_))) {
                    self.add_band_channel();
                    return;
                }
                if matches!(
                    self.dialog,
                    Some(
                        Dialog::Tempo(_)
                            | Dialog::Meter(_)
                            | Dialog::Controller(_)
                            | Dialog::AudioRange(_)
                            | Dialog::SegmentLength(_)
                            | Dialog::NoteBatch(_)
                            | Dialog::BandChannels(_)
                    )
                ) {
                    self.command(Command::Answer(Answer::Ok));
                    return;
                }
                if let Some(Dialog::Input(kind)) = self.dialog {
                    if let Err(error) = self.submit_input(kind) {
                        self.report(Err(error), "");
                    }
                    return;
                }
                let result = self.commit_property_field();
                if result.is_err() {
                    let _ = self.load_property_field();
                }
                self.focus(TIMELINE);
                self.report(result, "Properties updated");
                return;
            }
            Key::Named(NamedKey::Escape) => {
                if let Some(Dialog::Parameter(form)) = &mut self.dialog {
                    form.field = None;
                    form.notice = None;
                    self.focus(TIMELINE);
                    return;
                }
                if matches!(self.dialog, Some(Dialog::ScriptSource(_))) {
                    self.command(Command::Script(ScriptCommand::CancelSource));
                    return;
                }
                if let Some(Dialog::Timed(form)) = &mut self.dialog {
                    form.field = None;
                    form.notice = None;
                    self.focus(TIMELINE);
                    return;
                }
                if let Some(Dialog::Harmony(form)) = &mut self.dialog {
                    form.notice = None;
                    form.name_editing = false;
                    self.focus(TIMELINE);
                    return;
                }
                if let Some(Dialog::StylePlayer(form)) = &mut self.dialog {
                    form.field = None;
                    form.notice = None;
                    self.focus(TIMELINE);
                    return;
                }
                if matches!(self.dialog, Some(Dialog::Plugins(_))) {
                    self.command(Command::Plugin(PluginCommand::Close));
                    return;
                }
                if matches!(self.dialog, Some(Dialog::Performance(_))) {
                    self.command(Command::Performance(PerformanceCommand::Cancel));
                    return;
                }
                if matches!(self.dialog, Some(Dialog::NoteColour(_))) {
                    self.command(Command::NoteColour(ColourCommand::Cancel));
                    return;
                }
                if let Some(Dialog::WaveProperties(form)) = &mut self.dialog {
                    form.field = None;
                    form.notice = None;
                    self.focus(TIMELINE);
                    return;
                }
                if matches!(self.dialog, Some(Dialog::WaveStreaming(_))) {
                    self.command(Command::WaveStreaming(WaveStreamingCommand::Cancel));
                    return;
                }
                if let Some(editor) = &mut self.dls_editor
                    && editor.field.take().is_some()
                {
                    self.focus(TIMELINE);
                    return;
                }
                if let Some(Dialog::Meter(form)) = &mut self.dialog
                    && form.options.take().is_some()
                {
                    return;
                }
                if matches!(
                    self.dialog,
                    Some(
                        Dialog::Input(_)
                            | Dialog::Tempo(_)
                            | Dialog::Meter(_)
                            | Dialog::Controller(_)
                            | Dialog::AudioRange(_)
                            | Dialog::SegmentLength(_)
                            | Dialog::NoteBatch(_)
                            | Dialog::BandChannels(_)
                    )
                ) {
                    if let Err(error) = self.dismiss_dialog() {
                        self.report(Err(error), "");
                    }
                } else {
                    let _ = self.load_property_field();
                    self.focus(TIMELINE);
                }
                return;
            }
            Key::Named(NamedKey::Tab)
                if matches!(self.dialog, Some(Dialog::ScriptSource(_)))
                    && !self.modifiers.shift_key()
                    && !self.modifiers.control_key()
                    && !self.modifiers.super_key() =>
            {
                self.insert_draft_text("\t", None);
                return;
            }
            Key::Named(NamedKey::Tab) => {
                self.cycle_focus(self.modifiers.shift_key());
                return;
            }
            _ => {}
        }
        let command = self.modifiers.super_key() || self.modifiers.control_key();
        let extend_selection = self.modifiers.shift_key();
        let key = event.logical_key.as_ref();
        if self.script_navigation(&key, command, extend_selection) {
            return;
        }
        if command
            && let Some(action) = match key {
                Key::Character("a" | "A") => Some(TextCommand::SelectAll),
                Key::Character("c" | "C") => Some(TextCommand::Copy),
                Key::Character("x" | "X") => Some(TextCommand::Cut),
                Key::Character("v" | "V") => Some(TextCommand::Paste),
                Key::Character("z" | "Z") if !extend_selection => Some(TextCommand::Undo),
                Key::Character("y" | "Y" | "z" | "Z") => Some(TextCommand::Redo),
                _ => None,
            }
        {
            self.perform_text_action(action);
            return;
        }
        match key {
            Key::Named(NamedKey::Backspace | NamedKey::Delete) => {
                self.follow_script_caret();
                let (fonts, layouts) = (&mut self.fonts, &mut self.layouts);
                let backspace = key == Key::Named(NamedKey::Backspace);
                let group = if backspace { EditGroup::Backspace } else { EditGroup::Delete };
                self.editor.edit(Some(group), |editor| {
                    let mut driver = editor.driver(fonts, layouts);
                    if backspace {
                        driver.backdelete();
                    } else {
                        driver.delete();
                    }
                });
            }
            Key::Named(NamedKey::ArrowLeft | NamedKey::ArrowRight) => {
                self.follow_script_caret();
                self.editor.break_group();
                let mut driver = self.editor.driver(&mut self.fonts, &mut self.layouts);
                let left = key == Key::Named(NamedKey::ArrowLeft);
                match (left, extend_selection) {
                    (true, true) => driver.select_left(),
                    (false, true) => driver.select_right(),
                    (true, false) => driver.move_left(),
                    (false, false) => driver.move_right(),
                }
            }
            _ if !command => {
                if let Some(text) = event
                    .text
                    .filter(|text| text.chars().all(|ch| !ch.is_control()))
                {
                    self.insert_draft_text(&text, Some(EditGroup::Typing));
                }
            }
            _ => {}
        }
    }

    fn cancel_composition(&mut self) {
        restore_composition(
            &mut self.editor,
            &mut self.composition,
            &mut self.fonts,
            &mut self.layouts,
        );
    }

    fn ime(&mut self, event: Ime) {
        if self.trace_ime {
            let description = match &event {
                Ime::Enabled => "enabled",
                Ime::Disabled => "disabled",
                Ime::Preedit(text, _) if text.is_empty() => "cleared preedit",
                Ime::Preedit(_, _) => "preedit",
                Ime::Commit(_) => "commit",
            };
            eprintln!("IME: {description}, name focus: {}", self.focus == NAME);
        }
        if self.focus != NAME || self.text_menu.is_some() {
            return;
        }
        if matches!(event, Ime::Preedit(..) | Ime::Commit(_)) {
            self.follow_script_caret();
        }
        if let Ime::Commit(text) = event {
            self.cancel_composition();
            self.insert_draft_text(&text, None);
            return;
        }
        update_composition(
            &mut self.editor,
            &mut self.composition,
            &mut self.fonts,
            &mut self.layouts,
            event,
        );
    }

    fn check_audio_output(&mut self) {
        if let Some(output) = &self.cpal
            && let Some(fault) = output.fault()
        {
            self.status = format!("{fault} · {} · Play to retry", output.description);
            self.cpal = None;
            self.session.close_external_output();
        } else if self.juce_configured
            && self
                .session
                .audio_status()
                .is_ok_and(|status| !status.ready)
        {
            self.status = self.output_error("JUCE output unavailable · Play to retry");
            self.juce_configured = false;
            let _ = self.session.stop();
        } else {
            return;
        }
        self.playing = false;
        self.pending_start = None;
        self.pending_stop = None;
        self.workspace.sounding = None;
        self.window.request_redraw();
    }

    fn output_error(&self, error: &str) -> String {
        match &self.output_device {
            Some(device) => format!("{device} · {error}"),
            None => error.to_owned(),
        }
    }

    fn write_frame_profile(&mut self) -> Result<(), String> {
        let Some(profile) = &self.frame_profile else {
            return Ok(());
        };
        let mut output = BufWriter::new(
            std::fs::File::create(&profile.destination).map_err(|error| error.to_string())?,
        );
        let draw = self.drawing.label();
        let audio = if self.use_cpal { "CPAL" } else { "JUCE" };
        let status = self.session.audio_status()?;
        let histogram = self.session.callback_timing();
        let write = |output: &mut BufWriter<std::fs::File>| -> std::io::Result<()> {
            writeln!(
                output,
                "# drawing={draw} audio={audio} scale={} status={status:?}",
                self.window.scale_factor()
            )?;
            writeln!(
                output,
                "# callback bucket width in microseconds: 100, final bucket includes all larger durations"
            )?;
            writeln!(output, "# callback histogram: {histogram:?}")?;
            for doc in self.workspace.documents.iter().filter(|doc| doc.segment) {
                writeln!(output, "# segment {} {:?}", doc.id, doc.name)?;
            }
            if let Some(device) = &self.cpal {
                writeln!(
                    output,
                    "# CPAL stream: {} · {}",
                    device.description,
                    device.metrics()
                )?;
            }
            writeln!(
                output,
                "elapsed_us,interval_us,draw_us,playing,start_tick,pixels_per_beat,playhead_tick,secondary_waiting,secondary_active,sounding_document,secondary_stopping,current_tempo,control_secondary,preview_tick,preview_length,preview_playing,motif_preview_playing"
            )?;
            for frame in &profile.frames {
                writeln!(
                    output,
                    "{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}",
                    frame.elapsed_us,
                    frame.interval_us,
                    frame.draw_us,
                    frame.playing,
                    frame.start_tick,
                    frame.pixels_per_beat,
                    frame.playhead,
                    frame.secondary_waiting,
                    frame.secondary_active,
                    frame.sounding_document,
                    frame.secondary_stopping,
                    frame.current_tempo,
                    frame.control_secondary,
                    frame.preview.tick,
                    frame.preview.length,
                    frame.preview.playing,
                    frame.preview.motif_playing
                )?;
            }
            output.flush()
        };
        write(&mut output).map_err(|error| error.to_string())
    }

    fn update_accessibility(&mut self) {
        let scale = self.window.scale_factor();
        let target_bounds = |rect: Rect| {
            accesskit::Rect::new(
                rect.x0 * scale,
                rect.y0 * scale,
                rect.x1 * scale,
                rect.y1 * scale,
            )
        };
        let mut nodes = Vec::new();
        let mut message_rows = Vec::new();
        let mut focus = NodeId(0);
        let text_popup = self.text_menu_in(self.window.id());
        let active = self.dialog.is_none() && self.menu.is_none() && !text_popup;
        if self.field_available()
            && !self.field_window_floating()
            && self.menu.is_none()
            && !text_popup
            && self.start_field.is_none()
            && !(self.dialog.is_none()
                && self.workspace.properties_page == PropertiesPage::Loop
                && self.curve_for_properties().is_none())
            && let Some(rect) = self.drawn_text_field
            && !self.controls.iter().any(|control| {
                control.bounds == rect && control.command.is_text_field()
            })
        {
            let id = NodeId(NAME as u64 + 1);
            let mut node = Node::new(if matches!(self.dialog, Some(Dialog::ScriptSource(_))) {
                Role::MultilineTextInput
            } else {
                Role::TextInput
            });
            let (label, _) = self.field();
            node.set_label(label);
            node.set_value(self.editor.text().to_string());
            node.set_bounds(target_bounds(rect));
            node.add_action(Action::Focus);
            if self.focus == NAME {
                focus = id;
            }
            nodes.push((id, node));
        }
        if self.has_document && active {
            let id = NodeId(TIMELINE as u64 + 1);
            let mut node = Node::new(Role::Group);
            node.set_label(format!(
                "{} Timeline",
                self.workspace.name(self.workspace.active)
            ));
            node.set_bounds(target_bounds(self.sections.timeline));
            node.add_action(Action::Focus);
            if self.focus == TIMELINE && self.chrome_focus.is_none() {
                focus = id;
            }
            nodes.push((id, node));
        }
        for (index, control) in self.controls.iter().enumerate() {
            let id = if let Command::Script(ScriptCommand::MessageRow(sequence)) = control.command {
                if !active {
                    continue;
                }
                let id = message_row_id(sequence);
                message_rows.push(id);
                id
            } else {
                NodeId((STATUS + 2 + index) as u64)
            };
            let role = match control.command {
                Command::SelectTree(_) | Command::ToggleTree => Role::TreeItem,
                Command::Application(
                    ApplicationCommand::Page(_) | ApplicationCommand::Language(_),
                ) => Role::ListBoxOption,
                Command::Application(ApplicationCommand::LanguageMenu) => Role::ComboBox,
                Command::Application(ApplicationCommand::Reopen) => Role::CheckBox,
                Command::Parameter(ParamCommand::TargetMode(_)) => Role::RadioButton,
                Command::Parameter(ParamCommand::StartFromCurrent | ParamCommand::NeutralValue) => {
                    Role::CheckBox
                }
                Command::Parameter(ParamCommand::TrackFlag(_))
                    if control.widget == Widget::Radio =>
                {
                    Role::RadioButton
                }
                Command::Parameter(ParamCommand::TrackFlag(_)) => Role::CheckBox,
                Command::Parameter(ParamCommand::TrackPage(_)) => Role::Tab,
                Command::Parameter(ParamCommand::TrackGroupList) => Role::ComboBox,
                Command::Parameter(ParamCommand::TrackGroup(_)) => Role::ListBoxOption,
                Command::Parameter(ParamCommand::TrackObjectField(_)) => Role::TextInput,
                Command::Menu(Menu::Transport | Menu::DefaultAudioPath | Menu::ParameterChoice(_) | Menu::ParameterStartMode | Menu::ParameterShape) => Role::ComboBox,
                Command::Menu(Menu::Snap) => Role::ComboBox,
                Command::Menu(Menu::Parts(_)) => Role::ComboBox,
                Command::Menu(
                    Menu::PartBand(..) | Menu::DlsInstruments | Menu::DlsRates | Menu::DlsWaves,
                ) => Role::ComboBox,
                Command::Menu(Menu::SecondaryTarget(_) | Menu::SecondaryBoundary(_)) => {
                    Role::ComboBox
                }
                Command::Menu(_) | Command::Submenu(_) | Command::Text(_) => Role::MenuItem,
                Command::SelectTab(_) => Role::Tab,
                Command::LengthMode(_)
                | Command::NoteBatchTarget(_)
                | Command::NoteBatchLimit(_)
                | Command::NoteBatchPercent(_) => Role::RadioButton,
                Command::BoundaryModes => Role::ComboBox,
                Command::AuditionModes => Role::ComboBox,
                Command::AuditionMode(_) => Role::ListBoxOption,
                Command::AuditionEntry(_)
                | Command::AuditionCutOff(_)
                | Command::AuditionPrepare(_) => Role::RadioButton,
                Command::BoundaryMode(_) => Role::ListBoxOption,
                Command::BoundaryValidStart(_)
                | Command::BoundaryTiming(_)
                | Command::BoundaryCutOff(_) => Role::RadioButton,
                Command::LengthPickup
                | Command::LoopInfinite
                | Command::LoopClock
                | Command::ExtendPrimaryMeter
                | Command::BoundaryMarker
                | Command::BoundaryDefaults
                | Command::AuditionMarker
                | Command::AuditionControlling
                | Command::NoteBatchChange(_)
                | Command::UseEmbeddedAudioPath => Role::CheckBox,
                Command::TrackChoice(_) => Role::ListBoxOption,
                Command::ChooseController(_) => Role::ListBoxOption,
                Command::ControllerPopup => Role::ComboBox,
                Command::TransitionOptions(_) => Role::ComboBox,
                Command::ChooseTransition(..) => Role::ListBoxOption,
                Command::AudioRangeRates => Role::ComboBox,
                Command::ChooseAudioRate(_) => Role::ListBoxOption,
                Command::NoteBatchDivisions => Role::ComboBox,
                Command::NoteBatchDivision(_) => Role::ListBoxOption,
                Command::BandRow(_) | Command::BandChannelSelect(_) => Role::ListBoxOption,
                Command::DlsCollections => Role::ComboBox,
                Command::Harmony(HarmonyCommand::Level(_)) => Role::Tab,
                Command::Player(PlayerCommand::Intro | PlayerCommand::Ending) => Role::CheckBox,
                Command::NoteColour(ColourCommand::Basic(_) | ColourCommand::Custom(_)) => {
                    Role::ListBoxOption
                }
                Command::NoteColour(ColourCommand::Channel(_)) => Role::Slider,
                Command::WaveProperty(WavePropertyCommand::Slider(_)) => Role::Slider,
                Command::WaveProperty(WavePropertyCommand::Page(_)) => Role::Tab,
                Command::WaveProperty(
                    WavePropertyCommand::Variation(_)
                    | WavePropertyCommand::Flag(_)
                    | WavePropertyCommand::Loop
                    | WavePropertyCommand::LockLength
                    | WavePropertyCommand::LockLoopLength
                    | WavePropertyCommand::LockEnd,
                ) => Role::CheckBox,
                Command::DlsRegion(_) => Role::ListBoxOption,
                Command::DlsCollection(_) | Command::DlsInstrument(_) => Role::ListBoxOption,
                Command::Script(ScriptCommand::MessageRow(_)) => Role::ListBoxOption,
                Command::MeterOptions(_) => Role::ComboBox,
                command if command.is_text_field() => Role::TextInput,
                _ if control.widget == Widget::Row && self.menu.is_some() => Role::MenuItem,
                _ => Role::Button,
            };
            let mut node = Node::new(role);
            if role == Role::TextInput {
                if self.focus == NAME && self.drawn_text_field == Some(control.bounds) {
                    focus = id;
                    node.set_value(self.editor.text().to_string());
                } else {
                    node.set_value(&control.label);
                }
            }
            let label = match control.command {
                Command::Close(id) => format!("Close {}", self.workspace.name(Some(id))),
                Command::Maximize(id) => {
                    format!("Maximize or restore {}", self.workspace.name(Some(id)))
                }
                Command::Minimize(id) => format!("Minimize {}", self.workspace.name(Some(id))),
                Command::ShowProperties if control.label == "×" => "Close Properties".into(),
                Command::ZoomKeyboard(_, Zoom::In) => "Increase keyboard zoom".into(),
                Command::ZoomKeyboard(_, Zoom::Out) => "Decrease keyboard zoom".into(),
                Command::StopBoundary(boundary) => boundary.label().into(),
                Command::PlaySecondary(slot) => format!("Play Secondary {}", slot + 1),
                Command::SecondaryCount => "Number of Secondary slots".into(),
                Command::Application(ApplicationCommand::Open) => {
                    self.application_text("Settings").into()
                }
                Command::DockSecondaries => "Dock Secondary Segment Toolbar".into(),
                Command::SecondaryAudition(slot) => {
                    format!("Secondary {} Audition Options", slot + 1)
                }
                Command::StopSecondary(slot) => {
                    if self.secondary_activity(slot).stopping {
                        format!("Secondary {} stop pending", slot + 1)
                    } else {
                        format!("Stop Secondary {}", slot + 1)
                    }
                }
                Command::ChooseCapture(kind) => format!("Choose {} capture file", kind.name()),
                Command::CancelCapture(kind) => format!("Cancel {} capture", kind.name()),
                Command::Menu(Menu::DefaultAudioPath) => {
                    node.set_value(&control.label);
                    self.application_text("Default AudioPath...").trim_end_matches(['.', '…']).into()
                }
                Command::Menu(Menu::ParameterChoice(choice)) => {
                    node.set_value(&control.label);
                    choice.label().into()
                }
                Command::Menu(Menu::ParameterStartMode) => {
                    node.set_value(&control.label);
                    "Start Mode".into()
                }
                Command::Parameter(ParamCommand::TrackGroupList) => {
                    node.set_value(&control.label);
                    node.set_expanded(matches!(&self.dialog, Some(Dialog::ParameterTrack(form)) if form.group_first.is_some()));
                    "Track Group".into()
                }
                Command::Parameter(ParamCommand::TrackObjectField(label)) => {
                    node.set_read_only();
                    label.into()
                }
                Command::Menu(Menu::SecondaryTarget(slot)) => {
                    node.set_value(&control.label);
                    format!("Secondary {} Segment", slot + 1)
                }
                Command::Menu(Menu::SecondaryBoundary(slot)) => {
                    format!("Secondary {} launch boundary", slot + 1)
                }
                Command::TogglePart(id, part) => {
                    let verb = if self
                        .workspace
                        .window(id)
                        .is_some_and(|win| win.is_part_expanded(part))
                    {
                        "Collapse"
                    } else {
                        "Expand"
                    };
                    format!("{verb} Sequence Part, PChannel {}", part.channel + 1)
                }
                Command::Menu(Menu::Transport) if control.label == "▾" => {
                    "Primary Segment list".into()
                }
                Command::Menu(Menu::PartBand(_, part)) => {
                    node.set_value(&control.label);
                    format!("Band actions, PChannel {}", part.channel + 1)
                }
                Command::BandChannelInput => "PChannel to add".into(),
                Command::DlsCollections => {
                    node.set_value(&control.label);
                    node.set_expanded(
                        matches!(self.dialog, Some(Dialog::ChooseDls(ref form)) if form.popup),
                    );
                    "DLS Collections".into()
                }
                Command::Timed(TimedCommand::Field(field)) => field.label().into(),
                Command::Player(PlayerCommand::Field(field)) => field.label().into(),
                Command::WaveProperty(WavePropertyCommand::Field(field, column)) => {
                    if let Some(Dialog::WaveProperties(form)) = &self.dialog
                        && let Some(heading) =
                            column.and_then(|column| form.time_columns(field)[column])
                    {
                        format!("{} {}", field.label(), heading)
                    } else if field.loop_index().is_some() {
                        format!("Loop {} samples", field.label())
                    } else {
                        field.label().into()
                    }
                }
                Command::WaveProperty(WavePropertyCommand::Slider(field)) => {
                    if let Some((low, high)) = field.performance_range()
                        && let Some(Dialog::WaveProperties(form)) = &self.dialog
                    {
                        node.set_min_numeric_value(low as f64 / 100.0);
                        node.set_max_numeric_value(high as f64 / 100.0);
                        node.set_numeric_value(form.field_value(field) as f64 / 100.0);
                        node.set_numeric_value_step(0.01);
                        node.add_action(Action::Increment);
                        node.add_action(Action::Decrement);
                    }
                    format!("{} slider", field.label())
                }
                Command::NoteColour(ColourCommand::Field(field)) => field.label().into(),
                Command::DlsRangeField(field) => DLS_RANGE_FIELDS[field].into(),
                Command::Menu(Menu::Parts(id)) => self
                    .workspace
                    .window(id)
                    .and_then(|win| win.part())
                    .map_or_else(
                        || "Sequence Part".into(),
                        |part| format!("Sequence Part, PChannel {}", part.channel + 1),
                    ),
                Command::TempoField(field) => TEMPO_FIELDS[field].into(),
                Command::AudioRangeField(field) => RANGE_FIELDS[field].into(),
                Command::LoopField(field) => Self::loop_field_label(field).into(),
                Command::LoopClock => "Clock Time Looping".into(),
                Command::CurveField(field) => Self::curve_field_label(field).into(),
                Command::Parameter(ParamCommand::Field(field)) => match &self.dialog {
                    Some(Dialog::Parameter(form)) => form.field_label(field).into(),
                    _ => control.label.clone(),
                },
                Command::WaveStreaming(WaveStreamingCommand::Edit) => "Read-ahead (100 ns)".into(),
                Command::Harmony(HarmonyCommand::Name) => "Chord Name".into(),
                Command::StartField(field) => Self::start_field_label(field).into(),
                Command::LengthField(field) => LENGTH_FIELDS[usize::from(field)].into(),
                Command::NoteBatchField(field) => BATCH_FIELDS[field].into(),
                Command::NoteBatchDivisions => {
                    node.set_value(&control.label);
                    node.set_expanded(
                        matches!(self.dialog, Some(Dialog::NoteBatch(ref form)) if form.popup),
                    );
                    "Divide Beat into".into()
                }
                Command::NoteBatchStep(field, up) => format!(
                    "{} {}",
                    if up { "Increase" } else { "Decrease" },
                    BATCH_FIELDS[field]
                ),
                Command::MeterField(field) => METER_FIELDS[field].into(),
                Command::MeterOptions(MeterOptions::Beat) => "Beat denominator".into(),
                Command::MeterOptions(MeterOptions::Grid) => "Grid divisions list".into(),
                Command::MeterStep(true) => "Increase Beats Per Measure".into(),
                Command::MeterStep(false) => "Decrease Beats Per Measure".into(),
                Command::ToggleCc(_) => "Expand or collapse CC tracks".into(),
                Command::Script(ScriptCommand::MessageClose) => {
                    "Close Message Window".into()
                }
                _ => control.label.clone(),
            };
            node.set_label(label);
            if control.widget == Widget::MessageRow(true) {
                node.set_description("Error");
            }
            node.set_bounds(target_bounds(control.bounds));
            if control.enabled {
                node.add_action(Action::Focus);
                node.add_action(Action::Click);
            } else {
                node.set_disabled();
            }
            if matches!(role, Role::TreeItem | Role::Tab | Role::ListBoxOption) {
                node.set_selected(control.selected);
            }
            if control.command == Command::BoundaryModes {
                node.set_expanded(self.boundary_popup);
            }
            if control.command == Command::AuditionModes
                && let Some(Dialog::Audition(form)) = &self.dialog
            {
                node.set_expanded(form.popup);
            }
            if matches!(role, Role::CheckBox | Role::RadioButton) {
                node.set_toggled(if control.widget == Widget::CheckMixed {
                    accesskit::Toggled::Mixed
                } else if control.selected {
                    accesskit::Toggled::True
                } else {
                    accesskit::Toggled::False
                });
            }
            if let Command::Submenu(menu) = control.command {
                node.set_expanded(self.submenu.is_some_and(|(open, _)| open == menu));
            }
            if self.chrome_focus == Some(control.command)
                || self.text_action_focused(control.command)
                || (self.chrome_focus.is_none()
                    && matches!(control.command, Command::Button(index) if index == self.focus))
            {
                focus = id;
            }
            nodes.push((id, node));
        }
        let mut status = Node::new(Role::Status);
        status.set_label(self.status.clone());
        nodes.push((NodeId(STATUS as u64 + 1), status));
        let mut root = Node::new(Role::Window);
        root.set_label("DirectMusic Producer Rust");
        let mut children: Vec<_> = nodes.iter().map(|(id, _)| *id)
            .filter(|id| id.0 < message_row_id(0).0).collect();
        if text_popup {
            let mut menu = Node::new(Role::Menu);
            menu.set_label("Text Editing");
            menu.set_children(children[..children.len() - 1].to_vec());
            nodes.push((text_edit::TEXT_MENU_ID, menu));
            children = vec![text_edit::TEXT_MENU_ID, NodeId(STATUS as u64 + 1)];
        }
        if active && self.script_messages_visible {
            let mut list = Node::new(Role::ListBox);
            list.set_label("Messages");
            list.set_bounds(target_bounds(self.message_list_bounds()));
            list.set_children(message_rows);
            let bar = self.message_scrollbar();
            let position = self.messages.position() as f64;
            list.set_scroll_y(position);
            list.set_scroll_y_min(0.0);
            list.set_scroll_y_max(bar.maximum);
            if position > 0.0 {
                list.add_action(Action::ScrollUp);
            }
            if position < bar.maximum {
                list.add_action(Action::ScrollDown);
            }
            nodes.push((MESSAGE_LIST_ID, list));
            children.push(MESSAGE_LIST_ID);
        }
        if !text_popup && let Some(Dialog::ScriptSource(draft)) = &self.dialog {
            let viewport = self.script_source_viewport();
            for (axis, id, label, previous, next) in [
                (script::SourceAxis::Vertical, script::SCRIPT_SOURCE_SCROLL_ID, "Script Source scroll position", Action::ScrollUp, Action::ScrollDown),
                (script::SourceAxis::Horizontal, script::SCRIPT_SOURCE_HORIZONTAL_ID, "Script Source horizontal scroll position", Action::ScrollLeft, Action::ScrollRight),
            ] {
                let Some(gutter) = self.script_source_gutter(axis) else { continue; };
                let bar = draft.scrollbar(axis, gutter, viewport);
                let mut scrollbar = Node::new(Role::ScrollBar);
                scrollbar.set_label(label);
                scrollbar.set_bounds(target_bounds(gutter));
                scrollbar.set_numeric_value(draft.position(axis));
                scrollbar.set_min_numeric_value(0.0);
                scrollbar.set_max_numeric_value(bar.maximum);
                if bar.maximum > 0.0 {
                    scrollbar.add_action(Action::SetValue);
                    scrollbar.add_action(Action::Increment);
                    scrollbar.add_action(Action::Decrement);
                    scrollbar.add_action(previous);
                    scrollbar.add_action(next);
                } else {
                    scrollbar.set_disabled();
                }
                nodes.push((id, scrollbar));
                children.push(id);
            }
        }
        root.set_children(children);
        nodes.push((NodeId(0), root));
        self.access.update_if_active(|| TreeUpdate {
            nodes,
            tree: Some(TreeInfo::new(NodeId(0))),
            tree_id: TreeId::ROOT,
            focus,
        });
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn empty_preedit_before_commit_preserves_the_replacement_range() {
        let mut editor = PlainEditor::new(13.0);
        let mut fonts = FontContext::new();
        let mut layouts = LayoutContext::new();
        let mut composition = None;
        editor.set_text("前🙂後");
        editor
            .driver(&mut fonts, &mut layouts)
            .select_byte_range(3, 7);
        for event in [
            Ime::Preedit("にほんご".into(), Some((12, 12))),
            Ime::Preedit(String::new(), None),
            Ime::Commit("日本語".into()),
        ] {
            update_composition(
                &mut editor,
                &mut composition,
                &mut fonts,
                &mut layouts,
                event,
            );
        }
        assert_eq!(editor.text().to_string(), "前日本語後");
        assert!(composition.is_none());
    }

    #[test]
    fn disabled_ime_restores_multibyte_selection_and_text() {
        let mut editor = PlainEditor::new(13.0);
        let mut fonts = FontContext::new();
        let mut layouts = LayoutContext::new();
        let mut composition = None;
        editor.set_text("前🙂後");
        editor
            .driver(&mut fonts, &mut layouts)
            .select_byte_range(3, 7);
        for event in [Ime::Preedit("仮名".into(), Some((6, 6))), Ime::Disabled] {
            update_composition(
                &mut editor,
                &mut composition,
                &mut fonts,
                &mut layouts,
                event,
            );
        }
        assert_eq!(editor.text().to_string(), "前🙂後");
        assert_eq!(editor.raw_selection().text_range(), 3..7);
        assert!(composition.is_none());
    }
}
