use super::*;
use crate::bridge::{GridLine, HarmonyTrack, TimedTrack};
use crate::classic::{self, FACE, PANEL, WHITE};
use crate::drawing::Mark;
use crate::workspace::{DocumentWindow, VerticalView};
use vello_gpu::kurbo::BezPath;

const RULER_WIDTH: f64 = 54.0;
const HEADER_HEIGHT: f64 = 27.0;
const KEYBOARD_HEIGHT: f64 = 39.0;
const RAIL: f64 = 16.0;
const NOTE: [u8; 3] = [30, 44, 200];
const SELECTION: [u8; 3] = [190, 25, 25];

pub(super) fn playback_label(page_turn: bool) -> &'static str {
    if page_turn {
        "Page Turn"
    } else {
        "Keyboard Follow"
    }
}

#[derive(Clone, Copy)]
enum TrackColumn {
    Tempo(u64),
    Meter(u64),
    Part(SequencePart),
    Controller(SequencePart, Controller),
    Band(u64),
    Harmony(HarmonyTrack),
    Timed(TimedTrack),
    Pattern(u64),
    Wave(WavePartAddress, u32),
}

impl TrackColumn {
    fn track(self) -> u64 {
        match self {
            Self::Tempo(track) | Self::Meter(track) | Self::Band(track) | Self::Pattern(track) => {
                track
            }
            Self::Part(part) | Self::Controller(part, _) => part.track,
            Self::Harmony(track) => track.index,
            Self::Timed(track) => track.index,
            Self::Wave(address, _) => address.track,
        }
    }

    fn width(self) -> f64 {
        match self {
            Self::Part(_) => 257.0,
            Self::Controller(..) => 106.0,
            Self::Wave(..) => 116.0,
            Self::Pattern(_) => 162.0,
            _ => 92.0,
        }
    }

    fn minimum_width(self) -> f64 {
        if matches!(self, Self::Part(_)) { 100.0 } else { 46.0 }
    }

    fn layout_key(self) -> String {
        let track = self.track();
        match self {
            Self::Part(part) => format!("{track}:part:{}", part.channel),
            Self::Controller(part, controller) => format!(
                "{track}:cc:{}:{}:{}:{}", part.channel, controller.kind, controller.data, controller.parameter
            ),
            Self::Wave(address, layer) => format!("{track}:wave:{}:{layer}", address.part),
            Self::Tempo(_) => format!("{track}:tempo"),
            Self::Meter(_) => format!("{track}:meter"),
            Self::Band(_) => format!("{track}:band"),
            Self::Harmony(_) => format!("{track}:harmony"),
            Self::Timed(_) => format!("{track}:timed"),
            Self::Pattern(_) => format!("{track}:pattern"),
        }
    }

    fn label(self) -> String {
        match self {
            Self::Tempo(_) => "Tempo".into(),
            Self::Meter(_) => "Time Sig".into(),
            Self::Part(part) => {
                format!("{}: Sequence · PChannel {}", part.groups, part.channel + 1)
            }
            Self::Controller(_, controller) => controller.label(),
            Self::Band(_) => "Band".into(),
            Self::Harmony(track) => track.kind.label().into(),
            Self::Timed(track) => track.kind.label().into(),
            Self::Pattern(_) => "Pattern".into(),
            Self::Wave(address, layer) => {
                format!("Wave {} · Layer {}", address.part + 1, layer + 1)
            }
        }
    }
}

#[derive(Clone, Copy)]
struct Column {
    kind: TrackColumn,
    rect: Rect,
    low_pitch: u8,
}

impl Column {
    fn pitches(self) -> u8 {
        (self.rect.width() / 10.0).floor() as u8
    }

    fn pitch_width(self) -> f64 {
        self.rect.width() / f64::from(self.pitches().max(1))
    }

    fn pitch_x(self, pitch: u8) -> f64 {
        self.rect.x0 + (f64::from(pitch) - f64::from(self.low_pitch)) * self.pitch_width()
    }

    fn pitch_at(self, x: f64) -> u8 {
        self.low_pitch
            + ((x - self.rect.x0) / self.pitch_width())
                .floor()
                .clamp(0.0, f64::from(self.pitches().saturating_sub(1))) as u8
    }
}

struct VerticalLayout {
    view: VerticalView,
    content: Rect,
    roll: Rect,
    columns: Vec<Column>,
    total_width: f64,
    keep_time: bool,
}

pub(super) struct ColumnResize {
    document: DocumentId,
    key: String,
    initial: f64,
    minimum: f64,
    origin: f64,
}

impl ColumnResize {
    fn width(&self, position: f64) -> f64 {
        (self.initial + position - self.origin).round().clamp(self.minimum, 640.0)
    }
}

impl VerticalLayout {
    fn new(
        window: &DocumentWindow,
        frame: Rect,
        view: VerticalView,
        keep_time: bool,
        resized: Option<(&str, f64)>,
    ) -> Self {
        let content = Rect::new(
            frame.x0 + 4.0,
            frame.y0 + 23.0,
            frame.x1 - 4.0,
            frame.y1 - 4.0,
        );
        let roll = Rect::new(
            content.x0 + RULER_WIDTH,
            content.y0 + HEADER_HEIGHT,
            content.x1 - RAIL,
            content.y1 - KEYBOARD_HEIGHT - RAIL,
        );
        let mut tracks = Vec::new();
        for event in &window.tempo {
            if !tracks
                .iter()
                .any(|track: &TrackColumn| track.track() == event.track)
            {
                tracks.push(TrackColumn::Tempo(event.track));
            }
        }
        for event in &window.meter {
            if !tracks.iter().any(|track| track.track() == event.track) {
                tracks.push(TrackColumn::Meter(event.track));
            }
        }
        for &part in &window.parts {
            tracks.push(TrackColumn::Part(part));
            if let Some((controllers, _)) =
                window.vertical_controllers.get(&(part.track, part.channel))
            {
                tracks.extend(
                    controllers
                        .iter()
                        .map(|controller| TrackColumn::Controller(part, *controller)),
                );
            }
        }
        for event in &window.bands {
            let index = event.address.track;
            if !tracks.iter().any(|track| track.track() == index) {
                tracks.push(TrackColumn::Band(index));
            }
        }
        tracks.extend(
            window
                .harmony_events
                .iter()
                .map(|(track, _)| TrackColumn::Harmony(*track)),
        );
        tracks.extend(
            window
                .timed
                .iter()
                .map(|(track, _)| TrackColumn::Timed(*track)),
        );
        tracks.extend(
            window
                .pattern_tracks
                .iter()
                .map(|track| TrackColumn::Pattern(*track)),
        );
        for part in &window.wave_parts {
            tracks.extend(
                (0..part.layers.saturating_add(1).min(99))
                    .map(|layer| TrackColumn::Wave(part.address, layer)),
            );
        }
        tracks.sort_by_key(|column| {
            window
                .vertical_track_order
                .iter()
                .position(|&track| track == column.track())
                .unwrap_or(usize::MAX)
        });
        let tracks: Vec<_> = tracks.into_iter().map(|kind| {
            let width = if window.vertical_column_widths.is_empty() && resized.is_none() {
                kind.width()
            } else {
                let key = kind.layout_key();
                resized.filter(|(name, _)| *name == key)
                    .map(|(_, width)| width)
                    .or_else(|| window.vertical_column_widths.get(&key).copied())
                    .unwrap_or_else(|| kind.width())
                    .clamp(kind.minimum_width(), 640.0)
            };
            (kind, width)
        }).collect();
        let total_width = tracks.iter().map(|(_, width)| width).sum::<f64>();
        let offset = view
            .column_scroll
            .min((total_width - roll.width()).max(0.0));
        let mut left = roll.x0 - offset;
        let columns = tracks
            .into_iter()
            .map(|(kind, width)| {
                let right = left + width;
                let low_pitch = match kind {
                    TrackColumn::Part(part) => window
                        .notes
                        .iter()
                        .filter(|note| (note.track, note.channel) == (part.track, part.channel))
                        .map(|note| note.pitch)
                        .min()
                        .unwrap_or(60)
                        .min(if part.channel % 16 == 9 { 23 } else { 47 }),
                    _ => 0,
                };
                let column = Column {
                    kind,
                    rect: Rect::new(left, roll.y0, right, roll.y1),
                    low_pitch,
                };
                left = right;
                column
            })
            .collect();
        Self {
            view,
            content,
            roll,
            columns,
            total_width,
            keep_time,
        }
    }

    fn scale(&self) -> f64 {
        self.view.points_per_quarter / QUARTER as f64
    }

    fn y(&self, tick: i64) -> f64 {
        self.roll.y1 - ((tick as f64 - self.view.first_tick) * self.scale()).round()
    }

    fn tick(&self, y: f64) -> i64 {
        (self.view.first_tick + (self.roll.y1 - y) / self.scale()).round() as i64
    }

    fn span(&self) -> f64 {
        self.roll.height().max(0.0) / self.scale()
    }

    fn part(&self, requested: SequencePart) -> Option<Column> {
        self.columns
            .iter()
            .copied()
            .find(|column| matches!(column.kind, TrackColumn::Part(part) if part == requested))
    }

    fn column_at(&self, x: f64) -> Option<Column> {
        if !(self.roll.x0..self.roll.x1).contains(&x) {
            return None;
        }
        self.columns
            .iter()
            .copied()
            .find(|column| (column.rect.x0..column.rect.x1).contains(&x))
    }

    fn ruler_header(&self) -> Rect {
        Rect::new(self.content.x0, self.content.y0, self.roll.x0, self.roll.y0)
    }

    fn note(&self, column: Column, note: Note, tick: i64) -> Rect {
        let x = column.pitch_x(note.pitch);
        let bottom = self.y(tick);
        let top = self.y(tick.saturating_add(note.length)).min(bottom - 3.0);
        Rect::new(x + 1.0, top, x + column.pitch_width() - 1.0, bottom)
            .intersect(column.rect)
            .intersect(self.roll)
    }

    fn bar(&self, time: bool, length: i64) -> ScrollBar {
        if time {
            let visible = self.span();
            let range = (length as f64 - visible).max(0.0);
            ScrollBar::vertical(
                Rect::new(self.roll.x1, self.roll.y0, self.content.x1, self.roll.y1),
                (range - self.view.first_tick).max(0.0),
                length as f64,
                visible,
            )
        } else {
            ScrollBar::new(
                Rect::new(
                    self.content.x0,
                    self.content.y1 - RAIL,
                    self.roll.x1,
                    self.content.y1,
                ),
                self.view.column_scroll,
                self.total_width + RULER_WIDTH,
                self.roll.width() + RULER_WIDTH,
            )
        }
    }
}

impl Views {
    pub(super) fn vertical_active(&self) -> bool {
        self.application.vertical
            && self
                .active_window()
                .and_then(|window| window.vertical)
                .is_some_and(|view| view.visible)
    }

    pub(super) fn set_vertical_presentation(
        &mut self,
        page_turn: Option<bool>,
    ) -> Result<(), String> {
        if !self.application.vertical {
            return Ok(());
        }
        let initial = self.application.vertical_page_turn;
        let cursor = self.cursor;
        let Some(window) = self.active_window_mut() else {
            return Ok(());
        };
        let first_open = window.vertical.is_none() && page_turn.is_none();
        if let Some(view) = &mut window.vertical {
            if let Some(pages) = page_turn {
                view.page_turn = pages;
            } else {
                view.visible = !view.visible;
            }
            view.browsing = false;
        } else if page_turn.is_none() {
            window.vertical = Some(VerticalView {
                page_turn: initial,
                first_tick: cursor as f64,
                ..VerticalView::default()
            });
        }
        self.drag = None;
        self.marquee = None;
        self.focus(TIMELINE);
        if first_open {
            self.reload()?;
        }
        Ok(())
    }

    fn vertical_frame(&self, id: DocumentId) -> Option<Rect> {
        self.workspace
            .window_rects(self.sections.workspace)
            .into_iter()
            .find_map(|(next, frame)| (id == next).then_some(frame))
    }

    fn vertical_layout(&self) -> Option<VerticalLayout> {
        if !self.vertical_active() {
            return None;
        }
        let window = self.active_window()?;
        Some(VerticalLayout::new(
            window,
            self.vertical_frame(window.id)?,
            window.vertical?,
            false,
            self.preview_column_width(window.id),
        ))
    }

    fn preview_column_width(&self, id: DocumentId) -> Option<(&str, f64)> {
        self.vertical_column_drag.as_ref().filter(|drag| drag.document == id)
            .map(|drag| (drag.key.as_str(), drag.width(self.pointer.x)))
    }

    pub(super) fn begin_vertical_column_resize(&mut self, id: DocumentId, index: usize) -> Result<(), String> {
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        let Some(column) = self.vertical_layout().and_then(|layout| layout.columns.get(index).copied()) else {
            return Ok(());
        };
        self.vertical_column_drag = Some(ColumnResize {
            document: id,
            key: column.kind.layout_key(),
            initial: column.rect.width(),
            minimum: column.kind.minimum_width(),
            origin: self.pointer.x,
        });
        Ok(())
    }

    fn commit_column_width(&mut self, drag: ColumnResize, width: f64) {
        if width != drag.initial
            && let Some(window) = self.workspace.window_mut(drag.document)
        {
            window.vertical_column_widths.insert(drag.key, width);
        }
    }

    pub(super) fn finish_vertical_column_resize(&mut self) -> bool {
        let Some(drag) = self.vertical_column_drag.take() else {
            return false;
        };
        let width = drag.width(self.pointer.x);
        self.commit_column_width(drag, width);
        true
    }

    pub(super) fn step_vertical_column_width(&mut self, id: DocumentId, index: usize, delta: f64) -> Result<(), String> {
        self.begin_vertical_column_resize(id, index)?;
        if let Some(drag) = self.vertical_column_drag.take() {
            let width = drag.width(drag.origin + delta);
            self.commit_column_width(drag, width);
        }
        Ok(())
    }

    pub(super) fn vertical_note_bounds(&self, note: Note, tick: i64) -> Option<Rect> {
        let layout = self.vertical_layout()?;
        let part = self.active_window()?.part()?;
        Some(layout.note(layout.part(part)?, note, tick))
    }

    pub(super) fn vertical_selection_bounds(&self) -> Option<Rect> {
        let layout = self.vertical_layout()?;
        let part = layout.part(self.active_window()?.part()?)?;
        Some(part.rect.intersect(layout.roll))
    }

    pub(super) fn vertical_drag_coordinates(
        &self,
        point: Point,
        part: SequencePart,
    ) -> Option<(i64, f64)> {
        let layout = self.vertical_layout()?;
        let column = layout.part(part)?;
        Some((layout.tick(point.y), f64::from(column.pitch_at(point.x))))
    }

    pub(super) fn cycle_vertical_ruler(&mut self, id: DocumentId) -> Result<(), String> {
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        let following =
            self.playing && self.workspace.sounding == Some(id) && !self.workspace.hold_edit_cursor;
        if let Some(view) = self
            .workspace
            .window_mut(id)
            .and_then(|win| win.vertical.as_mut())
        {
            if following && view.browsing {
                view.browsing = false;
                self.update_vertical_playhead(id, self.playhead, true);
            } else if !following {
                view.ruler_music = !view.ruler_music;
                view.ruler_clock = !view.ruler_music;
            }
        }
        Ok(())
    }

    pub(super) fn update_vertical_playhead(&mut self, id: DocumentId, tick: i64, playing: bool) {
        if !self.application.vertical {
            return;
        }
        let Some(frame) = self.vertical_frame(id) else {
            return;
        };
        let Some(window) = self.workspace.window_mut(id) else {
            return;
        };
        let Some(view) = &mut window.vertical else {
            return;
        };
        if !view.visible {
            return;
        }
        let height = (frame.height() - 27.0 - HEADER_HEIGHT - KEYBOARD_HEIGHT - RAIL).max(0.0);
        let span = height * QUARTER as f64 / view.points_per_quarter;
        let maximum = (window.length as f64 - span).max(0.0);
        if playing && !view.browsing {
            let now = tick as f64;
            if !view.page_turn {
                view.first_tick = now;
            } else if now < view.first_tick || now >= view.first_tick + span * 0.9 {
                view.first_tick = (now - span * 0.25).clamp(0.0, maximum);
            }
        } else if !playing {
            view.first_tick = view.first_tick.clamp(0.0, maximum);
            view.browsing = false;
        }
    }

    pub(super) fn zoom_vertical(&mut self, factor: f64) -> bool {
        let Some(layout) = self.vertical_layout() else {
            return false;
        };
        let anchor = if self.playing && self.workspace.active == self.workspace.sounding {
            self.playhead
        } else {
            self.cursor
        };
        let offset = layout.roll.y1 - layout.y(anchor);
        if let Some(window) = self.active_window_mut()
            && let Some(view) = &mut window.vertical
        {
            view.points_per_quarter = (view.points_per_quarter * factor).clamp(5.0, 288.0);
            let scale = view.points_per_quarter / QUARTER as f64;
            view.first_tick = (anchor as f64 - offset / scale).clamp(
                0.0,
                (window.length as f64 - layout.roll.height() / scale).max(0.0),
            );
        }
        true
    }

    fn set_vertical_scroll(&mut self, time: bool, position: f64, maximum: f64) {
        let playing = self.playing && self.workspace.active == self.workspace.sounding;
        if let Some(view) = self
            .active_window_mut()
            .and_then(|window| window.vertical.as_mut())
        {
            let position = position.clamp(0.0, maximum);
            if time {
                view.first_tick = maximum - position;
                view.browsing = playing;
            } else {
                view.column_scroll = position;
            }
        }
    }

    pub(super) fn wheel_vertical(&mut self, delta: f64) -> bool {
        let Some(layout) = self
            .vertical_layout()
            .filter(|layout| layout.content.contains(self.pointer))
        else {
            return false;
        };
        if self.modifiers.control_key() {
            return self.zoom_vertical(if delta > 0.0 { 1.25 } else { 0.8 });
        }
        let time = !self.modifiers.shift_key();
        let length = self.active_window().map_or(0, |window| window.length);
        let bar = layout.bar(time, length);
        let position = if time {
            bar.maximum - layout.view.first_tick - delta / layout.scale()
        } else {
            layout.view.column_scroll - delta
        };
        self.set_vertical_scroll(time, position, bar.maximum);
        true
    }

    pub(super) fn move_vertical_scroll(&mut self) {
        let Some((time, origin, position)) = self.vertical_scroll_drag else {
            return;
        };
        let Some(layout) = self.vertical_layout() else {
            return;
        };
        let length = self.active_window().map_or(0, |window| window.length);
        let bar = layout.bar(time, length);
        let (distance, travel) = if time {
            (
                self.pointer.y - origin,
                bar.track.height() - bar.thumb.height(),
            )
        } else {
            (
                self.pointer.x - origin,
                bar.track.width() - bar.thumb.width(),
            )
        };
        if travel > 0.0 {
            self.set_vertical_scroll(
                time,
                position + distance * bar.maximum / travel,
                bar.maximum,
            );
        }
    }

    pub(super) fn press_vertical(&mut self, id: DocumentId) -> Result<bool, String> {
        let Some(layout) = self.vertical_layout() else {
            return Ok(false);
        };
        let pointer = self.pointer;
        let length = self.active_window().map_or(0, |window| window.length);
        for time in [true, false] {
            let bar = layout.bar(time, length);
            if bar.maximum == 0.0 {
                continue;
            }
            let position = if time {
                (bar.maximum - layout.view.first_tick).max(0.0)
            } else {
                layout.view.column_scroll
            };
            let step = if time { QUARTER as f64 } else { 24.0 };
            if bar.left.contains(pointer) || bar.right.contains(pointer) {
                let delta = if bar.left.contains(pointer) {
                    -step
                } else {
                    step
                };
                self.set_vertical_scroll(time, position + delta, bar.maximum);
                return Ok(true);
            }
            if bar.thumb.contains(pointer) {
                self.vertical_scroll_drag =
                    Some((time, if time { pointer.y } else { pointer.x }, position));
                return Ok(true);
            }
            if bar.track.contains(pointer) {
                let before = if time {
                    pointer.y < bar.thumb.y0
                } else {
                    pointer.x < bar.thumb.x0
                };
                let page = if time {
                    layout.span()
                } else {
                    layout.roll.width()
                };
                self.set_vertical_scroll(
                    time,
                    position + if before { -page } else { page },
                    bar.maximum,
                );
                return Ok(true);
            }
        }
        let cursor = layout
            .tick(pointer.y)
            .clamp(0, length.saturating_sub(1).max(0));
        if pointer.x < layout.roll.x0 && (layout.roll.y0..layout.roll.y1).contains(&pointer.y) {
            self.cursor = cursor;
            self.replace_note_selection([]);
            return Ok(true);
        }
        let Some(column) = layout.column_at(pointer.x) else {
            return Ok(true);
        };
        if let TrackColumn::Part(part) = column.kind {
            if self.active_window().and_then(|window| window.part()) != Some(part) {
                self.select_part(id, part)?;
            }
            self.cursor_pitch = column.pitch_at(pointer.x);
            if (layout.roll.y1..layout.roll.y1 + KEYBOARD_HEIGHT).contains(&pointer.y) {
                self.pressed_key = Some(self.cursor_pitch);
                self.prepare_audio_output()?;
                self.session
                    .audition_sequence_key(part, self.cursor_pitch, self.cursor)?;
            } else if layout.roll.contains(pointer) {
                if let Some(note) = self.note_at_pointer() {
                    let bottom = layout.y(note.tick);
                    let top = layout.y(note.tick + note.length).min(bottom - 3.0);
                    let reach = ((bottom - top) / 3.0).min(5.0);
                    let kind = if bottom - pointer.y < reach {
                        NoteDragKind::Start
                    } else if pointer.y - top < reach {
                        NoteDragKind::End
                    } else {
                        NoteDragKind::Move
                    };
                    self.begin_note_drag(note, kind);
                } else {
                    self.cursor = cursor;
                    self.press_empty_sequence(id)?;
                }
            }
        } else if layout.roll.contains(pointer) {
            self.cursor = cursor;
        }
        Ok(true)
    }

    pub(super) fn context_vertical(&mut self, id: DocumentId) -> Result<(), String> {
        let Some(layout) = self.vertical_layout() else {
            return Ok(());
        };
        let point = self.pointer;
        if layout.ruler_header().contains(point) {
            self.menu = Some((Menu::VerticalRuler, point));
            self.submenu = None;
            return Ok(());
        }
        let column = layout.column_at(point.x);
        if (layout.roll.y0..layout.roll.y1).contains(&point.y) {
            let limit = self
                .active_window()
                .map_or(0, |window| window.length.saturating_sub(1).max(0));
            self.cursor = layout.tick(point.y).clamp(0, limit);
        }
        let hit = self
            .controls
            .iter()
            .rev()
            .find(|control| control.bounds.contains(point))
            .map(|c| c.command);
        let menu = match column.map(|column| column.kind) {
            Some(TrackColumn::Part(part)) => {
                self.select_part(id, part)?;
                self.cursor_pitch = column.unwrap().pitch_at(point.x);
                if let Some(note) = self.note_at_pointer() {
                    if !self
                        .active_window()
                        .is_some_and(|win| win.selected_notes.contains(&note.index))
                    {
                        self.replace_note_selection([note.index]);
                    }
                } else {
                    self.replace_note_selection([]);
                }
                Menu::Timeline
            }
            Some(TrackColumn::Controller(part, controller)) => {
                self.select_part(id, part)?;
                Menu::Cc(Some(controller))
            }
            Some(TrackColumn::Tempo(track)) => Menu::Tempo(id, track),
            Some(TrackColumn::Meter(track)) => Menu::Meter(id, track),
            Some(TrackColumn::Harmony(track)) => Menu::HarmonyLane(match hit {
                Some(Command::Harmony(HarmonyCommand::Edit(spot))) => spot,
                _ => HarmonySpot {
                    id,
                    track,
                    tick: self.cursor,
                    event: u64::MAX,
                },
            }),
            Some(TrackColumn::Timed(track)) => Menu::TimedLane(match hit {
                Some(Command::Timed(TimedCommand::Edit(spot))) => spot,
                _ => TimedSpot {
                    id,
                    track,
                    tick: self.cursor,
                    event: u64::MAX,
                    lower: false,
                },
            }),
            Some(TrackColumn::Wave(part, layer)) => {
                let selected = match hit {
                    Some(Command::WaveTrack(WaveTrackCommand::Select(_, address))) => Some(address),
                    _ => None,
                };
                self.select_wave_event(id, selected);
                Menu::WaveLane(id, part, layer)
            }
            Some(TrackColumn::Pattern(_)) => Menu::EmbeddedPatterns(id),
            _ => Menu::Timeline,
        };
        self.menu = Some((menu, point));
        self.submenu = None;
        Ok(())
    }

    pub(super) fn paint_vertical(
        &mut self,
        marks: &mut Vec<Mark>,
        id: DocumentId,
        frame: Rect,
        active: bool,
    ) -> Result<bool, String> {
        if !self.application.vertical {
            return Ok(false);
        }
        let Some(win) = self.workspace.window(id) else {
            return Ok(false);
        };
        let Some(view) = win.vertical.filter(|view| view.visible) else {
            return Ok(false);
        };
        let win = win.clone();
        let following =
            self.playing && self.workspace.sounding == Some(id) && !self.workspace.hold_edit_cursor;
        let layout = VerticalLayout::new(
            &win,
            frame,
            view,
            following && !view.page_turn && !view.browsing,
            self.preview_column_width(id),
        );
        if layout.roll.width() <= 0.0 || layout.roll.height() <= 0.0 {
            return Ok(true);
        }
        classic::sunken(marks, layout.content, PANEL);
        let ruler = Rect::new(
            layout.content.x0,
            layout.roll.y0,
            layout.roll.x0,
            layout.roll.y1,
        );
        classic::sunken(marks, ruler, WHITE);
        let ruler_mode = match (
            following && view.browsing,
            view.ruler_music,
            view.ruler_clock,
        ) {
            (true, _, _) => "Follow",
            (false, true, true) => "Bar / Sec",
            (false, _, true) => "Sec",
            _ => "Bar",
        };
        self.control(
            marks,
            Control::new(
                Command::CycleVerticalRuler(id),
                layout.ruler_header(),
                ruler_mode,
            ),
        );
        self.vertical_grid(marks, &layout, id, None, ruler, true)?;
        if view.ruler_clock {
            for mark in self.session.clock_marks(
                id,
                layout.tick(ruler.y1),
                layout.tick(ruler.y0),
                ((ruler.height() / 25.0).round() as usize).max(1),
            )? {
                let y = layout.y(mark.tick).min(ruler.y1);
                if y >= ruler.y0 + 13.0 {
                    self.label_fit(
                        marks,
                        &format!("{}:{:02}", mark.seconds / 60, mark.seconds % 60),
                        Rect::new(ruler.x0 + 3.0, y - 13.0, ruler.x0 + 34.0, y),
                        INK,
                    );
                }
            }
        }
        for (index, &column) in layout.columns.iter().enumerate() {
            let body = column.rect.intersect(layout.roll);
            if body.is_zero_area() {
                continue;
            }
            let header = Rect::new(body.x0, layout.content.y0, body.x1, layout.roll.y0);
            classic::raised(marks, header, FACE);
            if let TrackColumn::Part(part) = column.kind {
                self.control(
                    marks,
                    Control::new(
                        Command::SelectPart(id, part),
                        header.inset(-1.0),
                        column.kind.label(),
                    )
                    .row(win.part() == Some(part)),
                );
                self.vertical_keyboard(
                    marks,
                    &layout,
                    column,
                    body,
                    active && win.part() == Some(part),
                );
                classic::sunken(marks, body, WHITE);
                for pitch in column.low_pitch..column.low_pitch + column.pitches() {
                    let x = column.pitch_x(pitch);
                    if matches!(pitch % 12, 1 | 3 | 6 | 8 | 10) {
                        marks.push(Mark::Rect(
                            Rect::new(x, body.y0, x + column.pitch_width(), body.y1)
                                .intersect(body),
                            [232, 232, 232],
                        ));
                    }
                    marks.push(Mark::Rect(
                        Rect::new(x, body.y0, x + 1.0, body.y1).intersect(body),
                        [196, 196, 196],
                    ));
                }
                self.vertical_grid(marks, &layout, id, Some(part.track), body, false)?;
                for &note in win
                    .notes
                    .iter()
                    .filter(|note| (note.track, note.channel) == (part.track, part.channel))
                {
                    let preview = self.drag.as_ref().filter(|_| active).and_then(|drag| {
                        drag.preview.iter().find(|entry| entry.index == note.index)
                    });
                    let note = preview.copied().unwrap_or(note);
                    let bounds = layout.note(column, note, note.tick);
                    if !bounds.is_zero_area() {
                        let selected =
                            win.part() == Some(part) && win.selected_notes.contains(&note.index);
                        marks.push(Mark::Rect(
                            bounds,
                            if preview.is_some() || selected {
                                SELECTION
                            } else {
                                NOTE
                            },
                        ));
                    }
                }
            } else {
                if matches!(column.kind, TrackColumn::Pattern(_)) {
                    self.control(
                        marks,
                        Control::new(
                            Command::Menu(Menu::EmbeddedPatterns(id)),
                            header.inset(-1.0),
                            "Patterns…",
                        )
                        .row(false),
                    );
                } else {
                    self.label_fit(marks, &column.kind.label(), header.inset(-3.0), INK);
                }
                classic::sunken(marks, body, [238, 238, 238]);
                self.vertical_grid(marks, &layout, id, Some(column.kind.track()), body, false)?;
                self.vertical_events(marks, &layout, &win, column, body);
            }
            if column.rect.x1 <= layout.roll.x1 && header.width() >= 5.0 {
                let grip = Rect::new(header.x1 - 5.0, header.y0, header.x1, header.y1);
                let command = Command::ResizeVerticalColumn(id, index);
                classic::button(marks, grip, classic::State {
                    enabled: true, pressed: self.pressed == Some(command),
                    selected: false, focused: false,
                });
                if self.chrome_focus == Some(command) {
                    classic::focus(marks, grip.inset(-1.0), INK);
                }
                self.controls.push(Control::new(command, grip, format!("Resize {}", column.kind.label())));
            }
        }
        if following && !layout.keep_time {
            let y = layout.y(self.playhead);
            if (layout.roll.y0..=layout.roll.y1).contains(&y) {
                marks.push(Mark::Rect(
                    Rect::new(ruler.x0, y, layout.roll.x1, y + 1.0),
                    SELECTION,
                ));
            }
        } else if !following {
            let cursor = if active { self.cursor } else { win.cursor };
            let y = layout.y(cursor);
            if (layout.roll.y0..=layout.roll.y1).contains(&y) {
                marks.push(Mark::Rect(
                    Rect::new(ruler.x0, y, layout.roll.x1, y + 1.0),
                    [24, 60, 142],
                ));
            }
        }
        if active && let Some(selection) = self.marquee_rect() {
            classic::focus(marks, selection, INK);
        }
        for time in [true, false] {
            layout.bar(time, win.length).paint(marks, None);
        }
        Ok(true)
    }

    fn vertical_grid(
        &mut self,
        marks: &mut Vec<Mark>,
        layout: &VerticalLayout,
        id: DocumentId,
        track: Option<u64>,
        area: Rect,
        ruler: bool,
    ) -> Result<(), String> {
        let mut data = vec![GridLine::default(); 4 + (area.height() / 2.0).ceil() as usize];
        let begin = layout.tick(area.y1).max(0);
        let end = layout.tick(area.y0).min(i64::from(i32::MAX));
        let count = self.session.grid_lines(
            id,
            track,
            begin,
            end,
            (4.0 / layout.scale()).ceil() as i64,
            &mut data,
        )?;
        for line in &data[..count] {
            let y = layout.y(line.tick).clamp(area.y0, area.y1 - 1.0);
            let color = match line.level {
                2 => INK,
                1 => [115, 115, 187],
                _ => [209, 209, 238],
            };
            marks.push(Mark::Rect(Rect::new(area.x0, y, area.x1, y + 1.0), color));
            if ruler && line.level == 2 && layout.view.ruler_music {
                self.label_fit(
                    marks,
                    &line.measure.to_string(),
                    Rect::new(
                        if layout.view.ruler_clock {
                            area.x0 + 35.0
                        } else {
                            area.x0 + 5.0
                        },
                        (y - 15.0).max(area.y0),
                        area.x1 - 2.0,
                        y,
                    ),
                    INK,
                );
            }
        }
        Ok(())
    }

    fn vertical_keyboard(
        &mut self,
        marks: &mut Vec<Mark>,
        layout: &VerticalLayout,
        column: Column,
        body: Rect,
        active: bool,
    ) {
        let keys = Rect::new(body.x0, body.y1, body.x1, body.y1 + KEYBOARD_HEIGHT);
        classic::sunken(marks, keys, [255, 255, 235]);
        for pitch in column.low_pitch..column.low_pitch + column.pitches() {
            let left = column.pitch_x(pitch);
            let right = left + column.pitch_width();
            let black = matches!(pitch % 12, 1 | 3 | 6 | 8 | 10);
            let end = if black { keys.y1 - 10.0 } else { keys.y1 };
            let bounds = Rect::new(left, keys.y0, right - 1.0, end).intersect(keys);
            if bounds.is_zero_area() {
                continue;
            }
            if active && self.pressed_key == Some(pitch) {
                classic::sunken(marks, bounds, [157, 191, 231]);
            } else if black {
                marks.push(Mark::Rect(bounds, INK));
            } else {
                marks.push(Mark::Rect(
                    Rect::new(
                        (right - 1.0).max(keys.x0),
                        keys.y0,
                        right.min(keys.x1),
                        keys.y1,
                    )
                    .intersect(keys),
                    classic::SHADOW,
                ));
                if pitch % 12 == 0 && left >= layout.roll.x0 && right <= layout.roll.x1 {
                    self.label_fit(
                        marks,
                        &format!("C{}", i16::from(pitch) / 12 - 1),
                        Rect::new(left, keys.y1 - 14.0, right + 5.0, keys.y1).intersect(keys),
                        INK,
                    );
                }
            }
        }
    }

    fn vertical_events(
        &mut self,
        marks: &mut Vec<Mark>,
        layout: &VerticalLayout,
        window: &DocumentWindow,
        column: Column,
        area: Rect,
    ) {
        let mut row = |tick, name: &str, command: Option<Command>| {
            let y = layout.y(tick);
            if y <= area.y0 || y > area.y1 {
                return;
            }
            let rect = Rect::new(area.x0 + 2.0, (y - 17.0).max(area.y0), area.x1 - 2.0, y);
            if let Some(command) = command {
                self.control(marks, Control::new(command, rect, name).row(false));
            } else {
                self.label_fit(marks, name, rect, INK);
            }
        };
        let id = window.id;
        match column.kind {
            TrackColumn::Tempo(track) => {
                for tempo in window
                    .tempo
                    .iter()
                    .filter(|item| item.track == track && item.index >= 0)
                {
                    row(
                        tempo.time,
                        &format!("{:.2}", tempo.bpm),
                        Some(Command::OpenTempo(id, track, tempo.index)),
                    );
                }
            }
            TrackColumn::Meter(track) => {
                for meter in window
                    .meter
                    .iter()
                    .filter(|item| item.track == track && item.index >= 0)
                {
                    row(
                        meter.time,
                        &format!("{}/{}", meter.beats, meter.denominator),
                        Some(Command::OpenMeter(id, track, meter.index)),
                    );
                }
            }
            TrackColumn::Band(track) => {
                for band in window
                    .bands
                    .iter()
                    .filter(|item| item.address.track == track)
                {
                    row(
                        band.physical,
                        &band.name,
                        Some(Command::OpenBand(id, band.address, None)),
                    );
                }
            }
            TrackColumn::Harmony(track) => {
                if let Some((_, events)) = window
                    .harmony_events
                    .iter()
                    .find(|(item, _)| *item == track)
                {
                    for event in events {
                        row(
                            event.time,
                            &event.name(),
                            Some(Command::Harmony(HarmonyCommand::Edit(HarmonySpot {
                                id,
                                track,
                                event: event.index,
                                tick: event.time,
                            }))),
                        );
                    }
                }
            }
            TrackColumn::Timed(track) => {
                if let Some((_, events)) = window.timed.iter().find(|(item, _)| *item == track) {
                    for event in events {
                        let name = if event.text.is_empty() {
                            event.reference_name.as_str()
                        } else {
                            event.text.as_str()
                        };
                        let name = if name.is_empty() {
                            track.kind.label()
                        } else {
                            name
                        };
                        row(
                            event.time,
                            name,
                            Some(Command::Timed(TimedCommand::Edit(TimedSpot {
                                id,
                                track,
                                event: event.index,
                                tick: event.time,
                                lower: false,
                            }))),
                        );
                    }
                }
            }
            TrackColumn::Wave(address, layer) => {
                for event in window
                    .wave_events
                    .iter()
                    .filter(|event| event.address.part == address && event.layer == layer)
                {
                    row(
                        event.start_tick,
                        &event.name(),
                        Some(Command::WaveTrack(WaveTrackCommand::Select(
                            id,
                            event.address,
                        ))),
                    );
                }
            }
            TrackColumn::Controller(part, controller) => {
                let (min, max) = controller.range();
                let x = |value| {
                    area.x0
                        + f64::from(i32::from(value) - min) * (area.width() - 1.0)
                            / f64::from(max - min)
                };
                let curves = window
                    .vertical_controllers
                    .get(&(part.track, part.channel))
                    .map(|(_, curves)| curves.as_slice())
                    .unwrap_or_default();
                for curve in curves.iter().filter(|curve| {
                    curve.track == part.track
                        && curve.channel == part.channel
                        && curve.controller == controller
                }) {
                    let bottom = layout.y(curve.tick);
                    let top = layout.y(curve.tick + curve.length);
                    if bottom <= area.y0 || top >= area.y1 {
                        continue;
                    }
                    let span = (bottom - top).max(1.0);
                    let x0 = x(curve.start);
                    let x1 = x(curve.end);
                    let y0 = bottom.min(area.y1);
                    let y1 = top.max(area.y0);
                    let start = x0 + (x1 - x0) * (bottom - y0) / span;
                    let end = x0 + (x1 - x0) * (bottom - y1) / span;
                    let mut path = BezPath::new();
                    path.move_to((start, y0));
                    path.line_to((end, y1));
                    path.line_to((end + 1.0, y1));
                    path.line_to((start + 1.0, y0));
                    path.close_path();
                    marks.push(Mark::Path(path, NOTE));
                }
            }
            TrackColumn::Part(_) | TrackColumn::Pattern(_) => {}
        }
    }
}
