use super::*;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(usize)]
pub(super) enum CaptureKind {
    Wave,
    Midi,
}

impl CaptureKind {
    pub(super) const ALL: [Self; 2] = [Self::Wave, Self::Midi];

    pub(super) fn name(self) -> &'static str {
        if self == Self::Wave { "WAV" } else { "MIDI" }
    }

    fn extension(self) -> &'static str {
        if self == Self::Wave { "wav" } else { "mid" }
    }

    pub(super) fn action(self, phase: CapturePhase) -> &'static str {
        match (self, phase) {
            (Self::Wave, CapturePhase::Recording) => "Stop WAV Capture",
            (Self::Midi, CapturePhase::Armed) => "Cancel MIDI Wait",
            (Self::Midi, CapturePhase::Recording) => "Stop MIDI Capture",
            (Self::Wave, CapturePhase::Finalizing) => "Finalizing WAV…",
            (Self::Midi, CapturePhase::Finalizing) => "Finalizing MIDI…",
            (Self::Wave, _) => "Start WAV Capture",
            (Self::Midi, _) => "Arm MIDI Capture",
        }
    }
}

#[derive(Default)]
pub(super) struct CaptureState {
    pub(super) destination: Option<PathBuf>,
    pub(super) phase: CapturePhase,
}

pub(super) const RANGE_FIELDS: [&str; 2] = ["Start (ticks)", "End (exclusive ticks)"];
pub(super) const RANGE_RATES: [u32; 3] = [44100, 48000, 96000];

pub(super) struct AudioRangeForm {
    document: DocumentId,
    pub(super) values: [String; 2],
    pub(super) field: usize,
    pub(super) error: Option<String>,
    pub(super) rate: u32,
    pub(super) popup: bool,
}

pub(super) struct RangeExport {
    destination: PathBuf,
    pub(super) phase: AudioExportPhase,
    pub(super) fraction: f64,
}

impl Views {
    pub(super) fn has_captures(&self) -> bool {
        self.captures
            .iter()
            .any(|take| take.phase != CapturePhase::Idle)
    }

    pub(super) fn choose_capture(&mut self, kind: CaptureKind) {
        let mut dialog = rfd::FileDialog::new()
            .set_parent(&*self.window)
            .add_filter(kind.name(), &[kind.extension()])
            .set_file_name("Performance");
        let directory = self.captures[kind as usize]
            .destination
            .as_deref()
            .or(self.workspace.project_path.as_deref())
            .and_then(std::path::Path::parent);
        if let Some(directory) = directory {
            dialog = dialog.set_directory(directory);
        }
        if let Some(mut path) = dialog.save_file() {
            if path.extension().is_none() {
                path.set_extension(kind.extension());
            }
            self.captures[kind as usize].destination = Some(path);
        }
    }

    pub(super) fn toggle_capture(&mut self, kind: CaptureKind) -> Result<(), String> {
        let index = kind as usize;
        let phase = self.captures[index].phase;
        if phase == CapturePhase::Finalizing {
            return Ok(());
        }
        if phase != CapturePhase::Idle {
            return self.end_capture(kind, phase == CapturePhase::Armed);
        }
        let Some(path) = self.captures[index].destination.clone() else {
            return Ok(());
        };
        self.prepare_audio_output()?;
        if kind == CaptureKind::Wave {
            if self.file_output_capture {
                self.session
                    .arm_file_output(self.workspace.primary, &path)?;
            } else {
                self.session.arm_wave_capture(&path)?;
            }
            self.captures[index].phase = CapturePhase::Recording;
        } else {
            self.session.arm_midi_capture(&path)?;
            self.captures[index].phase = CapturePhase::Armed;
        }
        Ok(())
    }

    pub(super) fn end_capture(&mut self, kind: CaptureKind, cancel: bool) -> Result<(), String> {
        let take = &mut self.captures[kind as usize];
        if take.phase != CapturePhase::Idle {
            self.session
                .end_capture(kind == CaptureKind::Wave, cancel)?;
            take.phase = CapturePhase::Finalizing;
        }
        Ok(())
    }

    pub(super) fn finish_captures_before(&mut self, pending: Pending) {
        for kind in CaptureKind::ALL {
            let phase = self.captures[kind as usize].phase;
            if matches!(phase, CapturePhase::Armed | CapturePhase::Recording)
                && let Err(error) = self.end_capture(kind, phase == CapturePhase::Armed)
            {
                self.report(Err(error), "");
                return;
            }
        }
        self.after_output = Some(pending);
    }

    pub(super) fn update_captures(&mut self) {
        for kind in CaptureKind::ALL {
            let take = &mut self.captures[kind as usize];
            if take.phase == CapturePhase::Idle {
                continue;
            }
            match self.session.poll_capture(kind == CaptureKind::Wave) {
                Ok(phase) if phase == take.phase => continue,
                Ok(CapturePhase::Saved) => {
                    take.phase = CapturePhase::Idle;
                    if let Some(path) = take.destination.take() {
                        self.status = format!(
                            "Captured {}",
                            path.file_name().unwrap_or_default().to_string_lossy()
                        );
                    }
                }
                Ok(CapturePhase::Cancelled) => {
                    take.phase = CapturePhase::Idle;
                    self.status = format!("{} capture cancelled", kind.name());
                }
                Ok(phase) => take.phase = phase,
                Err(error) => {
                    take.phase = CapturePhase::Idle;
                    self.after_output = None;
                    self.report(Err(error), "");
                }
            }
            self.window.request_redraw();
        }
        if !self.has_captures()
            && self.audio_export.is_none()
            && let Some(pending) = self.after_output.take()
        {
            self.request(pending);
        }
    }

    pub(super) fn open_audio_range(&mut self) {
        let Some(document) = self
            .workspace
            .active
            .filter(|_| self.audio_export.is_none())
        else {
            return;
        };
        self.dialog = Some(Dialog::AudioRange(AudioRangeForm {
            document,
            values: ["0".into(), self.session.length().to_string()],
            field: 0,
            error: None,
            rate: 48000,
            popup: false,
        }));
        self.editor.set_text("0");
        self.focus(NAME);
    }

    pub(super) fn select_audio_range_field(&mut self, field: usize) {
        if let Some(Dialog::AudioRange(form)) = &mut self.dialog {
            form.values[form.field] = self.editor.text().to_string();
            form.field = field;
            form.popup = false;
            let text = form.values[field].clone();
            self.focus(TIMELINE);
            self.editor.set_text(&text);
            self.focus(NAME);
        }
    }

    pub(super) fn toggle_audio_range_rates(&mut self) {
        if let Some(Dialog::AudioRange(form)) = &mut self.dialog {
            form.values[form.field] = self.editor.text().to_string();
            form.popup = !form.popup;
            if form.popup {
                self.chrome_focus = Some(Command::ChooseAudioRate(form.rate));
            }
        }
    }

    pub(super) fn choose_audio_rate(&mut self, rate: u32) {
        if let Some(Dialog::AudioRange(form)) = &mut self.dialog {
            form.rate = rate;
            form.popup = false;
            self.focus_chrome(Command::AudioRangeRates);
        }
    }

    pub(super) fn submit_audio_range(&mut self) -> Result<(), String> {
        let Some(Dialog::AudioRange(form)) = &mut self.dialog else {
            return Ok(());
        };
        form.values[form.field] = self.editor.text().to_string();
        let [begin, end] = form
            .values
            .each_ref()
            .map(|value| value.trim().parse::<i64>());
        let (Ok(begin), Ok(end)) = (begin, end) else {
            form.error = Some("Enter whole tick values".into());
            return Ok(());
        };
        if begin < 0 || begin >= end || end > self.session.length() {
            form.error = Some("Export range must be inside the Segment".into());
            return Ok(());
        }
        let document = form.document;
        let rate = form.rate;
        let mut dialog = rfd::FileDialog::new()
            .set_parent(&*self.window)
            .add_filter("WAV", &["wav"]);
        if let Some(directory) = self
            .workspace
            .project_path
            .as_deref()
            .and_then(std::path::Path::parent)
        {
            dialog = dialog.set_directory(directory);
        }
        let destination = dialog.save_file();
        if let Some(destination) = destination {
            if !destination
                .extension()
                .and_then(|ext| ext.to_str())
                .is_some_and(|ext| ext.eq_ignore_ascii_case("wav"))
            {
                form.error = Some("Choose a .wav destination".into());
                return Ok(());
            }
            self.session
                .begin_audio_export(document, &destination, begin, end, rate as f64)?;
            self.audio_export = Some(RangeExport {
                destination,
                phase: AudioExportPhase::Preparing,
                fraction: 0.0,
            });
            self.dismiss_dialog()?;
        }
        Ok(())
    }

    pub(super) fn update_audio_export(&mut self) {
        let Some(export) = &mut self.audio_export else {
            return;
        };
        match self.session.poll_audio_export() {
            Ok((phase, fraction)) => match phase {
                AudioExportPhase::Saved => {
                    self.status = format!(
                        "Exported {}",
                        export
                            .destination
                            .file_name()
                            .unwrap_or_default()
                            .to_string_lossy()
                    );
                    self.audio_export = None;
                }
                AudioExportPhase::Cancelled => {
                    self.status = "Audio export cancelled".into();
                    self.audio_export = None;
                }
                AudioExportPhase::Idle => self.audio_export = None,
                _ if phase == export.phase && fraction == export.fraction => return,
                _ => {
                    export.phase = phase;
                    export.fraction = fraction;
                }
            },
            Err(error) => {
                self.audio_export = None;
                self.after_output = None;
                self.report(Err(error), "");
            }
        }
        self.window.request_redraw();
    }
}
