use super::*;
use crate::bridge::{StyleDisplay, StyleNote, StylePart, StylePattern, StyleSource};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum StyleCommand {
    Open(StyleSource),
    Close,
    Pattern(u64),
    Part(u64),
    Display(usize),
    AddDisplay,
    RemoveDisplay,
    NewPattern(bool),
    Unique,
    Play(bool),
    Stop,
    Roll,
    Note(u64),
    Delete,
    NoteVariations,
    ToggleNoteVariation(u8),
    Choices,
    EditChoices(u8),
    Groove,
    EditBand(BandAddress),
    DefaultBand(u64),
    NewBand,
    MotifSpan,
    MotifBoundary(u8),
}

#[derive(Clone, Copy)]
struct StyleDrag {
    origin: Point,
    original: StyleNote,
    current: StyleNote,
    edge: u8,
}

pub(super) struct StyleEditor {
    pub(super) source: StyleSource,
    pub(super) patterns: Vec<StylePattern>,
    pub(super) pattern: u64,
    pub(super) parts: Vec<StylePart>,
    pub(super) reference: u64,
    pub(super) display: usize,
    pub(super) displays: Vec<StyleDisplay>,
    pub(super) notes: Vec<StyleNote>,
    pub(super) selected: Option<u64>,
    pub(super) choices: bool,
    motif_token: Option<u64>,
    drag: Option<StyleDrag>,
    last_empty: Option<(Point, Instant)>,
}

impl StyleEditor {
    pub(super) fn part(&self) -> Option<StylePart> {
        let mut part = self
            .parts
            .iter()
            .find(|part| part.reference == self.reference)
            .copied()?;
        if let Some(display) = self.displays.get(self.display) {
            part.unselected_colour = display.unselected_colour;
            part.selected_colour = display.selected_colour;
        }
        Some(part)
    }

    pub(super) fn note_visible(&self, note: StyleNote) -> bool {
        !self.source.embedded()
            || self
                .displays
                .get(self.display)
                .is_none_or(|display| note.variations & display.variations != 0)
    }

    pub(super) fn note(&self) -> Option<StyleNote> {
        self.notes
            .iter()
            .find(|note| Some(note.index) == self.selected)
            .copied()
    }

    pub(super) fn length(&self) -> i64 {
        self.part()
            .map_or(3072, |part| {
                QUARTER * 4 * i64::from(part.beats) * i64::from(part.measures)
                    / i64::from(part.denominator.max(1))
            })
            .max(1)
    }

    pub(super) fn top_pitch(&self) -> u8 {
        self.notes
            .iter()
            .filter(|note| note.pitch <= 127)
            .map(|note| note.pitch)
            .max()
            .map_or(72, |pitch| pitch.saturating_add(3).min(127))
    }

    pub(super) fn note_bounds(&self, roll: Rect, value: StyleNote) -> Rect {
        let x = |tick: i64| roll.x0 + tick as f64 * roll.width() / self.length() as f64;
        let y = roll.y0 + (i32::from(self.top_pitch()) - i32::from(value.pitch)) as f64 * 12.0;
        let begin = x(value.tick);
        Rect::new(
            begin,
            y + 1.0,
            x(value.tick + i64::from(value.duration)).max(begin + 3.0),
            y + 11.0,
        )
        .intersect(roll)
    }

    pub(super) fn drawn_note(&self, note: StyleNote) -> StyleNote {
        self.drag
            .filter(|drag| drag.original.index == note.index)
            .map_or(note, |drag| drag.current)
    }
}

impl Views {
    pub(super) fn style_editor_bounds(&self) -> Rect {
        self.dls_editor_bounds()
    }

    pub(super) fn style_roll_bounds(&self) -> Rect {
        let frame = self.style_editor_bounds();
        let left = frame.x0 + 12.0 + (frame.width() * 0.26).min(189.0);
        Rect::new(
            left + 35.0,
            frame.y0 + 99.0,
            frame.x1 - 11.0,
            frame.y1 - 21.0,
        )
    }

    pub(super) fn open_style(&mut self, source: StyleSource) -> Result<(), String> {
        self.property_focus_lost();
        if self.dialog.is_some() {
            return Ok(());
        }
        if source.embedded() && self.workspace.active != Some(source.document) {
            self.activate(Some(source.document))?;
        }
        self.close_script()?;
        self.close_extension()?;
        self.close_chord_map()?;
        self.close_wave()?;
        self.close_dls_editor()?;
        self.close_band_child();
        let patterns = self.session.style_patterns(source)?;
        self.style_editor = Some(StyleEditor {
            source,
            patterns,
            pattern: 0,
            parts: Vec::new(),
            reference: 0,
            display: 0,
            displays: Vec::new(),
            notes: Vec::new(),
            selected: None,
            choices: false,
            motif_token: None,
            drag: None,
            last_empty: None,
        });
        self.workspace.tree = Some(source.document);
        self.focus(TIMELINE);
        self.refresh_style()
    }

    pub(super) fn close_style(&mut self) -> Result<(), String> {
        if self.style_editor.take().is_some() {
            self.focus(TIMELINE);
            self.session.stop_audition()?;
            self.load_property_field()?;
        }
        Ok(())
    }

    pub(super) fn refresh_style(&mut self) -> Result<(), String> {
        let Some(editor) = &mut self.style_editor else {
            return Ok(());
        };
        editor.patterns = self.session.style_patterns(editor.source)?;
        if editor.patterns.is_empty() {
            editor.parts.clear();
            editor.displays.clear();
            editor.notes.clear();
            return Ok(());
        }
        if !editor
            .patterns
            .iter()
            .any(|row| row.index == editor.pattern)
        {
            editor.pattern = editor.patterns[0].index;
        }
        editor.parts = self.session.style_parts(editor.source, editor.pattern)?;
        if editor.part().is_none() {
            editor.reference = editor.parts.first().map_or(0, |row| row.reference);
        }
        editor.notes = if editor.part().is_some() {
            editor.displays =
                self.session
                    .style_displays(editor.source, editor.pattern, editor.reference)?;
            editor.display = editor.display.min(editor.displays.len().saturating_sub(1));
            self.session
                .style_notes(editor.source, editor.pattern, editor.reference)?
        } else {
            editor.displays.clear();
            editor.display = 0;
            Vec::new()
        };
        if editor.note().is_none() {
            editor.selected = None;
        }
        Ok(())
    }

    pub(super) fn style_command(&mut self, command: StyleCommand) -> Result<(), String> {
        if let StyleCommand::Open(source) = command {
            return self.open_style(source);
        }
        if command == StyleCommand::Close {
            return self.close_style();
        }
        let Some(editor) = &mut self.style_editor else {
            return Ok(());
        };
        let (source, pattern, part) = (editor.source, editor.pattern, editor.reference);
        match command {
            StyleCommand::Pattern(index) => {
                editor.pattern = index;
                editor.reference = 0;
                editor.display = 0;
                editor.selected = None;
                editor.choices = false;
                self.refresh_style()?;
            }
            StyleCommand::Part(index) => {
                editor.reference = index;
                editor.display = 0;
                editor.selected = None;
                self.refresh_style()?;
            }
            StyleCommand::Display(index) => {
                if index < editor.displays.len() {
                    editor.display = index;
                    editor.selected = None;
                    editor.drag = None;
                }
            }
            StyleCommand::AddDisplay => {
                let variations = editor
                    .displays
                    .get(editor.display)
                    .map_or(u32::MAX, |display| display.variations);
                self.session.add_pattern_display(source, part, variations)?;
                self.refresh_style()?;
                self.refresh_documents()?;
                self.status = "Add Pattern Part Display".into();
            }
            StyleCommand::RemoveDisplay => {
                self.dialog = Some(Dialog::DeletePatternDisplay {
                    source,
                    reference: part,
                    index: editor.display as u64,
                    multiple: editor.displays.len() > 1,
                });
                self.focus_chrome(Command::Answer(Answer::Cancel));
            }
            StyleCommand::NewPattern(motif) => self.begin_input(
                InputKind::StylePattern(source, motif),
                if motif { "Motif" } else { "Pattern" },
            ),
            StyleCommand::Unique => {
                self.session.unshare_style_part(source, pattern, part)?;
                self.refresh_style()?;
                self.refresh_documents()?;
                self.status = "Make Part Unique".into();
            }
            StyleCommand::Play(looping) => {
                let motif = editor
                    .patterns
                    .iter()
                    .any(|row| row.index == pattern && row.motif);
                let previous = editor.motif_token;
                self.prepare_audio_output()?;
                if motif && !looping {
                    if let Some(token) = previous {
                        self.session.stop_motif(token)?;
                    }
                    let host = self.workspace.sounding.or(self.workspace.primary);
                    let token = self.session.launch_motif(
                        source.document,
                        pattern,
                        host,
                        self.cursor,
                        0,
                    )?;
                    if let Some(editor) = &mut self.style_editor {
                        editor.motif_token = Some(token);
                    }
                    self.status = "Motif audition".into();
                } else {
                    self.session.audition_style(source, pattern, 0, looping)?;
                    self.status = "Pattern audition".into();
                }
            }
            StyleCommand::Stop => {
                if let Some(token) = editor.motif_token.take() {
                    self.session.stop_motif(token)?;
                }
                self.session.stop_audition()?;
            }
            StyleCommand::EditBand(address) => {
                self.open_band_child(source.document, address, None)?
            }
            StyleCommand::DefaultBand(band) => {
                self.session.set_style_default_band(source.document, band)?;
                self.refresh_documents()?;
            }
            StyleCommand::NewBand => {
                self.begin_input(InputKind::StyleBand(source.document), "Band")
            }
            StyleCommand::MotifSpan => {
                let timing = self.session.motif_timing(source.document, pattern)?;
                let repeats = if timing.repeats == u32::MAX {
                    "Infinite".to_owned()
                } else {
                    timing.repeats.to_string()
                };
                let text = format!(
                    "{} {} {} {repeats}",
                    timing.start, timing.loop_start, timing.loop_end
                );
                self.begin_input(InputKind::MotifSpan(source.document, pattern), &text);
            }
            StyleCommand::MotifBoundary(mode) => {
                self.session
                    .set_motif_boundary(source.document, pattern, mode)?;
                self.refresh_documents()?;
            }
            StyleCommand::Groove => {
                if let Some(row) = editor.patterns.iter().find(|row| row.index == pattern) {
                    let text = format!("{} {}", row.groove_low, row.groove_high);
                    self.begin_input(InputKind::StyleGroove(source, pattern), &text);
                }
            }
            StyleCommand::Note(index) => editor.selected = Some(index),
            StyleCommand::Delete => {
                if let Some(note) = editor.note() {
                    self.update_pattern_note(2, note, false)?;
                }
            }
            StyleCommand::Choices => editor.choices = !editor.choices,
            StyleCommand::EditChoices(row) => {
                if let Some(part) = editor.part() {
                    self.begin_input(
                        InputKind::StyleChoices(source, pattern, part.reference, row),
                        &format!("{:08X}", part.choices[row as usize]),
                    );
                }
            }
            StyleCommand::ToggleNoteVariation(bit) => {
                if let Some(mut note) = editor.note() {
                    note.variations ^= 1 << bit;
                    if note.variations != 0 {
                        self.update_pattern_note(1, note, false)?;
                    }
                }
            }
            StyleCommand::NoteVariations => {
                let anchor = self
                    .controls
                    .iter()
                    .find(|control| control.command == Command::Style(command))
                    .map_or(self.pointer, |control| {
                        Point::new(control.bounds.x0, control.bounds.y1)
                    });
                self.menu = Some((Menu::StyleNoteVariations, anchor));
            }
            StyleCommand::Roll => {}
            StyleCommand::Open(..) | StyleCommand::Close => unreachable!(),
        }
        Ok(())
    }

    fn update_pattern_note(
        &mut self,
        operation: u8,
        note: StyleNote,
        snap: bool,
    ) -> Result<(), String> {
        let Some(editor) = &mut self.style_editor else {
            return Ok(());
        };
        let index = self.session.update_style_note(
            editor.source,
            editor.pattern,
            editor.reference,
            operation,
            &note,
            snap,
        )?;
        editor.selected = (index != u64::MAX).then_some(index);
        self.refresh_style()?;
        self.refresh_documents()?;
        Ok(())
    }

    pub(super) fn press_style_roll(&mut self, command: Command) {
        let roll = self.style_roll_bounds();
        let Some(editor) = &mut self.style_editor else {
            return;
        };
        match command {
            Command::Style(StyleCommand::Note(index)) => {
                editor.selected = Some(index);
                editor.last_empty = None;
                if let Some(original) = editor.note() {
                    let bounds = editor.note_bounds(roll, original);
                    let edge = if bounds.width() < 7.0 {
                        0
                    } else if bounds.x1 - self.pointer.x < 4.0 {
                        2
                    } else if self.pointer.x - bounds.x0 < 4.0 {
                        1
                    } else {
                        0
                    };
                    editor.drag = Some(StyleDrag {
                        origin: self.pointer,
                        original,
                        current: original,
                        edge,
                    });
                }
            }
            Command::Style(StyleCommand::Roll) => editor.selected = None,
            _ => {}
        }
    }

    pub(super) fn preview_style_roll(&mut self) {
        let roll = self.style_roll_bounds();
        let Some(editor) = &mut self.style_editor else {
            return;
        };
        let length = editor.length();
        let Some(drag) = &mut editor.drag else {
            return;
        };
        let delta = self.pointer - drag.origin;
        let ticks = (delta.x * length as f64 / roll.width()).round() as i64;
        if let Ok((tick, duration)) = self.session.style_drag_timing(
            editor.source,
            (editor.pattern, editor.reference),
            drag.original.index,
            ticks,
            drag.edge,
            self.modifiers.alt_key(),
        ) {
            drag.current.tick = tick;
            drag.current.duration = duration;
        }
        if drag.edge == 0 {
            drag.current.pitch =
                (f64::from(drag.original.pitch) - (delta.y / 12.0).round()).clamp(0.0, 127.0) as u8;
        }
    }

    pub(super) fn release_style_roll(&mut self) -> bool {
        let roll = self.style_roll_bounds();
        let Some(editor) = &mut self.style_editor else {
            return false;
        };
        let next = if let Some(drag) = editor.drag.take() {
            if drag.original == drag.current {
                return true;
            }
            (1, drag.current)
        } else if self.pressed == Some(Command::Style(StyleCommand::Roll))
            && roll.contains(self.pointer)
        {
            let Some(part) = editor.part() else {
                return true;
            };
            let now = Instant::now();
            let double = editor.last_empty.is_some_and(|(point, at)| {
                (self.pointer - point).hypot() < 6.0
                    && now.duration_since(at) < Duration::from_millis(450)
            });
            editor.last_empty = (!double).then_some((self.pointer, now));
            if !double {
                return true;
            }
            let tick =
                ((self.pointer.x - roll.x0) * editor.length() as f64 / roll.width()).floor() as i64;
            let pitch = editor
                .top_pitch()
                .saturating_sub(((self.pointer.y - roll.y0) / 12.0).floor() as u8);
            let grid =
                (QUARTER * 4 / i64::from(part.denominator.max(1)) / i64::from(part.grids.max(1)))
                    .max(2);
            (
                0,
                StyleNote {
                    index: 0,
                    tick,
                    duration: (grid - 1) as i32,
                    variations: 1,
                    pitch,
                    velocity: 96,
                },
            )
        } else {
            return false;
        };
        let result =
            self.update_pattern_note(next.0, next.1, next.0 == 0 && !self.modifiers.alt_key());
        self.report(result, "Pattern Note");
        true
    }
}
