use super::*;
use crate::bridge::{SegmentLength, SegmentTiming};

pub(super) const LENGTH_FIELDS: [&str; 5] = [
    "Measures",
    "Minute",
    "Second",
    "Millisecond",
    "Extension bars",
];
pub(super) const BOUNDARY_MODES: [&str; 9] = [
    "Immediate",
    "Grid",
    "Beat",
    "Barline",
    "Align to Beat",
    "Align to Barline",
    "Align to Segment",
    "End of Segment",
    "End of Segment Queue",
];
const CLOCK_LIMIT: u64 = 59_999_999;
const EXTENSION_LIMIT: i64 = 32767;
pub(super) const BOUNDARY_PROPERTIES_HEIGHT: f64 = 374.0;

pub(super) struct SegmentLengthForm {
    pub document: DocumentId,
    pub field: u8,
    pub values: [String; 5],
    pub clock: bool,
    pub pickup: bool,
    initial: SegmentTiming,
    apply_error: Option<String>,
}

impl SegmentLengthForm {
    pub fn field_enabled(&self, field: u8) -> bool {
        field == 4 || (field != 0) == self.clock
    }

    fn clock_limit(&self) -> u64 {
        CLOCK_LIMIT.max(self.initial.length_ms)
    }

    fn patch_field(&mut self, value: String) {
        self.values[usize::from(self.field)] = value;
        self.apply_error = None;
    }

    fn numeric(&self, field: usize, min: u64, max: u64) -> Result<u64, String> {
        self.values[field]
            .trim()
            .parse::<u64>()
            .map(|value| value.clamp(min, max))
            .map_err(|_| format!("Enter a whole number for {}", LENGTH_FIELDS[field]))
    }

    fn milliseconds(&self) -> Result<u64, String> {
        Ok((self.numeric(1, 0, self.clock_limit() / 60_000)? * 60_000
            + self.numeric(2, 0, 99)? * 1_000
            + self.numeric(3, 0, 999)?)
        .min(self.clock_limit()))
    }

    fn set_clock_fields(&mut self, ms: u64) {
        self.values[1] = (ms / 60_000).to_string();
        self.values[2] = (ms / 1_000 % 60).to_string();
        self.values[3] = (ms % 1_000).to_string();
    }

    fn choice(&self) -> Result<SegmentLength, String> {
        let measures = if self.clock {
            self.initial.measures
        } else {
            let kept =
                !self.initial.clock_length && self.values[0] == self.initial.measures.to_string();
            if kept {
                self.initial.measures
            } else {
                self.numeric(0, 1, 999)? as u32
            }
        };
        let extension = if self.values[4] == "---" {
            -1
        } else {
            let value = self.values[4]
                .trim()
                .parse::<i64>()
                .map_err(|_| "Enter extension bars")?;
            let value = value.clamp(0, EXTENSION_LIMIT) as i32;
            if value == self.initial.extension_bars {
                -1
            } else {
                value
            }
        };
        Ok(SegmentLength {
            measures,
            extension_bars: extension,
            length_ms: if self.clock { self.milliseconds()? } else { 0 },
            display_pickup: if self.pickup == self.initial.display_pickup {
                -1
            } else {
                i8::from(self.pickup)
            },
            clock_length: self.clock,
        })
    }
}

impl Views {
    pub(super) fn edit_boundary(&mut self, field: u8, choice: u8) -> Result<(), String> {
        if field == 0 {
            self.boundary_popup = false;
            self.focus_chrome(Command::BoundaryModes);
        }
        if let Some(id) = self.workspace.properties {
            self.session.edit_segment_boundary(id, field, choice)?;
            self.reload()?;
        }
        Ok(())
    }

    pub(super) fn toggle_boundary_marker(&mut self) -> Result<(), String> {
        if let Some(id) = self.workspace.properties {
            let values = self.session.segment_boundary(id)?;
            self.edit_boundary(1, u8::from(!values.marker))?;
        }
        Ok(())
    }

    pub(super) fn toggle_boundary_modes(&mut self) -> Result<(), String> {
        let Some(id) = self.workspace.properties else {
            return Ok(());
        };
        self.boundary_popup = !self.boundary_popup;
        if self.boundary_popup {
            let mode = self.session.segment_boundary(id)?.mode.max(0) as u8;
            self.focus_chrome(Command::BoundaryMode(mode));
        }
        Ok(())
    }

    pub(super) fn boundary_popup_key(&mut self, key: Key<&str>) -> bool {
        let current = match self.chrome_focus {
            Some(Command::BoundaryMode(choice)) => usize::from(choice),
            _ => 0,
        };
        match key {
            Key::Named(NamedKey::Escape) => {
                self.boundary_popup = false;
                self.focus_chrome(Command::BoundaryModes);
            }
            Key::Named(NamedKey::ArrowDown | NamedKey::ArrowUp) => {
                let delta = if key == Key::Named(NamedKey::ArrowDown) {
                    1
                } else {
                    BOUNDARY_MODES.len() - 1
                };
                self.focus_chrome(Command::BoundaryMode(
                    ((current + delta) % BOUNDARY_MODES.len()) as u8,
                ));
            }
            Key::Named(NamedKey::Enter) => self.command(Command::BoundaryMode(current as u8)),
            _ => return false,
        }
        true
    }

    pub(super) fn start_field_label(field: u8) -> &'static str {
        [
            "Start Bar",
            "Start Beat",
            "Start Grid",
            "Start Tick",
            "Time Signature Track Group",
        ][usize::from(field)]
    }

    pub(super) fn start_field_rect(panel: Rect, field: u8) -> Rect {
        let (x, y) = if field == 4 {
            (131.0, 126.0)
        } else {
            (45.0 + f64::from(field) * 67.0, 104.0)
        };
        Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (41.0, 20.0))
    }

    pub(super) fn start_field_value(timing: SegmentTiming, field: u8) -> i64 {
        if field == 4 {
            i64::from(timing.meter_group)
        } else {
            timing.start[usize::from(field)]
        }
    }

    pub(super) fn select_start_field(&mut self, field: u8) -> Result<(), String> {
        self.focus(TIMELINE);
        self.start_field = Some(field);
        self.load_property_field()?;
        self.focus(NAME);
        Ok(())
    }

    pub(super) fn edit_start_field(
        &mut self,
        field: u8,
        input: Option<&str>,
        delta: i32,
    ) -> Result<(), String> {
        let Some(id) = self.workspace.properties else {
            return Ok(());
        };
        let before = self.session.segment_timing(id, false)?;
        let saved = Self::start_field_value(before, field);
        let number = input.map_or(Ok(saved), |text| {
            text.trim()
                .parse::<i64>()
                .map_err(|_| "Enter a whole number")
        })?;
        if number != saved || delta != 0 {
            self.session.edit_segment_start(id, field, number, delta)?;
            self.reload()?;
        }
        self.load_property_field()
    }

    pub(super) fn toggle_start_flag(&mut self, command: Command) -> Result<(), String> {
        let Some(id) = self.workspace.properties else {
            return Ok(());
        };
        let timing = self.session.segment_timing(id, false)?;
        let (field, enabled) = if command == Command::ExtendPrimaryMeter {
            (5, timing.extend_primary_meter)
        } else {
            (6, timing.new_audio_path_instance)
        };
        self.session
            .edit_segment_start(id, field, i64::from(!enabled), 0)?;
        self.reload()?;
        self.load_property_field()
    }

    pub(super) fn length_dialog_rect(&self) -> Rect {
        let center = self.sections.workspace.center();
        Rect::from_origin_size((center.x - 255.0, center.y - 118.0), (510.0, 236.0))
    }

    pub(super) fn clock_length_text(ms: u64) -> String {
        format!("{}:{:02}.{:03}", ms / 60_000, ms / 1_000 % 60, ms % 1_000)
    }

    pub(super) fn length_field_rect(panel: Rect, field: u8) -> Rect {
        let (x, y) = match field {
            0 => (164.0, 55.0),
            4 => (122.0, 160.0),
            _ => (125.0 + f64::from(field - 1) * 83.0, 112.0),
        };
        Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (54.0, 20.0))
    }

    pub(super) fn open_segment_length(&mut self) -> Result<(), String> {
        let Some(id) = self.workspace.properties else {
            return Ok(());
        };
        let initial = self.session.segment_timing(id, true)?;
        let mut form = SegmentLengthForm {
            document: id,
            field: u8::from(initial.clock_length),
            values: [
                initial.measures.to_string(),
                "0".into(),
                "0".into(),
                "0".into(),
                if initial.extension_bars < 0 {
                    "---".into()
                } else {
                    initial.extension_bars.to_string()
                },
            ],
            initial,
            clock: initial.clock_length,
            pickup: initial.display_pickup,
            apply_error: None,
        };
        let ms = if initial.clock_length {
            initial.length_ms
        } else {
            self.session
                .preview_segment_length(id, form.choice()?, false)?
                .length_ms
        };
        form.set_clock_fields(ms.min(form.clock_limit()));
        self.focus(TIMELINE);
        self.editor.set_text(&form.values[usize::from(form.field)]);
        self.dialog = Some(Dialog::SegmentLength(form));
        self.focus(NAME);
        Ok(())
    }

    pub(super) fn select_length_field(&mut self, field: u8) {
        let text = self.editor.text().to_string();
        let Some(Dialog::SegmentLength(form)) = &mut self.dialog else {
            return;
        };
        if !form.field_enabled(field) {
            return;
        }
        form.patch_field(text);
        form.field = field;
        let value = form.values[usize::from(field)].clone();
        self.focus(TIMELINE);
        self.editor.set_text(&value);
        self.focus(NAME);
    }

    pub(super) fn select_length_mode(&mut self, clock: bool) {
        if let Some(Dialog::SegmentLength(form)) = &mut self.dialog {
            form.clock = clock;
            self.select_length_field(u8::from(clock));
        }
    }

    pub(super) fn toggle_length_pickup(&mut self) {
        if let Some(Dialog::SegmentLength(form)) = &mut self.dialog {
            form.pickup = !form.pickup;
            form.apply_error = None;
        }
    }

    pub(super) fn cycle_length_focus(&mut self, backwards: bool) {
        let Some(Dialog::SegmentLength(form)) = &self.dialog else {
            return;
        };
        let mut targets = vec![Command::LengthMode(false)];
        if !form.clock {
            targets.push(Command::LengthField(0));
        }
        targets.push(Command::LengthMode(true));
        if form.clock {
            targets.extend((1..=3).map(Command::LengthField));
        }
        targets.extend([
            Command::LengthField(4),
            Command::LengthPickup,
            Command::Answer(Answer::Ok),
            Command::Answer(Answer::Cancel),
        ]);
        let current = if self.focus == NAME {
            Some(Command::LengthField(form.field))
        } else {
            self.chrome_focus
        };
        let index = targets
            .iter()
            .position(|target| Some(*target) == current)
            .unwrap_or(0);
        let next = targets[(index + if backwards { targets.len() - 1 } else { 1 }) % targets.len()];
        if let Command::LengthField(field) = next {
            self.select_length_field(field);
        } else {
            self.focus_chrome(next);
        }
    }

    pub(super) fn step_length_field(&mut self, field: u8, up: bool) {
        self.select_length_field(field);
        let Some(Dialog::SegmentLength(form)) = &mut self.dialog else {
            return;
        };
        if !form.field_enabled(field) {
            return;
        }
        let delta = if up { 1 } else { -1 };
        if (1..=3).contains(&field) {
            let step = [60_000, 1_000, 1][usize::from(field - 1)];
            let clock = form
                .milliseconds()
                .unwrap_or(0)
                .saturating_add_signed(step * delta);
            form.set_clock_fields(clock.min(form.clock_limit()));
        } else {
            let at = usize::from(field);
            let number = form.values[at].parse::<i64>().unwrap_or(0);
            let (min, max) = if field == 0 {
                (1, 999)
            } else {
                (0, EXTENSION_LIMIT)
            };
            form.values[at] = number.saturating_add(delta).clamp(min, max).to_string();
        }
        self.editor.set_text(&form.values[usize::from(field)]);
        self.editor
            .driver(&mut self.fonts, &mut self.layouts)
            .select_all();
    }

    pub(super) fn length_preview(&mut self, apply: bool) -> Result<SegmentLength, String> {
        let Some(Dialog::SegmentLength(form)) = &mut self.dialog else {
            return Err("Open Segment Length first".into());
        };
        let text = self.editor.text().to_string();
        if form.values[usize::from(form.field)] != text {
            form.patch_field(text);
        }
        if !apply && let Some(error) = &form.apply_error {
            return Err(error.clone());
        }
        self.session
            .preview_segment_length(form.document, form.choice()?, apply)
    }

    pub(super) fn submit_segment_length(&mut self) -> Result<(), String> {
        if let Err(error) = self.length_preview(true) {
            if let Some(Dialog::SegmentLength(form)) = &mut self.dialog {
                form.apply_error = Some(error);
            }
            return Ok(());
        }
        self.dismiss_dialog()?;
        self.reload()?;
        self.load_property_field()?;
        self.status = "Segment length updated".into();
        Ok(())
    }
}
