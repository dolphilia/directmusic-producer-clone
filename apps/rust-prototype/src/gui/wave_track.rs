use super::*;
use crate::bridge::{WaveAudition, WaveEvent, WavePart, WaveSource};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum WaveTrackCommand {
    Lane(DocumentId, WavePartAddress, u32),
    Select(DocumentId, WaveAddress),
    PlaceAtCursor(DocumentId),
    PlaceTree(DocumentId, WavePartAddress, u32),
    AddLayer(DocumentId, WavePartAddress, u32),
    AddPart(DocumentId, u64),
    Delete(DocumentId, WaveAddress),
    Variation(u8),
    SetVisible(DocumentId, WavePartAddress, u32),
    ToggleVisible(DocumentId, WavePartAddress, u8),
}

#[derive(Clone, Copy)]
pub(super) enum WaveDrop {
    Tree {
        wave: DocumentId,
        origin: Point,
    },
    Move {
        id: DocumentId,
        address: WaveAddress,
        origin: Point,
        offset: i64,
        resize: bool,
    },
}

#[derive(Clone, Copy)]
struct WaveCell {
    id: DocumentId,
    part: WavePart,
    layer: u32,
    row: Rect,
    left: f64,
    cursor: i64,
}

pub(super) fn wave_event_rect(event: &WaveEvent, lane: Rect, start: f64, zoom: f64) -> Rect {
    let x = |tick: i64| lane.x0 + (tick as f64 - start) * zoom / QUARTER as f64;
    let begin = x(event.start_tick);
    Rect::new(
        begin,
        lane.y0 + 2.0,
        x(event.end_tick).max(begin + 4.0),
        lane.y1 - 2.0,
    )
    .intersect(lane)
}

impl Views {
    pub(super) fn tree_wave(&self) -> Option<DocumentId> {
        self.workspace.tree.filter(|id| {
            self.workspace
                .document(*id)
                .is_some_and(|doc| doc.kind == DocumentKind::Wave)
        })
    }

    fn wave_cell(&self, id: DocumentId, frame: Rect) -> Option<WaveCell> {
        let window = self.workspace.window(id)?;
        let left = workspace::timeline(frame).x0;
        let (part, layer, row) = window
            .wave_rows(frame)
            .into_iter()
            .find(|(_, _, row)| row.contains(self.pointer))?;
        let (start, zoom) = if self.workspace.active == Some(id) {
            (self.start_tick, self.pixels_per_beat)
        } else {
            (window.start_tick, window.pixels_per_beat)
        };
        let cursor = ((self.pointer.x - left).max(0.0) * QUARTER as f64 / zoom + start)
            .round()
            .clamp(0.0, window.length as f64) as i64;
        Some(WaveCell {
            id,
            part,
            layer,
            row,
            left,
            cursor,
        })
    }

    fn wave_cell_at_pointer(&self) -> Option<WaveCell> {
        if self.dialog.is_some()
            || self.menu.is_some()
            || (self.media_document().is_some() && self.wave_bounds().contains(self.pointer))
            || (self.workspace.properties_visible
                && !self.workspace.properties_floating
                && self.properties_bounds().contains(self.pointer))
        {
            return None;
        }
        let (id, frame) = self
            .workspace
            .window_rects(self.sections.workspace)
            .into_iter()
            .rev()
            .find(|(_, frame)| frame.contains(self.pointer))?;
        self.wave_cell(id, frame)
    }

    pub(super) fn wave_context(&mut self, id: DocumentId, frame: Rect) -> bool {
        let Some(cell) = self.wave_cell(id, frame) else {
            return false;
        };
        let window = self
            .workspace
            .window(id)
            .expect("Wave lane has a Segment window");
        let lane = Rect::new(cell.left, cell.row.y0, cell.row.x1, cell.row.y1);
        let hit = window
            .wave_events
            .iter()
            .rev()
            .find(|event| {
                event.address.part == cell.part.address
                    && event.layer == cell.layer
                    && event.variations & cell.part.visible_variations != 0
                    && wave_event_rect(event, lane, self.start_tick, self.pixels_per_beat)
                        .contains(self.pointer)
            })
            .map(|event| event.address);
        self.select_wave_part(id, Some(cell.part.address), hit);
        self.cursor = cell.cursor;
        self.menu = Some((
            Menu::WaveLane(id, cell.part.address, cell.layer),
            self.pointer,
        ));
        self.submenu = None;
        true
    }

    pub(super) fn press_wave_drop(&mut self, command: Command) {
        match command {
            Command::SelectTree(wave)
                if self
                    .workspace
                    .document(wave)
                    .is_some_and(|doc| doc.kind == DocumentKind::Wave) =>
            {
                self.wave_drop = Some(WaveDrop::Tree {
                    wave,
                    origin: self.pointer,
                });
            }
            Command::WaveTrack(WaveTrackCommand::Select(id, address)) => {
                let event = self.workspace.window(id).and_then(|window| {
                    window.wave_events.iter().find(|row| row.address == address)
                });
                let Some((event, cell)) = event.zip(self.wave_cell_at_pointer()) else {
                    return;
                };
                let resize = self
                    .controls
                    .iter()
                    .rev()
                    .find(|control| control.command == command)
                    .is_some_and(|control| {
                        control.bounds.x1 - self.pointer.x <= 4.0 && control.bounds.width() > 6.0
                    });
                let origin = if resize {
                    event.end_tick
                } else {
                    event.start_tick
                };
                self.wave_drop = Some(WaveDrop::Move {
                    id,
                    address,
                    origin: self.pointer,
                    offset: cell.cursor - origin,
                    resize,
                });
            }
            _ => {}
        }
    }

    pub(super) fn wave_drop_highlight(&self, id: DocumentId) -> Option<Rect> {
        let cell = self.wave_cell_at_pointer()?;
        let origin = match self.wave_drop? {
            WaveDrop::Tree { origin, .. } => origin,
            WaveDrop::Move {
                id: owner, origin, ..
            } if owner == id => origin,
            _ => return None,
        };
        if cell.id != id || (self.pointer - origin).hypot() < 4.0 || self.pointer.x < cell.left {
            return None;
        }
        Some(Rect::new(cell.left, cell.row.y0, cell.row.x1, cell.row.y1))
    }

    pub(super) fn release_wave_drop(&mut self) -> bool {
        let Some(drag) = self.wave_drop.take() else {
            return false;
        };
        let origin = match drag {
            WaveDrop::Tree { origin, .. } | WaveDrop::Move { origin, .. } => origin,
        };
        if (self.pointer - origin).hypot() < 4.0 {
            return false;
        }
        let Some(cell) = self
            .wave_cell_at_pointer()
            .filter(|cell| self.pointer.x >= cell.left)
        else {
            return true;
        };
        let result = match drag {
            WaveDrop::Tree { wave, .. } => self.place_wave_in(
                cell.id,
                wave,
                Some((cell.part.address, cell.layer, cell.part.visible_variations)),
                cell.cursor,
                None,
            ),
            WaveDrop::Move {
                id,
                address,
                offset,
                resize,
                ..
            } if cell.id == id => self.move_wave_event(cell, address, offset, resize),
            _ => return true,
        };
        if result.is_err() {
            self.report(result, "");
        }
        true
    }

    fn move_wave_event(
        &mut self,
        cell: WaveCell,
        address: WaveAddress,
        offset: i64,
        resize: bool,
    ) -> Result<(), String> {
        if self.workspace.active != Some(cell.id) {
            self.activate(Some(cell.id))?;
        }
        let Some(window) = self.workspace.window(cell.id) else {
            return Ok(());
        };
        let tick = cell.cursor.saturating_sub(offset).max(0);
        let snapped = self
            .session
            .snap_sequence(cell.part.address.track, tick, window.snap)?;
        let address = self.session.move_wave(
            cell.id,
            address,
            (cell.part.address, cell.layer),
            snapped,
            resize,
            window.snap == SnapMode::None,
        )?;
        self.reload()?;
        self.select_wave_event(cell.id, Some(address));
        self.status = if resize { "Resize Wave" } else { "Move Wave" }.into();
        Ok(())
    }

    pub(super) fn scroll_wave_rows(&mut self, delta: MouseScrollDelta) -> bool {
        let Some(cell) = self
            .wave_cell_at_pointer()
            .filter(|cell| self.pointer.x < cell.left)
        else {
            return false;
        };
        let delta = match delta {
            MouseScrollDelta::LineDelta(_, y) => f64::from(y),
            MouseScrollDelta::PixelDelta(p) => p.y,
        };
        if let Some(window) = self.workspace.window_mut(cell.id) {
            let total: usize = window
                .wave_parts
                .iter()
                .map(|part| part.layers as usize)
                .sum();
            let available = self
                .workspace
                .window_rects(self.sections.workspace)
                .into_iter()
                .find(|(id, _)| *id == cell.id)
                .map(|(_, frame)| frame);
            if let Some(frame) = available {
                let window = self
                    .workspace
                    .window_mut(cell.id)
                    .expect("Wave cell has a Segment window");
                let limit = total.saturating_sub(window.wave_rows(frame).len());
                window.first_wave_row = if delta > 0.0 {
                    window.first_wave_row.saturating_sub(1)
                } else {
                    window.first_wave_row.saturating_add(1).min(limit)
                };
            }
        }
        true
    }

    pub(super) fn select_wave_event(&mut self, id: DocumentId, address: Option<WaveAddress>) {
        self.select_wave_part(id, address.map(|address| address.part), address);
    }

    pub(super) fn select_wave_part(
        &mut self,
        id: DocumentId,
        part: Option<WavePartAddress>,
        event: Option<WaveAddress>,
    ) {
        if let Some(window) = self.workspace.window_mut(id) {
            window.selected_wave = event;
            window.selected_wave_part = part;
            if part.is_some() {
                window.selected_notes.clear();
            }
        }
    }

    pub(super) fn wave_audition(&self, id: DocumentId) -> Option<WaveAudition> {
        let window = self.workspace.window(id)?;
        let part = window.wave_part(window.selected_wave_part?)?;
        Some(WaveAudition {
            part: part.address,
            visible_variations: part.visible_variations,
        })
    }

    fn change_wave_visibility(
        &mut self,
        id: DocumentId,
        part: WavePartAddress,
        mask: u32,
    ) -> Result<(), String> {
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        let part = self
            .workspace
            .window(id)
            .and_then(|window| window.wave_part(part))
            .ok_or("Choose a Wave Part")?;
        let visible_variations = mask & part.variations;
        let audition = WaveAudition {
            part: part.address,
            visible_variations,
        };
        self.session.set_wave_part_visibility(id, audition)?;
        self.reload()?;
        if let Some(window) = self.workspace.window_mut(id)
            && window
                .selected_wave
                .is_some_and(|address| address.part == part.address)
            && !window.wave_events.iter().any(|event| {
                window.selected_wave == Some(event.address)
                    && event.variations & visible_variations != 0
            })
        {
            window.selected_wave = None;
        }
        Ok(())
    }

    pub(super) fn place_wave_in(
        &mut self,
        id: DocumentId,
        source: DocumentId,
        part: Option<(WavePartAddress, u32, u32)>,
        position: i64,
        range: Option<Range<u64>>,
    ) -> Result<(), String> {
        if part.is_some_and(|(_, _, variations)| variations == 0) {
            return Err("Show a Variation before inserting a Wave".into());
        }
        let info = self.session.wave_info(WaveSource {
            id: source,
            pool: None,
        })?;
        if self.workspace.active != Some(id) || self.wave_editor.is_some() {
            self.activate(Some(id))?;
        }
        let tick = if let Some((part, _, _)) = part {
            let snap = self
                .workspace
                .window(id)
                .map_or(SnapMode::Grid, |window| window.snap);
            self.session.snap_sequence(part.track, position, snap)?
        } else {
            position
        };
        let address =
            self.session
                .place_wave(id, source, part, tick, range.unwrap_or(0..info.frames))?;
        self.reload()?;
        self.select_wave_event(id, Some(address));
        self.cursor = tick;
        self.status = "Insert Wave".into();
        Ok(())
    }

    pub(super) fn wave_track_command(&mut self, command: WaveTrackCommand) -> Result<(), String> {
        match command {
            WaveTrackCommand::Variation(choice) => {
                self.session
                    .select_wave_variation(choice, self.workspace.sounding)?;
                self.wave_variation = choice;
            }
            WaveTrackCommand::SetVisible(id, part, mask) => {
                self.change_wave_visibility(id, part, mask)?;
            }
            WaveTrackCommand::ToggleVisible(id, part, bit) => {
                if let Some(view) = self
                    .workspace
                    .window(id)
                    .and_then(|window| window.wave_part(part))
                {
                    self.change_wave_visibility(id, part, view.visible_variations ^ (1 << bit))?;
                }
            }
            WaveTrackCommand::Lane(id, part, _) => {
                if let Some(cell) = self.wave_cell_at_pointer().filter(|cell| cell.id == id) {
                    if self.workspace.active != Some(id) {
                        self.activate(Some(id))?;
                    }
                    self.cursor = cell.cursor;
                }
                self.select_wave_part(id, Some(part), None);
            }
            WaveTrackCommand::Select(id, address) => {
                if self.workspace.active != Some(id) {
                    self.activate(Some(id))?;
                }
                self.select_wave_event(id, Some(address));
                let now = Instant::now();
                let double = self.last_wave_click.is_some_and(|(owner, prior, at)| {
                    owner == id
                        && prior == address
                        && now.duration_since(at) < Duration::from_millis(450)
                });
                self.last_wave_click = (!double).then_some((id, address, now));
                if double {
                    self.wave_property_command(WavePropertyCommand::Open(id, address))?;
                }
            }
            WaveTrackCommand::PlaceAtCursor(wave) => {
                let id = self.workspace.primary.ok_or("Select a Primary Segment")?;
                let tick = if self.workspace.active == Some(id) {
                    self.cursor
                } else {
                    self.workspace.window(id).map_or(0, |window| window.cursor)
                };
                self.place_wave_in(id, wave, None, tick, None)?;
            }
            WaveTrackCommand::PlaceTree(id, part, layer) => {
                let wave = self
                    .tree_wave()
                    .ok_or("Select a Wave from the Project Tree")?;
                let mask = self
                    .workspace
                    .window(id)
                    .and_then(|window| window.wave_part(part))
                    .ok_or("Choose a Wave Part")?
                    .visible_variations;
                self.place_wave_in(id, wave, Some((part, layer, mask)), self.cursor, None)?;
            }
            WaveTrackCommand::AddLayer(id, part, layer) => {
                self.session.add_wave_layer(id, part, layer)?;
                self.reload()?;
                self.status = "Insert Layer".into();
            }
            WaveTrackCommand::AddPart(id, track) => {
                let next = self
                    .workspace
                    .window(id)
                    .and_then(|window| {
                        window
                            .wave_parts
                            .iter()
                            .filter(|part| part.address.track == track)
                            .map(|part| part.pchannel)
                            .max()
                    })
                    .map_or(1, |last| last.saturating_add(2));
                self.begin_input(InputKind::WavePart(id, track), &next.to_string());
            }
            WaveTrackCommand::Delete(id, address) => {
                self.session.delete_wave(id, address)?;
                self.select_wave_event(id, None);
                self.reload()?;
                self.status = "Delete Wave".into();
            }
        }
        Ok(())
    }
}
