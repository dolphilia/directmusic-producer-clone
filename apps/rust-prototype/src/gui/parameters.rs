use super::*;
use crate::bridge::{ParamAddress, ParamCurve, ParamLane};
use crate::classic::{self, PANEL, WHITE};
use crate::drawing::{Mark, Rgb};

pub(super) const PARAM_FIELDS: [&str; 5] = [
    "Start Time",
    "End Time",
    "Duration",
    "Start Value",
    "End Value",
];
pub(super) const PARAM_SHAPES: [(u32, &str); 5] = [
    (1, "Instant"),
    (2, "Linear"),
    (4, "Square"),
    (8, "Inverse Square"),
    (16, "Sine"),
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct ParamSpot {
    pub(super) id: DocumentId,
    pub(super) lane: ParamLane,
    pub(super) index: u64,
    pub(super) time: i64,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ParamCommand {
    Lane(DocumentId, ParamAddress),
    Arm(ParamSpot),
    Edit(ParamSpot),
    Delete(ParamSpot),
    Target(u64, usize),
    Field(usize),
    Shape(u32),
    Flip,
}

pub(super) struct ParamForm {
    spot: ParamSpot,
    value: ParamCurve,
    pub(super) field: Option<usize>,
    pub(super) notice: Option<String>,
}

pub(super) struct ParamDrag {
    spot: ParamSpot,
    graph: Rect,
    origin: Point,
    start: i64,
}

fn maximum(lane: ParamLane) -> f64 {
    if lane.kind == 2 { 100.0 } else { 1.0 }
}

pub(super) fn parameter_stage_name(stage: u32) -> &'static str {
    match stage {
        0x1300 => "Segment ToolGraph",
        0x2300 => "AudioPath ToolGraph",
        0x6100 => "AudioPath DMOs",
        _ => "Parameter Control",
    }
}

fn curve_x(graph: Rect, tick: i64, start: f64, zoom: f64) -> f64 {
    graph.x0 + (tick as f64 - start) * zoom / QUARTER as f64
}

fn curve_y(graph: Rect, value: f64, lane: ParamLane) -> f64 {
    graph.y1 - 2.0 - (graph.height() - 4.0) * (value / maximum(lane)).clamp(0.0, 1.0)
}

impl Views {
    fn param_dialog(&self) -> Rect {
        Rect::from_center_size(self.sections.dialog.center(), (446.0, 303.0))
    }

    pub(super) fn param_field(&self, index: usize) -> Rect {
        let bounds = self.param_dialog();
        Rect::from_origin_size(
            (bounds.x0 + 142.0, bounds.y0 + 39.0 + index as f64 * 30.0),
            (285.0, 23.0),
        )
    }

    fn param_graph(frame: Rect, row: Rect) -> Rect {
        Rect::new(workspace::timeline(frame).x0, row.y0, row.x1, row.y1)
    }

    fn parameter_row(&self, id: DocumentId, frame: Rect) -> Option<(ParamSpot, Rect)> {
        let win = self.workspace.window(id)?;
        let (lane, row) = win
            .param_rows(frame)
            .into_iter()
            .find(|(_, row)| row.contains(self.pointer))?;
        let graph = Self::param_graph(frame, row);
        let time = self
            .tick_at_pointer(graph.x0)
            .clamp(0, win.length.saturating_sub(1));
        let index = win
            .parameters
            .iter()
            .find(|(candidate, _)| *candidate == lane)?
            .1
            .iter()
            .rev()
            .find(|curve| {
                let start = curve_x(graph, curve.start, self.start_tick, self.pixels_per_beat);
                let end = curve_x(graph, curve.end, self.start_tick, self.pixels_per_beat)
                    .max(start + 4.0);
                graph.contains(self.pointer)
                    && self.pointer.x >= start - 2.0
                    && self.pointer.x <= end + 2.0
            })
            .map_or(u64::MAX, |curve| curve.index);
        Some((
            ParamSpot {
                id,
                lane,
                index,
                time,
            },
            graph,
        ))
    }

    pub(super) fn parameter_context(&mut self, id: DocumentId, frame: Rect) -> bool {
        let Some((spot, _)) = self.parameter_row(id, frame) else {
            return false;
        };
        self.menu = Some((Menu::Parameter(spot), self.pointer));
        self.submenu = None;
        true
    }

    pub(super) fn parameter_menu(&self, spot: ParamSpot) -> Vec<(Command, String, bool)> {
        let mut entries = Vec::new();
        if spot.lane.kind == 0 {
            for stage in [0x1300, 0x2300, 0x6100] {
                entries.push((
                    Command::Submenu(Menu::ParameterStage(stage)),
                    parameter_stage_name(stage).into(),
                    true,
                ));
            }
        } else {
            let supported = matches!(spot.lane.kind, 1 | 2) && !spot.lane.reference_time;
            entries.push((
                Command::Parameter(ParamCommand::Arm(spot)),
                "Draw Curve".into(),
                supported,
            ));
            entries.push((
                Command::Parameter(ParamCommand::Edit(spot)),
                if spot.index == u64::MAX {
                    "Insert Curve…".into()
                } else {
                    "Curve Properties…".into()
                },
                supported,
            ));
            entries.push((
                Command::Parameter(ParamCommand::Delete(spot)),
                "Delete Curve".into(),
                supported && spot.index != u64::MAX,
            ));
        }
        entries
    }

    pub(super) fn parameter_targets_menu(&self, stage: u32) -> Vec<(Command, String, bool)> {
        // The root popup remains open when its stage submenu is active.
        let Some((Menu::Parameter(spot), _)) = self.menu else {
            return Vec::new();
        };
        let choices = self.session.param_targets(spot.id).unwrap_or_default();
        let mut rows: Vec<_> = choices
            .into_iter()
            .enumerate()
            .filter(|(_, row)| row.stage() == stage)
            .map(|(index, row)| {
                let channel = if row.channel() > MAX_PCHANNEL {
                    "All PChannels".into()
                } else {
                    format!("PChannel {}", u64::from(row.channel()) + 1)
                };
                (
                    Command::Parameter(ParamCommand::Target(spot.lane.address.track, index)),
                    format!("{} ({channel})", row.name),
                    row.enabled(),
                )
            })
            .collect();
        if rows.is_empty() {
            rows.push((
                Command::Parameter(ParamCommand::Target(spot.lane.address.track, 0)),
                "No parameters available".into(),
                false,
            ));
        }
        rows
    }

    pub(super) fn press_parameter(&mut self, command: Command) {
        let Command::Parameter(ParamCommand::Lane(id, address)) = command else {
            return;
        };
        if self.parameter_armed != Some((id, address)) {
            return;
        }
        let Some((_, frame)) = self
            .workspace
            .window_rects(self.sections.workspace)
            .into_iter()
            .find(|(owner, _)| *owner == id)
        else {
            return;
        };
        let Some((spot, graph)) = self.parameter_row(id, frame) else {
            return;
        };
        if !graph.contains(self.pointer) {
            return;
        }
        let snap = self
            .workspace
            .window(id)
            .map_or(SnapMode::Grid, |win| win.snap);
        match self.session.snap_sequence(address.track, spot.time, snap) {
            Ok(start) => {
                self.parameter_drag = Some(ParamDrag {
                    spot,
                    graph,
                    origin: self.pointer,
                    start,
                })
            }
            Err(error) => self.report(Err(error), ""),
        }
    }

    fn parameter_sample(graph: Rect, lane: ParamLane, point: Point) -> f32 {
        ((graph.y1 - point.y - 2.0) / (graph.height() - 4.0)).clamp(0.0, 1.0) as f32
            * maximum(lane) as f32
    }

    fn drag_curve(&self, drag: &ParamDrag, end: i64) -> ParamCurve {
        let mut endpoints = [
            (
                drag.start,
                Self::parameter_sample(drag.graph, drag.spot.lane, drag.origin),
            ),
            (
                end,
                Self::parameter_sample(drag.graph, drag.spot.lane, self.pointer),
            ),
        ];
        endpoints.sort_by_key(|entry| entry.0);
        ParamCurve {
            index: u64::MAX,
            start: endpoints[0].0,
            end: endpoints[1].0,
            from: endpoints[0].1,
            to: endpoints[1].1,
            shape: 2,
            flags: 0,
        }
    }

    pub(super) fn release_parameter(&mut self) -> bool {
        let Some(drag) = self.parameter_drag.take() else {
            return false;
        };
        let result = (|| {
            let id = drag.spot.id;
            let address = drag.spot.lane.address;
            let snap = self
                .workspace
                .window(id)
                .map_or(SnapMode::Grid, |win| win.snap);
            let tick = self
                .tick_at_pointer(drag.graph.x0)
                .clamp(0, self.session.length());
            let end = self.session.snap_sequence(address.track, tick, snap)?;
            let curve = self.drag_curve(&drag, end);
            if curve.start != curve.end {
                self.session.write_parameter_curve(id, address, curve)?;
                self.reload()?;
            }
            Ok(())
        })();
        self.parameter_armed = None;
        self.report(result, "");
        true
    }

    pub(super) fn param_command(&mut self, command: ParamCommand) -> Result<(), String> {
        match command {
            ParamCommand::Lane(id, _) => {
                if self.workspace.active != Some(id) {
                    self.activate(Some(id))?;
                }
                let Some((_, frame)) = self
                    .workspace
                    .window_rects(self.sections.workspace)
                    .into_iter()
                    .find(|(owner, _)| *owner == id)
                else {
                    return Ok(());
                };
                if let Some((spot, _)) = self.parameter_row(id, frame) {
                    self.cursor = spot.time;
                    if spot.index != u64::MAX {
                        self.param_command(ParamCommand::Edit(spot))?;
                    }
                }
            }
            ParamCommand::Arm(spot) => self.parameter_armed = Some((spot.id, spot.lane.address)),
            ParamCommand::Delete(spot) => {
                self.session
                    .delete_parameter_curve(spot.id, spot.lane.address, spot.index)?;
                self.reload()?;
            }
            ParamCommand::Target(track, index) => {
                let id = self.workspace.active.ok_or("Open a Segment")?;
                let targets = self.session.param_targets(id)?;
                let target = targets
                    .get(index)
                    .ok_or("The parameter target list changed")?;
                self.session.add_parameter(id, track, target)?;
                self.reload()?;
            }
            ParamCommand::Edit(spot) => {
                if self.workspace.active != Some(spot.id) {
                    self.activate(Some(spot.id))?;
                }
                if spot.lane.reference_time || !matches!(spot.lane.kind, 1 | 2) {
                    return Ok(());
                }
                let value = self
                    .workspace
                    .window(spot.id)
                    .and_then(|win| win.parameters.iter().find(|(lane, _)| *lane == spot.lane))
                    .and_then(|(_, curves)| curves.iter().find(|curve| curve.index == spot.index))
                    .copied()
                    .unwrap_or(ParamCurve {
                        index: u64::MAX,
                        start: spot.time,
                        end: (spot.time + QUARTER).min(self.session.length()),
                        from: 1.0,
                        to: 1.0,
                        shape: 2,
                        flags: 0,
                    });
                self.focus(TIMELINE);
                self.dialog = Some(Dialog::Parameter(ParamForm {
                    spot,
                    value,
                    field: None,
                    notice: None,
                }));
            }
            ParamCommand::Field(field) => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &mut self.dialog
                {
                    self.editor.set_text(&form.text(field));
                    form.field = Some(field);
                    self.focus(NAME);
                    self.editor
                        .driver(&mut self.fonts, &mut self.layouts)
                        .select_all();
                }
            }
            ParamCommand::Shape(shape) => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &mut self.dialog
                {
                    form.value.shape = shape;
                }
            }
            ParamCommand::Flip => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &mut self.dialog
                {
                    std::mem::swap(&mut form.value.from, &mut form.value.to);
                }
            }
        }
        Ok(())
    }

    pub(super) fn commit_parameter_field(&mut self) -> Result<bool, String> {
        let Some(Dialog::Parameter(form)) = &mut self.dialog else {
            return Ok(true);
        };
        let Some(field) = form.field else {
            return Ok(true);
        };
        let input = self.editor.text().to_string();
        let text = input.trim();
        let curve = &mut form.value;
        let valid = if field < 3 {
            let tick = text
                .parse::<i64>()
                .ok()
                .filter(|tick| (0..=self.session.length()).contains(tick));
            match (field, tick) {
                (0, Some(start))
                    if start.saturating_add(curve.end - curve.start) <= self.session.length() =>
                {
                    curve.end = start + curve.end - curve.start;
                    curve.start = start;
                    true
                }
                (1, Some(end)) if end >= curve.start => {
                    curve.end = end;
                    true
                }
                (2, Some(duration))
                    if curve.start.saturating_add(duration) <= self.session.length() =>
                {
                    curve.end = curve.start + duration;
                    true
                }
                _ => false,
            }
        } else if let Ok(value) = text.parse::<f32>() {
            if (0.0..=maximum(form.spot.lane) as f32).contains(&value) {
                if field == 3 {
                    curve.from = value;
                } else {
                    curve.to = value;
                }
                true
            } else {
                false
            }
        } else {
            false
        };
        if !valid {
            form.notice = Some(format!("Enter a valid {}", PARAM_FIELDS[field]));
            return Ok(false);
        }
        form.field = None;
        form.notice = None;
        self.focus(TIMELINE);
        Ok(true)
    }

    pub(super) fn submit_parameter(&mut self) -> Result<(), String> {
        if !self.commit_parameter_field()? {
            return Ok(());
        }
        let Some(Dialog::Parameter(form)) = &mut self.dialog else {
            return Ok(());
        };
        if let Err(error) =
            self.session
                .write_parameter_curve(form.spot.id, form.spot.lane.address, form.value)
        {
            form.notice = Some(error);
            return Ok(());
        }
        self.dismiss_dialog()?;
        self.reload()
    }

    pub(super) fn paint_parameters(
        &mut self,
        marks: &mut Vec<Mark>,
        id: DocumentId,
        frame: Rect,
        start: f64,
        zoom: f64,
    ) {
        let Some(win) = self.workspace.window(id) else {
            return;
        };
        let length = win.length;
        let rows: Vec<_> = win
            .param_rows(frame)
            .into_iter()
            .filter_map(|(lane, row)| {
                win.parameters
                    .iter()
                    .find(|(candidate, _)| *candidate == lane)
                    .map(|(_, curves)| (lane, row, curves.clone()))
            })
            .collect();
        for (lane, row, curves) in rows {
            let graph = Self::param_graph(frame, row);
            let channel = if lane.channel > MAX_PCHANNEL {
                "All".into()
            } else {
                (u64::from(lane.channel) + 1).to_string()
            };
            let title = match lane.kind {
                0 => "Parameter Control".into(),
                1 => format!("PCh {channel}  Gain"),
                2 => {
                    if lane.parameter_index == 0 {
                        "Echo WetDryMix".into()
                    } else {
                        "Echo Feedback".into()
                    }
                }
                _ => "Saved parameter".into(),
            };
            classic::raised(marks, Rect::new(row.x0, row.y0, graph.x0, row.y1), PANEL);
            self.label_fit(
                marks,
                &title,
                Rect::new(row.x0 + 4.0, row.y0 + 3.0, graph.x0 - 3.0, row.y0 + 20.0),
                INK,
            );
            classic::sunken(marks, graph, WHITE);
            if lane.kind != 0 {
                for curve in curves {
                    if !lane.reference_time {
                        Self::paint_param_curve(
                            marks,
                            graph,
                            lane,
                            curve,
                            start,
                            zoom,
                            classic::SELECTION,
                        );
                    }
                }
                if let Some(drag) = &self.parameter_drag
                    && drag.spot.id == id
                    && drag.spot.lane == lane
                {
                    let end = self.tick_at_pointer(graph.x0).clamp(0, length);
                    Self::paint_param_curve(
                        marks,
                        graph,
                        lane,
                        self.drag_curve(drag, end),
                        start,
                        zoom,
                        [48, 144, 176],
                    );
                }
            }
            self.controls.push(Control::new(
                Command::Parameter(ParamCommand::Lane(id, lane.address)),
                row,
                title,
            ));
        }
    }

    fn paint_param_curve(
        marks: &mut Vec<Mark>,
        graph: Rect,
        lane: ParamLane,
        curve: ParamCurve,
        start: f64,
        zoom: f64,
        color: Rgb,
    ) {
        let begin = curve_x(graph, curve.start, start, zoom);
        let end = curve_x(graph, curve.end, start, zoom).max(begin + 2.0);
        let left = begin.max(graph.x0 + 2.0);
        let right = end.min(graph.x1 - 2.0);
        if left >= right {
            return;
        }
        let mut path = vello_gpu::kurbo::BezPath::new();
        path.move_to((left, graph.y1 - 2.0));
        for step in 0..=20 {
            let x = left + (right - left) * f64::from(step) / 20.0;
            let value = curve.value((x - begin) / (end - begin));
            path.line_to((x, curve_y(graph, value, lane)));
        }
        path.line_to((right, graph.y1 - 2.0));
        path.close_path();
        marks.push(Mark::Path(path, color));
    }

    pub(super) fn paint_parameter_dialog(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::Parameter(form)) = &self.dialog else {
            return;
        };
        let bounds = self.param_dialog();
        let field = form.field;
        let fields: Vec<_> = (0..PARAM_FIELDS.len())
            .map(|field| form.text(field))
            .collect();
        let shape = PARAM_SHAPES
            .iter()
            .find(|(shape, _)| *shape == form.value.shape)
            .map_or("Saved Shape", |(_, text)| *text);
        let can_flip = form.value.shape != 1 && form.value.flags == 0;
        let notice = form.notice.clone();
        self.paint_dialog_frame(marks, bounds, "Curve Properties");
        for (index, (label, value)) in PARAM_FIELDS.iter().zip(fields).enumerate() {
            let rect = self.param_field(index);
            self.label_fit(
                marks,
                label,
                Rect::new(bounds.x0 + 12.0, rect.y0 + 4.0, rect.x0 - 5.0, rect.y1),
                INK,
            );
            let mut entry =
                Control::new(Command::Parameter(ParamCommand::Field(index)), rect, value);
            entry.widget = Widget::Field;
            if field == Some(index) && self.focus == NAME {
                self.paint_field(marks, rect, true, &self.window.clone());
                self.controls.push(entry);
            } else {
                self.control(marks, entry);
            }
        }
        let shape_box = self.param_field(PARAM_FIELDS.len());
        self.label_fit(
            marks,
            "Shape",
            Rect::new(
                bounds.x0 + 12.0,
                shape_box.y0 + 4.0,
                shape_box.x0 - 5.0,
                shape_box.y1,
            ),
            INK,
        );
        self.control(
            marks,
            Control::new(Command::Menu(Menu::ParameterShape), shape_box, shape),
        );
        if let Some(notice) = notice {
            self.label_fit(marks, &notice, self.param_field(6), [145, 14, 14]);
        }
        let bottom = bounds.y1 - 35.0;
        self.control(
            marks,
            Control::new(
                Command::Parameter(ParamCommand::Flip),
                Rect::from_origin_size((bounds.x0 + 13.0, bottom), (132.0, 24.0)),
                "Flip Horizontal",
            )
            .enabled(can_flip),
        );
        for (index, (answer, title)) in [(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
            .into_iter()
            .enumerate()
        {
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::from_origin_size(
                        (bounds.x1 - 171.0 + index as f64 * 82.0, bottom),
                        (77.0, 24.0),
                    ),
                    title,
                ),
            );
        }
        if let Some((Menu::ParameterShape, anchor)) = self.menu {
            self.controls
                .retain(|control| control.command == Command::Menu(Menu::ParameterShape));
            self.paint_popup(marks, size, Menu::ParameterShape, anchor, None);
        }
    }
}

impl ParamForm {
    fn text(&self, field: usize) -> String {
        match field {
            0 => self.value.start.to_string(),
            1 => self.value.end.to_string(),
            2 => (self.value.end - self.value.start).to_string(),
            3 => self.value.from.to_string(),
            _ => self.value.to.to_string(),
        }
    }

    pub(super) fn supports_shape(&self, shape: u32) -> bool {
        self.spot.lane.kind == 2 || shape <= 2
    }
}
