use super::*;
use crate::bridge::SegmentLoop;

pub(super) const LOOP_PROPERTIES_HEIGHT: f64 = 211.0;
pub(super) const LOOP_REPEAT: u8 = 8;
pub(super) const LOOP_CLOCK_START: u8 = 9;
const LOOP_CLOCK_MODE: u8 = 11;
const LOOP_RESET: u8 = 12;
const INFINITE: u32 = u32::MAX;

impl Views {
    pub(super) fn loop_field_label(field: u8) -> &'static str {
        [
            "Loop Start Bar",
            "Loop Start Beat",
            "Loop Start Grid",
            "Loop Start Tick",
            "Loop End Bar",
            "Loop End Beat",
            "Loop End Grid",
            "Loop End Tick",
            "Repeat",
            "Clock Time Start (ms)",
            "Clock Time End (ms)",
        ][usize::from(field)]
    }

    pub(super) fn loop_field_rect(panel: Rect, field: u8) -> Rect {
        let (x, y, width) = match field {
            LOOP_REPEAT => (16.0, 70.0, 45.0),
            LOOP_CLOCK_START => (190.0, 70.0, 51.0),
            10 => (270.0, 70.0, 51.0),
            _ => (
                85.0 + f64::from(field % 4) * 57.0,
                130.0 + f64::from(field / 4) * 25.0,
                41.0,
            ),
        };
        Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, 20.0))
    }

    pub(super) fn loop_values(&mut self) -> Result<Option<(DocumentId, SegmentLoop)>, String> {
        let Some(id) = self.workspace.properties else {
            return Ok(None);
        };
        Ok(Some((id, self.session.segment_loop(id)?)))
    }

    pub(super) fn loop_field_enabled(values: SegmentLoop, field: u8) -> bool {
        match field {
            LOOP_REPEAT => values.repeats != INFINITE,
            LOOP_CLOCK_START | 10 => values.clock_enabled && values.repeats > 0,
            _ => !values.clock_enabled && values.repeats > 0,
        }
    }

    pub(super) fn loop_field_value(
        &self,
        id: DocumentId,
        values: SegmentLoop,
        field: u8,
    ) -> String {
        match field {
            LOOP_REPEAT if values.repeats == INFINITE => self
                .remembered_repeat(id, values)
                .map_or_else(String::new, |repeats| repeats.to_string()),
            LOOP_REPEAT => values.repeats.to_string(),
            LOOP_CLOCK_START | 10 => {
                let units = values.clock[usize::from(field - LOOP_CLOCK_START)];
                let whole = units / 10_000;
                let fraction = units % 10_000;
                if fraction == 0 {
                    whole.to_string()
                } else {
                    format!("{whole}.{fraction:04}")
                        .trim_end_matches('0')
                        .into()
                }
            }
            _ => values.music[usize::from(field)].to_string(),
        }
    }

    pub(super) fn select_loop_field(&mut self, field: u8) -> Result<(), String> {
        let Some((id, values)) = self.loop_values()? else {
            return Ok(());
        };
        if !Self::loop_field_enabled(values, field) {
            return Ok(());
        }
        self.focus(TIMELINE);
        self.loop_field = Some(field);
        self.editor
            .set_text(&self.loop_field_value(id, values, field));
        self.focus(NAME);
        self.editor
            .driver(&mut self.fonts, &mut self.layouts)
            .select_all();
        Ok(())
    }

    pub(super) fn edit_loop_number(
        &mut self,
        field: u8,
        input: Option<&str>,
        delta: i64,
    ) -> Result<(), String> {
        let Some((id, values)) = self.loop_values()? else {
            return Ok(());
        };
        if !Self::loop_field_enabled(values, field) {
            return Ok(());
        }
        let saved = self.loop_field_value(id, values, field);
        let input = input.unwrap_or(&saved).trim();
        if delta == 0 && input == saved {
            return Ok(());
        }
        let value = if field >= LOOP_CLOCK_START {
            parse_clock_milliseconds(input)?
        } else {
            let number = input.parse::<i64>().map_err(|_| "Enter a whole number")?;
            if !(0..=9_999_999_999).contains(&number) {
                return Err("Value is outside the allowed range".into());
            }
            let stepped = number + delta;
            if field == LOOP_REPEAT {
                stepped.clamp(0, 32767)
            } else {
                stepped
            }
        };
        self.apply_loop_edit(id, field, value)
    }

    pub(super) fn toggle_loop_infinite(&mut self) -> Result<(), String> {
        let Some((id, values)) = self.loop_values()? else {
            return Ok(());
        };
        let repeats = if values.repeats == INFINITE {
            self.remembered_repeat(id, values).unwrap_or(0)
        } else {
            self.finite_loop_repeats
                .insert(id, (values.save_serial, values.repeats));
            INFINITE
        };
        self.apply_loop_edit(id, LOOP_REPEAT, i64::from(repeats))
    }

    fn remembered_repeat(&self, id: DocumentId, values: SegmentLoop) -> Option<u32> {
        self.finite_loop_repeats
            .get(&id)
            .filter(|(serial, _)| *serial == values.save_serial)
            .map(|(_, repeats)| *repeats)
    }

    pub(super) fn toggle_loop_clock(&mut self) -> Result<(), String> {
        let Some((id, values)) = self.loop_values()? else {
            return Ok(());
        };
        self.apply_loop_edit(id, LOOP_CLOCK_MODE, i64::from(!values.clock_enabled))?;
        if !values.clock_enabled && values.repeats != 0 {
            self.select_loop_field(LOOP_CLOCK_START)?;
        }
        Ok(())
    }

    pub(super) fn reset_loop(&mut self) -> Result<(), String> {
        if let Some((id, _)) = self.loop_values()? {
            self.apply_loop_edit(id, LOOP_RESET, 0)?;
        }
        Ok(())
    }

    fn apply_loop_edit(&mut self, id: DocumentId, field: u8, value: i64) -> Result<(), String> {
        self.session.edit_segment_loop(id, field, value)?;
        self.reload()?;
        self.load_property_field()
    }
}

fn parse_clock_milliseconds(input: &str) -> Result<i64, String> {
    if input.starts_with('-') {
        return Err("Clock Time must be nonnegative".into());
    }
    let (whole, fraction) = input.split_once('.').unwrap_or((input, ""));
    if !whole.bytes().all(|c| c.is_ascii_digit())
        || fraction.len() > 4
        || !fraction.bytes().all(|c| c.is_ascii_digit())
    {
        return Err("Enter milliseconds with up to four decimal places".into());
    }
    let integer = |text: &str| {
        if text.is_empty() {
            Ok(0)
        } else {
            text.parse::<i64>()
                .map_err(|_| "Clock Time is outside the allowed range")
        }
    };
    let fraction_units = integer(fraction)? * 10_i64.pow(4 - fraction.len() as u32);
    integer(whole)?
        .checked_mul(10_000)
        .and_then(|units| units.checked_add(fraction_units))
        .ok_or_else(|| "Clock Time is outside the allowed range".into())
}
