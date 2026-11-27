use super::*;
use crate::bridge::{GridLine, HarmonyTrack, ParamCurve, ParamLane, TimedTrack};
use crate::classic::{self, FACE, PANEL, WHITE};
use crate::drawing::Mark;
use crate::workspace::{DocumentWindow, VerticalView};
use vello_gpu::kurbo::BezPath;

const RULER_WIDTH: f64 = 54.0;
const HEADER_HEIGHT: f64 = 27.0;
const KEYBOARD_HEIGHT: f64 = 39.0;
const RAIL: f64 = 16.0;
const CURVE_HIT_RADIUS: f64 = 5.0;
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
    Echo(ParamLane),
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
            Self::Echo(lane) => lane.address.track,
        }
    }

    fn width(self) -> f64 {
        match self {
            Self::Part(_) => 257.0,
            Self::Controller(..) => 106.0,
            Self::Wave(..) => 116.0,
            Self::Pattern(_) => 162.0,
            Self::Echo(_) => 126.0,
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
            Self::Echo(lane) => format!(
                "{track}:parameter:{}:{}",
                lane.address.object, lane.address.parameter
            ),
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
            Self::Echo(lane) => if lane.parameter_index == 0 {
                "Echo Wet/Dry Mix"
            } else {
                "Echo Feedback"
            }
            .into(),
        }
    }

    fn caption(self, window: &DocumentWindow) -> String {
        if let Self::Echo(lane) = self
            && let Some(object) = window
                .vertical_echo_captions
                .get(&(lane.address.track, lane.address.object))
        {
            let name = if lane.parameter_index == 0 {
                "WetDryMix"
            } else {
                "Feedback"
            };
            return format!("{object}:{name}");
        }
        self.label()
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

    fn controller_x(self, controller: Controller, value: f64) -> f64 {
        let (low, high) = controller.range();
        self.rect.x0
            + 2.0
            + (self.rect.width() - 5.0) * (value - f64::from(low)) / f64::from(high - low)
    }

    fn controller_value(self, controller: Controller, x: f64) -> i32 {
        let (low, high) = controller.range();
        let fraction = ((x - self.rect.x0 - 2.0) / (self.rect.width() - 5.0)).clamp(0.0, 1.0);
        low + (fraction * f64::from(high - low)).round() as i32
    }

    fn echo_x(self, value: f64) -> f64 {
        self.rect.x0 + 5.0 + (self.rect.width() - 10.0) * (value / 100.0).clamp(0.0, 1.0)
    }

    fn echo_value(self, x: f64) -> f32 {
        (((x - self.rect.x0 - 5.0) as f32 / (self.rect.width() - 10.0) as f32).clamp(0.0, 1.0))
            * 100.0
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

#[derive(Clone, Copy)]
enum CurveGesture {
    Draw,
    Start,
    End,
    Move,
}

pub(super) struct VerticalCurveDrag {
    document: DocumentId,
    gesture: CurveGesture,
    initial: Curve,
    preview: Option<Curve>,
    origin: Point,
    tick_at_press: i64,
    value_at_press: i32,
}

pub(super) struct VerticalEchoDrag {
    spot: ParamSpot,
    gesture: CurveGesture,
    initial: ParamCurve,
    preview: Option<ParamCurve>,
    origin: Point,
    tick_at_press: i64,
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
        tracks.extend(
            window
                .parameters
                .iter()
                .filter_map(|(lane, _)| (lane.kind == 2).then_some(TrackColumn::Echo(*lane))),
        );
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

    fn curve_hit(&self, column: Column, curve: Curve, pointer: Point) -> Option<CurveGesture> {
        let end = curve.tick + curve.length;
        let near = |tick, value| {
            (pointer.y - self.y(tick)).abs() <= CURVE_HIT_RADIUS
                && (pointer.x - column.controller_x(curve.controller, f64::from(value))).abs()
                    <= CURVE_HIT_RADIUS
        };
        if near(end, curve.end) {
            return Some(CurveGesture::End);
        }
        if near(curve.tick, curve.start) {
            return Some(CurveGesture::Start);
        }
        let tick = self.tick(pointer.y);
        if curve.length <= 0 || !(curve.tick..=end).contains(&tick) {
            return None;
        }
        let value = super::controllers::curve_value(
            curve,
            (tick - curve.tick) as f64 / curve.length as f64,
        );
        ((pointer.x - column.controller_x(curve.controller, value)).abs() <= CURVE_HIT_RADIUS)
            .then_some(CurveGesture::Move)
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
        self.vertical_curve_drag = None;
        self.vertical_echo_drag = None;
        self.last_parameter_click = None;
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

    pub(super) fn pointer_in_vertical_echo(&self) -> bool {
        self.vertical_layout().is_some_and(|layout| {
            layout.roll.contains(self.pointer)
                && layout
                    .column_at(self.pointer.x)
                    .is_some_and(|column| matches!(column.kind, TrackColumn::Echo(_)))
        })
    }

    fn preview_column_width(&self, id: DocumentId) -> Option<(&str, f64)> {
        self.vertical_column_drag.as_ref().filter(|drag| drag.document == id)
            .map(|drag| (drag.key.as_str(), drag.width(self.pointer.x)))
    }

    pub(super) fn begin_vertical_column_resize(
        &mut self,
        id: DocumentId,
        index: usize,
    ) -> Result<(), String> {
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

    pub(super) fn step_vertical_column_width(
        &mut self,
        id: DocumentId,
        index: usize,
        delta: f64,
    ) -> Result<(), String> {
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
        if let TrackColumn::Echo(lane) = column.kind {
            self.press_vertical_echo(id, &layout, column, lane)?;
        } else if let TrackColumn::Part(part) = column.kind {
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
        } else if let TrackColumn::Controller(..) = column.kind
            && layout.roll.contains(pointer)
        {
            self.select_vertical_curve(id, &layout, column, true)?;
        } else if layout.roll.contains(pointer) {
            self.cursor = cursor;
            if let TrackColumn::Wave(part, _) = column.kind {
                self.select_wave_part(id, Some(part), None);
            }
        }
        Ok(true)
    }

    fn vertical_echo_hit(
        &self,
        id: DocumentId,
        layout: &VerticalLayout,
        lane: ParamLane,
    ) -> Result<Option<(ParamCurve, [i64; 2])>, String> {
        if !layout.roll.contains(self.pointer) {
            return Ok(None);
        }
        let Some((_, curves)) = self.workspace.window(id).and_then(|window| {
            window
                .parameters
                .iter()
                .find(|(entry, _)| entry.address == lane.address)
        }) else {
            return Ok(None);
        };
        for &curve in curves.iter().rev() {
            let mut ticks = [curve.start, curve.end];
            if lane.uses_vertical_clock() {
                self.session.score_clock_ticks(id, &mut ticks)?;
            }
            let start = layout.y(ticks[0]);
            let end = layout.y(ticks[1]).min(start - 2.0);
            if (end - 3.0..=start + 3.0).contains(&self.pointer.y) {
                return Ok(Some((curve, ticks)));
            }
        }
        Ok(None)
    }

    fn vertical_echo_time(&self, spot: ParamSpot, tick: i64) -> Result<i64, String> {
        if spot.lane.uses_vertical_clock() {
            return self.session.score_clock_milliseconds(spot.id, tick);
        }
        Ok(tick)
    }

    fn vertical_echo_snap(&self, spot: ParamSpot, tick: i64) -> Result<i64, String> {
        let snap = self
            .workspace
            .window(spot.id)
            .map_or(SnapMode::Grid, |window| window.snap);
        self.session
            .snap_sequence(spot.lane.address.track, tick, snap)
    }

    fn press_vertical_echo(
        &mut self,
        id: DocumentId,
        layout: &VerticalLayout,
        column: Column,
        lane: ParamLane,
    ) -> Result<(), String> {
        let length = self.workspace.window(id).map_or(0, |window| window.length);
        if !layout.roll.contains(self.pointer) || length <= 0 {
            return Ok(());
        }
        let tick = layout.tick(self.pointer.y).clamp(0, length - 1);
        let hit = self.vertical_echo_hit(id, layout, lane)?;
        let spot = ParamSpot {
            id,
            lane,
            index: hit.map_or(u64::MAX, |(curve, _)| curve.index),
            time: tick,
        };
        self.cursor = self.vertical_echo_snap(spot, tick)?.clamp(0, length - 1);
        if self.parameter_armed == Some((id, lane.address)) {
            self.parameter_armed = None;
            self.last_parameter_click = None;
            self.select_echo(spot, Vec::new());
            let start = self
                .vertical_echo_time(spot, self.cursor)?
                .clamp(0, i32::MAX.into());
            let value = column.echo_value(self.pointer.x);
            self.vertical_echo_drag = Some(VerticalEchoDrag {
                spot,
                gesture: CurveGesture::Draw,
                origin: self.pointer,
                tick_at_press: tick,
                preview: None,
                initial: ParamCurve {
                    index: u64::MAX,
                    start,
                    end: start,
                    from: value,
                    to: value,
                    shape: 16,
                    flags: 0,
                },
            });
            return Ok(());
        }
        let Some((curve, [start, end])) = hit else {
            self.last_parameter_click = None;
            self.select_echo(spot, Vec::new());
            return Ok(());
        };
        self.cursor = start;
        let command = self.modifiers.super_key()
            || (cfg!(not(target_os = "macos")) && self.modifiers.control_key());
        if command {
            let mut selection = self.echo_indices(id, lane.address).to_vec();
            if let Some(index) = selection.iter().position(|&index| index == curve.index) {
                selection.remove(index);
            } else {
                selection.push(curve.index);
            }
            self.last_parameter_click = None;
            self.select_echo(spot, selection);
            return Ok(());
        }
        self.select_echo(spot, vec![curve.index]);
        let now = Instant::now();
        let double = self
            .last_parameter_click
            .is_some_and(|(last, point, time)| {
                last.id == id
                    && last.lane.address == lane.address
                    && last.index == curve.index
                    && self.pointer.distance(point) <= 4.0
                    && now.duration_since(time) <= Duration::from_millis(450)
            });
        self.last_parameter_click = (!double).then_some((spot, self.pointer, now));
        if double {
            return self.param_command(ParamCommand::Edit(spot));
        }
        if super::parameters::editable_echo_curve(curve)
            && (0..=self.vertical_echo_time(spot, length)?).contains(&(curve.end - curve.start))
        {
            let near = |value, tick| {
                (column.echo_x(value) - self.pointer.x).abs() <= 5.0
                    && (layout.y(tick) - self.pointer.y).abs() <= 5.0
            };
            let gesture = if near(f64::from(curve.to), end) {
                CurveGesture::End
            } else if near(f64::from(curve.from), start) {
                CurveGesture::Start
            } else {
                CurveGesture::Move
            };
            self.vertical_echo_drag = Some(VerticalEchoDrag {
                spot,
                gesture,
                initial: curve,
                preview: None,
                origin: self.pointer,
                tick_at_press: tick,
            });
        }
        Ok(())
    }

    pub(super) fn preview_vertical_echo(&mut self) -> Result<(), String> {
        let Some(drag) = &self.vertical_echo_drag else {
            return Ok(());
        };
        if self.pointer.distance(drag.origin) < 3.0 {
            if let Some(drag) = &mut self.vertical_echo_drag {
                drag.preview = None;
            }
            return Ok(());
        }
        let Some(layout) = self.vertical_layout() else {
            return Ok(());
        };
        let spot = drag.spot;
        let Some(column) = layout
            .columns
            .iter()
            .find(|column| {
                matches!(column.kind,
            TrackColumn::Echo(lane) if lane.address == spot.lane.address)
            })
            .copied()
        else {
            return Ok(());
        };
        let length = self
            .workspace
            .window(spot.id)
            .map_or(0, |window| window.length);
        let limit = self
            .vertical_echo_time(spot, length)?
            .clamp(0, i32::MAX.into());
        let position = layout.tick(self.pointer.y).clamp(0, length);
        let target_tick = |tick| {
            if self.modifiers.alt_key() {
                Ok(tick)
            } else {
                self.vertical_echo_snap(spot, tick)
            }
        };
        let mut curve = drag.initial;
        if matches!(drag.gesture, CurveGesture::Draw) {
            let at = self
                .vertical_echo_time(spot, target_tick(position)?)?
                .clamp(0, limit);
            let value = column.echo_value(self.pointer.x);
            if at < curve.start {
                curve.end = curve.start;
                curve.start = at;
                curve.from = value;
            } else {
                curve.end = at;
                curve.to = value;
            }
        } else {
            let delta = position - drag.tick_at_press;
            let moved = |time| -> Result<i64, String> {
                if delta == 0 {
                    return Ok(time);
                }
                let mut tick = [time];
                if spot.lane.uses_vertical_clock() {
                    self.session.score_clock_ticks(spot.id, &mut tick)?;
                }
                self.vertical_echo_time(spot, target_tick(tick[0] + delta)?)
            };
            let change = (self.pointer.x - drag.origin.x) as f32 * 100.0
                / (column.rect.width() - 10.0) as f32;
            match drag.gesture {
                CurveGesture::Start => {
                    curve.start = moved(curve.start)?.clamp(0, curve.end.max(0));
                    curve.from = (curve.from + change).clamp(0.0, 100.0);
                }
                CurveGesture::End => {
                    curve.end = moved(curve.end)?.clamp(curve.start.min(limit), limit);
                    curve.to = (curve.to + change).clamp(0.0, 100.0);
                }
                CurveGesture::Move => {
                    let duration = curve.end - curve.start;
                    curve.start = moved(curve.start)?.clamp(0, (limit - duration).max(0));
                    curve.end = curve.start + duration;
                    let shift = change.clamp(
                        0.0_f32.min(-curve.from.min(curve.to)),
                        0.0_f32.max(100.0 - curve.from.max(curve.to)),
                    );
                    curve.from += shift;
                    curve.to += shift;
                }
                CurveGesture::Draw => unreachable!(),
            }
        }
        if let Some(drag) = &mut self.vertical_echo_drag {
            drag.preview = (curve != drag.initial
                && (!matches!(drag.gesture, CurveGesture::Draw) || curve.start != curve.end))
                .then_some(curve);
        }
        Ok(())
    }

    pub(super) fn finish_vertical_echo(&mut self) -> Result<(), String> {
        let result = self.preview_vertical_echo();
        let drag = self.vertical_echo_drag.take();
        result?;
        if let Some(drag) = drag
            && let Some(curve) = drag.preview
        {
            self.last_parameter_click = None;
            self.session
                .write_parameter_curve(drag.spot.id, drag.spot.lane.address, curve)?;
            self.reload()?;
            let mut start = [curve.start];
            if drag.spot.lane.uses_vertical_clock() {
                self.session.score_clock_ticks(drag.spot.id, &mut start)?;
            }
            self.cursor = start[0];
            let selected = self
                .workspace
                .window(drag.spot.id)
                .and_then(|window| {
                    window
                        .parameters
                        .iter()
                        .find(|(lane, _)| lane.address == drag.spot.lane.address)
                })
                .and_then(|(_, curves)| {
                    curves.iter().find(|entry| {
                        ParamCurve {
                            index: curve.index,
                            ..**entry
                        } == curve
                    })
                })
                .map(|entry| entry.index);
            self.select_echo(drag.spot, selected.into_iter().collect());
        }
        Ok(())
    }

    fn select_vertical_curve(
        &mut self,
        id: DocumentId,
        layout: &VerticalLayout,
        column: Column,
        allow_drag: bool,
    ) -> Result<(), String> {
        let TrackColumn::Controller(part, controller) = column.kind else {
            return Ok(());
        };
        if self.active_window().and_then(|window| window.part()) != Some(part) {
            self.select_part(id, part)?;
        }
        let pointer = self.pointer;
        let length = self.session.length();
        let tick = layout.tick(pointer.y).clamp(0, length);
        let value = column.controller_value(controller, pointer.x);
        self.cursor = tick;
        self.replace_note_selection([]);
        self.curve_field = None;
        self.curve_options = None;
        let additive = allow_drag && (self.modifiers.shift_key() || self.modifiers.super_key());
        let can_drag = allow_drag && !additive;
        let hit = if can_drag && self.armed_curve == Some(controller) {
            self.armed_curve = None;
            let snap = self
                .active_window()
                .map_or(SnapMode::Grid, |window| window.snap);
            let start = self
                .session
                .snap_sequence(part.track, tick, snap)?
                .clamp(0, length);
            self.selected_curve = None;
            (start < length).then_some((
                Curve {
                    track: part.track,
                    channel: part.channel,
                    controller,
                    tick: start,
                    start: value as i16,
                    end: value as i16,
                    shape: 4,
                    flags: 1,
                    supported: true,
                    ..Curve::default()
                },
                CurveGesture::Draw,
            ))
        } else {
            let hit = self.active_window().and_then(|window| {
                window
                    .curves
                    .iter()
                    .rev()
                    .copied()
                    .filter(|curve| curve.supported && curve.controller == controller)
                    .find_map(|curve| {
                        layout
                            .curve_hit(column, curve, pointer)
                            .map(|gesture| (curve, gesture))
                    })
            });
            self.selected_curve = hit
                .map(|(curve, _)| curve.index)
                .filter(|index| !additive || self.selected_curve != Some(*index));
            hit
        };
        if can_drag && let Some((initial, gesture)) = hit {
            self.vertical_curve_drag = Some(VerticalCurveDrag {
                document: id,
                gesture,
                initial,
                preview: None,
                origin: pointer,
                tick_at_press: tick,
                value_at_press: value,
            });
        }
        Ok(())
    }

    pub(super) fn preview_vertical_curve(&mut self) {
        let Some(layout) = self.vertical_layout() else {
            return;
        };
        let snap = self
            .active_window()
            .map_or(SnapMode::Grid, |window| window.snap);
        let Some(drag) = &mut self.vertical_curve_drag else {
            return;
        };
        if self.pointer.distance(drag.origin) < 3.0 {
            drag.preview = None;
            return;
        }
        let initial = drag.initial;
        let Some(column) = layout.columns.iter().copied().find(|column| {
            matches!(column.kind, TrackColumn::Controller(part, controller)
                if (part.track, part.channel, controller) == (initial.track, initial.channel, initial.controller))
        }) else { return; };
        let tick = layout.tick(self.pointer.y);
        let value = column.controller_value(initial.controller, self.pointer.x);
        let mut curve = initial;
        if matches!(drag.gesture, CurveGesture::Draw) {
            let length = self.session.length();
            if curve.tick >= length {
                drag.preview = None;
                return;
            }
            let origin = if snap == SnapMode::None {
                curve.tick
            } else {
                drag.tick_at_press
            };
            curve.length = (tick - origin).clamp(1, (length - curve.tick).min(i64::from(i32::MAX)));
            curve.end = value as i16;
            let reset_tick = if curve.controller.kind == 3 {
                curve.tick
            } else {
                curve.tick + curve.length
            };
            curve.reset_length = (length - reset_tick).clamp(0, i64::from(i32::MAX));
        } else {
            let delta = tick - drag.tick_at_press;
            let time = |tick| {
                let target = tick + delta;
                if delta == 0 || self.modifiers.alt_key() || snap == SnapMode::None {
                    target
                } else {
                    self.session
                        .snap_sequence(curve.track, target, snap)
                        .unwrap_or(target)
                }
            };
            let shift = value - drag.value_at_press;
            let (low, high) = initial.controller.range();
            let end = initial.tick + initial.length;
            let min_length = i64::from(initial.shape != 1);
            let max_length = i64::from(i32::MAX);
            let max_start = max_length + i64::from(initial.offset.min(0));
            match drag.gesture {
                CurveGesture::Move => {
                    let shift = shift.clamp(
                        low - i32::from(curve.start.min(curve.end)),
                        high - i32::from(curve.start.max(curve.end)),
                    );
                    curve.start = (i32::from(curve.start) + shift) as i16;
                    curve.end = (i32::from(curve.end) + shift) as i16;
                    curve.tick = time(curve.tick).clamp(0, max_start);
                }
                CurveGesture::Start => {
                    let latest = (end - min_length).min(max_start);
                    let earliest = (end - max_length).max(0).min(latest);
                    curve.tick = time(curve.tick).clamp(earliest, latest);
                    curve.length = end - curve.tick;
                    curve.start = (i32::from(curve.start) + shift).clamp(low, high) as i16;
                }
                CurveGesture::End => {
                    curve.length = (time(end) - curve.tick).clamp(min_length, max_length);
                    curve.end = (i32::from(curve.end) + shift).clamp(low, high) as i16;
                }
                CurveGesture::Draw => unreachable!(),
            }
        }
        drag.preview = Some(curve);
    }

    pub(super) fn finish_vertical_curve(&mut self) -> Result<(), String> {
        let Some(drag) = self.vertical_curve_drag.take() else {
            return Ok(());
        };
        let Some(curve) = drag.preview else {
            return Ok(());
        };
        let Some(window) = self
            .active_window()
            .filter(|window| window.id == drag.document)
        else {
            return Ok(());
        };
        let initial = drag.initial;
        if matches!(drag.gesture, CurveGesture::Draw) {
            self.selected_curve = Some(self.session.write_sequence_curve(curve, true)?);
            self.reload()?;
            self.status = "Insert Controller".into();
        } else if curve != initial && window.curves.contains(&initial) {
            self.save_curve_change(curve)?;
            self.status = "Edit Controller".into();
        }
        Ok(())
    }

    pub(super) fn context_vertical(&mut self, id: DocumentId) -> Result<(), String> {
        let Some(layout) = self.vertical_layout() else {
            return Ok(());
        };
        let point = self.pointer;
        self.select_wave_event(id, None);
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
            Some(TrackColumn::Echo(lane)) => {
                let hit = self.vertical_echo_hit(id, &layout, lane)?;
                let spot = ParamSpot {
                    id,
                    lane,
                    index: hit.map_or(u64::MAX, |(curve, _)| curve.index),
                    time: self.cursor,
                };
                if let Some((curve, [start, _])) = hit {
                    let already_selected =
                        self.echo_indices(id, lane.address).contains(&curve.index);
                    self.cursor = start;
                    if !already_selected {
                        self.select_echo(spot, vec![curve.index]);
                    }
                } else {
                    self.select_echo(spot, Vec::new());
                }
                Menu::Parameter(spot)
            }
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
                if let Some(column) = column
                    && layout.roll.contains(point)
                {
                    self.select_vertical_curve(id, &layout, column, false)?;
                } else if self.active_window().and_then(|window| window.part()) != Some(part) {
                    self.select_part(id, part)?;
                }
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
                self.select_wave_part(id, Some(part), selected);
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
            } else if let TrackColumn::Echo(lane) = column.kind {
                let spot = ParamSpot {
                    id,
                    lane,
                    index: u64::MAX,
                    time: self.cursor,
                };
                let command = Command::Parameter(ParamCommand::TrackProperties(spot));
                let caption = column.kind.caption(&win);
                let caption_area = Rect::new(
                    header.x0 + 4.0, header.y0 + 2.0, header.x1 - 6.0, header.y1 - 2.0,
                );
                if !self.echo_indices(id, lane.address).is_empty() {
                    classic::sunken(marks, header, [192, 204, 225]);
                }
                self.label_fit_at_size(marks, &caption, caption_area, INK, 9.0, true);
                if self.chrome_focus == Some(command) {
                    classic::focus(marks, caption_area, INK);
                }
                self.controls.push(
                    Control::new(command, header, caption).row(!self.echo_indices(id, lane.address).is_empty()),
                );
                classic::sunken(marks, body, [238, 238, 238]);
                if !lane.clock_time {
                    self.vertical_grid(marks, &layout, id, Some(lane.address.track), body, false)?;
                }
                self.paint_vertical_echo(marks, &layout, &win, column, body, lane)?;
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
                classic::button(
                    marks,
                    grip,
                    classic::State {
                        enabled: true,
                        pressed: self.pressed == Some(command),
                        selected: false,
                        focused: false,
                    },
                );
                if self.chrome_focus == Some(command) {
                    classic::focus(marks, grip.inset(-1.0), INK);
                }
                self.controls.push(Control::new(
                    command,
                    grip,
                    format!("Resize {}", column.kind.caption(&win)),
                ));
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

    fn paint_vertical_echo(
        &self,
        marks: &mut Vec<Mark>,
        layout: &VerticalLayout,
        window: &DocumentWindow,
        column: Column,
        body: Rect,
        lane: ParamLane,
    ) -> Result<(), String> {
        let Some((_, curves)) = window
            .parameters
            .iter()
            .find(|(entry, _)| entry.address == lane.address)
        else {
            return Ok(());
        };
        let selection = self.echo_indices(window.id, lane.address);
        let preview = self
            .vertical_echo_drag
            .as_ref()
            .filter(|drag| drag.spot.id == window.id && drag.spot.lane.address == lane.address)
            .and_then(|drag| drag.preview);
        marks.push(Mark::PushClip(body));
        let range = [layout.tick(body.y1), layout.tick(body.y0)];
        for curve in curves
            .iter()
            .copied()
            .map(|curve| {
                preview
                    .filter(|entry| entry.index == curve.index)
                    .unwrap_or(curve)
            })
            .chain(preview.filter(|entry| entry.index == u64::MAX))
        {
            let mut ticks = [curve.start, curve.end];
            if lane.uses_vertical_clock() {
                self.session.score_clock_ticks(window.id, &mut ticks)?;
            }
            if ticks[1] < range[0] || ticks[0] > range[1] {
                continue;
            }
            let bottom = layout.y(ticks[0]);
            let top = layout.y(ticks[1]).min(bottom - 2.0);
            let selected = curve.index == u64::MAX || selection.contains(&curve.index);
            let shade = if selected {
                [192, 204, 225]
            } else {
                [228, 232, 238]
            };
            marks.push(Mark::Rect(
                Rect::new(column.rect.x0 + 1.0, top, column.rect.x1 - 1.0, bottom),
                shade,
            ));
            if !super::parameters::PARAM_SHAPES
                .iter()
                .any(|(shape, _)| *shape == curve.shape)
            {
                continue;
            }
            let mut y: [f64; 33] =
                std::array::from_fn(|index| bottom + (top - bottom) * index as f64 / 32.0);
            if lane.uses_vertical_clock() && ticks[1] > ticks[0] {
                let mut times: [i64; 33] = std::array::from_fn(|index| {
                    curve.start
                        + ((curve.end - curve.start) as f64 * index as f64 / 32.0).round() as i64
                });
                self.session.score_clock_ticks(window.id, &mut times)?;
                y = times.map(|tick| layout.y(tick));
            }
            let points = y
                .into_iter()
                .enumerate()
                .map(|(index, y)| (column.echo_x(curve.value(index as f64 / 32.0)), y));
            let mut line = BezPath::new();
            line.move_to((column.echo_x(curve.value(0.0)), bottom));
            for point in points.clone().skip(1) {
                line.line_to(point);
            }
            for (x, y) in points.rev() {
                line.line_to((x + 1.4, y));
            }
            line.close_path();
            let ink = if selected { [0, 0, 128] } else { [34, 84, 157] };
            marks.push(Mark::Path(line, ink));
            if selected {
                for (value, y) in [(curve.value(0.0), bottom), (curve.value(1.0), top)] {
                    marks.push(Mark::Rect(
                        Rect::from_center_size((column.echo_x(value), y), (4.0, 4.0)),
                        ink,
                    ));
                }
            }
        }
        marks.push(Mark::PopClip);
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
                let visible = window.wave_part(address).map_or(0, |part| part.visible_variations);
                for event in window
                    .wave_events
                    .iter()
                    .filter(|event| event.address.part == address && event.layer == layer
                        && event.variations & visible != 0)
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
                let active =
                    self.workspace.active == Some(window.id) && window.part() == Some(part);
                let drag = self.vertical_curve_drag.as_ref().filter(|drag| {
                    active && drag.document == window.id && drag.initial.controller == controller
                });
                let curves = window
                    .vertical_controllers
                    .get(&(part.track, part.channel))
                    .map(|(_, curves)| curves.as_slice())
                    .unwrap_or_default();
                marks.push(Mark::PushClip(area));
                for &curve in curves.iter().filter(|curve| curve.controller == controller) {
                    let selected = active && self.selected_curve == Some(curve.index);
                    let visible = drag
                        .filter(|drag| {
                            drag.initial == curve && !matches!(drag.gesture, CurveGesture::Draw)
                        })
                        .and_then(|drag| drag.preview)
                        .unwrap_or(curve);
                    paint_vertical_curve(marks, layout, column, area, visible, selected);
                }
                if let Some(curve) = drag
                    .filter(|drag| matches!(drag.gesture, CurveGesture::Draw))
                    .and_then(|drag| drag.preview)
                {
                    paint_vertical_curve(marks, layout, column, area, curve, true);
                }
                marks.push(Mark::PopClip);
            }
            TrackColumn::Part(_) | TrackColumn::Pattern(_) | TrackColumn::Echo(_) => {}
        }
    }
}

fn paint_vertical_curve(
    marks: &mut Vec<Mark>,
    layout: &VerticalLayout,
    column: Column,
    area: Rect,
    curve: Curve,
    selected: bool,
) {
    let bottom = layout.y(curve.tick);
    let top = layout.y(curve.tick + curve.length);
    if bottom < area.y0 || top > area.y1 {
        return;
    }
    let color = if !curve.supported {
        classic::SHADOW
    } else if selected {
        SELECTION
    } else {
        NOTE
    };
    let x = |value| column.controller_x(curve.controller, value);
    let visible_bottom = bottom.min(area.y1);
    let visible_top = top.max(area.y0);
    let span = (bottom - top).max(1.0);
    let mut path = BezPath::new();
    let points = (0..=32).map(|step| {
        let y = visible_bottom + (visible_top - visible_bottom) * f64::from(step) / 32.0;
        let value = super::controllers::curve_value(curve, (bottom - y) / span);
        (x(value), y)
    });
    for (index, point) in points.clone().enumerate() {
        if index == 0 {
            path.move_to(point);
        } else {
            path.line_to(point);
        }
    }
    for (x, y) in points.rev() {
        path.line_to((x + 1.4, y));
    }
    path.close_path();
    if visible_bottom > visible_top {
        marks.push(Mark::Path(path, color));
    } else {
        marks.push(Mark::Rect(
            Rect::from_center_size((x(f64::from(curve.end)), bottom), (2.0, 2.0)),
            color,
        ));
    }
    if selected {
        for (value, y) in [(curve.start, bottom), (curve.end, top)] {
            marks.push(Mark::Rect(
                Rect::from_center_size((x(f64::from(value)), y), (5.0, 5.0)),
                color,
            ));
        }
    }
}
