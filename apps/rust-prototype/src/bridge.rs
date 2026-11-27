use std::ffi::{CStr, CString, c_char};
use std::marker::PhantomData;
use std::os::unix::ffi::{OsStrExt, OsStringExt};
use std::path::{Path, PathBuf};
use std::ptr::NonNull;
use std::rc::Rc;

#[cfg(test)]
mod tests {
    use super::Session;

    #[test]
    fn properties_and_history_resolve_their_own_segment() {
        let mut session = Session::new().unwrap();
        session.new_project("Close Study").unwrap();
        let alpha = session.new_segment("Alpha").unwrap();
        let bravo = session.new_segment("Bravo").unwrap();
        session.activate_document(Some(alpha), true).unwrap();
        session.set_document_field(bravo, true, "日本語").unwrap();
        assert_eq!(session.active_document(), alpha);
        assert_eq!(session.subject(bravo).unwrap(), "日本語");
        assert_eq!(session.subject(alpha).unwrap(), "");
        assert!(session.undo().is_err());
        session.activate_document(Some(bravo), true).unwrap();
        session.undo().unwrap();
        assert_eq!(session.subject(bravo).unwrap(), "");
        session.redo().unwrap();
        assert_eq!(session.subject(bravo).unwrap(), "日本語");
        session.discard_document(bravo).unwrap();
        assert!(session.activate_document(Some(bravo), false).is_err());
        assert_eq!(session.documents().unwrap()[0].id, alpha);
    }
}

#[repr(C)]
struct NativePrototype {
    _private: [u8; 0],
}

#[repr(C)]
struct NativeExternalOutput {
    _private: [u8; 0],
}

pub type DocumentId = u64;

mod extensions;
pub use extensions::*;
mod audio_paths;
pub use audio_paths::*;

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct SegmentLoop {
    pub music: [i64; 8],
    pub clock: [u64; 2],
    pub save_serial: u64,
    pub repeats: u32,
    pub clock_enabled: bool,
}

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct SegmentTiming {
    pub start: [i64; 4],
    pub initial_tempo: f64,
    pub measures: u32,
    pub meter_group: u32,
    pub length_ms: u64,
    pub extension_bars: i32,
    pub clock_length: bool,
    pub extend_primary_meter: bool,
    pub has_audio_path: bool,
    pub new_audio_path_instance: bool,
    pub display_pickup: bool,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct SegmentLength {
    pub measures: u32,
    pub extension_bars: i32,
    pub length_ms: u64,
    pub display_pickup: i8,
    pub clock_length: bool,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct SegmentBoundary {
    pub mode_flags: u32,
    pub mode: i32,
    pub valid_start: i32,
    pub cut_off: i32,
    pub align: bool,
    pub marker: bool,
    pub after_prepare: bool,
    pub use_default: bool,
    pub mode_editable: bool,
    pub marker_editable: bool,
    pub valid_start_editable: bool,
}

#[repr(C)]
struct NativeDocumentInfo {
    id: DocumentId,
    name: *const c_char,
    path: *const c_char,
    segment: bool,
    dirty: bool,
    can_undo: bool,
    can_redo: bool,
    kind: u8,
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativeProjectIssue {
    reference: u64,
    path: *const c_char,
    issue: *const c_char,
}

#[derive(Clone)]
pub struct ProjectIssue {
    pub reference: u64,
    pub path: String,
    pub issue: String,
}

#[derive(Clone, Debug)]
pub struct DocumentInfo {
    pub id: DocumentId,
    pub name: String,
    pub path: PathBuf,
    pub segment: bool,
    pub dirty: bool,
    pub can_undo: bool,
    pub can_redo: bool,
    pub kind: DocumentKind,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DocumentKind {
    Segment,
    Style,
    Band,
    Dls,
    Wave,
    ChordMap,
    AudioPath,
    Script,
    Container,
    ToolGraph,
    Unknown,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(u8)]
pub enum AudioPathPreset {
    Disabled = 1,
    Dry3d,
    Mono,
    Stereo,
    #[default]
    StereoReverb,
}

impl AudioPathPreset {
    pub const ALL: [Self; 5] = [Self::Disabled, Self::Dry3d, Self::Mono, Self::Stereo, Self::StereoReverb];

    pub fn label(self) -> &'static str {
        match self {
            Self::Disabled => "No Default Audiopath",
            Self::Dry3d => "Standard 3D (Dry)",
            Self::Mono => "Standard Mono",
            Self::Stereo => "Standard Stereo",
            Self::StereoReverb => "Standard Stereo & Reverb",
        }
    }
}

impl From<u8> for DocumentKind {
    fn from(kind: u8) -> Self {
        match kind {
            1 => Self::Segment,
            2 => Self::Style,
            3 => Self::Band,
            4 => Self::Dls,
            5 => Self::Wave,
            6 => Self::ChordMap,
            7 => Self::AudioPath,
            8 => Self::Script,
            9 => Self::Container,
            10 => Self::ToolGraph,
            _ => Self::Unknown,
        }
    }
}

impl DocumentInfo {
    pub fn label(&self) -> String {
        if self
            .path
            .file_stem()
            .is_some_and(|stem| stem != self.name.as_str())
            && let Some(file) = self.path.file_name()
        {
            return format!("{} ({})", file.to_string_lossy(), self.name);
        }
        self.name.clone()
    }
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(C)]
pub struct Note {
    pub tick: i64,
    pub length: i64,
    pub track: u64,
    pub index: u64,
    pub channel: u32,
    pub pitch: u8,
    pub velocity: u8,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(C)]
pub struct BandAddress {
    pub track: u64,
    pub event: u64,
    pub scope: u8,
}

#[derive(Clone)]
pub struct BandEvent {
    pub address: BandAddress,
    pub logical: i64,
    pub physical: i64,
    pub groups: u32,
    pub name: String,
    pub instruments: Vec<BandInstrument>,
}

#[derive(Default)]
#[repr(C)]
struct NativeBandEvent {
    address: BandAddress,
    logical: i64,
    physical: i64,
    groups: u32,
    name: *const c_char,
}

#[derive(Clone)]
pub struct BandInstrument {
    pub patch: u32,
    pub pchannel: u32,
    pub flags: u32,
    pub priority: u32,
    pub keys: [u32; 4],
    pub transpose: i16,
    pub pan: u8,
    pub volume: u8,
    pub name: String,
}

#[derive(Default)]
#[repr(C)]
struct NativeBandInstrument {
    patch: u32,
    pchannel: u32,
    flags: u32,
    priority: u32,
    keys: [u32; 4],
    transpose: i16,
    pan: u8,
    volume: u8,
    name: *const c_char,
}

#[derive(Default)]
#[repr(C)]
struct NativeDlsInstrument {
    index: u64,
    bank: u32,
    program: u32,
    name: *const c_char,
}

#[derive(Clone)]
pub struct DlsInstrument {
    pub index: u64,
    pub bank: u32,
    pub program: u32,
    pub name: String,
}

#[derive(Default)]
#[repr(C)]
struct NativeDlsRegion {
    index: u64,
    wave: u64,
    condition: u32,
    loop_start: u32,
    loop_length: u32,
    key_low: u16,
    key_high: u16,
    velocity_low: u16,
    velocity_high: u16,
    unity_note: u16,
    options: u16,
    key_group: u16,
    wave_name: *const c_char,
}

#[derive(Clone)]
pub struct DlsRegion {
    pub index: u64,
    pub condition: u32,
    pub loop_frames: [u32; 2],
    pub wave: u64,
    pub keys: [u16; 2],
    pub velocity: [u16; 2],
    pub unity_note: u16,
    pub options: u16,
    pub key_group: u16,
    pub wave_name: String,
}

#[derive(Default, Clone, Copy)]
#[repr(C)]
pub struct WaveInfo {
    pub frames: u64,
    pub sample_rate: u32,
    pub loop_start: u32,
    pub loop_length: u32,
    pub channels: u16,
    pub bits: u16,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(C)]
pub struct WaveStreaming {
    pub read_ahead: i64,
    pub streaming: bool,
    pub no_preroll: bool,
}

#[derive(Default, Clone, Copy)]
#[repr(C)]
pub struct WavePoint {
    pub left_low: f32,
    pub left_high: f32,
    pub right_low: f32,
    pub right_high: f32,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct WaveSource {
    pub id: DocumentId,
    pub pool: Option<u64>,
}

impl WaveSource {
    fn pool_index(&self) -> *const u64 {
        self.pool
            .as_ref()
            .map_or(std::ptr::null(), std::ptr::from_ref)
    }
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(C)]
pub struct WavePartAddress {
    pub track: u64,
    pub part: u64,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(C)]
pub struct WaveAddress {
    pub part: WavePartAddress,
    pub item: u64,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct WaveAudition {
    pub part: WavePartAddress,
    pub visible_variations: u32,
}

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct WavePart {
    pub address: WavePartAddress,
    pub pchannel: u32,
    pub variations: u32,
    pub layers: u32,
    pub clock_time: bool,
    pub visible_variations: u32,
}

#[derive(Clone, Copy, Default, PartialEq, Eq)]
#[repr(C)]
pub struct WaveItemSettings {
    pub source: DocumentId,
    pub start: i64,
    pub duration: i64,
    pub offset: i64,
    pub logical: i32,
    pub volume: i32,
    pub pitch: i32,
    pub loop_start: u32,
    pub loop_end: u32,
    pub variations: u32,
    pub part_variations: u32,
    pub flags: u32,
    pub volume_range: u16,
    pub pitch_range: u16,
    pub clock_time: bool,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct WaveEvent {
    pub address: WaveAddress,
    pub start_tick: i64,
    pub end_tick: i64,
    pub layer: u32,
    pub variations: u32,
    name: [c_char; 256],
}

impl WaveEvent {
    pub fn name(&self) -> std::borrow::Cow<'_, str> {
        unsafe { CStr::from_ptr(self.name.as_ptr()) }.to_string_lossy()
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(C)]
pub struct StyleSource {
    pub document: DocumentId,
    pub embedded_track: u64,
}

impl StyleSource {
    pub fn standalone(document: DocumentId) -> Self {
        Self {
            document,
            embedded_track: u64::MAX,
        }
    }
    pub fn embedded(self) -> bool {
        self.embedded_track != u64::MAX
    }
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct StylePattern {
    pub index: u64,
    pub measures: u32,
    pub groove_low: u32,
    pub groove_high: u32,
    pub parts: u32,
    pub motif: bool,
    name: [c_char; 256],
}

impl StylePattern {
    pub fn name(&self) -> std::borrow::Cow<'_, str> {
        unsafe { CStr::from_ptr(self.name.as_ptr()) }.to_string_lossy()
    }
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct StylePart {
    pub reference: u64,
    pub part: u64,
    pub pchannel: u32,
    pub measures: u32,
    pub beats: u32,
    pub denominator: u32,
    pub grids: u32,
    pub unselected_colour: u32,
    pub selected_colour: u32,
    pub choices: [u32; 32],
    pub identity: [u8; 16],
    pub shared: bool,
    name: [c_char; 256],
}

impl StylePart {
    pub fn name(&self) -> std::borrow::Cow<'_, str> {
        unsafe { CStr::from_ptr(self.name.as_ptr()) }.to_string_lossy()
    }
}

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct StyleDisplay {
    pub unselected_colour: u32,
    pub selected_colour: u32,
    pub variations: u32,
}

#[derive(Clone, Copy, PartialEq, Eq, Default)]
#[repr(C)]
pub struct StyleNote {
    pub index: u64,
    pub tick: i64,
    pub duration: i32,
    pub variations: u32,
    pub pitch: u8,
    pub velocity: u8,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct StyleBand {
    pub index: u64,
    name: [c_char; 256],
}

impl StyleBand {
    pub fn name(&self) -> std::borrow::Cow<'_, str> {
        unsafe { CStr::from_ptr(self.name.as_ptr()) }.to_string_lossy()
    }
}

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct MotifTiming {
    pub start: i64,
    pub loop_start: i64,
    pub loop_end: i64,
    pub repeats: u32,
    pub resolution: u32,
}

#[derive(Clone, Copy, Default, PartialEq, Eq)]
#[repr(C)]
pub struct StylePlayerSettings {
    pub style: DocumentId,
    pub chord_map: DocumentId,
    pub harmony: DocumentId,
    pub output: DocumentId,
    pub band: u64,
    pub motif: u64,
    pub seed: u32,
    pub measures: u16,
    pub motif_measure: u16,
    pub shape: u8,
    pub activity: u8,
    pub variation: u8,
    pub intro: bool,
    pub ending: bool,
}

#[derive(Clone, Copy, Default, PartialEq, Eq)]
#[repr(C)]
pub struct StylePlayerPreview {
    pub tick: i64,
    pub length: i64,
    pub playing: bool,
    pub motif_playing: bool,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum HarmonyKind {
    Chord,
    Signpost,
    Map,
    Style,
}

impl HarmonyKind {
    pub fn label(self) -> &'static str {
        match self {
            Self::Chord => "Chord",
            Self::Signpost => "Signpost",
            Self::Map => "ChordMap",
            Self::Style => "Style",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(C)]
pub struct HarmonyTrack {
    pub index: u64,
    pub kind: HarmonyKind,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct HarmonyEvent {
    pub index: u64,
    pub time: i64,
    pub mask: u32,
    name: [c_char; 256],
}

impl HarmonyEvent {
    pub fn name(&self) -> std::borrow::Cow<'_, str> {
        unsafe { CStr::from_ptr(self.name.as_ptr()) }.to_string_lossy()
    }
}

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct SubChord {
    pub chord: u32,
    pub scale: u32,
    pub inversions: u32,
    pub levels: u32,
    pub root: u8,
    pub scale_root: u8,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct ChordMapNode {
    pub id: u16,
    pub flags: u32,
    pub x: i32,
    pub y: i32,
    pub positioned: bool,
    name: [c_char; 256],
}

impl ChordMapNode {
    pub fn name(&self) -> std::borrow::Cow<'_, str> {
        unsafe { CStr::from_ptr(self.name.as_ptr()) }.to_string_lossy()
    }
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct ChordMapEdge {
    pub target: u16,
    pub weight: u16,
    pub min_beats: u16,
    pub max_beats: u16,
    pub flags: u32,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum TimedKind {
    Command,
    Lyric,
    Marker,
    Mute,
    Trigger,
    Script,
}

impl TimedKind {
    pub fn label(self) -> &'static str {
        match self {
            Self::Command => "Groove",
            Self::Lyric => "Lyric",
            Self::Marker => "Marker",
            Self::Mute => "Mute",
            Self::Trigger => "Segment/Motif Trigger",
            Self::Script => "Script Routine",
        }
    }
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativeTimedTrack {
    index: u64,
    kind: u8,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(C)]
pub struct TimedTrack {
    pub index: u64,
    pub kind: TimedKind,
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativeTimedEvent {
    index: u64,
    time: i64,
    logical: i64,
    fields: [u32; 4],
    text: *const c_char,
    reference: u64,
    reference_name: *const c_char,
    anchor: i64,
}

#[derive(Clone)]
pub struct TimedEvent {
    pub index: u64,
    pub time: i64,
    pub logical: i64,
    pub fields: [u32; 4],
    pub text: String,
    pub reference: u64,
    pub reference_name: String,
    pub anchor: i64,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(C)]
pub struct ParamAddress {
    pub track: u64,
    pub object: u64,
    pub parameter: u64,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(C)]
pub struct ParamLane {
    pub address: ParamAddress,
    pub stage: u32,
    pub channel: u32,
    pub parameter_index: u32,
    pub kind: u8,
    pub reference_time: bool,
    pub clock_time: bool,
    pub play_enabled: bool,
}

impl ParamLane {
    pub fn waves_in_gain(self) -> bool {
        self.kind == 4
    }

    pub fn uses_vertical_clock(self) -> bool {
        self.kind == 2 && self.reference_time && self.clock_time
    }
}

#[derive(Default)]
#[repr(C)]
struct NativeParamTrackProperties {
    groups: u32,
    play_enabled: bool,
    clock_time: bool,
    object: *const c_char,
    channels: *const c_char,
    address: *const c_char,
    time_format: *const c_char,
    issue: *const c_char,
}

pub struct ParamTrackProperties {
    pub groups: u32,
    pub play_enabled: bool,
    pub clock_time: bool,
    pub object: String,
    pub channels: String,
    pub address: String,
    pub time_format: String,
    pub issue: String,
}

#[derive(Clone, Copy, Debug, PartialEq)]
#[repr(C)]
pub struct ParamCurve {
    pub index: u64,
    pub start: i64,
    pub end: i64,
    pub from: f32,
    pub to: f32,
    pub shape: u32,
    pub flags: u32,
}

#[derive(Clone, Copy, Debug, Default, PartialEq)]
#[repr(C)]
pub struct ParamMove {
    pub ticks: i64,
    pub value: f64,
}

#[repr(u8)]
pub enum EchoGroupEdit {
    FlipVertical = 0,
    UseStoredStart = 1,
    StartFromCurrent = 2,
}

impl ParamCurve {
    pub fn value(self, fraction: f64) -> f64 {
        unsafe { prototype_param_value(self, fraction) }
    }

    pub fn preview_echo_move(curves: &mut [Self], movement: ParamMove) -> ParamMove {
        unsafe { prototype_preview_echo_move(curves.as_mut_ptr(), curves.len(), movement) }
    }
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativeParamTarget {
    stage: u32,
    channel: u32,
    buffer: u32,
    index: u32,
    parameter: u32,
    kind: u8,
    name: *const c_char,
}

#[derive(Clone)]
pub struct ParamTarget {
    raw: NativeParamTarget,
    pub name: String,
}

impl ParamTarget {
    pub fn stage(&self) -> u32 {
        self.raw.stage
    }
    pub fn enabled(&self) -> bool {
        self.raw.kind != 3
    }
    pub fn channel(&self) -> u32 {
        self.raw.channel
    }

    pub fn performance(&self) -> bool {
        self.raw.kind == 4
    }

    pub fn labels(&self) -> (&str, &str) {
        self.name.rsplit_once(" / ").unwrap_or((&self.name, ""))
    }

    pub fn same_object(&self, other: &Self) -> bool {
        self.raw.stage == other.raw.stage
            && self.raw.channel == other.raw.channel
            && self.raw.buffer == other.raw.buffer
            && self.raw.index == other.raw.index
            && self.performance() == other.performance()
            && self.labels().0 == other.labels().0
    }
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativeScriptRoutine {
    name: *const c_char,
    issue: *const c_char,
    line: u64,
}

#[derive(Clone)]
pub struct ScriptRoutine {
    pub name: String,
    pub issue: String,
    pub line: u64,
}

#[derive(Clone, Copy)]
#[repr(C)]
struct NativeScriptMessage {
    sequence: u64,
    time: i64,
    frame: u64,
    text: *const c_char,
    error: bool,
}

#[derive(Clone)]
pub struct ScriptMessage {
    pub sequence: u64,
    pub time: i64,
    pub frame: u64,
    pub text: String,
    pub error: bool,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(C)]
pub struct SequencePart {
    pub track: u64,
    pub channel: u32,
    pub groups: u32,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct NoteBatch {
    pub target: u8,
    pub velocity: bool,
    pub limit: bool,
    pub percent: bool,
    pub starts: bool,
    pub durations: bool,
    pub start: i32,
    pub end: i32,
    pub minimum: i32,
    pub maximum: i32,
    pub divisions: i32,
    pub strength: i32,
}

impl Default for NoteBatch {
    fn default() -> Self {
        Self {
            target: 1,
            velocity: false,
            limit: false,
            percent: true,
            starts: false,
            durations: false,
            start: 0,
            end: 0,
            minimum: 1,
            maximum: 127,
            divisions: 4,
            strength: 100,
        }
    }
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, PartialOrd, Ord)]
#[repr(C)]
pub struct Controller {
    pub kind: u8,
    pub data: u8,
    pub parameter: u16,
}

impl Controller {
    pub const COUNT: usize = 133;

    pub fn from_choice(index: usize) -> Self {
        match [3, 5, 6, 7, 8].get(index) {
            Some(&kind) => Self {
                kind,
                data: 0,
                parameter: 0,
            },
            None => Self {
                kind: 4,
                data: (index - 5) as u8,
                parameter: 0,
            },
        }
    }

    pub fn label(self) -> String {
        match (self.kind, self.data) {
            (3, _) => "PBend".into(),
            (4, 1) => "1 Mod Wheel".into(),
            (4, 7) => "7 Volume".into(),
            (4, 10) => "10 Pan".into(),
            (4, 11) => "11 Expression Controller".into(),
            (4, 64) => "64 Sustain".into(),
            (4, number) => number.to_string(),
            (5, _) => "Mono AT".into(),
            (6, _) => "Poly AT".into(),
            (7, _) => "RPN".into(),
            (8, _) => "NRPN".into(),
            _ => format!("Controller {}", self.kind),
        }
    }

    pub fn range(self) -> (i32, i32) {
        match self.kind {
            3 => (-8192, 8191),
            7 | 8 => (0, 16383),
            _ => (0, 127),
        }
    }
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(C)]
pub struct Curve {
    pub track: u64,
    pub index: u64,
    pub tick: i64,
    pub length: i64,
    pub reset_length: i64,
    pub channel: u32,
    pub controller: Controller,
    pub start: i16,
    pub end: i16,
    pub reset: i16,
    pub offset: i16,
    pub shape: u8,
    pub flags: u8,
    pub merge: u16,
    pub supported: bool,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(u8)]
pub enum SnapMode {
    None,
    #[default]
    Grid,
    Beat,
    Bar,
    Quarter,
    Eighth,
    Sixteenth,
    ThirtySecond,
    EighthTriplet,
}

impl SnapMode {
    pub const ALL: [(Self, &'static str); 9] = [
        (Self::None, "None"),
        (Self::Grid, "Grid"),
        (Self::Beat, "Beat"),
        (Self::Bar, "Barline"),
        (Self::Quarter, "1/4"),
        (Self::Eighth, "1/8"),
        (Self::Sixteenth, "1/16"),
        (Self::ThirtySecond, "1/32"),
        (Self::EighthTriplet, "1/8T"),
    ];

    pub fn label(self) -> &'static str {
        Self::ALL[self as usize].1
    }

    pub fn parse(label: &str) -> Option<Self> {
        Self::ALL
            .into_iter()
            .find(|&(_, name)| name == label)
            .map(|(mode, _)| mode)
    }

    pub fn follows_meter(self) -> bool {
        matches!(self, Self::Grid | Self::Beat | Self::Bar)
    }
}

#[derive(Clone, Copy, Debug, Default)]
#[repr(C)]
pub struct TempoEntry {
    pub track: u64,
    pub index: i64,
    pub time: i64,
    pub measure: i64,
    pub tick: i64,
    pub bpm: f64,
    pub groups: u32,
    pub beat: i32,
}

#[derive(Clone, Copy, Debug, Default)]
#[repr(C)]
pub struct MeterEntry {
    pub track: u64,
    pub index: i64,
    pub time: i64,
    pub measure: i64,
    pub groups: u32,
    pub beats: u8,
    pub denominator: u8,
    pub grids: u16,
}

#[derive(Clone, Copy, Debug, Default)]
#[repr(C)]
pub struct GridLine {
    pub tick: i64,
    pub measure: i64,
    pub level: u8,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct ClockMark {
    pub tick: i64,
    pub seconds: i64,
}

#[derive(Clone, Copy, Debug, Default)]
#[repr(C)]
pub struct AudioStatus {
    pub tick: i64,
    pub callbacks: u64,
    pub frames: u64,
    pub nonzero_frames: u64,
    pub dls_frames: u64,
    pub wave_frames: u64,
    pub midi_monitor_drops: u64,
    pub deadline_misses: u64,
    pub external_callback_drops: u64,
    pub maximum_callback_seconds: f64,
    pub sample_rate: f64,
    pub last_peak: f32,
    pub block_frames: u32,
    pub ready: bool,
    pub playing: bool,
    pub transport_run: u64,
    pub transport_loops: u64,
    pub transport_elapsed: f64,
    pub transport_offset: f64,
    pub transport_ended: bool,
    pub secondary_sample_frames: u64,
    pub current_tempo: f64,
    pub control_secondary: bool,
    pub wave_stream_misses: u64,
}

pub const SECONDARY_SLOTS: usize = 4;

#[derive(Clone, Copy)]
#[repr(C)]
pub struct Transition {
    pub source: DocumentId,
    pub destination: DocumentId,
    pub bridge: DocumentId,
    pub boundary: u8,
    pub invalidation: u8,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum TransitionPhase {
    Idle,
    Waiting,
    Bridge,
    Started,
    Cancelled,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum CapturePhase {
    #[default]
    Idle,
    Armed,
    Recording,
    Finalizing,
    Saved,
    Cancelled,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum AudioExportPhase {
    Idle,
    Preparing,
    Rendering,
    Cancelling,
    Publishing,
    Saved,
    Cancelled,
}

#[derive(Clone, Copy, Debug, Default)]
#[repr(C)]
pub struct SecondaryStatus {
    pub token: u64,
    pub tick: i64,
    pub waiting: bool,
    pub active: bool,
    pub stopping: bool,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
#[repr(u8)]
pub enum SecondaryBoundary {
    #[default]
    Saved,
    Immediate,
    Grid,
    Beat,
    Measure,
    End,
    AlignBeat,
    AlignMeasure,
    AlignEnd,
    Queue,
}

impl SecondaryBoundary {
    pub const ALL: [Self; 10] = [
        Self::Saved,
        Self::Immediate,
        Self::Grid,
        Self::Beat,
        Self::Measure,
        Self::End,
        Self::AlignBeat,
        Self::AlignMeasure,
        Self::AlignEnd,
        Self::Queue,
    ];

    pub fn label(self) -> &'static str {
        match self {
            Self::Saved => "Default",
            Self::Immediate => "Immediate",
            Self::Grid => "Next Grid",
            Self::Beat => "Next Beat",
            Self::Measure => "Next Bar",
            Self::End => "Segment End",
            Self::AlignBeat => "Align to Beat",
            Self::AlignMeasure => "Align to Barline",
            Self::AlignEnd => "Align to Segment",
            Self::Queue => "End of Segment Queue",
        }
    }

    pub fn aligned(self) -> bool {
        matches!(self, Self::AlignBeat | Self::AlignMeasure | Self::AlignEnd)
    }
}

#[derive(Clone, Copy, Debug, Default)]
#[repr(C)]
pub struct SecondaryOptions {
    pub boundary: SecondaryBoundary,
    pub valid_start: u8,
    pub cut_off: u8,
    pub marker: bool,
    pub prepare: bool,
    pub controlling: bool,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum StopBoundary {
    Beat = 1,
    Measure = 2,
    Configured = 3,
}

impl StopBoundary {
    pub fn label(self) -> &'static str {
        match self {
            Self::Beat => "Stop at Next Beat",
            Self::Measure => "Stop at Next Measure",
            Self::Configured => "Stop at Boundary",
        }
    }
}

#[derive(Clone, Copy, Debug, Default)]
#[repr(C)]
pub struct MidiEvent {
    pub tick: i64,
    pub channel: u32,
    pub status: u8,
    pub data1: u8,
    pub data2: u8,
}

unsafe extern "C" {
    #[cfg(target_os = "macos")]
    fn prototype_request_microphone_access() -> std::ffi::c_int;
    #[cfg(target_os = "macos")]
    fn prototype_deactivate_ime(native_view: *mut std::ffi::c_void);
    #[cfg(target_os = "macos")]
    fn prototype_system_prefers_japanese() -> bool;
    #[cfg(target_os = "macos")]
    fn prototype_route_quit_to_window(native_view: *mut std::ffi::c_void);
    #[cfg(target_os = "macos")]
    fn prototype_attach_palette(
        owner_view: *mut std::ffi::c_void,
        palette_view: *mut std::ffi::c_void,
    );
    #[cfg(target_os = "macos")]
    fn prototype_detach_palette(palette_view: *mut std::ffi::c_void);
    #[cfg(target_os = "macos")]
    fn prototype_macos_output_stream_latency(device_uid: *const c_char) -> u32;
    fn prototype_create() -> *mut NativePrototype;
    fn prototype_destroy(state: *mut NativePrototype);
    fn prototype_error(state: *const NativePrototype) -> *const c_char;
    fn prototype_open(
        state: *mut NativePrototype,
        path: *const c_char,
        segment: *const c_char,
    ) -> bool;
    fn prototype_open_project(state: *mut NativePrototype, path: *const c_char) -> bool;
    fn prototype_open_segment(
        state: *mut NativePrototype,
        path: *const c_char,
        id: *mut DocumentId,
    ) -> bool;
    fn prototype_open_asset(
        state: *mut NativePrototype,
        path: *const c_char,
        id: *mut DocumentId,
    ) -> bool;
    fn prototype_project_issues(
        state: *mut NativePrototype,
        out: *mut NativeProjectIssue,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_project_retry(
        state: *mut NativePrototype,
        reference: u64,
        id: *mut DocumentId,
    ) -> bool;
    fn prototype_new_project(state: *mut NativePrototype, name: *const c_char) -> bool;
    fn prototype_close_project(state: *mut NativePrototype) -> bool;
    fn prototype_project_dirty(state: *const NativePrototype) -> bool;
    fn prototype_project_name(state: *mut NativePrototype) -> *const c_char;
    fn prototype_document_count(state: *const NativePrototype) -> usize;
    fn prototype_document_info(
        state: *mut NativePrototype,
        offset: usize,
        output: *mut NativeDocumentInfo,
    ) -> bool;
    fn prototype_audio_path_guid(
        state: *mut NativePrototype,
        id: DocumentId,
        guid: *mut u8,
        present: *mut bool,
    ) -> bool;
    fn prototype_select_default_audio_path(
        state: *mut NativePrototype,
        preset: u8,
        id: DocumentId,
    ) -> bool;
    fn prototype_active_document(state: *mut NativePrototype) -> DocumentId;
    fn prototype_activate_document(
        state: *mut NativePrototype,
        id: DocumentId,
        opening: bool,
    ) -> bool;
    fn prototype_new_segment(
        state: *mut NativePrototype,
        name: *const c_char,
        id: *mut DocumentId,
    ) -> bool;
    fn prototype_save_project(state: *mut NativePrototype, path: *const c_char) -> bool;
    fn prototype_save_document(
        state: *mut NativePrototype,
        id: DocumentId,
        path: *const c_char,
    ) -> bool;
    fn prototype_save_segment_copy(
        state: *mut NativePrototype,
        id: DocumentId,
        path: *const c_char,
        replace: bool,
        copy_id: *mut DocumentId,
    ) -> bool;
    fn prototype_discard_document(state: *mut NativePrototype, id: DocumentId) -> bool;
    fn prototype_document_subject(state: *mut NativePrototype, id: DocumentId) -> *const c_char;
    fn prototype_set_document_field(
        state: *mut NativePrototype,
        id: DocumentId,
        subject: bool,
        text: *const c_char,
    ) -> bool;
    fn prototype_segment_loop(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut SegmentLoop,
    ) -> bool;
    fn prototype_edit_segment_loop(
        state: *mut NativePrototype,
        id: DocumentId,
        field: u8,
        value: i64,
    ) -> bool;
    fn prototype_clear_loop_confirmation(state: *mut NativePrototype);
    fn prototype_segment_timing(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut SegmentTiming,
        length_details: bool,
    ) -> bool;
    fn prototype_edit_segment_start(
        state: *mut NativePrototype,
        id: DocumentId,
        column: u8,
        value: i64,
        delta: i32,
    ) -> bool;
    fn prototype_preview_segment_length(
        state: *mut NativePrototype,
        id: DocumentId,
        input: *const SegmentLength,
        output: *mut SegmentLength,
        apply: bool,
    ) -> bool;
    fn prototype_segment_boundary(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut SegmentBoundary,
    ) -> bool;
    fn prototype_edit_segment_boundary(
        state: *mut NativePrototype,
        id: DocumentId,
        field: u8,
        choice: u8,
    ) -> bool;
    fn prototype_play_document_with_wave_audition(
        state: *mut NativePrototype,
        id: DocumentId,
        cursor: *const i64,
        audition: *const WaveAudition,
    ) -> bool;
    fn prototype_audition_sequence_key(
        state: *mut NativePrototype,
        channel: u32,
        groups: u32,
        pitch: u8,
        cursor: i64,
    ) -> bool;
    fn prototype_name(state: *const NativePrototype) -> *const c_char;
    fn prototype_rename(state: *mut NativePrototype, name: *const c_char) -> bool;
    fn prototype_length(state: *const NativePrototype) -> i64;
    fn prototype_note_count(state: *const NativePrototype) -> usize;
    fn prototype_note(state: *const NativePrototype, offset: usize, output: *mut Note) -> bool;
    fn prototype_sequence_parts(
        state: *mut NativePrototype,
        parts: *mut SequencePart,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_timeline_track_order(
        state: *mut NativePrototype,
        document: DocumentId,
        tracks: *mut u64,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_add_sequence_part(
        state: *mut NativePrototype,
        groups: u32,
        channel: u32,
        part: *mut SequencePart,
    ) -> bool;
    fn prototype_sequence_controllers(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        output: *mut Controller,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_add_sequence_controller(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        controller: Controller,
    ) -> bool;
    fn prototype_sequence_curves(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        output: *mut Curve,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_write_sequence_curve(
        state: *mut NativePrototype,
        output: *mut Curve,
        insert: bool,
    ) -> bool;
    fn prototype_curve_time_fields(
        state: *mut NativePrototype,
        curve: *const Curve,
        row: u8,
        fields: *mut i64,
        write: bool,
        tick: *mut i64,
    ) -> bool;
    fn prototype_add_tracks(state: *mut NativePrototype, choices: u32) -> bool;
    fn prototype_tempo_entries(
        state: *mut NativePrototype,
        entries: *mut TempoEntry,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_insert_tempo(
        state: *mut NativePrototype,
        track: u64,
        time: i64,
        index: *mut i64,
    ) -> bool;
    fn prototype_edit_tempo(state: *mut NativePrototype, entry: *const TempoEntry) -> bool;
    fn prototype_meter_entries(
        state: *mut NativePrototype,
        entries: *mut MeterEntry,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_insert_meter(
        state: *mut NativePrototype,
        track: u64,
        time: i64,
        index: *mut i64,
    ) -> bool;
    fn prototype_edit_meter(state: *mut NativePrototype, entry: *const MeterEntry) -> bool;
    fn prototype_grid_lines(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        begin: i64,
        end: i64,
        minimum_gap: i64,
        output: *mut GridLine,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_insert_sequence_note(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        tick: i64,
        pitch: u8,
        snap: u8,
        next_tick: *mut i64,
        index: *mut u64,
    ) -> bool;
    fn prototype_move_note(
        state: *mut NativePrototype,
        track: u64,
        index: u64,
        tick: i64,
        new_index: *mut u64,
    ) -> bool;
    fn prototype_snap_sequence(
        state: *mut NativePrototype,
        track: u64,
        tick: i64,
        snap: u8,
        snapped: *mut i64,
    ) -> bool;
    fn prototype_change_sequence_notes(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        changes: *mut Note,
        count: usize,
    ) -> bool;
    fn prototype_quantize_sequence_notes(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        snap: u8,
        indices: *mut u64,
        count: usize,
    ) -> bool;
    fn prototype_apply_note_batch(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        options: *const NoteBatch,
        indices: *mut u64,
        count: usize,
    ) -> bool;
    fn prototype_wave_part_views(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut WavePart,
        capacity: usize,
        total: *mut usize,
    ) -> bool;
    fn prototype_wave_part_set_visibility(
        state: *mut NativePrototype,
        id: DocumentId,
        audition: WaveAudition,
    ) -> bool;
    fn prototype_wave_events(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut WaveEvent,
        capacity: usize,
        total: *mut usize,
    ) -> bool;
    fn prototype_wave_place(
        state: *mut NativePrototype,
        id: DocumentId,
        source: DocumentId,
        part: *const WavePartAddress,
        layer: u32,
        variations: u32,
        tick: i64,
        begin: u64,
        end: u64,
        from_tree: bool,
        output: *mut WaveAddress,
    ) -> bool;
    fn prototype_wave_add_part(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        pchannel: u32,
    ) -> bool;
    fn prototype_wave_add_layer(
        state: *mut NativePrototype,
        id: DocumentId,
        part: WavePartAddress,
        before: u32,
    ) -> bool;
    fn prototype_wave_move(
        state: *mut NativePrototype,
        id: DocumentId,
        source: WaveAddress,
        part: WavePartAddress,
        layer: u32,
        tick: i64,
        resize: bool,
        preserve_subtick: bool,
        output: *mut WaveAddress,
    ) -> bool;
    fn prototype_wave_item_settings(
        state: *mut NativePrototype,
        id: DocumentId,
        address: WaveAddress,
        output: *mut WaveItemSettings,
    ) -> bool;
    fn prototype_wave_set_item_settings(
        state: *mut NativePrototype,
        id: DocumentId,
        address: WaveAddress,
        input: *const WaveItemSettings,
    ) -> bool;
    fn prototype_wave_music_time(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        distance: bool,
        offset: bool,
        fields: *mut i64,
        write: bool,
        value: *mut i64,
    ) -> bool;
    fn prototype_wave_step_music_time(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        distance: bool,
        logical: bool,
        fields: *mut i64,
        column: u8,
        increase: bool,
    ) -> bool;
    fn prototype_wave_length_reference(
        state: *mut NativePrototype,
        id: DocumentId,
        start: i64,
        duration: i64,
        reference: *mut i64,
    ) -> bool;
    fn prototype_wave_loop_music_time(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        start: i64,
        first: u32,
        rate: u32,
        field: u8,
        fields: *mut i64,
        write: bool,
        samples: *mut i64,
    ) -> bool;
    fn prototype_wave_select_variation(
        state: *mut NativePrototype,
        choice: u8,
        sounding: DocumentId,
    ) -> bool;
    fn prototype_wave_delete(
        state: *mut NativePrototype,
        id: DocumentId,
        source: WaveAddress,
    ) -> bool;
    fn prototype_style_tracks(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut u64,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_style_patterns(
        state: *mut NativePrototype,
        source: StyleSource,
        output: *mut StylePattern,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_style_parts(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        output: *mut StylePart,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_style_displays(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        reference: u64,
        output: *mut StyleDisplay,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_pattern_add_display(
        state: *mut NativePrototype,
        source: StyleSource,
        reference: u64,
        variations: u32,
    ) -> bool;
    fn prototype_pattern_remove_display(
        state: *mut NativePrototype,
        source: StyleSource,
        reference: u64,
        display: u64,
    ) -> bool;
    fn prototype_style_set_note_colour(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        reference: u64,
        display: u64,
        selected: bool,
        rgb: u32,
    ) -> bool;
    fn prototype_style_notes(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        part: u64,
        output: *mut StyleNote,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_style_create(
        state: *mut NativePrototype,
        name: *const c_char,
        output: *mut DocumentId,
    ) -> bool;
    fn prototype_style_add_pattern(
        state: *mut NativePrototype,
        id: DocumentId,
        name: *const c_char,
        motif: bool,
        output: *mut u64,
    ) -> bool;
    fn prototype_style_unshare_part(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        part: u64,
    ) -> bool;
    fn prototype_style_set_variation(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        part: u64,
        row: u8,
        choices: u32,
    ) -> bool;
    fn prototype_style_update_note(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        part: u64,
        operation: u8,
        value: *const StyleNote,
        snap: bool,
        output: *mut u64,
    ) -> bool;
    fn prototype_style_drag_timing(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        reference: u64,
        index: u64,
        delta: i64,
        edge: u8,
        free_length: bool,
        tick: *mut i64,
        duration: *mut i32,
    ) -> bool;
    fn prototype_style_audition(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        variation: u8,
        looping: bool,
    ) -> bool;
    fn prototype_style_player_settings(
        state: *mut NativePrototype,
        selected: DocumentId,
        output: *mut StylePlayerSettings,
    ) -> bool;
    fn prototype_style_player_compose(
        state: *mut NativePrototype,
        name: *const c_char,
        settings: *const StylePlayerSettings,
        audition: bool,
        output: *mut DocumentId,
    ) -> bool;
    fn prototype_style_player_replay(state: *mut NativePrototype, saved_output: DocumentId)
    -> bool;
    fn prototype_style_player_motif_preview(
        state: *mut NativePrototype,
        style: DocumentId,
        pattern: u64,
        band: u64,
    ) -> bool;
    fn prototype_style_player_stop_preview(
        state: *mut NativePrototype,
        motif: bool,
        clear: bool,
    ) -> bool;
    fn prototype_style_player_preview_status(
        state: *mut NativePrototype,
        output: *mut StylePlayerPreview,
    ) -> bool;
    fn prototype_style_bands(
        state: *mut NativePrototype,
        selected: DocumentId,
        output: *mut StyleBand,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_style_motif_timing(
        state: *mut NativePrototype,
        id: DocumentId,
        pattern: u64,
        output: *mut MotifTiming,
    ) -> bool;
    fn prototype_style_set_motif_timing(
        state: *mut NativePrototype,
        id: DocumentId,
        pattern: u64,
        settings: MotifTiming,
    ) -> bool;
    fn prototype_style_set_motif_boundary(
        state: *mut NativePrototype,
        id: DocumentId,
        pattern: u64,
        mode: u8,
    ) -> bool;
    fn prototype_style_add_band(
        state: *mut NativePrototype,
        id: DocumentId,
        name: *const c_char,
        output: *mut BandAddress,
    ) -> bool;
    fn prototype_style_default_band(state: *mut NativePrototype, id: DocumentId, band: u64)
    -> bool;
    fn prototype_owned_band_name(
        state: *mut NativePrototype,
        id: DocumentId,
        address: BandAddress,
    ) -> *const c_char;
    fn prototype_style_set_groove(
        state: *mut NativePrototype,
        source: StyleSource,
        pattern: u64,
        low: u32,
        high: u32,
    ) -> bool;
    fn prototype_motif_launch(
        state: *mut NativePrototype,
        style: DocumentId,
        pattern: u64,
        host: DocumentId,
        cursor: i64,
        variation: u8,
        token: *mut u64,
    ) -> bool;
    fn prototype_motif_stop(state: *mut NativePrototype, token: u64) -> bool;
    fn prototype_harmony_tracks(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut HarmonyTrack,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_harmony_events(
        state: *mut NativePrototype,
        id: DocumentId,
        track: HarmonyTrack,
        output: *mut HarmonyEvent,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_harmony_chord(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        event: u64,
        level: u8,
        output: *mut SubChord,
    ) -> bool;
    fn prototype_harmony_edit_chord(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        event: u64,
        time: i64,
        name: *const c_char,
        levels: *const SubChord,
        changed: u8,
    ) -> bool;
    fn prototype_harmony_signpost(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        event: u64,
        time: i64,
        groups: u32,
    ) -> bool;
    fn prototype_harmony_assign(
        state: *mut NativePrototype,
        id: DocumentId,
        track: HarmonyTrack,
        event: u64,
        time: i64,
        source: DocumentId,
    ) -> bool;
    fn prototype_harmony_delete(
        state: *mut NativePrototype,
        id: DocumentId,
        track: HarmonyTrack,
        event: u64,
    ) -> bool;
    fn prototype_harmony_compose(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        seed: u32,
    ) -> bool;
    fn prototype_style_track_seed(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        enabled: bool,
        seed: u32,
    ) -> bool;
    fn prototype_chordmap_new(
        state: *mut NativePrototype,
        name: *const c_char,
        output: *mut DocumentId,
    ) -> bool;
    fn prototype_chordmap_nodes(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut ChordMapNode,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_chordmap_edges(
        state: *mut NativePrototype,
        id: DocumentId,
        node: u16,
        output: *mut ChordMapEdge,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_chordmap_add_node(
        state: *mut NativePrototype,
        id: DocumentId,
        palette: u16,
        output: *mut u16,
    ) -> bool;
    fn prototype_chordmap_move_node(
        state: *mut NativePrototype,
        id: DocumentId,
        node: u16,
        x: i32,
        y: i32,
    ) -> bool;
    fn prototype_chordmap_delete_node(
        state: *mut NativePrototype,
        id: DocumentId,
        node: u16,
    ) -> bool;
    fn prototype_chordmap_set_edge(
        state: *mut NativePrototype,
        id: DocumentId,
        origin: u16,
        index: u64,
        edge: ChordMapEdge,
    ) -> bool;
    fn prototype_chordmap_delete_edge(
        state: *mut NativePrototype,
        id: DocumentId,
        origin: u16,
        index: u64,
    ) -> bool;
    fn prototype_chordmap_signpost(
        state: *mut NativePrototype,
        id: DocumentId,
        node: u16,
        groups: u32,
        cadence: *const u16,
        output: *mut u64,
    ) -> bool;
    fn prototype_timed_tracks(
        state: *mut NativePrototype,
        id: DocumentId,
        rows: *mut NativeTimedTrack,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_timed_events(
        state: *mut NativePrototype,
        id: DocumentId,
        track: TimedTrack,
        rows: *mut NativeTimedEvent,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_timed_edit(
        state: *mut NativePrototype,
        id: DocumentId,
        track: TimedTrack,
        event: *const NativeTimedEvent,
    ) -> bool;
    fn prototype_timed_delete(
        state: *mut NativePrototype,
        id: DocumentId,
        track: TimedTrack,
        event: u64,
    ) -> bool;
    fn prototype_timed_place(
        state: *mut NativePrototype,
        id: DocumentId,
        track: TimedTrack,
        events: *mut u64,
        count: usize,
        delta: i64,
        copy: bool,
        changed: *mut bool,
    ) -> bool;
    fn prototype_copy_triggers(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        events: *const u64,
        count: usize,
        cut: bool,
    ) -> bool;
    fn prototype_trigger_paste_count(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        beat: i64,
    ) -> usize;
    fn prototype_paste_triggers(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        beat: i64,
        overwrite: bool,
        events: *mut u64,
        capacity: usize,
    ) -> bool;
    fn prototype_copy_script_routines(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        events: *const u64,
        count: usize,
        whole_row: bool,
    ) -> bool;
    fn prototype_script_paste_count(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        beat: i64,
    ) -> usize;
    fn prototype_prepare_script_paste(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        beat: i64,
        missing: *mut *const c_char,
    ) -> bool;
    fn prototype_resolve_script_paste(
        state: *mut NativePrototype,
        path: *const c_char,
        imported: *mut DocumentId,
        missing: *mut *const c_char,
    ) -> bool;
    fn prototype_paste_script_routines(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        beat: i64,
        overwrite: bool,
        events: *mut u64,
        capacity: usize,
    ) -> bool;
    fn prototype_param_lanes(
        state: *mut NativePrototype,
        id: DocumentId,
        rows: *mut ParamLane,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_param_track_properties(
        state: *mut NativePrototype,
        id: DocumentId,
        address: ParamAddress,
        result: *mut NativeParamTrackProperties,
    ) -> bool;
    fn prototype_param_track_group(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        group: u32,
    ) -> bool;
    fn prototype_param_track_flag(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        clock_time: bool,
        enabled: bool,
    ) -> bool;
    fn prototype_param_targets(
        state: *mut NativePrototype,
        id: DocumentId,
        rows: *mut NativeParamTarget,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_param_add(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        target: NativeParamTarget,
    ) -> bool;
    fn prototype_param_delete_lane(state: *mut NativePrototype, id: DocumentId, lane: ParamAddress) -> bool;
    fn prototype_param_default_curve(
        state: *mut NativePrototype, id: DocumentId, track: u64, tick: i64, output: *mut ParamCurve,
    ) -> bool;
    fn prototype_param_curves(
        state: *mut NativePrototype,
        id: DocumentId,
        lane: ParamAddress,
        rows: *mut ParamCurve,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_param_set_curve(
        state: *mut NativePrototype,
        id: DocumentId,
        lane: ParamAddress,
        value: ParamCurve,
    ) -> bool;
    fn prototype_param_delete_curve(
        state: *mut NativePrototype,
        id: DocumentId,
        lane: ParamAddress,
        index: u64,
    ) -> bool;
    fn prototype_param_value(curve: ParamCurve, fraction: f64) -> f64;
    fn prototype_preview_echo_move(
        curves: *mut ParamCurve,
        count: usize,
        movement: ParamMove,
    ) -> ParamMove;
    fn prototype_move_echo_curves(
        state: *mut NativePrototype,
        id: DocumentId,
        lane: ParamAddress,
        indices: *const usize,
        count: usize,
        movement: ParamMove,
        copy: bool,
    ) -> bool;
    fn prototype_edit_echo_group(
        state: *mut NativePrototype,
        id: DocumentId,
        lane: ParamAddress,
        indices: *const usize,
        count: usize,
        operation: EchoGroupEdit,
    ) -> bool;
    fn prototype_marker_range(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        enter: bool,
        begin: i64,
        end: i64,
        pulse: u8,
        mark: bool,
    ) -> bool;
    fn prototype_mute_interval(
        state: *mut NativePrototype,
        id: DocumentId,
        track: u64,
        channel: u32,
        begin: i64,
        end: i64,
        target: u32,
    ) -> bool;
    fn prototype_lyric_status(
        state: *mut NativePrototype,
        time: *mut i64,
        text: *mut *const c_char,
    ) -> bool;
    fn prototype_script_create(
        state: *mut NativePrototype,
        name: *const c_char,
        output: *mut DocumentId,
    ) -> bool;
    fn prototype_script_source(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut *const c_char,
    ) -> bool;
    fn prototype_script_set_source(
        state: *mut NativePrototype,
        id: DocumentId,
        source: *const c_char,
    ) -> bool;
    fn prototype_script_routines(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut NativeScriptRoutine,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_script_call_with_transport(
        state: *mut NativePrototype,
        id: DocumentId,
        routine: *const c_char,
        queued_primary: *mut bool,
    ) -> bool;
    fn prototype_script_messages(
        state: *mut NativePrototype,
        output: *mut NativeScriptMessage,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_clear_script_messages(state: *mut NativePrototype);
    fn prototype_script_primary(
        state: *mut NativePrototype,
        token: *mut u64,
        output: *mut DocumentId,
    ) -> bool;
    fn prototype_band_event_count(state: *mut NativePrototype, id: DocumentId) -> usize;
    fn prototype_band_event(
        state: *mut NativePrototype,
        id: DocumentId,
        offset: usize,
        output: *mut NativeBandEvent,
    ) -> bool;
    fn prototype_band_instrument_count(
        state: *mut NativePrototype,
        id: DocumentId,
        address: BandAddress,
    ) -> usize;
    fn prototype_band_instrument(
        state: *mut NativePrototype,
        id: DocumentId,
        address: BandAddress,
        offset: usize,
        output: *mut NativeBandInstrument,
    ) -> bool;
    fn prototype_band_set_mix(
        state: *mut NativePrototype,
        id: DocumentId,
        address: BandAddress,
        channel: u32,
        pan: u8,
        volume: u8,
    ) -> bool;
    fn prototype_band_set_channels(
        state: *mut NativePrototype,
        id: DocumentId,
        address: BandAddress,
        channels: *const u32,
        count: usize,
    ) -> bool;
    fn prototype_band_set_keys(
        state: *mut NativePrototype,
        id: DocumentId,
        address: BandAddress,
        channel: u32,
        keys: *const u32,
    ) -> bool;
    fn prototype_dls_instruments(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut NativeDlsInstrument,
        capacity: usize,
        total: *mut usize,
    ) -> bool;
    fn prototype_band_assign_dls(
        state: *mut NativePrototype,
        id: DocumentId,
        address: BandAddress,
        channel: u32,
        collection: DocumentId,
        instrument: u64,
    ) -> bool;
    fn prototype_band_set_patch(
        state: *mut NativePrototype,
        id: DocumentId,
        address: BandAddress,
        channel: u32,
        patch: u32,
    ) -> bool;
    fn prototype_band_patch_name(state: *mut NativePrototype, patch: u32) -> *const c_char;
    fn prototype_dls_regions(
        state: *mut NativePrototype,
        id: DocumentId,
        instrument: u64,
        audition_rate: u32,
        output: *mut NativeDlsRegion,
        capacity: usize,
        total: *mut usize,
    ) -> bool;
    fn prototype_new_dls(
        state: *mut NativePrototype,
        name: *const c_char,
        id: *mut DocumentId,
    ) -> bool;
    fn prototype_dls_waves(
        state: *mut NativePrototype,
        id: DocumentId,
        names: *mut *const c_char,
        capacity: usize,
        total: *mut usize,
    ) -> bool;
    fn prototype_dls_import_wave(
        state: *mut NativePrototype,
        id: DocumentId,
        path: *const c_char,
        wave: *mut u64,
    ) -> bool;
    fn prototype_dls_add_instrument(
        state: *mut NativePrototype,
        id: DocumentId,
        wave: u64,
        from_tree: bool,
        instrument: *mut u64,
    ) -> bool;
    fn prototype_dls_edit_regions(
        state: *mut NativePrototype,
        id: DocumentId,
        instrument: u64,
        operation: u8,
        target: u64,
        selected: *mut u64,
    ) -> bool;
    fn prototype_dls_set_range(
        state: *mut NativePrototype,
        id: DocumentId,
        instrument: u64,
        region: u64,
        key_low: u16,
        key_high: u16,
        velocity_low: u16,
        velocity_high: u16,
    ) -> bool;
    fn prototype_dls_set_loop(
        state: *mut NativePrototype,
        id: DocumentId,
        instrument: u64,
        region: u64,
        start: u32,
        length: u32,
    ) -> bool;
    fn prototype_dls_audition(
        state: *mut NativePrototype,
        id: DocumentId,
        instrument: u64,
        region: *const u64,
        pitch: u8,
        audition_rate: u32,
        sounding: *mut bool,
    ) -> bool;
    fn prototype_stop_audition(state: *mut NativePrototype) -> bool;
    fn prototype_document_undo(state: *mut NativePrototype, id: DocumentId, redo: bool) -> bool;
    fn prototype_wave_info(
        state: *mut NativePrototype,
        id: DocumentId,
        pool: *const u64,
        output: *mut WaveInfo,
    ) -> bool;
    fn prototype_wave_get_streaming(
        state: *mut NativePrototype,
        id: DocumentId,
        output: *mut WaveStreaming,
    ) -> bool;
    fn prototype_wave_set_streaming(
        state: *mut NativePrototype,
        id: DocumentId,
        value: WaveStreaming,
    ) -> bool;
    fn prototype_wave_plot(
        state: *mut NativePrototype,
        id: DocumentId,
        pool: *const u64,
        begin: u64,
        end: u64,
        output: *mut WavePoint,
        count: usize,
    ) -> bool;
    fn prototype_dls_extract_wave(
        state: *mut NativePrototype,
        id: DocumentId,
        pool: u64,
        destination: *mut DocumentId,
    ) -> bool;
    fn prototype_wave_import(
        state: *mut NativePrototype,
        path: *const c_char,
        destination: *mut DocumentId,
    ) -> bool;
    fn prototype_wave_edit_pcm(
        state: *mut NativePrototype,
        id: DocumentId,
        pool: *const u64,
        percent: *const u32,
        begin: u64,
        end: u64,
    ) -> bool;
    fn prototype_wave_pcm_clipboard(
        state: *mut NativePrototype,
        id: DocumentId,
        pool: *const u64,
        operation: u8,
        begin: u64,
        end: u64,
    ) -> bool;
    fn prototype_wave_pcm_can_paste(
        state: *mut NativePrototype,
        id: DocumentId,
        pool: *const u64,
    ) -> bool;
    fn prototype_wave_copy_to_dls(
        state: *mut NativePrototype,
        wave: DocumentId,
        collection: DocumentId,
        pool: *mut u64,
    ) -> bool;
    fn prototype_wave_set_loop(
        state: *mut NativePrototype,
        id: DocumentId,
        begin: u64,
        end: u64,
    ) -> bool;
    fn prototype_wave_snap(
        state: *mut NativePrototype,
        id: DocumentId,
        pool: *const u64,
        begin: *mut u64,
        end: *mut u64,
    ) -> bool;
    fn prototype_wave_loop_tool(
        state: *mut NativePrototype,
        id: DocumentId,
        operation: u8,
        begin: u64,
        end: u64,
    ) -> bool;
    fn prototype_wave_audition(
        state: *mut NativePrototype,
        id: DocumentId,
        pool: *const u64,
        begin: u64,
        end: u64,
        looping: bool,
    ) -> bool;
    fn prototype_clipboard_can_paste(state: *const NativePrototype) -> bool;
    fn prototype_text_clipboard_read(state: *mut NativePrototype) -> *const c_char;
    fn prototype_text_clipboard_write(state: *mut NativePrototype, text: *const c_char) -> bool;
    fn prototype_copy_sequence_notes(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        indices: *const u64,
        count: usize,
        cut: bool,
    ) -> bool;
    fn prototype_delete_sequence_notes(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        indices: *const u64,
        count: usize,
    ) -> bool;
    fn prototype_paste_sequence(
        state: *mut NativePrototype,
        track: u64,
        channel: u32,
        tick: i64,
        overwrite: bool,
    ) -> bool;
    fn prototype_pasted_note_count(state: *const NativePrototype) -> usize;
    fn prototype_pasted_note(state: *const NativePrototype, offset: usize) -> u64;
    fn prototype_undo(state: *mut NativePrototype) -> bool;
    fn prototype_redo(state: *mut NativePrototype) -> bool;
    fn prototype_save(state: *mut NativePrototype) -> bool;
    fn prototype_play(state: *mut NativePrototype) -> bool;
    fn prototype_stop(state: *mut NativePrototype) -> bool;
    fn prototype_stop_transport(state: *mut NativePrototype, stop_followers: bool) -> bool;
    fn prototype_stop_at_boundary(
        state: *mut NativePrototype,
        boundary: u8,
        stop_followers: bool,
    ) -> bool;
    fn prototype_start_secondary(
        state: *mut NativePrototype,
        id: u64,
        host: u64,
        slot: usize,
        options: *const SecondaryOptions,
        token: *mut u64,
    ) -> bool;
    fn prototype_secondary_motif(
        state: *mut NativePrototype,
        id: DocumentId,
        pattern: u64,
        host: DocumentId,
        cursor: i64,
        slot: usize,
        options: *const SecondaryOptions,
        token: *mut u64,
    ) -> bool;
    fn prototype_stop_secondary(state: *mut NativePrototype, slot: usize, immediate: bool) -> bool;
    fn prototype_secondary_status(
        state: *mut NativePrototype,
        slot: usize,
        status: *mut SecondaryStatus,
    ) -> bool;
    fn prototype_request_transition(
        state: *mut NativePrototype,
        request: *const Transition,
        token: *mut u64,
        appended: *mut bool,
    ) -> bool;
    fn prototype_transition_status(state: *mut NativePrototype, token: u64, phase: *mut u8)
    -> bool;
    fn prototype_configure_juce_rate(
        state: *mut NativePrototype,
        rate: f64,
        frames: i32,
        device: *const c_char,
    ) -> bool;
    fn prototype_configure_synthesizer(
        state: *mut NativePrototype,
        voices: u32,
        path: *const c_char,
    ) -> bool;
    fn prototype_midi_devices(
        state: *mut NativePrototype,
        output: bool,
        devices: *mut *const c_char,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_configure_midi(
        state: *mut NativePrototype,
        input: *const c_char,
        output: *const c_char,
        echo: bool,
        allow_missing: bool,
    ) -> bool;
    fn prototype_poll_midi_connections(
        state: *mut NativePrototype,
        disconnected: *mut bool,
        reconnected: *mut bool,
    ) -> bool;
    fn prototype_midi_record_ready(state: *const NativePrototype) -> bool;
    fn prototype_begin_midi_record(
        state: *mut NativePrototype,
        document: DocumentId,
        track: *const u64,
        cursor: i64,
    ) -> bool;
    fn prototype_poll_midi_record(
        state: *mut NativePrototype,
        document: *mut DocumentId,
        dropped: *mut bool,
    ) -> bool;
    fn prototype_recorded_sequence(
        state: *mut NativePrototype,
        document: DocumentId,
        notes: *mut Note,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_panic(state: *mut NativePrototype) -> bool;
    fn prototype_synth_meter(state: *mut NativePrototype, meter: *mut SynthMeter) -> bool;
    fn prototype_reset_synth_meter(state: *mut NativePrototype) -> bool;
    fn prototype_output_meters(
        state: *mut NativePrototype,
        meters: *mut OutputMeter,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_output_mute(state: *mut NativePrototype, channel: u32, solo: bool) -> bool;
    fn prototype_output_unmute_all(state: *mut NativePrototype) -> bool;
    fn prototype_output_all_notes_off(state: *mut NativePrototype) -> bool;
    fn prototype_audio_status(state: *mut NativePrototype, output: *mut AudioStatus) -> bool;
    fn prototype_score_seconds(
        state: *mut NativePrototype,
        id: u64,
        tick: i64,
        seconds: *mut f64,
    ) -> bool;
    fn prototype_score_ticks(
        state: *mut NativePrototype,
        id: DocumentId,
        seconds: f64,
        tick: *mut i64,
    ) -> bool;
    fn prototype_convert_score_clock(
        state: *mut NativePrototype,
        id: DocumentId,
        values: *mut i64,
        count: usize,
        to_ticks: bool,
    ) -> bool;
    fn prototype_clock_marks(
        state: *mut NativePrototype,
        id: DocumentId,
        begin: i64,
        end: i64,
        maximum: usize,
        output: *mut ClockMark,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_enable_callback_profiling(state: *mut NativePrototype);
    fn prototype_callback_timing(
        state: *mut NativePrototype,
        counts: *mut u64,
        capacity: usize,
    ) -> usize;
    fn prototype_select_midi_input(state: *mut NativePrototype, name: *const c_char) -> bool;
    fn prototype_select_midi_output(state: *mut NativePrototype, name: *const c_char) -> bool;
    fn prototype_drain_midi_input(
        state: *mut NativePrototype,
        events: *mut MidiEvent,
        capacity: usize,
    ) -> usize;
    fn prototype_arm_midi_capture(state: *mut NativePrototype, path: *const c_char) -> bool;
    fn prototype_finish_midi_capture(state: *mut NativePrototype) -> bool;
    fn prototype_arm_wave_capture(state: *mut NativePrototype, path: *const c_char) -> bool;
    fn prototype_arm_file_output(
        state: *mut NativePrototype,
        primary: DocumentId,
        path: *const c_char,
    ) -> bool;
    fn prototype_finish_wave_capture(state: *mut NativePrototype) -> bool;
    fn prototype_end_capture(state: *mut NativePrototype, wave: bool, cancel: bool) -> bool;
    fn prototype_poll_capture(state: *mut NativePrototype, wave: bool, phase: *mut u8) -> bool;
    fn prototype_begin_audio_export(
        state: *mut NativePrototype,
        id: u64,
        path: *const c_char,
        begin: i64,
        end: i64,
        rate: f64,
    ) -> bool;
    fn prototype_cancel_audio_export(state: *mut NativePrototype) -> bool;
    fn prototype_poll_audio_export(
        state: *mut NativePrototype,
        phase: *mut u8,
        fraction: *mut f64,
    ) -> bool;
    fn prototype_open_external_output(
        state: *mut NativePrototype,
        sample_rate: f64,
        maximum_frames: i32,
        device: *const c_char,
    ) -> *mut NativeExternalOutput;
    fn prototype_close_external_output(state: *mut NativePrototype);
    fn prototype_destroy_external_output(output: *mut NativeExternalOutput);
    fn prototype_render_external_output(
        output: *const NativeExternalOutput,
        left: *mut f32,
        right: *mut f32,
        frames: i32,
        lead_seconds: f64,
    );
    fn prototype_probe_plugin(
        state: *mut NativePrototype,
        identifier: *const c_char,
        state_file: *const c_char,
    ) -> bool;
    fn prototype_plugin_result(state: *const NativePrototype) -> *const c_char;
    fn prototype_plugin_instruments(
        state: *mut NativePrototype,
        installed: bool,
        output: *mut NativeInstrument,
        capacity: usize,
        count: *mut usize,
    ) -> bool;
    fn prototype_plugin_status(
        state: *mut NativePrototype,
        pending: *mut bool,
        status: *mut *const c_char,
    ) -> bool;
    fn prototype_plugin_scan(state: *mut NativePrototype) -> bool;
    fn prototype_plugin_assign(
        state: *mut NativePrototype,
        channel: u32,
        instrument: usize,
    ) -> bool;
    fn prototype_plugin_remove(state: *mut NativePrototype, channel: u32) -> bool;
    fn prototype_plugin_edit(state: *mut NativePrototype, channel: u32) -> bool;
    fn prototype_plugin_use_cli_loading(state: *mut NativePrototype) -> bool;
    fn prototype_export_wave(
        state: *mut NativePrototype,
        path: *const c_char,
        begin: i64,
        end: i64,
        sample_rate: f64,
    ) -> bool;
}

#[cfg(target_os = "macos")]
fn appkit_view(window: &winit::window::Window) -> Option<NonNull<std::ffi::c_void>> {
    use winit::raw_window_handle::{HasWindowHandle, RawWindowHandle};
    match window.window_handle().ok()?.as_raw() {
        RawWindowHandle::AppKit(handle) => Some(handle.ns_view),
        _ => None,
    }
}

#[cfg(target_os = "macos")]
pub fn deactivate_ime(window: &winit::window::Window) {
    if let Some(view) = appkit_view(window) {
        unsafe { prototype_deactivate_ime(view.as_ptr()) }
    }
}

pub fn system_prefers_japanese() -> bool {
    #[cfg(target_os = "macos")]
    return unsafe { prototype_system_prefers_japanese() };
    #[cfg(not(target_os = "macos"))]
    false
}

#[cfg(target_os = "macos")]
pub fn route_quit_to_window(window: &winit::window::Window) {
    if let Some(view) = appkit_view(window) {
        unsafe { prototype_route_quit_to_window(view.as_ptr()) }
    }
}

#[cfg(target_os = "macos")]
pub fn attach_palette(owner: &winit::window::Window, palette: &winit::window::Window) {
    if let (Some(owner), Some(palette)) = (appkit_view(owner), appkit_view(palette)) {
        unsafe { prototype_attach_palette(owner.as_ptr(), palette.as_ptr()) }
    }
}

#[cfg(target_os = "macos")]
pub fn detach_palette(palette: &winit::window::Window) {
    if let Some(palette) = appkit_view(palette) {
        unsafe { prototype_detach_palette(palette.as_ptr()) }
    }
}

#[cfg(target_os = "macos")]
pub fn output_stream_latency(device_uid: Option<&str>) -> u32 {
    match device_uid {
        Some(uid) => CString::new(uid).map_or(0, |uid| unsafe {
            prototype_macos_output_stream_latency(uid.as_ptr())
        }),
        None => unsafe { prototype_macos_output_stream_latency(std::ptr::null()) },
    }
}

#[cfg(target_os = "macos")]
pub fn request_microphone_access() -> Result<(), String> {
    match unsafe { prototype_request_microphone_access() } {
        1 => Ok(()),
        2 => Err("macOS denied microphone access".into()),
        3 => Err("macOS restricted microphone access".into()),
        _ => Err("macOS microphone permission is pending".into()),
    }
}

// The native session and JUCE initialization are owned by the application thread.
pub struct Session(NonNull<NativePrototype>, PhantomData<Rc<()>>);

fn path_argument(path: Option<&Path>) -> Result<Option<CString>, String> {
    path.map(|path| {
        CString::new(path.as_os_str().as_bytes())
            .map_err(|_| "File path contains a NUL byte".into())
    })
    .transpose()
}

fn optional_ptr(value: Option<&CString>) -> *const c_char {
    value.map_or(std::ptr::null(), |value| value.as_ptr())
}

impl Session {
    pub fn new() -> Result<Self, String> {
        let native = NonNull::new(unsafe { prototype_create() })
            .ok_or("Unable to allocate the native session")?;
        Ok(Self(native, PhantomData))
    }

    fn check(&self, success: bool) -> Result<(), String> {
        if success {
            return Ok(());
        }
        Err(unsafe { CStr::from_ptr(prototype_error(self.0.as_ptr())) }
            .to_string_lossy()
            .into_owned())
    }

    pub fn open(&mut self, path: &Path, segment: &str) -> Result<(), String> {
        let path = CString::new(path.as_os_str().as_bytes())
            .map_err(|_| "Project path contains a NUL byte")?;
        let segment = CString::new(segment).map_err(|_| "Segment name contains a NUL byte")?;
        self.check(unsafe { prototype_open(self.0.as_ptr(), path.as_ptr(), segment.as_ptr()) })
    }

    pub fn open_project(&mut self, path: &Path) -> Result<(), String> {
        let path = path_argument(Some(path))?;
        self.check(unsafe { prototype_open_project(self.0.as_ptr(), optional_ptr(path.as_ref())) })
    }

    pub fn open_segment(&mut self, path: &Path) -> Result<DocumentId, String> {
        let path = path_argument(Some(path))?;
        let mut id = 0;
        self.check(unsafe {
            prototype_open_segment(self.0.as_ptr(), optional_ptr(path.as_ref()), &mut id)
        })?;
        Ok(id)
    }

    pub fn open_asset(&mut self, path: &Path) -> Result<DocumentId, String> {
        let path = path_argument(Some(path))?;
        let mut id = 0;
        self.check(unsafe {
            prototype_open_asset(self.0.as_ptr(), optional_ptr(path.as_ref()), &mut id)
        })?;
        Ok(id)
    }

    pub fn project_issues(&self) -> Result<Vec<ProjectIssue>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_project_issues(self.0.as_ptr(), out, cap, count)
        })?
        .into_iter()
        .map(|row| {
            Ok(ProjectIssue {
                reference: row.reference,
                path: self.copy_string(row.path)?,
                issue: self.copy_string(row.issue)?,
            })
        })
        .collect()
    }

    pub fn retry_project_reference(&mut self, reference: u64) -> Result<DocumentId, String> {
        let mut id = 0;
        self.check(unsafe { prototype_project_retry(self.0.as_ptr(), reference, &mut id) })?;
        Ok(id)
    }

    pub fn new_project(&mut self, name: &str) -> Result<(), String> {
        let name = CString::new(name).map_err(|_| "Project name contains a NUL byte")?;
        self.check(unsafe { prototype_new_project(self.0.as_ptr(), name.as_ptr()) })
    }

    pub fn close_project(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_close_project(self.0.as_ptr()) })
    }

    pub fn project_dirty(&self) -> bool {
        unsafe { prototype_project_dirty(self.0.as_ptr()) }
    }

    pub fn project_name(&mut self) -> Result<String, String> {
        self.copy_string(unsafe { prototype_project_name(self.0.as_ptr()) })
    }

    pub fn documents(&mut self) -> Result<Vec<DocumentInfo>, String> {
        let state = self.0.as_ptr();
        let count = unsafe { prototype_document_count(state) };
        (0..count)
            .map(|offset| {
                let mut output = std::mem::MaybeUninit::<NativeDocumentInfo>::uninit();
                self.check(unsafe { prototype_document_info(state, offset, output.as_mut_ptr()) })?;
                let output = unsafe { output.assume_init() };
                Ok(DocumentInfo {
                    id: output.id,
                    name: self.copy_string(output.name)?,
                    path: std::ffi::OsString::from_vec(
                        unsafe { CStr::from_ptr(output.path) }.to_bytes().to_vec(),
                    )
                    .into(),
                    segment: output.segment,
                    dirty: output.dirty,
                    can_undo: output.can_undo,
                    can_redo: output.can_redo,
                    kind: DocumentKind::from(output.kind),
                })
            })
            .collect()
    }

    pub fn active_document(&mut self) -> DocumentId {
        unsafe { prototype_active_document(self.0.as_ptr()) }
    }

    pub fn audio_path_guid(&self, id: DocumentId) -> Result<Option<[u8; 16]>, String> {
        let mut guid = [0; 16];
        let mut present = false;
        self.check(unsafe {
            prototype_audio_path_guid(self.0.as_ptr(), id, guid.as_mut_ptr(), &mut present)
        })?;
        Ok(present.then_some(guid))
    }

    pub fn select_default_audio_path(
        &mut self,
        preset: AudioPathPreset,
        id: Option<DocumentId>,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_select_default_audio_path(self.0.as_ptr(), preset as u8, id.unwrap_or(0))
        })
    }

    pub fn activate_document(
        &mut self,
        id: Option<DocumentId>,
        opening: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_activate_document(self.0.as_ptr(), id.unwrap_or(0), opening)
        })
    }

    pub fn new_segment(&mut self, name: &str) -> Result<DocumentId, String> {
        let name = CString::new(name).map_err(|_| "Segment name contains a NUL byte")?;
        let mut id = 0;
        self.check(unsafe { prototype_new_segment(self.0.as_ptr(), name.as_ptr(), &mut id) })?;
        Ok(id)
    }

    pub fn save_project(&mut self, path: Option<&Path>) -> Result<(), String> {
        let path = path_argument(path)?;
        self.check(unsafe { prototype_save_project(self.0.as_ptr(), optional_ptr(path.as_ref())) })
    }

    pub fn save_document(&mut self, id: DocumentId, path: Option<&Path>) -> Result<(), String> {
        let path = path_argument(path)?;
        self.check(unsafe {
            prototype_save_document(self.0.as_ptr(), id, optional_ptr(path.as_ref()))
        })
    }

    pub fn save_segment_copy(
        &mut self,
        id: DocumentId,
        path: &Path,
        replace: bool,
    ) -> Result<Option<DocumentId>, String> {
        let path = path_argument(Some(path))?;
        let mut copy = 0;
        self.check(unsafe {
            prototype_save_segment_copy(
                self.0.as_ptr(),
                id,
                optional_ptr(path.as_ref()),
                replace,
                &mut copy,
            )
        })?;
        Ok((copy != 0).then_some(copy))
    }

    pub fn discard_document(&mut self, id: DocumentId) -> Result<(), String> {
        self.check(unsafe { prototype_discard_document(self.0.as_ptr(), id) })
    }

    pub fn subject(&mut self, id: DocumentId) -> Result<String, String> {
        self.copy_string(unsafe { prototype_document_subject(self.0.as_ptr(), id) })
    }

    fn copy_string(&self, value: *const c_char) -> Result<String, String> {
        self.check(!value.is_null())?;
        Ok(unsafe { CStr::from_ptr(value) }
            .to_string_lossy()
            .into_owned())
    }

    pub fn set_document_field(
        &mut self,
        id: DocumentId,
        subject: bool,
        text: &str,
    ) -> Result<(), String> {
        let text = CString::new(text).map_err(|_| "Field contains a NUL byte")?;
        self.check(unsafe {
            prototype_set_document_field(self.0.as_ptr(), id, subject, text.as_ptr())
        })
    }

    pub fn segment_loop(&mut self, id: DocumentId) -> Result<SegmentLoop, String> {
        let mut values = SegmentLoop::default();
        self.check(unsafe { prototype_segment_loop(self.0.as_ptr(), id, &mut values) })?;
        Ok(values)
    }

    pub fn edit_segment_loop(
        &mut self,
        id: DocumentId,
        field: u8,
        value: i64,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_edit_segment_loop(self.0.as_ptr(), id, field, value) })
    }

    pub fn clear_loop_confirmation(&mut self) {
        unsafe { prototype_clear_loop_confirmation(self.0.as_ptr()) };
    }

    pub fn segment_timing(
        &mut self,
        id: DocumentId,
        length_details: bool,
    ) -> Result<SegmentTiming, String> {
        let mut values = SegmentTiming::default();
        self.check(unsafe {
            prototype_segment_timing(self.0.as_ptr(), id, &mut values, length_details)
        })?;
        Ok(values)
    }

    pub fn edit_segment_start(
        &mut self,
        id: DocumentId,
        column: u8,
        value: i64,
        delta: i32,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_edit_segment_start(self.0.as_ptr(), id, column, value, delta)
        })
    }

    pub fn preview_segment_length(
        &mut self,
        id: DocumentId,
        values: SegmentLength,
        apply: bool,
    ) -> Result<SegmentLength, String> {
        let mut preview = SegmentLength::default();
        self.check(unsafe {
            prototype_preview_segment_length(self.0.as_ptr(), id, &values, &mut preview, apply)
        })?;
        Ok(preview)
    }

    pub fn segment_boundary(&mut self, id: DocumentId) -> Result<SegmentBoundary, String> {
        let mut values = SegmentBoundary::default();
        self.check(unsafe { prototype_segment_boundary(self.0.as_ptr(), id, &mut values) })?;
        Ok(values)
    }

    pub fn edit_segment_boundary(
        &mut self,
        id: DocumentId,
        field: u8,
        choice: u8,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_edit_segment_boundary(self.0.as_ptr(), id, field, choice) })
    }

    pub fn play_document(
        &mut self,
        id: DocumentId,
        cursor: Option<i64>,
        audition: Option<WaveAudition>,
    ) -> Result<(), String> {
        let cursor = cursor.as_ref().map_or(std::ptr::null(), std::ptr::from_ref);
        let audition = audition.as_ref().map_or(std::ptr::null(), std::ptr::from_ref);
        self.check(unsafe {
            prototype_play_document_with_wave_audition(self.0.as_ptr(), id, cursor, audition)
        })
    }

    pub fn audition_sequence_key(
        &mut self,
        part: SequencePart,
        pitch: u8,
        cursor: i64,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_audition_sequence_key(
                self.0.as_ptr(),
                part.channel,
                part.groups,
                pitch,
                cursor,
            )
        })
    }

    pub fn name(&self) -> String {
        unsafe { CStr::from_ptr(prototype_name(self.0.as_ptr())) }
            .to_string_lossy()
            .into_owned()
    }

    pub fn rename(&mut self, name: &str) -> Result<(), String> {
        let name = CString::new(name).map_err(|_| "Segment name contains a NUL byte")?;
        self.check(unsafe { prototype_rename(self.0.as_ptr(), name.as_ptr()) })
    }

    pub fn length(&self) -> i64 {
        unsafe { prototype_length(self.0.as_ptr()) }
    }

    pub fn notes(&self) -> Result<Vec<Note>, String> {
        let count = unsafe { prototype_note_count(self.0.as_ptr()) };
        (0..count)
            .map(|offset| {
                let mut note = Note::default();
                let success = unsafe { prototype_note(self.0.as_ptr(), offset, &mut note) };
                success
                    .then_some(note)
                    .ok_or_else(|| format!("Cannot read note {offset}"))
            })
            .collect()
    }

    pub fn timeline_track_order(&self, id: DocumentId) -> Result<Vec<u64>, String> {
        self.style_rows(|out, capacity, count| unsafe {
            prototype_timeline_track_order(self.0.as_ptr(), id, out, capacity, count)
        })
    }

    pub fn sequence_parts(&mut self) -> Result<Vec<SequencePart>, String> {
        let state = self.0.as_ptr();
        let mut count = 0;
        self.check(unsafe {
            prototype_sequence_parts(state, std::ptr::null_mut(), 0, &mut count)
        })?;
        if count == 0 {
            return Ok(Vec::new());
        }
        let mut parts = vec![SequencePart::default(); count];
        self.check(unsafe {
            prototype_sequence_parts(state, parts.as_mut_ptr(), parts.len(), &mut count)
        })?;
        parts.truncate(count);
        Ok(parts)
    }

    pub fn add_sequence_part(&mut self, groups: u32, channel: u32) -> Result<SequencePart, String> {
        let mut result = SequencePart::default();
        self.check(unsafe {
            prototype_add_sequence_part(self.0.as_ptr(), groups, channel, &mut result)
        })?;
        Ok(result)
    }

    pub fn sequence_controllers(&mut self, part: SequencePart) -> Result<Vec<Controller>, String> {
        let state = self.0.as_ptr();
        let mut count = 0;
        self.check(unsafe {
            prototype_sequence_controllers(
                state,
                part.track,
                part.channel,
                std::ptr::null_mut(),
                0,
                &mut count,
            )
        })?;
        if count == 0 {
            return Ok(Vec::new());
        }
        let mut list = vec![Controller::default(); count];
        self.check(unsafe {
            prototype_sequence_controllers(
                state,
                part.track,
                part.channel,
                list.as_mut_ptr(),
                list.len(),
                &mut count,
            )
        })?;
        list.truncate(count);
        Ok(list)
    }

    pub fn add_sequence_controller(
        &mut self,
        part: SequencePart,
        controller: Controller,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_add_sequence_controller(self.0.as_ptr(), part.track, part.channel, controller)
        })
    }

    pub fn sequence_curves(&mut self, part: SequencePart) -> Result<Vec<Curve>, String> {
        let state = self.0.as_ptr();
        let mut count = 0;
        self.check(unsafe {
            prototype_sequence_curves(
                state,
                part.track,
                part.channel,
                std::ptr::null_mut(),
                0,
                &mut count,
            )
        })?;
        if count == 0 {
            return Ok(Vec::new());
        }
        let mut list = vec![Curve::default(); count];
        self.check(unsafe {
            prototype_sequence_curves(
                state,
                part.track,
                part.channel,
                list.as_mut_ptr(),
                list.len(),
                &mut count,
            )
        })?;
        list.truncate(count);
        Ok(list)
    }

    pub fn write_sequence_curve(&mut self, mut curve: Curve, insert: bool) -> Result<u64, String> {
        self.check(unsafe { prototype_write_sequence_curve(self.0.as_ptr(), &mut curve, insert) })?;
        Ok(curve.index)
    }

    pub fn curve_time_fields(&self, curve: &Curve, row: u8) -> Result<[i64; 4], String> {
        let mut fields = [0; 4];
        let mut tick = 0;
        self.check(unsafe {
            prototype_curve_time_fields(
                self.0.as_ptr(),
                curve,
                row,
                fields.as_mut_ptr(),
                false,
                &mut tick,
            )
        })?;
        Ok(fields)
    }

    pub fn curve_tick(&self, curve: &Curve, row: u8, mut fields: [i64; 4]) -> Result<i64, String> {
        let mut tick = 0;
        self.check(unsafe {
            prototype_curve_time_fields(
                self.0.as_ptr(),
                curve,
                row,
                fields.as_mut_ptr(),
                true,
                &mut tick,
            )
        })?;
        Ok(tick)
    }

    pub fn add_tracks(&mut self, choices: u32) -> Result<(), String> {
        self.check(unsafe { prototype_add_tracks(self.0.as_ptr(), choices) })
    }

    pub fn tempo_entries(&mut self) -> Result<Vec<TempoEntry>, String> {
        let state = self.0.as_ptr();
        let mut count = 0;
        self.check(unsafe { prototype_tempo_entries(state, std::ptr::null_mut(), 0, &mut count) })?;
        if count == 0 {
            return Ok(Vec::new());
        }
        let mut entries = vec![TempoEntry::default(); count];
        self.check(unsafe {
            prototype_tempo_entries(state, entries.as_mut_ptr(), entries.len(), &mut count)
        })?;
        entries.truncate(count);
        Ok(entries)
    }

    pub fn insert_tempo(&mut self, track: u64, time: i64) -> Result<i64, String> {
        let mut index = -1;
        self.check(unsafe { prototype_insert_tempo(self.0.as_ptr(), track, time, &mut index) })?;
        Ok(index)
    }

    pub fn edit_tempo(&mut self, entry: TempoEntry) -> Result<(), String> {
        self.check(unsafe { prototype_edit_tempo(self.0.as_ptr(), &entry) })
    }

    pub fn meter_entries(&mut self) -> Result<Vec<MeterEntry>, String> {
        let state = self.0.as_ptr();
        let mut count = 0;
        self.check(unsafe { prototype_meter_entries(state, std::ptr::null_mut(), 0, &mut count) })?;
        if count == 0 {
            return Ok(Vec::new());
        }
        let mut entries = vec![MeterEntry::default(); count];
        self.check(unsafe {
            prototype_meter_entries(state, entries.as_mut_ptr(), entries.len(), &mut count)
        })?;
        entries.truncate(count);
        Ok(entries)
    }

    pub fn insert_meter(&mut self, track: u64, time: i64) -> Result<i64, String> {
        let mut index = -1;
        self.check(unsafe { prototype_insert_meter(self.0.as_ptr(), track, time, &mut index) })?;
        Ok(index)
    }

    pub fn edit_meter(&mut self, entry: MeterEntry) -> Result<(), String> {
        self.check(unsafe { prototype_edit_meter(self.0.as_ptr(), &entry) })
    }

    pub fn grid_lines(
        &mut self,
        id: DocumentId,
        track: Option<u64>,
        begin: i64,
        end: i64,
        minimum_gap: i64,
        output: &mut [GridLine],
    ) -> Result<usize, String> {
        let mut count = 0;
        self.check(unsafe {
            prototype_grid_lines(
                self.0.as_ptr(),
                id,
                track.unwrap_or(u64::MAX),
                begin,
                end,
                minimum_gap,
                output.as_mut_ptr(),
                output.len(),
                &mut count,
            )
        })?;
        Ok(count)
    }

    pub fn insert_sequence_note(
        &mut self,
        part: SequencePart,
        tick: i64,
        pitch: u8,
        snap: SnapMode,
    ) -> Result<(i64, u64), String> {
        let mut next_tick = tick;
        let mut index = 0;
        self.check(unsafe {
            prototype_insert_sequence_note(
                self.0.as_ptr(),
                part.track,
                part.channel,
                tick,
                pitch,
                snap as u8,
                &mut next_tick,
                &mut index,
            )
        })?;
        Ok((next_tick, index))
    }

    pub fn move_note(&mut self, note: Note, tick: i64) -> Result<u64, String> {
        let mut new_index = note.index;
        self.check(unsafe {
            prototype_move_note(
                self.0.as_ptr(),
                note.track,
                note.index,
                tick,
                &mut new_index,
            )
        })?;
        Ok(new_index)
    }

    pub fn snap_sequence(&self, track: u64, tick: i64, snap: SnapMode) -> Result<i64, String> {
        let mut snapped = tick;
        self.check(unsafe {
            prototype_snap_sequence(self.0.as_ptr(), track, tick, snap as u8, &mut snapped)
        })?;
        Ok(snapped)
    }

    pub fn change_sequence_notes(
        &mut self,
        part: SequencePart,
        changes: &mut [Note],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_change_sequence_notes(
                self.0.as_ptr(),
                part.track,
                part.channel,
                changes.as_mut_ptr(),
                changes.len(),
            )
        })
    }
    pub fn quantize_sequence_notes(
        &mut self,
        part: SequencePart,
        snap: SnapMode,
        selection: &mut [u64],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_quantize_sequence_notes(
                self.0.as_ptr(),
                part.track,
                part.channel,
                snap as u8,
                selection.as_mut_ptr(),
                selection.len(),
            )
        })
    }

    pub fn clipboard_can_paste(&self) -> bool {
        unsafe { prototype_clipboard_can_paste(self.0.as_ptr()) }
    }

    pub fn text_clipboard(&self) -> Result<String, String> {
        self.copy_string(unsafe { prototype_text_clipboard_read(self.0.as_ptr()) })
    }

    pub fn copy_text(&self, text: &str) -> Result<(), String> {
        let text = CString::new(text).map_err(|_| "Clipboard text cannot contain NUL")?;
        self.check(unsafe { prototype_text_clipboard_write(self.0.as_ptr(), text.as_ptr()) })
    }

    pub fn apply_note_batch(
        &mut self,
        part: SequencePart,
        options: NoteBatch,
        selection: &mut [u64],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_apply_note_batch(
                self.0.as_ptr(),
                part.track,
                part.channel,
                &options,
                selection.as_mut_ptr(),
                selection.len(),
            )
        })
    }

    pub fn band_events(&self, id: DocumentId) -> Result<Vec<BandEvent>, String> {
        let count = unsafe { prototype_band_event_count(self.0.as_ptr(), id) };
        (0..count)
            .map(|offset| {
                let mut event = NativeBandEvent::default();
                self.check(unsafe {
                    prototype_band_event(self.0.as_ptr(), id, offset, &mut event)
                })?;
                let name = unsafe { CStr::from_ptr(event.name) }
                    .to_string_lossy()
                    .into_owned();
                Ok(BandEvent {
                    address: event.address,
                    logical: event.logical,
                    physical: event.physical,
                    groups: event.groups,
                    name,
                    instruments: self.band_instruments(id, event.address)?,
                })
            })
            .collect()
    }

    pub fn band_instruments(
        &self,
        id: DocumentId,
        address: BandAddress,
    ) -> Result<Vec<BandInstrument>, String> {
        let count = unsafe { prototype_band_instrument_count(self.0.as_ptr(), id, address) };
        (0..count)
            .map(|offset| {
                let mut row = NativeBandInstrument::default();
                self.check(unsafe {
                    prototype_band_instrument(self.0.as_ptr(), id, address, offset, &mut row)
                })?;
                Ok(BandInstrument {
                    patch: row.patch,
                    pchannel: row.pchannel,
                    flags: row.flags,
                    priority: row.priority,
                    keys: row.keys,
                    transpose: row.transpose,
                    pan: row.pan,
                    volume: row.volume,
                    name: unsafe { CStr::from_ptr(row.name) }
                        .to_string_lossy()
                        .into_owned(),
                })
            })
            .collect()
    }

    pub fn set_band_mix(
        &mut self,
        id: DocumentId,
        address: BandAddress,
        channel: u32,
        pan: u8,
        volume: u8,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_band_set_mix(self.0.as_ptr(), id, address, channel, pan, volume)
        })
    }

    pub fn set_band_channels(
        &mut self,
        id: DocumentId,
        address: BandAddress,
        channels: &[u32],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_band_set_channels(
                self.0.as_ptr(),
                id,
                address,
                channels.as_ptr(),
                channels.len(),
            )
        })
    }

    pub fn set_band_keys(
        &mut self,
        id: DocumentId,
        address: BandAddress,
        channel: u32,
        keys: &[u32; 4],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_band_set_keys(self.0.as_ptr(), id, address, channel, keys.as_ptr())
        })
    }

    pub fn dls_instruments(&self, id: DocumentId) -> Result<Vec<DlsInstrument>, String> {
        let mut count = 0;
        self.check(unsafe {
            prototype_dls_instruments(self.0.as_ptr(), id, std::ptr::null_mut(), 0, &mut count)
        })?;
        let mut output: Vec<_> = (0..count).map(|_| NativeDlsInstrument::default()).collect();
        self.check(unsafe {
            prototype_dls_instruments(
                self.0.as_ptr(),
                id,
                output.as_mut_ptr(),
                output.len(),
                &mut count,
            )
        })?;
        output.truncate(count);
        output
            .into_iter()
            .map(|row| {
                Ok(DlsInstrument {
                    index: row.index,
                    bank: row.bank,
                    program: row.program,
                    name: self.copy_string(row.name)?,
                })
            })
            .collect()
    }

    pub fn assign_band_dls(
        &mut self,
        id: DocumentId,
        address: BandAddress,
        channel: u32,
        collection: DocumentId,
        instrument: u64,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_band_assign_dls(
                self.0.as_ptr(),
                id,
                address,
                channel,
                collection,
                instrument,
            )
        })
    }

    pub fn set_band_patch(
        &mut self,
        id: DocumentId,
        address: BandAddress,
        channel: u32,
        patch: u32,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_band_set_patch(self.0.as_ptr(), id, address, channel, patch)
        })
    }

    pub fn band_patch_name(&self, patch: u32) -> String {
        self.copy_string(unsafe { prototype_band_patch_name(self.0.as_ptr(), patch) })
            .unwrap_or_default()
    }

    pub fn dls_regions(
        &self,
        id: DocumentId,
        instrument: u64,
        audition_rate: u32,
    ) -> Result<Vec<DlsRegion>, String> {
        let mut count = 0;
        self.check(unsafe {
            prototype_dls_regions(
                self.0.as_ptr(),
                id,
                instrument,
                audition_rate,
                std::ptr::null_mut(),
                0,
                &mut count,
            )
        })?;
        let mut output: Vec<_> = (0..count).map(|_| NativeDlsRegion::default()).collect();
        self.check(unsafe {
            prototype_dls_regions(
                self.0.as_ptr(),
                id,
                instrument,
                audition_rate,
                output.as_mut_ptr(),
                output.len(),
                &mut count,
            )
        })?;
        output.truncate(count);
        output
            .into_iter()
            .map(|row| {
                Ok(DlsRegion {
                    index: row.index,
                    condition: row.condition,
                    loop_frames: [row.loop_start, row.loop_length],
                    wave: row.wave,
                    keys: [row.key_low, row.key_high],
                    velocity: [row.velocity_low, row.velocity_high],
                    unity_note: row.unity_note,
                    options: row.options,
                    key_group: row.key_group,
                    wave_name: self.copy_string(row.wave_name)?,
                })
            })
            .collect()
    }

    pub fn edit_dls_regions(
        &mut self,
        id: DocumentId,
        instrument: u64,
        operation: u8,
        target: u64,
    ) -> Result<Option<u64>, String> {
        let mut selected = u64::MAX;
        self.check(unsafe {
            prototype_dls_edit_regions(
                self.0.as_ptr(),
                id,
                instrument,
                operation,
                target,
                &mut selected,
            )
        })?;
        Ok((selected != u64::MAX).then_some(selected))
    }

    pub fn set_dls_range(
        &mut self,
        id: DocumentId,
        instrument: u64,
        region: u64,
        keys: [u16; 2],
        velocity: [u16; 2],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_dls_set_range(
                self.0.as_ptr(),
                id,
                instrument,
                region,
                keys[0],
                keys[1],
                velocity[0],
                velocity[1],
            )
        })
    }

    pub fn new_dls(&mut self, name: &str) -> Result<DocumentId, String> {
        let name = CString::new(name).map_err(|_| "Collection name contains a NUL byte")?;
        let mut id = 0;
        self.check(unsafe { prototype_new_dls(self.0.as_ptr(), name.as_ptr(), &mut id) })?;
        Ok(id)
    }

    pub fn dls_waves(&self, id: DocumentId) -> Result<Vec<String>, String> {
        let mut count = 0;
        self.check(unsafe {
            prototype_dls_waves(self.0.as_ptr(), id, std::ptr::null_mut(), 0, &mut count)
        })?;
        let mut output = vec![std::ptr::null(); count];
        self.check(unsafe {
            prototype_dls_waves(
                self.0.as_ptr(),
                id,
                output.as_mut_ptr(),
                output.len(),
                &mut count,
            )
        })?;
        output.truncate(count);
        output
            .into_iter()
            .map(|name| self.copy_string(name))
            .collect()
    }

    pub fn import_dls_wave(&mut self, id: DocumentId, path: &Path) -> Result<u64, String> {
        let path = path_argument(Some(path))?;
        let mut wave = 0;
        self.check(unsafe {
            prototype_dls_import_wave(self.0.as_ptr(), id, optional_ptr(path.as_ref()), &mut wave)
        })?;
        Ok(wave)
    }

    pub fn add_dls_instrument(
        &mut self,
        id: DocumentId,
        wave: u64,
        from_tree: bool,
    ) -> Result<u64, String> {
        let mut instrument = 0;
        self.check(unsafe {
            prototype_dls_add_instrument(self.0.as_ptr(), id, wave, from_tree, &mut instrument)
        })?;
        Ok(instrument)
    }

    pub fn set_dls_loop(
        &mut self,
        id: DocumentId,
        instrument: u64,
        region: u64,
        values: [u32; 2],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_dls_set_loop(
                self.0.as_ptr(),
                id,
                instrument,
                region,
                values[0],
                values[1],
            )
        })
    }

    pub fn audition_dls(
        &mut self,
        id: DocumentId,
        instrument: u64,
        region: Option<u64>,
        pitch: u8,
        audition_rate: u32,
    ) -> Result<bool, String> {
        let mut sounding = false;
        self.check(unsafe {
            prototype_dls_audition(
                self.0.as_ptr(),
                id,
                instrument,
                region.as_ref().map_or(std::ptr::null(), std::ptr::from_ref),
                pitch,
                audition_rate,
                &mut sounding,
            )
        })?;
        Ok(sounding)
    }

    pub fn stop_audition(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_stop_audition(self.0.as_ptr()) })
    }

    pub fn undo_document(&mut self, id: DocumentId, redo: bool) -> Result<(), String> {
        self.check(unsafe { prototype_document_undo(self.0.as_ptr(), id, redo) })
    }

    pub fn wave_info(&self, source: WaveSource) -> Result<WaveInfo, String> {
        let mut info = WaveInfo::default();
        self.check(unsafe {
            prototype_wave_info(self.0.as_ptr(), source.id, source.pool_index(), &mut info)
        })?;
        Ok(info)
    }

    pub fn wave_streaming(&self, id: DocumentId) -> Result<WaveStreaming, String> {
        let mut settings = WaveStreaming::default();
        self.check(unsafe { prototype_wave_get_streaming(self.0.as_ptr(), id, &mut settings) })?;
        Ok(settings)
    }

    pub fn set_wave_streaming(
        &mut self,
        id: DocumentId,
        settings: WaveStreaming,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_wave_set_streaming(self.0.as_ptr(), id, settings) })
    }

    pub fn wave_plot(
        &self,
        source: WaveSource,
        range: std::ops::Range<u64>,
        output: &mut [WavePoint],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_plot(
                self.0.as_ptr(),
                source.id,
                source.pool_index(),
                range.start,
                range.end,
                output.as_mut_ptr(),
                output.len(),
            )
        })
    }

    pub fn extract_dls_wave(&mut self, id: DocumentId, pool: u64) -> Result<DocumentId, String> {
        let mut destination = 0;
        self.check(unsafe {
            prototype_dls_extract_wave(self.0.as_ptr(), id, pool, &mut destination)
        })?;
        Ok(destination)
    }

    pub fn import_wave(&mut self, path: &Path) -> Result<DocumentId, String> {
        let path = path_argument(Some(path))?;
        let mut destination = 0;
        self.check(unsafe {
            prototype_wave_import(
                self.0.as_ptr(),
                optional_ptr(path.as_ref()),
                &mut destination,
            )
        })?;
        Ok(destination)
    }

    pub fn edit_wave(
        &mut self,
        source: WaveSource,
        percent: Option<u32>,
        range: std::ops::Range<u64>,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_edit_pcm(
                self.0.as_ptr(),
                source.id,
                source.pool_index(),
                percent
                    .as_ref()
                    .map_or(std::ptr::null(), std::ptr::from_ref),
                range.start,
                range.end,
            )
        })
    }

    pub fn wave_pcm_clipboard(
        &mut self,
        source: WaveSource,
        operation: u8,
        range: std::ops::Range<u64>,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_pcm_clipboard(
                self.0.as_ptr(),
                source.id,
                source.pool_index(),
                operation,
                range.start,
                range.end,
            )
        })
    }

    pub fn wave_pcm_can_paste(&self, source: WaveSource) -> bool {
        unsafe { prototype_wave_pcm_can_paste(self.0.as_ptr(), source.id, source.pool_index()) }
    }

    pub fn copy_wave_to_dls(
        &mut self,
        source: DocumentId,
        collection: DocumentId,
    ) -> Result<u64, String> {
        let mut pool = 0;
        self.check(unsafe {
            prototype_wave_copy_to_dls(self.0.as_ptr(), source, collection, &mut pool)
        })?;
        Ok(pool)
    }

    pub fn set_wave_loop(
        &mut self,
        id: DocumentId,
        range: std::ops::Range<u64>,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_wave_set_loop(self.0.as_ptr(), id, range.start, range.end) })
    }

    pub fn snap_wave_selection(
        &self,
        source: WaveSource,
        mut range: std::ops::Range<u64>,
    ) -> Result<std::ops::Range<u64>, String> {
        self.check(unsafe {
            prototype_wave_snap(
                self.0.as_ptr(),
                source.id,
                source.pool.as_ref().map_or(std::ptr::null(), |pool| pool),
                &mut range.start,
                &mut range.end,
            )
        })?;
        Ok(range)
    }

    pub fn wave_loop_tool(
        &mut self,
        id: DocumentId,
        operation: u8,
        range: std::ops::Range<u64>,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_loop_tool(self.0.as_ptr(), id, operation, range.start, range.end)
        })
    }

    pub fn audition_wave(
        &mut self,
        source: WaveSource,
        range: std::ops::Range<u64>,
        looping: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_audition(
                self.0.as_ptr(),
                source.id,
                source.pool_index(),
                range.start,
                range.end,
                looping,
            )
        })
    }

    pub fn wave_parts(&self, id: DocumentId) -> Result<Vec<WavePart>, String> {
        let mut count = 0;
        let state = self.0.as_ptr();
        self.check(unsafe {
            prototype_wave_part_views(state, id, std::ptr::null_mut(), 0, &mut count)
        })?;
        let mut rows = vec![WavePart::default(); count];
        if count > 0 {
            self.check(unsafe {
                prototype_wave_part_views(state, id, rows.as_mut_ptr(), rows.len(), &mut count)
            })?;
        }
        Ok(rows)
    }

    pub fn set_wave_part_visibility(
        &mut self,
        id: DocumentId,
        audition: WaveAudition,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_wave_part_set_visibility(self.0.as_ptr(), id, audition) })
    }

    pub fn wave_events(&self, id: DocumentId) -> Result<Vec<WaveEvent>, String> {
        let mut count = 0;
        let state = self.0.as_ptr();
        self.check(unsafe {
            prototype_wave_events(state, id, std::ptr::null_mut(), 0, &mut count)
        })?;
        let mut rows: Vec<WaveEvent> = Vec::with_capacity(count);
        if count > 0 {
            self.check(unsafe {
                prototype_wave_events(state, id, rows.as_mut_ptr(), rows.capacity(), &mut count)
            })?;
            unsafe { rows.set_len(count) };
        }
        Ok(rows)
    }

    pub fn place_wave(
        &mut self,
        id: DocumentId,
        source: DocumentId,
        target: Option<(WavePartAddress, u32, u32)>,
        tick: i64,
        frames: std::ops::Range<u64>,
    ) -> Result<WaveAddress, String> {
        let (part, layer, variations) = target.unwrap_or_default();
        let mut inserted = WaveAddress::default();
        self.check(unsafe {
            prototype_wave_place(
                self.0.as_ptr(),
                id,
                source,
                if target.is_some() {
                    &part
                } else {
                    std::ptr::null()
                },
                layer,
                variations,
                tick,
                frames.start,
                frames.end,
                target.is_some(),
                &mut inserted,
            )
        })?;
        Ok(inserted)
    }

    pub fn add_wave_part(
        &mut self,
        id: DocumentId,
        track: u64,
        pchannel: u32,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_wave_add_part(self.0.as_ptr(), id, track, pchannel) })
    }

    pub fn add_wave_layer(
        &mut self,
        id: DocumentId,
        part: WavePartAddress,
        layer: u32,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_wave_add_layer(self.0.as_ptr(), id, part, layer) })
    }

    pub fn move_wave(
        &mut self,
        id: DocumentId,
        source: WaveAddress,
        dest: (WavePartAddress, u32),
        tick: i64,
        resize: bool,
        preserve_subtick: bool,
    ) -> Result<WaveAddress, String> {
        let mut moved = WaveAddress::default();
        self.check(unsafe {
            prototype_wave_move(
                self.0.as_ptr(),
                id,
                source,
                dest.0,
                dest.1,
                tick,
                resize,
                preserve_subtick,
                &mut moved,
            )
        })?;
        Ok(moved)
    }

    pub fn wave_item_settings(
        &self,
        id: DocumentId,
        address: WaveAddress,
    ) -> Result<WaveItemSettings, String> {
        let mut output = WaveItemSettings::default();
        self.check(unsafe {
            prototype_wave_item_settings(self.0.as_ptr(), id, address, &mut output)
        })?;
        Ok(output)
    }

    pub fn set_wave_item_settings(
        &mut self,
        id: DocumentId,
        address: WaveAddress,
        settings: &WaveItemSettings,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_set_item_settings(self.0.as_ptr(), id, address, settings)
        })
    }

    pub fn wave_music_time(
        &self,
        id: DocumentId,
        track: u64,
        distance: bool,
        offset: bool,
        fields: &mut [i64; 4],
        value: &mut i64,
        write: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_music_time(
                self.0.as_ptr(),
                id,
                track,
                distance,
                offset,
                fields.as_mut_ptr(),
                write,
                value,
            )
        })
    }

    pub fn step_wave_music_time(
        &self,
        id: DocumentId,
        track: u64,
        distance: bool,
        logical: bool,
        fields: &mut [i64; 4],
        column: u8,
        increase: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_step_music_time(
                self.0.as_ptr(),
                id,
                track,
                distance,
                logical,
                fields.as_mut_ptr(),
                column,
                increase,
            )
        })
    }

    pub fn wave_length_reference(
        &self,
        id: DocumentId,
        start: i64,
        duration: i64,
    ) -> Result<i64, String> {
        let mut reference = 0;
        self.check(unsafe {
            prototype_wave_length_reference(self.0.as_ptr(), id, start, duration, &mut reference)
        })?;
        Ok(reference)
    }

    pub fn wave_loop_music_time(
        &self,
        id: DocumentId,
        track: u64,
        settings: WaveItemSettings,
        rate: u32,
        field: u8,
        fields: &mut [i64; 4],
        samples: &mut i64,
        write: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_loop_music_time(
                self.0.as_ptr(),
                id,
                track,
                settings.start,
                settings.loop_start,
                rate,
                field,
                fields.as_mut_ptr(),
                write,
                samples,
            )
        })
    }

    pub fn select_wave_variation(
        &mut self,
        choice: u8,
        sounding: Option<DocumentId>,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_wave_select_variation(self.0.as_ptr(), choice, sounding.unwrap_or(0))
        })
    }

    pub fn delete_wave(&mut self, id: DocumentId, address: WaveAddress) -> Result<(), String> {
        self.check(unsafe { prototype_wave_delete(self.0.as_ptr(), id, address) })
    }

    fn style_rows<T>(
        &self,
        read: impl Fn(*mut T, usize, &mut usize) -> bool,
    ) -> Result<Vec<T>, String> {
        let mut total = 0;
        self.check(read(std::ptr::null_mut(), 0, &mut total))?;
        let mut rows: Vec<T> = Vec::with_capacity(total);
        if total != 0 {
            self.check(read(rows.as_mut_ptr(), rows.capacity(), &mut total))?;
            unsafe {
                rows.set_len(total);
            }
        }
        Ok(rows)
    }

    pub fn style_tracks(&self, id: DocumentId) -> Result<Vec<u64>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_style_tracks(self.0.as_ptr(), id, out, cap, count)
        })
    }

    pub fn style_patterns(&self, source: StyleSource) -> Result<Vec<StylePattern>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_style_patterns(self.0.as_ptr(), source, out, cap, count)
        })
    }

    pub fn set_style_note_colour(
        &mut self,
        source: StyleSource,
        pattern: u64,
        reference: u64,
        display: u64,
        selected: bool,
        rgb: u32,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_style_set_note_colour(
                self.0.as_ptr(),
                source,
                pattern,
                reference,
                display,
                selected,
                rgb,
            )
        })
    }

    pub fn style_parts(&self, source: StyleSource, pattern: u64) -> Result<Vec<StylePart>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_style_parts(self.0.as_ptr(), source, pattern, out, cap, count)
        })
    }

    pub fn style_displays(
        &self,
        source: StyleSource,
        pattern: u64,
        reference: u64,
    ) -> Result<Vec<StyleDisplay>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_style_displays(self.0.as_ptr(), source, pattern, reference, out, cap, count)
        })
    }

    pub fn add_pattern_display(
        &mut self,
        source: StyleSource,
        reference: u64,
        variations: u32,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_pattern_add_display(self.0.as_ptr(), source, reference, variations)
        })
    }

    pub fn remove_pattern_display(
        &mut self,
        source: StyleSource,
        reference: u64,
        display: u64,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_pattern_remove_display(self.0.as_ptr(), source, reference, display)
        })
    }

    pub fn style_notes(
        &self,
        source: StyleSource,
        pattern: u64,
        part: u64,
    ) -> Result<Vec<StyleNote>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_style_notes(self.0.as_ptr(), source, pattern, part, out, cap, count)
        })
    }

    pub fn create_style(&mut self, name: &str) -> Result<DocumentId, String> {
        let name = CString::new(name).map_err(|_| "A Style name cannot contain NUL")?;
        let mut id = 0;
        self.check(unsafe { prototype_style_create(self.0.as_ptr(), name.as_ptr(), &mut id) })?;
        Ok(id)
    }

    pub fn add_style_pattern(
        &mut self,
        source: StyleSource,
        name: &str,
        motif: bool,
    ) -> Result<u64, String> {
        let name = CString::new(name).map_err(|_| "A Pattern name cannot contain NUL")?;
        let mut index = 0;
        self.check(unsafe {
            prototype_style_add_pattern(
                self.0.as_ptr(),
                source.document,
                name.as_ptr(),
                motif,
                &mut index,
            )
        })?;
        Ok(index)
    }

    pub fn unshare_style_part(
        &mut self,
        source: StyleSource,
        pattern: u64,
        part: u64,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_style_unshare_part(self.0.as_ptr(), source, pattern, part) })
    }

    pub fn set_style_variation(
        &mut self,
        source: StyleSource,
        pattern: u64,
        part: u64,
        row: u8,
        choices: u32,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_style_set_variation(self.0.as_ptr(), source, pattern, part, row, choices)
        })
    }

    pub fn style_drag_timing(
        &self,
        source: StyleSource,
        part: (u64, u64),
        index: u64,
        delta: i64,
        edge: u8,
        free_length: bool,
    ) -> Result<(i64, i32), String> {
        let mut tick = 0;
        let mut duration = 0;
        self.check(unsafe {
            prototype_style_drag_timing(
                self.0.as_ptr(),
                source,
                part.0,
                part.1,
                index,
                delta,
                edge,
                free_length,
                &mut tick,
                &mut duration,
            )
        })?;
        Ok((tick, duration))
    }

    pub fn update_style_note(
        &mut self,
        source: StyleSource,
        pattern: u64,
        part: u64,
        operation: u8,
        note: &StyleNote,
        snap: bool,
    ) -> Result<u64, String> {
        let mut index = 0;
        self.check(unsafe {
            prototype_style_update_note(
                self.0.as_ptr(),
                source,
                pattern,
                part,
                operation,
                note,
                snap,
                &mut index,
            )
        })?;
        Ok(index)
    }

    pub fn audition_style(
        &mut self,
        source: StyleSource,
        pattern: u64,
        variation: u8,
        looping: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_style_audition(self.0.as_ptr(), source, pattern, variation, looping)
        })
    }

    pub fn style_player_settings(
        &self,
        selected: Option<DocumentId>,
    ) -> Result<StylePlayerSettings, String> {
        let mut result = StylePlayerSettings::default();
        self.check(unsafe {
            prototype_style_player_settings(self.0.as_ptr(), selected.unwrap_or(0), &mut result)
        })?;
        Ok(result)
    }

    pub fn compose_style(
        &mut self,
        name: &str,
        settings: &StylePlayerSettings,
        preview: bool,
    ) -> Result<DocumentId, String> {
        let name = CString::new(name).map_err(|_| "The Segment name cannot contain NUL")?;
        let mut id = 0;
        self.check(unsafe {
            prototype_style_player_compose(
                self.0.as_ptr(),
                name.as_ptr(),
                settings,
                preview,
                &mut id,
            )
        })?;
        Ok(id)
    }

    pub fn replay_style_player(&mut self, saved: DocumentId) -> Result<(), String> {
        self.check(unsafe { prototype_style_player_replay(self.0.as_ptr(), saved) })
    }

    pub fn preview_style_player_motif(
        &mut self,
        style: DocumentId,
        pattern: u64,
        band: u64,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_style_player_motif_preview(self.0.as_ptr(), style, pattern, band)
        })
    }

    pub fn stop_style_player_preview(&mut self, motif: bool, clear: bool) -> Result<(), String> {
        self.check(unsafe { prototype_style_player_stop_preview(self.0.as_ptr(), motif, clear) })
    }

    pub fn style_player_preview(&self) -> Result<StylePlayerPreview, String> {
        let mut result = StylePlayerPreview::default();
        self.check(unsafe { prototype_style_player_preview_status(self.0.as_ptr(), &mut result) })?;
        Ok(result)
    }

    pub fn style_bands(&self, id: DocumentId) -> Result<Vec<StyleBand>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_style_bands(self.0.as_ptr(), id, out, cap, count)
        })
    }

    pub fn motif_timing(&self, id: DocumentId, pattern: u64) -> Result<MotifTiming, String> {
        let mut output = MotifTiming::default();
        self.check(unsafe {
            prototype_style_motif_timing(self.0.as_ptr(), id, pattern, &mut output)
        })?;
        Ok(output)
    }

    pub fn set_motif_timing(
        &mut self,
        id: DocumentId,
        pattern: u64,
        timing: MotifTiming,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_style_set_motif_timing(self.0.as_ptr(), id, pattern, timing)
        })
    }

    pub fn set_motif_boundary(
        &mut self,
        id: DocumentId,
        pattern: u64,
        mode: u8,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_style_set_motif_boundary(self.0.as_ptr(), id, pattern, mode)
        })
    }

    pub fn add_style_band(&mut self, id: DocumentId, name: &str) -> Result<BandAddress, String> {
        let name = CString::new(name).map_err(|_| "The Band name cannot contain NUL")?;
        let mut output = BandAddress::default();
        self.check(unsafe {
            prototype_style_add_band(self.0.as_ptr(), id, name.as_ptr(), &mut output)
        })?;
        Ok(output)
    }

    pub fn set_style_default_band(&mut self, id: DocumentId, band: u64) -> Result<(), String> {
        self.check(unsafe { prototype_style_default_band(self.0.as_ptr(), id, band) })
    }

    pub fn band_name(&self, id: DocumentId, address: BandAddress) -> Result<String, String> {
        let value = unsafe { prototype_owned_band_name(self.0.as_ptr(), id, address) };
        self.check(!value.is_null())?;
        Ok(unsafe { CStr::from_ptr(value) }
            .to_string_lossy()
            .into_owned())
    }

    pub fn set_style_groove(
        &mut self,
        source: StyleSource,
        pattern: u64,
        range: [u32; 2],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_style_set_groove(self.0.as_ptr(), source, pattern, range[0], range[1])
        })
    }

    pub fn launch_motif(
        &mut self,
        style: DocumentId,
        pattern: u64,
        host: Option<DocumentId>,
        cursor: i64,
        variation: u8,
    ) -> Result<u64, String> {
        let mut token = 0;
        self.check(unsafe {
            prototype_motif_launch(
                self.0.as_ptr(),
                style,
                pattern,
                host.unwrap_or(0),
                cursor,
                variation,
                &mut token,
            )
        })?;
        Ok(token)
    }

    pub fn stop_motif(&mut self, token: u64) -> Result<(), String> {
        self.check(unsafe { prototype_motif_stop(self.0.as_ptr(), token) })
    }

    pub fn harmony_tracks(&self, id: DocumentId) -> Result<Vec<HarmonyTrack>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_harmony_tracks(self.0.as_ptr(), id, out, cap, count)
        })
    }

    pub fn harmony_events(
        &self,
        id: DocumentId,
        track: HarmonyTrack,
    ) -> Result<Vec<HarmonyEvent>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_harmony_events(self.0.as_ptr(), id, track, out, cap, count)
        })
    }

    pub fn harmony_chord(
        &self,
        id: DocumentId,
        track: u64,
        event: u64,
        level: u8,
    ) -> Result<SubChord, String> {
        let mut value = SubChord::default();
        self.check(unsafe {
            prototype_harmony_chord(self.0.as_ptr(), id, track, event, level, &mut value)
        })?;
        Ok(value)
    }

    pub fn edit_chord(
        &mut self,
        id: DocumentId,
        event: (u64, u64, i64),
        name: &str,
        levels: &[SubChord; 4],
        changed: u8,
    ) -> Result<(), String> {
        let name = CString::new(name).map_err(|_| "The Chord name cannot contain NUL")?;
        self.check(unsafe {
            prototype_harmony_edit_chord(
                self.0.as_ptr(),
                id,
                event.0,
                event.1,
                event.2,
                name.as_ptr(),
                levels.as_ptr(),
                changed,
            )
        })
    }

    pub fn edit_signpost(
        &mut self,
        id: DocumentId,
        track: u64,
        event: u64,
        time: i64,
        mask: u32,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_harmony_signpost(self.0.as_ptr(), id, track, event, time, mask)
        })
    }

    pub fn assign_harmony_source(
        &mut self,
        id: DocumentId,
        track: HarmonyTrack,
        event: u64,
        time: i64,
        source: DocumentId,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_harmony_assign(self.0.as_ptr(), id, track, event, time, source)
        })
    }

    pub fn delete_harmony_event(
        &mut self,
        id: DocumentId,
        track: HarmonyTrack,
        event: u64,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_harmony_delete(self.0.as_ptr(), id, track, event) })
    }

    pub fn compose_chords(&mut self, id: DocumentId, track: u64, seed: u32) -> Result<(), String> {
        self.check(unsafe { prototype_harmony_compose(self.0.as_ptr(), id, track, seed) })
    }

    pub fn set_style_track_seed(
        &mut self,
        id: DocumentId,
        track: u64,
        seed: Option<u32>,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_style_track_seed(
                self.0.as_ptr(),
                id,
                track,
                seed.is_some(),
                seed.unwrap_or(1),
            )
        })
    }

    pub fn create_chord_map(&mut self, name: &str) -> Result<DocumentId, String> {
        let name = CString::new(name).map_err(|_| "A ChordMap name cannot contain NUL")?;
        let mut id = 0;
        self.check(unsafe { prototype_chordmap_new(self.0.as_ptr(), name.as_ptr(), &mut id) })?;
        Ok(id)
    }

    pub fn chord_map_nodes(&self, id: DocumentId) -> Result<Vec<ChordMapNode>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_chordmap_nodes(self.0.as_ptr(), id, out, cap, count)
        })
    }

    pub fn chord_map_edges(&self, id: DocumentId, node: u16) -> Result<Vec<ChordMapEdge>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_chordmap_edges(self.0.as_ptr(), id, node, out, cap, count)
        })
    }

    pub fn add_chord_map_node(&mut self, id: DocumentId, palette: u16) -> Result<u16, String> {
        let mut node = 0;
        self.check(unsafe {
            prototype_chordmap_add_node(self.0.as_ptr(), id, palette, &mut node)
        })?;
        Ok(node)
    }

    pub fn move_chord_map_node(
        &mut self,
        id: DocumentId,
        node: u16,
        position: (i32, i32),
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_chordmap_move_node(self.0.as_ptr(), id, node, position.0, position.1)
        })
    }

    pub fn delete_chord_map_node(&mut self, id: DocumentId, node: u16) -> Result<(), String> {
        self.check(unsafe { prototype_chordmap_delete_node(self.0.as_ptr(), id, node) })
    }

    pub fn set_chord_map_edge(
        &mut self,
        id: DocumentId,
        node: u16,
        index: u64,
        edge: ChordMapEdge,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_chordmap_set_edge(self.0.as_ptr(), id, node, index, edge) })
    }

    pub fn delete_chord_map_edge(
        &mut self,
        id: DocumentId,
        node: u16,
        index: u64,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_chordmap_delete_edge(self.0.as_ptr(), id, node, index) })
    }

    pub fn add_chord_map_signpost(
        &mut self,
        id: DocumentId,
        node: u16,
        mask: u32,
        cadence: Option<u16>,
    ) -> Result<(), String> {
        let mut index = 0;
        let cadence = cadence
            .as_ref()
            .map_or(std::ptr::null(), std::ptr::from_ref);
        self.check(unsafe {
            prototype_chordmap_signpost(self.0.as_ptr(), id, node, mask, cadence, &mut index)
        })
    }

    pub fn timed_tracks(&self, id: DocumentId) -> Result<Vec<TimedTrack>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_timed_tracks(self.0.as_ptr(), id, out, cap, count)
        })?
        .into_iter()
        .map(|row| {
            let kind = match row.kind {
                0 => TimedKind::Command,
                1 => TimedKind::Lyric,
                2 => TimedKind::Marker,
                3 => TimedKind::Mute,
                4 => TimedKind::Trigger,
                5 => TimedKind::Script,
                _ => return Err("Unknown timed Track kind".into()),
            };
            Ok(TimedTrack {
                index: row.index,
                kind,
            })
        })
        .collect()
    }

    pub fn timed_events(
        &self,
        id: DocumentId,
        track: TimedTrack,
    ) -> Result<Vec<TimedEvent>, String> {
        let rows = self.style_rows(|out, cap, count| unsafe {
            prototype_timed_events(self.0.as_ptr(), id, track, out, cap, count)
        })?;
        Ok(rows
            .into_iter()
            .map(|row| TimedEvent {
                index: row.index,
                time: row.time,
                logical: row.logical,
                fields: row.fields,
                text: self.copy_string(row.text).unwrap_or_default(),
                reference: row.reference,
                reference_name: self.copy_string(row.reference_name).unwrap_or_default(),
                anchor: row.anchor,
            })
            .collect())
    }

    pub fn edit_timed_event(
        &mut self,
        id: DocumentId,
        track: TimedTrack,
        value: &TimedEvent,
    ) -> Result<(), String> {
        let text =
            CString::new(value.text.as_str()).map_err(|_| "Event text cannot contain NUL")?;
        let row = NativeTimedEvent {
            index: value.index,
            time: value.time,
            logical: value.logical,
            fields: value.fields,
            text: text.as_ptr(),
            reference: value.reference,
            reference_name: std::ptr::null(),
            anchor: value.anchor,
        };
        self.check(unsafe { prototype_timed_edit(self.0.as_ptr(), id, track, &row) })
    }

    pub fn delete_timed_event(
        &mut self,
        id: DocumentId,
        track: TimedTrack,
        event: u64,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_timed_delete(self.0.as_ptr(), id, track, event) })
    }

    pub fn place_timed_events(
        &mut self,
        id: DocumentId,
        track: TimedTrack,
        events: &mut [u64],
        delta: i64,
        copy: bool,
    ) -> Result<bool, String> {
        let mut changed = false;
        self.check(unsafe {
            prototype_timed_place(
                self.0.as_ptr(),
                id,
                track,
                events.as_mut_ptr(),
                events.len(),
                delta,
                copy,
                &mut changed,
            )
        })?;
        Ok(changed)
    }

    pub fn copy_timed_events(
        &mut self,
        id: DocumentId,
        track: TimedTrack,
        events: &[u64],
        cut: bool,
        whole_row: bool,
    ) -> Result<(), String> {
        let (copy, flag): (
            unsafe extern "C" fn(
                *mut NativePrototype,
                DocumentId,
                u64,
                *const u64,
                usize,
                bool,
            ) -> bool,
            bool,
        ) = match track.kind {
            TimedKind::Trigger => (prototype_copy_triggers, cut),
            TimedKind::Script if !cut => (prototype_copy_script_routines, whole_row),
            _ => return Ok(()),
        };
        self.check(unsafe {
            copy(
                self.0.as_ptr(),
                id,
                track.index,
                events.as_ptr(),
                events.len(),
                flag,
            )
        })
    }

    pub fn timed_paste_count(&self, id: DocumentId, track: TimedTrack, beat: i64) -> usize {
        let count = match track.kind {
            TimedKind::Trigger => prototype_trigger_paste_count,
            TimedKind::Script => prototype_script_paste_count,
            _ => return 0,
        };
        unsafe { count(self.0.as_ptr(), id, track.index, beat) }
    }

    pub fn prepare_script_paste(
        &mut self,
        id: DocumentId,
        track: TimedTrack,
        beat: i64,
    ) -> Result<Option<String>, String> {
        let mut missing = std::ptr::null();
        self.check(unsafe {
            prototype_prepare_script_paste(self.0.as_ptr(), id, track.index, beat, &mut missing)
        })?;
        Ok((!missing.is_null())
            .then(|| unsafe { CStr::from_ptr(missing) }.to_string_lossy().into_owned()))
    }

    pub fn resolve_script_paste(
        &mut self,
        path: Option<&Path>,
    ) -> Result<(Option<DocumentId>, Option<String>), String> {
        let path = path_argument(path)?;
        let mut missing = std::ptr::null();
        let mut imported = 0;
        self.check(unsafe {
            prototype_resolve_script_paste(
                self.0.as_ptr(),
                optional_ptr(path.as_ref()),
                &mut imported,
                &mut missing,
            )
        })?;
        let missing = (!missing.is_null())
            .then(|| unsafe { CStr::from_ptr(missing) }.to_string_lossy().into_owned());
        Ok(((imported != 0).then_some(imported), missing))
    }

    pub fn paste_timed_events(
        &mut self,
        id: DocumentId,
        track: TimedTrack,
        beat: i64,
        overwrite: bool,
    ) -> Result<Vec<u64>, String> {
        let paste = match track.kind {
            TimedKind::Trigger => prototype_paste_triggers,
            TimedKind::Script => prototype_paste_script_routines,
            _ => return Ok(Vec::new()),
        };
        let mut selection = vec![0; self.timed_paste_count(id, track, beat)];
        if !selection.is_empty() {
            self.check(unsafe {
                paste(
                    self.0.as_ptr(),
                    id,
                    track.index,
                    beat,
                    overwrite,
                    selection.as_mut_ptr(),
                    selection.len(),
                )
            })?;
        }
        Ok(selection)
    }

    pub fn param_lanes(&self, id: DocumentId) -> Result<Vec<(ParamLane, Vec<ParamCurve>)>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_param_lanes(self.0.as_ptr(), id, out, cap, count)
        })?
        .into_iter()
        .map(|lane| {
            let curves = if lane.kind == 0 {
                Vec::new()
            } else {
                self.style_rows(|out, cap, count| unsafe {
                    prototype_param_curves(self.0.as_ptr(), id, lane.address, out, cap, count)
                })?
            };
            Ok((lane, curves))
        })
        .collect()
    }

    pub fn param_targets(&self, id: DocumentId) -> Result<Vec<ParamTarget>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_param_targets(self.0.as_ptr(), id, out, cap, count)
        })?
        .into_iter()
        .map(|mut raw: NativeParamTarget| {
            let name = self.copy_string(raw.name)?;
            raw.name = std::ptr::null();
            Ok(ParamTarget { name, raw })
        })
        .collect()
    }

    pub fn set_parameter_track_flag(
        &mut self,
        id: DocumentId,
        track: u64,
        clock_time: bool,
        enabled: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_param_track_flag(self.0.as_ptr(), id, track, clock_time, enabled)
        })
    }

    pub fn parameter_track_properties(
        &self,
        id: DocumentId,
        address: ParamAddress,
    ) -> Result<ParamTrackProperties, String> {
        let mut raw = NativeParamTrackProperties::default();
        self.check(unsafe {
            prototype_param_track_properties(self.0.as_ptr(), id, address, &mut raw)
        })?;
        Ok(ParamTrackProperties {
            groups: raw.groups,
            play_enabled: raw.play_enabled,
            clock_time: raw.clock_time,
            object: self.copy_string(raw.object)?,
            channels: self.copy_string(raw.channels)?,
            address: self.copy_string(raw.address)?,
            time_format: self.copy_string(raw.time_format)?,
            issue: self.copy_string(raw.issue)?,
        })
    }

    pub fn set_parameter_track_group(
        &mut self,
        id: DocumentId,
        track: u64,
        group: u32,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_param_track_group(self.0.as_ptr(), id, track, group) })
    }

    pub fn add_parameter(
        &mut self,
        id: DocumentId,
        track: u64,
        target: &ParamTarget,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_param_add(self.0.as_ptr(), id, track, target.raw) })
    }

    pub fn write_parameter_curve(
        &mut self,
        id: DocumentId,
        lane: ParamAddress,
        curve: ParamCurve,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_param_set_curve(self.0.as_ptr(), id, lane, curve) })
    }

    pub fn delete_parameter_lane(&mut self, id: DocumentId, lane: ParamAddress) -> Result<(), String> {
        self.check(unsafe { prototype_param_delete_lane(self.0.as_ptr(), id, lane) })
    }

    pub fn default_parameter_curve(&self, id: DocumentId, track: u64, tick: i64) -> Result<ParamCurve, String> {
        let mut curve = std::mem::MaybeUninit::uninit();
        self.check(unsafe { prototype_param_default_curve(self.0.as_ptr(), id, track, tick, curve.as_mut_ptr()) })?;
        Ok(unsafe { curve.assume_init() })
    }

    pub fn delete_parameter_curve(
        &mut self,
        id: DocumentId,
        lane: ParamAddress,
        index: u64,
    ) -> Result<(), String> {
        self.check(unsafe { prototype_param_delete_curve(self.0.as_ptr(), id, lane, index) })
    }

    pub fn move_echo_curves(
        &mut self,
        id: DocumentId,
        lane: ParamAddress,
        indices: &[usize],
        movement: ParamMove,
        copy: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_move_echo_curves(self.0.as_ptr(), id, lane, indices.as_ptr(), indices.len(), movement, copy)
        })
    }

    pub fn edit_echo_group(
        &mut self,
        id: DocumentId,
        lane: ParamAddress,
        indices: &[usize],
        edit: EchoGroupEdit,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_edit_echo_group(
                self.0.as_ptr(),
                id,
                lane,
                indices.as_ptr(),
                indices.len(),
                edit,
            )
        })
    }

    pub fn mark_range(
        &mut self,
        id: DocumentId,
        track: u64,
        enter: bool,
        range: std::ops::Range<i64>,
        pulse: u8,
        mark: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_marker_range(
                self.0.as_ptr(),
                id,
                track,
                enter,
                range.start,
                range.end,
                pulse,
                mark,
            )
        })
    }

    pub fn set_mute_range(
        &mut self,
        id: DocumentId,
        track: u64,
        channels: (u32, u32),
        range: std::ops::Range<i64>,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_mute_interval(
                self.0.as_ptr(),
                id,
                track,
                channels.0,
                range.start,
                range.end,
                channels.1,
            )
        })
    }

    pub fn lyric_status(&self) -> Result<Option<(i64, String)>, String> {
        let mut time = 0;
        let mut text = std::ptr::null();
        self.check(unsafe { prototype_lyric_status(self.0.as_ptr(), &mut time, &mut text) })?;
        Ok((!text.is_null()).then(|| {
            (
                time,
                unsafe { CStr::from_ptr(text) }
                    .to_string_lossy()
                    .into_owned(),
            )
        }))
    }

    pub fn create_script(&mut self, name: &str) -> Result<DocumentId, String> {
        let name = CString::new(name).map_err(|_| "A Script name cannot contain NUL")?;
        let mut id = 0;
        self.check(unsafe { prototype_script_create(self.0.as_ptr(), name.as_ptr(), &mut id) })?;
        Ok(id)
    }

    pub fn script_source(&self, id: DocumentId) -> Result<String, String> {
        let mut value = std::ptr::null();
        self.check(unsafe { prototype_script_source(self.0.as_ptr(), id, &mut value) })?;
        Ok(unsafe { CStr::from_ptr(value) }
            .to_string_lossy()
            .into_owned())
    }

    pub fn set_script_source(&mut self, id: DocumentId, source: &str) -> Result<(), String> {
        let source = CString::new(source).map_err(|_| "Script source cannot contain NUL")?;
        self.check(unsafe { prototype_script_set_source(self.0.as_ptr(), id, source.as_ptr()) })
    }

    pub fn script_routines(&self, id: DocumentId) -> Result<Vec<ScriptRoutine>, String> {
        let rows = self.style_rows(|out, cap, count| unsafe {
            prototype_script_routines(self.0.as_ptr(), id, out, cap, count)
        })?;
        Ok(rows
            .into_iter()
            .map(|row| ScriptRoutine {
                name: unsafe { CStr::from_ptr(row.name) }
                    .to_string_lossy()
                    .into_owned(),
                issue: unsafe { CStr::from_ptr(row.issue) }
                    .to_string_lossy()
                    .into_owned(),
                line: row.line,
            })
            .collect())
    }

    pub fn call_script(&mut self, id: DocumentId, name: &str) -> Result<bool, String> {
        let name = CString::new(name).map_err(|_| "A routine name cannot contain NUL")?;
        let mut queued_primary = false;
        self.check(unsafe {
            prototype_script_call_with_transport(
                self.0.as_ptr(),
                id,
                name.as_ptr(),
                &mut queued_primary,
            )
        })?;
        Ok(queued_primary)
    }

    pub fn script_messages(&self) -> Result<Vec<ScriptMessage>, String> {
        let rows = self.style_rows(|out, cap, count| unsafe {
            prototype_script_messages(self.0.as_ptr(), out, cap, count)
        })?;
        Ok(rows
            .into_iter()
            .map(|row| ScriptMessage {
                sequence: row.sequence,
                time: row.time,
                frame: row.frame,
                text: unsafe { CStr::from_ptr(row.text) }
                    .to_string_lossy()
                    .into_owned(),
                error: row.error,
            })
            .collect())
    }

    pub fn clear_script_messages(&mut self) {
        unsafe { prototype_clear_script_messages(self.0.as_ptr()) }
    }

    pub fn script_primary(&self) -> Result<Option<(u64, DocumentId)>, String> {
        let (mut token, mut id) = (0, 0);
        self.check(unsafe { prototype_script_primary(self.0.as_ptr(), &mut token, &mut id) })?;
        Ok((token != 0 && id != 0).then_some((token, id)))
    }

    pub fn copy_sequence_notes(
        &mut self,
        part: SequencePart,
        indices: &[u64],
        cut: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_copy_sequence_notes(
                self.0.as_ptr(),
                part.track,
                part.channel,
                indices.as_ptr(),
                indices.len(),
                cut,
            )
        })
    }

    pub fn delete_sequence_notes(
        &mut self,
        part: SequencePart,
        indices: &[u64],
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_delete_sequence_notes(
                self.0.as_ptr(),
                part.track,
                part.channel,
                indices.as_ptr(),
                indices.len(),
            )
        })
    }

    pub fn paste_sequence(
        &mut self,
        part: SequencePart,
        tick: i64,
        overwrite: bool,
    ) -> Result<Vec<u64>, String> {
        let state = self.0.as_ptr();
        self.check(unsafe {
            prototype_paste_sequence(state, part.track, part.channel, tick, overwrite)
        })?;
        let count = unsafe { prototype_pasted_note_count(state) };
        Ok((0..count)
            .map(|offset| unsafe { prototype_pasted_note(state, offset) })
            .collect())
    }

    pub fn undo(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_undo(self.0.as_ptr()) })
    }

    pub fn redo(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_redo(self.0.as_ptr()) })
    }

    pub fn save(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_save(self.0.as_ptr()) })
    }

    pub fn play(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_play(self.0.as_ptr()) })
    }

    pub fn stop(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_stop(self.0.as_ptr()) })
    }

    pub fn stop_transport(&mut self, stop_followers: bool) -> Result<(), String> {
        self.check(unsafe { prototype_stop_transport(self.0.as_ptr(), stop_followers) })
    }

    pub fn stop_at_boundary(
        &mut self,
        boundary: StopBoundary,
        stop_followers: bool,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_stop_at_boundary(self.0.as_ptr(), boundary as u8, stop_followers)
        })
    }

    pub fn start_secondary(
        &mut self,
        id: DocumentId,
        host: Option<DocumentId>,
        slot: usize,
        options: SecondaryOptions,
    ) -> Result<u64, String> {
        let mut token = 0;
        self.check(unsafe {
            prototype_start_secondary(
                self.0.as_ptr(),
                id,
                host.unwrap_or_default(),
                slot,
                &options,
                &mut token,
            )
        })?;
        Ok(token)
    }

    pub fn start_secondary_motif(
        &mut self,
        id: DocumentId,
        pattern: u64,
        host: Option<DocumentId>,
        cursor: i64,
        slot: usize,
        options: SecondaryOptions,
    ) -> Result<u64, String> {
        let mut token = 0;
        self.check(unsafe {
            prototype_secondary_motif(
                self.0.as_ptr(),
                id,
                pattern,
                host.unwrap_or(0),
                cursor,
                slot,
                &options,
                &mut token,
            )
        })?;
        Ok(token)
    }

    pub fn stop_secondary(&mut self, slot: usize, immediate: bool) -> Result<(), String> {
        self.check(unsafe { prototype_stop_secondary(self.0.as_ptr(), slot, immediate) })
    }

    pub fn secondary_status(&self, slot: usize) -> Result<SecondaryStatus, String> {
        let mut status = SecondaryStatus::default();
        self.check(unsafe { prototype_secondary_status(self.0.as_ptr(), slot, &mut status) })?;
        Ok(status)
    }

    pub fn request_transition(&mut self, request: Transition) -> Result<(u64, bool), String> {
        let mut token = 0;
        let mut appended = false;
        self.check(unsafe {
            prototype_request_transition(self.0.as_ptr(), &request, &mut token, &mut appended)
        })?;
        Ok((token, appended))
    }

    pub fn transition_status(&self, token: u64) -> Result<TransitionPhase, String> {
        let mut phase = 0;
        self.check(unsafe { prototype_transition_status(self.0.as_ptr(), token, &mut phase) })?;
        Ok(match phase {
            1 => TransitionPhase::Waiting,
            2 => TransitionPhase::Bridge,
            3 => TransitionPhase::Started,
            4 => TransitionPhase::Cancelled,
            _ => TransitionPhase::Idle,
        })
    }

    pub fn end_capture(&mut self, wave: bool, cancel: bool) -> Result<(), String> {
        self.check(unsafe { prototype_end_capture(self.0.as_ptr(), wave, cancel) })
    }

    pub fn poll_capture(&mut self, wave: bool) -> Result<CapturePhase, String> {
        let mut phase = 0;
        self.check(unsafe { prototype_poll_capture(self.0.as_ptr(), wave, &mut phase) })?;
        Ok(match phase {
            1 => CapturePhase::Armed,
            2 => CapturePhase::Recording,
            3 => CapturePhase::Finalizing,
            4 => CapturePhase::Saved,
            5 => CapturePhase::Cancelled,
            _ => CapturePhase::Idle,
        })
    }

    pub fn begin_audio_export(
        &mut self,
        id: DocumentId,
        path: &Path,
        begin: i64,
        end: i64,
        rate: f64,
    ) -> Result<(), String> {
        let path =
            CString::new(path.as_os_str().as_encoded_bytes()).map_err(|error| error.to_string())?;
        self.check(unsafe {
            prototype_begin_audio_export(self.0.as_ptr(), id, path.as_ptr(), begin, end, rate)
        })
    }

    pub fn cancel_audio_export(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_cancel_audio_export(self.0.as_ptr()) })
    }

    pub fn poll_audio_export(&mut self) -> Result<(AudioExportPhase, f64), String> {
        let mut phase = 0;
        let mut fraction = 0.0;
        self.check(unsafe {
            prototype_poll_audio_export(self.0.as_ptr(), &mut phase, &mut fraction)
        })?;
        let phase = match phase {
            1 => AudioExportPhase::Preparing,
            2 => AudioExportPhase::Rendering,
            3 => AudioExportPhase::Cancelling,
            4 => AudioExportPhase::Publishing,
            5 => AudioExportPhase::Saved,
            6 => AudioExportPhase::Cancelled,
            _ => AudioExportPhase::Idle,
        };
        Ok((phase, fraction))
    }

    pub fn open_external_output(
        &mut self,
        sample_rate: u32,
        maximum_frames: i32,
        device: &str,
    ) -> Result<ExternalOutput, String> {
        let device = CString::new(device).map_err(|_| "Device name contains a NUL byte")?;
        let output = NonNull::new(unsafe {
            prototype_open_external_output(
                self.0.as_ptr(),
                f64::from(sample_rate),
                maximum_frames,
                device.as_ptr(),
            )
        });
        self.check(output.is_some())?;
        Ok(ExternalOutput(output.unwrap()))
    }

    pub fn close_external_output(&mut self) {
        unsafe { prototype_close_external_output(self.0.as_ptr()) }
    }

    pub fn audio_status(&mut self) -> Result<AudioStatus, String> {
        let mut status = AudioStatus::default();
        self.check(unsafe { prototype_audio_status(self.0.as_ptr(), &mut status) })?;
        Ok(status)
    }

    pub fn score_seconds(&self, id: DocumentId, tick: i64) -> Result<f64, String> {
        let mut seconds = 0.0;
        self.check(unsafe { prototype_score_seconds(self.0.as_ptr(), id, tick, &mut seconds) })?;
        Ok(seconds)
    }

    pub fn score_ticks(&self, id: DocumentId, seconds: f64) -> Result<i64, String> {
        let mut tick = 0;
        self.check(unsafe { prototype_score_ticks(self.0.as_ptr(), id, seconds, &mut tick) })?;
        Ok(tick)
    }

    pub fn score_clock_ticks(&self, id: DocumentId, values: &mut [i64]) -> Result<(), String> {
        self.check(unsafe {
            prototype_convert_score_clock(
                self.0.as_ptr(),
                id,
                values.as_mut_ptr(),
                values.len(),
                true,
            )
        })
    }

    pub fn score_clock_milliseconds(&self, id: DocumentId, mut tick: i64) -> Result<i64, String> {
        self.check(unsafe {
            prototype_convert_score_clock(self.0.as_ptr(), id, &mut tick, 1, false)
        })?;
        Ok(tick)
    }

    pub fn clock_marks(
        &self,
        id: DocumentId,
        begin: i64,
        end: i64,
        maximum: usize,
    ) -> Result<Vec<ClockMark>, String> {
        self.style_rows(|output, capacity, count| unsafe {
            prototype_clock_marks(
                self.0.as_ptr(),
                id,
                begin,
                end,
                maximum,
                output,
                capacity,
                count,
            )
        })
    }

    pub fn enable_callback_profiling(&mut self) {
        unsafe { prototype_enable_callback_profiling(self.0.as_ptr()) }
    }

    pub fn callback_timing(&mut self) -> Vec<u64> {
        let mut counts = vec![0; 129];
        let count = unsafe {
            prototype_callback_timing(self.0.as_ptr(), counts.as_mut_ptr(), counts.len())
        };
        counts.truncate(count);
        counts
    }

    pub fn select_midi_input(&mut self, name: &str) -> Result<(), String> {
        let name = CString::new(name).map_err(|_| "MIDI name contains a NUL byte")?;
        self.check(unsafe { prototype_select_midi_input(self.0.as_ptr(), name.as_ptr()) })
    }

    pub fn select_midi_output(&mut self, name: &str) -> Result<(), String> {
        let name = CString::new(name).map_err(|error| error.to_string())?;
        self.check(unsafe { prototype_select_midi_output(self.0.as_ptr(), name.as_ptr()) })
    }

    pub fn configure_juce_output(
        &mut self,
        frames: i32,
        device: Option<&str>,
    ) -> Result<(), String> {
        self.configure_juce_rate(48000.0, frames, device)
    }

    pub fn configure_juce_rate(
        &mut self,
        rate: f64,
        frames: i32,
        device: Option<&str>,
    ) -> Result<(), String> {
        let device = device
            .map(CString::new)
            .transpose()
            .map_err(|error| error.to_string())?;
        self.check(unsafe {
            prototype_configure_juce_rate(
                self.0.as_ptr(),
                rate,
                frames,
                optional_ptr(device.as_ref()),
            )
        })
    }

    pub fn configure_synthesizer(
        &mut self,
        voices: u32,
        soundfont: Option<&Path>,
    ) -> Result<(), String> {
        let path = soundfont
            .map(|path| CString::new(path.as_os_str().as_bytes()))
            .transpose()
            .map_err(|_| "SoundFont path cannot contain NUL")?;
        self.check(unsafe {
            prototype_configure_synthesizer(self.0.as_ptr(), voices, optional_ptr(path.as_ref()))
        })
    }

    pub fn midi_devices(&mut self, output: bool) -> Result<Vec<String>, String> {
        let rows = self.style_rows(|rows, capacity, count| unsafe {
            prototype_midi_devices(self.0.as_ptr(), output, rows, capacity, count)
        })?;
        Ok(rows
            .into_iter()
            .map(|row| {
                unsafe { CStr::from_ptr(row) }
                    .to_string_lossy()
                    .into_owned()
            })
            .collect())
    }

    pub fn configure_midi(
        &mut self,
        input: Option<&str>,
        output: Option<&str>,
        echo: bool,
        allow_missing: bool,
    ) -> Result<(), String> {
        let input = input
            .map(CString::new)
            .transpose()
            .map_err(|_| "MIDI name cannot contain NUL")?;
        let output = output
            .map(CString::new)
            .transpose()
            .map_err(|_| "MIDI name cannot contain NUL")?;
        self.check(unsafe {
            prototype_configure_midi(
                self.0.as_ptr(),
                optional_ptr(input.as_ref()),
                optional_ptr(output.as_ref()),
                echo,
                allow_missing,
            )
        })
    }

    pub fn poll_midi_connections(&mut self) -> Result<(bool, bool), String> {
        let (mut disconnected, mut reconnected) = (false, false);
        self.check(unsafe {
            prototype_poll_midi_connections(self.0.as_ptr(), &mut disconnected, &mut reconnected)
        })?;
        Ok((disconnected, reconnected))
    }

    pub fn midi_record_ready(&self) -> bool {
        unsafe { prototype_midi_record_ready(self.0.as_ptr()) }
    }

    pub fn begin_midi_record(
        &mut self,
        document: DocumentId,
        track: Option<u64>,
        cursor: i64,
    ) -> Result<(), String> {
        self.check(unsafe {
            prototype_begin_midi_record(
                self.0.as_ptr(),
                document,
                track.as_ref().map_or(std::ptr::null(), std::ptr::from_ref),
                cursor,
            )
        })
    }

    pub fn poll_midi_record(&mut self) -> Result<Option<(DocumentId, bool)>, String> {
        let (mut document, mut dropped) = (0, false);
        self.check(unsafe {
            prototype_poll_midi_record(self.0.as_ptr(), &mut document, &mut dropped)
        })?;
        Ok((document != 0).then_some((document, dropped)))
    }

    pub fn recorded_sequence(&self, document: DocumentId) -> Result<Vec<Note>, String> {
        self.style_rows(|out, cap, count| unsafe {
            prototype_recorded_sequence(self.0.as_ptr(), document, out, cap, count)
        })
    }

    pub fn panic(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_panic(self.0.as_ptr()) })
    }

    pub fn drain_midi_input(&mut self) -> Vec<MidiEvent> {
        let mut result = vec![MidiEvent::default(); 1024];
        let count = unsafe {
            prototype_drain_midi_input(self.0.as_ptr(), result.as_mut_ptr(), result.len())
        };
        result.truncate(count);
        result
    }

    pub fn arm_midi_capture(&mut self, path: &Path) -> Result<(), String> {
        let path = CString::new(path.as_os_str().as_bytes())
            .map_err(|_| "MIDI capture path contains a NUL byte")?;
        self.check(unsafe { prototype_arm_midi_capture(self.0.as_ptr(), path.as_ptr()) })
    }

    pub fn finish_midi_capture(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_finish_midi_capture(self.0.as_ptr()) })
    }

    pub fn arm_wave_capture(&mut self, path: &Path) -> Result<(), String> {
        let path = CString::new(path.as_os_str().as_bytes())
            .map_err(|_| "WAV capture path contains a NUL byte")?;
        self.check(unsafe { prototype_arm_wave_capture(self.0.as_ptr(), path.as_ptr()) })
    }

    pub fn arm_file_output(
        &mut self,
        primary: Option<DocumentId>,
        path: &Path,
    ) -> Result<(), String> {
        let path = path_argument(Some(path))?;
        self.check(unsafe {
            prototype_arm_file_output(
                self.0.as_ptr(),
                primary.unwrap_or(0),
                optional_ptr(path.as_ref()),
            )
        })
    }

    pub fn finish_wave_capture(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_finish_wave_capture(self.0.as_ptr()) })
    }

    pub fn probe_plugin(&mut self, identifier: &str, state: Option<&Path>) -> Result<(), String> {
        let identifier =
            CString::new(identifier).map_err(|_| "Plugin identifier contains a NUL byte")?;
        let state = state
            .map(|path| CString::new(path.as_os_str().as_bytes()))
            .transpose()
            .map_err(|_| "Plugin state path contains a NUL byte")?;
        self.check(unsafe {
            prototype_probe_plugin(
                self.0.as_ptr(),
                identifier.as_ptr(),
                state
                    .as_ref()
                    .map_or(std::ptr::null(), |path| path.as_ptr()),
            )
        })
    }

    pub fn plugin_result(&self) -> Option<String> {
        let result = unsafe { prototype_plugin_result(self.0.as_ptr()) };
        (!result.is_null()).then(|| {
            unsafe { CStr::from_ptr(result) }
                .to_string_lossy()
                .into_owned()
        })
    }

    pub fn export_wave(
        &mut self,
        path: &Path,
        begin: i64,
        end: i64,
        rate: f64,
    ) -> Result<(), String> {
        let path = CString::new(path.as_os_str().as_bytes())
            .map_err(|_| "Export path contains a NUL byte")?;
        self.check(unsafe {
            prototype_export_wave(self.0.as_ptr(), path.as_ptr(), begin, end, rate)
        })
    }
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct SynthMeter {
    pub cpu: f64,
    pub peak_cpu: f64,
    pub peak_cpu_seconds: f64,
    pub peak_voices_seconds: f64,
    pub latency_ms: f64,
    pub loaded_pcm_bytes: u64,
    pub voices: u32,
    pub peak_voices: u32,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct OutputMeter {
    pub channel: u32,
    pub peak: f32,
    pub muted: bool,
    pub solo: bool,
    pub blocked: bool,
}

impl Session {
    pub fn synth_meter(&mut self) -> Result<SynthMeter, String> {
        let mut meter = SynthMeter::default();
        self.check(unsafe { prototype_synth_meter(self.0.as_ptr(), &mut meter) })?;
        Ok(meter)
    }

    pub fn reset_synth_meter(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_reset_synth_meter(self.0.as_ptr()) })
    }

    pub fn output_meters(&mut self) -> Result<Vec<OutputMeter>, String> {
        self.style_rows(|out, capacity, count| unsafe {
            prototype_output_meters(self.0.as_ptr(), out, capacity, count)
        })
    }

    pub fn toggle_output_mute(&mut self, channel: u32, solo: bool) -> Result<(), String> {
        self.check(unsafe { prototype_output_mute(self.0.as_ptr(), channel, solo) })
    }

    pub fn clear_output_mutes(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_output_unmute_all(self.0.as_ptr()) })
    }

    pub fn output_all_notes_off(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_output_all_notes_off(self.0.as_ptr()) })
    }
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
struct NativeInstrument {
    channel: u32,
    ready: bool,
    has_editor: bool,
    name: *const c_char,
    format: *const c_char,
    problem: *const c_char,
}

#[derive(Clone)]
pub struct PluginInstrument {
    pub channel: u32,
    pub ready: bool,
    pub has_editor: bool,
    pub name: String,
    pub format: String,
    pub problem: String,
}

impl Session {
    pub fn use_cli_plugin_loading(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_plugin_use_cli_loading(self.0.as_ptr()) })
    }

    pub fn plugin_instruments(&mut self, installed: bool) -> Result<Vec<PluginInstrument>, String> {
        let mut count = 0;
        self.check(unsafe {
            prototype_plugin_instruments(
                self.0.as_ptr(),
                installed,
                std::ptr::null_mut(),
                0,
                &mut count,
            )
        })?;
        let mut rows = vec![NativeInstrument::default(); count];
        self.check(unsafe {
            prototype_plugin_instruments(
                self.0.as_ptr(),
                installed,
                rows.as_mut_ptr(),
                rows.len(),
                &mut count,
            )
        })?;
        rows.truncate(count);
        let copy = |text: *const c_char| {
            unsafe { CStr::from_ptr(text) }
                .to_string_lossy()
                .into_owned()
        };
        Ok(rows
            .into_iter()
            .map(|row| PluginInstrument {
                channel: row.channel,
                ready: row.ready,
                has_editor: row.has_editor,
                name: copy(row.name),
                format: copy(row.format),
                problem: copy(row.problem),
            })
            .collect())
    }

    pub fn plugin_status(&mut self) -> Result<(bool, Option<String>), String> {
        let mut pending = false;
        let mut status = std::ptr::null();
        self.check(unsafe { prototype_plugin_status(self.0.as_ptr(), &mut pending, &mut status) })?;
        Ok((
            pending,
            (!status.is_null()).then(|| {
                unsafe { CStr::from_ptr(status) }
                    .to_string_lossy()
                    .into_owned()
            }),
        ))
    }

    pub fn scan_plugins(&mut self) -> Result<(), String> {
        self.check(unsafe { prototype_plugin_scan(self.0.as_ptr()) })
    }

    pub fn assign_plugin(&mut self, channel: u32, instrument: usize) -> Result<(), String> {
        self.check(unsafe { prototype_plugin_assign(self.0.as_ptr(), channel, instrument) })
    }

    pub fn remove_plugin(&mut self, channel: u32) -> Result<(), String> {
        self.check(unsafe { prototype_plugin_remove(self.0.as_ptr(), channel) })
    }

    pub fn edit_plugin(&mut self, channel: u32) -> Result<(), String> {
        self.check(unsafe { prototype_plugin_edit(self.0.as_ptr(), channel) })
    }
}

impl Drop for Session {
    fn drop(&mut self) {
        unsafe { prototype_destroy(self.0.as_ptr()) }
    }
}

pub struct ExternalOutput(NonNull<NativeExternalOutput>);

// The native endpoint owns a shared player reference. Audio blocks use the
// player's callback lock, and the endpoint is moved to the device callback.
unsafe impl Send for ExternalOutput {}

impl ExternalOutput {
    pub fn render(&mut self, left: &mut [f32], right: &mut [f32], lead: f64) {
        assert_eq!(left.len(), right.len());
        unsafe {
            prototype_render_external_output(
                self.0.as_ptr(),
                left.as_mut_ptr(),
                right.as_mut_ptr(),
                left.len() as i32,
                lead,
            )
        }
    }
}

impl Drop for ExternalOutput {
    fn drop(&mut self) {
        unsafe { prototype_destroy_external_output(self.0.as_ptr()) }
    }
}
