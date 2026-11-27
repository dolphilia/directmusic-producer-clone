use super::*;
use crate::workspace::{DocumentWindow, SavedAudioPath, WindowMode};

impl Views {
    pub(super) fn open(&mut self, path: PathBuf, segment: &str) {
        let result = self.open_project(path, segment);
        self.report(result, "Project opened");
    }

    pub(super) fn open_file(&mut self, path: PathBuf) {
        let extension = path.extension().and_then(std::ffi::OsStr::to_str);
        if extension.is_some_and(|ext| ext.eq_ignore_ascii_case("pro")) {
            self.request(Pending::Replace(path));
            return;
        }
        let segment = extension
            .is_some_and(|ext| ext.eq_ignore_ascii_case("sgp") || ext.eq_ignore_ascii_case("sgt"));
        let result = if segment {
            self.session.open_segment(&path)
        } else {
            self.session.open_asset(&path)
        }
        .and_then(|id| {
            if self.workspace.project_name.is_none() {
                self.reset_workspace(None)?;
            } else {
                self.refresh_documents()?;
            }
            self.perform_command(Command::Window(id))
        });
        self.report(result, "Document opened");
    }

    fn open_project(&mut self, path: PathBuf, segment: &str) -> Result<(), String> {
        let requested = if segment.is_empty() {
            self.session.open_project(&path)?;
            None
        } else {
            self.session.open(&path, segment)?;
            Some(self.session.active_document())
        };
        self.reset_workspace(Some(path))?;
        if let Some(id) = requested.or_else(|| {
            self.workspace
                .documents
                .iter()
                .find(|doc| doc.segment)
                .map(|doc| doc.id)
        }) {
            self.activate(Some(id))?;
        }
        Ok(())
    }

    fn reset_workspace(&mut self, path: Option<PathBuf>) -> Result<(), String> {
        self.timed_fronts.clear();
        self.cancel_composition();
        self.style_editor = None;
        self.chord_map = None;
        self.script_editor = None;
        self.extension_editor = None;
        self.last_script_launch = 0;
        self.wave_editor = None;
        self.wave_drop = None;
        self.last_wave_click = None;
        self.last_harmony_click = None;
        self.last_parameter_click = None;
        self.last_timed_click = None;
        self.parameter_armed = None;
        self.parameter_drag = None;
        self.echo_drag = None;
        self.echo_selection = None;
        self.dls_editor = None;
        self.focus = 0;
        self.chrome_focus = None;
        self.window.set_ime_allowed(false);
        self.drag = None;
        self.timed_drag = None;
        self.timed_selection = None;
        self.scroll_drag = None;
        self.pitch_drag = None;
        self.vertical_scroll_drag = None;
        self.vertical_column_drag = None;
        self.vertical_curve_drag = None;
        self.pitch_button = None;
        self.marquee = None;
        self.armed_curve = None;
        self.curve_drag = None;
        self.selected_curve = None;
        self.loop_field = None;
        self.start_field = None;
        self.finite_loop_repeats.clear();
        self.boundary_popup = false;
        self.notes.clear();
        self.has_document = false;
        self.playing = false;
        self.pending_start = None;
        self.pending_stop = None;
        self.transport_status = AudioStatus::default();
        self.secondaries.fill(SecondaryStatus::default());
        self.secondary_rows_playing.fill(None);
        self.secondary_scroll = 0;
        self.secondary_scroll_drag = None;
        self.transitions.clear();
        self.playhead = 0;
        self.workspace = Workspace {
            project_name: Some(self.session.project_name()?),
            project_path: path,
            tree_expanded: true,
            properties_visible: true,
            secondary_visible: self.workspace.secondary_visible,
            secondary_count: self.workspace.secondary_count,
            secondary_floating: self.workspace.secondary_floating,
            secondary_position: self.workspace.secondary_position,
            capture_visible: self.workspace.capture_visible,
            transport_options_visible: self.workspace.transport_options_visible,
            project_audio_paths: std::mem::take(&mut self.workspace.project_audio_paths),
            performance: self.workspace.performance.take(),
            output_meters_visible: self.workspace.output_meters_visible,
            synth_meter_visible: self.workspace.synth_meter_visible,
            output_names: std::mem::take(&mut self.workspace.output_names),
            note_batches: self.workspace.note_batches,
            dls_audition_rate: self.workspace.dls_audition_rate,
            wave_unsnapped: self.workspace.wave_unsnapped,
            ..Workspace::default()
        };
        self.workspace_suspended = false;
        self.refresh_documents()?;
        self.restore_default_audio_path()
    }

    pub(super) fn refresh_documents(&mut self) -> Result<(), String> {
        self.workspace.documents = self.session.documents()?;
        self.workspace.unavailable = if self.workspace.project_name.is_some() {
            self.session.project_issues()?
        } else {
            Vec::new()
        };
        if self.workspace.audio_path_document.is_some_and(|id| self.workspace.document(id).is_none()) {
            self.choose_default_audio_path(self.workspace.audio_path_preset, None)?;
        }
        Ok(())
    }

    fn restore_default_audio_path(&mut self) -> Result<(), String> {
        let saved = self.workspace.project_path.as_ref()
            .and_then(|path| self.workspace.project_audio_paths.get(path)).copied();
        let preset = match saved {
            Some(SavedAudioPath::Preset(preset)) => preset,
            _ => AudioPathPreset::default(),
        };
        self.session.select_default_audio_path(preset, None)?;
        self.workspace.audio_path_preset = preset;
        if let Some(SavedAudioPath::Document(guid)) = saved {
            for doc in self.workspace.documents.iter().filter(|doc| doc.kind == DocumentKind::AudioPath) {
                if self.session.audio_path_guid(doc.id)? == Some(guid) {
                    self.session.select_default_audio_path(preset, Some(doc.id))?;
                    self.workspace.audio_path_document = Some(doc.id);
                    break;
                }
            }
        }
        Ok(())
    }

    fn remember_default_audio_path(&mut self) -> Result<(), String> {
        if let Some(project) = &self.workspace.project_path {
            let identity = match self.workspace.audio_path_document {
                Some(id) => self.session.audio_path_guid(id)?,
                None => None,
            };
            let choice = identity.map_or(SavedAudioPath::Preset(self.workspace.audio_path_preset), SavedAudioPath::Document);
            self.workspace.project_audio_paths.insert(project.clone(), choice);
        }
        Ok(())
    }

    fn choose_default_audio_path(&mut self, preset: AudioPathPreset, id: Option<DocumentId>) -> Result<(), String> {
        self.session.select_default_audio_path(preset, id)?;
        self.workspace.audio_path_preset = preset;
        self.workspace.audio_path_document = id;
        self.remember_default_audio_path()?;
        self.persist_workspace()
    }

    fn project_audio_path_label(doc: &crate::bridge::DocumentInfo) -> String {
        match doc.path.file_name() {
            Some(file) => format!("{}: {}", file.to_string_lossy(), doc.name),
            None => doc.name.clone(),
        }
    }

    pub(super) fn default_audio_path_label(&self) -> String {
        self.workspace.audio_path_document.and_then(|id| self.workspace.document(id)).map_or_else(
            || self.application_text(self.workspace.audio_path_preset.label()).into(),
            Self::project_audio_path_label,
        )
    }

    pub(super) fn remember_timeline(&mut self) {
        if let Some(win) = self
            .workspace
            .active
            .and_then(|id| self.workspace.window_mut(id))
        {
            win.start_tick = self.start_tick;
            win.pixels_per_beat = self.pixels_per_beat;
            win.cursor = self.cursor;
        }
    }

    pub(super) fn activate(&mut self, id: Option<DocumentId>) -> Result<(), String> {
        self.close_script()?;
        self.close_extension()?;
        self.close_chord_map()?;
        self.close_style()?;
        self.close_wave()?;
        if self.dls_editor.is_some() {
            self.close_dls_editor()?;
        }
        self.band_child = None;
        self.band_drag = None;
        let opening = id.is_some_and(|id| self.workspace.window(id).is_none());
        self.focus(TIMELINE);
        self.session.activate_document(id, opening)?;
        self.drag = None;
        self.vertical_curve_drag = None;
        self.last_empty_click = None;
        self.last_parameter_click = None;
        self.last_tempo_click = None;
        self.marquee = None;
        self.armed_curve = None;
        self.curve_drag = None;
        self.selected_curve = None;
        self.remember_timeline();
        if let Some(id) = id {
            let offset = self
                .workspace
                .windows
                .iter()
                .position(|win| win.id == id)
                .unwrap_or_else(|| {
                    self.workspace.windows.push(
                        self.workspace
                            .closed_windows
                            .remove(&id)
                            .unwrap_or_else(|| DocumentWindow::new(id)),
                    );
                    self.workspace.windows.len() - 1
                });
            let window = &mut self.workspace.windows[offset];
            if window.mode == WindowMode::Minimized {
                window.mode = WindowMode::Normal;
            }
            self.start_tick = window.start_tick;
            self.pixels_per_beat = window.pixels_per_beat;
            self.cursor = window.cursor;
            self.cursor_pitch = if window.part().is_some_and(|part| part.channel % 16 == 9) {
                36
            } else {
                60
            };
        }
        self.workspace.select_window(id);
        self.has_document = id.is_some();
        self.reload()?;
        self.load_property_field()
    }

    pub(super) fn reload(&mut self) -> Result<(), String> {
        self.echo_drag = None;
        self.vertical_echo_drag = None;
        self.echo_selection = None;
        self.notes.clear();
        if let Some(win) = self
            .workspace
            .active
            .and_then(|id| self.workspace.window_mut(id))
        {
            win.length = self.session.length();
            win.notes = self.session.notes()?;
            win.parts = self.session.sequence_parts()?;
            win.tempo = self.session.tempo_entries()?;
            win.meter = self.session.meter_entries()?;
            win.bands = self.session.band_events(win.id)?;
            win.wave_parts = self.session.wave_parts(win.id)?;
            win.pattern_tracks = self.session.style_tracks(win.id)?;
            win.harmony_events = self
                .session
                .harmony_tracks(win.id)?
                .into_iter()
                .map(|track| {
                    self.session
                        .harmony_events(win.id, track)
                        .map(|events| (track, events))
                })
                .collect::<Result<_, _>>()?;
            win.timed = self
                .session
                .timed_tracks(win.id)?
                .into_iter()
                .map(|track| {
                    self.session
                        .timed_events(win.id, track)
                        .map(|rows| (track, rows))
                })
                .collect::<Result<_, _>>()?;
            win.parameters = self.session.param_lanes(win.id)?;
            win.wave_events = self.session.wave_events(win.id)?;
            if win.selected_wave_part.is_some_and(|part| win.wave_part(part).is_none()) {
                win.selected_wave_part = None;
            }
            if !win
                .wave_events
                .iter()
                .any(|entry| Some(entry.address) == win.selected_wave)
            {
                win.selected_wave = None;
            }
            if win.part().is_none() {
                win.selected_part = win.parts.first().map(|part| (part.track, part.channel));
                win.selected_notes.clear();
            }
            if let Some(part) = win.part() {
                win.controllers = self.session.sequence_controllers(part)?;
                win.curves = self.session.sequence_curves(part)?;
            } else {
                win.controllers.clear();
                win.curves.clear();
            }
            if self.application.vertical && win.vertical.is_some() {
                win.vertical_track_order = self.session.timeline_track_order(win.id)?;
                win.vertical_echo_captions.clear();
                for (lane, _) in win.parameters.iter().filter(|(lane, _)| lane.kind == 2) {
                    let key = (lane.address.track, lane.address.object);
                    if let std::collections::btree_map::Entry::Vacant(caption) =
                        win.vertical_echo_captions.entry(key)
                    {
                        let properties = self
                            .session
                            .parameter_track_properties(win.id, lane.address)?;
                        let groups = (1..=32)
                            .filter(|group| properties.groups & (1 << (group - 1)) != 0)
                            .map(|group| group.to_string())
                            .collect::<Vec<_>>()
                            .join(",");
                        if !properties.object.is_empty() {
                            caption.insert(format!(
                                "{groups}: {}: {}",
                                properties.channels, properties.object
                            ));
                        }
                    }
                }
                win.vertical_controllers.clear();
                for &part in &win.parts {
                    let lanes = (
                        self.session.sequence_controllers(part)?,
                        self.session.sequence_curves(part)?,
                    );
                    win.vertical_controllers
                        .insert((part.track, part.channel), lanes);
                }
            }
            self.notes.extend(win.part_notes().copied());
        }
        self.refresh_documents()?;
        self.refresh_band_child()?;
        self.refresh_parameter_track()
    }

    pub(super) fn load_property_field(&mut self) -> Result<(), String> {
        self.cancel_composition();
        self.ime_area = None;
        let text = self.property_field_value()?;
        self.editor.set_text(&text);
        Ok(())
    }

    fn property_field_value(&mut self) -> Result<String, String> {
        if let Some(curve) = self.curve_for_properties() {
            return self.curve_field.map_or(Ok(String::new()), |field| {
                self.curve_field_value(&curve, field)
                    .map(|value| value.to_string())
            });
        }
        if self.workspace.properties_page == PropertiesPage::Loop {
            return Ok(match (self.loop_field, self.loop_values()?) {
                (Some(field), Some((id, values))) => self.loop_field_value(id, values, field),
                _ => String::new(),
            });
        }
        if let Some(field) = self.start_field
            && let Some(id) = self.workspace.properties
        {
            let timing = self.session.segment_timing(id, false)?;
            return Ok(Self::start_field_value(timing, field).to_string());
        }
        match self.workspace.properties {
            Some(id) if self.workspace.properties_page == PropertiesPage::Info => {
                self.session.subject(id)
            }
            Some(id) => Ok(self.workspace.name(Some(id)).to_owned()),
            None => Ok(String::new()),
        }
    }

    pub(super) fn commit_property_field(&mut self) -> Result<(), String> {
        if self.wave_editor.is_some() || self.style_editor.is_some() || self.chord_map.is_some() {
            return Ok(());
        }
        if self.dls_editor.is_some() {
            return if self.focus == NAME {
                self.commit_dls_range()
            } else {
                Ok(())
            };
        }
        let Some(id) = self.workspace.properties else {
            return Ok(());
        };
        if self.focus != NAME || self.dialog.is_some() {
            return Ok(());
        }
        self.cancel_composition();
        let input = self.editor.text().to_string();
        if let Some(curve) = self.curve_for_properties() {
            if let Some(field) = self.curve_field {
                self.edit_curve_number(curve, field, &input, 0)?;
            }
            return self.load_property_field();
        }
        if self.workspace.properties_page == PropertiesPage::Loop {
            if let Some(field) = self.loop_field {
                self.edit_loop_number(field, Some(&input), 0)?;
            }
            return self.load_property_field();
        }
        if let Some(field) = self.start_field {
            return self.edit_start_field(field, Some(&input), 0);
        }
        let value = if self.workspace.properties_page == PropertiesPage::Info {
            &input
        } else {
            input.trim()
        };
        if value != self.property_field_value()? {
            self.session.set_document_field(
                id,
                self.workspace.properties_page == PropertiesPage::Info,
                value,
            )?;
            self.reload()?;
        }
        self.load_property_field()
    }

    pub(super) fn property_focus_lost(&mut self) {
        if let Err(error) = self.commit_property_field() {
            let _ = self.load_property_field();
            self.report(Err(error), "");
        }
    }

    pub(super) fn report(&mut self, result: Result<(), String>, success: &str) {
        match result {
            Ok(()) => self.status = success.into(),
            Err(error) => {
                self.status = error.clone();
                self.dialog = Some(Dialog::Error(error));
            }
        }
    }

    fn save_project(&mut self) -> Result<bool, String> {
        if self.workspace.project_path.is_some() {
            self.session.save_project(None)?;
        } else {
            let Some(path) = self.destination(
                "Save Project",
                self.workspace.project_name.as_deref().unwrap_or("Project1"),
                "pro",
            ) else {
                return Ok(false);
            };
            self.session.save_project(Some(&path))?;
            self.workspace.project_path = Some(path);
            self.remember_default_audio_path()?;
        }
        self.refresh_documents()?;
        Ok(true)
    }

    fn destination(&self, title: &str, name: &str, extension: &str) -> Option<PathBuf> {
        let mut dialog = rfd::FileDialog::new()
            .set_parent(&*self.window)
            .set_title(title)
            .add_filter("Producer file", &[extension])
            .set_file_name(format!("{name}.{extension}"));
        if let Some(directory) = self
            .workspace
            .project_path
            .as_deref()
            .and_then(|path| path.parent())
        {
            dialog = dialog.set_directory(directory);
        }
        dialog.save_file().map(|path| {
            if path.extension().is_none() {
                path.with_extension(extension)
            } else {
                path
            }
        })
    }

    fn save_document(&mut self, id: DocumentId, copy: bool) -> Result<bool, String> {
        let doc = self
            .workspace
            .document(id)
            .ok_or("Select a document first")?;
        if copy || doc.path.as_os_str().is_empty() {
            let (title, extension) = match doc.kind {
                DocumentKind::Dls => ("Save DLS Collection", "dlp"),
                DocumentKind::Wave => ("Save Wave", "wvp"),
                DocumentKind::Style => ("Save Style", "stp"),
                DocumentKind::ChordMap => ("Save ChordMap", "cdp"),
                DocumentKind::Script => ("Save Script", "spp"),
                _ => ("Save Segment", "sgp"),
            };
            let Some(path) = self.destination(title, &doc.name, extension) else {
                return Ok(false);
            };
            if copy && !doc.path.as_os_str().is_empty() {
                let replacing = path.exists();
                let copy_id = self.session.save_segment_copy(id, &path, replacing)?;
                self.refresh_documents()?;
                if let Some(copy_id) = copy_id {
                    if replacing {
                        self.activate(Some(copy_id))?;
                    } else {
                        self.select_tree(copy_id)?;
                    }
                }
                return Ok(true);
            }
            self.session.save_document(id, Some(&path))?;
        } else {
            self.session.save_document(id, None)?;
        }
        self.refresh_documents()?;
        Ok(true)
    }

    pub(super) fn select_tree(&mut self, id: DocumentId) -> Result<(), String> {
        self.focus_chrome(Command::SelectTree(id));
        if self.workspace.document(id).is_some_and(|doc| doc.segment) {
            self.workspace.select_tree(id);
        } else {
            self.workspace.tree = Some(id);
        }
        self.load_property_field()
    }

    pub(super) fn button(&mut self, index: usize) {
        if index == 0 {
            let mut dialog = rfd::FileDialog::new().set_parent(&*self.window).add_filter(
                "Producer documents",
                &[
                    "pro", "sgp", "sgt", "cop", "con", "tgp", "tgr", "aup", "aud", "spp", "spt",
                    "stp", "cdp", "dlp", "dls", "wvp", "wav",
                ],
            );
            if let Some(directory) = self
                .workspace
                .project_path
                .as_deref()
                .and_then(std::path::Path::parent)
            {
                dialog = dialog.set_directory(directory);
            }
            if let Some(path) = dialog.pick_file() {
                self.open_file(path);
            }
            return;
        }
        if index == 6 {
            if self.playing || self.has_secondaries() || self.has_captures() {
                self.status = "Stop playback before switching audio output".into();
                return;
            }
            if self.cpal.take().is_some() {
                self.session.close_external_output();
            }
            self.use_cpal = !self.use_cpal;
            if self.use_cpal {
                self.requested_output_rate = 48000;
                if self.requested_output_frames == Some(0) {
                    self.requested_output_frames = Some(512);
                }
            }
            if let Some(settings) = &mut self.workspace.performance {
                settings.cpal = self.use_cpal;
                settings.rate = self.requested_output_rate;
                settings.frames = self.requested_output_frames.unwrap_or(512);
            }
            self.juce_configured = false;
            self.status = if self.use_cpal {
                "CPAL selected"
            } else {
                "JUCE selected"
            }
            .into();
            return;
        }
        if index == 4 {
            self.start_playback(false);
            return;
        }
        if (1..=3).contains(&index)
            && let Some(id) = self.media_document()
        {
            self.property_focus_lost();
            let result = if index == 1 {
                self.save_document(id, false).map(|_| ())
            } else {
                self.session.undo_document(id, index == 3).and_then(|()| {
                    self.refresh_documents()?;
                    self.refresh_dls_regions()?;
                    self.refresh_wave()?;
                    self.refresh_style()?;
                    self.refresh_band_child()?;
                    self.refresh_script()?;
                    self.refresh_extension()?;
                    self.refresh_chord_map()
                })
            };
            self.report(result, BUTTONS[index]);
            return;
        }
        let result = match index {
            1 => self
                .workspace
                .active
                .or(self.workspace.tree)
                .map_or(Ok(()), |id| self.save_document(id, false).map(|_| ())),
            2 => self
                .session
                .undo()
                .map(|()| self.replace_note_selection([]))
                .and_then(|()| self.reload())
                .and_then(|()| self.load_property_field()),
            3 => self
                .session
                .redo()
                .map(|()| self.replace_note_selection([]))
                .and_then(|()| self.reload())
                .and_then(|()| self.load_property_field()),
            5 => self
                .session
                .stop_transport(!self.modifiers.control_key())
                .map(|()| {
                    self.pending_start = None;
                    self.pending_stop = None;
                }),
            _ => return,
        };
        self.report(result, BUTTONS[index]);
    }

    pub(super) fn prepare_audio_output(&mut self) -> Result<(), String> {
        if self.use_cpal && self.cpal.is_none() {
            let output = CpalOutput::open(
                &mut self.session,
                self.output_device.as_deref(),
                self.requested_output_frames.unwrap_or(512),
            )
            .map_err(|error| self.output_error(&error))?;
            self.cpal = Some(output);
        }
        if !self.use_cpal && !self.juce_configured {
            if self.requested_output_frames.is_some() || self.output_device.is_some() {
                let frames = self.requested_output_frames.unwrap_or(512) as i32;
                self.session
                    .configure_juce_rate(
                        f64::from(self.requested_output_rate),
                        frames,
                        self.output_device.as_deref(),
                    )
                    .map_err(|error| self.output_error(&error))?;
            }
            self.juce_configured = true;
        }
        Ok(())
    }

    fn start_playback(&mut self, from_cursor: bool) {
        let Some(id) = self.workspace.primary else {
            return;
        };
        if self.playing {
            self.button(5);
            return;
        }
        if self.workspace.audio_path_preset == AudioPathPreset::Disabled
            && self.workspace.audio_path_document.is_none()
        {
            return;
        }
        if let Err(error) = self.prepare_audio_output() {
            self.status = error;
            return;
        }
        if let Some(destination) = &self.midi_output
            && !self
                .workspace
                .performance
                .as_ref()
                .is_some_and(|options| options.output.as_ref() == Some(destination))
            && let Err(error) = self.session.select_midi_output(destination)
        {
            self.status = format!("{destination} · {error}");
            return;
        }
        self.remember_timeline();
        let cursor = from_cursor.then(|| self.workspace.window(id).map_or(0, |win| win.cursor));
        let audition = (self.workspace.active == Some(id)).then_some(id)
            .and_then(|id| self.wave_audition(id));
        let result = self.session.play_document(id, cursor, audition).map(|()| {
            self.workspace.sounding = Some(id);
            self.playing = true;
            self.playhead = cursor.unwrap_or(0);
            self.pending_start = Some(Instant::now() + Duration::from_secs(1));
        });
        self.report(result, "Playing");
    }

    pub(super) fn focus(&mut self, index: usize) {
        self.text_menu = None;
        self.text_selection_drag = None;
        if self.focus != index {
            self.editor.break_group();
            self.last_text_click = None;
        }
        if self.focus == NAME && index != NAME && !matches!(self.dialog, Some(Dialog::Input(_))) {
            self.sync_note_batch_field();
            self.sync_band_channel_input();
            self.property_focus_lost();
            if self.start_field.take().is_some() {
                let _ = self.load_property_field();
            }
        }
        if self.focus != NAME && index == NAME {
            self.editor
                .driver(&mut self.fonts, &mut self.layouts)
                .select_all();
        }
        self.focus = index;
        self.chrome_focus = None;
        let enabled = index == NAME && self.field_available() && self.field_ime_allowed();
        self.window
            .set_ime_allowed(enabled && !self.field_window_floating());
        if let Some(palette) = &self.palette {
            palette
                .window
                .set_ime_allowed(enabled && self.field_window_floating());
            if enabled && self.field_window_floating() {
                palette.window.focus_window();
            }
        }
    }

    pub(super) fn focus_chrome(&mut self, command: Command) {
        self.focus(TIMELINE);
        self.chrome_focus = Some(command);
    }

    pub(super) fn request(&mut self, pending: Pending) {
        self.property_focus_lost();
        if self.dialog.is_some() {
            return;
        }
        if self.midi_recording.is_some_and(|recording| match pending {
            Pending::Close(id) => id == recording,
            Pending::CloseEditor(_) => false,
            _ => true,
        }) {
            if let Err(error) = self.session.stop_transport(true) {
                self.report(Err(error), "");
            } else if self.after_midi_take.is_none() {
                self.after_midi_take = Some(pending);
            }
            return;
        }
        if !matches!(pending, Pending::Close(_) | Pending::CloseEditor(_))
            && (self.has_captures() || self.audio_export.is_some())
        {
            self.finish_captures_before(pending);
            return;
        }
        let message = match &pending {
            Pending::Close(id) | Pending::CloseEditor(id) => self
                .workspace
                .document(*id)
                .filter(|doc| doc.dirty || doc.path.as_os_str().is_empty())
                .map(|doc| format!("Save “{}” before closing its editor?", doc.name)),
            _ => self.session.project_dirty().then(|| {
                format!(
                    "Save Project “{}” and its changed documents?",
                    self.workspace.project_name.as_deref().unwrap_or("Project"),
                )
            }),
        };
        if let Some(message) = message {
            self.dialog = Some(Dialog::Confirm(pending, message));
            self.focus_chrome(Command::Answer(Answer::Cancel));
            return;
        }
        let result = self.finish(pending);
        self.report(result, "Ready");
    }

    fn finish(&mut self, pending: Pending) -> Result<(), String> {
        match pending {
            Pending::CloseEditor(_) => {
                self.close_extension()?;
                self.close_script()?;
            }
            Pending::Close(id) => {
                self.remember_timeline();
                if let Some(index) = self.workspace.windows.iter().position(|win| win.id == id) {
                    let closed = self.workspace.windows.remove(index);
                    if self.workspace.document(id).is_some() {
                        self.workspace.closed_windows.insert(id, closed);
                    }
                }
                if self.workspace.active == Some(id) {
                    self.activate(self.workspace.top_window())?;
                }
                if self.workspace.document(id).is_none() {
                    for target in [
                        &mut self.workspace.tree,
                        &mut self.workspace.properties,
                        &mut self.workspace.primary,
                    ] {
                        if *target == Some(id) {
                            *target = self.workspace.active;
                        }
                    }
                    self.load_property_field()?;
                }
            }
            Pending::Replace(path) => self.open_project(path, "")?,
            Pending::CloseProject => {
                self.close_extension()?;
                self.close_script()?;
                self.close_chord_map()?;
                self.close_style()?;
                self.close_wave()?;
                self.close_dls_editor()?;
                self.session.close_project()?;
                self.workspace = Workspace {
                    project_audio_paths: std::mem::take(&mut self.workspace.project_audio_paths),
                    transport_options_visible: self.workspace.transport_options_visible,
                    ..Workspace::default()
                };
                self.notes.clear();
                self.has_document = false;
                self.playing = false;
                self.pending_start = None;
                self.pending_stop = None;
                self.transport_status = AudioStatus::default();
                self.secondaries.fill(SecondaryStatus::default());
                self.secondary_rows_playing.fill(None);
                self.secondary_scroll = 0;
                self.transitions.clear();
                self.focus(0);
            }
            Pending::Exit => {
                self.persist_workspace()?;
                self.session.close_project()?;
                self.quit = true;
            }
            Pending::NewProject => {
                self.begin_input(InputKind::Project, "Project1");
            }
        }
        Ok(())
    }

    fn answer(&mut self, answer: Answer) -> Result<(), String> {
        if let Some(Dialog::DeletePatternDisplay {
            source,
            reference,
            index,
            ..
        }) = &self.dialog
        {
            if answer == Answer::Ok {
                self.session
                    .remove_pattern_display(*source, *reference, *index)?;
                self.refresh_style()?;
                self.refresh_documents()?;
                self.status = "Pattern display deleted".into();
            }
            self.dismiss_dialog()?;
            self.focus_chrome(Command::Menu(Menu::PatternDisplays));
            return Ok(());
        }
        if matches!(self.dialog, Some(Dialog::ContainerFiles(_))) {
            return if answer == Answer::Ok {
                self.accept_container_files()
            } else {
                self.dismiss_dialog()
            };
        }
        if matches!(self.dialog, Some(Dialog::ChooseDls(_))) {
            return self.answer_dls_choice(answer);
        }
        if matches!(self.dialog, Some(Dialog::Timed(_))) {
            return if answer == Answer::Ok {
                self.submit_timed()
            } else {
                self.dismiss_dialog()
            };
        }
        if matches!(self.dialog, Some(Dialog::Parameter(_))) {
            return if answer == Answer::Ok {
                self.submit_parameter()
            } else {
                self.dismiss_dialog()
            };
        }
        if matches!(self.dialog, Some(Dialog::ParameterTrack(_))) {
            return self.dismiss_dialog();
        }
        if matches!(self.dialog, Some(Dialog::AddParameter(_))) {
            return if answer == Answer::Ok {
                self.submit_add_parameter()
            } else {
                self.dismiss_dialog()
            };
        }
        if matches!(self.dialog, Some(Dialog::Harmony(_))) {
            return if answer == Answer::Ok {
                self.submit_harmony()
            } else {
                self.dismiss_dialog()
            };
        }
        if matches!(self.dialog, Some(Dialog::WaveProperties(_))) {
            return if answer == Answer::Ok {
                self.submit_wave_properties()
            } else {
                self.dismiss_dialog()
            };
        }
        if matches!(self.dialog, Some(Dialog::BandChannels(_))) {
            return self.answer_band_channels(answer);
        }
        if matches!(self.dialog, Some(Dialog::NoteBatch(_))) {
            return self.answer_note_batch(answer);
        }
        if matches!(self.dialog, Some(Dialog::Audition(_))) {
            return self.answer_audition(answer);
        }
        if matches!(self.dialog, Some(Dialog::AudioRange(_))) {
            return if answer == Answer::Ok {
                self.submit_audio_range()
            } else {
                self.dismiss_dialog()
            };
        }
        if matches!(self.dialog, Some(Dialog::SegmentLength(_))) {
            return if answer == Answer::Ok {
                self.submit_segment_length()
            } else {
                self.dismiss_dialog()
            };
        }
        if matches!(self.dialog, Some(Dialog::Transition(_))) {
            return if answer == Answer::Ok {
                self.submit_transition()
            } else {
                self.dismiss_dialog()
            };
        }
        if let Some(Dialog::Input(kind)) = self.dialog {
            return if answer == Answer::Ok {
                self.submit_input(kind)
            } else {
                self.dismiss_dialog()
            };
        }
        if let Some(Dialog::Tracks { chosen, .. }) = self.dialog {
            if answer == Answer::Ok {
                if chosen == 0 {
                    return Ok(());
                }
                self.session.add_tracks(chosen)?;
                self.reload()?;
                self.status = "Tracks added".into();
            }
            self.dialog = None;
            self.focus(TIMELINE);
            return Ok(());
        }
        if matches!(self.dialog, Some(Dialog::Tempo(_))) {
            if answer == Answer::Ok {
                self.submit_tempo()
            } else {
                self.dismiss_dialog()
            }?;
            return Ok(());
        }
        if matches!(self.dialog, Some(Dialog::Meter(_))) {
            if answer == Answer::Ok {
                self.submit_meter()
            } else {
                self.dismiss_dialog()
            }?;
            return Ok(());
        }
        if matches!(self.dialog, Some(Dialog::Controller(_))) {
            if answer == Answer::Ok {
                self.submit_controller()
            } else {
                self.dismiss_dialog()
            }?;
            return Ok(());
        }
        let Some(Dialog::Confirm(pending, _)) = self.dialog.take() else {
            return Ok(());
        };
        match answer {
            Answer::Cancel | Answer::Ok => return Ok(()),
            Answer::Save => {
                let saved = match pending {
                    Pending::Close(id) | Pending::CloseEditor(id) => {
                        self.save_document(id, false)?
                    }
                    _ => self.save_project()?,
                };
                if !saved {
                    return Ok(());
                }
            }
            Answer::Discard => {
                if let Pending::Close(id) | Pending::CloseEditor(id) = pending {
                    self.session.discard_document(id)?;
                    self.refresh_documents()?;
                }
            }
        }
        self.finish(pending)
    }

    fn perform_command(&mut self, command: Command) -> Result<(), String> {
        match command {
            Command::Text(action) => self.perform_text_action(action),
            Command::Button(index) => self.button(index),
            Command::NewProject => self.request(Pending::NewProject),
            Command::RetryReference(reference) => {
                let result = self.session.retry_project_reference(reference);
                self.refresh_documents()?;
                let id = result?;
                self.perform_command(Command::Window(id))?;
                self.status = "Project reference restored".into();
            }
            Command::NewSegment => {
                let mut suffix = 1;
                while self
                    .workspace
                    .documents
                    .iter()
                    .any(|doc| doc.name == format!("Segment{suffix}"))
                {
                    suffix += 1;
                }
                self.begin_input(InputKind::Segment, &format!("Segment{suffix}"));
            }
            Command::NewDls => self.begin_input(InputKind::Dls, "Collection1"),
            Command::NewStyle => self.begin_input(InputKind::Style, "Style1"),
            Command::NewChordMap => self.begin_input(InputKind::ChordMap, "ChordMap1"),
            Command::NewScript => self.begin_input(InputKind::Script, "Script1"),
            Command::NewExtension(kind) => {
                self.begin_input(InputKind::Extension(kind), &format!("{}1", kind.label()))
            }
            Command::SaveProject => {
                self.save_project()?;
            }
            Command::SaveAs => {
                if let Some(id) = self
                    .media_document()
                    .or(self.workspace.active)
                    .or(self.workspace.tree)
                {
                    self.save_document(id, true)?;
                }
            }
            Command::CloseProject => self.request(Pending::CloseProject),
            Command::Exit => self.request(Pending::Exit),
            Command::ShowTransportOptions => {
                self.workspace.transport_options_visible = !self.workspace.transport_options_visible;
            }
            Command::DefaultAudioPathPreset(preset) => self.choose_default_audio_path(preset, None)?,
            Command::DefaultAudioPathDocument(id) => {
                self.choose_default_audio_path(self.workspace.audio_path_preset, Some(id))?;
            }
            Command::ShowProperties => {
                self.workspace.properties_visible = !self.workspace.properties_visible;
                if !self.workspace.properties_visible {
                    self.session.clear_loop_confirmation();
                    self.boundary_popup = false;
                }
                if self.workspace.properties_visible && self.curve_for_properties().is_some() {
                    self.workspace.properties_floating = true;
                }
                self.curve_options = None;
                self.load_property_field()?;
            }
            Command::FloatProperties => {
                self.workspace.properties_floating = !self.workspace.properties_floating;
                self.workspace.properties_visible = true;
                self.load_property_field()?;
            }
            Command::SelectTab(page) => {
                self.session.clear_loop_confirmation();
                self.boundary_popup = false;
                self.workspace.properties_page = page;
                self.load_property_field()?;
            }
            Command::LoopField(field) => self.select_loop_field(field)?,
            Command::LoopStep(field, up) => {
                self.edit_loop_number(field, None, if up { 1 } else { -1 })?
            }
            Command::LoopInfinite => self.toggle_loop_infinite()?,
            Command::LoopClock => self.toggle_loop_clock()?,
            Command::LoopReset => self.reset_loop()?,
            Command::StartField(field) => self.select_start_field(field)?,
            Command::StartStep(field, up) => {
                self.edit_start_field(field, None, if up { 1 } else { -1 })?
            }
            Command::ExtendPrimaryMeter | Command::UseEmbeddedAudioPath => {
                self.toggle_start_flag(command)?
            }
            Command::OpenSegmentLength => self.open_segment_length()?,
            Command::LengthMode(clock) => self.select_length_mode(clock),
            Command::LengthField(field) => self.select_length_field(field),
            Command::LengthStep(field, up) => self.step_length_field(field, up),
            Command::LengthPickup => self.toggle_length_pickup(),
            Command::BoundaryModes => self.toggle_boundary_modes()?,
            Command::BoundaryMode(choice) => self.edit_boundary(0, choice)?,
            Command::BoundaryMarker => self.toggle_boundary_marker()?,
            Command::BoundaryDefaults => {}
            Command::BoundaryValidStart(choice) => self.edit_boundary(2, choice)?,
            Command::BoundaryTiming(after_prepare) => {
                self.edit_boundary(3, u8::from(after_prepare))?
            }
            Command::BoundaryCutOff(choice) => self.edit_boundary(4, choice)?,
            Command::SelectTree(id) => {
                let now = Instant::now();
                let double = self.last_tree_click.is_some_and(|(last, at)| {
                    last == id && now.duration_since(at) < Duration::from_millis(450)
                });
                self.last_tree_click = (!double).then_some((id, now));
                if double {
                    self.perform_command(Command::Window(id))?;
                } else {
                    self.select_tree(id)?;
                }
            }
            Command::ToggleTree => self.workspace.tree_expanded = !self.workspace.tree_expanded,
            Command::Window(id) if self.extension_kind(id).is_some() => {
                let kind = self.extension_kind(id).ok_or("Choose a document")?;
                self.extension_command(ExtensionCommand::Open(
                    ExtensionAddress {
                        document: id,
                        scope: 0,
                    },
                    kind,
                ))?;
            }
            Command::Window(id) => match self.workspace.document(id).map(|doc| doc.kind) {
                Some(DocumentKind::Dls) => self.open_dls_editor(id)?,
                Some(DocumentKind::Wave) => self.wave_command(WaveCommand::Open(id))?,
                Some(DocumentKind::Style) => self.open_style(StyleSource::standalone(id))?,
                Some(DocumentKind::Script) => self.script_command(ScriptCommand::Open(id))?,
                Some(DocumentKind::ChordMap) => {
                    self.chord_map_command(ChordMapCommand::Open(id))?
                }
                _ => self.activate(Some(id))?,
            },
            Command::Close(id) => self.request(Pending::Close(id)),
            Command::Minimize(id) => {
                if let Some(win) = self.workspace.window_mut(id) {
                    win.mode = WindowMode::Minimized;
                }
                if self.workspace.active == Some(id) {
                    self.activate(self.workspace.top_window())?;
                }
            }
            Command::Maximize(id) => {
                self.activate(Some(id))?;
                if let Some(win) = self.workspace.window_mut(id) {
                    win.mode = if win.mode == WindowMode::Maximized {
                        WindowMode::Normal
                    } else {
                        WindowMode::Maximized
                    };
                }
            }
            Command::Arrange(arrangement) => {
                self.workspace.arrangement = arrangement;
                for win in &mut self.workspace.windows {
                    if win.mode != WindowMode::Minimized {
                        win.mode = WindowMode::Normal;
                    }
                }
            }
            Command::Primary(id) => self.workspace.primary = Some(id),
            Command::PlayCursor if self.playing => {
                self.perform_command(Command::StopBoundary(StopBoundary::Configured))?;
            }
            Command::PlayCursor => self.start_playback(true),
            Command::RecordMidi => self.toggle_midi_recording()?,
            Command::WaveStreaming(command) => self.wave_streaming_command(command)?,
            Command::ToggleVertical => self.set_vertical_presentation(None)?,
            Command::VerticalPlayback(page_turn) => {
                self.set_vertical_presentation(Some(page_turn))?
            }
            Command::CycleVerticalRuler(id) => self.cycle_vertical_ruler(id)?,
            Command::ResizeVerticalColumn(..) => {}
            Command::ToggleVerticalClock(clock) => {
                if let Some(view) = self
                    .workspace
                    .active
                    .and_then(|id| self.workspace.window_mut(id))
                    .and_then(|win| win.vertical.as_mut())
                {
                    if clock {
                        view.ruler_clock = !view.ruler_clock;
                    } else {
                        view.ruler_music = !view.ruler_music;
                    }
                    view.ruler_music |= !view.ruler_clock;
                }
            }
            Command::Panic => {
                self.session.panic()?;
                self.pending_start = None;
                self.pending_stop = None;
            }
            Command::StopBoundary(boundary) => {
                if self.playing {
                    self.session.stop_at_boundary(
                        boundary,
                        boundary == StopBoundary::Configured && !self.modifiers.control_key(),
                    )?;
                    self.pending_stop = Some(boundary);
                    self.status = boundary.label().into();
                }
            }
            Command::FollowTransport => {
                self.workspace.hold_edit_cursor = !self.workspace.hold_edit_cursor;
            }
            Command::ShowSecondaries => {
                self.workspace.secondary_visible = !self.workspace.secondary_visible;
            }
            Command::FloatSecondaries => {
                self.workspace.secondary_floating = !self.workspace.secondary_floating;
            }
            Command::DockSecondaries => self.workspace.secondary_floating = false,
            Command::SecondaryCount => {
                self.begin_input(
                    InputKind::SecondaryCount,
                    &self.workspace.secondary_count().to_string(),
                );
            }
            Command::ScrollSecondaries(delta) => self.scroll_secondaries(delta),
            Command::SecondaryTarget(slot, target) => {
                let row = self.workspace.secondary_rows.entry(slot).or_default();
                row.target = target;
                row.motif = None;
            }
            Command::SecondaryMotif(slot, owner, pattern) => {
                let motif = self
                    .session
                    .style_patterns(StyleSource::standalone(owner))?
                    .into_iter()
                    .find(|item| item.motif && item.index == pattern)
                    .ok_or("The selected Motif is no longer available")?;
                let row = self.workspace.secondary_rows.entry(slot).or_default();
                row.target = Some(owner);
                row.motif = Some(motif.name().into_owned());
            }
            Command::SecondaryBoundary(slot, boundary) => {
                Self::set_audition_boundary(
                    &mut self
                        .workspace
                        .secondary_rows
                        .entry(slot)
                        .or_default()
                        .options,
                    boundary,
                );
            }
            Command::SecondaryAudition(slot) => self.open_secondary_audition(slot),
            Command::AuditionModes
            | Command::AuditionMode(_)
            | Command::AuditionMarker
            | Command::AuditionControlling
            | Command::AuditionEntry(_)
            | Command::AuditionCutOff(_)
            | Command::AuditionPrepare(_) => self.edit_audition(command),
            Command::PlaySecondary(row) => self.play_secondary_row(row)?,
            Command::StopSecondary(row) => {
                if let Some(slot) = self.secondary_engine_slot(row) {
                    self.session
                        .stop_secondary(slot, self.modifiers.control_key())?;
                }
            }
            Command::ShowTransition => self.show_transition(),
            Command::TransitionOptions(field) => self.toggle_transition_options(field),
            Command::ChooseTransition(field, index) => self.choose_transition(field, index),
            Command::ShowCaptures => {
                self.workspace.capture_visible = !self.workspace.capture_visible
            }
            Command::ChooseCapture(kind) => self.choose_capture(kind),
            Command::ToggleCapture(kind) => self.toggle_capture(kind)?,
            Command::CancelCapture(kind) => self.end_capture(kind, true)?,
            Command::OpenAudioRange => self.open_audio_range(),
            Command::AudioRangeField(field) => self.select_audio_range_field(field),
            Command::AudioRangeRates => self.toggle_audio_range_rates(),
            Command::ChooseAudioRate(rate) => self.choose_audio_rate(rate),
            Command::CancelAudioExport => self.session.cancel_audio_export()?,
            Command::AddSequencePart => {
                if let Some(window) = self
                    .workspace
                    .active
                    .and_then(|id| self.workspace.window(id))
                {
                    let groups = window.part().map_or(1, |part| part.groups.max(1));
                    self.begin_input(
                        InputKind::SequencePart(groups),
                        &self.next_pchannel(groups, 1),
                    );
                }
            }
            Command::SelectPart(id, part) => self.select_part(id, part)?,
            Command::TogglePart(id, part) => {
                if self.workspace.active != Some(id) {
                    self.activate(Some(id))?;
                }
                if self
                    .active_window()
                    .is_some_and(|win| win.is_part_expanded(part))
                {
                    if let Some(win) = self.active_window_mut() {
                        win.set_part_expanded(part, false);
                    }
                } else {
                    self.select_part(id, part)?;
                }
            }
            Command::ToggleCc(id) => self.toggle_cc(id)?,
            Command::AddController => self.open_controller_form(),
            Command::ControllerPopup => self.toggle_controller_popup(),
            Command::ChooseController(choice) => self.choose_controller(choice),
            Command::ScrollControllers(delta) => self.scroll_controller_choices(delta),
            Command::ArmCurve(controller) => {
                self.armed_curve = Some(controller);
                self.focus(TIMELINE);
                self.status = "Draw Curve".into();
            }
            Command::CurveTab(reset) => {
                self.curve_reset_tab = reset;
                self.curve_field = None;
                self.curve_options = None;
            }
            Command::CurveField(field) => self.select_curve_field(field)?,
            Command::CurveStep(field, up) => {
                if let Some(curve) = self.curve_for_properties() {
                    let before = self.curve_field_value(&curve, field)?;
                    self.edit_curve_number(
                        curve,
                        field,
                        &before.to_string(),
                        if up { 1 } else { -1 },
                    )?;
                    self.load_property_field()?;
                }
            }
            Command::CurveOptions(source) => {
                self.curve_options = (self.curve_options != Some(source)).then_some(source);
            }
            Command::CurveShape(shape) => {
                self.update_selected_curve(|curve| curve.shape = shape)?
            }
            Command::CurveValueSource(current) => self.update_selected_curve(|curve| {
                curve.flags = (curve.flags & !2) | (u8::from(current) << 1);
            })?,
            Command::FlipCurve(horizontal) => self.update_selected_curve(|curve| {
                if horizontal {
                    if curve.shape != 1 {
                        std::mem::swap(&mut curve.start, &mut curve.end);
                        if matches!(curve.shape, 2 | 3) {
                            curve.shape = 5 - curve.shape;
                        }
                    }
                } else {
                    let (min, max) = curve.controller.range();
                    curve.start = (min + max - i32::from(curve.start)) as i16;
                    curve.end = (min + max - i32::from(curve.end)) as i16;
                }
            })?,
            Command::CurveReset => {
                let length = self.session.length();
                self.update_selected_curve(|curve| {
                    curve.flags ^= 1;
                    curve.reset = 0;
                    curve.reset_length = if curve.flags & 1 != 0 { length } else { 0 };
                })?;
            }
            Command::InsertNote => self.insert_note(true)?,
            Command::SelectSnap(snap) => {
                if let Some(window) = self.active_window_mut() {
                    window.snap = snap;
                    self.status = format!("Snap: {}", snap.label());
                }
            }
            Command::SelectAllNotes => {
                if let Some(spot) = self.selected_echo_lane() {
                    self.param_command(ParamCommand::SelectEchoCurves(spot))?;
                } else {
                    let selected: Vec<_> = self.notes.iter().map(|note| note.index).collect();
                    self.replace_note_selection(selected);
                }
            }
            Command::CopyNotes(cut) => {
                if let Some((part, selection)) = self.sequence_note_selection() {
                    self.session.copy_sequence_notes(part, &selection, cut)?;
                    if cut {
                        self.replace_note_selection([]);
                        self.reload()?;
                    }
                    self.status = if cut { "Cut Sequence" } else { "Copy Sequence" }.into();
                }
            }
            Command::DeleteNotes => {
                if let Some((part, selection)) = self.sequence_note_selection() {
                    self.session.delete_sequence_notes(part, &selection)?;
                    self.replace_note_selection([]);
                    self.reload()?;
                    self.status = "Delete Sequence".into();
                }
            }
            Command::QuantizeToSnap => {
                if let Some((part, mut selection)) = self.sequence_note_selection()
                    && let Some(snap) = self.active_window().map(|window| window.snap)
                {
                    self.session
                        .quantize_sequence_notes(part, snap, &mut selection)?;
                    self.replace_note_selection(selection);
                    self.reload()?;
                    self.status = "Quantize to Snap".into();
                }
            }
            Command::OpenNoteBatch(velocity) => self.open_note_batch(velocity),
            Command::OpenBand(id, address, channel) => {
                self.open_band_child(id, address, channel)?
            }
            Command::BandEvent(id, address) => self.choose_band_event(id, address)?,
            Command::LocateBand(id, address) => self.locate_band(id, address)?,
            Command::CloseBand => self.close_band_child(),
            Command::BandRow(channel) => self.select_band_row(channel),
            Command::BandMix(channel) => self.select_band_row(channel),
            Command::BandKeys(enabled) => self.edit_band_keys(enabled)?,
            Command::BandPatchChoice(patch) => self.edit_band_patch(patch)?,
            Command::ChooseDls => self.open_dls_choice()?,
            Command::DlsCollections => self.toggle_dls_collections(),
            Command::DlsCollection(id) => self.select_dls_collection(id)?,
            Command::DlsInstrument(index) => self.choose_dls_instrument(index),
            Command::OpenDls(id) => self.open_dls_editor(id)?,
            Command::CloseDls => self.close_dls_editor()?,
            Command::DlsDesignerInstrument(index) => self.select_dls_designer_instrument(index)?,
            Command::DlsRegion(index) => self.select_dls_region(index),
            Command::DlsRangeField(field) => self.select_dls_range_field(field),
            Command::DlsPreview => self.audition_dls_key(None)?,
            Command::DlsKey(key) => self.audition_dls_key(Some(key))?,
            Command::DlsStop => self.session.stop_audition()?,
            Command::DlsRate(rate) => self.change_dls_rate(rate)?,
            Command::DlsImportWave(id) => self.import_dls_wave(id)?,
            Command::DlsAddInstrument(id, from_tree) => self.add_dls_instrument(id, from_tree)?,
            Command::DlsWave(wave) => self.select_dls_wave(wave),
            Command::DlsEditRegions(operation) => self.edit_dls_regions(operation)?,
            Command::Wave(command) => self.wave_command(command)?,
            Command::WaveTrack(command) => self.wave_track_command(command)?,
            Command::WaveProperty(command) => self.wave_property_command(command)?,
            Command::Style(command) => self.style_command(command)?,
            Command::NoteColour(command) => self.note_colour_command(command)?,
            Command::Player(command) => self.player_command(command)?,
            Command::Plugin(command) => self.plugin_command(command)?,
            Command::MeterStatus(command) => self.meter_command(command)?,
            Command::Performance(command) => self.performance_command(command)?,
            Command::Help(command) => self.help_command(command),
            Command::Application(command) => self.application_command(command)?,
            Command::Harmony(command) => self.harmony_command(command)?,
            Command::ChordMap(command) => self.chord_map_command(command)?,
            Command::Timed(command) => self.timed_command(command)?,
            Command::Parameter(command) => self.param_command(command)?,
            Command::Extension(command) => self.extension_command(command)?,
            Command::AudioPath(command) => self.audio_path_command(command)?,
            Command::Script(command) => self.script_command(command)?,
            Command::SelectWaveCaptureSource(file_output) => self.file_output_capture = file_output,
            Command::EditBandChannels => self.open_band_channels(),
            Command::BandChannelInput => self.focus_band_channel_input(),
            Command::BandChannelAdd => self.add_band_channel(),
            Command::BandChannelRemove => self.remove_band_channel(),
            Command::BandChannelSelect(channel) => self.select_band_channel_input(channel),
            Command::NoteBatchField(field) => self.select_note_batch_field(field),
            Command::NoteBatchStep(field, up) => self.step_note_batch_field(field, up),
            Command::NoteBatchTarget(target) => self.edit_note_batch(|form| form.target = target),
            Command::NoteBatchChange(duration) => self.edit_note_batch(|form| {
                let selected = if duration {
                    &mut form.durations
                } else {
                    &mut form.starts
                };
                *selected = !*selected;
            }),
            Command::NoteBatchLimit(value) => self.edit_note_batch(|form| form.limit = value),
            Command::NoteBatchPercent(value) => self.edit_note_batch(|form| form.percent = value),
            Command::NoteBatchDivisions => self.toggle_note_batch_divisions(),
            Command::NoteBatchDivision(value) => self.choose_note_batch_division(value),
            Command::PasteNotes(overwrite) => {
                if self.session.clipboard_can_paste()
                    && let Some(part) = self.active_window().and_then(|win| win.part())
                {
                    let selection = self.session.paste_sequence(part, self.cursor, overwrite)?;
                    self.replace_note_selection(selection);
                    self.reload()?;
                    self.status = if overwrite {
                        "Overwrite Sequence"
                    } else {
                        "Insert Sequence"
                    }
                    .into();
                }
            }
            Command::OpenTempo(id, track, index) => self.open_tempo(id, track, index)?,
            Command::TempoField(field) => self.select_tempo_field(field),
            Command::OpenMeter(id, track, index) => self.open_meter(id, track, index)?,
            Command::MeterField(field) => self.select_meter_field(field),
            Command::MeterOptions(options) => {
                if let Some(Dialog::Meter(form)) = &mut self.dialog {
                    form.values[form.field] = self.editor.text().to_string();
                    form.options = (form.options != Some(options)).then_some(options);
                    let list_field = if options == MeterOptions::Beat { 1 } else { 2 };
                    if let Ok(value) = form.values[list_field].parse() {
                        self.chrome_focus = Some(Command::MeterOption(value));
                    }
                }
            }
            Command::MeterOption(value) => {
                if let Some(Dialog::Meter(form)) = &mut self.dialog
                    && let Some(options) = form.options.take()
                {
                    let field = if options == MeterOptions::Beat { 1 } else { 2 };
                    form.values[field] = value.to_string();
                    if field == form.field {
                        self.editor.set_text(&form.values[field]);
                    }
                    self.select_meter_field(if field == 2 { 2 } else { 0 });
                }
            }
            Command::MeterStep(up) => {
                self.select_meter_field(0);
                let value = self.editor.text().to_string().parse::<i32>().unwrap_or(4);
                let value = value.saturating_add(if up { 1 } else { -1 }).clamp(1, 255);
                self.editor.set_text(&value.to_string());
                self.editor
                    .driver(&mut self.fonts, &mut self.layouts)
                    .select_all();
            }
            Command::AddTracks if self.has_document => {
                self.dialog = Some(Dialog::Tracks {
                    chosen: TRACK_CHOICES[FIRST_AVAILABLE_TRACK].1,
                    anchor: FIRST_AVAILABLE_TRACK,
                });
                self.focus_chrome(Command::TrackChoice(FIRST_AVAILABLE_TRACK));
            }
            Command::AddTracks => {}
            Command::TrackChoice(index) => self.choose_track(
                index,
                self.modifiers.shift_key(),
                self.modifiers.super_key() || self.modifiers.control_key(),
            ),
            Command::Zoom(zoom) => {
                let factor = if zoom == Zoom::In { 1.25 } else { 0.8 };
                if self.zoom_vertical(factor) {
                    return Ok(());
                }
                let maximum = self.horizontal_scroll().maximum;
                let keep_right = maximum > 0.0 && self.start_tick + 1.0 >= maximum;
                self.pixels_per_beat = (self.pixels_per_beat * factor).clamp(12.0, 240.0);
                if keep_right {
                    self.start_tick = self.session.length() as f64;
                }
                self.clamp_scroll();
            }
            Command::ZoomKeyboard(id, zoom) => {
                if self.workspace.active != Some(id) {
                    self.activate(Some(id))?;
                }
                if let Some(win) = self.active_window_mut() {
                    win.zoom_pitch(zoom == Zoom::In);
                }
            }
            Command::Answer(answer) => self.answer(answer)?,
            Command::Menu(_) | Command::Submenu(_) => {
                unreachable!("menus have a separate input path")
            }
        }
        Ok(())
    }

    pub(super) fn begin_input(&mut self, kind: InputKind, name: &str) {
        self.dialog = Some(Dialog::Input(kind));
        self.cancel_composition();
        self.editor.set_text(name);
        self.focus(NAME);
        self.editor
            .driver(&mut self.fonts, &mut self.layouts)
            .select_all();
    }

    pub(super) fn select_part(&mut self, id: DocumentId, part: SequencePart) -> Result<(), String> {
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        if let Some(win) = self.workspace.window_mut(id) {
            let next = Some((part.track, part.channel));
            win.selected_wave = None;
            win.selected_wave_part = None;
            if win.parts.len() > 1 {
                win.set_part_expanded(part, true);
            }
            if win.selected_part != next {
                win.selected_notes.clear();
                win.selected_part = next;
            }
        }
        self.selected_curve = None;
        self.curve_field = None;
        self.curve_options = None;
        self.cursor_pitch = if part.channel % 16 == 9 { 36 } else { 60 };
        self.focus(TIMELINE);
        self.reload()
    }

    pub(super) fn insert_note(&mut self, advance: bool) -> Result<(), String> {
        let Some((part, snap)) = self
            .active_window()
            .and_then(|win| win.part().map(|part| (part, win.snap)))
        else {
            return Ok(());
        };
        let (next, index) =
            self.session
                .insert_sequence_note(part, self.cursor, self.cursor_pitch, snap)?;
        self.replace_note_selection([index]);
        if advance {
            self.cursor = next.min(self.session.length().saturating_sub(1));
        }
        self.reload()
    }

    pub(super) fn replace_note_selection(&mut self, indices: impl IntoIterator<Item = u64>) {
        if let Some(win) = self.active_window_mut() {
            win.selected_wave = None;
            win.selected_wave_part = None;
            win.selected_notes.clear();
            win.selected_notes.extend(indices);
        }
    }

    fn sequence_note_selection(&self) -> Option<(SequencePart, Vec<u64>)> {
        let win = self.active_window()?;
        let part = win.part()?;
        (!win.selected_notes.is_empty())
            .then(|| (part, win.selected_notes.iter().copied().collect()))
    }

    pub(super) fn choose_track(&mut self, index: usize, extend: bool, toggle: bool) {
        let Some(Dialog::Tracks { chosen, anchor }) = &mut self.dialog else {
            return;
        };
        let choice = TRACK_CHOICES[index].1;
        if choice == 0 {
            return;
        }
        if extend {
            let start = (*anchor).min(index);
            let end = (*anchor).max(index);
            *chosen = TRACK_CHOICES[start..=end]
                .iter()
                .fold(0, |mask, &(_, bit)| mask | bit);
        } else {
            *chosen = if toggle { *chosen ^ choice } else { choice };
            *anchor = index;
        }
        self.focus_chrome(Command::TrackChoice(index));
    }

    fn open_tempo(&mut self, id: DocumentId, track: u64, index: i64) -> Result<(), String> {
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        let index = if index < 0 {
            let event = self.session.insert_tempo(track, self.cursor)?;
            self.reload()?;
            event
        } else {
            index
        };
        let entry = self
            .active_window()
            .and_then(|win| {
                win.tempo
                    .iter()
                    .find(|event| event.track == track && event.index == index)
            })
            .copied()
            .ok_or("The Tempo event is no longer available")?;
        self.dialog = Some(Dialog::Tempo(TempoForm {
            entry,
            values: [
                entry.bpm.to_string(),
                entry.measure.to_string(),
                entry.beat.to_string(),
                entry.tick.to_string(),
            ],
            field: 0,
            error: None,
        }));
        self.editor.set_text(&entry.bpm.to_string());
        self.focus(NAME);
        self.editor
            .driver(&mut self.fonts, &mut self.layouts)
            .select_all();
        Ok(())
    }

    pub(super) fn select_tempo_field(&mut self, index: usize) {
        let Some(Dialog::Tempo(form)) = &mut self.dialog else {
            return;
        };
        form.values[form.field] = self.editor.text().to_string();
        form.field = index;
        self.editor.set_text(&form.values[index]);
        self.focus(NAME);
        self.editor
            .driver(&mut self.fonts, &mut self.layouts)
            .select_all();
    }

    fn submit_tempo(&mut self) -> Result<(), String> {
        let Some(Dialog::Tempo(form)) = &mut self.dialog else {
            return Ok(());
        };
        form.values[form.field] = self.editor.text().to_string();
        let [bpm, measure, beat, tick] = &form.values;
        let result = match (bpm.parse(), measure.parse(), beat.parse(), tick.parse()) {
            (Ok(bpm @ 1.0..=1000.0), Ok(measure), Ok(beat), Ok(tick)) => {
                let event = TempoEntry {
                    bpm,
                    measure,
                    beat,
                    tick,
                    ..form.entry
                };
                self.session.edit_tempo(event)
            }
            _ => Err("Enter a Tempo from 1 to 1000 and a valid position".into()),
        };
        if let Err(error) = result {
            form.error = Some(error);
            self.focus(NAME);
            return Ok(());
        }
        self.dismiss_dialog()?;
        self.reload()?;
        self.status = "Tempo updated".into();
        Ok(())
    }

    fn open_meter(&mut self, id: DocumentId, track: u64, index: i64) -> Result<(), String> {
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        let index = if index < 0 {
            let event = self.session.insert_meter(track, self.cursor)?;
            self.reload()?;
            event
        } else {
            index
        };
        let entry = self
            .active_window()
            .and_then(|win| {
                win.meter
                    .iter()
                    .find(|event| event.track == track && event.index == index)
            })
            .copied()
            .ok_or("The Time Signature is no longer available")?;
        self.dialog = Some(Dialog::Meter(MeterForm {
            entry,
            values: [
                entry.beats.to_string(),
                entry.denominator.to_string(),
                entry.grids.to_string(),
                entry.measure.to_string(),
            ],
            field: 0,
            options: None,
            error: None,
        }));
        self.editor.set_text(&entry.beats.to_string());
        self.focus(NAME);
        self.editor
            .driver(&mut self.fonts, &mut self.layouts)
            .select_all();
        Ok(())
    }

    pub(super) fn select_meter_field(&mut self, index: usize) {
        let Some(Dialog::Meter(form)) = &mut self.dialog else {
            return;
        };
        form.values[form.field] = self.editor.text().to_string();
        form.field = index;
        form.options = None;
        self.editor.set_text(&form.values[index]);
        self.focus(NAME);
        self.editor
            .driver(&mut self.fonts, &mut self.layouts)
            .select_all();
    }

    fn submit_meter(&mut self) -> Result<(), String> {
        let Some(Dialog::Meter(form)) = &mut self.dialog else {
            return Ok(());
        };
        form.values[form.field] = self.editor.text().to_string();
        let [beats, denominator, grids, measure] = &form.values;
        let result = match (
            beats.parse(),
            denominator.parse(),
            grids.parse(),
            measure.parse(),
        ) {
            (Ok(beats @ 1..=255), Ok(denominator), Ok(grids @ 1..=65535), Ok(measure)) => {
                let event = MeterEntry {
                    beats,
                    denominator,
                    grids,
                    measure,
                    ..form.entry
                };
                self.session.edit_meter(event)
            }
            _ => Err("Enter beats, beat division and measure in range".into()),
        };
        if let Err(error) = result {
            form.error = Some(error);
            self.focus(NAME);
            return Ok(());
        }
        self.dismiss_dialog()?;
        self.reload()?;
        self.status = "Time Signature updated".into();
        Ok(())
    }

    pub(super) fn move_track_choice(&mut self, up: bool) {
        let Some(Command::TrackChoice(current)) = self.chrome_focus else {
            return;
        };
        let next = if up {
            (0..current)
                .rev()
                .find(|&index| TRACK_CHOICES[index].1 != 0)
        } else {
            (current + 1..TRACK_CHOICES.len()).find(|&index| TRACK_CHOICES[index].1 != 0)
        };
        if let Some(index) = next {
            self.choose_track(index, self.modifiers.shift_key(), false);
        }
    }

    pub(super) fn submit_input(&mut self, kind: InputKind) -> Result<(), String> {
        if let InputKind::SecondaryCount = kind {
            let text = self.editor.text().to_string();
            let Ok(count @ 1..=workspace::SECONDARY_MAX_ROWS) = text.trim().parse::<usize>() else {
                self.status = "Enter a slot count from 1 to 99".into();
                return Ok(());
            };
            self.workspace.secondary_count = Some(count);
            self.scroll_secondaries(0);
            return self.dismiss_dialog();
        }
        if let InputKind::OutputChannel(channel) = kind {
            let text = self.editor.text().to_string();
            let name = text.trim();
            if name.is_empty() {
                self.workspace.output_names.remove(&channel);
            } else {
                self.workspace.output_names.insert(channel, name.into());
            }
            self.dismiss_dialog()?;
            self.persist_workspace()?;
            self.status = "PChannel name updated".into();
            return Ok(());
        }
        if let InputKind::SequencePart(groups) = kind {
            let (Some(channel), _) = self.sequence_channel(groups) else {
                return Ok(());
            };
            let part = self.session.add_sequence_part(groups, channel - 1)?;
            if let Some(win) = self
                .workspace
                .active
                .and_then(|id| self.workspace.window_mut(id))
            {
                win.selected_part = Some((part.track, part.channel));
                win.selected_notes.clear();
            }
            self.reload()?;
            self.begin_input(kind, &self.next_pchannel(groups, channel + 1));
            return Ok(());
        }
        if let InputKind::MotifSpan(id, pattern) = kind {
            let contents = self.editor.text().to_string();
            let parts: Vec<_> = contents.split_whitespace().collect();
            if let [start, begin, end, repeats] = parts.as_slice()
                && let (Ok(start), Ok(loop_start), Ok(loop_end), Ok(repeats)) = (
                    start.parse::<i64>(),
                    begin.parse::<i64>(),
                    end.parse::<i64>(),
                    if repeats.eq_ignore_ascii_case("Infinite") {
                        Ok(u32::MAX)
                    } else {
                        repeats.parse::<u32>()
                    },
                )
            {
                let timing = crate::bridge::MotifTiming {
                    start,
                    loop_start,
                    loop_end,
                    repeats,
                    resolution: 0,
                };
                self.session.set_motif_timing(id, pattern, timing)?;
                self.dismiss_dialog()?;
                return self.refresh_documents();
            }
            self.status = "Enter three tick positions and the repeat count".into();
            return Ok(());
        }
        if let InputKind::ChordMapEdge(id, node, index, flags) = kind {
            let input = self.editor.text().to_string();
            let values: Vec<_> = input.split_whitespace().map(str::parse::<u16>).collect();
            if let [Ok(target), Ok(weight), Ok(min_beats), Ok(max_beats)] = values.as_slice() {
                let edge = crate::bridge::ChordMapEdge {
                    target: *target,
                    weight: *weight,
                    min_beats: *min_beats,
                    max_beats: *max_beats,
                    flags,
                };
                self.session.set_chord_map_edge(id, node, index, edge)?;
                self.dismiss_dialog()?;
                self.refresh_documents()?;
                return self.refresh_chord_map();
            }
            self.status = "Enter the target node, weight, minimum and maximum beats".into();
            return Ok(());
        }
        if let InputKind::ChordMapSignpost(id, node) = kind {
            let input = self.editor.text().to_string();
            let mut parts = input.split_whitespace();
            let mask = parts.next().map(str::to_ascii_uppercase).and_then(|label| {
                harmony::SIGNPOST_BITS
                    .iter()
                    .find(|(_, item)| *item == label)
                    .map(|(bit, _)| *bit)
            });
            let cadence = parts.next().map(str::parse::<u16>).transpose();
            if let (Some(mask), Ok(cadence)) = (mask, cadence)
                && parts.next().is_none()
            {
                self.session
                    .add_chord_map_signpost(id, node, mask, cadence)?;
                self.dismiss_dialog()?;
                self.status = "Add ChordMap Signpost".into();
                return self.refresh_documents();
            }
            self.status = "Choose group A–F or 1–7 and an optional cadence node".into();
            return Ok(());
        }
        if let InputKind::HarmonySeed(spot, style) = kind {
            let contents = self.editor.text().to_string();
            let text = contents.trim();
            let numeric = text.parse::<u32>().ok();
            if numeric.is_none() && !(style && text.eq_ignore_ascii_case("auto")) {
                self.status = "Enter a seed from 0 to 4294967295".into();
                return Ok(());
            }
            self.dismiss_dialog()?;
            if style {
                self.session
                    .set_style_track_seed(spot.id, spot.track.index, numeric)?;
            } else {
                self.session.compose_chords(
                    spot.id,
                    spot.track.index,
                    numeric.unwrap_or_default(),
                )?;
            }
            return self.reload();
        }
        if let InputKind::StyleGroove(source, pattern) = kind {
            let input = self.editor.text().to_string();
            let values: Vec<_> = input.split_whitespace().map(str::parse::<u32>).collect();
            if let [Ok(low), Ok(high)] = values.as_slice()
                && low <= high
                && *high <= 100
            {
                self.session
                    .set_style_groove(source, pattern, [*low, *high])?;
                self.dismiss_dialog()?;
                self.refresh_documents()?;
                return self.refresh_style();
            }
            self.status = "Enter Low and High between 0 and 100".into();
            return Ok(());
        }
        if let InputKind::StyleChoices(source, pattern, part, row) = kind {
            let contents = self.editor.text().to_string();
            let Ok(choices) = u32::from_str_radix(contents.trim().trim_start_matches("0x"), 16)
            else {
                self.status = "Enter up to eight hexadecimal digits".into();
                return Ok(());
            };
            self.session
                .set_style_variation(source, pattern, part, row, choices)?;
            self.dismiss_dialog()?;
            self.refresh_documents()?;
            return self.refresh_style();
        }
        if let InputKind::WavePart(id, track) = kind {
            let Ok(channel) = self.editor.text().to_string().trim().parse::<u32>() else {
                self.status = "Enter a PChannel number".into();
                return Ok(());
            };
            if !(1..=MAX_PCHANNEL + 1).contains(&channel) {
                self.status = "PChannel is out of range".into();
                return Ok(());
            }
            self.session.add_wave_part(id, track, channel - 1)?;
            self.dismiss_dialog()?;
            return self.reload();
        }
        if let InputKind::WaveScale = kind {
            let Ok(percent) = self.editor.text().to_string().trim().parse::<u32>() else {
                self.status = "Enter a percent from 0 to 400".into();
                return Ok(());
            };
            if percent > 400 {
                self.status = "Enter a percent from 0 to 400".into();
                return Ok(());
            }
            self.dismiss_dialog()?;
            return self.scale_wave_pcm(percent);
        }
        let text = self.editor.text().to_string();
        let name = text.trim();
        if name.is_empty() {
            self.status = "Enter a name".into();
            self.focus(NAME);
            return Ok(());
        }
        match kind {
            InputKind::AudioPathField(field) => self.edit_audio_path_field(field, name),
            InputKind::Extension(kind) => {
                let id = self.session.extension_create(kind, name)?;
                self.dismiss_dialog()?;
                self.refresh_documents()?;
                self.extension_command(ExtensionCommand::Open(
                    ExtensionAddress {
                        document: id,
                        scope: 0,
                    },
                    kind,
                ))
            }
            InputKind::ExtensionField(field) => self.edit_extension_field(field, name),
            InputKind::Project => {
                self.session.new_project(name)?;
                self.dialog = None;
                self.reset_workspace(None)
            }
            InputKind::Segment => {
                let id = self.session.new_segment(name)?;
                self.dismiss_dialog()?;
                self.activate(Some(id))
            }
            InputKind::Dls => {
                let id = self.session.new_dls(name)?;
                self.dismiss_dialog()?;
                self.refresh_documents()?;
                self.open_dls_editor(id)
            }
            InputKind::Script => {
                let id = self.session.create_script(name)?;
                self.dismiss_dialog()?;
                self.refresh_documents()?;
                self.script_command(ScriptCommand::Open(id))
            }
            InputKind::ChordMap => {
                let id = self.session.create_chord_map(name)?;
                self.dismiss_dialog()?;
                self.refresh_documents()?;
                self.chord_map_command(ChordMapCommand::Open(id))
            }
            InputKind::StyleBand(id) => {
                let address = self.session.add_style_band(id, name)?;
                self.dismiss_dialog()?;
                self.refresh_documents()?;
                self.open_band_child(id, address, None)
            }
            InputKind::Style => {
                let id = self.session.create_style(name)?;
                self.dismiss_dialog()?;
                self.refresh_documents()?;
                self.open_style(StyleSource::standalone(id))
            }
            InputKind::StylePattern(source, motif) => {
                let index = self.session.add_style_pattern(source, name, motif)?;
                self.dismiss_dialog()?;
                self.refresh_documents()?;
                self.style_command(StyleCommand::Pattern(index))
            }
            InputKind::SequencePart(_)
            | InputKind::SecondaryCount
            | InputKind::OutputChannel(_)
            | InputKind::WavePart(..)
            | InputKind::StyleChoices(..)
            | InputKind::StyleGroove(..)
            | InputKind::MotifSpan(..)
            | InputKind::HarmonySeed(..)
            | InputKind::ChordMapEdge(..)
            | InputKind::ChordMapSignpost(..)
            | InputKind::WaveScale => {
                unreachable!()
            }
        }
    }

    fn pchannel_used(&self, groups: u32, number: u32) -> bool {
        self.workspace
            .active
            .and_then(|id| self.workspace.window(id))
            .is_some_and(|win| {
                win.parts
                    .iter()
                    .any(|part| part.channel == number - 1 && part.groups & groups != 0)
            })
    }

    fn next_pchannel(&self, groups: u32, from: u32) -> String {
        (from..=MAX_PCHANNEL)
            .chain(1..from)
            .find(|&number| !self.pchannel_used(groups, number))
            .map(|number| number.to_string())
            .unwrap_or_default()
    }

    pub(super) fn sequence_channel(&self, groups: u32) -> (Option<u32>, &'static str) {
        let Ok(number @ 1..=MAX_PCHANNEL) = self.editor.text().to_string().parse::<u32>() else {
            return (None, "Enter a PChannel number");
        };
        if self.pchannel_used(groups, number) {
            (None, "PChannel is used")
        } else {
            (Some(number), "PChannel is unused")
        }
    }

    pub(super) fn dismiss_dialog(&mut self) -> Result<(), String> {
        if matches!(self.dialog, Some(Dialog::ScriptSource(_))) {
            self.use_script_font(false);
        }
        let input = matches!(
            self.dialog,
            Some(
                Dialog::Input(_)
                    | Dialog::ApplicationSettings(_)
                    | Dialog::Tempo(_)
                    | Dialog::Meter(_)
                    | Dialog::Controller(_)
                    | Dialog::AudioRange(_)
                    | Dialog::SegmentLength(_)
                    | Dialog::NoteBatch(_)
                    | Dialog::BandChannels(_)
                    | Dialog::WaveProperties(_)
                    | Dialog::WaveStreaming(_)
                    | Dialog::NoteColour(_)
                    | Dialog::StylePlayer(_)
                    | Dialog::Plugins(_)
                    | Dialog::Performance(_)
                    | Dialog::Harmony(_)
                    | Dialog::Timed(_)
                    | Dialog::Parameter(_)
                    | Dialog::ParameterTrack(_)
                    | Dialog::AddParameter(_)
                    | Dialog::ContainerFiles(_)
                    | Dialog::ScriptSource(_)
            )
        );
        if input {
            self.focus(TIMELINE);
        }
        self.dialog = None;
        if input {
            self.load_property_field()?;
        }
        Ok(())
    }

    pub(super) fn command(&mut self, command: Command) {
        if let Command::Submenu(menu) = command {
            if let Some(control) = self
                .controls
                .iter()
                .find(|control| control.command == command)
            {
                self.submenu = Some((menu, control.bounds));
                self.chrome_focus = Some(command);
            }
            return;
        }
        if let Command::Menu(menu) = command {
            let was_open = self.menu.is_some_and(|(current, _)| current == menu);
            let anchor = self
                .controls
                .iter()
                .find(|control| control.command == command)
                .map_or(self.pointer, |control| {
                    Point::new(control.bounds.x0, control.bounds.y1)
                });
            self.menu = (!was_open).then_some((menu, anchor));
            self.submenu = None;
            self.chrome_focus = None;
            return;
        }
        self.menu = None;
        self.submenu = None;
        if let Err(error) = self.perform_command(command) {
            self.report(Err(error), "");
        }
    }

    pub(super) fn context_menu(&mut self) {
        if self.dialog.is_some() {
            return;
        }
        if self
            .controls
            .iter()
            .rev()
            .find(|control| control.bounds.contains(self.pointer))
            .is_some_and(|control| control.command == Command::ToggleCapture(CaptureKind::Wave))
        {
            self.menu = Some((Menu::WaveCaptureSource, self.pointer));
            self.submenu = None;
            return;
        }
        if self.wave_editor.is_some() && self.wave_canvas().contains(self.pointer) {
            self.menu = Some((Menu::Edit, self.pointer));
            self.submenu = None;
            return;
        }
        if self.dls_editor.is_some() && self.dls_editor_bounds().contains(self.pointer) {
            if let Some(index) =
                self.controls
                    .iter()
                    .rev()
                    .find_map(|control| match control.command {
                        Command::DlsRegion(index) if control.bounds.contains(self.pointer) => {
                            Some(index)
                        }
                        _ => None,
                    })
            {
                self.select_dls_region(index);
            }
            self.menu = Some((Menu::DlsRegionActions, self.pointer));
            self.submenu = None;
            return;
        }
        if self.audio_path_context() {
            return;
        }
        if ((self.style_editor.is_some()
            || self.chord_map.is_some()
            || self.script_editor.is_some()
            || self.extension_editor.is_some())
            && self.style_editor_bounds().contains(self.pointer))
            || (self.band_child.is_some() && self.band_child_bounds().contains(self.pointer))
        {
            return;
        }
        if let Some(reference) = self.controls.iter().find_map(|control| {
            if let Command::RetryReference(reference) = control.command
                && control.bounds.contains(self.pointer)
            {
                Some(reference)
            } else {
                None
            }
        }) {
            self.menu = Some((Menu::ReferenceIssue(reference), self.pointer));
            self.submenu = None;
            return;
        }
        if let Some(id) = self.controls.iter().find_map(|control| {
            if let Command::SelectTree(id) = control.command
                && control.enabled
                && control.bounds.contains(self.pointer)
            {
                Some(id)
            } else {
                None
            }
        }) {
            if let Err(error) = self.select_tree(id) {
                self.report(Err(error), "");
                return;
            }
            self.menu = Some((Menu::Tree(id), self.pointer));
            self.submenu = None;
        } else if let Some((id, frame)) = self
            .workspace
            .window_rects(self.sections.workspace)
            .into_iter()
            .rev()
            .find(|(id, frame)| {
                frame.contains(self.pointer)
                    && self
                        .workspace
                        .window(*id)
                        .is_some_and(|win| win.mode != WindowMode::Minimized)
            })
        {
            if self.workspace.active != Some(id)
                && let Err(error) = self.activate(Some(id))
            {
                self.report(Err(error), "");
                return;
            }
            if self.vertical_active() {
                if let Err(error) = self.context_vertical(id) {
                    self.report(Err(error), "");
                }
                return;
            }
            if let Some(part) = self.other_part_at_pointer(id, frame)
                && let Err(error) = self.select_part(id, part)
            {
                self.report(Err(error), "");
                return;
            }
            self.set_timeline_frame(id, frame);
            if self.wave_context(id, frame) {
                return;
            }
            self.select_wave_event(id, None);
            if self.harmony_context(id, frame)
                || self.timed_context(id, frame)
                || self.parameter_context(id, frame)
            {
                return;
            }
            let timing_menu = self.workspace.window(id).and_then(|win| {
                win.tempo_rows(frame)
                    .find(|(_, row)| row.contains(self.pointer))
                    .map(|(track, _)| Menu::Tempo(id, track.track))
                    .or_else(|| {
                        win.meter_rows(frame)
                            .find(|(_, row)| row.contains(self.pointer))
                            .map(|(track, _)| Menu::Meter(id, track.track))
                    })
            });
            if let Some(menu) = timing_menu {
                self.cursor = self.tick_at_pointer(self.sections.timeline.x0);
                self.menu = Some((menu, self.pointer));
                self.submenu = None;
                return;
            }
            let cc_menu = self
                .workspace
                .window(id)
                .and_then(|win| win.cc_layout(frame))
                .and_then(|cc| {
                    if cc.summary.contains(self.pointer) {
                        Some(Menu::Cc(None))
                    } else {
                        cc.rows()
                            .find(|(_, row)| row.contains(self.pointer))
                            .map(|(controller, _)| Menu::Cc(Some(controller)))
                    }
                });
            if let Some(menu) = cc_menu {
                self.cursor = self.tick_at_pointer(self.sections.timeline.x0);
                self.menu = Some((menu, self.pointer));
                self.submenu = None;
                return;
            }
            if self.sections.timeline.contains(self.pointer) {
                self.position_editor_at_pointer();
                match self.note_at_pointer() {
                    Some(note)
                        if !self
                            .active_window()
                            .is_some_and(|window| window.selected_notes.contains(&note.index)) =>
                    {
                        self.replace_note_selection([note.index]);
                    }
                    None => self.replace_note_selection([]),
                    Some(_) => {}
                }
            }
            self.menu = Some((Menu::Timeline, self.pointer));
            self.submenu = None;
        }
    }

    pub(super) fn button_enabled(&self, index: usize) -> bool {
        let active = self
            .media_document()
            .or(self.workspace.active)
            .and_then(|id| self.workspace.document(id));
        match index {
            0 => true,
            1 => active.is_some() || self.workspace.tree.is_some(),
            2 => active.is_some_and(|doc| doc.can_undo),
            3 => active.is_some_and(|doc| doc.can_redo),
            4 => self.workspace.primary.is_some(),
            5 => self.playing || self.has_secondaries(),
            6 => !self.playing && !self.has_secondaries() && !self.has_captures(),
            _ => false,
        }
    }

    pub(super) fn menu_items(&self, menu: Menu) -> Vec<(Command, String, bool)> {
        let mut items = Vec::new();
        let mut add =
            |command, label: &str, enabled| items.push((command, label.to_owned(), enabled));
        let open = self.workspace.project_name.is_some();
        let selected = self
            .active_window()
            .is_some_and(|win| !win.selected_notes.is_empty());
        let can_paste = self.active_window().and_then(|win| win.part()).is_some()
            && self.session.clipboard_can_paste();
        match menu {
            Menu::File => {
                add(Command::NewProject, "New Project…", true);
                add(Command::NewSegment, "New Segment", open);
                add(Command::NewDls, "New DLS Collection…", open);
                add(Command::NewStyle, "New Style…", open);
                add(Command::NewChordMap, "New ChordMap…", open);
                add(Command::NewScript, "New Script…", open);
                add(
                    Command::NewExtension(ExtensionKind::Container),
                    "New Container…",
                    open,
                );
                add(
                    Command::NewExtension(ExtensionKind::ToolGraph),
                    "New ToolGraph…",
                    open,
                );
                add(
                    Command::NewExtension(ExtensionKind::AudioPath),
                    "New AudioPath…",
                    open,
                );
                add(
                    Command::Player(PlayerCommand::Open),
                    "StylePlayer…",
                    self.workspace
                        .documents
                        .iter()
                        .any(|doc| doc.kind == DocumentKind::Style),
                );
                add(Command::Wave(WaveCommand::Import), "Import Wave…", open);
                add(Command::Button(0), "Open…", true);
                add(Command::Button(1), "Save", self.button_enabled(1));
                add(
                    Command::SaveAs,
                    "Save As…",
                    self.media_document().is_none() && self.button_enabled(1),
                );
                add(Command::SaveProject, "Save Project", open);
                add(
                    Command::OpenAudioRange,
                    "Export Audio…",
                    self.workspace.active.is_some() && self.audio_export.is_none(),
                );
                if self.band_child.is_some() {
                    add(Command::CloseBand, "Close", true);
                } else if self.script_editor.is_some() {
                    add(Command::Script(ScriptCommand::Close), "Close", true);
                } else if self.chord_map.is_some() {
                    add(Command::ChordMap(ChordMapCommand::Close), "Close", true);
                } else if self.style_editor.is_some() {
                    add(Command::Style(StyleCommand::Close), "Close", true);
                } else if self.wave_editor.is_some() {
                    add(Command::Wave(WaveCommand::Close), "Close", true);
                } else if self.dls_editor.is_some() {
                    add(Command::CloseDls, "Close", true);
                } else if let Some(id) = self.workspace.active {
                    add(Command::Close(id), "Close", true);
                }
                add(Command::CloseProject, "Close Project", open);
                add(Command::Exit, "Exit", true);
            }
            Menu::Edit => {
                add(Command::Button(2), "Undo", self.button_enabled(2));
                add(Command::Button(3), "Redo", self.button_enabled(3));
                if self.wave_editor.is_some() {
                    for edit in [
                        PcmCommand::Cut,
                        PcmCommand::Copy,
                        PcmCommand::Paste,
                        PcmCommand::Delete,
                    ] {
                        add(
                            Command::Wave(WaveCommand::Pcm(edit)),
                            edit.label(),
                            self.wave_pcm_enabled(edit),
                        );
                    }
                    add(Command::Wave(WaveCommand::SelectAll), "Select All", true);
                    if let Some(editor) = &self.wave_editor {
                        let standalone = editor.source.pool.is_none();
                        let has_loop = standalone && editor.info.loop_length != 0;
                        add(Command::Wave(WaveCommand::SnapToZero), "Snap To Zero", true);
                        add(
                            Command::Wave(WaveCommand::SetLoop),
                            "Set Loop From Selection",
                            standalone && !editor.selection.is_empty(),
                        );
                        add(
                            Command::Wave(WaveCommand::BestLoopEnd),
                            "Find Best Loop End From Selection",
                            has_loop && !editor.selection.is_empty(),
                        );
                        add(
                            Command::Wave(WaveCommand::CloneLoop),
                            "Clone Loop",
                            has_loop,
                        );
                        add(
                            Command::Wave(WaveCommand::ClearLoop),
                            "Clear Sample Loop",
                            has_loop,
                        );
                    }
                    return items;
                }
                if self.can_use_timed_clipboard() {
                    let spot = self.timed_selection.as_ref().unwrap().anchor;
                    let has_selection = !self.selected_timed_events(spot).is_empty();
                    if spot.track.kind == TimedKind::Trigger {
                        add(
                            Command::Timed(TimedCommand::CopyEvents(spot, true)),
                            "Cut",
                            has_selection,
                        );
                    }
                    add(
                        Command::Timed(TimedCommand::CopyEvents(spot, false)),
                        "Copy",
                        has_selection,
                    );
                    add(
                        Command::Submenu(Menu::PasteTimed(spot)),
                        "Paste",
                        self.timed_paste_enabled(spot),
                    );
                    add(
                        Command::Timed(TimedCommand::SelectAllEvents(spot)),
                        "Select All",
                        self.timed_row_has_events(spot),
                    );
                    return items;
                }
                add(Command::CopyNotes(true), "Cut", selected);
                add(Command::CopyNotes(false), "Copy", selected);
                add(Command::Submenu(Menu::PasteSequence), "Paste", can_paste);
                add(Command::DeleteNotes, "Delete Note(s)", selected);
                add(
                    Command::OpenNoteBatch(false),
                    "Quantize…",
                    self.active_window().and_then(|win| win.part()).is_some(),
                );
                add(Command::QuantizeToSnap, "Quantize to Snap", selected);
                add(
                    Command::OpenNoteBatch(true),
                    "Edit Velocity…",
                    self.active_window().and_then(|win| win.part()).is_some(),
                );
                add(Command::AddTracks, "Add Track(s)…", self.has_document);
                add(
                    Command::AddSequencePart,
                    "Add Sequence Part(s)…",
                    self.has_document,
                );
            }
            Menu::Timeline => {
                add(Command::CopyNotes(true), "Cut", selected);
                add(Command::CopyNotes(false), "Copy", selected);
                add(Command::Submenu(Menu::PasteSequence), "Paste", can_paste);
                add(
                    Command::SelectAllNotes,
                    "Select All",
                    !self.notes.is_empty(),
                );
                add(
                    Command::InsertNote,
                    "Insert Note",
                    self.active_window().and_then(|win| win.part()).is_some(),
                );
                add(
                    Command::AddSequencePart,
                    "Add Sequence Part(s)…",
                    self.has_document,
                );
                add(Command::DeleteNotes, "Delete Note(s)", selected);
                add(
                    Command::OpenNoteBatch(false),
                    "Quantize…",
                    self.active_window().and_then(|win| win.part()).is_some(),
                );
                add(Command::QuantizeToSnap, "Quantize to Snap", selected);
                add(
                    Command::OpenNoteBatch(true),
                    "Edit Velocity…",
                    self.active_window().and_then(|win| win.part()).is_some(),
                );
                add(Command::Submenu(Menu::Snap), "Snap To", self.has_document);
                add(Command::ShowProperties, "Properties", self.has_document);
                add(Command::AddTracks, "Add Track(s)…", self.has_document);
            }
            Menu::PasteSequence => {
                add(Command::PasteNotes(false), "Merge", can_paste);
                add(Command::PasteNotes(true), "Overwrite", can_paste);
            }
            Menu::PasteTimed(spot) => {
                let can_paste = self.timed_paste_enabled(spot);
                add(
                    Command::Timed(TimedCommand::PasteEvents(spot, false)),
                    "Merge",
                    can_paste,
                );
                add(
                    Command::Timed(TimedCommand::PasteEvents(spot, true)),
                    "Overwrite",
                    can_paste,
                );
            }
            Menu::Snap => {
                for (snap, name) in SnapMode::ALL {
                    add(Command::SelectSnap(snap), name, self.has_document);
                }
            }
            Menu::Cc(controller) => {
                add(Command::AddController, "Add New CC Track…", true);
                if let Some(controller) = controller {
                    add(Command::ArmCurve(controller), "Draw Curve", true);
                    add(
                        Command::ShowProperties,
                        "Properties       F11",
                        self.curve_for_properties().is_some(),
                    );
                }
            }
            Menu::Tempo(id, track) => {
                add(Command::OpenTempo(id, track, -1), "Insert Tempo", true);
                add(Command::AddTracks, "Add Track(s)…", true);
            }
            Menu::Meter(id, track) => {
                add(
                    Command::OpenMeter(id, track, -1),
                    "Insert Time Signature",
                    true,
                );
                add(Command::AddTracks, "Add Track(s)…", true);
            }
            Menu::Parts(id) => {
                if let Some(win) = self.workspace.window(id) {
                    for (index, &part) in win.parts.iter().enumerate() {
                        add(
                            Command::SelectPart(id, part),
                            &format!("Part {} / PChannel {}", index + 1, part.channel + 1),
                            true,
                        );
                    }
                }
            }
            Menu::PartBand(id, part) => {
                let now = self.band_cursor(id);
                if let Some(event) = self
                    .workspace
                    .window(id)
                    .and_then(|win| win.active_band(part, now))
                {
                    add(
                        Command::OpenBand(id, event.address, Some(part.channel)),
                        "Open Band Editor",
                        true,
                    );
                    add(Command::LocateBand(id, event.address), "Locate Band", true);
                } else {
                    add(
                        Command::Menu(Menu::PartBand(id, part)),
                        "Open Band Editor",
                        false,
                    );
                    add(
                        Command::Menu(Menu::PartBand(id, part)),
                        "Locate Band",
                        false,
                    );
                }
            }
            Menu::BandPatch => {
                if let Some(instrument) = self.band_child.as_ref().and_then(BandChild::instrument) {
                    if instrument.patch & 0x8000_0000 != 0 {
                        for program in band::DRUM_PATCHES {
                            let patch = 0x8000_0000 | program;
                            add(
                                Command::BandPatchChoice(patch),
                                &self.session.band_patch_name(patch),
                                true,
                            );
                        }
                    } else {
                        for (family, label) in band::GM_FAMILIES.into_iter().enumerate() {
                            add(
                                Command::Submenu(Menu::BandPrograms(family as u8)),
                                label,
                                true,
                            );
                        }
                    }
                    add(Command::ChooseDls, "Other DLS…", true);
                }
            }
            Menu::BandPrograms(family) => {
                for program in u32::from(family) * 8..(u32::from(family) + 1) * 8 {
                    add(
                        Command::BandPatchChoice(program),
                        &self.session.band_patch_name(program),
                        true,
                    );
                }
            }
            Menu::DlsInstruments => {
                if let Some(editor) = &self.dls_editor {
                    for instrument in &editor.instruments {
                        add(
                            Command::DlsDesignerInstrument(instrument.index),
                            &instrument.name,
                            true,
                        );
                    }
                }
            }
            Menu::DlsRates => {
                for (rate, label) in [
                    (0, "Internal Synth"),
                    (44100, "44.1 kHz"),
                    (48000, "48 kHz"),
                    (96000, "96 kHz"),
                ] {
                    add(Command::DlsRate(rate), label, true);
                }
            }
            Menu::DlsRegionActions => {
                if let Some(editor) = &self.dls_editor {
                    add(
                        Command::DlsEditRegions(0),
                        "Add Region",
                        editor.instrument.is_some() && editor.wave.is_some(),
                    );
                    add(
                        Command::DlsEditRegions(1),
                        "Duplicate Region",
                        editor.region.is_some(),
                    );
                    add(
                        Command::DlsEditRegions(2),
                        "Delete Region",
                        editor.region.is_some(),
                    );
                }
            }
            Menu::WaveCollections => {
                for doc in self
                    .workspace
                    .documents
                    .iter()
                    .filter(|doc| doc.kind == DocumentKind::Dls)
                {
                    add(
                        Command::Wave(WaveCommand::CopyToDls(doc.id)),
                        &doc.name,
                        true,
                    );
                }
            }
            Menu::DlsWaves => {
                if let Some(editor) = &self.dls_editor {
                    for (index, name) in editor.waves.iter().enumerate() {
                        add(Command::DlsWave(index as u64), name, true);
                    }
                }
            }
            Menu::View => {
                add(Command::ShowProperties, "Properties        F11", open);
                add(
                    Command::Submenu(Menu::Properties),
                    "Properties Window",
                    open,
                );
                add(Command::ShowSecondaries, "Secondary Segment Toolbar", open);
                add(Command::ShowTransportOptions, "Transport Options", open);
                add(Command::ShowCaptures, "Wave/MIDI Export Toolbar", open);
                add(
                    Command::Script(ScriptCommand::Messages),
                    "Message Window",
                    open,
                );
                add(
                    Command::Performance(PerformanceCommand::Open),
                    "MIDI/Performance Options…",
                    open,
                );
                add(
                    Command::MeterStatus(MeterCommand::Output),
                    "Output Status",
                    open,
                );
                add(
                    Command::MeterStatus(MeterCommand::Synth),
                    "Synth Status",
                    open,
                );
                add(
                    Command::Application(ApplicationCommand::Open),
                    "Settings...",
                    true,
                );
                add(
                    Command::RecordMidi,
                    if self.midi_recording.is_some() {
                        "Stop MIDI Recording"
                    } else {
                        "Record MIDI"
                    },
                    self.can_record_midi(),
                );
                add(
                    Command::Panic,
                    "Panic (All Notes Off)",
                    self.playing || self.has_secondaries(),
                );
                if self.application.vertical {
                    add(
                        Command::ToggleVertical,
                        "Vertical Segment (Experimental)",
                        self.active_window().is_some(),
                    );
                    if let Some(id) = self.workspace.active.filter(|_| {
                        self.active_window()
                            .is_some_and(|win| !win.pattern_tracks.is_empty())
                    }) {
                        add(
                            Command::Submenu(Menu::EmbeddedPatterns(id)),
                            "Patterns…",
                            true,
                        );
                    }
                }
            }
            Menu::VerticalPlayback => {
                for page_turn in [false, true] {
                    add(
                        Command::VerticalPlayback(page_turn),
                        self.application_text(vertical::playback_label(page_turn)),
                        self.vertical_active(),
                    );
                }
            }
            Menu::VerticalRuler => {
                add(Command::ToggleVerticalClock(false), "Music Time", true);
                add(Command::ToggleVerticalClock(true), "Clock Time", true);
            }
            Menu::WaveStreaming(option) => {
                for (index, label) in option.labels().into_iter().enumerate() {
                    add(
                        Command::WaveStreaming(WaveStreamingCommand::Select(option, index == 1)),
                        label,
                        true,
                    );
                }
            }
            Menu::Performance(choice) => {
                if let Some(Dialog::Performance(form)) = &self.dialog {
                    for (index, (label, enabled)) in form.entries(choice).into_iter().enumerate() {
                        add(
                            Command::Performance(PerformanceCommand::Select(choice, index)),
                            &label,
                            enabled,
                        );
                    }
                }
            }
            Menu::Properties => {
                add(
                    Command::FloatProperties,
                    if self.workspace.properties_floating {
                        "Dock Properties"
                    } else {
                        "Float Properties"
                    },
                    open,
                );
            }
            Menu::AddIns => {
                add(
                    Command::Script(ScriptCommand::Messages),
                    "Message Window",
                    open,
                );
                add(
                    Command::Player(PlayerCommand::Open),
                    "StylePlayer…",
                    self.workspace
                        .documents
                        .iter()
                        .any(|doc| doc.kind == DocumentKind::Style),
                );
                add(
                    Command::Plugin(PluginCommand::Open),
                    "Plug-in Instruments…",
                    open,
                );
            }
            Menu::Help => add(Command::Help(HelpCommand::Open), "Help Topics", true),
            Menu::PatternDisplays => {
                if let Some(editor) = self
                    .style_editor
                    .as_ref()
                    .filter(|editor| editor.source.embedded())
                {
                    for index in 0..editor.displays.len() {
                        add(
                            Command::Style(StyleCommand::Display(index)),
                            &format!("Display {}", index + 1),
                            true,
                        );
                    }
                    if !editor.displays.is_empty() {
                        add(
                            Command::Style(StyleCommand::AddDisplay),
                            "Add Pattern Part Display",
                            true,
                        );
                        add(
                            Command::Style(StyleCommand::RemoveDisplay),
                            if editor.displays.len() > 1 {
                                "Delete Pattern Part Display"
                            } else {
                                "Delete Pattern Part"
                            },
                            true,
                        );
                    }
                }
            }
            Menu::NoteColours => {
                for (selected, label) in [
                    (false, "Unselected Note Color…"),
                    (true, "Selected Note Color…"),
                ] {
                    add(
                        Command::NoteColour(ColourCommand::Open(selected)),
                        label,
                        self.style_editor
                            .as_ref()
                            .and_then(StyleEditor::part)
                            .is_some(),
                    );
                }
            }
            Menu::StylePlayerWindow => {
                add(
                    Command::Player(PlayerCommand::Cancel),
                    "Close StylePlayer",
                    true,
                );
                add(
                    Command::Player(PlayerCommand::About),
                    "About StylePlayer…",
                    true,
                );
            }
            Menu::Window => {
                let enabled = !self.workspace.windows.is_empty();
                add(Command::Arrange(Arrangement::Cascade), "Cascade", enabled);
                add(
                    Command::Arrange(Arrangement::Horizontal),
                    "Tile Horizontally",
                    enabled,
                );
                add(
                    Command::Arrange(Arrangement::Vertical),
                    "Tile Vertically",
                    enabled,
                );
                for win in &self.workspace.windows {
                    add(
                        Command::Window(win.id),
                        self.workspace.name(Some(win.id)),
                        true,
                    );
                }
            }
            Menu::Transport => {
                for doc in self.workspace.documents.iter().filter(|doc| doc.segment) {
                    add(Command::Primary(doc.id), &doc.label(), true);
                }
            }
            Menu::DefaultAudioPath => {
                for doc in self.workspace.documents.iter().filter(|doc| doc.kind == DocumentKind::AudioPath) {
                    add(Command::DefaultAudioPathDocument(doc.id), &Self::project_audio_path_label(doc), true);
                }
                for preset in AudioPathPreset::ALL {
                    add(Command::DefaultAudioPathPreset(preset), self.application_text(preset.label()), true);
                }
            }
            Menu::SecondaryTarget(slot) => {
                add(Command::SecondaryTarget(slot, None), "(None)", true);
                for doc in self.workspace.documents.iter().filter(|doc| doc.segment) {
                    add(
                        Command::SecondaryTarget(slot, Some(doc.id)),
                        &doc.label(),
                        true,
                    );
                }
                for doc in self
                    .workspace
                    .documents
                    .iter()
                    .filter(|doc| doc.kind == DocumentKind::Style)
                {
                    if let Ok(patterns) =
                        self.session.style_patterns(StyleSource::standalone(doc.id))
                    {
                        for pattern in patterns.iter().filter(|pattern| pattern.motif) {
                            add(
                                Command::SecondaryMotif(slot, doc.id, pattern.index),
                                &format!("{}: {}", doc.name, pattern.name()),
                                true,
                            );
                        }
                    }
                }
            }
            Menu::SecondaryBoundary(slot) => {
                for boundary in SecondaryBoundary::ALL {
                    add(
                        Command::SecondaryBoundary(slot, boundary),
                        boundary.label(),
                        true,
                    );
                }
            }
            Menu::WaveCaptureSource => {
                let idle = self.captures[CaptureKind::Wave as usize].phase == CapturePhase::Idle;
                add(Command::SelectWaveCaptureSource(false), "Mix", idle);
                add(
                    Command::SelectWaveCaptureSource(true),
                    "FileOutput Buffers",
                    idle,
                );
            }
            Menu::TimedLane(spot) => {
                let empty = spot.event == u64::MAX;
                if timed_tracks::follows_beat(spot.track.kind) {
                    let can_copy = !empty || !self.selected_timed_events(spot).is_empty();
                    if spot.track.kind == TimedKind::Trigger {
                        add(
                            Command::Timed(TimedCommand::CopyEvents(spot, true)),
                            "Cut",
                            can_copy,
                        );
                    }
                    add(
                        Command::Timed(TimedCommand::CopyEvents(spot, false)),
                        "Copy",
                        can_copy,
                    );
                    add(
                        Command::Submenu(Menu::PasteTimed(spot)),
                        "Paste",
                        self.timed_paste_enabled(spot),
                    );
                    add(
                        Command::Timed(TimedCommand::SelectAllEvents(spot)),
                        "Select All",
                        self.timed_row_has_events(spot),
                    );
                }
                add(
                    Command::Timed(TimedCommand::Edit(spot)),
                    if empty { "Insert…" } else { "Properties…" },
                    true,
                );
                if !empty {
                    add(Command::Timed(TimedCommand::Delete(spot)), "Delete", true);
                }
                let cycle = match spot.track.kind {
                    TimedKind::Lyric => Some(("Cycle Lyrics", !empty)),
                    TimedKind::Trigger => Some(("Cycle Items", self.timed_overlaps(spot))),
                    TimedKind::Script => Some(("Cycle Routines", self.timed_overlaps(spot))),
                    _ => None,
                };
                if let Some((label, enabled)) = cycle {
                    add(Command::Timed(TimedCommand::Cycle(spot)), label, enabled);
                }
                if spot.track.kind == TimedKind::Marker {
                    add(
                        Command::Submenu(Menu::MarkerRange(spot, true)),
                        "Mark Measure",
                        true,
                    );
                    add(
                        Command::Submenu(Menu::MarkerRange(spot, false)),
                        "Unmark Measure",
                        true,
                    );
                }
            }
            Menu::MarkerRange(spot, mark) => {
                for (pulse, label) in ["Grids", "Beats", "Measures"].into_iter().enumerate() {
                    add(
                        Command::Timed(TimedCommand::Mark(spot, pulse as u8, mark)),
                        label,
                        true,
                    );
                }
            }
            Menu::TimedOptions(choice) => match choice {
                TimedChoice::Command | TimedChoice::Repeat => {
                    let names = if choice == TimedChoice::Command {
                        &timed_tracks::COMMAND_LABELS
                    } else {
                        &timed_tracks::REPEAT_LABELS
                    };
                    for (index, label) in names.iter().enumerate() {
                        add(
                            Command::Timed(TimedCommand::Choose(choice, index as u32)),
                            label,
                            true,
                        );
                    }
                }
                TimedChoice::Timing => {
                    for (bits, label) in [
                        (8, "Before Time Stamp"),
                        (16, "At Time Stamp"),
                        (32, "At Queue Time"),
                    ] {
                        add(
                            Command::Timed(TimedCommand::Choose(choice, bits)),
                            label,
                            true,
                        );
                    }
                }
                TimedChoice::Marker => {
                    add(
                        Command::Timed(TimedCommand::Choose(choice, 0)),
                        "Play Marker",
                        true,
                    );
                    add(
                        Command::Timed(TimedCommand::Choose(choice, 1)),
                        "Enter Switch Point",
                        true,
                    );
                }
                TimedChoice::Reference => {
                    if let Some(Dialog::Timed(form)) = &self.dialog {
                        add(Command::Timed(TimedCommand::Reference(0)), "<None>", true);
                        for doc in self.workspace.documents.iter().filter(|doc| {
                            doc.kind == form.reference_kind() && doc.id != form.spot.id
                        }) {
                            add(
                                Command::Timed(TimedCommand::Reference(doc.id)),
                                &doc.name,
                                true,
                            );
                        }
                    }
                }
                TimedChoice::Routine => {
                    if let Some(Dialog::Timed(form)) = &self.dialog {
                        for (index, name) in self.timed_routines(form).iter().enumerate() {
                            add(
                                Command::Timed(TimedCommand::Choose(choice, index as u32)),
                                name,
                                true,
                            );
                        }
                    }
                }
                _ => {
                    for &(value, label) in choice.options() {
                        let enabled = !matches!(
                            &self.dialog,
                            Some(Dialog::Timed(form)) if choice == TimedChoice::Boundary && value == 0x100 && form.value.fields[0] & 0x80 != 0
                        );
                        add(
                            Command::Timed(TimedCommand::Choose(choice, value)),
                            label,
                            enabled,
                        );
                    }
                }
            },
            Menu::Parameter(spot) => return self.parameter_menu(spot),
            Menu::ParameterChoice(choice) => return self.parameter_targets_menu(choice),
            Menu::ParameterStartMode => {
                for (flags, label) in parameters::PARAM_START_MODES.into_iter().enumerate() {
                    add(Command::Parameter(ParamCommand::StartMode(flags as u32)), label, true);
                }
            }
            Menu::ParameterShape => {
                if let Some(Dialog::Parameter(form)) = &self.dialog {
                    for (shape, label) in parameters::PARAM_SHAPES {
                        add(
                            Command::Parameter(ParamCommand::Shape(shape)),
                            form.shape_label(shape, label),
                            form.supports_shape(shape),
                        );
                    }
                }
            }
            Menu::HarmonyLane(spot) => {
                let empty = spot.event == u64::MAX;
                if matches!(spot.track.kind, HarmonyKind::Map | HarmonyKind::Style) {
                    add(
                        Command::Harmony(HarmonyCommand::Edit(spot)),
                        "Assign Source…",
                        true,
                    );
                    if empty {
                        add(
                            Command::Harmony(HarmonyCommand::Assign(spot, 0)),
                            "Insert Empty Reference",
                            true,
                        );
                    }
                } else {
                    add(
                        Command::Harmony(HarmonyCommand::Edit(spot)),
                        if empty { "Insert…" } else { "Properties…" },
                        true,
                    );
                }
                if spot.track.kind == HarmonyKind::Signpost {
                    add(
                        Command::Harmony(HarmonyCommand::Compose(spot)),
                        "Compose Chords…",
                        true,
                    );
                }
                if spot.track.kind == HarmonyKind::Style {
                    add(
                        Command::Harmony(HarmonyCommand::Seed(spot)),
                        "Style Track Seed…",
                        true,
                    );
                }
                if !empty {
                    add(
                        Command::Harmony(HarmonyCommand::Delete(spot)),
                        "Delete",
                        true,
                    );
                }
            }
            Menu::HarmonySources(spot) => {
                let kind = if spot.track.kind == HarmonyKind::Map {
                    DocumentKind::ChordMap
                } else {
                    DocumentKind::Style
                };
                for doc in self
                    .workspace
                    .documents
                    .iter()
                    .filter(|doc| doc.kind == kind)
                {
                    add(
                        Command::Harmony(HarmonyCommand::Assign(spot, doc.id)),
                        &doc.name,
                        true,
                    );
                }
            }
            Menu::StyleBands(default) => {
                if let Some(editor) = &self.style_editor {
                    let id = editor.source.document;
                    if !default {
                        add(Command::Style(StyleCommand::NewBand), "New Band…", true);
                        let motif = BandAddress {
                            track: editor.pattern,
                            event: 0,
                            scope: 2,
                        };
                        if editor
                            .patterns
                            .iter()
                            .any(|row| row.index == editor.pattern && row.motif)
                            && let Ok(name) = self.session.band_name(id, motif)
                        {
                            add(
                                Command::Style(StyleCommand::EditBand(motif)),
                                &format!("Motif Band: {name}"),
                                true,
                            );
                        }
                    }
                    if let Ok(bands) = self.session.style_bands(id) {
                        for band in bands {
                            let command = if default {
                                StyleCommand::DefaultBand(band.index)
                            } else {
                                StyleCommand::EditBand(BandAddress {
                                    track: 0,
                                    event: band.index,
                                    scope: 1,
                                })
                            };
                            add(Command::Style(command), &band.name(), true);
                        }
                    }
                }
            }
            Menu::MotifBoundaries => {
                for (mode, label) in ["Immediate", "Grid", "Beat", "Bar", "Segment End"]
                    .into_iter()
                    .enumerate()
                {
                    add(
                        Command::Style(StyleCommand::MotifBoundary(mode as u8)),
                        label,
                        true,
                    );
                }
            }
            Menu::ChordPalette => {
                for (pitch, label) in harmony::CHORD_PITCHES.iter().enumerate() {
                    add(
                        Command::ChordMap(ChordMapCommand::Add(pitch as u16)),
                        label,
                        true,
                    );
                }
            }
            Menu::ChordRoot(scale) => {
                for (pitch, label) in harmony::CHORD_PITCHES.iter().enumerate() {
                    add(
                        Command::Harmony(HarmonyCommand::Root(scale, pitch as u8)),
                        label,
                        true,
                    );
                }
            }
            Menu::Player(choice) => {
                if let Some(Dialog::StylePlayer(form)) = &self.dialog {
                    match choice {
                        PlayerChoice::Style | PlayerChoice::ChordMap | PlayerChoice::Harmony => {
                            let kind = match choice {
                                PlayerChoice::Style => DocumentKind::Style,
                                PlayerChoice::ChordMap => DocumentKind::ChordMap,
                                _ => DocumentKind::Segment,
                            };
                            if kind != DocumentKind::Style {
                                add(
                                    Command::Player(PlayerCommand::Choose(choice, 0)),
                                    "None",
                                    true,
                                );
                            }
                            for doc in
                                self.workspace.documents.iter().filter(|doc| {
                                    doc.kind == kind && doc.id != form.settings.output
                                })
                            {
                                add(
                                    Command::Player(PlayerCommand::Choose(choice, doc.id)),
                                    &doc.name,
                                    true,
                                );
                            }
                        }
                        PlayerChoice::Band => {
                            add(
                                Command::Player(PlayerCommand::Choose(choice, u64::MAX)),
                                "Default Band",
                                true,
                            );
                            for band in &form.bands {
                                add(
                                    Command::Player(PlayerCommand::Choose(choice, band.index)),
                                    &band.name(),
                                    true,
                                );
                            }
                        }
                        PlayerChoice::Motif => {
                            add(
                                Command::Player(PlayerCommand::Choose(choice, u64::MAX)),
                                "None",
                                true,
                            );
                            for motif in &form.motifs {
                                add(
                                    Command::Player(PlayerCommand::Choose(choice, motif.index)),
                                    &motif.name(),
                                    true,
                                );
                            }
                        }
                        PlayerChoice::Shape | PlayerChoice::Activity => {
                            let names: &[&str] = if choice == PlayerChoice::Shape {
                                &style_player::SHAPES
                            } else {
                                &style_player::ACTIVITIES
                            };
                            for (index, label) in names.iter().enumerate() {
                                add(
                                    Command::Player(PlayerCommand::Choose(choice, index as u64)),
                                    label,
                                    true,
                                );
                            }
                        }
                        PlayerChoice::Variation => {
                            add(
                                Command::Player(PlayerCommand::Choose(choice, 0)),
                                "Auto",
                                true,
                            );
                            for first in [1, 9, 17, 25] {
                                add(
                                    Command::Submenu(Menu::PlayerVariations(first)),
                                    &format!("Variation {first}–{}", first + 7),
                                    true,
                                );
                            }
                        }
                    }
                }
            }
            Menu::PlayerVariations(first) => {
                for bit in first..first + 8 {
                    add(
                        Command::Player(PlayerCommand::Choose(
                            PlayerChoice::Variation,
                            u64::from(bit),
                        )),
                        &format!("Variation {bit}"),
                        true,
                    );
                }
            }
            Menu::StyleNoteVariations => {
                for first in [0, 8, 16, 24] {
                    add(
                        Command::Submenu(Menu::StyleNoteVariationRange(first)),
                        &format!("Variation {}–{}", first + 1, first + 8),
                        true,
                    );
                }
            }
            Menu::StyleNoteVariationRange(first) => {
                if let Some(note) = self.style_editor.as_ref().and_then(StyleEditor::note) {
                    for bit in first..first + 8 {
                        let flag = 1 << bit;
                        add(
                            Command::Style(StyleCommand::ToggleNoteVariation(bit)),
                            &format!("Variation {}", bit + 1),
                            note.variations != flag,
                        );
                    }
                }
            }
            Menu::EmbeddedPatterns(id) => {
                if let Ok(tracks) = self.session.style_tracks(id) {
                    for (index, track) in tracks.into_iter().enumerate() {
                        add(
                            Command::Style(StyleCommand::Open(StyleSource {
                                document: id,
                                embedded_track: track,
                            })),
                            &format!("Pattern Track {}", index + 1),
                            true,
                        );
                    }
                }
            }
            Menu::WaveSources => {
                for doc in self
                    .workspace
                    .documents
                    .iter()
                    .filter(|doc| doc.kind == DocumentKind::Wave)
                {
                    add(
                        Command::WaveProperty(WavePropertyCommand::Source(doc.id)),
                        &doc.name,
                        true,
                    );
                }
            }
            Menu::WaveVariations => {
                add(
                    Command::WaveTrack(WaveTrackCommand::Variation(0)),
                    "Auto",
                    true,
                );
                for first in [1, 9, 17, 25] {
                    add(
                        Command::Submenu(Menu::WaveVariationRange(first)),
                        &format!("Variation {first}–{}", first + 7),
                        true,
                    );
                }
            }
            Menu::WaveVariationRange(first) => {
                for number in first..first + 8 {
                    add(
                        Command::WaveTrack(WaveTrackCommand::Variation(number)),
                        &format!("Variation {number}"),
                        true,
                    );
                }
            }
            Menu::WavePartVariations(id, address) => {
                if let Some(part) = self.workspace.window(id).and_then(|win| win.wave_part(address)) {
                    add(
                        Command::WaveTrack(WaveTrackCommand::SetVisible(id, address, part.variations)),
                        "Show All Variations",
                        part.visible_variations != part.variations,
                    );
                    add(
                        Command::WaveTrack(WaveTrackCommand::SetVisible(id, address, 0)),
                        "Hide All Variations",
                        part.visible_variations != 0,
                    );
                    for first in [0, 8, 16, 24] {
                        add(
                            Command::Submenu(Menu::WavePartVariationRange(id, address, first)),
                            &format!("Variation {}–{}", first + 1, first + 8),
                            part.variations & (0xff << first) != 0,
                        );
                    }
                }
            }
            Menu::WavePartVariationRange(id, address, first) => {
                if let Some(part) = self.workspace.window(id).and_then(|win| win.wave_part(address)) {
                    for bit in first..first + 8 {
                        add(
                            Command::WaveTrack(WaveTrackCommand::ToggleVisible(id, address, bit)),
                            &format!("Variation {}", bit + 1),
                            part.variations & (1 << bit) != 0,
                        );
                    }
                }
            }
            Menu::WaveLane(id, part, layer) => {
                let selected = self.workspace.window(id).and_then(|win| win.selected_wave);
                let visible = self.workspace.window(id).and_then(|win| win.wave_part(part))
                    .is_some_and(|part| part.visible_variations != 0);
                add(
                    Command::WaveTrack(WaveTrackCommand::PlaceTree(id, part, layer)),
                    "Insert Selected Wave",
                    visible && self.tree_wave().is_some(),
                );
                add(
                    Command::Submenu(Menu::WavePartVariations(id, part)),
                    "Wave Part Variations",
                    true,
                );
                add(
                    Command::WaveTrack(WaveTrackCommand::AddLayer(id, part, layer)),
                    "Insert Layer",
                    true,
                );
                add(
                    Command::WaveTrack(WaveTrackCommand::AddPart(id, part.track)),
                    "Add Wave Part(s)…",
                    true,
                );
                if let Some(address) = selected {
                    add(
                        Command::WaveProperty(WavePropertyCommand::Open(id, address)),
                        "Properties…",
                        true,
                    );
                    add(
                        Command::WaveTrack(WaveTrackCommand::Delete(id, address)),
                        "Delete Wave",
                        true,
                    );
                }
            }
            Menu::EmbeddedExtensions(id) => {
                let address = ExtensionAddress {
                    document: id,
                    scope: 1,
                };
                let kind = self.workspace.document(id).map(|doc| doc.kind);
                for (object, eligible) in [
                    (
                        ExtensionKind::AudioPath,
                        kind == Some(DocumentKind::Segment),
                    ),
                    (
                        ExtensionKind::Container,
                        matches!(kind, Some(DocumentKind::Segment | DocumentKind::Script)),
                    ),
                    (
                        ExtensionKind::ToolGraph,
                        matches!(kind, Some(DocumentKind::Segment | DocumentKind::AudioPath)),
                    ),
                ] {
                    if !eligible {
                        continue;
                    }
                    if self.session.extension_exists(address, object) {
                        add(
                            Command::Extension(ExtensionCommand::Open(address, object)),
                            object.label(),
                            true,
                        );
                    } else {
                        add(
                            Command::Extension(ExtensionCommand::Embed(address, object, 0)),
                            &format!("New {}", object.label()),
                            true,
                        );
                    }
                }
            }
            Menu::AudioPathAddBuffer
            | Menu::AudioPathBuffer(_)
            | Menu::AudioPathRoute(..)
            | Menu::AudioPathEffect(..) => {
                return self.audio_path_menu(menu);
            }
            Menu::ReferenceIssue(reference) => {
                add(Command::RetryReference(reference), "Retry Reference", true);
                if let Some(row) = self
                    .workspace
                    .unavailable
                    .iter()
                    .find(|row| row.reference == reference)
                {
                    add(Command::RetryReference(reference), &row.issue, false);
                }
            }
            Menu::Tree(id) => {
                if self
                    .workspace
                    .document(id)
                    .is_some_and(|doc| doc.kind == DocumentKind::Dls)
                {
                    add(Command::OpenDls(id), "Open", true);
                    add(Command::DlsImportWave(id), "Insert Wave…", true);
                    add(
                        Command::DlsAddInstrument(id, true),
                        "Insert Instrument",
                        true,
                    );
                } else if self
                    .workspace
                    .document(id)
                    .is_some_and(|doc| doc.kind == DocumentKind::Wave)
                {
                    add(Command::Wave(WaveCommand::Open(id)), "Open", true);
                    add(
                        Command::WaveTrack(WaveTrackCommand::PlaceAtCursor(id)),
                        "Insert in Primary",
                        self.workspace.primary.is_some(),
                    );
                } else {
                    add(Command::Window(id), "Open", true);
                    if matches!(
                        self.workspace.document(id).map(|doc| doc.kind),
                        Some(
                            DocumentKind::Segment | DocumentKind::Script | DocumentKind::AudioPath
                        )
                    ) {
                        add(
                            Command::Submenu(Menu::EmbeddedExtensions(id)),
                            "Embedded Objects",
                            true,
                        );
                    }
                    if let Some(kind) = self.extension_kind(id) {
                        if let Some(primary) = self.workspace.primary {
                            let dest = ExtensionAddress {
                                document: primary,
                                scope: 1,
                            };
                            add(
                                Command::Extension(ExtensionCommand::Embed(dest, kind, id)),
                                "Assign to Primary",
                                true,
                            );
                        }
                    }
                    if matches!(
                        self.workspace.document(id).map(|doc| doc.kind),
                        Some(
                            DocumentKind::Segment
                                | DocumentKind::Script
                                | DocumentKind::ToolGraph
                                | DocumentKind::Container
                        )
                    ) {
                        add(
                            Command::Extension(ExtensionCommand::Export(id)),
                            "Export Runtime…",
                            true,
                        );
                    }
                    if self.workspace.document(id).is_some_and(|doc| doc.segment)
                        && self
                            .session
                            .style_tracks(id)
                            .is_ok_and(|tracks| !tracks.is_empty())
                    {
                        add(
                            Command::Submenu(Menu::EmbeddedPatterns(id)),
                            "Patterns",
                            true,
                        );
                    }
                    add(Command::ShowProperties, "Properties", true);
                    add(
                        Command::Submenu(Menu::Properties),
                        "Properties Window",
                        true,
                    );
                    add(
                        Command::Primary(id),
                        "Select as Primary",
                        self.workspace.document(id).is_some_and(|doc| doc.segment),
                    );
                }
            }
        }
        items
    }

    pub(super) fn clamp_scroll(&mut self) {
        let extent =
            self.sections.timeline.width().max(0.0) * QUARTER as f64 / self.pixels_per_beat;
        self.start_tick = self
            .start_tick
            .clamp(0.0, (self.session.length() as f64 - extent).max(0.0));
    }

    fn persist_workspace(&mut self) -> Result<(), String> {
        if self.workspace_suspended && self.workspace.project_path.is_none() {
            return Ok(());
        }
        self.remember_timeline();
        self.remember_palette_position();
        self.remember_secondary_window_position();
        let size = self
            .window
            .inner_size()
            .to_logical::<f64>(self.window.scale_factor());
        self.workspace.write_settings(size.width, size.height)
    }

    pub(super) fn restore_workspace(&mut self) -> Result<(), String> {
        let Some(saved) = workspace::Settings::read()? else {
            return Ok(());
        };
        if saved.project.as_os_str().is_empty() {
            return Ok(());
        }
        self.session.open_project(&saved.project)?;
        self.reset_workspace(Some(saved.project))?;
        self.workspace.arrangement = saved.arrangement;
        self.workspace.tree_expanded = saved.tree_expanded;
        self.workspace.properties_visible = saved.properties_visible;
        self.workspace.properties_floating = saved.properties_floating;
        self.workspace.properties_position = saved.properties_position;
        self.workspace.properties_page = saved.properties_page;
        self.workspace.hold_edit_cursor = saved.hold_edit_cursor;
        self.workspace.secondary_visible = saved.secondary_visible;
        self.workspace.secondary_count = saved.secondary_count;
        self.workspace.secondary_floating = saved.secondary_floating;
        self.workspace.secondary_position = saved.secondary_position;
        self.workspace.capture_visible = saved.capture_visible;
        self.workspace.output_names = saved.output_names;
        self.workspace.output_meters_visible = saved.output_meters_visible;
        self.workspace.synth_meter_visible = saved.synth_meter_visible;
        if let Some(preferences) = saved.performance {
            self.apply_performance_preferences(preferences, false)?;
        }
        self.workspace.note_batches = saved.note_batches;
        self.workspace.dls_audition_rate = saved.dls_audition_rate;
        self.workspace.wave_unsnapped = saved.wave_unsnapped;
        for (slot, row) in saved.secondaries {
            let target = row.path.as_deref().and_then(|path| {
                self.workspace
                    .documents
                    .iter()
                    .find(|doc| {
                        doc.path == path
                            && if row.motif.is_some() {
                                doc.kind == DocumentKind::Style
                            } else {
                                doc.segment
                            }
                    })
                    .map(|doc| doc.id)
            });
            self.workspace.secondary_rows.insert(
                slot,
                workspace::SecondaryRow {
                    target,
                    options: row.options,
                    motif: row.motif,
                },
            );
        }
        for state in saved.windows {
            let Some(id) = self.id_for_path(&state.path) else {
                continue;
            };
            self.activate(Some(id))?;
            self.start_tick = state.start_tick;
            self.pixels_per_beat = state.pixels_per_beat;
            self.cursor = state
                .cursor
                .clamp(0, self.session.length().saturating_sub(1).max(0));
            self.remember_timeline();
            if let Some(win) = self.workspace.window_mut(id) {
                win.mode = state.mode;
                win.vertical = saved.vertical_views.get(&state.path).copied();
                if let Some(widths) = saved.vertical_column_widths.get(&state.path) {
                    win.vertical_column_widths.clone_from(widths);
                }
                if state.selected_part.is_some_and(|key| {
                    win.parts
                        .iter()
                        .any(|part| key == (part.track, part.channel))
                }) {
                    win.selected_part = state.selected_part;
                }
                win.pitch_scroll = state.pitch_scroll;
                if let Some(scales) = saved.pitch_scales.get(&state.path) {
                    win.pitch_scales.clone_from(scales);
                }
                win.expanded_parts = saved.expanded_parts.get(&state.path).cloned();
                if let Some(controllers) = saved.expanded_cc.get(&state.path) {
                    win.expanded_cc.clone_from(controllers);
                }
                win.snap = saved
                    .snap_modes
                    .get(&state.path)
                    .copied()
                    .unwrap_or_default();
            }
            if self.application.vertical && saved.vertical_views.contains_key(&state.path) {
                self.reload()?;
            }
        }
        let active = saved
            .active
            .as_deref()
            .and_then(|path| self.id_for_path(path));
        self.activate(active.or_else(|| self.workspace.top_window()))?;
        if let Some(tree) = saved
            .tree
            .as_deref()
            .and_then(|path| self.id_for_path(path))
        {
            self.select_tree(tree)?;
        }
        self.workspace.primary = saved
            .primary
            .as_deref()
            .and_then(|path| self.id_for_path(path))
            .or(self.workspace.primary);
        self.status = "Workspace restored".into();
        Ok(())
    }

    fn id_for_path(&self, path: &std::path::Path) -> Option<DocumentId> {
        self.workspace
            .documents
            .iter()
            .find(|doc| doc.segment && doc.path == path)
            .map(|doc| doc.id)
    }
}
