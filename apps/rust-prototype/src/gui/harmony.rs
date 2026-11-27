use super::*;
use crate::bridge::{HarmonyEvent, HarmonyKind, HarmonyTrack, SubChord};

pub(super) const CHORD_PITCHES: [&str; 12] = [
    "C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B",
];
pub(super) const SIGNPOST_BITS: [(u32, &str); 13] = [
    (1, "A"),
    (2, "B"),
    (4, "C"),
    (8, "D"),
    (16, "E"),
    (32, "F"),
    (0x100, "1"),
    (0x200, "2"),
    (0x400, "3"),
    (0x800, "4"),
    (0x1000, "5"),
    (0x2000, "6"),
    (0x4000, "7"),
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct HarmonySpot {
    pub(super) id: DocumentId,
    pub(super) track: HarmonyTrack,
    pub(super) event: u64,
    pub(super) tick: i64,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum HarmonyCommand {
    Lane(DocumentId, HarmonyTrack),
    Edit(HarmonySpot),
    Delete(HarmonySpot),
    Assign(HarmonySpot, DocumentId),
    Compose(HarmonySpot),
    Seed(HarmonySpot),
    Name,
    Level(u8),
    Key(bool, u8),
    Root(bool, u8),
    SignpostMask(u32),
}

pub(super) struct HarmonyForm {
    pub(super) spot: HarmonySpot,
    pub(super) name: String,
    pub(super) levels: [SubChord; 4],
    pub(super) edited: u8,
    pub(super) level: u8,
    pub(super) mask: u32,
    pub(super) notice: Option<String>,
    pub(super) name_editing: bool,
}

pub(super) fn harmony_event_bounds(
    row: Rect,
    start: f64,
    zoom: f64,
    left: f64,
    event: &HarmonyEvent,
) -> Rect {
    let x = left + (event.time as f64 - start) * zoom / QUARTER as f64;
    if x < left || x >= row.x1 {
        return Rect::ZERO;
    }
    Rect::new(x, row.y0 + 1.0, (x + 84.0).min(row.x1), row.y1 - 1.0)
}

impl Views {
    pub(super) fn harmony_bounds(&self) -> Rect {
        Rect::from_center_size(self.sections.dialog.center(), (495.0, 280.0))
    }

    pub(super) fn harmony_name_bounds(&self) -> Rect {
        let bounds = self.harmony_bounds();
        Rect::from_origin_size((bounds.x0 + 106.0, bounds.y0 + 61.0), (224.0, 24.0))
    }

    fn harmony_spot(&self, id: DocumentId, frame: Rect) -> Option<HarmonySpot> {
        let win = self.workspace.window(id)?;
        let left = workspace::timeline(frame).x0;
        let (track, lane) = win
            .harmony_rows(frame)
            .into_iter()
            .find(|(_, row)| row.contains(self.pointer))?;
        let tick = self
            .tick_at_pointer(left)
            .clamp(0, win.length.saturating_sub(1));
        let event = win
            .harmony_events
            .iter()
            .filter(|(candidate, _)| track == *candidate)
            .flat_map(|(_, rows)| rows)
            .rev()
            .find(|event| {
                harmony_event_bounds(lane, self.start_tick, self.pixels_per_beat, left, event)
                    .contains(self.pointer)
            });
        Some(HarmonySpot {
            id,
            track,
            event: event.map_or(u64::MAX, |event| event.index),
            tick: event.map_or(tick, |event| event.time),
        })
    }

    pub(super) fn harmony_context(&mut self, id: DocumentId, frame: Rect) -> bool {
        let Some(spot) = self.harmony_spot(id, frame) else {
            return false;
        };
        self.menu = Some((Menu::HarmonyLane(spot), self.pointer));
        self.submenu = None;
        true
    }

    fn show_harmony_form(&mut self, spot: HarmonySpot) -> Result<(), String> {
        let event = self
            .workspace
            .window(spot.id)
            .and_then(|window| {
                window
                    .harmony_events
                    .iter()
                    .find(|(track, _)| *track == spot.track)
            })
            .and_then(|(_, events)| events.iter().find(|row| row.index == spot.event));
        let name = event
            .map(|item| item.name().into_owned())
            .unwrap_or_else(|| "M".into());
        let mask = event.map_or(0x100, |item| item.mask);
        let mut levels = [SubChord::default(); 4];
        if spot.track.kind == HarmonyKind::Chord {
            for (index, value) in levels.iter_mut().enumerate() {
                *value = self.session.harmony_chord(
                    spot.id,
                    spot.track.index,
                    spot.event,
                    index as u8,
                )?;
            }
        }
        self.dialog = Some(Dialog::Harmony(HarmonyForm {
            spot,
            name,
            levels,
            edited: 0,
            level: 0,
            mask,
            notice: None,
            name_editing: false,
        }));
        self.focus(TIMELINE);
        Ok(())
    }

    pub(super) fn commit_chord_name(&mut self) -> bool {
        let Some(Dialog::Harmony(form)) = &mut self.dialog else {
            return true;
        };
        if !form.name_editing {
            return true;
        }
        let name = self.editor.text().to_string().trim().to_owned();
        if name.is_empty() {
            form.notice = Some("Enter a Chord name".into());
            self.focus(NAME);
            return false;
        }
        form.name = name;
        form.name_editing = false;
        form.notice = None;
        self.focus(TIMELINE);
        true
    }

    pub(super) fn submit_harmony(&mut self) -> Result<(), String> {
        if !self.commit_chord_name() {
            return Ok(());
        }
        let Some(Dialog::Harmony(form)) = &mut self.dialog else {
            return Ok(());
        };
        let spot = form.spot;
        let result = if spot.track.kind == HarmonyKind::Chord {
            self.session.edit_chord(
                spot.id,
                (spot.track.index, spot.event, spot.tick),
                &form.name,
                &form.levels,
                form.edited,
            )
        } else {
            self.session
                .edit_signpost(spot.id, spot.track.index, spot.event, spot.tick, form.mask)
        };
        if let Err(error) = result {
            form.notice = Some(error);
            return Ok(());
        }
        self.dismiss_dialog()?;
        self.reload()
    }

    pub(super) fn harmony_command(&mut self, command: HarmonyCommand) -> Result<(), String> {
        match command {
            HarmonyCommand::Lane(id, _) => {
                if self.workspace.active != Some(id) {
                    self.activate(Some(id))?;
                }
                let frame = self
                    .workspace
                    .window_rects(self.sections.workspace)
                    .into_iter()
                    .find(|(owner, _)| *owner == id)
                    .map(|(_, frame)| frame);
                if let Some(spot) = frame.and_then(|frame| self.harmony_spot(id, frame)) {
                    self.cursor = spot.tick;
                    let now = Instant::now();
                    let double = self.last_harmony_click.is_some_and(|(prior, at)| {
                        prior == spot && now.duration_since(at) < Duration::from_millis(450)
                    });
                    self.last_harmony_click = (!double).then_some((spot, now));
                    if double {
                        self.harmony_command(HarmonyCommand::Edit(spot))?;
                    }
                }
            }
            HarmonyCommand::Edit(spot) => {
                if self.workspace.active != Some(spot.id) {
                    self.activate(Some(spot.id))?;
                }
                if matches!(spot.track.kind, HarmonyKind::Map | HarmonyKind::Style) {
                    self.menu = Some((Menu::HarmonySources(spot), self.pointer));
                    self.submenu = None;
                } else {
                    self.show_harmony_form(spot)?;
                }
            }
            HarmonyCommand::Assign(spot, source) => {
                self.session
                    .assign_harmony_source(spot.id, spot.track, spot.event, spot.tick, source)?;
                self.reload()?;
            }
            HarmonyCommand::Delete(spot) => {
                self.session
                    .delete_harmony_event(spot.id, spot.track, spot.event)?;
                self.reload()?;
            }
            HarmonyCommand::Compose(spot) => {
                self.begin_input(InputKind::HarmonySeed(spot, false), "0")
            }
            HarmonyCommand::Seed(spot) => {
                self.begin_input(InputKind::HarmonySeed(spot, true), "321")
            }
            command => {
                if !self.commit_chord_name() {
                    return Ok(());
                }
                let Some(Dialog::Harmony(form)) = &mut self.dialog else {
                    return Ok(());
                };
                let index = usize::from(form.level);
                let level = &mut form.levels[index];
                match command {
                    HarmonyCommand::Name => {
                        self.editor.set_text(&form.name);
                        form.name_editing = true;
                        self.focus(NAME);
                        self.editor
                            .driver(&mut self.fonts, &mut self.layouts)
                            .select_all();
                    }
                    HarmonyCommand::Level(value) => form.level = value,
                    HarmonyCommand::Key(scale, note) => {
                        let mask = if scale {
                            &mut level.scale
                        } else {
                            &mut level.chord
                        };
                        *mask ^= 1 << note;
                        form.edited |= 1 << index;
                    }
                    HarmonyCommand::Root(scale, note) => {
                        if scale {
                            level.scale_root = note;
                        } else {
                            level.root = note;
                        }
                        form.edited |= 1 << index;
                    }
                    HarmonyCommand::SignpostMask(bit) => form.mask ^= bit,
                    _ => {}
                }
            }
        }
        Ok(())
    }
}
