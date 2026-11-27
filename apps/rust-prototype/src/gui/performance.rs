use super::*;
use crate::classic;
use crate::drawing::Mark;
use crate::workspace::{PerformancePreferences, Synthesizer};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum PerformanceChoice {
    Backend,
    Device,
    Input,
    Output,
    Synthesizer,
}

impl PerformanceChoice {
    fn label(self) -> &'static str {
        match self {
            Self::Backend => "Audio Backend",
            Self::Device => "Audio Output",
            Self::Input => "MIDI Input",
            Self::Output => "MIDI Output",
            Self::Synthesizer => "Default Synthesizer",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum PerformanceNumber {
    Rate,
    Frames,
    Voices,
}

impl PerformanceNumber {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Rate => "Sample Rate (Hz)",
            Self::Frames => "Buffer Frames",
            Self::Voices => "Number of Voices",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum PerformanceCommand {
    Open,
    Select(PerformanceChoice, usize),
    Edit(PerformanceNumber),
    Echo,
    Apply,
    Cancel,
}

pub(super) struct PerformanceForm {
    value: PerformancePreferences,
    devices: Vec<String>,
    inputs: Vec<String>,
    outputs: Vec<String>,
    pub(super) number: Option<PerformanceNumber>,
    error: Option<String>,
}

impl PerformanceForm {
    fn value_for(&self, number: PerformanceNumber) -> u32 {
        match number {
            PerformanceNumber::Rate => self.value.rate,
            PerformanceNumber::Frames => self.value.frames,
            PerformanceNumber::Voices => self.value.voices,
        }
    }

    fn choice_label(&self, choice: PerformanceChoice) -> String {
        match choice {
            PerformanceChoice::Backend => if self.value.cpal { "CPAL" } else { "JUCE" }.into(),
            PerformanceChoice::Device => self
                .value
                .device
                .as_deref()
                .unwrap_or("System Default")
                .into(),
            PerformanceChoice::Input => self.value.input.as_deref().unwrap_or("None").into(),
            PerformanceChoice::Output => self.value.output.as_deref().unwrap_or("None").into(),
            PerformanceChoice::Synthesizer => match &self.value.synthesizer {
                Synthesizer::BuiltIn => "Producer PCM and built-in tones".into(),
                Synthesizer::GeneralUser => "GeneralUser GS".into(),
                Synthesizer::SoundFont(path) => path
                    .file_name()
                    .unwrap_or_default()
                    .to_string_lossy()
                    .into_owned(),
            },
        }
    }

    pub(super) fn entries(&self, choice: PerformanceChoice) -> Vec<(String, bool)> {
        let list = |prompt: &str, names: &[String]| {
            std::iter::once((prompt.into(), true))
                .chain(names.iter().cloned().map(|name| (name, true)))
                .collect()
        };
        match choice {
            PerformanceChoice::Backend => list("JUCE", &["CPAL".into()]),
            PerformanceChoice::Device => list("System Default", &self.devices),
            PerformanceChoice::Input => list("None", &self.inputs),
            PerformanceChoice::Output => list("None", &self.outputs),
            PerformanceChoice::Synthesizer => [
                ("Producer PCM and built-in tones", true),
                ("Microsoft GS Wavetable Synth (Windows only)", false),
                ("Microsoft MIDI Mapper (Windows only)", false),
                ("Microsoft Synthesizer (Windows only)", false),
                ("GeneralUser GS", true),
                ("SoundFont file…", true),
            ]
            .into_iter()
            .map(|(label, enabled)| (label.into(), enabled))
            .collect(),
        }
    }

    pub(super) fn selected(&self, choice: PerformanceChoice, index: usize) -> bool {
        if choice == PerformanceChoice::Synthesizer {
            return match self.value.synthesizer {
                Synthesizer::BuiltIn => index == 0,
                Synthesizer::GeneralUser => index == 4,
                Synthesizer::SoundFont(_) => index == 5,
            };
        }
        self.entries(choice)
            .get(index)
            .is_some_and(|(label, _)| *label == self.choice_label(choice))
    }
}

impl Views {
    fn current_performance_preferences(&self) -> PerformancePreferences {
        PerformancePreferences {
            cpal: self.use_cpal,
            rate: self.requested_output_rate,
            frames: self.requested_output_frames.unwrap_or(512),
            device: self.output_device.clone(),
            output: self.midi_output.clone(),
            ..self.workspace.performance.clone().unwrap_or_default()
        }
    }

    fn performance_busy(&self) -> bool {
        self.playing
            || self.midi_recording.is_some()
            || self.has_secondaries()
            || self.has_captures()
            || self.plugins_pending
    }

    fn configure_performance_preferences(
        &mut self,
        next: &PerformancePreferences,
        activate: bool,
    ) -> Result<(), String> {
        let soundfont = match &next.synthesizer {
            Synthesizer::BuiltIn => None,
            Synthesizer::GeneralUser => {
                let exe = std::env::current_exe().map_err(|error| error.to_string())?;
                let contents = exe
                    .parent()
                    .and_then(std::path::Path::parent)
                    .ok_or("Bundle resources are unavailable")?;
                Some(contents.join("Resources/SoundFonts/GeneralUser-GS.sf2"))
            }
            Synthesizer::SoundFont(path) => Some(path.clone()),
        };
        self.session
            .configure_synthesizer(next.voices, soundfont.as_deref())?;
        self.session.configure_midi(
            next.input.as_deref(),
            next.output.as_deref(),
            next.echo,
            !activate,
        )?;
        if self.cpal.take().is_some() {
            self.session.close_external_output();
        }
        self.juce_configured = false;
        self.use_cpal = next.cpal;
        self.output_device = next.device.clone();
        self.requested_output_frames = Some(next.frames);
        self.requested_output_rate = next.rate;
        self.midi_output = next.output.clone();
        if activate {
            self.prepare_audio_output()?;
        }
        Ok(())
    }

    pub(super) fn apply_performance_preferences(
        &mut self,
        next: PerformancePreferences,
        activate: bool,
    ) -> Result<(), String> {
        let previous = self.current_performance_preferences();
        if let Err(error) = self.configure_performance_preferences(&next, activate) {
            if let Err(restore) = self.configure_performance_preferences(&previous, activate) {
                return Err(format!(
                    "{error}\nRestoring the previous audio settings failed: {restore}"
                ));
            }
            return Err(error);
        }
        self.workspace.performance = Some(next);
        Ok(())
    }

    pub(super) fn commit_performance_number(&mut self) -> bool {
        let Some(Dialog::Performance(form)) = &mut self.dialog else {
            return true;
        };
        let Some(number) = form.number else {
            return true;
        };
        let text = self.editor.text().to_string();
        let value = text.trim().parse::<u32>().ok();
        match (number, value) {
            (PerformanceNumber::Rate, Some(value @ 8000..=384000)) => form.value.rate = value,
            (PerformanceNumber::Frames, Some(value @ (0 | 16..=8192))) => form.value.frames = value,
            (PerformanceNumber::Voices, Some(value @ 1..=64)) => form.value.voices = value,
            _ => {
                form.error = Some(format!("Enter a valid {}", number.label()));
                self.focus(NAME);
                return false;
            }
        }
        form.error = None;
        form.number = None;
        self.focus(TIMELINE);
        true
    }

    pub(super) fn performance_command(
        &mut self,
        command: PerformanceCommand,
    ) -> Result<(), String> {
        match command {
            PerformanceCommand::Open => {
                self.property_focus_lost();
                self.dialog = Some(Dialog::Performance(PerformanceForm {
                    value: self.current_performance_preferences(),
                    devices: crate::device::output_devices()?,
                    inputs: self.session.midi_devices(false)?,
                    outputs: self.session.midi_devices(true)?,
                    number: None,
                    error: None,
                }));
                return Ok(());
            }
            PerformanceCommand::Cancel => return self.dismiss_dialog(),
            _ => {}
        }
        if !self.commit_performance_number() {
            return Ok(());
        }
        let busy = self.performance_busy();
        let Some(Dialog::Performance(form)) = &mut self.dialog else {
            return Ok(());
        };
        match command {
            PerformanceCommand::Select(PerformanceChoice::Backend, backend) => {
                form.value.cpal = backend != 0;
                if form.value.cpal {
                    form.value.rate = 48000;
                    if form.value.frames == 0 {
                        form.value.frames = 512;
                    }
                }
            }
            PerformanceCommand::Select(PerformanceChoice::Device, item) => {
                form.value.device = item
                    .checked_sub(1)
                    .and_then(|i| form.devices.get(i))
                    .cloned();
            }
            PerformanceCommand::Select(PerformanceChoice::Input, item) => {
                form.value.input = item
                    .checked_sub(1)
                    .and_then(|i| form.inputs.get(i))
                    .cloned();
            }
            PerformanceCommand::Select(PerformanceChoice::Output, item) => {
                form.value.output = item
                    .checked_sub(1)
                    .and_then(|i| form.outputs.get(i))
                    .cloned();
            }
            PerformanceCommand::Select(PerformanceChoice::Synthesizer, item) => match item {
                0 => form.value.synthesizer = Synthesizer::BuiltIn,
                4 => form.value.synthesizer = Synthesizer::GeneralUser,
                5 => {
                    if let Some(path) = rfd::FileDialog::new()
                        .set_parent(&*self.window)
                        .set_title("Choose a SoundFont")
                        .add_filter("SoundFont", &["sf2"])
                        .pick_file()
                    {
                        form.value.synthesizer = Synthesizer::SoundFont(path);
                    }
                }
                _ => {}
            },
            PerformanceCommand::Edit(number) => {
                self.editor.set_text(&form.value_for(number).to_string());
                form.number = Some(number);
                self.focus(NAME);
                return Ok(());
            }
            PerformanceCommand::Echo => form.value.echo = !form.value.echo,
            PerformanceCommand::Apply => {
                if busy || (form.value.cpal && form.value.frames == 0) {
                    form.error = Some(
                        if busy {
                            "Stop playback or capture before changing performance settings"
                        } else {
                            "Set a block length for CPAL"
                        }
                        .into(),
                    );
                    return Ok(());
                }
                let next = form.value.clone();
                match self.apply_performance_preferences(next, true) {
                    Ok(()) => {
                        self.dismiss_dialog()?;
                        self.status = "MIDI/Performance options applied".into();
                    }
                    Err(error) => {
                        if let Some(Dialog::Performance(form)) = &mut self.dialog {
                            form.error = Some(error);
                        }
                    }
                }
                return Ok(());
            }
            PerformanceCommand::Open | PerformanceCommand::Cancel => unreachable!(),
        }
        Ok(())
    }

    fn performance_bounds(&self) -> Rect {
        Rect::from_center_size(self.sections.dialog.center(), (728.0, 304.0))
    }

    pub(super) fn performance_number_bounds(&self, number: PerformanceNumber) -> Rect {
        let bounds = self.performance_bounds();
        let row = match number {
            PerformanceNumber::Rate => 2,
            PerformanceNumber::Frames => 3,
            PerformanceNumber::Voices => 4,
        };
        Rect::from_origin_size(
            (bounds.x0 + 147.0, bounds.y0 + 40.0 + row as f64 * 34.0),
            (178.0, 24.0),
        )
    }

    pub(super) fn paint_performance(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::Performance(form)) = &self.dialog else {
            return;
        };
        let busy = self.performance_busy();
        let bounds = self.performance_bounds();
        let field = form.number;
        let value = form.value.clone();
        let labels = [
            PerformanceChoice::Backend,
            PerformanceChoice::Device,
            PerformanceChoice::Input,
            PerformanceChoice::Output,
            PerformanceChoice::Synthesizer,
        ]
        .map(|choice| form.choice_label(choice));
        let error = form.error.clone();
        self.paint_dialog_frame(marks, bounds, "MIDI/Performance Options");
        let rect = |x, y, w, h| Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (w, h));
        for (row, choice, x, width, name) in [
            (0, PerformanceChoice::Backend, 16.0, 178.0, &labels[0]),
            (1, PerformanceChoice::Device, 16.0, 178.0, &labels[1]),
            (0, PerformanceChoice::Input, 355.0, 221.0, &labels[2]),
            (1, PerformanceChoice::Output, 355.0, 221.0, &labels[3]),
            (2, PerformanceChoice::Synthesizer, 355.0, 221.0, &labels[4]),
        ] {
            let y = 40.0 + row as f64 * 34.0;
            self.label_fit(marks, choice.label(), rect(x, y + 3.0, 128.0, 22.0), INK);
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::Performance(choice)),
                    rect(x + 131.0, y, width, 24.0),
                    name,
                )
                .enabled(!busy),
            );
        }
        for (number, amount, enabled) in [
            (PerformanceNumber::Rate, value.rate, !busy && !value.cpal),
            (PerformanceNumber::Frames, value.frames, !busy),
            (PerformanceNumber::Voices, value.voices, !busy),
        ] {
            let area = self.performance_number_bounds(number);
            self.label_fit(
                marks,
                number.label(),
                rect(16.0, area.y0 - bounds.y0 + 3.0, 128.0, 22.0),
                INK,
            );
            if field == Some(number) {
                self.paint_field(marks, area, enabled, &self.window.clone());
            } else {
                self.control(
                    marks,
                    Control::new(
                        Command::Performance(PerformanceCommand::Edit(number)),
                        area,
                        amount.to_string(),
                    )
                    .enabled(enabled),
                );
            }
        }
        let mut echo = Control::new(
            Command::Performance(PerformanceCommand::Echo),
            rect(355.0, 142.0, 220.0, 24.0),
            "Input Monitoring",
        )
        .enabled(!busy);
        echo.selected = value.echo;
        self.control(marks, echo);
        if let Some(message) = error.as_deref() {
            self.label_fit(marks, message, rect(16.0, 221.0, 697.0, 24.0), classic::INK);
        }
        for (x, text, command, enabled) in [
            (535.0, "OK", PerformanceCommand::Apply, !busy),
            (625.0, "Cancel", PerformanceCommand::Cancel, true),
        ] {
            self.control(
                marks,
                Control::new(
                    Command::Performance(command),
                    rect(x, 263.0, 83.0, 26.0),
                    text,
                )
                .enabled(enabled),
            );
        }
        if let Some((menu @ Menu::Performance(_), anchor)) = self.menu {
            let size = self
                .window
                .inner_size()
                .to_logical::<f64>(self.window.scale_factor());
            self.paint_popup(marks, size, menu, anchor, None);
        }
    }
}
