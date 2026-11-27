use super::*;
use crate::bridge::{WaveInfo, WaveItemSettings, WaveSource};
use crate::classic;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum WavePage {
    Wave,
    Loop,
    Performance,
    Variations,
}

impl WavePage {
    pub(super) const ALL: [Self; 4] = [Self::Wave, Self::Loop, Self::Performance, Self::Variations];

    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Wave => "Wave",
            Self::Loop => "Loop",
            Self::Performance => "Performance",
            Self::Variations => "Variations",
        }
    }

    pub(super) fn fields(self) -> &'static [WaveField] {
        use WaveField::*;
        match self {
            Self::Wave => &[Start, End, Length, Offset],
            Self::Loop => &[LoopStart, LoopEnd, LoopLength],
            Self::Performance => &[Volume, VolumeRange, Pitch, PitchRange, Logical],
            Self::Variations => &[],
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum WaveField {
    Start,
    End,
    Length,
    Offset,
    Logical,
    LoopStart,
    LoopEnd,
    LoopLength,
    Volume,
    VolumeRange,
    Pitch,
    PitchRange,
}

impl WaveField {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Start | Self::LoopStart => "Start",
            Self::End | Self::LoopEnd => "End",
            Self::Length | Self::LoopLength => "Length",
            Self::Offset => "Offset By",
            Self::Logical => "Belongs To",
            Self::Volume => "Attenuation",
            Self::VolumeRange => "Volume Range",
            Self::Pitch => "Fine Tune",
            Self::PitchRange => "Pitch Range",
        }
    }

    fn distance(self) -> bool {
        matches!(self, Self::Length | Self::Offset | Self::LoopLength)
    }

    pub(super) fn loop_index(self) -> Option<u8> {
        match self {
            Self::LoopStart => Some(0),
            Self::LoopEnd => Some(1),
            Self::LoopLength => Some(2),
            _ => None,
        }
    }

    pub(super) fn performance_range(self) -> Option<(i64, i64)> {
        match self {
            Self::Volume => Some((-9600, 0)),
            Self::Pitch => Some((-12000, 12000)),
            Self::VolumeRange | Self::PitchRange => Some((0, u16::MAX.into())),
            _ => None,
        }
    }

    pub(super) fn display_value(self, raw: i64) -> String {
        if self.performance_range().is_none() {
            return raw.to_string();
        }
        let value = raw as f64 / 100.0;
        if self == Self::Pitch || raw % 10 != 0 {
            format!("{value:.2}")
        } else {
            format!("{value:.1}")
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum WavePropertyCommand {
    OpenSource,
    Open(DocumentId, WaveAddress),
    Page(WavePage),
    Field(WaveField, Option<usize>),
    Step(WaveField, Option<usize>, bool),
    Slider(WaveField),
    Source(DocumentId),
    LockLength,
    LockEnd,
    LockLoopLength,
    Loop,
    Flag(u32),
    Variation(u8),
}

pub(super) struct WaveProperties {
    pub(super) owner: DocumentId,
    pub(super) address: WaveAddress,
    pub(super) value: WaveItemSettings,
    original: WaveItemSettings,
    pub(super) page: WavePage,
    pub(super) field: Option<(WaveField, Option<usize>)>,
    pub(super) notice: Option<String>,
    pub(super) loop_enabled: bool,
    pub(super) lock_length: bool,
    pub(super) lock_end: bool,
    pub(super) lock_loop_length: bool,
    pub(super) media: Option<WaveInfo>,
}

impl WaveProperties {
    pub(super) fn field_value(&self, field: WaveField) -> i64 {
        let value = self.value;
        match field {
            WaveField::Start => value.start,
            WaveField::End => value.start.saturating_add(value.duration),
            WaveField::Length => value.duration,
            WaveField::Offset => value.offset,
            WaveField::Logical => value.logical.into(),
            WaveField::LoopStart => value.loop_start.into(),
            WaveField::LoopEnd => value.loop_end.into(),
            WaveField::LoopLength => i64::from(value.loop_end) - i64::from(value.loop_start) + 1,
            WaveField::Volume => value.volume.into(),
            WaveField::VolumeRange => value.volume_range.into(),
            WaveField::Pitch => value.pitch.into(),
            WaveField::PitchRange => value.pitch_range.into(),
        }
    }

    pub(super) fn editable(&self, field: WaveField) -> bool {
        match field {
            WaveField::End => self.value.source != 0 && !self.lock_end,
            WaveField::Length => self.value.source != 0 && !self.lock_length,
            WaveField::LoopLength => self.loop_enabled && !self.lock_loop_length,
            WaveField::LoopStart | WaveField::LoopEnd => self.loop_enabled,
            WaveField::Logical => !self.value.clock_time,
            _ => true,
        }
    }

    pub(super) fn time_columns(&self, field: WaveField) -> [Option<&'static str>; 4] {
        if field == WaveField::Logical {
            [Some("Bar"), Some("Beat"), None, None]
        } else if self.value.clock_time {
            [Some("Min"), Some("Sec"), None, Some("Ms")]
        } else {
            [Some("Bar"), Some("Beat"), Some("Grid"), Some("Tick")]
        }
    }

    pub(super) fn time_fields(
        &self,
        session: &Session,
        field: WaveField,
    ) -> Result<[i64; 4], String> {
        let mut value = self.field_value(field);
        if let Some(loop_field) = field.loop_index() {
            let rate = self
                .media
                .ok_or("The Wave media is unavailable")?
                .sample_rate;
            if !self.value.clock_time {
                let mut fields = [0; 4];
                session.wave_loop_music_time(
                    self.owner,
                    self.address.part.track,
                    self.value,
                    rate,
                    loop_field,
                    &mut fields,
                    &mut value,
                    false,
                )?;
                return Ok(fields);
            }
            value += i64::from(field == WaveField::LoopEnd);
            value = (value * 10_000_000 + i64::from(rate) / 2) / i64::from(rate);
        }
        if self.value.clock_time && field != WaveField::Logical {
            let ms = value / 10_000;
            return Ok([ms / 60_000, ms / 1000 % 60, 0, ms % 1000]);
        }
        let mut fields = [0; 4];
        session.wave_music_time(
            self.owner,
            self.address.part.track,
            field.distance(),
            field == WaveField::Offset,
            &mut fields,
            &mut value,
            false,
        )?;
        Ok(fields)
    }

    pub(super) fn edit_time_column(
        &mut self,
        session: &Session,
        field: WaveField,
        column: usize,
        number: i64,
    ) -> Result<(), String> {
        let mut fields = self.time_fields(session, field)?;
        if number == fields[column] {
            return Ok(());
        }
        fields[column] = number;
        self.edit_time_parts(session, field, fields)
    }

    fn edit_time_parts(
        &mut self,
        session: &Session,
        field: WaveField,
        mut fields: [i64; 4],
    ) -> Result<(), String> {
        let mut value = 0;
        if self.value.clock_time {
            let [minutes, seconds, _, millis] = fields;
            if minutes < 0 || !(0..60).contains(&seconds) || !(0..1000).contains(&millis) {
                return Err(
                    "Enter nonnegative minutes, seconds below 60 and milliseconds below 1000"
                        .into(),
                );
            }
            value = minutes
                .checked_mul(600_000_000)
                .and_then(|base| base.checked_add(seconds * 10_000_000 + millis * 10_000))
                .ok_or("Clock Time exceeds the supported range")?;
        } else {
            if field == WaveField::Logical {
                fields[2..].copy_from_slice(&[1, 0]);
            }
            if let Some(loop_field) = field.loop_index() {
                let rate = self
                    .media
                    .ok_or("The Wave media is unavailable")?
                    .sample_rate;
                session.wave_loop_music_time(
                    self.owner,
                    self.address.part.track,
                    self.value,
                    rate,
                    loop_field,
                    &mut fields,
                    &mut value,
                    true,
                )?;
            } else {
                session.wave_music_time(
                    self.owner,
                    self.address.part.track,
                    field.distance(),
                    field == WaveField::Offset,
                    &mut fields,
                    &mut value,
                    true,
                )?;
            }
        }
        if self.value.clock_time && field.loop_index().is_some() {
            let rate = self
                .media
                .ok_or("The Wave media is unavailable")?
                .sample_rate;
            let samples = (i128::from(value) * i128::from(rate) + 5_000_000) / 10_000_000;
            value = samples
                .try_into()
                .map_err(|_| "Wave loop exceeds the supported range")?;
            value = (value - i64::from(field == WaveField::LoopEnd)).max(0);
        }
        self.edit_field(field, value)
    }

    fn step(&mut self, session: &Session, field: WaveField, column: Option<usize>, up: bool) {
        if !self.editable(field) {
            return;
        }
        let delta = if up { 1 } else { -1 };
        let Some(column) = column else {
            let value = self.field_value(field);
            let next = if let Some((low, high)) = field.performance_range() {
                let step = if field == WaveField::Pitch { 1 } else { 10 };
                (value + delta * step).clamp(low, high)
            } else {
                value.saturating_add(delta)
            };
            let _ = self.edit_field(field, next);
            return;
        };
        let Ok(previous) = self.time_fields(session, field) else {
            return;
        };
        let mut next = previous;
        if self.value.clock_time {
            let [minutes, seconds, _, millis] = previous;
            let time = minutes * 60_000 + seconds * 1000 + millis;
            let next_ms = (time + delta * [60_000, 1000, 0, 1][column]).max(0);
            next = [next_ms / 60_000, next_ms % 60_000 / 1000, 0, next_ms % 1000];
        } else if session
            .step_wave_music_time(
                self.owner,
                self.address.part.track,
                field.distance(),
                field == WaveField::Logical,
                &mut next,
                column as u8,
                up,
            )
            .is_err()
        {
            return;
        }
        if next != previous {
            let _ = self.edit_time_parts(session, field, next);
        }
    }

    pub(super) fn sample_count(&self, session: &Session, field: WaveField) -> Option<i128> {
        let reference = match field {
            WaveField::Offset => self.value.offset,
            WaveField::Length if self.value.clock_time => self.value.duration,
            WaveField::Length => session
                .wave_length_reference(self.owner, self.value.start, self.value.duration)
                .ok()?,
            _ => return None,
        };
        let rate = self.media?.sample_rate;
        Some((i128::from(reference) * i128::from(rate) + 5_000_000) / 10_000_000)
    }

    fn edit_field(&mut self, field: WaveField, value: i64) -> Result<(), String> {
        let invalid = || format!("{} is out of range", field.label());
        if field.loop_index().is_some() {
            return self.edit_loop_samples(field, value);
        }
        let end = self.value.start.saturating_add(self.value.duration);
        match field {
            WaveField::Start if value >= 0 => {
                if self.lock_end {
                    self.value.duration = end
                        .checked_sub(value)
                        .filter(|duration| *duration > 0)
                        .ok_or_else(invalid)?;
                }
                self.value.start = value;
            }
            WaveField::End if self.lock_length && value >= self.value.duration => {
                self.value.start = value - self.value.duration;
            }
            WaveField::End if !self.lock_length && value > self.value.start => {
                self.value.duration = value - self.value.start;
            }
            WaveField::Length if self.lock_end && (1..=end).contains(&value) => {
                self.value.start = end - value;
                self.value.duration = value;
            }
            WaveField::Length if !self.lock_end && value > 0 => self.value.duration = value,
            WaveField::Offset if value >= 0 => self.value.offset = value,
            WaveField::Logical => self.value.logical = value.try_into().map_err(|_| invalid())?,
            WaveField::Volume if (-9600..=0).contains(&value) => self.value.volume = value as i32,
            WaveField::Pitch if (-12000..=12000).contains(&value) => {
                self.value.pitch = value as i32
            }
            WaveField::VolumeRange => {
                self.value.volume_range = value.try_into().map_err(|_| invalid())?
            }
            WaveField::PitchRange => {
                self.value.pitch_range = value.try_into().map_err(|_| invalid())?
            }
            _ => return Err(invalid()),
        }
        Ok(())
    }

    fn edit_loop_samples(&mut self, field: WaveField, value: i64) -> Result<(), String> {
        let invalid = || format!("Loop {} is outside the Wave samples", field.label());
        let mut first = self.value.loop_start;
        let mut last = self.value.loop_end;
        let span = last.saturating_sub(first);
        match field {
            WaveField::LoopStart => {
                first = u32::try_from(value).map_err(|_| invalid())?;
                if self.lock_loop_length {
                    last = first.checked_add(span).ok_or_else(invalid)?;
                }
            }
            WaveField::LoopEnd => {
                last = u32::try_from(value).map_err(|_| invalid())?;
                if self.lock_loop_length {
                    first = last.checked_sub(span).ok_or_else(invalid)?;
                }
            }
            WaveField::LoopLength if value >= 2 => {
                let length_minus_one = u32::try_from(value - 1).map_err(|_| invalid())?;
                last = first.checked_add(length_minus_one).ok_or_else(invalid)?;
            }
            _ => return Err(invalid()),
        }
        if last <= first
            || self
                .media
                .is_none_or(|media| u64::from(last) >= media.frames)
        {
            return Err(invalid());
        }
        self.value.loop_start = first;
        self.value.loop_end = last;
        Ok(())
    }
}

impl Views {
    pub(super) fn wave_properties_bounds(&self) -> Rect {
        let center = self.sections.dialog.center();
        Rect::from_center_size(center, (446.0, 344.0))
    }

    pub(super) fn wave_property_field_bounds(
        &self,
        index: usize,
        field: WaveField,
        column: Option<usize>,
    ) -> Rect {
        let bounds = self.wave_properties_bounds();
        if field == WaveField::Logical {
            return Rect::from_origin_size(
                (
                    bounds.x0 + 126.0 + column.unwrap_or(0) as f64 * 52.0,
                    bounds.y0 + 226.0,
                ),
                (35.0, 22.0),
            );
        }
        if let Some(column) = column {
            return Rect::from_origin_size(
                (
                    bounds.x0 + 126.0 + column as f64 * 52.0,
                    bounds.y0 + 112.0 + index as f64 * 27.0,
                ),
                (35.0, 22.0),
            );
        }
        if field.loop_index().is_some() {
            return Rect::from_origin_size(
                (bounds.x0 + 347.0, bounds.y0 + 112.0 + index as f64 * 27.0),
                (74.0, 22.0),
            );
        }
        Rect::from_origin_size(
            (bounds.x0 + 307.0, bounds.y0 + 65.0 + index as f64 * 26.0),
            (63.0, 22.0),
        )
    }

    pub(super) fn wave_slider_bounds(&self, index: usize) -> Rect {
        let bounds = self.wave_properties_bounds();
        Rect::from_origin_size(
            (bounds.x0 + 126.0, bounds.y0 + 65.0 + index as f64 * 26.0),
            (166.0, 22.0),
        )
    }

    pub(super) fn move_wave_slider(&mut self, field: WaveField, reset: bool) {
        let command = Command::WaveProperty(WavePropertyCommand::Slider(field));
        let Some(control) = self
            .controls
            .iter()
            .find(|control| control.command == command)
        else {
            return;
        };
        let Some((low, high)) = field.performance_range() else {
            return;
        };
        let fraction = classic::slider_fraction(control.bounds, self.pointer.x);
        let value = if reset && matches!(field, WaveField::Volume | WaveField::Pitch) {
            0
        } else {
            low + ((high - low) as f64 * fraction).round() as i64
        };
        if let Some(Dialog::WaveProperties(form)) = &mut self.dialog {
            let _ = form.edit_field(field, value);
        }
    }

    pub(super) fn adjust_wave_slider(&mut self, field: WaveField, increase: bool) {
        if let Some(Dialog::WaveProperties(form)) = &mut self.dialog
            && let Some((low, high)) = field.performance_range()
        {
            let value = (form.field_value(field) + if increase { 1 } else { -1 }).clamp(low, high);
            let _ = form.edit_field(field, value);
        }
    }

    pub(super) fn commit_wave_property(&mut self) -> bool {
        let Some(Dialog::WaveProperties(form)) = &mut self.dialog else {
            return true;
        };
        let Some((field, column)) = form.field else {
            return true;
        };
        let text = self.editor.text().to_string();
        let result = if let Some((low, high)) = field.performance_range() {
            text.trim()
                .parse::<f64>()
                .ok()
                .filter(|number| (low as f64 / 100.0..=high as f64 / 100.0).contains(number))
                .map(|number| (number * 100.0).round() as i64)
                .ok_or_else(|| format!("{} is outside the allowed range", field.label()))
        } else {
            text.trim()
                .parse::<i64>()
                .map_err(|_| "Enter a whole number".to_owned())
        }
        .and_then(|value| {
            if let Some(column) = column {
                form.edit_time_column(&self.session, field, column, value)
            } else {
                form.edit_field(field, value)
            }
        });
        form.notice = result.err();
        if form.notice.is_some() {
            self.focus(NAME);
            return false;
        }
        form.field = None;
        self.focus(TIMELINE);
        true
    }

    pub(super) fn wave_property_command(
        &mut self,
        command: WavePropertyCommand,
    ) -> Result<(), String> {
        if let WavePropertyCommand::Open(owner, address) = command {
            self.property_focus_lost();
            if self.dialog.is_some() {
                return Ok(());
            }
            let value = self.session.wave_item_settings(owner, address)?;
            self.focus(TIMELINE);
            self.dialog = Some(Dialog::WaveProperties(WaveProperties {
                owner,
                address,
                value,
                original: value,
                page: WavePage::Wave,
                field: None,
                notice: None,
                loop_enabled: value.loop_start < value.loop_end,
                lock_length: true,
                lock_end: false,
                lock_loop_length: false,
                media: self
                    .session
                    .wave_info(WaveSource {
                        id: value.source,
                        pool: None,
                    })
                    .ok(),
            }));
            return Ok(());
        }
        if !self.commit_wave_property() {
            return Ok(());
        }
        if command == WavePropertyCommand::OpenSource {
            if let Some(Dialog::WaveProperties(form)) = &self.dialog
                && form.value.source != 0
            {
                let source = form.value.source;
                self.dismiss_dialog()?;
                self.wave_command(WaveCommand::Open(source))?;
            }
            return Ok(());
        }
        let Some(Dialog::WaveProperties(form)) = &mut self.dialog else {
            return Ok(());
        };
        form.notice = None;
        match command {
            WavePropertyCommand::Page(page) => form.page = page,
            WavePropertyCommand::Step(field, column, up) => {
                form.step(&self.session, field, column, up);
            }
            WavePropertyCommand::Field(field, column) => {
                if !form.editable(field) {
                    return Ok(());
                }
                let number = match column {
                    Some(column) => form.time_fields(&self.session, field)?[column],
                    None => form.field_value(field),
                };
                self.editor.set_text(&field.display_value(number));
                form.field = Some((field, column));
                self.focus(NAME);
                self.editor
                    .driver(&mut self.fonts, &mut self.layouts)
                    .select_all();
            }
            WavePropertyCommand::Source(source) => {
                form.value.source = source;
                form.media = self
                    .session
                    .wave_info(WaveSource {
                        id: source,
                        pool: None,
                    })
                    .ok();
            }
            WavePropertyCommand::LockLength => {
                form.lock_length = !form.lock_length;
                if form.lock_length {
                    form.lock_end = false;
                }
            }
            WavePropertyCommand::LockEnd => {
                form.lock_end = !form.lock_end;
                if form.lock_end {
                    form.lock_length = false;
                }
            }
            WavePropertyCommand::LockLoopLength => form.lock_loop_length = !form.lock_loop_length,
            WavePropertyCommand::Loop => {
                form.loop_enabled = !form.loop_enabled;
                if form.loop_enabled && form.value.loop_start >= form.value.loop_end {
                    let Some(media) = form.media.filter(|media| media.frames >= 2) else {
                        form.loop_enabled = false;
                        return Ok(());
                    };
                    let end = (media.frames - 1).min(u64::from(u32::MAX)) as u32;
                    if media.loop_length >= 2
                        && media.loop_start.saturating_add(media.loop_length - 1) <= end
                    {
                        form.value.loop_start = media.loop_start;
                        form.value.loop_end = media.loop_start + media.loop_length - 1;
                    } else {
                        form.value.loop_start = 0;
                        form.value.loop_end = end;
                    }
                }
            }
            WavePropertyCommand::Flag(bit) => form.value.flags ^= bit,
            WavePropertyCommand::Variation(bit) => form.value.variations ^= 1 << bit,
            WavePropertyCommand::Slider(_) => {}
            WavePropertyCommand::Open(..) | WavePropertyCommand::OpenSource => unreachable!(),
        }
        Ok(())
    }

    pub(super) fn submit_wave_properties(&mut self) -> Result<(), String> {
        if !self.commit_wave_property() {
            return Ok(());
        }
        let Some(Dialog::WaveProperties(form)) = &mut self.dialog else {
            return Ok(());
        };
        let mut value = form.value;
        if !form.loop_enabled {
            value.loop_start = 0;
            value.loop_end = 0;
        } else if value.loop_end <= value.loop_start {
            form.notice = Some("Choose a loop range of at least two samples".into());
            return Ok(());
        }
        if value == form.original {
            return self.dismiss_dialog();
        }
        if let Err(error) = self
            .session
            .set_wave_item_settings(form.owner, form.address, &value)
        {
            form.notice = Some(error);
            return Ok(());
        }
        let (owner, address) = (form.owner, form.address);
        self.dialog = None;
        self.focus(TIMELINE);
        self.reload()?;
        self.status = "Wave Properties".into();
        self.select_wave_event(owner, Some(address));
        Ok(())
    }
}
