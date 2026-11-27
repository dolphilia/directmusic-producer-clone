use super::*;

pub(super) const DLS_RANGE_FIELDS: [&str; 6] = [
    "Note Range Low",
    "Note Range High",
    "Velocity Range Low",
    "Velocity Range High",
    "Loop Start",
    "Loop Length",
];

pub(super) struct DlsEditor {
    pub(super) id: DocumentId,
    pub(super) instruments: Vec<DlsInstrument>,
    pub(super) waves: Vec<String>,
    pub(super) wave: Option<u64>,
    pub(super) instrument: Option<u64>,
    pub(super) regions: Vec<DlsRegion>,
    pub(super) region: Option<u64>,
    pub(super) field: Option<usize>,
    pub(super) scroll: usize,
    pub(super) loop_draft: Option<[u32; 2]>,
}

impl DlsEditor {
    pub(super) fn selected_region(&self) -> Option<&DlsRegion> {
        self.regions
            .iter()
            .find(|row| Some(row.index) == self.region)
    }

    pub(super) fn selected_instrument(&self) -> Option<&DlsInstrument> {
        self.instruments
            .iter()
            .find(|row| Some(row.index) == self.instrument)
    }
}

impl Views {
    pub(super) fn dls_editor_bounds(&self) -> Rect {
        let area = self.sections.workspace.inset(-6.0);
        Rect::from_center_size(
            area.center(),
            (area.width().min(765.0), area.height().min(470.0)),
        )
    }

    pub(super) fn dls_field_bounds(&self, field: usize) -> Rect {
        let bounds = self.dls_editor_bounds();
        let split = bounds.width() * 0.5;
        let x = if field < 2 {
            bounds.x0 + 92.0
        } else {
            bounds.x0 + split + 96.0
        };
        Rect::from_origin_size(
            (
                x + (field % 2) as f64 * 66.0,
                bounds.y1 - if field < 4 { 74.0 } else { 47.0 },
            ),
            (53.0, 22.0),
        )
    }

    pub(super) fn open_dls_editor(&mut self, id: DocumentId) -> Result<(), String> {
        self.close_script()?;
        self.close_extension()?;
        self.close_chord_map()?;
        self.close_style()?;
        self.close_wave()?;
        self.focus(TIMELINE);
        self.close_band_child();
        let instruments = self.session.dls_instruments(id)?;
        let waves = self.session.dls_waves(id)?;
        let instrument = instruments.first().map(|item| item.index);
        let wave = (!waves.is_empty()).then_some(0);
        self.dls_editor = Some(DlsEditor {
            id,
            instruments,
            waves,
            wave,
            instrument,
            regions: Vec::new(),
            region: None,
            field: None,
            scroll: 0,
            loop_draft: None,
        });
        self.workspace.tree = Some(id);
        self.refresh_dls_regions()?;
        self.status = "DLS Instrument".into();
        Ok(())
    }

    pub(super) fn close_dls_editor(&mut self) -> Result<(), String> {
        if self.dls_editor.is_some() {
            self.focus(TIMELINE);
            self.dls_editor = None;
            self.session.stop_audition()?;
            self.load_property_field()?;
        }
        Ok(())
    }

    pub(super) fn refresh_dls_regions(&mut self) -> Result<(), String> {
        if let Some(editor) = &mut self.dls_editor {
            editor.instruments = self.session.dls_instruments(editor.id)?;
            editor.waves = self.session.dls_waves(editor.id)?;
            if editor
                .instrument
                .is_none_or(|index| !editor.instruments.iter().any(|row| row.index == index))
            {
                editor.instrument = editor.instruments.first().map(|row| row.index);
            }
            if editor
                .wave
                .is_none_or(|index| index >= editor.waves.len() as u64)
            {
                editor.wave = (!editor.waves.is_empty()).then_some(0);
            }
            editor.regions = editor
                .instrument
                .map(|instrument| {
                    self.session.dls_regions(
                        editor.id,
                        instrument,
                        self.workspace.dls_audition_rate,
                    )
                })
                .transpose()?
                .unwrap_or_default();
            if editor.selected_region().is_none() {
                editor.region = editor.regions.first().map(|region| region.index);
            }
        }
        Ok(())
    }

    pub(super) fn select_dls_designer_instrument(&mut self, instrument: u64) -> Result<(), String> {
        if let Some(editor) = &mut self.dls_editor {
            editor.instrument = Some(instrument);
            editor.region = None;
            editor.field = None;
            editor.scroll = 0;
            editor.loop_draft = None;
        }
        self.refresh_dls_regions()
    }

    pub(super) fn select_dls_region(&mut self, region: u64) {
        if let Some(editor) = &mut self.dls_editor {
            editor.region = Some(region);
            editor.field = None;
            editor.loop_draft = None;
            if let Some(wave) = editor.selected_region().map(|row| row.wave) {
                editor.wave = Some(wave);
            }
        }
    }

    pub(super) fn select_dls_range_field(&mut self, field: usize) {
        self.property_focus_lost();
        if self.dialog.is_some() {
            return;
        }
        if let Some(editor) = &mut self.dls_editor
            && let Some(region) = editor.selected_region()
        {
            let value = match field {
                0..=1 => u32::from(region.keys[field]),
                2..=3 => u32::from(region.velocity[field - 2]),
                _ => editor.loop_draft.unwrap_or(region.loop_frames)[field - 4],
            };
            self.editor.set_text(&value.to_string());
            editor.field = Some(field);
            self.focus(NAME);
            self.editor
                .driver(&mut self.fonts, &mut self.layouts)
                .select_all();
        }
    }

    pub(super) fn commit_dls_range(&mut self) -> Result<(), String> {
        let Some(editor) = &mut self.dls_editor else {
            return Ok(());
        };
        let Some(field) = editor.field.take() else {
            return Ok(());
        };
        let Some(region) = editor.selected_region() else {
            return Ok(());
        };
        let value = self
            .editor
            .text()
            .to_string()
            .trim()
            .parse::<u32>()
            .ok()
            .filter(|value| field >= 4 || *value <= 127)
            .ok_or("Enter a valid Region value")?;
        let instrument = editor.instrument.ok_or("Choose a DLS Instrument")?;
        if field >= 4 {
            let old_loop = region.loop_frames;
            let region_id = region.index;
            let mut loop_frames = editor.loop_draft.unwrap_or(old_loop);
            loop_frames[field - 4] = value;
            if field == 4 && loop_frames[1] == 0 {
                editor.loop_draft = Some(loop_frames);
                return Ok(());
            }
            editor.loop_draft = None;
            if loop_frames != old_loop {
                self.session
                    .set_dls_loop(editor.id, instrument, region_id, loop_frames)?;
                self.reload()?;
                self.refresh_dls_regions()?;
            }
            return Ok(());
        }
        let (mut keys, mut velocity) = (region.keys, region.velocity);
        if field < 2 {
            keys[field] = value as u16;
        } else {
            velocity[field - 2] = value as u16;
        }
        if keys != region.keys || velocity != region.velocity {
            self.session
                .set_dls_range(editor.id, instrument, region.index, keys, velocity)?;
            self.reload()?;
            self.refresh_dls_regions()?;
        }
        Ok(())
    }

    pub(super) fn change_dls_rate(&mut self, rate: u32) -> Result<(), String> {
        self.workspace.dls_audition_rate = rate;
        self.refresh_dls_regions()
    }

    pub(super) fn import_dls_wave(&mut self, id: DocumentId) -> Result<(), String> {
        let mut dialog = rfd::FileDialog::new()
            .set_parent(&*self.window)
            .set_title("Insert Wave")
            .add_filter("Wave", &["wav", "wvp"]);
        if let Some(directory) = self
            .workspace
            .project_path
            .as_deref()
            .and_then(|path| path.parent())
        {
            dialog = dialog.set_directory(directory);
        }
        let Some(path) = dialog.pick_file() else {
            return Ok(());
        };
        let wave = self.session.import_dls_wave(id, &path)?;
        if self
            .dls_editor
            .as_ref()
            .is_none_or(|editor| editor.id != id)
        {
            self.open_dls_editor(id)?;
        }
        self.reload()?;
        self.refresh_dls_regions()?;
        self.select_dls_wave(wave);
        self.status = "Insert DLS Wave".into();
        Ok(())
    }

    pub(super) fn select_dls_wave(&mut self, wave: u64) {
        if let Some(editor) = &mut self.dls_editor
            && wave < editor.waves.len() as u64
        {
            editor.wave = Some(wave);
        }
    }

    pub(super) fn add_dls_instrument(
        &mut self,
        id: DocumentId,
        from_tree: bool,
    ) -> Result<(), String> {
        let wave = self
            .dls_editor
            .as_ref()
            .filter(|editor| editor.id == id)
            .and_then(|editor| editor.wave)
            .unwrap_or(0);
        let instrument = self.session.add_dls_instrument(id, wave, from_tree)?;
        if self
            .dls_editor
            .as_ref()
            .is_none_or(|editor| editor.id != id)
        {
            self.open_dls_editor(id)?;
        }
        self.reload()?;
        self.select_dls_designer_instrument(instrument)?;
        self.status = "Add DLS Instrument".into();
        Ok(())
    }

    pub(super) fn edit_dls_regions(&mut self, operation: u8) -> Result<(), String> {
        let Some(editor) = &self.dls_editor else {
            return Ok(());
        };
        let Some(instrument) = editor.instrument else {
            return Ok(());
        };
        let target = if operation == 0 {
            editor.wave
        } else {
            editor.region
        };
        let Some(target) = target else {
            return Ok(());
        };
        let selected = self
            .session
            .edit_dls_regions(editor.id, instrument, operation, target)?;
        if let Some(editor) = &mut self.dls_editor {
            editor.region = selected;
            editor.field = None;
            editor.loop_draft = None;
        }
        self.refresh_dls_regions()?;
        self.refresh_documents()?;
        if let Some(region) = selected {
            self.select_dls_region(region);
        }
        self.status = [
            "Add DLS Region",
            "Duplicate DLS Region",
            "Delete DLS Region",
        ][operation as usize]
            .into();
        Ok(())
    }

    pub(super) fn audition_dls_key(&mut self, key: Option<u8>) -> Result<(), String> {
        let Some(editor) = &self.dls_editor else {
            return Ok(());
        };
        let Some(instrument) = editor.instrument else {
            return Ok(());
        };
        let id = editor.id;
        let region = editor.selected_region();
        let region_id = region.map(|row| row.index);
        let pitch = key
            .or_else(|| region.map(|row| row.unity_note.clamp(row.keys[0], row.keys[1]) as u8))
            .unwrap_or(60);
        let rate = self.workspace.dls_audition_rate;
        self.prepare_audio_output()?;
        let sounding = self
            .session
            .audition_dls(id, instrument, region_id, pitch, rate)?;
        self.status = if sounding {
            format!("DLS audition: MIDI {pitch}")
        } else {
            "DLS audition: region unavailable for this key".into()
        };
        Ok(())
    }

    pub(super) fn visible_dls_regions(&self) -> usize {
        ((self.dls_editor_bounds().height() - 246.0) / 21.0)
            .floor()
            .max(1.0) as usize
    }

    pub(super) fn scroll_dls_regions(&mut self, delta: MouseScrollDelta) -> bool {
        let bounds = self.dls_editor_bounds();
        let table = Rect::new(bounds.x0, bounds.y0 + 145.0, bounds.x1, bounds.y1 - 92.0);
        if self.dialog.is_none() && table.contains(self.pointer) {
            let visible = self.visible_dls_regions();
            if let Some(editor) = &mut self.dls_editor {
                let offset = match delta {
                    MouseScrollDelta::LineDelta(_, y) => y as isize,
                    MouseScrollDelta::PixelDelta(point) => point.y.signum() as isize,
                };
                editor.scroll = editor
                    .scroll
                    .saturating_add_signed(-offset)
                    .min(editor.regions.len().saturating_sub(visible));
                return true;
            }
        }
        false
    }
}
