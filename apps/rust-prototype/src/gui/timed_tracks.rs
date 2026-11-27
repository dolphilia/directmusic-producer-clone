use super::*;
use crate::bridge::{GridLine, TimedEvent, TimedKind, TimedTrack};
use std::path::Path;

pub(super) const COMMAND_LABELS: [&str; 6] =
    ["None", "Fill", "Intro", "Break", "End", "End and Intro"];
pub(super) const REPEAT_LABELS: [&str; 6] = [
    "Random",
    "Repeat",
    "Sequential from First",
    "Sequential from Last",
    "No Repeats",
    "Shuffle",
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct TimedSpot {
    pub(super) id: DocumentId,
    pub(super) track: TimedTrack,
    pub(super) event: u64,
    pub(super) tick: i64,
    pub(super) lower: bool,
}

pub(super) struct TimedSelection {
    pub(super) anchor: TimedSpot,
    pub(super) beat: i64,
    pub(super) events: Vec<u64>,
    pub(super) range: Option<(i64, i64)>,
    whole_row: bool,
}

pub(super) struct TimedDrag {
    origin: Point,
    pub(super) source: TimedSpot,
    pub(super) beat: i64,
    movable: bool,
    pub(super) destination: Option<i64>,
}

pub(super) fn follows_beat(kind: TimedKind) -> bool {
    matches!(kind, TimedKind::Trigger | TimedKind::Script)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum TimedField {
    Time,
    Logical,
    Text,
    Level,
    Range,
    Channel,
    Target,
    End,
}

impl TimedField {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Time => "Start (ticks)",
            Self::Logical => "Belongs To (ticks)",
            Self::Text => "Lyric",
            Self::Level => "Groove Level",
            Self::Range => "Groove Range (±)",
            Self::Channel => "PChannel",
            Self::Target => "Remap To",
            Self::End => "End (ticks)",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum TimedChoice {
    Command,
    Repeat,
    Timing,
    Marker,
    Reference,
    Routine,
    TriggerKind,
    Role,
    Boundary,
    ValidStart,
    Invalidation,
    AudioPath,
    Delivery,
}

const BOUNDARY_MASK: u32 = 0x0181_7900;
const VALID_START_MASK: u32 = 0x080e_0000;
const ALIGN: u32 = 0x10000;

impl TimedChoice {
    pub(super) fn options(self) -> &'static [(u32, &'static str)] {
        match self {
            Self::TriggerKind => &[(0, "Segment"), (1, "Motif")],
            Self::Role => &[
                (0, "Primary"),
                (0x80, "Secondary"),
                (0x280, "Controlling Secondary"),
            ],
            Self::Boundary => &[
                (0, "At Position"),
                (0x800, "Next Grid"),
                (0x1000, "Next Beat"),
                (0x2000, "Next Bar"),
                (0x0100_0000, "Next Play Marker"),
                (0x0080_0000, "Segment End"),
                (0x4000, "Default"),
                (0x11000, "Align to Beat"),
                (0x12000, "Align to Barline"),
                (0x0081_0000, "Align to Segment"),
                (0x100, "Primary Queue"),
            ],
            Self::ValidStart => &[
                (0, "By Boundary"),
                (0x80000, "Time"),
                (0x40000, "Grid"),
                (0x20000, "Beat"),
                (0x0800_0000, "Barline"),
            ],
            Self::Invalidation => &[
                (0, "Cut Off"),
                (0x8000, "Don't Cut Off"),
                (0x1000_0000, "Don't Cut Off Secondary Segs"),
            ],
            Self::AudioPath => &[(0, "Inherit"), (0x0400_0000, "Use Target AudioPath")],
            Self::Delivery => &[
                (1, "Before Time Stamp"),
                (4, "At Time Stamp"),
                (2, "At Queue Time"),
            ],
            _ => &[],
        }
    }

    fn mask(self) -> u32 {
        match self {
            Self::Role => 0x280,
            Self::Boundary => BOUNDARY_MASK,
            Self::ValidStart => VALID_START_MASK,
            Self::Invalidation => 0x1000_8000,
            Self::AudioPath => 0x0400_0000,
            _ => u32::MAX,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum TimedCommand {
    Lane(DocumentId, TimedTrack, bool),
    Edit(TimedSpot),
    Delete(TimedSpot),
    Cycle(TimedSpot),
    SelectAllEvents(TimedSpot),
    CopyEvents(TimedSpot, bool),
    PasteEvents(TimedSpot, bool),
    Field(TimedField),
    Choose(TimedChoice, u32),
    Reference(DocumentId),
    BoundaryPage(bool),
    Mark(TimedSpot, u8, bool),
}

pub(super) struct TimedForm {
    pub(super) spot: TimedSpot,
    pub(super) value: TimedEvent,
    pub(super) end: Option<i64>,
    pub(super) field: Option<TimedField>,
    pub(super) notice: Option<String>,
    pub(super) boundary_page: bool,
}

impl TimedForm {
    pub(super) fn label(&self, choice: TimedChoice) -> &str {
        match choice {
            TimedChoice::Reference => {
                if self.value.reference_name.is_empty() {
                    "<None>"
                } else {
                    &self.value.reference_name
                }
            }
            TimedChoice::Routine => {
                if self.value.text.is_empty() {
                    "<None>"
                } else {
                    &self.value.text
                }
            }
            _ => {
                let selected = if choice == TimedChoice::TriggerKind {
                    self.value.fields[1] & 1
                } else {
                    self.value.fields[0] & choice.mask()
                };
                choice
                    .options()
                    .iter()
                    .find_map(|(value, label)| (*value == selected).then_some(*label))
                    .unwrap_or("Saved Value")
            }
        }
    }

    pub(super) fn reference_kind(&self) -> DocumentKind {
        if self.spot.track.kind == TimedKind::Script {
            DocumentKind::Script
        } else if self.value.fields[1] & 1 != 0 {
            DocumentKind::Style
        } else {
            DocumentKind::Segment
        }
    }

    pub(super) fn valid_start_enabled(&self) -> bool {
        self.value.fields[0] & ALIGN != 0
    }

    pub(super) fn can_submit(&self) -> bool {
        match self.spot.track.kind {
            TimedKind::Trigger => {
                self.value.reference != 0
                    && (self.reference_kind() != DocumentKind::Style || !self.value.text.is_empty())
            }
            TimedKind::Script => self.value.reference == 0 || !self.value.text.is_empty(),
            _ => true,
        }
    }

    pub(super) fn fields(&self) -> &'static [TimedField] {
        let kind = self.spot.track.kind;
        use TimedField::*;
        match kind {
            TimedKind::Command => &[Time, Level, Range],
            TimedKind::Lyric => &[Time, Logical, Text],
            TimedKind::Marker => &[Time],
            TimedKind::Mute if self.end.is_some() => &[Time, End, Channel, Target],
            TimedKind::Mute => &[Time, Channel, Target],
            TimedKind::Trigger if self.boundary_page => &[],
            TimedKind::Trigger | TimedKind::Script => &[Time, Logical],
        }
    }

    pub(super) fn field_text(&self, field: TimedField) -> String {
        let value = &self.value;
        match field {
            TimedField::Time => value.time.to_string(),
            TimedField::Logical => value.logical.to_string(),
            TimedField::Text => value.text.clone(),
            TimedField::Level => value.fields[1].to_string(),
            TimedField::Range => (value.fields[2] / 2).to_string(),
            TimedField::Channel => (u64::from(value.fields[0]) + 1).to_string(),
            TimedField::Target => {
                if value.fields[1] == u32::MAX {
                    "Mute".into()
                } else {
                    (u64::from(value.fields[1]) + 1).to_string()
                }
            }
            TimedField::End => self.end.unwrap_or(value.time).to_string(),
        }
    }

    fn update(&mut self, field: TimedField, input: &str, beat_offset: i64) -> Result<(), String> {
        let text = input.trim();
        let number = text.parse::<i64>().ok();
        match field {
            TimedField::Text if !text.is_empty() => self.value.text = input.to_owned(),
            TimedField::Time if number.is_some_and(|n| n >= 0) => {
                self.value.time = number.unwrap_or(0);
                self.value.logical = self.value.logical.saturating_add(beat_offset);
            }
            TimedField::Logical if number.is_some() => self.value.logical = number.unwrap_or(0),
            TimedField::Level if number.is_some_and(|n| (0..=100).contains(&n)) => {
                self.value.fields[1] = number.unwrap_or(0) as u32
            }
            TimedField::Range if number.is_some_and(|n| (0..=50).contains(&n)) => {
                let half = number.unwrap_or(0) as u32;
                if self.value.fields[2] / 2 != half {
                    self.value.fields[2] = 2 * half;
                }
            }
            TimedField::Channel
                if number.is_some_and(|n| (1..=i64::from(MAX_PCHANNEL) + 1).contains(&n)) =>
            {
                self.value.fields[0] = number.unwrap_or(1) as u32 - 1
            }
            TimedField::Target if text.eq_ignore_ascii_case("mute") => {
                self.value.fields[1] = u32::MAX
            }
            TimedField::Target
                if number.is_some_and(|n| (1..=i64::from(MAX_PCHANNEL) + 1).contains(&n)) =>
            {
                self.value.fields[1] = number.unwrap_or(1) as u32 - 1
            }
            TimedField::End if number.is_some_and(|n| n > self.value.time) => self.end = number,
            _ => return Err(format!("Enter a valid {}", field.label())),
        }
        Ok(())
    }
}

pub(super) fn timed_row_events(
    events: &[TimedEvent],
    kind: TimedKind,
    lower: bool,
) -> Vec<&TimedEvent> {
    let mut ordered: Vec<_> = events
        .iter()
        .filter(|event| kind != TimedKind::Marker || (event.fields[0] != 0) == lower)
        .collect();
    ordered.sort_by_key(|event| (event.anchor, event.index));
    ordered
}

pub(super) fn timed_caption_cells<'a, 'b>(
    events: &'a [&'b TimedEvent],
) -> impl Iterator<Item = (&'a [&'b TimedEvent], Option<i64>)> + 'a {
    let mut cells = events
        .chunk_by(|first, second| first.anchor == second.anchor)
        .peekable();
    std::iter::from_fn(move || {
        let events = cells.next()?;
        Some((events, cells.peek().map(|next| next[0].anchor)))
    })
}

pub(super) fn timed_event_bounds(
    row: Rect,
    start: f64,
    zoom: f64,
    left: f64,
    event: &TimedEvent,
    next_anchor: Option<i64>,
) -> Rect {
    let position = |tick: i64| left + (tick as f64 - start) * zoom / QUARTER as f64;
    let x = position(event.anchor);
    if x < left || x >= row.x1 {
        return Rect::ZERO;
    }
    let right = (x + 132.0)
        .min(next_anchor.map_or(row.x1, position))
        .min(row.x1);
    Rect::new(x, row.y0 + 1.0, right, row.y1 - 1.0)
}

#[cfg(test)]
mod caption_tests {
    use super::*;

    #[test]
    fn adjacent_caption_cells_do_not_share_horizontal_hits() {
        let event = |index, anchor| TimedEvent {
            index,
            anchor,
            time: anchor,
            logical: anchor,
            fields: [0; 4],
            text: String::new(),
            reference: 0,
            reference_name: String::new(),
        };
        let events = [event(0, QUARTER), event(1, 0), event(2, 0)];
        let ordered = timed_row_events(&events, TimedKind::Lyric, false);
        let mut cells = timed_caption_cells(&ordered);
        let (first, next_anchor) = cells.next().unwrap();
        let (second, last_anchor) = cells.next().unwrap();
        assert_eq!(first.iter().map(|item| item.index).collect::<Vec<_>>(), [1, 2]);
        assert!(cells.next().is_none());

        let row = Rect::new(10.0, 0.0, 210.0, 20.0);
        let first = timed_event_bounds(row, 0.0, 32.0, row.x0, first[0], next_anchor);
        let second = timed_event_bounds(row, 0.0, 32.0, row.x0, second[0], last_anchor);
        assert_eq!(first.x1, second.x0);
        assert!(first.contains((41.0, 10.0)));
        assert!(!first.contains((42.0, 10.0)));
        assert!(second.contains((42.0, 10.0)));
    }
}

impl Views {
    pub(super) fn timed_dialog_bounds(&self) -> Rect {
        let mut center = self.sections.dialog.center();
        let mut height = 266.0;
        if let Some(Dialog::Timed(form)) = &self.dialog {
            if form.spot.track.kind == TimedKind::Trigger {
                height = 330.0;
                center.y += 12.0;
            }
        }
        Rect::from_center_size(center, (483.0, height))
    }

    pub(super) fn timed_field_bounds(&self, index: usize) -> Rect {
        let bounds = self.timed_dialog_bounds();
        Rect::from_origin_size(
            (
                bounds.x0 + 155.0,
                bounds.y0
                    + 45.0
                    + index as f64 * 31.0
                    + if matches!(&self.dialog, Some(Dialog::Timed(form)) if form.spot.track.kind == TimedKind::Trigger)
                    {
                        21.0
                    } else {
                        0.0
                    },
            ),
            (312.0, 24.0),
        )
    }

    fn timed_spot(&self, id: DocumentId, frame: Rect) -> Option<TimedSpot> {
        let win = self.workspace.window(id)?;
        let left = workspace::timeline(frame).x0;
        let (track, lower, row) = win
            .timed_rows(frame)
            .into_iter()
            .find(|(_, _, row)| row.contains(self.pointer))?;
        let tick = self
            .tick_at_pointer(left)
            .clamp(0, win.length.saturating_sub(1));
        let events = self.events_on_timed_row(id, track);
        let event = if follows_beat(track.kind) && self.workspace.active == Some(id) {
            self.session
                .snap_sequence(track.index, tick, SnapMode::Beat)
                .ok()
                .and_then(|beat| self.timed_front(id, track, beat, events))
        } else {
            let ordered = timed_row_events(events, track.kind, lower);
            timed_caption_cells(&ordered).find_map(|(events_at_anchor, next_anchor)| {
                let &event = events_at_anchor.last()?;
                timed_event_bounds(
                    row,
                    self.start_tick,
                    self.pixels_per_beat,
                    left,
                    event,
                    next_anchor,
                )
                .contains(self.pointer)
                .then_some(event)
            })
        };
        Some(TimedSpot {
            id,
            track,
            event: event.map_or(u64::MAX, |event| event.index),
            tick: event.map_or(tick, |event| event.time),
            lower,
        })
    }

    fn events_on_timed_row(&self, id: DocumentId, track: TimedTrack) -> &[TimedEvent] {
        self.workspace
            .window(id)
            .and_then(|win| win.timed.iter().find(|(candidate, _)| *candidate == track))
            .map_or(&[], |(_, rows)| rows.as_slice())
    }

    pub(super) fn can_use_timed_clipboard(&self) -> bool {
        self.timed_selection.as_ref().is_some_and(|selection| {
            follows_beat(selection.anchor.track.kind)
                && self.workspace.active == Some(selection.anchor.id)
        })
    }

    fn timed_selection_at(&self, spot: TimedSpot) -> Option<&TimedSelection> {
        self.timed_selection.as_ref().filter(|selection| {
            selection.anchor.id == spot.id
                && selection.anchor.track == spot.track
                && (selection.anchor == spot || selection.events.contains(&spot.event))
        })
    }

    pub(super) fn selected_timed_events(&self, spot: TimedSpot) -> &[u64] {
        self.timed_selection_at(spot)
            .map_or(&[], |selection| selection.events.as_slice())
    }

    pub(super) fn timed_row_has_events(&self, spot: TimedSpot) -> bool {
        !self.events_on_timed_row(spot.id, spot.track).is_empty()
    }

    fn timed_paste_position(&self, spot: TimedSpot) -> i64 {
        if let Some(selection) = self.timed_selection_at(spot)
            && selection.events.len() > 1
        {
            return selection.beat;
        }
        self.events_on_timed_row(spot.id, spot.track)
            .iter()
            .find(|event| event.index == spot.event)
            .map_or(spot.tick, |event| match spot.track.kind {
                TimedKind::Script => event.anchor,
                _ => event.logical,
            })
    }

    pub(super) fn timed_paste_enabled(&self, spot: TimedSpot) -> bool {
        !(spot.track.kind == TimedKind::Script
            && self.timed_selection_at(spot).is_some_and(|selection| {
                selection.whole_row || selection.events.len() > 1 || selection.range.is_some()
            }))
            && self
                .session
                .timed_paste_count(spot.id, spot.track, self.timed_paste_position(spot))
                != 0
    }

    fn choose_script_paste_references(
        &mut self,
        spot: TimedSpot,
        position: i64,
    ) -> Result<Option<DocumentId>, String> {
        let mut missing = self.session.prepare_script_paste(spot.id, spot.track, position)?;
        let mut imported = None;
        while let Some(name) = missing {
            let mut dialog = rfd::FileDialog::new()
                .set_parent(&*self.window)
                .set_title(format!("Open '{name}' Script"))
                .add_filter("Producer Script", &["spt", "spp"]);
            if let Some(directory) = self.workspace.project_path.as_deref().and_then(Path::parent) {
                dialog = dialog.set_directory(directory);
            }
            let path = dialog.pick_file();
            let result = self.session.resolve_script_paste(path.as_deref());
            if path.is_some() {
                self.refresh_documents()?;
            }
            let (script, next) = result?;
            imported = script.or(imported);
            missing = next;
        }
        Ok(imported)
    }

    fn select_timed_events(
        &mut self,
        spot: TimedSpot,
        events: Vec<u64>,
        position: i64,
        whole_row: bool,
    ) -> Result<(), String> {
        let beat = self
            .session
            .snap_sequence(spot.track.index, position, SnapMode::Beat)?;
        let event = if events.len() == 1 {
            events[0]
        } else {
            u64::MAX
        };
        let anchor = TimedSpot {
            event,
            tick: position,
            ..spot
        };
        self.timed_selection = Some(TimedSelection {
            anchor,
            beat,
            events,
            range: None,
            whole_row,
        });
        self.focus_chrome(Command::Timed(TimedCommand::Edit(anchor)));
        Ok(())
    }

    pub(super) fn timed_front<'a>(
        &self,
        id: DocumentId,
        track: TimedTrack,
        beat: i64,
        events: &'a [TimedEvent],
    ) -> Option<&'a TimedEvent> {
        let choices = events.iter().filter(|event| event.anchor == beat);
        if let Some(&front) = self.timed_fronts.get(&(id, track.index, beat))
            && let Some(event) = choices.clone().find(|event| event.index == front)
        {
            return Some(event);
        }
        choices.min_by_key(|event| (event.time, event.index))
    }

    pub(super) fn timed_overlaps(&self, spot: TimedSpot) -> bool {
        let rows = self.events_on_timed_row(spot.id, spot.track);
        rows.iter()
            .find(|row| row.index == spot.event)
            .is_some_and(|event| {
                rows.iter()
                    .any(|row| row.anchor == event.anchor && row.index != event.index)
            })
    }

    fn timed_frame(&self, id: DocumentId) -> Option<Rect> {
        self.workspace
            .window_rects(self.sections.workspace)
            .into_iter()
            .find_map(|(owner, frame)| (owner == id).then_some(frame))
    }

    pub(super) fn press_timed_track(
        &mut self,
        id: DocumentId,
        track: TimedTrack,
    ) -> Result<bool, String> {
        if !follows_beat(track.kind) || self.menu.is_some() || self.dialog.is_some() {
            return Ok(false);
        }
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        let Some(frame) = self.timed_frame(id) else {
            return Ok(false);
        };
        let Some(spot) = self.timed_spot(id, frame) else {
            return Ok(false);
        };
        let beat = self
            .session
            .snap_sequence(track.index, spot.tick, SnapMode::Beat)?;
        let same_row = self
            .timed_selection
            .as_ref()
            .filter(|selection| selection.anchor.id == id && selection.anchor.track == track);
        let selected = same_row.is_some_and(|selection| selection.events.contains(&spot.event));
        let shift = self.modifiers.shift_key();
        let toggle = self.modifiers.super_key() && track.kind == TimedKind::Script;
        let whole_row =
            selected && !shift && !toggle && same_row.is_some_and(|selection| selection.whole_row);
        let mut anchor = spot;
        let mut range = None;
        let events = if shift {
            let start = same_row.map_or(beat, |selection| {
                anchor = selection.anchor;
                selection.beat
            });
            let (begin, end) = (start.min(beat), start.max(beat));
            range = Some((begin, end));
            self.events_on_timed_row(id, track)
                .iter()
                .filter(|event| (begin..=end).contains(&event.anchor))
                .map(|event| event.index)
                .collect()
        } else if toggle {
            let mut events = same_row.map_or_else(Vec::new, |selection| selection.events.clone());
            if spot.event == u64::MAX
                && let Some(previous) = same_row
            {
                anchor = previous.anchor;
            }
            if selected {
                events.retain(|&event| event != spot.event);
            } else if spot.event != u64::MAX {
                events.push(spot.event);
            }
            events
        } else if selected {
            range = same_row.and_then(|selection| selection.range);
            same_row.map_or_else(Vec::new, |selection| selection.events.clone())
        } else {
            (spot.event != u64::MAX)
                .then_some(spot.event)
                .into_iter()
                .collect()
        };
        let anchor_beat = self
            .session
            .snap_sequence(track.index, anchor.tick, SnapMode::Beat)?;
        self.timed_selection = Some(TimedSelection {
            anchor,
            beat: anchor_beat,
            events,
            range,
            whole_row,
        });
        self.timed_drag = Some(TimedDrag {
            origin: self.pointer,
            source: spot,
            beat,
            movable: selected && !shift && !toggle,
            destination: None,
        });
        self.cursor = spot.tick;
        self.pressed = None;
        Ok(true)
    }

    pub(super) fn preview_timed_drag(&mut self) {
        let Some(drag) = &self.timed_drag else {
            return;
        };
        let source = drag.source;
        let destination = if drag.movable && drag.origin.distance(self.pointer) > 4.0 {
            self.timed_frame(source.id).and_then(|frame| {
                let left = workspace::timeline(frame).x0;
                let window = self.workspace.window(source.id)?;
                if self.pointer.x < left
                    || !window
                        .timed_rows(frame)
                        .iter()
                        .any(|(track, _, row)| *track == source.track && row.contains(self.pointer))
                {
                    return None;
                }
                let tick = self.tick_at_pointer(left);
                if !(0..window.length).contains(&tick) {
                    return None;
                }
                self.session
                    .snap_sequence(source.track.index, tick, SnapMode::Beat)
                    .ok()
                    .filter(|beat| *beat != drag.beat)
            })
        } else {
            None
        };
        if let Some(drag) = &mut self.timed_drag {
            drag.destination = destination;
        }
    }

    pub(super) fn release_timed_drag(&mut self) -> Result<bool, String> {
        self.preview_timed_drag();
        let Some(drag) = self.timed_drag.take() else {
            return Ok(false);
        };
        let source = drag.source;
        if let Some(destination) = drag.destination {
            let indices = self.timed_selection.as_mut().unwrap();
            let delta = destination - drag.beat;
            let focus = indices
                .events
                .iter()
                .position(|&event| event == source.event)
                .unwrap_or(0);
            if self.session.place_timed_events(
                source.id,
                source.track,
                &mut indices.events,
                delta,
                self.modifiers.alt_key(),
            )? {
                indices.beat = destination;
                indices.anchor = TimedSpot {
                    event: indices.events[focus],
                    tick: source.tick + delta,
                    ..source
                };
                if let Some((begin, end)) = &mut indices.range {
                    *begin += delta;
                    *end += delta;
                }
                self.timed_fronts
                    .retain(|&(id, track, _), _| id != source.id || track != source.track.index);
                self.timed_fronts.insert(
                    (source.id, source.track.index, destination),
                    indices.anchor.event,
                );
                self.cursor = indices.anchor.tick;
                self.last_timed_click = None;
                self.reload()?;
            }
        } else if drag.origin.distance(self.pointer) <= 4.0 {
            let now = Instant::now();
            let double = self.last_timed_click.is_some_and(|(last, at)| {
                last == source && now.duration_since(at) < Duration::from_millis(450)
            });
            self.last_timed_click = (!double).then_some((source, now));
            if double {
                self.open_timed_form(source)?;
            }
        } else if source.track.kind == TimedKind::Trigger
            && self.sections.timeline.contains(self.pointer)
        {
            self.timed_selection = None;
        }
        Ok(true)
    }

    pub(super) fn timed_context(&mut self, id: DocumentId, frame: Rect) -> bool {
        let Some(spot) = self.timed_spot(id, frame) else {
            return false;
        };
        self.menu = Some((Menu::TimedLane(spot), self.pointer));
        self.submenu = None;
        true
    }

    fn timed_range(
        &mut self,
        id: DocumentId,
        track: TimedTrack,
        tick: i64,
        snap: SnapMode,
    ) -> Result<Range<i64>, String> {
        let start = self.session.snap_sequence(track.index, tick, snap)?;
        let end = self.session.length();
        if start >= end {
            return Ok(start..end);
        }
        let mut lines = [GridLine::default(); 128];
        let count = self.session.grid_lines(
            id,
            Some(track.index),
            start + 1,
            (start + 8 * QUARTER).min(end),
            1,
            &mut lines,
        )?;
        let level = if snap == SnapMode::Bar { 2 } else { 1 };
        let limit = lines[..count]
            .iter()
            .find(|line| line.level >= level)
            .map_or(end, |line| line.tick);
        Ok(start..limit)
    }

    fn open_timed_form(&mut self, spot: TimedSpot) -> Result<(), String> {
        let mut end = None;
        let known = self
            .workspace
            .window(spot.id)
            .and_then(|win| win.timed.iter().find(|(track, _)| *track == spot.track))
            .and_then(|(_, events)| events.iter().find(|event| event.index == spot.event))
            .cloned();
        let value = if let Some(value) = known {
            value
        } else {
            let mut tick = spot.tick;
            let fields = match spot.track.kind {
                TimedKind::Command => {
                    tick = self
                        .session
                        .snap_sequence(spot.track.index, tick, SnapMode::Bar)?;
                    [0, 1, 0, 0]
                }
                TimedKind::Lyric => [16, 0, 0, 0],
                TimedKind::Marker => [u32::from(spot.lower), 0, 0, 0],
                TimedKind::Mute => {
                    let range = self.timed_range(spot.id, spot.track, tick, SnapMode::Beat)?;
                    tick = range.start;
                    end = Some(range.end);
                    [0, u32::MAX, 0, 0]
                }
                TimedKind::Trigger => [0x80, 0, 0, 0],
                TimedKind::Script => [2, 0, 0, 0],
            };
            let logical = if matches!(
                spot.track.kind,
                TimedKind::Lyric | TimedKind::Trigger | TimedKind::Script
            ) {
                self.session
                    .snap_sequence(spot.track.index, tick, SnapMode::Beat)?
            } else {
                tick
            };
            TimedEvent {
                index: spot.event,
                time: tick,
                logical,
                fields,
                text: String::new(),
                reference: 0,
                reference_name: String::new(),
                anchor: logical,
            }
        };
        self.focus(TIMELINE);
        self.dialog = Some(Dialog::Timed(TimedForm {
            spot,
            value,
            end,
            field: None,
            notice: None,
            boundary_page: false,
        }));
        if spot.track.kind == TimedKind::Lyric && spot.event == u64::MAX {
            self.timed_command(TimedCommand::Field(TimedField::Text))?;
        }
        Ok(())
    }

    pub(super) fn commit_timed_field(&mut self) -> Result<bool, String> {
        let Some(Dialog::Timed(form)) = &mut self.dialog else {
            return Ok(true);
        };
        let Some(field) = form.field else {
            return Ok(true);
        };
        let input = self.editor.text().to_string();
        let offset = if field == TimedField::Time
            && matches!(
                form.spot.track.kind,
                TimedKind::Lyric | TimedKind::Trigger | TimedKind::Script
            ) {
            if let Ok(tick) = input.trim().parse::<i64>() {
                if tick >= 0 && tick < self.session.length() {
                    self.session
                        .snap_sequence(form.spot.track.index, tick, SnapMode::Beat)?
                        - self.session.snap_sequence(
                            form.spot.track.index,
                            form.value.time,
                            SnapMode::Beat,
                        )?
                } else {
                    0
                }
            } else {
                0
            }
        } else {
            0
        };
        form.notice = form.update(field, &input, offset).err();
        if form.notice.is_some() {
            self.focus(NAME);
            return Ok(false);
        }
        form.field = None;
        self.focus(TIMELINE);
        Ok(true)
    }

    pub(super) fn submit_timed(&mut self) -> Result<(), String> {
        if !self.commit_timed_field()? {
            return Ok(());
        }
        let Some(Dialog::Timed(form)) = &mut self.dialog else {
            return Ok(());
        };
        if !form.can_submit() {
            return Ok(());
        }
        let result = if let Some(end) = form.end {
            self.session.set_mute_range(
                form.spot.id,
                form.spot.track.index,
                (form.value.fields[0], form.value.fields[1]),
                form.value.time..end,
            )
        } else {
            self.session
                .edit_timed_event(form.spot.id, form.spot.track, &form.value)
        };
        if let Err(error) = result {
            form.notice = Some(error);
            return Ok(());
        }
        self.dismiss_dialog()?;
        self.reload()
    }

    pub(super) fn timed_routines(&self, form: &TimedForm) -> Vec<String> {
        let id = form.value.reference;
        let mut names: Vec<String> = match form.reference_kind() {
            DocumentKind::Script => self
                .session
                .script_routines(id)
                .unwrap_or_default()
                .into_iter()
                .map(|routine| routine.name)
                .collect(),
            DocumentKind::Style => self
                .session
                .style_patterns(StyleSource::standalone(id))
                .unwrap_or_default()
                .into_iter()
                .filter(|pattern| pattern.motif)
                .map(|pattern| pattern.name().into_owned())
                .collect(),
            _ => Vec::new(),
        };
        if !form.value.text.is_empty() && !names.contains(&form.value.text) {
            names.push(form.value.text.clone());
        }
        names.sort_unstable();
        names.dedup();
        names
    }

    pub(super) fn timed_command(&mut self, command: TimedCommand) -> Result<(), String> {
        match command {
            TimedCommand::Lane(id, _, _) => {
                if self.workspace.active != Some(id) {
                    self.activate(Some(id))?;
                }
                let frame = self
                    .workspace
                    .window_rects(self.sections.workspace)
                    .into_iter()
                    .find(|(owner, _)| *owner == id)
                    .map(|(_, frame)| frame);
                if let Some(spot) = frame.and_then(|frame| self.timed_spot(id, frame)) {
                    self.cursor = spot.tick;
                    let now = Instant::now();
                    let double = self.last_timed_click.is_some_and(|(prior, at)| {
                        prior == spot && now.duration_since(at) < Duration::from_millis(450)
                    });
                    self.last_timed_click = (!double).then_some((spot, now));
                    if double {
                        self.open_timed_form(spot)?;
                    }
                }
            }
            TimedCommand::Edit(spot) => {
                if self.workspace.active != Some(spot.id) {
                    self.activate(Some(spot.id))?;
                }
                self.open_timed_form(spot)?;
            }
            TimedCommand::Delete(spot) => {
                self.session
                    .delete_timed_event(spot.id, spot.track, spot.event)?;
                self.timed_selection = None;
                self.timed_fronts
                    .retain(|&(id, track, _), _| id != spot.id || track != spot.track.index);
                self.reload()?;
            }
            TimedCommand::SelectAllEvents(spot) => {
                let events = self
                    .events_on_timed_row(spot.id, spot.track)
                    .iter()
                    .map(|event| event.index)
                    .collect();
                self.select_timed_events(spot, events, self.timed_paste_position(spot), true)?;
            }
            TimedCommand::CopyEvents(spot, cut) => {
                let mut events = self.selected_timed_events(spot).to_vec();
                if events.is_empty() && spot.event != u64::MAX {
                    events.push(spot.event);
                }
                if !events.is_empty() {
                    let position = self.timed_paste_position(spot);
                    let whole_row = self
                        .timed_selection_at(spot)
                        .is_some_and(|selection| selection.whole_row);
                    self.session
                        .copy_timed_events(spot.id, spot.track, &events, cut, whole_row)?;
                    if cut {
                        self.timed_fronts.retain(|&(id, track, _), _| {
                            id != spot.id || track != spot.track.index
                        });
                        self.reload()?;
                        self.select_timed_events(spot, Vec::new(), position, false)?;
                    }
                }
            }
            TimedCommand::PasteEvents(spot, overwrite) => {
                if !self.timed_paste_enabled(spot) {
                    return Ok(());
                }
                let position = self.timed_paste_position(spot);
                let imported = if spot.track.kind == TimedKind::Script {
                    self.choose_script_paste_references(spot, position)?
                } else {
                    None
                };
                let events = self
                    .session
                    .paste_timed_events(spot.id, spot.track, position, overwrite)?;
                if !events.is_empty() {
                    self.timed_fronts
                        .retain(|&(id, track, _), _| id != spot.id || track != spot.track.index);
                    self.reload()?;
                    self.select_timed_events(spot, events, position, false)?;
                }
                if let Some(script) = imported {
                    self.select_tree(script)?;
                }
            }
            TimedCommand::Cycle(spot) => {
                let range = self.timed_range(spot.id, spot.track, spot.tick, SnapMode::Beat)?;
                let candidates: Vec<_> = self
                    .session
                    .timed_events(spot.id, spot.track)?
                    .into_iter()
                    .filter(|row| range.contains(&row.time))
                    .collect();
                if !candidates.is_empty() {
                    let next = candidates
                        .iter()
                        .position(|row| row.index == spot.event)
                        .map_or(0, |index| (index + 1) % candidates.len());
                    let row = &candidates[next];
                    let next = TimedSpot {
                        event: row.index,
                        tick: row.time,
                        ..spot
                    };
                    self.timed_selection = Some(TimedSelection {
                        anchor: next,
                        beat: row.anchor,
                        events: vec![row.index],
                        range: None,
                        whole_row: false,
                    });
                    self.timed_fronts
                        .insert((spot.id, spot.track.index, row.anchor), row.index);
                    if follows_beat(spot.track.kind) {
                        self.cursor = next.tick;
                        self.focus_chrome(Command::Timed(TimedCommand::Edit(next)));
                    } else {
                        self.open_timed_form(next)?;
                    }
                }
            }
            TimedCommand::Mark(spot, pulse, mark) => {
                let range = self.timed_range(spot.id, spot.track, spot.tick, SnapMode::Bar)?;
                self.session.mark_range(
                    spot.id,
                    spot.track.index,
                    spot.lower,
                    range,
                    pulse,
                    mark,
                )?;
                self.reload()?;
            }
            TimedCommand::Field(field) => {
                if !self.commit_timed_field()? {
                    return Ok(());
                }
                if let Some(Dialog::Timed(form)) = &mut self.dialog {
                    self.editor.set_text(&form.field_text(field));
                    form.field = Some(field);
                    self.focus(NAME);
                    self.editor
                        .driver(&mut self.fonts, &mut self.layouts)
                        .select_all();
                }
            }
            TimedCommand::Choose(choice, value) => {
                if !self.commit_timed_field()? {
                    return Ok(());
                }
                let routine = match (&self.dialog, choice) {
                    (Some(Dialog::Timed(form)), TimedChoice::Routine) => {
                        self.timed_routines(form).get(value as usize).cloned()
                    }
                    _ => None,
                };
                if let Some(Dialog::Timed(form)) = &mut self.dialog {
                    match choice {
                        TimedChoice::Routine => {
                            if let Some(name) = routine {
                                form.value.text = name;
                            }
                        }
                        TimedChoice::TriggerKind if form.value.fields[1] & 1 != value => {
                            form.value.fields[1] = (form.value.fields[1] & !1) | value;
                            form.value.reference = 0;
                            form.value.reference_name.clear();
                            form.value.text.clear();
                        }
                        TimedChoice::TriggerKind => {}
                        _ => {
                            let index = if choice == TimedChoice::Repeat { 3 } else { 0 };
                            let flags = &mut form.value.fields[index];
                            *flags = (*flags & !choice.mask()) | value;
                            if choice == TimedChoice::Boundary && value & ALIGN == 0 {
                                *flags &= !VALID_START_MASK;
                            }
                            if choice == TimedChoice::Role
                                && value != 0
                                && *flags & BOUNDARY_MASK == 0x100
                            {
                                *flags &= !BOUNDARY_MASK;
                            }
                        }
                    }
                }
            }
            TimedCommand::Reference(id) => {
                if self.commit_timed_field()? {
                    if let Some(Dialog::Timed(form)) = &mut self.dialog {
                        let value = &mut form.value;
                        if value.reference != id {
                            value.reference = id;
                            value.reference_name = self
                                .workspace
                                .documents
                                .iter()
                                .find(|doc| doc.id == id)
                                .map(|doc| doc.name.clone())
                                .unwrap_or_default();
                            value.text.clear();
                        }
                    }
                }
            }
            TimedCommand::BoundaryPage(visible) => {
                if self.commit_timed_field()? {
                    if let Some(Dialog::Timed(form)) = &mut self.dialog {
                        form.boundary_page = visible;
                    }
                }
            }
        }
        Ok(())
    }
}
