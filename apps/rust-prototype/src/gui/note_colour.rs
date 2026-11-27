use super::*;
use crate::classic::{self, WHITE};
use crate::drawing::Mark;

const BASIC: [u32; 48] = [
    0xff8080, 0xffff80, 0x80ff80, 0x00ff80, 0x80ffff, 0x0080ff, 0xff80c0, 0xff80ff, 0xff0000,
    0xffff00, 0x80ff00, 0x00ff40, 0x00ffff, 0x0080c0, 0x8080c0, 0xff00ff, 0x804040, 0xff8040,
    0x00ff00, 0x008080, 0x004080, 0x8080ff, 0x800040, 0xff0080, 0x800000, 0xff8000, 0x008000,
    0x008040, 0x0000ff, 0x0000a0, 0x800080, 0x8000ff, 0x400000, 0x804000, 0x004000, 0x004040,
    0x000080, 0x000040, 0x400040, 0x400080, 0x000000, 0x808000, 0x808040, 0x808080, 0x408080,
    0xc0c0c0, 0x400040, 0xffffff,
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ColourField {
    Red,
    Green,
    Blue,
    Hex,
}

impl ColourField {
    const CHANNELS: [Self; 3] = [Self::Red, Self::Green, Self::Blue];

    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Red => "Red",
            Self::Green => "Green",
            Self::Blue => "Blue",
            Self::Hex => "Hex",
        }
    }

    fn shift(self) -> u32 {
        match self {
            Self::Red => 16,
            Self::Green => 8,
            Self::Blue | Self::Hex => 0,
        }
    }

    fn value(self, rgb: u32) -> String {
        if self == Self::Hex {
            format!("{rgb:06X}")
        } else {
            format!("{:02X}", (rgb >> self.shift()) & 255)
        }
    }

    fn set(self, rgb: u32, value: u8) -> u32 {
        let shift = self.shift();
        (rgb & !(255 << shift)) | (u32::from(value) << shift)
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ColourCommand {
    Open(bool),
    Basic(usize),
    Custom(usize),
    Define,
    Add,
    Field(ColourField),
    Spectrum,
    Hue,
    Channel(ColourField),
    Apply,
    Cancel,
}

impl ColourCommand {
    pub(super) fn adjusts_with_pointer(self) -> bool {
        matches!(self, Self::Spectrum | Self::Hue | Self::Channel(_))
    }
}

pub(super) struct ColourForm {
    source: StyleSource,
    pattern: u64,
    reference: u64,
    display: u64,
    target_selected: bool,
    original: u32,
    rgb: u32,
    hue: f64,
    swatch: Option<ColourCommand>,
    expanded: bool,
    pub(super) field: Option<ColourField>,
    error: Option<&'static str>,
}

impl ColourForm {
    fn set_colour(&mut self, rgb: u32) {
        self.rgb = rgb;
        let (hue, saturation, _) = to_hsv(rgb);
        if saturation > 0.0 {
            self.hue = hue;
        }
    }
}

fn to_hsv(rgb: u32) -> (f64, f64, f64) {
    let [r, g, b] = classic::rgb(rgb).map(|value| f64::from(value) / 255.0);
    let max = r.max(g).max(b);
    let span = max - r.min(g).min(b);
    if span == 0.0 {
        return (0.0, 0.0, max);
    }
    let hue = if max == r {
        (g - b) / span
    } else if max == g {
        2.0 + (b - r) / span
    } else {
        4.0 + (r - g) / span
    };
    ((hue / 6.0).rem_euclid(1.0), span / max, max)
}

fn from_hsv(hue: f64, s: f64, v: f64) -> u32 {
    let hue = hue.rem_euclid(1.0) * 6.0;
    let c = v * s;
    let x = c * (1.0 - (hue.rem_euclid(2.0) - 1.0).abs());
    let [r, g, b] = match hue as usize {
        0 => [c, x, 0.0],
        1 => [x, c, 0.0],
        2 => [0.0, c, x],
        3 => [0.0, x, c],
        4 => [x, 0.0, c],
        _ => [c, 0.0, x],
    }
    .map(|component| ((component + v - c) * 255.0).round() as u32);
    (r << 16) | (g << 8) | b
}

impl Views {
    fn colour_bounds(&self) -> Rect {
        let expanded = matches!(&self.dialog, Some(Dialog::NoteColour(form)) if form.expanded);
        let width = if expanded { 530.0 } else { 260.0 };
        Rect::from_center_size(self.sections.dialog.center(), (width, 366.0))
    }

    fn colour_rect(&self, x: f64, y: f64, width: f64, height: f64) -> Rect {
        let bounds = self.colour_bounds();
        Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (width, height))
    }

    pub(super) fn colour_field_bounds(&self, field: ColourField) -> Rect {
        if field == ColourField::Hex {
            self.colour_rect(372.0, 300.0, 110.0, 22.0)
        } else {
            let row = (16 - field.shift()) / 8;
            self.colour_rect(459.0, 218.0 + f64::from(row) * 25.0, 50.0, 22.0)
        }
    }

    pub(super) fn commit_colour_field(&mut self) -> bool {
        let Some(Dialog::NoteColour(form)) = &mut self.dialog else {
            return true;
        };
        let Some(field) = form.field else {
            return true;
        };
        let text = self.editor.text().to_string();
        let text = text.trim();
        let rgb = if field == ColourField::Hex {
            u32::from_str_radix(text.trim_start_matches('#'), 16)
                .ok()
                .filter(|rgb| *rgb <= 0xffffff)
        } else {
            u8::from_str_radix(text, 16)
                .ok()
                .map(|value| field.set(form.rgb, value))
        };
        let Some(rgb) = rgb else {
            form.error = Some(if field == ColourField::Hex {
                "Enter an RGB value in hexadecimal"
            } else {
                "Enter a channel value from 00 to FF"
            });
            self.focus(NAME);
            return false;
        };
        form.set_colour(rgb);
        form.swatch = None;
        form.field = None;
        form.error = None;
        self.focus(TIMELINE);
        true
    }

    pub(super) fn note_colour_command(&mut self, action: ColourCommand) -> Result<(), String> {
        if let ColourCommand::Open(target_selected) = action {
            let Some(editor) = &self.style_editor else {
                return Ok(());
            };
            let Some(part) = editor.part() else {
                return Ok(());
            };
            let rgb = if target_selected {
                part.selected_colour
            } else {
                part.unselected_colour
            };
            let swatch = BASIC
                .iter()
                .position(|&colour| colour == rgb)
                .map(ColourCommand::Basic)
                .or_else(|| {
                    self.custom_note_colours
                        .iter()
                        .position(|&colour| colour == rgb)
                        .map(ColourCommand::Custom)
                });
            self.dialog = Some(Dialog::NoteColour(ColourForm {
                source: editor.source,
                pattern: editor.pattern,
                reference: editor.reference,
                display: editor.display as u64,
                target_selected,
                original: rgb,
                rgb,
                hue: to_hsv(rgb).0,
                swatch,
                expanded: false,
                field: None,
                error: None,
            }));
            self.focus_chrome(Command::NoteColour(
                swatch.unwrap_or(ColourCommand::Basic(0)),
            ));
            return Ok(());
        }
        if action == ColourCommand::Cancel {
            let target = self.colour_return_target();
            self.dismiss_dialog()?;
            if let Some(target) = target {
                self.focus_chrome(target);
            }
            return Ok(());
        }
        if !self.commit_colour_field() {
            return Ok(());
        }
        let Some(Dialog::NoteColour(form)) = &mut self.dialog else {
            return Ok(());
        };
        match action {
            ColourCommand::Basic(index) => {
                form.set_colour(BASIC[index]);
                form.swatch = Some(action);
                self.focus_chrome(Command::NoteColour(action));
            }
            ColourCommand::Custom(index) => {
                form.set_colour(self.custom_note_colours[index]);
                form.swatch = Some(action);
                self.focus_chrome(Command::NoteColour(action));
            }
            ColourCommand::Define => {
                form.expanded = true;
                self.focus_chrome(Command::NoteColour(ColourCommand::Field(ColourField::Red)));
            }
            ColourCommand::Add => {
                let slot = match form.swatch {
                    Some(ColourCommand::Custom(index)) => index,
                    _ => 0,
                };
                self.custom_note_colours[slot] = form.rgb;
                form.swatch = Some(ColourCommand::Custom(slot));
                self.focus_chrome(Command::NoteColour(ColourCommand::Custom(slot)));
            }
            ColourCommand::Field(field) => {
                let value = field.value(form.rgb);
                form.field = Some(field);
                self.editor.set_text(&value);
                self.focus(NAME);
                self.editor
                    .driver(&mut self.fonts, &mut self.layouts)
                    .select_all();
            }
            ColourCommand::Apply => {
                let target = form.target_selected;
                if form.rgb != form.original {
                    self.session.set_style_note_colour(
                        form.source,
                        form.pattern,
                        form.reference,
                        form.display,
                        target,
                        form.rgb,
                    )?;
                    self.refresh_documents()?;
                    self.refresh_style()?;
                    self.status = "Pattern Note Color".into();
                }
                self.dismiss_dialog()?;
                self.focus_chrome(Command::Menu(Menu::NoteColours));
            }
            _ => {}
        }
        Ok(())
    }

    fn colour_return_target(&self) -> Option<Command> {
        matches!(self.dialog, Some(Dialog::NoteColour(_)))
            .then_some(Command::Menu(Menu::NoteColours))
    }

    pub(super) fn point_note_colour(&mut self, action: ColourCommand) {
        let command = Command::NoteColour(action);
        let Some(bounds) = self
            .controls
            .iter()
            .find(|control| control.command == command)
            .map(|control| control.bounds)
        else {
            return;
        };
        let Some(Dialog::NoteColour(form)) = &mut self.dialog else {
            return;
        };
        let x = ((self.pointer.x - bounds.x0) / bounds.width()).clamp(0.0, 1.0);
        let y = ((self.pointer.y - bounds.y0) / bounds.height()).clamp(0.0, 1.0);
        let (_, saturation, value) = to_hsv(form.rgb);
        form.rgb = match action {
            ColourCommand::Spectrum => from_hsv(form.hue, x, 1.0 - y),
            ColourCommand::Hue => {
                form.hue = y;
                from_hsv(y, saturation, value)
            }
            ColourCommand::Channel(field) => {
                let fraction = classic::slider_fraction(bounds, self.pointer.x);
                field.set(form.rgb, (fraction * 255.0).round() as u8)
            }
            _ => return,
        };
        if matches!(action, ColourCommand::Channel(_)) {
            form.set_colour(form.rgb);
        }
        form.swatch = None;
    }

    pub(super) fn colour_palette_key(&mut self, key: &Key<&str>) -> bool {
        if !matches!(self.dialog, Some(Dialog::NoteColour(_))) {
            return false;
        }
        let action = match key {
            Key::Named(NamedKey::Escape) => ColourCommand::Cancel,
            Key::Named(NamedKey::Enter) => match self.chrome_focus {
                Some(Command::NoteColour(
                    action @ (ColourCommand::Cancel
                    | ColourCommand::Define
                    | ColourCommand::Add
                    | ColourCommand::Field(_)),
                )) => action,
                _ => ColourCommand::Apply,
            },
            _ => {
                let (index, limit, choice): (_, _, fn(usize) -> ColourCommand) =
                    match self.chrome_focus {
                        Some(Command::NoteColour(ColourCommand::Basic(index))) => {
                            (index, BASIC.len() - 1, ColourCommand::Basic)
                        }
                        Some(Command::NoteColour(ColourCommand::Custom(index))) => {
                            (index, 15, ColourCommand::Custom)
                        }
                        _ => return false,
                    };
                let next = match key {
                    Key::Named(NamedKey::Home) => 0,
                    Key::Named(NamedKey::End) => limit,
                    Key::Named(NamedKey::ArrowLeft) => index.saturating_sub(1),
                    Key::Named(NamedKey::ArrowRight) => (index + 1).min(limit),
                    Key::Named(NamedKey::ArrowUp) => index.saturating_sub(8),
                    Key::Named(NamedKey::ArrowDown) => (index + 8).min(limit),
                    Key::Named(NamedKey::Space) => index,
                    _ => return false,
                };
                choice(next)
            }
        };
        self.command(Command::NoteColour(action));
        true
    }

    pub(super) fn paint_note_colour(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::NoteColour(form)) = &self.dialog else {
            return;
        };
        let (rgb, hue, active, expanded, field, error) = (
            form.rgb,
            form.hue,
            form.swatch,
            form.expanded,
            form.field,
            form.error,
        );
        let bounds = self.colour_bounds();
        let rect = |x, y, width, height| {
            Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (width, height))
        };
        self.controls.clear();
        self.paint_dialog_frame(marks, bounds, "Color");
        let custom_colours = self.custom_note_colours;
        for (colours, title, y, custom) in [
            (BASIC.as_slice(), "Basic colors", 48.0, false),
            (custom_colours.as_slice(), "Custom colors", 216.0, true),
        ] {
            self.label_fit(marks, title, rect(9.0, y - 19.0, 150.0, 18.0), INK);
            for (index, &colour) in colours.iter().enumerate() {
                let action = if custom {
                    ColourCommand::Custom(index)
                } else {
                    ColourCommand::Basic(index)
                };
                let mut swatch = Control::new(
                    Command::NoteColour(action),
                    rect(
                        9.0 + (index % 8) as f64 * 30.0,
                        y + (index / 8) as f64 * 23.0,
                        27.0,
                        22.0,
                    ),
                    format!("{title} {} #{colour:06X}", index + 1),
                );
                swatch.selected = active == Some(action);
                swatch.widget = Widget::Swatch(colour);
                self.control(marks, swatch);
            }
        }
        self.control(
            marks,
            Control::new(
                Command::NoteColour(ColourCommand::Define),
                rect(9.0, 276.0, 238.0, 23.0),
                "Define Custom Colors >>",
            )
            .enabled(!expanded),
        );
        if expanded {
            classic::sunken(marks, rect(271.0, 31.0, 238.0, 29.0), classic::rgb(rgb));
            let spectrum = rect(271.0, 69.0, 198.0, 135.0);
            let hue_bar = rect(478.0, 69.0, 31.0, 135.0);
            const ROWS: usize = 24;
            const COLUMNS: usize = 32;
            for row in 0..ROWS {
                let y = row as f64 / ROWS as f64;
                let height = spectrum.height() / ROWS as f64;
                let top = spectrum.y0 + y * spectrum.height();
                marks.push(Mark::Rect(
                    Rect::new(hue_bar.x0, top, hue_bar.x1, top + height),
                    classic::rgb(from_hsv(y, 1.0, 1.0)),
                ));
                for column in 0..COLUMNS {
                    let x = column as f64 / COLUMNS as f64;
                    let left = spectrum.x0 + x * spectrum.width();
                    marks.push(Mark::Rect(
                        Rect::new(
                            left,
                            top,
                            left + spectrum.width() / COLUMNS as f64,
                            top + height,
                        ),
                        classic::rgb(from_hsv(hue, x, 1.0 - y)),
                    ));
                }
            }
            let (_, saturation, value) = to_hsv(rgb);
            let marker = (
                spectrum.x0 + saturation * spectrum.width(),
                spectrum.y0 + (1.0 - value) * spectrum.height(),
            );
            classic::focus(
                marks,
                Rect::from_center_size(marker, (10.0, 10.0)),
                if value > 0.6 { INK } else { WHITE },
            );
            let line = hue_bar.y0 + hue * hue_bar.height();
            marks.push(Mark::Rect(
                Rect::new(hue_bar.x0, line, hue_bar.x1, line + 2.0),
                WHITE,
            ));
            self.controls.push(Control::new(
                Command::NoteColour(ColourCommand::Spectrum),
                spectrum,
                "Custom color spectrum",
            ));
            self.controls.push(Control::new(
                Command::NoteColour(ColourCommand::Hue),
                hue_bar,
                "Hue",
            ));
            for (index, channel) in ColourField::CHANNELS.into_iter().enumerate() {
                let y = 218.0 + index as f64 * 25.0;
                self.label_fit(
                    marks,
                    channel.label(),
                    rect(271.0, y + 3.0, 55.0, 19.0),
                    INK,
                );
                let mut slider = Control::new(
                    Command::NoteColour(ColourCommand::Channel(channel)),
                    rect(330.0, y, 121.0, 22.0),
                    channel.label(),
                );
                slider.widget = Widget::Slider((((rgb >> channel.shift()) & 255) * 257) as u16);
                self.control(marks, slider);
            }
            self.label_fit(marks, "Hex", rect(271.0, 303.0, 80.0, 19.0), INK);
            for candidate in ColourField::CHANNELS.into_iter().chain([ColourField::Hex]) {
                let area = self.colour_field_bounds(candidate);
                let mut entry = Control::new(
                    Command::NoteColour(ColourCommand::Field(candidate)),
                    area,
                    candidate.value(rgb),
                );
                entry.widget = Widget::Field;
                if field == Some(candidate) && self.focus == NAME {
                    self.paint_field(marks, area, true, &self.window.clone());
                    self.controls.push(entry);
                } else {
                    self.control(marks, entry);
                }
            }
            self.control(
                marks,
                Control::new(
                    Command::NoteColour(ColourCommand::Add),
                    rect(270.0, 331.0, 240.0, 23.0),
                    "Add to Custom Colors",
                ),
            );
        }
        if let Some(message) = error {
            self.label_fit(marks, message, rect(9.0, 302.0, 242.0, 18.0), [146, 13, 13]);
        }
        for (action, text, x) in [
            (ColourCommand::Apply, "OK", 9.0),
            (ColourCommand::Cancel, "Cancel", 94.0),
        ] {
            self.control(
                marks,
                Control::new(
                    Command::NoteColour(action),
                    rect(x, 331.0, 78.0, 23.0),
                    text,
                ),
            );
        }
    }
}
