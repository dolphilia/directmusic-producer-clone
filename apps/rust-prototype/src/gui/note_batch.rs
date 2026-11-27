use super::*;

pub(super) const BATCH_FIELDS: [&str; 5] = ["Start", "End", "Min", "Max", "Strength"];
const BATCH_LIMITS: [(i32, i32); 5] = [(-1000, 1000), (-1000, 1000), (1, 127), (1, 127), (0, 100)];

pub(super) struct NoteBatchForm {
    pub(super) options: NoteBatch,
    pub(super) values: [String; 5],
    pub(super) field: Option<usize>,
    pub(super) popup: bool,
    pub(super) has_selection: bool,
}

fn field_text(field: usize, value: i32) -> String {
    if field < 2 {
        format!("{value:+}")
    } else {
        value.to_string()
    }
}

impl NoteBatchForm {
    pub(super) fn field_enabled(&self, field: usize) -> bool {
        match field {
            0..=1 => self.options.velocity && !self.options.limit,
            2..=3 => self.options.velocity && self.options.limit,
            _ => !self.options.velocity,
        }
    }

    fn number(&self, field: usize, active: Option<&str>) -> Option<i32> {
        let text = active
            .filter(|_| self.field == Some(field))
            .unwrap_or(&self.values[field]);
        let (low, high) = BATCH_LIMITS[field];
        Some(
            text.parse::<i64>()
                .ok()?
                .clamp(i64::from(low), i64::from(high)) as i32,
        )
    }

    fn edited(&self, active: Option<&str>) -> Option<NoteBatch> {
        let mut options = self.options;
        if !options.velocity {
            options.strength = self.number(4, active)?;
        } else if options.limit {
            options.minimum = self.number(2, active)?;
            options.maximum = self.number(3, active)?;
            if options.minimum > options.maximum {
                return None;
            }
        } else {
            options.start = self.number(0, active)?;
            options.end = self.number(1, active)?;
        }
        Some(options)
    }
}

impl Views {
    pub(super) fn note_batch_rect(&self, velocity: bool) -> Rect {
        let center = self.sections.dialog.center();
        Rect::from_center_size(center, (460.0, if velocity { 226.0 } else { 234.0 }))
    }

    pub(super) fn note_batch_field_rect(&self, velocity: bool, field: usize) -> Rect {
        let panel = self.note_batch_rect(velocity);
        let (x, y) = match field {
            0 => (146.0, 130.0),
            1 => (253.0, 130.0),
            2 => (146.0, 177.0),
            3 => (253.0, 177.0),
            _ => (299.0, 192.0),
        };
        Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (53.0, 22.0))
    }

    pub(super) fn open_note_batch(&mut self, velocity: bool) {
        let Some(window) = self
            .active_window()
            .filter(|window| window.part().is_some())
        else {
            return;
        };
        let has_selection = !window.selected_notes.is_empty();
        let mut options = self.workspace.note_batches[usize::from(velocity)];
        options.velocity = velocity;
        options.limit = false;
        options.percent = true;
        [options.starts, options.durations] = window.quantize_changes;
        if options.target == 1 && !has_selection {
            options.target = 2;
        }
        let numbers = [
            options.start,
            options.end,
            options.minimum,
            options.maximum,
            options.strength,
        ];
        let values = std::array::from_fn(|field| field_text(field, numbers[field]));
        self.dialog = Some(Dialog::NoteBatch(NoteBatchForm {
            options,
            values,
            field: None,
            popup: false,
            has_selection,
        }));
        self.focus_chrome(Command::NoteBatchTarget(options.target));
    }

    pub(super) fn sync_note_batch_field(&mut self) {
        if self.focus == NAME
            && let Some(Dialog::NoteBatch(form)) = &mut self.dialog
            && let Some(field) = form.field
        {
            form.values[field] = self.editor.text().to_string();
        }
    }

    pub(super) fn select_note_batch_field(&mut self, field: usize) {
        self.sync_note_batch_field();
        let Some(Dialog::NoteBatch(form)) = &mut self.dialog else {
            return;
        };
        if !form.field_enabled(field) {
            return;
        }
        form.field = Some(field);
        self.editor.set_text(&form.values[field]);
        self.focus(NAME);
        self.editor
            .driver(&mut self.fonts, &mut self.layouts)
            .select_all();
    }

    pub(super) fn step_note_batch_field(&mut self, field: usize, up: bool) {
        self.sync_note_batch_field();
        let Some(Dialog::NoteBatch(form)) = &self.dialog else {
            return;
        };
        if !form.field_enabled(field) {
            return;
        }
        let (low, high) = BATCH_LIMITS[field];
        let value =
            (form.number(field, None).unwrap_or(0) + if up { 1 } else { -1 }).clamp(low, high);
        self.select_note_batch_field(field);
        self.editor.set_text(&field_text(field, value));
        self.editor
            .driver(&mut self.fonts, &mut self.layouts)
            .select_all();
    }

    pub(super) fn edit_note_batch(&mut self, change: impl FnOnce(&mut NoteBatch)) {
        self.sync_note_batch_field();
        if let Some(Dialog::NoteBatch(form)) = &mut self.dialog {
            change(&mut form.options);
        }
    }

    pub(super) fn toggle_note_batch_divisions(&mut self) {
        self.sync_note_batch_field();
        if let Some(Dialog::NoteBatch(form)) = &mut self.dialog {
            form.popup = !form.popup;
            let focus = if form.popup {
                Command::NoteBatchDivision(form.options.divisions)
            } else {
                Command::NoteBatchDivisions
            };
            self.focus_chrome(focus);
        }
    }

    pub(super) fn move_note_batch_choice(&mut self, up: bool) {
        if let Some(Command::NoteBatchDivision(value)) = self.chrome_focus {
            self.focus_chrome(Command::NoteBatchDivision(
                (value + if up { -1 } else { 1 }).clamp(1, 24),
            ));
        }
    }

    pub(super) fn choose_note_batch_division(&mut self, value: i32) {
        if let Some(Dialog::NoteBatch(form)) = &mut self.dialog {
            form.options.divisions = value;
            form.popup = false;
            self.focus_chrome(Command::NoteBatchDivisions);
        }
    }

    pub(super) fn note_batch_valid(&self, form: &NoteBatchForm) -> bool {
        let active = (self.focus == NAME).then(|| self.editor.text().to_string());
        form.edited(active.as_deref()).is_some()
    }

    pub(super) fn answer_note_batch(&mut self, answer: Answer) -> Result<(), String> {
        if answer == Answer::Cancel {
            return self.dismiss_dialog();
        }
        self.sync_note_batch_field();
        let Some(Dialog::NoteBatch(form)) = &self.dialog else {
            return Ok(());
        };
        let Some(options) = form.edited(None) else {
            return Ok(());
        };
        let Some(window) = self.active_window() else {
            return self.dismiss_dialog();
        };
        let Some(part) = window.part() else {
            return self.dismiss_dialog();
        };
        let mut selection: Vec<_> = window.selected_notes.iter().copied().collect();
        self.dismiss_dialog()?;
        self.session
            .apply_note_batch(part, options, &mut selection)?;
        self.replace_note_selection(selection);
        if !options.velocity
            && let Some(window) = self.active_window_mut()
        {
            window.quantize_changes = [options.starts, options.durations];
        }
        self.workspace.note_batches[usize::from(options.velocity)] = options;
        self.reload()?;
        self.status = if options.velocity {
            "Edit Velocity"
        } else {
            "Quantize"
        }
        .into();
        Ok(())
    }
}
