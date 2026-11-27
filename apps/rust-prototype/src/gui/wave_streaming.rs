use super::*;
use crate::bridge::WaveStreaming;
use crate::drawing::Mark;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum StreamingOption {
    Playback,
    Preroll,
}

impl StreamingOption {
    pub(super) fn labels(self) -> [&'static str; 2] {
        match self {
            Self::Playback => ["Static", "Streaming"],
            Self::Preroll => ["Preload audio", "Load on demand"],
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum WaveStreamingCommand {
    Open,
    Select(StreamingOption, bool),
    Edit,
    Apply,
    Cancel,
}

pub(super) struct WaveStreamingForm {
    id: DocumentId,
    original: WaveStreaming,
    value: WaveStreaming,
    pub(super) editing: bool,
    invalid: bool,
}

impl WaveStreamingForm {
    pub(super) fn is_selected(&self, option: StreamingOption, selected: bool) -> bool {
        let selected_value = match option {
            StreamingOption::Playback => self.value.streaming,
            StreamingOption::Preroll => self.value.no_preroll,
        };
        selected == selected_value
    }
}

impl Views {
    fn streaming_bounds(&self) -> Rect {
        Rect::from_center_size(self.sections.dialog.center(), (452.0, 246.0))
    }

    pub(super) fn streaming_read_ahead_bounds(&self) -> Rect {
        let bounds = self.streaming_bounds();
        Rect::from_origin_size((bounds.x0 + 163.0, bounds.y0 + 100.0), (268.0, 24.0))
    }

    pub(super) fn commit_streaming_field(&mut self) -> bool {
        let Some(Dialog::WaveStreaming(form)) = &mut self.dialog else {
            return true;
        };
        if !form.editing {
            return true;
        }
        let value = self
            .editor
            .text()
            .to_string()
            .trim()
            .parse::<i64>()
            .ok()
            .filter(|value| *value >= 0);
        let Some(value) = value else {
            form.invalid = true;
            self.focus(NAME);
            return false;
        };
        form.value.read_ahead = value;
        form.editing = false;
        form.invalid = false;
        true
    }

    pub(super) fn wave_streaming_command(
        &mut self,
        command: WaveStreamingCommand,
    ) -> Result<(), String> {
        if command == WaveStreamingCommand::Open {
            let Some(source) = self
                .wave_editor
                .as_ref()
                .map(|editor| editor.source)
                .filter(|source| source.pool.is_none())
            else {
                return Ok(());
            };
            let value = self.session.wave_streaming(source.id)?;
            self.dialog = Some(Dialog::WaveStreaming(WaveStreamingForm {
                id: source.id,
                original: value,
                value,
                editing: false,
                invalid: false,
            }));
            self.focus_chrome(Command::Menu(Menu::WaveStreaming(
                StreamingOption::Playback,
            )));
            return Ok(());
        }
        if command == WaveStreamingCommand::Cancel {
            self.dismiss_dialog()?;
            self.focus_chrome(Command::WaveStreaming(WaveStreamingCommand::Open));
            return Ok(());
        }
        if !self.commit_streaming_field() {
            return Ok(());
        }
        let Some(Dialog::WaveStreaming(form)) = &mut self.dialog else {
            return Ok(());
        };
        match command {
            WaveStreamingCommand::Select(option, value) => match option {
                StreamingOption::Playback => form.value.streaming = value,
                StreamingOption::Preroll => form.value.no_preroll = value,
            },
            WaveStreamingCommand::Edit => {
                form.editing = true;
                self.editor.set_text(&form.value.read_ahead.to_string());
                self.focus(NAME);
            }
            WaveStreamingCommand::Apply => {
                if form.value != form.original {
                    self.session.set_wave_streaming(form.id, form.value)?;
                    self.refresh_documents()?;
                }
                self.dismiss_dialog()?;
                self.focus_chrome(Command::WaveStreaming(WaveStreamingCommand::Open));
            }
            WaveStreamingCommand::Open | WaveStreamingCommand::Cancel => {}
        }
        Ok(())
    }

    pub(super) fn paint_wave_streaming(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::WaveStreaming(form)) = &self.dialog else {
            return;
        };
        let value = form.value;
        let editing = form.editing;
        let invalid = form.invalid;
        let bounds = self.streaming_bounds();
        let at = |x, y, width, height| {
            Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (width, height))
        };
        self.paint_dialog_frame(marks, bounds, "Wave Streaming");
        self.label_fit(
            marks,
            "Set how this Wave is loaded for playback.",
            at(17.0, 34.0, 414.0, 21.0),
            INK,
        );
        for (option, label, selected, y) in [
            (StreamingOption::Playback, "Playback", value.streaming, 67.0),
            (StreamingOption::Preroll, "Preroll", value.no_preroll, 133.0),
        ] {
            self.label_fit(marks, label, at(17.0, y + 3.0, 142.0, 22.0), INK);
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::WaveStreaming(option)),
                    at(163.0, y, 268.0, 24.0),
                    option.labels()[usize::from(selected)],
                ),
            );
        }
        self.label_fit(
            marks,
            "Read-ahead (100 ns)",
            at(17.0, 103.0, 142.0, 22.0),
            INK,
        );
        let field = self.streaming_read_ahead_bounds();
        if editing {
            self.paint_field(marks, field, true, &self.window.clone());
        } else {
            let mut control = Control::new(
                Command::WaveStreaming(WaveStreamingCommand::Edit),
                field,
                value.read_ahead.to_string(),
            );
            control.widget = Widget::Field;
            self.control(marks, control);
        }
        if invalid {
            self.label_fit(
                marks,
                "Enter a whole number from zero to 9223372036854775807.",
                at(17.0, 169.0, 414.0, 21.0),
                INK,
            );
        }
        for (action, label, x) in [
            (WaveStreamingCommand::Apply, "Apply", 269.0),
            (WaveStreamingCommand::Cancel, "Cancel", 352.0),
        ] {
            self.control(
                marks,
                Control::new(
                    Command::WaveStreaming(action),
                    at(x, 207.0, 79.0, 24.0),
                    label,
                ),
            );
        }
        if let Some((menu @ Menu::WaveStreaming(_), anchor)) = self.menu {
            self.paint_popup(marks, size, menu, anchor, None);
        }
    }
}
