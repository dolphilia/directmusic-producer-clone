use super::*;

pub(super) struct BandChild {
    pub(super) owner: DocumentId,
    pub(super) address: BandAddress,
    pub(super) name: String,
    pub(super) instruments: Vec<BandInstrument>,
    pub(super) selected: Option<u32>,
    pub(super) scroll: usize,
}

pub(super) struct BandChannels {
    pub(super) channels: Vec<u32>,
    pub(super) selected: Option<u32>,
    pub(super) input: String,
    pub(super) scroll: usize,
}

pub(super) struct DlsChoice {
    pub(super) collections: Vec<(DocumentId, String)>,
    pub(super) collection: Option<DocumentId>,
    pub(super) instruments: Vec<DlsInstrument>,
    pub(super) instrument: Option<u64>,
    pub(super) original_patch: u32,
    pub(super) popup: bool,
    pub(super) scroll: usize,
    pub(super) collection_scroll: usize,
}

pub(super) const GM_FAMILIES: [&str; 16] = [
    "Piano",
    "Chrom. Perc.",
    "Organ",
    "Guitar",
    "Bass",
    "Orchestral",
    "Ensemble",
    "Brass",
    "Reed",
    "Pipe",
    "Synth Lead",
    "Synth Pad",
    "Synth SFX",
    "Ethnic Misc.",
    "Percussive",
    "SFX",
];
pub(super) const DRUM_PATCHES: [u32; 9] = [0, 8, 16, 24, 25, 32, 40, 48, 56];

pub(super) struct BandMixDrag {
    channel: u32,
    origin: Point,
    pan: u8,
    volume: u8,
}

impl BandChild {
    pub(super) fn instrument(&self) -> Option<&BandInstrument> {
        self.instruments
            .iter()
            .find(|row| Some(row.pchannel) == self.selected)
    }
}

impl Views {
    pub(super) fn band_cursor(&self, id: DocumentId) -> i64 {
        if self.playing && self.workspace.sounding == Some(id) {
            self.playhead
        } else if self.workspace.active == Some(id) {
            self.cursor
        } else {
            self.workspace.window(id).map_or(0, |win| win.cursor)
        }
    }

    pub(super) fn band_child_bounds(&self) -> Rect {
        let area = self.sections.workspace.inset(-6.0);
        let width = area.width().min(770.0);
        let height = area.height().min(460.0);
        Rect::from_center_size(area.center(), (width, height))
    }

    pub(super) fn band_mixer_bounds(&self) -> Rect {
        let frame = self.band_child_bounds();
        let table = self.band_table_bounds();
        Rect::new(table.x1 + 5.0, frame.y0 + 61.0, frame.x1 - 10.0, table.y1)
    }

    pub(super) fn band_table_bounds(&self) -> Rect {
        let frame = self.band_child_bounds();
        let split = frame.x0 + (frame.width() * 0.57).min(432.0);
        Rect::new(frame.x0 + 10.0, frame.y0 + 38.0, split, frame.y1 - 102.0)
    }

    pub(super) fn visible_band_rows(&self) -> usize {
        ((self.band_table_bounds().height() - 24.0).max(0.0) / 18.0).floor() as usize
    }

    pub(super) fn open_band_child(
        &mut self,
        id: DocumentId,
        address: BandAddress,
        channel: Option<u32>,
    ) -> Result<(), String> {
        if address.scope == 0 && self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        let name = self.session.band_name(id, address)?;
        let instruments = self.session.band_instruments(id, address)?;
        self.band_child = Some(BandChild {
            owner: id,
            address,
            name,
            instruments,
            selected: channel,
            scroll: 0,
        });
        self.refresh_band_child()?;
        if address.scope == 0 {
            self.workspace.properties = Some(id);
        }
        self.focus(TIMELINE);
        Ok(())
    }

    pub(super) fn refresh_band_child(&mut self) -> Result<(), String> {
        let Some(child) = &mut self.band_child else {
            return Ok(());
        };
        let Ok(name) = self.session.band_name(child.owner, child.address) else {
            self.close_band_child();
            return Ok(());
        };
        child.name = name;
        child.instruments = self.session.band_instruments(child.owner, child.address)?;
        if child.instrument().is_none() {
            child.selected = child.instruments.first().map(|row| row.pchannel);
        }
        Ok(())
    }

    pub(super) fn close_band_child(&mut self) {
        self.band_child = None;
        self.band_drag = None;
        self.focus(TIMELINE);
    }

    pub(super) fn choose_band_event(
        &mut self,
        id: DocumentId,
        address: BandAddress,
    ) -> Result<(), String> {
        let now = Instant::now();
        if self
            .last_band_click
            .take()
            .is_some_and(|(owner, selected, last)| {
                owner == id
                    && selected == address
                    && now.duration_since(last) < Duration::from_millis(420)
            })
        {
            self.open_band_child(id, address, None)
        } else {
            self.locate_band(id, address)?;
            self.last_band_click = Some((id, address, now));
            Ok(())
        }
    }

    pub(super) fn locate_band(
        &mut self,
        id: DocumentId,
        address: BandAddress,
    ) -> Result<(), String> {
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        let event = self
            .workspace
            .window(id)
            .and_then(|win| win.bands.iter().find(|e| e.address == address))
            .ok_or("The Band event is unavailable")?;
        self.cursor = event
            .logical
            .clamp(0, self.session.length().saturating_sub(1).max(0));
        let span = self.sections.timeline.width() * QUARTER as f64 / self.pixels_per_beat;
        let tick = self.cursor as f64;
        if !(self.start_tick..self.start_tick + span).contains(&tick) {
            self.start_tick = tick;
            self.clamp_scroll();
        }
        self.remember_timeline();
        self.focus(TIMELINE);
        Ok(())
    }

    pub(super) fn select_band_row(&mut self, channel: u32) {
        if let Some(child) = &mut self.band_child {
            child.selected = Some(channel);
        }
    }

    pub(super) fn start_band_mix(&mut self, channel: u32) {
        self.select_band_row(channel);
        if let Some(instrument) = self.band_child.as_ref().and_then(BandChild::instrument) {
            self.band_drag = Some(BandMixDrag {
                channel,
                origin: self.pointer,
                pan: instrument.pan,
                volume: instrument.volume,
            });
        }
    }

    fn mix_values(&self, drag: &BandMixDrag) -> (u8, u8) {
        let travel = self
            .band_mixer_bounds()
            .inset(-vello_gpu::kurbo::Insets::uniform_xy(12.0, 10.0));
        let delta = self.pointer - drag.origin;
        let pan = f64::from(drag.pan) + delta.x * 127.0 / travel.width().max(1.0);
        let volume = f64::from(drag.volume) - delta.y * 127.0 / travel.height().max(1.0);
        (
            pan.round().clamp(0.0, 127.0) as u8,
            volume.round().clamp(0.0, 127.0) as u8,
        )
    }

    pub(super) fn band_mix_values(&self, row: &BandInstrument) -> (u8, u8) {
        self.band_drag
            .as_ref()
            .filter(|drag| drag.channel == row.pchannel)
            .map_or((row.pan, row.volume), |drag| self.mix_values(drag))
    }

    pub(super) fn finish_band_mix(&mut self) -> Result<(), String> {
        let Some(drag) = self.band_drag.take() else {
            return Ok(());
        };
        let Some(child) = &self.band_child else {
            return Ok(());
        };
        let (pan, volume) = self.mix_values(&drag);
        if (pan, volume) != (drag.pan, drag.volume) {
            self.session
                .set_band_mix(child.owner, child.address, drag.channel, pan, volume)?;
            self.reload()?;
            self.status = "Band Pan / Volume".into();
        }
        Ok(())
    }

    pub(super) fn edit_band_keys(&mut self, enabled: bool) -> Result<(), String> {
        if let Some(child) = &self.band_child
            && let Some(channel) = child.selected
        {
            let keys = [if enabled { u32::MAX } else { 0 }; 4];
            self.session
                .set_band_keys(child.owner, child.address, channel, &keys)?;
            self.reload()?;
            self.status = "Band Download Keys".into();
        }
        Ok(())
    }

    pub(super) fn edit_band_patch(&mut self, patch: u32) -> Result<(), String> {
        if let Some(child) = &self.band_child
            && let Some(channel) = child.selected
        {
            self.session
                .set_band_patch(child.owner, child.address, channel, patch)?;
            self.reload()?;
            self.status = "Choose Band Instrument".into();
        }
        Ok(())
    }

    pub(super) fn dls_choice_bounds(&self) -> Rect {
        Rect::from_center_size(self.band_child_bounds().center(), (390.0, 271.0))
    }

    pub(super) fn open_dls_choice(&mut self) -> Result<(), String> {
        let Some(instrument) = self.band_child.as_ref().and_then(BandChild::instrument) else {
            return Ok(());
        };
        let collections: Vec<_> = self
            .workspace
            .documents
            .iter()
            .filter(|doc| doc.kind == DocumentKind::Dls)
            .map(|doc| (doc.id, doc.name.clone()))
            .collect();
        let collection = collections.first().map(|(id, _)| *id);
        let instruments = collection
            .map(|id| self.session.dls_instruments(id))
            .transpose()?
            .unwrap_or_default();
        let selected = instruments.first().map(|row| row.index);
        self.dialog = Some(Dialog::ChooseDls(DlsChoice {
            collections,
            collection,
            instruments,
            instrument: selected,
            original_patch: instrument.patch,
            popup: false,
            scroll: 0,
            collection_scroll: 0,
        }));
        self.focus_chrome(if collection.is_some() {
            Command::DlsCollections
        } else {
            Command::Answer(Answer::Cancel)
        });
        Ok(())
    }

    pub(super) fn toggle_dls_collections(&mut self) {
        if let Some(Dialog::ChooseDls(form)) = &mut self.dialog
            && let Some(id) = form.collection
        {
            form.popup = !form.popup;
            let focus = if form.popup {
                Command::DlsCollection(id)
            } else {
                Command::DlsCollections
            };
            self.focus_chrome(focus);
        }
    }

    pub(super) fn select_dls_collection(&mut self, id: DocumentId) -> Result<(), String> {
        if let Some(Dialog::ChooseDls(form)) = &mut self.dialog {
            form.instruments = self.session.dls_instruments(id)?;
            form.instrument = form.instruments.first().map(|row| row.index);
            form.collection = Some(id);
            form.popup = false;
            form.scroll = 0;
            self.focus_chrome(Command::DlsCollections);
        }
        Ok(())
    }

    pub(super) fn choose_dls_instrument(&mut self, index: u64) {
        if let Some(Dialog::ChooseDls(form)) = &mut self.dialog {
            form.instrument = Some(index);
        }
    }

    pub(super) fn answer_dls_choice(&mut self, answer: Answer) -> Result<(), String> {
        let Some(Dialog::ChooseDls(form)) = self.dialog.take() else {
            return Ok(());
        };
        if answer == Answer::Ok
            && let Some(child) = &self.band_child
            && let (Some(channel), Some(collection), Some(instrument)) =
                (child.selected, form.collection, form.instrument)
        {
            self.session.assign_band_dls(
                child.owner,
                child.address,
                channel,
                collection,
                instrument,
            )?;
            self.reload()?;
            self.status = "Assign DLS Instrument".into();
        }
        self.focus(TIMELINE);
        Ok(())
    }

    pub(super) fn band_channels_bounds(&self) -> Rect {
        Rect::from_center_size(self.band_child_bounds().center(), (357.0, 221.0))
    }

    pub(super) fn band_channel_input_bounds(&self) -> Rect {
        let panel = self.band_channels_bounds();
        Rect::from_origin_size((panel.x0 + 229.0, panel.y0 + 61.0), (94.0, 22.0))
    }

    pub(super) fn open_band_channels(&mut self) {
        if let Some(child) = &self.band_child {
            let channels: Vec<_> = child.instruments.iter().map(|i| i.pchannel).collect();
            let input = channels
                .last()
                .map_or(1, |channel| channel.saturating_add(2))
                .to_string();
            self.dialog = Some(Dialog::BandChannels(BandChannels {
                channels,
                selected: None,
                input,
                scroll: 0,
            }));
            self.focus_band_channel_input();
        }
    }

    pub(super) fn sync_band_channel_input(&mut self) {
        if self.focus == NAME
            && let Some(Dialog::BandChannels(form)) = &mut self.dialog
        {
            form.input = self.editor.text().to_string();
        }
    }

    pub(super) fn focus_band_channel_input(&mut self) {
        if let Some(Dialog::BandChannels(form)) = &self.dialog {
            self.editor.set_text(&form.input);
            self.focus(NAME);
            self.editor
                .driver(&mut self.fonts, &mut self.layouts)
                .select_all();
        }
    }

    pub(super) fn pending_band_channel(&self, form: &BandChannels) -> Option<u32> {
        let value = if self.focus == NAME {
            self.editor.text().to_string()
        } else {
            form.input.clone()
        };
        value
            .parse::<u32>()
            .ok()
            .filter(|value| (1..=MAX_PCHANNEL).contains(value))
            .map(|value| value - 1)
            .filter(|value| !form.channels.contains(value))
    }

    pub(super) fn add_band_channel(&mut self) {
        if let Some(Dialog::BandChannels(form)) = &self.dialog
            && let Some(channel) = self.pending_band_channel(form)
            && let Some(Dialog::BandChannels(form)) = &mut self.dialog
        {
            form.channels.push(channel);
            form.channels.sort_unstable();
            form.selected = Some(channel);
            form.input = form.channels.last().unwrap().saturating_add(2).to_string();
            form.scroll = form
                .channels
                .partition_point(|value| *value < channel)
                .saturating_sub(6);
            self.focus_band_channel_input();
        }
    }

    pub(super) fn select_band_channel_input(&mut self, channel: u32) {
        if let Some(Dialog::BandChannels(form)) = &mut self.dialog {
            form.selected = Some(channel);
        }
    }

    pub(super) fn remove_band_channel(&mut self) {
        if let Some(Dialog::BandChannels(form)) = &mut self.dialog
            && let Some(channel) = form.selected.take()
        {
            form.channels.retain(|value| *value != channel);
            form.scroll = form.scroll.min(form.channels.len().saturating_sub(7));
        }
    }

    pub(super) fn answer_band_channels(&mut self, answer: Answer) -> Result<(), String> {
        self.focus(TIMELINE);
        let Some(Dialog::BandChannels(form)) = self.dialog.take() else {
            return Ok(());
        };
        self.dismiss_dialog()?;
        if answer == Answer::Ok
            && let Some(child) = &self.band_child
        {
            self.session
                .set_band_channels(child.owner, child.address, &form.channels)?;
            self.reload()?;
            self.status = "Add/Remove Band PChannels".into();
        }
        Ok(())
    }

    pub(super) fn scroll_band_rows(&mut self, delta: MouseScrollDelta) -> bool {
        let offset = match delta {
            MouseScrollDelta::LineDelta(_, y) => y as isize,
            MouseScrollDelta::PixelDelta(point) => point.y.signum() as isize,
        };
        if self.band_channels_bounds().contains(self.pointer)
            && let Some(Dialog::BandChannels(form)) = &mut self.dialog
        {
            form.scroll = form
                .scroll
                .saturating_add_signed(-offset)
                .min(form.channels.len().saturating_sub(7));
            return true;
        }
        if self.dls_choice_bounds().contains(self.pointer)
            && let Some(Dialog::ChooseDls(form)) = &mut self.dialog
        {
            if form.popup {
                form.collection_scroll = form
                    .collection_scroll
                    .saturating_add_signed(-offset)
                    .min(form.collections.len().saturating_sub(8));
            } else {
                form.scroll = form
                    .scroll
                    .saturating_add_signed(-offset)
                    .min(form.instruments.len().saturating_sub(7));
            }
            return true;
        }
        let visible = self.visible_band_rows();
        if self.dialog.is_none()
            && self.band_table_bounds().contains(self.pointer)
            && let Some(child) = &mut self.band_child
        {
            child.scroll = child
                .scroll
                .saturating_add_signed(-offset)
                .min(child.instruments.len().saturating_sub(visible));
            return true;
        }
        false
    }

    pub(super) fn move_dls_choice(&mut self, backwards: bool) {
        let Some(Dialog::ChooseDls(form)) = &mut self.dialog else {
            return;
        };
        let step = if backwards { -1 } else { 1 };
        if form.popup {
            let index = form
                .collections
                .iter()
                .position(|(id, _)| self.chrome_focus == Some(Command::DlsCollection(*id)))
                .unwrap_or(0)
                .saturating_add_signed(step)
                .min(form.collections.len().saturating_sub(1));
            if let Some(id) = form.collections.get(index).map(|(id, _)| *id) {
                form.collection_scroll = form
                    .collection_scroll
                    .min(index)
                    .max(index.saturating_sub(7));
                self.focus_chrome(Command::DlsCollection(id));
            }
        } else {
            let index = form
                .instruments
                .iter()
                .position(|row| Some(row.index) == form.instrument)
                .unwrap_or(0)
                .saturating_add_signed(step)
                .min(form.instruments.len().saturating_sub(1));
            if let Some(id) = form.instruments.get(index).map(|row| row.index) {
                form.scroll = form.scroll.min(index).max(index.saturating_sub(6));
                form.instrument = Some(id);
                self.focus_chrome(Command::DlsInstrument(id));
            }
        }
    }
}
