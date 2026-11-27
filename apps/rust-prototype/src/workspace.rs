use std::collections::{BTreeMap, BTreeSet};
use std::ffi::OsString;
use std::io::{ErrorKind, Write};
use std::os::unix::ffi::{OsStrExt, OsStringExt};
use std::path::{Path, PathBuf};

use vello_gpu::kurbo::Rect;

use crate::bridge::{
    AudioPathPreset, BandEvent, Controller, Curve, DocumentId, DocumentInfo, HarmonyEvent, HarmonyTrack, MeterEntry,
    Note, NoteBatch, ParamCurve, ParamLane, SecondaryBoundary, SecondaryOptions, SequencePart,
    SnapMode, TempoEntry, TimedEvent, TimedKind, TimedTrack, WaveAddress, WaveEvent, WavePart,
    WavePartAddress,
};
use crate::classic::ScrollBar;

pub const KEY_HEIGHT: f64 = 13.0;
const KEY_HEIGHTS: [u8; 13] = [7, 8, 9, 10, 11, 12, 13, 14, 16, 19, 22, 26, 30];
pub const PITCH_SCROLL_WIDTH: f64 = 16.0;
const CC_SUMMARY_HEIGHT: f64 = 20.0;
const CC_HEIGHT: f64 = 82.0;
const PART_HEADER: f64 = 20.0;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum Arrangement {
    #[default]
    Cascade,
    Horizontal,
    Vertical,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum PropertiesPage {
    #[default]
    Segment,
    Loop,
    Info,
    Boundary,
}

impl PropertiesPage {
    pub fn label(self) -> &'static str {
        match self {
            Self::Segment => "Segment",
            Self::Loop => "Loop",
            Self::Info => "Info",
            Self::Boundary => "Boundary",
        }
    }

    fn from_label(label: &str) -> Self {
        match label {
            "Loop" => Self::Loop,
            "Info" => Self::Info,
            "Boundary" => Self::Boundary,
            _ => Self::Segment,
        }
    }
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum WindowMode {
    #[default]
    Normal,
    Minimized,
    Maximized,
}

#[derive(Clone, Copy)]
pub struct VerticalView {
    pub visible: bool,
    pub page_turn: bool,
    pub first_tick: f64,
    pub points_per_quarter: f64,
    pub column_scroll: f64,
    pub browsing: bool,
    pub ruler_music: bool,
    pub ruler_clock: bool,
}

impl Default for VerticalView {
    fn default() -> Self {
        Self {
            visible: true,
            page_turn: false,
            first_tick: 0.0,
            points_per_quarter: 61.0,
            column_scroll: 0.0,
            browsing: false,
            ruler_music: true,
            ruler_clock: false,
        }
    }
}

#[derive(Clone)]
pub struct DocumentWindow {
    pub id: DocumentId,
    pub mode: WindowMode,
    pub vertical: Option<VerticalView>,
    pub vertical_track_order: Vec<u64>,
    pub vertical_controllers: BTreeMap<(u64, u32), (Vec<Controller>, Vec<Curve>)>,
    pub vertical_column_widths: BTreeMap<String, f64>,
    pub vertical_echo_captions: BTreeMap<(u64, u64), String>,
    pub notes: Vec<Note>,
    pub parts: Vec<SequencePart>,
    pub tempo: Vec<TempoEntry>,
    pub meter: Vec<MeterEntry>,
    pub bands: Vec<BandEvent>,
    pub wave_parts: Vec<WavePart>,
    pub pattern_tracks: Vec<u64>,
    pub harmony_events: Vec<(HarmonyTrack, Vec<HarmonyEvent>)>,
    pub timed: Vec<(TimedTrack, Vec<TimedEvent>)>,
    pub parameters: Vec<(ParamLane, Vec<ParamCurve>)>,
    pub wave_events: Vec<WaveEvent>,
    pub selected_wave: Option<WaveAddress>,
    pub selected_wave_part: Option<WavePartAddress>,
    pub first_wave_row: usize,
    pub controllers: Vec<Controller>,
    pub curves: Vec<Curve>,
    pub expanded_cc: BTreeSet<(u64, u32)>,
    pub expanded_parts: Option<BTreeSet<(u64, u32)>>,
    pub selected_part: Option<(u64, u32)>,
    pub selected_notes: BTreeSet<u64>,
    pub quantize_changes: [bool; 2],
    pub snap: SnapMode,
    pub pitch_scroll: BTreeMap<(u64, u32), u8>,
    pub pitch_scales: BTreeMap<(u64, u32), u8>,
    pub length: i64,
    pub start_tick: f64,
    pub pixels_per_beat: f64,
    pub cursor: i64,
    pub transport_elapsed: f64,
}

impl DocumentWindow {
    pub fn new(id: DocumentId) -> Self {
        Self {
            id,
            mode: WindowMode::Normal,
            vertical: None,
            vertical_track_order: Vec::new(),
            vertical_controllers: BTreeMap::new(),
            vertical_column_widths: BTreeMap::new(),
            vertical_echo_captions: BTreeMap::new(),
            notes: Vec::new(),
            parts: Vec::new(),
            tempo: Vec::new(),
            meter: Vec::new(),
            bands: Vec::new(),
            wave_parts: Vec::new(),
            pattern_tracks: Vec::new(),
            harmony_events: Vec::new(),
            timed: Vec::new(),
            parameters: Vec::new(),
            wave_events: Vec::new(),
            selected_wave: None,
            selected_wave_part: None,
            first_wave_row: 0,
            controllers: Vec::new(),
            curves: Vec::new(),
            expanded_cc: BTreeSet::new(),
            expanded_parts: None,
            selected_part: None,
            selected_notes: BTreeSet::new(),
            quantize_changes: [false; 2],
            snap: SnapMode::Grid,
            pitch_scroll: BTreeMap::new(),
            pitch_scales: BTreeMap::new(),
            length: 0,
            start_tick: 0.0,
            pixels_per_beat: 44.0,
            cursor: 0,
            transport_elapsed: 0.0,
        }
    }

    pub fn part(&self) -> Option<SequencePart> {
        self.parts
            .iter()
            .copied()
            .find(|part| self.selected_part == Some((part.track, part.channel)))
    }

    pub fn part_notes(&self) -> impl Iterator<Item = &Note> {
        let key = self.selected_part;
        self.notes
            .iter()
            .filter(move |note| key == Some((note.track, note.channel)))
    }

    pub fn is_part_expanded(&self, part: SequencePart) -> bool {
        let key = (part.track, part.channel);
        self.expanded_parts
            .as_ref()
            .map_or(self.selected_part == Some(key), |parts| {
                parts.contains(&key)
            })
    }

    pub fn set_part_expanded(&mut self, part: SequencePart, expanded: bool) {
        let parts = self
            .expanded_parts
            .get_or_insert_with(|| self.selected_part.into_iter().collect());
        let key = (part.track, part.channel);
        if expanded {
            parts.insert(key);
        } else {
            parts.remove(&key);
        }
    }

    pub fn part_rows(&self, frame: Rect) -> Vec<PartRow> {
        if self.parts.len() <= 1 {
            return Vec::new();
        }
        let base = self.sequence_area(frame);
        let top = base.y0
            + (self.tempo_rows(frame).count() + self.meter_rows(frame).count()) as f64 * 21.0;
        let available = base.y1 - top;
        let visible = ((available - 48.0) / PART_HEADER).floor().max(1.0) as usize;
        let selected = self
            .parts
            .iter()
            .position(|part| Some((part.track, part.channel)) == self.selected_part)
            .unwrap_or(0);
        let first = selected.saturating_add(1).saturating_sub(visible);
        let parts = &self.parts[first..self.parts.len().min(first + visible)];
        let count = parts
            .iter()
            .filter(|&&part| self.is_part_expanded(part))
            .count();
        let roll_height =
            (available - PART_HEADER * parts.len() as f64).max(0.0) / count.max(1) as f64;
        let mut y = top;
        parts
            .iter()
            .map(|&part| {
                let header = Rect::new(frame.x0 + 4.0, y, base.x1, y + PART_HEADER);
                y = header.y1;
                let roll = self.is_part_expanded(part).then(|| {
                    let lane = Rect::new(base.x0, y, base.x1 - PITCH_SCROLL_WIDTH, y + roll_height);
                    y = lane.y1;
                    lane
                });
                PartRow { part, header, roll }
            })
            .collect()
    }

    pub fn top_pitch(&self, lane: Rect) -> u8 {
        self.part()
            .map_or(62, |part| self.part_top_pitch(part, lane))
    }

    pub fn part_top_pitch(&self, part: SequencePart, lane: Rect) -> u8 {
        let key = (part.track, part.channel);
        let count = (lane.height() / self.part_key_height(part))
            .floor()
            .clamp(1.0, 128.0) as u8;
        if let Some(top) = self.pitch_scroll.get(&key) {
            return (*top).max(count - 1);
        }
        let empty = if part.channel % 16 == 9 { 45 } else { 62 };
        let top = self
            .notes
            .iter()
            .filter(|note| (note.track, note.channel) == key)
            .map(|note| note.pitch.saturating_add(2).min(127))
            .max()
            .map_or(
                empty,
                |pitch| if empty == 45 { pitch.max(empty) } else { pitch },
            );
        top.max(count - 1)
    }

    pub fn key_height(&self) -> f64 {
        self.part()
            .map_or(KEY_HEIGHT, |part| self.part_key_height(part))
    }

    pub fn part_key_height(&self, part: SequencePart) -> f64 {
        self.pitch_scales
            .get(&(part.track, part.channel))
            .map_or(KEY_HEIGHT, |height| f64::from(*height))
    }

    pub fn visible_pitches(&self, lane: Rect) -> u8 {
        (lane.height() / self.key_height())
            .floor()
            .clamp(1.0, 128.0) as u8
    }

    pub fn can_zoom_pitch(&self, zoom_in: bool) -> bool {
        let limit = if zoom_in {
            KEY_HEIGHTS[KEY_HEIGHTS.len() - 1]
        } else {
            KEY_HEIGHTS[0]
        };
        self.selected_part.is_some() && self.key_height() != f64::from(limit)
    }

    pub fn zoom_pitch(&mut self, zoom_in: bool) {
        if let Some(part) = self.selected_part
            && let Ok(index) = KEY_HEIGHTS.binary_search(&(self.key_height() as u8))
        {
            let next = if zoom_in {
                (index + 1).min(KEY_HEIGHTS.len() - 1)
            } else {
                index.saturating_sub(1)
            };
            self.pitch_scales.insert(part, KEY_HEIGHTS[next]);
        }
    }

    pub fn pitch_bar(&self, lane: Rect) -> ScrollBar {
        ScrollBar::vertical(
            Rect::new(lane.x1, lane.y0, lane.x1 + PITCH_SCROLL_WIDTH, lane.y1),
            f64::from(127 - self.top_pitch(lane)),
            128.0,
            f64::from(self.visible_pitches(lane)),
        )
    }

    pub fn band_rows(&self, frame: Rect) -> impl Iterator<Item = (u64, Rect)> {
        let base = timeline(frame);
        let tracks: BTreeSet<_> = self.bands.iter().map(|event| event.address.track).collect();
        let count = tracks.len().min((base.height() / 70.0).floor() as usize);
        tracks
            .into_iter()
            .take(count)
            .enumerate()
            .map(move |(index, track)| {
                let top = base.y1 - PART_HEADER * (count - index) as f64;
                (
                    track,
                    Rect::new(frame.x0 + 4.0, top, base.x1, top + PART_HEADER),
                )
            })
    }

    pub fn wave_part(&self, address: WavePartAddress) -> Option<WavePart> {
        self.wave_parts.iter().copied().find(|part| part.address == address)
    }

    pub fn wave_rows(&self, frame: Rect) -> Vec<(WavePart, u32, Rect)> {
        let base = timeline(frame);
        let bottom = self
            .band_rows(frame)
            .next()
            .map_or(base.y1, |(_, row)| row.y0);
        let visible = ((bottom - base.y0) / (3.0 * PART_HEADER)).floor().max(1.0) as usize;
        let total = self
            .wave_parts
            .iter()
            .map(|part| part.layers as usize)
            .sum::<usize>();
        let first = self.first_wave_row.min(total.saturating_sub(visible));
        let rows = self
            .wave_parts
            .iter()
            .flat_map(|part| (0..part.layers).map(|layer| (*part, layer)))
            .skip(first)
            .take(visible);
        let top = bottom - PART_HEADER * total.saturating_sub(first).min(visible) as f64;
        rows.enumerate()
            .map(|(index, (part, layer))| {
                let y = top + index as f64 * PART_HEADER;
                (
                    part,
                    layer,
                    Rect::new(frame.x0 + 4.0, y, base.x1, y + PART_HEADER),
                )
            })
            .collect()
    }

    pub fn harmony_rows(&self, frame: Rect) -> Vec<(HarmonyTrack, Rect)> {
        let base = timeline(frame);
        let bottom = self
            .wave_rows(frame)
            .first()
            .map(|(_, _, row)| row.y0)
            .or_else(|| self.band_rows(frame).next().map(|(_, row)| row.y0))
            .unwrap_or(base.y1);
        let available = ((bottom - base.y0) / (3.0 * PART_HEADER)).floor().max(1.0) as usize;
        let count = self.harmony_events.len().min(available);
        let top = bottom - PART_HEADER * count as f64;
        self.harmony_events
            .iter()
            .take(count)
            .enumerate()
            .map(|(index, (track, _))| {
                let y = top + index as f64 * PART_HEADER;
                (
                    *track,
                    Rect::new(frame.x0 + 4.0, y, base.x1, y + PART_HEADER),
                )
            })
            .collect()
    }

    pub fn timed_rows(&self, frame: Rect) -> Vec<(TimedTrack, bool, Rect)> {
        let base = timeline(frame);
        let bottom = self
            .harmony_rows(frame)
            .first()
            .map(|(_, row)| row.y0)
            .or_else(|| self.wave_rows(frame).first().map(|(_, _, row)| row.y0))
            .or_else(|| self.band_rows(frame).next().map(|(_, row)| row.y0))
            .unwrap_or(base.y1);
        let sequence_margin = if self.parts.is_empty() {
            PART_HEADER
        } else {
            3.0 * PART_HEADER
        };
        let available = ((bottom - base.y0 - sequence_margin) / PART_HEADER)
            .floor()
            .max(1.0) as usize;
        let mut rows = Vec::new();
        for (track, _) in &self.timed {
            rows.push((*track, false));
            if track.kind == TimedKind::Marker {
                rows.push((*track, true));
            }
        }
        rows.truncate(available);
        let top = bottom - PART_HEADER * rows.len() as f64;
        rows.into_iter()
            .enumerate()
            .map(|(index, (track, lower))| {
                let y = top + index as f64 * PART_HEADER;
                (
                    track,
                    lower,
                    Rect::new(frame.x0 + 4.0, y, base.x1, y + PART_HEADER),
                )
            })
            .collect()
    }

    fn sequence_area(&self, frame: Rect) -> Rect {
        let mut area = timeline(frame);
        if let Some((_, param)) = self.param_rows(frame).first() {
            area.y1 = param.y0;
        } else if let Some((_, _, timed)) = self.timed_rows(frame).first() {
            area.y1 = timed.y0;
        } else if let Some((_, harmony)) = self.harmony_rows(frame).first() {
            area.y1 = harmony.y0;
        } else if let Some((_, _, wave)) = self.wave_rows(frame).first() {
            area.y1 = wave.y0;
        } else if let Some((_, band)) = self.band_rows(frame).next() {
            area.y1 = band.y0;
        }
        area
    }

    pub fn param_rows(&self, frame: Rect) -> Vec<(ParamLane, Rect)> {
        let base = timeline(frame);
        let bottom = self
            .timed_rows(frame)
            .first()
            .map(|(_, _, row)| row.y0)
            .or_else(|| self.harmony_rows(frame).first().map(|(_, row)| row.y0))
            .or_else(|| self.wave_rows(frame).first().map(|(_, _, row)| row.y0))
            .or_else(|| self.band_rows(frame).next().map(|(_, row)| row.y0))
            .unwrap_or(base.y1);
        let space = (bottom - base.y0).max(0.0);
        let mut remaining = (space * 0.48).max(PART_HEADER);
        let echo_count = self.parameters.iter().filter(|(lane, _)| lane.kind == 2).count();
        let mut echo_height = 82.0;
        if echo_count != 0 {
            // Keep both Echo lanes visible when there is room beside the other tracks.
            let other_height: f64 = self.parameters.iter().map(|(lane, _)| match lane.kind {
                0 => PART_HEADER,
                2 => 0.0,
                _ => 54.0,
            }).sum();
            let capacity = (space - 32.0).max(remaining);
            echo_height = ((capacity - other_height) / echo_count as f64).clamp(42.0, 82.0);
            remaining = remaining.max(capacity.min(other_height + echo_height * echo_count as f64));
        }
        let mut height = 0.0;
        let lanes: Vec<_> = self
            .parameters
            .iter()
            .map_while(|(lane, _)| {
                let size = match lane.kind { 0 => PART_HEADER, 2 => echo_height, _ => 54.0 };
                if size > remaining + 0.001 {
                    return None;
                }
                remaining -= size;
                height += size;
                Some((*lane, size))
            })
            .collect();
        let mut top = bottom - height;
        lanes
            .into_iter()
            .map(|(lane, size)| {
                let row = Rect::new(frame.x0 + 4.0, top, base.x1, top + size);
                top += size;
                (lane, row)
            })
            .collect()
    }

    pub fn active_band(&self, part: SequencePart, tick: i64) -> Option<&BandEvent> {
        self.bands
            .iter()
            .filter(|event| {
                event.groups & part.groups != 0
                    && event.physical <= tick
                    && event
                        .instruments
                        .iter()
                        .any(|i| i.pchannel == part.channel && i.flags & 1 != 0)
            })
            .max_by_key(|event| event.physical)
    }

    pub fn scroll_pitch(&mut self, lane: Rect, position: f64) {
        if let Some(part) = self.selected_part {
            let top = 127
                - position
                    .round()
                    .clamp(0.0, f64::from(128 - self.visible_pitches(lane)))
                    as u8;
            self.pitch_scroll.insert(part, top);
        }
    }

    pub fn tempo_rows(&self, frame: Rect) -> impl Iterator<Item = (TempoEntry, Rect)> + '_ {
        let base = timeline(frame);
        self.tempo
            .iter()
            .copied()
            .filter(|entry| entry.index < 0)
            .take(visible_tempo_rows(base))
            .enumerate()
            .map(move |(index, entry)| {
                let top = base.y0 + index as f64 * 21.0;
                (entry, Rect::new(frame.x0 + 4.0, top, base.x1, top + 21.0))
            })
    }

    pub fn timeline(&self, frame: Rect) -> Rect {
        let mut lane = self.sequence_area(frame);
        let rows = self.part_rows(frame);
        if rows.is_empty() {
            lane.y0 +=
                (self.tempo_rows(frame).count() + self.meter_rows(frame).count()) as f64 * 21.0;
            lane.x1 -= PITCH_SCROLL_WIDTH;
        } else if let Some(row) = rows
            .iter()
            .find(|row| Some((row.part.track, row.part.channel)) == self.selected_part)
        {
            lane = row.roll.unwrap_or(Rect::new(
                lane.x0,
                row.header.y1,
                lane.x1 - PITCH_SCROLL_WIDTH,
                row.header.y1,
            ));
        }
        if let Some(cc) = self.cc_layout(frame) {
            lane.y1 = cc.summary.y0;
        }
        lane
    }

    pub fn cc_layout(&self, frame: Rect) -> Option<CcLayout<'_>> {
        let part = self.selected_part?;
        let mut base = self.sequence_area(frame);
        let rows = self.part_rows(frame);
        if rows.is_empty() {
            base.y0 +=
                (self.tempo_rows(frame).count() + self.meter_rows(frame).count()) as f64 * 21.0;
        } else {
            let roll = rows
                .iter()
                .find(|row| (row.part.track, row.part.channel) == part)?
                .roll?;
            base.y0 = roll.y0;
            base.y1 = roll.y1;
        }
        let remaining = base.height() - CC_SUMMARY_HEIGHT - 2.0 * self.key_height();
        if remaining < 0.0 {
            return None;
        }
        let visible = if self.expanded_cc.contains(&part) && remaining >= 24.0 {
            self.controllers
                .len()
                .min((remaining / 52.0).floor().max(1.0) as usize)
        } else {
            0
        };
        let height = if visible > 0 {
            CC_HEIGHT.min((remaining / visible as f64).floor())
        } else {
            0.0
        };
        let bottom = base.y1 - height * visible as f64;
        let summary = Rect::new(frame.x0 + 4.0, bottom - CC_SUMMARY_HEIGHT, base.x1, bottom);
        Some(CcLayout {
            summary,
            split: base.x0,
            controllers: &self.controllers[..visible],
            height,
        })
    }

    pub fn meter_rows(&self, frame: Rect) -> impl Iterator<Item = (MeterEntry, Rect)> + '_ {
        let base = timeline(frame);
        let first = self.tempo_rows(frame).count();
        self.meter
            .iter()
            .copied()
            .filter(|entry| entry.index < 0)
            .take(visible_tempo_rows(base).saturating_sub(first))
            .enumerate()
            .map(move |(index, entry)| {
                let top = base.y0 + (first + index) as f64 * 21.0;
                (entry, Rect::new(frame.x0 + 4.0, top, base.x1, top + 21.0))
            })
    }
}

#[derive(Clone, Copy)]
pub struct PartRow {
    pub part: SequencePart,
    pub header: Rect,
    pub roll: Option<Rect>,
}

pub struct CcLayout<'a> {
    pub summary: Rect,
    pub split: f64,
    controllers: &'a [Controller],
    height: f64,
}

impl CcLayout<'_> {
    pub fn rows(&self) -> impl Iterator<Item = (Controller, Rect)> + '_ {
        self.controllers
            .iter()
            .copied()
            .enumerate()
            .map(move |(index, controller)| {
                let y = self.summary.y1 + index as f64 * self.height;
                (
                    controller,
                    Rect::new(self.summary.x0, y, self.summary.x1, y + self.height),
                )
            })
    }
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Synthesizer {
    BuiltIn,
    GeneralUser,
    SoundFont(PathBuf),
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct PerformancePreferences {
    pub cpal: bool,
    pub device: Option<String>,
    pub rate: u32,
    pub frames: u32,
    pub input: Option<String>,
    pub output: Option<String>,
    pub echo: bool,
    pub voices: u32,
    pub synthesizer: Synthesizer,
}

impl Default for PerformancePreferences {
    fn default() -> Self {
        Self {
            cpal: false,
            device: None,
            rate: 48000,
            frames: 512,
            input: None,
            output: None,
            echo: false,
            voices: 64,
            synthesizer: Synthesizer::BuiltIn,
        }
    }
}

pub const SECONDARY_MAX_ROWS: usize = 99;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum InterfaceLanguage {
    System,
    #[default]
    English,
    Japanese,
}

impl InterfaceLanguage {
    fn stored_name(self) -> &'static str {
        match self {
            Self::System => "system",
            Self::English => "english",
            Self::Japanese => "japanese",
        }
    }
}

#[derive(Clone, Copy)]
pub struct ApplicationPreferences {
    pub language: InterfaceLanguage,
    pub reopen: bool,
    pub vertical: bool,
    pub vertical_page_turn: bool,
}

impl Default for ApplicationPreferences {
    fn default() -> Self {
        Self {
            language: InterfaceLanguage::default(),
            reopen: true,
            vertical: false,
            vertical_page_turn: false,
        }
    }
}

impl ApplicationPreferences {
    pub fn read() -> Result<Self, String> {
        let Some(path) = settings_path().map(|path| path.with_extension("application.settings"))
        else {
            return Ok(Self::default());
        };
        let input = match std::fs::read_to_string(path) {
            Ok(input) => input,
            Err(error) if error.kind() == std::io::ErrorKind::NotFound => {
                return Ok(Self::default());
            }
            Err(error) => return Err(error.to_string()),
        };
        let mut fields = input.split_ascii_whitespace();
        let language = match fields.next() {
            Some("system") => InterfaceLanguage::System,
            Some("japanese") => InterfaceLanguage::Japanese,
            Some("english") => InterfaceLanguage::English,
            _ => return Err("Invalid application language setting".into()),
        };
        let reopen = match fields.next() {
            Some("true") => true,
            Some("false") => false,
            _ => return Err("Invalid application startup setting".into()),
        };
        Ok(Self {
            language,
            reopen,
            vertical: fields.next() == Some("true"),
            vertical_page_turn: fields.next() == Some("true"),
        })
    }

    pub fn write(self) -> Result<(), String> {
        let Some(path) = settings_path().map(|path| path.with_extension("application.settings"))
        else {
            return Ok(());
        };
        let temporary = path.with_extension(format!("{}.tmp", std::process::id()));
        let result = (|| -> std::io::Result<()> {
            if let Some(parent) = path
                .parent()
                .filter(|parent| !parent.as_os_str().is_empty())
            {
                std::fs::create_dir_all(parent)?;
            }
            std::fs::write(
                &temporary,
                format!(
                    "{} {} {} {}\n",
                    self.language.stored_name(),
                    self.reopen,
                    self.vertical,
                    self.vertical_page_turn
                ),
            )?;
            std::fs::rename(&temporary, &path)
        })();
        if result.is_err() {
            let _ = std::fs::remove_file(&temporary);
        }
        result.map_err(|error| error.to_string())
    }
}

#[derive(Clone, Default)]
pub struct SecondaryRow {
    pub target: Option<DocumentId>,
    pub motif: Option<String>,
    pub options: SecondaryOptions,
}

#[derive(Clone, Copy)]
pub enum SavedAudioPath {
    Preset(AudioPathPreset),
    Document([u8; 16]),
}

#[derive(Default)]
pub struct Workspace {
    pub project_name: Option<String>,
    pub unavailable: Vec<crate::bridge::ProjectIssue>,
    pub project_path: Option<PathBuf>,
    pub documents: Vec<DocumentInfo>,
    pub windows: Vec<DocumentWindow>,
    pub closed_windows: BTreeMap<DocumentId, DocumentWindow>,
    pub active: Option<DocumentId>,
    pub tree: Option<DocumentId>,
    pub properties: Option<DocumentId>,
    pub primary: Option<DocumentId>,
    pub sounding: Option<DocumentId>,
    pub secondary_visible: bool,
    pub secondary_floating: bool,
    pub secondary_position: Option<(f64, f64)>,
    pub secondary_count: Option<usize>,
    pub capture_visible: bool,
    pub transport_options_visible: bool,
    pub audio_path_preset: AudioPathPreset,
    pub audio_path_document: Option<DocumentId>,
    pub project_audio_paths: BTreeMap<PathBuf, SavedAudioPath>,
    pub performance: Option<PerformancePreferences>,
    pub output_names: BTreeMap<u32, String>,
    pub output_meters_visible: bool,
    pub synth_meter_visible: bool,
    pub note_batches: [NoteBatch; 2],
    pub dls_audition_rate: u32,
    pub wave_unsnapped: bool,
    pub secondary_rows: BTreeMap<usize, SecondaryRow>,
    pub arrangement: Arrangement,
    pub properties_visible: bool,
    pub properties_floating: bool,
    pub properties_position: Option<(f64, f64)>,
    pub tree_expanded: bool,
    pub tree_scroll: usize,
    pub properties_page: PropertiesPage,
    pub hold_edit_cursor: bool,
}

impl Workspace {
    pub fn secondary_count(&self) -> usize {
        self.secondary_count.unwrap_or(4)
    }

    pub fn secondary_row(&self, row: usize) -> SecondaryRow {
        self.secondary_rows.get(&row).cloned().unwrap_or_default()
    }

    pub fn document(&self, id: DocumentId) -> Option<&DocumentInfo> {
        self.documents.iter().find(|doc| doc.id == id)
    }

    pub fn window(&self, id: DocumentId) -> Option<&DocumentWindow> {
        self.windows.iter().find(|window| window.id == id)
    }

    pub fn window_mut(&mut self, id: DocumentId) -> Option<&mut DocumentWindow> {
        self.windows.iter_mut().find(|window| window.id == id)
    }

    pub fn name(&self, id: Option<DocumentId>) -> &str {
        id.and_then(|id| self.document(id))
            .map_or("", |doc| &doc.name)
    }

    pub fn select_tree(&mut self, id: DocumentId) {
        self.tree = Some(id);
        self.properties = Some(id);
        self.primary = Some(id);
    }

    pub fn select_window(&mut self, id: Option<DocumentId>) {
        self.active = id;
        if let Some(id) = id {
            self.select_tree(id);
        } else {
            self.properties = self.tree;
        }
    }

    pub fn top_window(&self) -> Option<DocumentId> {
        self.windows
            .iter()
            .rev()
            .find(|window| window.mode != WindowMode::Minimized)
            .map(|window| window.id)
    }

    pub fn window_rects(&self, area: Rect) -> Vec<(DocumentId, Rect)> {
        let inner = area.inset(-4.0);
        let minimized: Vec<_> = self
            .windows
            .iter()
            .filter(|win| win.mode == WindowMode::Minimized)
            .collect();
        let columns = (inner.width() / 160.0).floor().max(1.0) as usize;
        let minimized_rows = minimized.len().div_ceil(columns);
        let area = Rect::new(
            inner.x0,
            inner.y0,
            inner.x1,
            (inner.y1 - 27.0 * minimized_rows as f64).max(inner.y0),
        );
        let mut rectangles: Vec<_> = minimized
            .iter()
            .enumerate()
            .map(|(index, win)| {
                let x = area.x0 + (index % columns) as f64 * 160.0;
                let y = area.y1 + (index / columns) as f64 * 27.0;
                (win.id, Rect::new(x, y, (x + 156.0).min(inner.x1), y + 24.0))
            })
            .collect();
        if let Some(id) = self.active.filter(|id| {
            self.window(*id)
                .is_some_and(|win| win.mode == WindowMode::Maximized)
        }) {
            rectangles.push((id, area));
            return rectangles;
        }
        let normal: Vec<_> = self
            .windows
            .iter()
            .filter(|win| win.mode != WindowMode::Minimized)
            .collect();
        let count = normal.len().max(1) as f64;
        let arrangement = match self.arrangement {
            Arrangement::Horizontal if area.height() / count < 86.0 => Arrangement::Cascade,
            Arrangement::Vertical if area.width() / count < 122.0 => Arrangement::Cascade,
            arrangement => arrangement,
        };
        for (index, win) in normal.iter().enumerate() {
            let index = index as f64;
            let rect = match arrangement {
                Arrangement::Horizontal => Rect::new(
                    area.x0,
                    area.y0 + index * area.height() / count,
                    area.x1,
                    area.y0 + (index + 1.0) * area.height() / count - 3.0,
                ),
                Arrangement::Vertical => Rect::new(
                    area.x0 + index * area.width() / count,
                    area.y0,
                    area.x0 + (index + 1.0) * area.width() / count - 3.0,
                    area.y1,
                ),
                Arrangement::Cascade => {
                    let max_offset = (area.width() * 0.15).min(area.height() * 0.2).max(0.0);
                    let offset = (index * 26.0).min(max_offset);
                    Rect::new(
                        area.x0 + offset,
                        area.y0 + offset,
                        area.x1 - max_offset + offset,
                        area.y1 - max_offset + offset,
                    )
                }
            };
            rectangles.push((win.id, rect));
        }
        if let Some(index) = rectangles
            .iter()
            .position(|(id, _)| Some(*id) == self.active)
        {
            let front = rectangles.remove(index);
            rectangles.push(front);
        }
        rectangles
    }

    pub fn write_settings(&self, width: f64, height: f64) -> Result<(), String> {
        let Some(path) = settings_path() else {
            return Ok(());
        };
        let Some(directory) = path.parent() else {
            return Ok(());
        };
        std::fs::create_dir_all(directory).map_err(|err| err.to_string())?;
        let temporary = path.with_extension(format!("{}.tmp", std::process::id()));
        let result = (|| -> std::io::Result<()> {
            let mut out = std::fs::File::create(&temporary)?;
            writeln!(out, "workspace-v1")?;
            writeln!(out, "window-size {width} {height}")?;
            writeln!(out, "transport-options {}", self.transport_options_visible)?;
            for (project, choice) in &self.project_audio_paths {
                let project = encode_path(project);
                match choice {
                    SavedAudioPath::Preset(preset) => {
                        writeln!(out, "default-audio-path {project} preset {}", *preset as u8)?;
                    }
                    SavedAudioPath::Document(guid) => {
                        writeln!(out, "default-audio-path {project} document {}", encode_bytes(guid))?;
                    }
                }
            }
            writeln!(out, "dls-audition-rate {}", self.dls_audition_rate)?;
            writeln!(out, "wave-snap-to-zero {}", !self.wave_unsnapped)?;
            writeln!(out, "output-meters {}", self.output_meters_visible)?;
            writeln!(out, "synth-meter {}", self.synth_meter_visible)?;
            for (channel, name) in &self.output_names {
                writeln!(
                    out,
                    "output-name {channel} {}",
                    encode_path(Path::new(name))
                )?;
            }
            if let Some(settings) = &self.performance {
                let name = |text: Option<&str>| {
                    text.map(|text| encode_path(Path::new(text)))
                        .unwrap_or_else(|| "-".into())
                };
                writeln!(
                    out,
                    "performance-audio {} {} {} {}",
                    settings.cpal,
                    settings.rate,
                    settings.frames,
                    name(settings.device.as_deref())
                )?;
                writeln!(
                    out,
                    "performance-midi {} {} {}",
                    name(settings.input.as_deref()),
                    name(settings.output.as_deref()),
                    settings.echo
                )?;
                let synth = match &settings.synthesizer {
                    Synthesizer::BuiltIn => "built-in".into(),
                    Synthesizer::GeneralUser => "generaluser".into(),
                    Synthesizer::SoundFont(path) => encode_path(path),
                };
                writeln!(out, "performance-synth {} {synth}", settings.voices)?;
            }
            let [quantize, velocity] = self.note_batches;
            writeln!(
                out,
                "note-quantize {} {} {}",
                quantize.target, quantize.divisions, quantize.strength
            )?;
            writeln!(
                out,
                "note-velocity {} {} {} {} {}",
                velocity.target, velocity.start, velocity.end, velocity.minimum, velocity.maximum
            )?;
            if let Some(project) = &self.project_path {
                writeln!(out, "project {}", encode_path(project))?;
                writeln!(
                    out,
                    "arrangement {}",
                    match self.arrangement {
                        Arrangement::Cascade => "cascade",
                        Arrangement::Horizontal => "horizontal",
                        Arrangement::Vertical => "vertical",
                    }
                )?;
                writeln!(
                    out,
                    "properties {} {} {}",
                    self.properties_visible,
                    self.properties_page == PropertiesPage::Info,
                    self.properties_floating
                )?;
                writeln!(out, "properties-page {}", self.properties_page.label())?;
                if let Some((x, y)) = self.properties_position {
                    writeln!(out, "properties-position {x} {y}")?;
                }
                writeln!(out, "tree-expanded {}", self.tree_expanded)?;
                writeln!(out, "hold-edit-cursor {}", self.hold_edit_cursor)?;
                writeln!(
                    out,
                    "secondary-toolbar {} {} {}",
                    self.secondary_visible,
                    self.secondary_count(),
                    self.secondary_floating
                )?;
                if let Some((x, y)) = self.secondary_position {
                    writeln!(out, "secondary-position {x} {y}")?;
                }
                writeln!(out, "capture-toolbar {}", self.capture_visible)?;
                for (slot, row) in &self.secondary_rows {
                    let options = row.options;
                    let path = row
                        .target
                        .and_then(|id| self.document(id))
                        .map_or_else(|| "-".into(), |doc| encode_path(&doc.path));
                    writeln!(
                        out,
                        "secondary-slot {slot} {} {path} {} {} {} {} {} {}",
                        options.boundary as u8,
                        options.valid_start,
                        options.cut_off,
                        options.marker,
                        options.prepare,
                        options.controlling,
                        row.motif
                            .as_deref()
                            .map_or_else(|| "-".into(), |name| encode_path(Path::new(name))),
                    )?;
                }
                for (name, id) in [
                    ("active", self.active),
                    ("tree", self.tree),
                    ("primary", self.primary),
                ] {
                    if let Some(doc) = id.and_then(|id| self.document(id))
                        && !doc.path.as_os_str().is_empty()
                    {
                        writeln!(out, "{name} {}", encode_path(&doc.path))?;
                    }
                }
                for window in &self.windows {
                    let Some(doc) = self
                        .document(window.id)
                        .filter(|doc| !doc.path.as_os_str().is_empty())
                    else {
                        continue;
                    };
                    let mode = match window.mode {
                        WindowMode::Normal => "normal",
                        WindowMode::Minimized => "minimized",
                        WindowMode::Maximized => "maximized",
                    };
                    write!(
                        out,
                        "window {} {mode} {} {} {}",
                        encode_path(&doc.path),
                        window.start_tick,
                        window.pixels_per_beat,
                        window.cursor
                    )?;
                    if let Some((track, channel)) = window.selected_part {
                        write!(out, " {track} {channel}")?;
                    } else {
                        write!(out, " - -")?;
                    }
                    for ((track, channel), top) in &window.pitch_scroll {
                        write!(out, " {track} {channel} {top}")?;
                    }
                    writeln!(out)?;
                    if let Some(vertical) = window.vertical {
                        writeln!(
                            out,
                            "window-vertical {} {} {} {} {} {} {} {}",
                            encode_path(&doc.path),
                            vertical.visible,
                            vertical.page_turn,
                            vertical.first_tick,
                            vertical.points_per_quarter,
                            vertical.column_scroll,
                            vertical.ruler_music,
                            vertical.ruler_clock
                        )?;
                        for (column, width) in &window.vertical_column_widths {
                            writeln!(
                                out,
                                "window-vertical-column {} {column} {width}",
                                encode_path(&doc.path)
                            )?;
                        }
                    }
                    if window.snap != SnapMode::Grid {
                        writeln!(
                            out,
                            "window-snap {} {}",
                            encode_path(&doc.path),
                            window.snap.label()
                        )?;
                    }
                    for (track, channel) in &window.expanded_cc {
                        writeln!(
                            out,
                            "window-cc {} {track} {channel}",
                            encode_path(&doc.path)
                        )?;
                    }
                    for ((track, channel), height) in &window.pitch_scales {
                        writeln!(
                            out,
                            "window-key-height {} {track} {channel} {height}",
                            encode_path(&doc.path)
                        )?;
                    }
                    if let Some(parts) = &window.expanded_parts {
                        write!(out, "window-parts {}", encode_path(&doc.path))?;
                        for (track, channel) in parts {
                            write!(out, " {track} {channel}")?;
                        }
                        writeln!(out)?;
                    }
                }
            }
            out.sync_all()?;
            std::fs::rename(&temporary, &path)
        })();
        if result.is_err() {
            let _ = std::fs::remove_file(&temporary);
        }
        result.map_err(|err| err.to_string())
    }
}

fn settings_path() -> Option<PathBuf> {
    std::env::var_os("PRODUCER_RUST_UI_SETTINGS")
        .map(PathBuf::from)
        .or_else(|| {
            std::env::home_dir().map(|home| {
                home.join(
                    "Library/Application Support/DirectMusic Producer Rust/Workspace.settings",
                )
            })
        })
}

fn encode_path(path: &Path) -> String {
    encode_bytes(path.as_os_str().as_bytes())
}

fn encode_bytes(bytes: &[u8]) -> String {
    bytes.iter().map(|byte| format!("{byte:02x}")).collect()
}

fn decode_bytes(text: &str) -> Option<Vec<u8>> {
    if text.is_empty() || text.len() % 2 != 0 || !text.is_ascii() {
        return None;
    }
    (0..text.len())
        .step_by(2)
        .map(|i| u8::from_str_radix(&text[i..i + 2], 16).ok())
        .collect()
}

fn decode_path(path: &str) -> Option<PathBuf> {
    decode_bytes(path).map(|bytes| OsString::from_vec(bytes).into())
}

pub struct SavedWindow {
    pub path: PathBuf,
    pub mode: WindowMode,
    pub start_tick: f64,
    pub pixels_per_beat: f64,
    pub cursor: i64,
    pub selected_part: Option<(u64, u32)>,
    pub pitch_scroll: BTreeMap<(u64, u32), u8>,
}

#[derive(Default)]
pub struct Settings {
    pub project: PathBuf,
    pub active: Option<PathBuf>,
    pub tree: Option<PathBuf>,
    pub primary: Option<PathBuf>,
    pub arrangement: Arrangement,
    pub windows: Vec<SavedWindow>,
    pub vertical_views: BTreeMap<PathBuf, VerticalView>,
    pub vertical_column_widths: BTreeMap<PathBuf, BTreeMap<String, f64>>,
    pub snap_modes: BTreeMap<PathBuf, SnapMode>,
    pub expanded_cc: BTreeMap<PathBuf, BTreeSet<(u64, u32)>>,
    pub pitch_scales: BTreeMap<PathBuf, BTreeMap<(u64, u32), u8>>,
    pub expanded_parts: BTreeMap<PathBuf, BTreeSet<(u64, u32)>>,
    pub properties_visible: bool,
    pub properties_floating: bool,
    pub properties_position: Option<(f64, f64)>,
    pub properties_page: PropertiesPage,
    pub hold_edit_cursor: bool,
    pub tree_expanded: bool,
    pub window_size: Option<(f64, f64)>,
    pub secondary_visible: bool,
    pub secondary_count: Option<usize>,
    pub secondary_floating: bool,
    pub secondary_position: Option<(f64, f64)>,
    pub capture_visible: bool,
    pub transport_options_visible: bool,
    pub project_audio_paths: BTreeMap<PathBuf, SavedAudioPath>,
    pub performance: Option<PerformancePreferences>,
    pub output_names: BTreeMap<u32, String>,
    pub output_meters_visible: bool,
    pub synth_meter_visible: bool,
    pub note_batches: [NoteBatch; 2],
    pub dls_audition_rate: u32,
    pub wave_unsnapped: bool,
    pub secondaries: BTreeMap<usize, SavedSecondary>,
}

pub struct SavedSecondary {
    pub options: SecondaryOptions,
    pub path: Option<PathBuf>,
    pub motif: Option<String>,
}

impl Settings {
    pub fn read() -> Result<Option<Self>, String> {
        let Some(path) = settings_path() else {
            return Ok(None);
        };
        let input = match std::fs::read_to_string(path) {
            Ok(input) => input,
            Err(err) if err.kind() == ErrorKind::NotFound => return Ok(None),
            Err(err) => return Err(err.to_string()),
        };
        let mut lines = input.lines();
        if lines.next() != Some("workspace-v1") {
            return Err("Unrecognized workspace settings".into());
        }
        let mut settings = Self {
            tree_expanded: true,
            properties_visible: true,
            ..Self::default()
        };
        for line in lines {
            let mut words = line.split_ascii_whitespace();
            let (Some(key), Some(value)) = (words.next(), words.next()) else {
                continue;
            };
            match key {
                "project" => settings.project = decode_path(value).unwrap_or_default(),
                "transport-options" => settings.transport_options_visible = value == "true",
                "default-audio-path" => {
                    let choice = match (words.next(), words.next()) {
                        (Some("preset"), Some(id)) => id.parse::<u8>().ok().and_then(|id| {
                            AudioPathPreset::ALL.into_iter().find(|preset| *preset as u8 == id)
                        }).map(SavedAudioPath::Preset),
                        (Some("document"), Some(guid)) => decode_bytes(guid)
                            .and_then(|bytes| bytes.try_into().ok())
                            .map(SavedAudioPath::Document),
                        _ => None,
                    };
                    if let (Some(project), Some(choice)) = (decode_path(value), choice) {
                        settings.project_audio_paths.insert(project, choice);
                    }
                }
                "active" => settings.active = decode_path(value),
                "tree" => settings.tree = decode_path(value),
                "primary" => settings.primary = decode_path(value),
                "arrangement" => {
                    settings.arrangement = match value {
                        "horizontal" => Arrangement::Horizontal,
                        "vertical" => Arrangement::Vertical,
                        _ => Arrangement::Cascade,
                    }
                }
                "properties" => {
                    settings.properties_visible = value == "true";
                    let info = words.next() == Some("true");
                    settings.properties_floating = words.next() == Some("true");
                    settings.properties_page = if words.next() == Some("true") {
                        PropertiesPage::Loop
                    } else if info {
                        PropertiesPage::Info
                    } else {
                        PropertiesPage::Segment
                    };
                }
                "properties-page" => settings.properties_page = PropertiesPage::from_label(value),
                "window-vertical" => {
                    if let Some(path) = decode_path(value) {
                        let mut view = VerticalView::default();
                        view.visible = words.next() == Some("true");
                        view.page_turn = words.next() == Some("true");
                        let mut number = |fallback: f64| {
                            words
                                .next()
                                .and_then(|text| text.parse::<f64>().ok())
                                .filter(|value| value.is_finite())
                                .unwrap_or(fallback)
                        };
                        view.first_tick = number(0.0).max(0.0);
                        view.points_per_quarter = number(view.points_per_quarter).clamp(5.0, 288.0);
                        view.column_scroll = number(0.0).max(0.0);
                        view.ruler_music = words.next() != Some("false");
                        view.ruler_clock = words.next() == Some("true");
                        view.ruler_music |= !view.ruler_clock;
                        settings.vertical_views.insert(path, view);
                    }
                }
                "window-vertical-column" => {
                    if let (Some(path), Some(column), Some(width)) = (
                        decode_path(value),
                        words.next(),
                        words.next().and_then(|value| value.parse::<f64>().ok()),
                    ) && width.is_finite()
                    {
                        settings
                            .vertical_column_widths
                            .entry(path)
                            .or_default()
                            .insert(column.to_owned(), width.clamp(46.0, 640.0));
                    }
                }
                "properties-position" => {
                    if let (Ok(x), Some(y)) = (
                        value.parse::<f64>(),
                        words.next().and_then(|word| word.parse::<f64>().ok()),
                    ) && x.is_finite()
                        && y.is_finite()
                    {
                        settings.properties_position = Some((x, y));
                    }
                }
                "tree-expanded" => settings.tree_expanded = value == "true",
                "hold-edit-cursor" => settings.hold_edit_cursor = value == "true",
                "secondary-toolbar" => {
                    settings.secondary_visible = value == "true";
                    settings.secondary_count = Some(
                        words
                            .next()
                            .and_then(|value| value.parse::<usize>().ok())
                            .unwrap_or(4)
                            .clamp(1, SECONDARY_MAX_ROWS),
                    );
                    settings.secondary_floating = words.next() == Some("true");
                }
                "secondary-position" => {
                    if let (Ok(x), Some(y)) = (
                        value.parse::<f64>(),
                        words.next().and_then(|word| word.parse::<f64>().ok()),
                    ) && x.is_finite()
                        && y.is_finite()
                    {
                        settings.secondary_position = Some((x, y));
                    }
                }
                "capture-toolbar" => settings.capture_visible = value == "true",
                "output-meters" => settings.output_meters_visible = value == "true",
                "synth-meter" => settings.synth_meter_visible = value == "true",
                "output-name" => {
                    if let (Ok(channel), Some(name)) =
                        (value.parse(), words.next().and_then(decode_path))
                        && let Ok(name) = name.into_os_string().into_string()
                    {
                        settings.output_names.insert(channel, name);
                    }
                }
                "performance-audio" => {
                    let audio = settings
                        .performance
                        .get_or_insert_with(PerformancePreferences::default);
                    audio.cpal = value == "true";
                    audio.rate = words
                        .next()
                        .and_then(|word| word.parse().ok())
                        .filter(|rate| (8000..=384000).contains(rate))
                        .unwrap_or(48000);
                    audio.frames = words
                        .next()
                        .and_then(|word| word.parse().ok())
                        .filter(|frames| *frames == 0 || (16..=8192).contains(frames))
                        .unwrap_or(512);
                    audio.device = words
                        .next()
                        .and_then(decode_path)
                        .and_then(|path| path.into_os_string().into_string().ok());
                }
                "performance-midi" => {
                    let midi = settings
                        .performance
                        .get_or_insert_with(PerformancePreferences::default);
                    let read = |word| {
                        decode_path(word).and_then(|path| path.into_os_string().into_string().ok())
                    };
                    midi.input = read(value);
                    midi.output = words.next().and_then(read);
                    midi.echo = words.next() == Some("true");
                }
                "performance-synth" => {
                    let synth = settings
                        .performance
                        .get_or_insert_with(PerformancePreferences::default);
                    synth.voices = value.parse::<u32>().unwrap_or(64).clamp(1, 64);
                    synth.synthesizer = match words.next() {
                        Some("generaluser") => Synthesizer::GeneralUser,
                        Some("built-in") | None => Synthesizer::BuiltIn,
                        Some(path) => {
                            decode_path(path).map_or(Synthesizer::BuiltIn, Synthesizer::SoundFont)
                        }
                    };
                }
                "wave-snap-to-zero" => settings.wave_unsnapped = value == "false",
                "dls-audition-rate" => {
                    settings.dls_audition_rate = value
                        .parse()
                        .ok()
                        .filter(|rate| matches!(rate, 44100 | 48000 | 96000))
                        .unwrap_or(0);
                }
                "note-quantize" | "note-velocity" => {
                    let mut read = |default, low, high| {
                        words
                            .next()
                            .and_then(|word| word.parse::<i32>().ok())
                            .unwrap_or(default)
                            .clamp(low, high)
                    };
                    let velocity = key == "note-velocity";
                    let options = &mut settings.note_batches[usize::from(velocity)];
                    options.target = value.parse::<u8>().unwrap_or(1).clamp(1, 3);
                    if velocity {
                        options.start = read(0, -1000, 1000);
                        options.end = read(0, -1000, 1000);
                        options.minimum = read(1, 1, 127);
                        options.maximum = read(127, options.minimum, 127);
                    } else {
                        options.divisions = read(4, 1, 24);
                        options.strength = read(100, 0, 100);
                    }
                }
                "secondary-slot" => {
                    if let (Ok(slot), Some(boundary), Some(path)) = (
                        value.parse::<usize>(),
                        words
                            .next()
                            .and_then(|word| word.parse::<usize>().ok())
                            .and_then(|index| SecondaryBoundary::ALL.get(index))
                            .copied(),
                        words.next(),
                    ) && slot < SECONDARY_MAX_ROWS
                    {
                        let mut number = |max| {
                            words
                                .next()
                                .and_then(|value| value.parse::<u8>().ok())
                                .filter(|value| *value <= max)
                                .unwrap_or(0)
                        };
                        let options = SecondaryOptions {
                            boundary,
                            valid_start: number(4),
                            cut_off: number(2),
                            marker: words.next() == Some("true"),
                            prepare: words.next() == Some("true"),
                            controlling: words.next() == Some("true"),
                        };
                        let motif = words
                            .next()
                            .and_then(decode_path)
                            .and_then(|name| name.into_os_string().into_string().ok());
                        settings.secondaries.insert(
                            slot,
                            SavedSecondary {
                                options,
                                path: decode_path(path),
                                motif,
                            },
                        );
                    }
                }
                "window-size" => {
                    if let (Ok(width), Some(height)) = (
                        value.parse::<f64>(),
                        words.next().and_then(|word| word.parse::<f64>().ok()),
                    ) && width.is_finite()
                        && height.is_finite()
                    {
                        settings.window_size =
                            Some((width.clamp(500.0, 4096.0), height.clamp(340.0, 3072.0)));
                    }
                }
                "window-snap" => {
                    if let (Some(path), Some(mode)) =
                        (decode_path(value), words.next().and_then(SnapMode::parse))
                    {
                        settings.snap_modes.insert(path, mode);
                    }
                }
                "window-cc" => {
                    if let (Some(path), Some(track), Some(channel)) = (
                        decode_path(value),
                        words.next().and_then(|word| word.parse().ok()),
                        words.next().and_then(|word| word.parse().ok()),
                    ) {
                        settings
                            .expanded_cc
                            .entry(path)
                            .or_default()
                            .insert((track, channel));
                    }
                }
                "window-key-height" => {
                    if let (Some(path), Some(track), Some(channel), Some(height)) = (
                        decode_path(value),
                        words.next().and_then(|word| word.parse().ok()),
                        words.next().and_then(|word| word.parse().ok()),
                        words.next().and_then(|word| word.parse().ok()),
                    ) && KEY_HEIGHTS.contains(&height)
                    {
                        settings
                            .pitch_scales
                            .entry(path)
                            .or_default()
                            .insert((track, channel), height);
                    }
                }
                "window-parts" => {
                    if let Some(path) = decode_path(value) {
                        let parts = settings.expanded_parts.entry(path).or_default();
                        while let (Some(track), Some(channel)) = (words.next(), words.next()) {
                            if let (Ok(track), Ok(channel)) = (track.parse(), channel.parse()) {
                                parts.insert((track, channel));
                            }
                        }
                    }
                }
                "window" => {
                    let Some(path) = decode_path(value) else {
                        continue;
                    };
                    let mode = match words.next() {
                        Some("minimized") => WindowMode::Minimized,
                        Some("maximized") => WindowMode::Maximized,
                        _ => WindowMode::Normal,
                    };
                    let start_tick = words
                        .next()
                        .and_then(|word| word.parse::<f64>().ok())
                        .filter(|value| value.is_finite())
                        .unwrap_or(0.0)
                        .max(0.0);
                    let pixels_per_beat = words
                        .next()
                        .and_then(|word| word.parse::<f64>().ok())
                        .filter(|value| value.is_finite())
                        .unwrap_or(44.0)
                        .clamp(12.0, 240.0);
                    let cursor = words
                        .next()
                        .and_then(|word| word.parse::<i64>().ok())
                        .unwrap_or(0)
                        .max(0);
                    let selected_part = words
                        .next()
                        .and_then(|word| word.parse().ok())
                        .zip(words.next().and_then(|word| word.parse().ok()));
                    let mut pitch_scroll = BTreeMap::new();
                    while let (Some(track), Some(channel), Some(top)) =
                        (words.next(), words.next(), words.next())
                    {
                        if let (Ok(track), Ok(channel), Ok(top @ 0..=127)) =
                            (track.parse(), channel.parse(), top.parse())
                        {
                            pitch_scroll.insert((track, channel), top);
                        }
                    }
                    settings.windows.push(SavedWindow {
                        path,
                        mode,
                        start_tick,
                        pixels_per_beat,
                        cursor,
                        selected_part,
                        pitch_scroll,
                    });
                }
                _ => {}
            }
        }
        Ok((!settings.project.as_os_str().is_empty() || !settings.project_audio_paths.is_empty()).then_some(settings))
    }
}

pub fn timeline(frame: Rect) -> Rect {
    Rect::new(
        frame.x0 + 54.0,
        frame.y0 + 49.0,
        frame.x1 - 5.0,
        frame.y1 - 21.0,
    )
}

fn visible_tempo_rows(base: Rect) -> usize {
    ((base.height() - 52.0) / 21.0).floor().max(0.0) as usize
}

pub fn note_bounds(lane: Rect, top: u8, key_height: f64, pitch: u8, left: f64, right: f64) -> Rect {
    let y = lane.y0 + f64::from(i16::from(top) - i16::from(pitch)) * key_height;
    Rect::new(left, y + 2.0, right.max(left + 3.0), y + key_height - 1.0).intersect(lane)
}
