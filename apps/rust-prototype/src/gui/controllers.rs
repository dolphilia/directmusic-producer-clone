use super::*;

pub(super) const CURVE_PROPERTIES_HEIGHT: f64 = 290.0;
pub(super) const CURVE_SHAPES: [&str; 5] =
    ["Linear", "Instant", "Exponential", "Logarithmic", "Sine"];

impl Views {
    pub(super) fn open_controller_form(&mut self) {
        self.dialog = Some(Dialog::Controller(ControllerForm {
            choice: 0,
            offset: 0,
            popup: false,
            error: None,
        }));
        self.focus_chrome(Command::ControllerPopup);
    }

    pub(super) fn toggle_controller_popup(&mut self) {
        if let Some(Dialog::Controller(form)) = &mut self.dialog {
            form.popup = !form.popup;
            if form.popup {
                form.offset = form
                    .choice
                    .saturating_sub(CC_CHOICE_ROWS / 2)
                    .min(Controller::COUNT - CC_CHOICE_ROWS);
                self.chrome_focus = Some(Command::ChooseController(form.choice));
            }
        }
    }

    pub(super) fn close_controller_popup(&mut self) -> bool {
        if let Some(Dialog::Controller(form)) = &mut self.dialog
            && form.popup
        {
            form.popup = false;
            self.focus_chrome(Command::ControllerPopup);
            true
        } else {
            false
        }
    }

    pub(super) fn choose_controller(&mut self, choice: usize) {
        if let Some(Dialog::Controller(form)) = &mut self.dialog {
            form.choice = choice;
            form.popup = false;
            form.error = None;
            if matches!(choice, 3 | 4) {
                self.editor.set_text("0");
                self.focus(NAME);
            } else {
                self.focus_chrome(Command::ControllerPopup);
            }
        }
    }

    pub(super) fn scroll_controller_choices(&mut self, delta: i16) {
        if let Some(Dialog::Controller(form)) = &mut self.dialog
            && form.popup
        {
            form.offset = form
                .offset
                .saturating_add_signed(isize::from(delta))
                .min(Controller::COUNT - CC_CHOICE_ROWS);
        }
    }

    pub(super) fn wheel_controller_choices(&mut self, scroll: MouseScrollDelta) -> bool {
        if !matches!(self.dialog, Some(Dialog::Controller(ref form)) if form.popup) {
            return false;
        }
        let amount = match scroll {
            MouseScrollDelta::LineDelta(_, y) => -y as i16,
            MouseScrollDelta::PixelDelta(point) => -(point.y / 24.0).round() as i16,
        };
        self.scroll_controller_choices(amount);
        true
    }

    pub(super) fn move_controller_choice(&mut self, delta: i16) {
        if let Some(Dialog::Controller(form)) = &mut self.dialog
            && form.popup
        {
            let current = match self.chrome_focus {
                Some(Command::ChooseController(index)) => index,
                _ => form.choice,
            };
            let index = current
                .saturating_add_signed(isize::from(delta))
                .min(Controller::COUNT - 1);
            self.chrome_focus = Some(Command::ChooseController(index));
            form.offset = form
                .offset
                .clamp(index.saturating_sub(CC_CHOICE_ROWS - 1), index)
                .min(Controller::COUNT - CC_CHOICE_ROWS);
        }
    }

    pub(super) fn submit_controller(&mut self) -> Result<(), String> {
        let Some(Dialog::Controller(form)) = &mut self.dialog else {
            return Ok(());
        };
        let mut controller = Controller::from_choice(form.choice);
        if matches!(controller.kind, 7 | 8) {
            let Ok(number @ 0..=16383) = self.editor.text().to_string().parse::<u16>() else {
                form.error = Some("Enter an RPN/NRPN number from 0 to 16383".into());
                return Ok(());
            };
            controller.parameter = (number / 128) * 256 + number % 128;
        }
        let Some(part) = self.active_window().and_then(|win| win.part()) else {
            return self.dismiss_dialog();
        };
        self.session.add_sequence_controller(part, controller)?;
        self.dismiss_dialog()?;
        self.reload()?;
        self.status = format!("Added {}", controller.label());
        Ok(())
    }

    pub(super) fn toggle_cc(&mut self, id: DocumentId) -> Result<(), String> {
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        if let Some(win) = self.active_window_mut()
            && !win.controllers.is_empty()
            && let Some(part) = win.selected_part
            && !win.expanded_cc.remove(&part)
        {
            win.expanded_cc.insert(part);
        }
        self.focus(TIMELINE);
        Ok(())
    }

    pub(super) fn press_curve(&mut self, controller: Controller, row: Rect) {
        let x0 = self.sections.timeline.x0;
        if self.pointer.x < x0 {
            return;
        }
        let at = self.tick_at_pointer(x0);
        self.cursor = at;
        let Some(win) = self.active_window() else {
            return;
        };
        let snap = win.snap;
        let Some(part) = win.part() else {
            return;
        };
        let previous_selection = self.selected_curve;
        if self.armed_curve == Some(controller) {
            let tick = self
                .session
                .snap_sequence(part.track, at, snap)
                .unwrap_or(at);
            let length = self.session.length();
            if tick >= length {
                return;
            }
            let start = curve_value_at(controller, row, self.pointer.y);
            self.curve_drag = Some(CurveDrag {
                preview: Curve {
                    track: part.track,
                    channel: part.channel,
                    controller,
                    tick,
                    start,
                    end: start,
                    shape: 4,
                    flags: 1,
                    supported: true,
                    ..Curve::default()
                },
                start: self.pointer,
                lane: row,
            });
            self.selected_curve = None;
        } else {
            self.selected_curve = win
                .curves
                .iter()
                .find(|curve| {
                    curve.controller == controller
                        && at >= curve.tick
                        && at <= curve.tick + curve.length
                })
                .map(|curve| curve.index);
        }
        if previous_selection != self.selected_curve {
            self.curve_field = None;
            self.curve_options = None;
        }
        self.replace_note_selection([]);
    }

    pub(super) fn update_curve_preview(&mut self) {
        let snap = self
            .active_window()
            .map_or(SnapMode::Grid, |window| window.snap);
        let pointer = self.pointer;
        let at = self.tick_at_pointer(self.sections.timeline.x0);
        let Some(drag) = &mut self.curve_drag else {
            return;
        };
        if drag.start.distance(pointer) < 2.0 {
            drag.preview.length = 0;
            return;
        }
        let length = self.session.length();
        let curve = &mut drag.preview;
        let dragged_ticks = if snap == SnapMode::None {
            at - curve.tick
        } else {
            ((pointer.x - drag.start.x) * QUARTER as f64 / self.pixels_per_beat).round() as i64
        };
        curve.length = dragged_ticks.clamp(1, length - curve.tick);
        curve.end = curve_value_at(curve.controller, drag.lane, pointer.y);
        curve.reset_length = length
            - curve.tick
            - if curve.controller.kind == 3 {
                0
            } else {
                curve.length
            };
    }

    pub(super) fn commit_new_curve(&mut self, drag: CurveDrag) -> Result<(), String> {
        self.armed_curve = None;
        if drag.preview.length > 0 {
            self.selected_curve = Some(self.session.write_sequence_curve(drag.preview, true)?);
            self.reload()?;
        }
        Ok(())
    }

    pub(super) fn curve_for_properties(&self) -> Option<Curve> {
        if self.workspace.properties != self.workspace.active {
            return None;
        }
        let selected = self.selected_curve?;
        self.active_window()?
            .curves
            .iter()
            .copied()
            .find(|curve| curve.index == selected)
    }

    pub(super) fn properties_bounds(&self) -> Rect {
        let mut bounds = self.sections.properties;
        if self.curve_for_properties().is_some() {
            bounds.y1 = bounds.y0 + CURVE_PROPERTIES_HEIGHT;
        } else if self.workspace.properties_page == PropertiesPage::Loop {
            bounds.y1 = bounds.y0 + super::loop_properties::LOOP_PROPERTIES_HEIGHT;
        } else if self.workspace.properties_page == PropertiesPage::Boundary {
            bounds.y1 = bounds.y0 + super::segment_timing::BOUNDARY_PROPERTIES_HEIGHT;
        } else if self.workspace.properties_page == PropertiesPage::Segment
            && self.workspace.properties.is_some()
        {
            bounds.y1 = bounds.y0 + 231.0;
        }
        bounds
    }

    pub(super) fn curve_field_label(field: u8) -> &'static str {
        const LABELS: [&str; 19] = [
            "Start Time Bar",
            "Start Time Beat",
            "Start Time Grid",
            "Start Time Tick",
            "End Time Bar",
            "End Time Beat",
            "End Time Grid",
            "End Time Tick",
            "Duration Bar",
            "Duration Beat",
            "Duration Grid",
            "Duration Tick",
            "Reset Duration Bar",
            "Reset Duration Beat",
            "Reset Duration Grid",
            "Reset Duration Tick",
            "Start Value",
            "End Value",
            "Reset Value",
        ];
        LABELS[field as usize]
    }

    pub(super) fn curve_field_rect(panel: Rect, field: u8) -> Rect {
        let (x, y, width) = match field {
            16 => (85.0, 149.0, 44.0),
            17 => (85.0, 173.0, 44.0),
            18 => (92.0, 80.0, 54.0),
            _ => {
                let x = 82.0 + f64::from(field % 4) * 59.0;
                let y = if field >= 12 {
                    126.0
                } else {
                    72.0 + f64::from(field / 4) * 24.0
                };
                (x, y, 42.0)
            }
        };
        Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, 20.0))
    }

    pub(super) fn curve_field_value(&self, curve: &Curve, field: u8) -> Result<i64, String> {
        match field {
            16 => Ok(i64::from(curve.start)),
            17 => Ok(i64::from(curve.end)),
            18 => Ok(i64::from(curve.reset)),
            _ => self
                .session
                .curve_time_fields(curve, field / 4)
                .map(|values| values[usize::from(field % 4)]),
        }
    }

    pub(super) fn select_curve_field(&mut self, field: u8) -> Result<(), String> {
        let Some(curve) = self.curve_for_properties() else {
            return Ok(());
        };
        self.focus(TIMELINE);
        let value = self.curve_field_value(&curve, field)?;
        self.curve_field = Some(field);
        self.curve_options = None;
        self.editor.set_text(&value.to_string());
        self.focus(NAME);
        Ok(())
    }

    pub(super) fn edit_curve_number(
        &mut self,
        mut curve: Curve,
        field: u8,
        input: &str,
        delta: i64,
    ) -> Result<(), String> {
        let number = input
            .trim()
            .parse::<i64>()
            .ok()
            .and_then(|value| value.checked_add(delta))
            .ok_or_else(|| "Enter a valid Curve number".to_owned())?;
        if number == self.curve_field_value(&curve, field)? {
            return Ok(());
        }
        if field >= 16 {
            let (min, max) = curve.controller.range();
            let value = if field == 18 {
                if !(i64::from(min)..=i64::from(max)).contains(&number) {
                    return Err(format!("Reset Value must be from {min} to {max}"));
                }
                number as i16
            } else {
                let min = if curve.controller.kind == 3 {
                    -8191
                } else {
                    min
                };
                number.clamp(i64::from(min), i64::from(max)) as i16
            };
            match field {
                16 => curve.start = value,
                17 => curve.end = value,
                _ => curve.reset = value,
            }
        } else {
            let row = field / 4;
            let column = usize::from(field % 4);
            let (min, max) = match (row >= 2, column) {
                (_, 3) => (-3071, 3071),
                (false, 0) => (-100_000_000, 100_000_000),
                (true, 0) => (0, 100_000_000),
                (false, 1) => (1, 255),
                (true, 1) => (0, 255),
                (false, _) => (1, 3071),
                (true, _) => (0, 3071),
            };
            if !(min..=max).contains(&number) {
                return Err(format!(
                    "{} must be from {min} to {max}",
                    Self::curve_field_label(field)
                ));
            }
            let mut values = self.session.curve_time_fields(&curve, row)?;
            values[column] = number;
            let tick = self.session.curve_tick(&curve, row, values)?;
            match row {
                0 => curve.tick = tick,
                1 => curve.length = tick - curve.tick,
                2 => curve.length = tick,
                _ => curve.reset_length = tick,
            }
            if !(0..=i64::from(i32::MAX)).contains(&curve.length)
                || !(0..=i64::from(i32::MAX)).contains(&curve.reset_length)
                || i32::try_from(curve.tick).is_err()
            {
                return Err("Curve time is out of range".into());
            }
        }
        self.save_curve_change(curve)
    }

    pub(super) fn update_selected_curve(
        &mut self,
        edit: impl FnOnce(&mut Curve),
    ) -> Result<(), String> {
        self.curve_options = None;
        if let Some(mut curve) = self.curve_for_properties().filter(|curve| curve.supported) {
            edit(&mut curve);
            self.save_curve_change(curve)?;
        }
        Ok(())
    }

    pub(super) fn save_curve_change(&mut self, curve: Curve) -> Result<(), String> {
        self.selected_curve = Some(self.session.write_sequence_curve(curve, false)?);
        self.reload()
    }
}

pub(super) fn curve_value(curve: Curve, fraction: f64) -> f64 {
    let t = fraction.clamp(0.0, 1.0);
    let factor = match curve.shape {
        1 => 1.0,
        2 => t.powi(4),
        3 => 1.0 - (1.0 - t).powi(4),
        4 => (1.0 - (t * std::f64::consts::PI).cos()) / 2.0,
        _ => t,
    };
    f64::from(curve.start) + (f64::from(curve.end) - f64::from(curve.start)) * factor
}

pub(super) fn curve_y(controller: Controller, row: Rect, value: f64) -> f64 {
    let (min, max) = controller.range();
    let margin = if matches!(controller.kind, 3 | 4) {
        1.0
    } else {
        4.0
    };
    row.y1
        - margin
        - (value - f64::from(min)) * (row.height() - 2.0 * margin) / f64::from(max - min)
}

fn curve_value_at(controller: Controller, row: Rect, y: f64) -> i16 {
    let (min, max) = controller.range();
    if controller.kind == 3 && (y - curve_y(controller, row, 0.0)).abs() <= 0.5 {
        return 0;
    }
    let inset = if matches!(controller.kind, 3 | 4) {
        1.0
    } else {
        4.0
    };
    let value =
        f64::from(min) + (row.y1 - inset - y) * f64::from(max - min) / (row.height() - 2.0 * inset);
    let value = if controller.kind == 4 {
        value.floor()
    } else {
        value.round()
    };
    value.clamp(f64::from(min), f64::from(max)) as i16
}
