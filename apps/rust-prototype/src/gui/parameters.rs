use super::*;
use crate::bridge::{
    EchoGroupEdit, ParamAddress, ParamCurve, ParamLane, ParamMove, ParamTarget,
    ParamTrackProperties,
};
use crate::classic::{self, PANEL, WHITE};
use crate::drawing::{Mark, Rgb};

const PARAM_FIELDS: [&str; 5] = [
    "Start Time",
    "End Time",
    "Duration",
    "Start Value",
    "End Value",
];
const CLOCK_FIELDS: [&str; 3] = ["Start Time (ms)", "End Time (ms)", "Duration (ms)"];
const CLOCK_COLUMNS: [&str; 4] = ["Min", "Sec", "Grid", "Ms"];
const CLOCK_COMPONENT_BASE: usize = 8;
const CLOCK_COMPONENT_LABELS: [[&str; 4]; 3] = [
    [
        "Start Time Min",
        "Start Time Sec",
        "Start Time Grid",
        "Start Time Ms",
    ],
    [
        "End Time Min",
        "End Time Sec",
        "End Time Grid",
        "End Time Ms",
    ],
    [
        "Duration Min",
        "Duration Sec",
        "Duration Grid",
        "Duration Ms",
    ],
];

fn clock_component(field: usize) -> Option<(usize, usize)> {
    (CLOCK_COMPONENT_BASE..CLOCK_COMPONENT_BASE + 12)
        .contains(&field)
        .then(|| {
            let offset = field - CLOCK_COMPONENT_BASE;
            (offset / 4, offset % 4)
        })
}

fn clock_parts(milliseconds: i64, row: usize) -> [i64; 4] {
    [
        milliseconds / 60_000,
        milliseconds / 1000 % 60,
        i64::from(row != 2),
        milliseconds % 1000,
    ]
}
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
    Add(ParamSpot),
    Remove(ParamSpot),
    Arm(ParamSpot),
    Edit(ParamSpot),
    InspectEcho(ParamSpot),
    Delete(ParamSpot),
    TrackProperties(ParamSpot),
    TrackPage(ParamTrackPage),
    TrackGroupList,
    TrackGroupScroll(i32),
    TrackGroup(u32),
    TrackObjectField(&'static str),
    TrackFlag(ParamTrackFlag),
    SelectEchoCurves(ParamSpot),
    TargetMode(bool),
    TargetStage(ParamStage),
    Target(ParamChoice, usize),
    Field(usize),
    ClockStep(usize, bool),
    Shape(u32),
    StartMode(u32),
    StartFromCurrent,
    NeutralValue,
    Flip(bool),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ParamTrackFlag {
    Play,
    Clock,
    Unavailable(&'static str),
}

impl ParamTrackFlag {
    fn label(self) -> &'static str {
        match self {
            Self::Play => "Enable Play",
            Self::Clock => "Use Clocktime",
            Self::Unavailable(label) => label,
        }
    }

    fn value(self, properties: &ParamTrackProperties) -> bool {
        match self {
            Self::Play => properties.play_enabled,
            Self::Clock => properties.clock_time,
            Self::Unavailable(_) => false,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ParamTrackPage {
    Groups,
    Flags,
    Object,
}

pub(super) struct ParamTrackForm {
    spot: ParamSpot,
    page: ParamTrackPage,
    properties: ParamTrackProperties,
    pub(super) group_first: Option<u32>,
    group_drag: Option<ParamGroupDrag>,
}

struct ParamGroupDrag {
    origin_y: f64,
    first: u32,
    pixels_per_row: f64,
}

const PARAM_TRACK_GROUPS: u32 = 32;
const PARAM_TRACK_GROUP_ROWS: u32 = 12;

impl ParamTrackForm {
    fn selected_group(&self) -> Option<u32> {
        self.properties
            .groups
            .is_power_of_two()
            .then(|| self.properties.groups.trailing_zeros() + 1)
    }

    fn group_label(&self) -> String {
        if self.properties.groups == 0 {
            return "None".into();
        }
        (1..=PARAM_TRACK_GROUPS)
            .filter(|group| self.properties.groups & (1 << (group - 1)) != 0)
            .map(|group| group.to_string())
            .collect::<Vec<_>>()
            .join(", ")
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ParamStage {
    SegmentTools,
    PathTools,
    PathDmos,
    PerformanceDmos,
}

impl ParamStage {
    fn label(self) -> &'static str {
        match self {
            Self::SegmentTools => "from the Segment's toolgraph",
            Self::PathTools | Self::PathDmos => "from the Segment's audiopath",
            Self::PerformanceDmos => "from the Performance's active audiopath",
        }
    }

    fn tools(self) -> bool {
        matches!(self, Self::SegmentTools | Self::PathTools)
    }

    fn includes(self, target: &ParamTarget) -> bool {
        match self {
            Self::SegmentTools => target.stage() == 0x1300,
            Self::PathTools => target.stage() == 0x2300,
            Self::PathDmos => target.stage() == 0x6100 && !target.performance(),
            Self::PerformanceDmos => target.performance(),
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ParamChoice {
    Stage,
    Object,
    Parameter,
}

impl ParamChoice {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Stage => "Stage",
            Self::Object => "Object",
            Self::Parameter => "Parameter",
        }
    }
}

pub(super) struct AddParamForm {
    spot: ParamSpot,
    targets: Vec<ParamTarget>,
    stage: ParamStage,
    selected: Option<usize>,
    notice: Option<String>,
}

impl AddParamForm {
    fn select_stage(&mut self, stage: ParamStage) {
        self.stage = stage;
        self.selected = self
            .targets
            .iter()
            .position(|target| stage.includes(target));
        self.notice = None;
    }

    fn selected(&self) -> Option<&ParamTarget> {
        self.selected.and_then(|index| self.targets.get(index))
    }

    pub(super) fn choice_selected(&self, command: ParamCommand) -> bool {
        match command {
            ParamCommand::TargetStage(stage) => self.stage == stage,
            ParamCommand::Target(ParamChoice::Object, index) => self
                .selected()
                .zip(self.targets.get(index))
                .is_some_and(|(selected, target)| selected.same_object(target)),
            ParamCommand::Target(ParamChoice::Parameter, index) => self.selected == Some(index),
            _ => false,
        }
    }
}

pub(super) const PARAM_START_MODES: [&str; 3] =
    ["Stored Value", "Start From Current", "Neutral Value"];

pub(super) struct ParamForm {
    spot: ParamSpot,
    value: ParamCurve,
    clock: Option<[i64; 3]>,
    reference_milliseconds: bool,
    scope: ParamScope,
    pub(super) field: Option<usize>,
    pub(super) notice: Option<String>,
}

enum ParamScope {
    Single,
    Group(Vec<u64>),
    Empty,
}

pub(super) struct ParamDrag {
    spot: ParamSpot,
    graph: Rect,
    origin: Point,
    start: i64,
}

pub(super) struct EchoSelection {
    id: DocumentId,
    address: ParamAddress,
    indices: Vec<u64>,
}

impl EchoSelection {
    fn matches(&self, id: DocumentId, address: ParamAddress) -> bool {
        self.id == id && self.address == address
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum EchoDragKind {
    Body { copy: bool },
    Start,
    End,
}

pub(super) struct EchoDrag {
    spot: ParamSpot,
    graph: Rect,
    canvas_y: f64,
    origin: Point,
    scroll: f64,
    kind: EchoDragKind,
    originals: Vec<ParamCurve>,
}

pub(super) fn editable_echo_curve(curve: ParamCurve) -> bool {
    curve.flags <= 1 && PARAM_SHAPES.iter().any(|(shape, _)| *shape == curve.shape)
}

fn maximum(lane: ParamLane) -> f64 {
    if lane.kind == 2 { 100.0 } else { 1.0 }
}

fn curve_editable(lane: ParamLane) -> bool {
    lane.kind == 2 || (!lane.reference_time && matches!(lane.kind, 1 | 4))
}

fn flat_reference_echo(lane: ParamLane, curve: ParamCurve) -> bool {
    lane.kind == 2
        && lane.reference_time
        && curve.shape == 2
        && curve.flags == 0
        && curve.from == curve.to
}

fn parameter_clock(
    session: &Session,
    spot: ParamSpot,
    value: ParamCurve,
    reference_milliseconds: bool,
) -> Result<Option<[i64; 3]>, String> {
    if spot.lane.kind != 2 || !spot.lane.clock_time {
        return Ok(None);
    }
    if reference_milliseconds {
        return Ok(Some([value.start, value.end, value.end - value.start]));
    }
    let start = session.score_seconds(spot.id, value.start)?;
    let end = session.score_seconds(spot.id, value.end)?;
    Ok(Some([
        (start * 1000.0) as i64,
        (end * 1000.0) as i64,
        ((end - start) * 1000.0) as i64,
    ]))
}

fn curve_x(graph: Rect, tick: i64, start: f64, zoom: f64) -> f64 {
    graph.x0 + (tick as f64 - start) * zoom / QUARTER as f64
}

fn curve_y(graph: Rect, value: f64, lane: ParamLane) -> f64 {
    let inset = if lane.kind == 2 { 1.0 } else { 2.0 };
    graph.y1 - inset - (graph.height() - 2.0 * inset) * (value / maximum(lane)).clamp(0.0, 1.0)
}

fn echo_curve_extent(
    graph: Rect,
    lane: ParamLane,
    curve: ParamCurve,
    start: f64,
    zoom: f64,
) -> Rect {
    let left = curve_x(graph, curve.start, start, zoom);
    let right = curve_x(graph, curve.end, start, zoom).max(left + 1.0);
    let first = curve_y(
        graph,
        if curve.start == curve.end {
            f64::from(curve.to)
        } else {
            curve.value(0.0)
        },
        lane,
    );
    let last = curve_y(graph, f64::from(curve.to), lane);
    Rect::new(
        left,
        first.min(last),
        right,
        first.max(last).max(first.min(last) + 1.0),
    )
}

impl Views {
    fn param_dialog(&self) -> Rect {
        let waves = matches!(&self.dialog, Some(Dialog::Parameter(form)) if matches!(form.spot.lane.kind, 2 | 4));
        Rect::from_center_size(
            self.sections.dialog.center(),
            (446.0, if waves { 333.0 } else { 303.0 }),
        )
    }

    pub(super) fn param_field(&self, index: usize) -> Rect {
        let bounds = self.param_dialog();
        if let Some((row, column)) = clock_component(index) {
            return Rect::from_origin_size(
                (
                    bounds.x0 + 142.0 + column as f64 * 71.0,
                    bounds.y0 + 44.0 + row as f64 * 30.0,
                ),
                (53.0, 22.0),
            );
        }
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
        let curves = &win
            .parameters
            .iter()
            .find(|(candidate, _)| *candidate == lane)?
            .1;
        let index = if lane.kind == 2 && graph.contains(self.pointer) {
            let selected = self.echo_indices(id, lane.address);
            curves
                .iter()
                .filter_map(|&curve| {
                    if flat_reference_echo(lane, curve) {
                        return None;
                    }
                    let bounds = echo_curve_extent(
                        graph,
                        lane,
                        curve,
                        self.start_tick,
                        self.pixels_per_beat,
                    );
                    let in_frame = bounds.contains(self.pointer);
                    let fraction = ((self.pointer.x - bounds.x0) / bounds.width()).clamp(0.0, 1.0);
                    let value = if curve.start == curve.end {
                        f64::from(curve.to)
                    } else {
                        curve.value(fraction)
                    };
                    let in_fill = (bounds.x0..bounds.x1).contains(&self.pointer.x)
                        && self.pointer.y + 2.0 >= curve_y(graph, value, lane);
                    (in_fill || (in_frame && selected.contains(&curve.index))).then_some((
                        in_frame,
                        curve.start,
                        curve.index,
                    ))
                })
                .max()
                .map_or(u64::MAX, |(_, _, index)| index)
        } else {
            curves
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
                .map_or(u64::MAX, |curve| curve.index)
        };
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
        let mut entries = vec![(
            Command::Parameter(ParamCommand::Add(spot)),
            "Add New Parameter…".into(),
            true,
        )];
        if spot.lane.kind != 0 {
            let editable = curve_editable(spot.lane);
            let draw = editable && spot.lane.kind != 4;
            entries.push((
                Command::Parameter(ParamCommand::Remove(spot)),
                "Delete Parameter(s)".into(),
                true,
            ));
            entries.push((
                Command::Parameter(ParamCommand::Arm(spot)),
                "Draw Curve".into(),
                draw,
            ));
            if spot.lane.kind == 2 {
                entries.push((
                    Command::Parameter(ParamCommand::InspectEcho(spot)),
                    "Curve Properties…".into(),
                    editable,
                ));
            }
            if spot.lane.kind != 2 || spot.index == u64::MAX {
                entries.push((
                    Command::Parameter(ParamCommand::Edit(spot)),
                    if spot.index == u64::MAX {
                        "Insert Curve…"
                    } else {
                        "Curve Properties…"
                    }
                    .into(),
                    editable,
                ));
            }
            entries.push((
                Command::Parameter(ParamCommand::Delete(spot)),
                "Delete Curve".into(),
                editable && spot.index != u64::MAX,
            ));
            if spot.lane.kind == 2 {
                entries.insert(
                    0,
                    (
                        Command::Parameter(ParamCommand::SelectEchoCurves(spot)),
                        "Select All Curves".into(),
                        self.parameter_curves(spot)
                            .is_some_and(|curves| !curves.is_empty()),
                    ),
                );
            }
        }
        entries.push((
            Command::Submenu(Menu::Snap),
            "Snap To".into(),
            self.has_document,
        ));
        entries.push((
            Command::Parameter(ParamCommand::TrackProperties(spot)),
            "Track Properties…".into(),
            true,
        ));
        entries
    }

    pub(super) fn parameter_targets_menu(
        &self,
        choice: ParamChoice,
    ) -> Vec<(Command, String, bool)> {
        let Some(Dialog::AddParameter(form)) = &self.dialog else {
            return Vec::new();
        };
        if choice == ParamChoice::Stage {
            let stages = if form.stage.tools() {
                [ParamStage::SegmentTools, ParamStage::PathTools]
            } else {
                [ParamStage::PathDmos, ParamStage::PerformanceDmos]
            };
            return stages
                .into_iter()
                .map(|stage| {
                    (
                        Command::Parameter(ParamCommand::TargetStage(stage)),
                        stage.label().into(),
                        true,
                    )
                })
                .collect();
        }
        form.targets
            .iter()
            .enumerate()
            .filter_map(|(index, target)| {
                if !form.stage.includes(target) {
                    return None;
                }
                let (object, parameter) = target.labels();
                let label = if choice == ParamChoice::Object {
                    if form.targets[..index]
                        .iter()
                        .any(|row| row.same_object(target))
                    {
                        return None;
                    }
                    object
                } else {
                    if !form.selected().is_some_and(|row| row.same_object(target)) {
                        return None;
                    }
                    parameter
                };
                Some((
                    Command::Parameter(ParamCommand::Target(choice, index)),
                    label.into(),
                    true,
                ))
            })
            .collect()
    }

    fn parameter_curves(&self, spot: ParamSpot) -> Option<&[ParamCurve]> {
        self.workspace
            .window(spot.id)?
            .parameters
            .iter()
            .find_map(|(lane, curves)| {
                (lane.address == spot.lane.address).then_some(curves.as_slice())
            })
    }

    pub(super) fn echo_indices(&self, id: DocumentId, address: ParamAddress) -> &[u64] {
        self.echo_selection
            .as_ref()
            .filter(|selection| selection.matches(id, address))
            .map_or(&[], |selection| selection.indices.as_slice())
    }

    pub(super) fn selected_echo_lane(&self) -> Option<ParamSpot> {
        let selection = self.echo_selection.as_ref()?;
        let window = self.active_window()?;
        if window.id != selection.id {
            return None;
        }
        let (lane, _) = window
            .parameters
            .iter()
            .find(|(lane, _)| lane.address == selection.address)?;
        Some(ParamSpot {
            id: window.id,
            lane: *lane,
            index: *selection.indices.first()?,
            time: self.cursor,
        })
    }

    fn echo_group_curves(&self, spot: ParamSpot, indices: &[u64]) -> Vec<ParamCurve> {
        self.parameter_curves(spot).map_or_else(Vec::new, |curves| {
            indices
                .iter()
                .filter_map(|&index| curves.get(index as usize).filter(|curve| curve.index == index))
                .copied()
                .collect()
        })
    }

    fn edit_echo_group(&mut self, edit: EchoGroupEdit) -> Result<(), String> {
        let Some(Dialog::Parameter(form)) = &self.dialog else {
            return Ok(());
        };
        let ParamScope::Group(indices) = &form.scope else {
            return Ok(());
        };
        let spot = form.spot;
        let curves = self.echo_group_curves(spot, indices);
        if curves.len() != indices.len() || !curves.iter().copied().all(editable_echo_curve) {
            return Ok(());
        }
        let selection = indices.clone();
        let addresses: Vec<_> = selection.iter().map(|&index| index as usize).collect();
        self.session
            .edit_echo_group(spot.id, spot.lane.address, &addresses, edit)?;
        self.reload()?;
        self.select_echo(spot, selection);
        Ok(())
    }

    pub(super) fn select_echo(&mut self, spot: ParamSpot, indices: Vec<u64>) {
        self.status = match indices.len() {
            0 => "No Echo curves selected".into(),
            1 => "1 Echo curve selected".into(),
            count => format!("{count} Echo curves selected"),
        };
        self.echo_selection = (!indices.is_empty()).then_some(EchoSelection {
            id: spot.id,
            address: spot.lane.address,
            indices,
        });
    }

    pub(super) fn press_parameter(&mut self, command: Command) -> Result<bool, String> {
        let Command::Parameter(ParamCommand::Lane(id, address)) = command else {
            return Ok(false);
        };
        let armed = self.parameter_armed == Some((id, address));
        let echo = self.workspace.window(id).is_some_and(|win| {
            win.parameters
                .iter()
                .any(|(lane, _)| lane.address == address && lane.kind == 2)
        });
        if !armed && !echo {
            self.echo_selection = None;
            return Ok(false);
        }
        if self.workspace.active != Some(id) {
            self.activate(Some(id))?;
        }
        let Some((_, frame)) = self
            .workspace
            .window_rects(self.sections.workspace)
            .into_iter()
            .find(|(owner, _)| *owner == id)
        else {
            return Ok(false);
        };
        let Some((spot, graph)) = self.parameter_row(id, frame) else {
            return Ok(false);
        };
        if !graph.contains(self.pointer) {
            return Ok(false);
        }
        if !armed {
            self.press_echo_curve(spot, graph, workspace::timeline(frame).y0)?;
            return Ok(true);
        }
        let snap = self
            .workspace
            .window(id)
            .map_or(SnapMode::Grid, |win| win.snap);
        let start = self.session.snap_sequence(address.track, spot.time, snap)?;
        self.parameter_drag = Some(ParamDrag {
            spot,
            graph,
            origin: self.pointer,
            start,
        });
        Ok(true)
    }

    fn press_echo_curve(
        &mut self,
        spot: ParamSpot,
        graph: Rect,
        canvas_y: f64,
    ) -> Result<(), String> {
        let Some(curves) = self.parameter_curves(spot) else {
            return Ok(());
        };
        let mut selected = self.echo_indices(spot.id, spot.lane.address).to_vec();
        let command = self.modifiers.super_key()
            || (cfg!(not(target_os = "macos")) && self.modifiers.control_key());
        let first = selected
            .first()
            .and_then(|index| curves.iter().find(|curve| curve.index == *index))
            .copied();
        if !command
            && selected.len() == 1
            && let Some(curve) = first
        {
            let rect = echo_curve_extent(
                graph,
                spot.lane,
                curve,
                self.start_tick,
                self.pixels_per_beat,
            );
            let start_point = Point::new(rect.x0, curve_y(graph, f64::from(curve.from), spot.lane));
            let end_point = Point::new(rect.x1, curve_y(graph, f64::from(curve.to), spot.lane));
            let to_end = self.pointer.distance(end_point);
            let to_start = self.pointer.distance(start_point);
            let kind = if curve.start != curve.end && to_start < to_end && to_start <= 4.0 {
                Some(EchoDragKind::Start)
            } else if to_end <= 4.0 {
                Some(EchoDragKind::End)
            } else {
                None
            };
            if let Some(kind) = kind
                && !flat_reference_echo(spot.lane, curve)
            {
                self.last_parameter_click = None;
                self.echo_drag = Some(EchoDrag {
                    spot,
                    graph,
                    canvas_y,
                    kind,
                    origin: self.pointer,
                    scroll: self.start_tick,
                    originals: vec![curve],
                });
                return Ok(());
            }
        }
        let Some(hit) = curves
            .iter()
            .find(|curve| curve.index == spot.index)
            .copied()
        else {
            if command || !self.modifiers.shift_key() {
                self.select_echo(spot, Vec::new());
            }
            self.last_parameter_click = None;
            self.cursor = spot.time;
            return Ok(());
        };
        let was_selected = selected.contains(&hit.index);
        if command {
            if !was_selected {
                selected.push(hit.index);
            }
        } else if !was_selected {
            selected = vec![hit.index];
        }
        let originals: Vec<_> = selected
            .iter()
            .filter_map(|index| curves.iter().find(|curve| curve.index == *index).copied())
            .collect();
        let can_move =
            echo_curve_extent(graph, spot.lane, hit, self.start_tick, self.pixels_per_beat)
                .contains(self.pointer)
                && (originals.iter().copied().all(editable_echo_curve)
                    || (originals.len() == 1 && !command));
        let copy = command && was_selected;
        if copy && !can_move {
            selected.retain(|index| *index != hit.index);
        }
        self.select_echo(spot, selected);
        self.cursor = spot.time;
        let now = Instant::now();
        let plain = !command && !self.modifiers.shift_key() && originals.len() == 1;
        let double = plain
            && self
                .last_parameter_click
                .is_some_and(|(last, point, time)| {
                    last.id == spot.id
                        && last.lane.address == spot.lane.address
                        && last.index == hit.index
                        && self.pointer.distance(point) <= 4.0
                        && now.duration_since(time) <= Duration::from_millis(450)
                });
        self.last_parameter_click = (plain && !double).then_some((spot, self.pointer, now));
        if double {
            self.param_command(ParamCommand::Edit(spot))?;
        } else if can_move {
            self.echo_drag = Some(EchoDrag {
                spot,
                graph,
                canvas_y,
                kind: EchoDragKind::Body { copy },
                origin: self.pointer,
                scroll: self.start_tick,
                originals,
            });
        }
        Ok(())
    }

    fn parameter_sample(graph: Rect, lane: ParamLane, point: Point) -> f32 {
        let inset = if lane.kind == 2 { 1.0 } else { 2.0 };
        ((graph.y1 - point.y - inset) / (graph.height() - 2.0 * inset)).clamp(0.0, 1.0) as f32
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
            shape: if drag.spot.lane.kind == 2 { 16 } else { 2 },
            flags: 0,
        }
    }

    pub(super) fn release_parameter(&mut self) -> bool {
        if let Some(drag) = self.echo_drag.take() {
            let result = self.release_echo_drag(drag);
            if let Err(error) = result {
                self.report(Err(error), "");
            }
            return true;
        }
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

    fn preview_echo_drag(&self, drag: &EchoDrag, length: i64) -> (Vec<ParamCurve>, ParamMove) {
        let mut preview = drag.originals.clone();
        let horizontal = ((self.pointer.x - drag.origin.x) * QUARTER as f64 / self.pixels_per_beat)
            .round() as i64
            + (self.start_tick - drag.scroll).round() as i64;
        let dy = self.pointer.y - drag.origin.y;
        if matches!(drag.kind, EchoDragKind::Body { .. }) {
            let ticks = if let [curve] = preview.as_slice() {
                let duration = curve.end - curve.start;
                if horizontal != 0 && duration <= length {
                    (curve.start + horizontal).clamp(0, length - duration) - curve.start
                } else {
                    0
                }
            } else {
                horizontal.min(length.saturating_sub(1) - drag.spot.time)
            };
            let value = -dy * maximum(drag.spot.lane) / (drag.graph.height() - 2.0);
            let movement = ParamCurve::preview_echo_move(&mut preview, ParamMove { ticks, value });
            return (preview, movement);
        }
        let curve = &mut preview[0];
        let endpoint = |old: f32| {
            if dy == 0.0 {
                old
            } else {
                // The desktop editor rounds the canvas position before applying the pointer delta.
                let initial =
                    (curve_y(drag.graph, f64::from(old), drag.spot.lane) - drag.canvas_y) as f32;
                let y = initial + dy as f32;
                let bottom = (drag.graph.y1 - drag.canvas_y - 1.0) as f32;
                let span = (drag.graph.height() - 2.0) as f32;
                ((bottom - y) / span).clamp(0.0, 1.0) * maximum(drag.spot.lane) as f32
            }
        };
        if drag.kind == EchoDragKind::Start {
            if horizontal != 0 && curve.end >= 0 {
                curve.start = (curve.start + horizontal).clamp(0, curve.end.min(length));
            }
            curve.from = endpoint(curve.from);
        } else {
            if horizontal != 0 && curve.start <= length {
                curve.end = (curve.end + horizontal).clamp(curve.start.max(0), length);
            }
            curve.to = endpoint(curve.to);
        }
        (preview, ParamMove::default())
    }

    fn release_echo_drag(&mut self, drag: EchoDrag) -> Result<(), String> {
        let EchoDrag { spot, kind, .. } = drag;
        let mut indices: Vec<_> = drag.originals.iter().map(|curve| curve.index).collect();
        if self.pointer.distance(drag.origin) < 3.0 {
            if kind == (EchoDragKind::Body { copy: true }) {
                indices.retain(|index| *index != spot.index);
                self.select_echo(spot, indices);
            }
            return Ok(());
        }
        self.last_parameter_click = None;
        let length = self.workspace.window(spot.id).map_or(0, |win| win.length);
        if kind == EchoDragKind::End
            && (self.pointer.x
                >= curve_x(drag.graph, length, self.start_tick, self.pixels_per_beat)
                || self.pointer.y > drag.graph.y1 - 1.0)
        {
            return Ok(());
        }
        let (preview, movement) = self.preview_echo_drag(&drag, length);
        if preview == drag.originals {
            return Ok(());
        }
        if let EchoDragKind::Body { copy } = kind
            && drag.originals.iter().copied().all(editable_echo_curve)
        {
            let records: Vec<_> = indices.iter().map(|index| *index as usize).collect();
            self.session
                .move_echo_curves(spot.id, spot.lane.address, &records, movement, copy)?;
            self.reload()?;
            self.select_echo(spot, if copy { Vec::new() } else { indices });
            self.status = if copy {
                "Duplicate Parameter Curves"
            } else {
                "Move Parameter Curves"
            }
            .into();
        } else {
            let curve = preview[0];
            self.session
                .write_parameter_curve(spot.id, spot.lane.address, curve)?;
            self.reload()?;
            let current = self
                .parameter_curves(spot)
                .and_then(|curves| {
                    curves.iter().find(|candidate| {
                        **candidate
                            == ParamCurve {
                                index: candidate.index,
                                ..curve
                            }
                    })
                })
                .map(|curve| curve.index);
            self.select_echo(spot, current.into_iter().collect());
            self.status = "Edit Parameter Curve".into();
        }
        Ok(())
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
                    let now = Instant::now();
                    let insert_on_double = spot.lane.waves_in_gain()
                        && spot.index == u64::MAX
                        && self
                            .last_parameter_click
                            .is_some_and(|(last, point, time)| {
                                last.id == spot.id
                                    && last.lane.address == spot.lane.address
                                    && self.pointer.distance(point) <= 4.0
                                    && now.duration_since(time) <= Duration::from_millis(450)
                            });
                    self.last_parameter_click =
                        (spot.lane.waves_in_gain() && spot.index == u64::MAX && !insert_on_double)
                            .then_some((spot, self.pointer, now));
                    if spot.index != u64::MAX || insert_on_double {
                        self.param_command(ParamCommand::Edit(spot))?;
                    }
                }
            }
            ParamCommand::Add(spot) => {
                if self.workspace.active != Some(spot.id) {
                    self.activate(Some(spot.id))?;
                }
                let mut form = AddParamForm {
                    spot,
                    targets: self.session.param_targets(spot.id)?,
                    stage: ParamStage::PathDmos,
                    selected: None,
                    notice: None,
                };
                form.select_stage(ParamStage::PathDmos);
                self.dialog = Some(Dialog::AddParameter(form));
                self.focus_chrome(Command::Menu(Menu::ParameterChoice(ParamChoice::Stage)));
            }
            ParamCommand::Remove(spot) => {
                self.session
                    .delete_parameter_lane(spot.id, spot.lane.address)?;
                self.parameter_armed = None;
                self.reload()?;
            }
            ParamCommand::Arm(spot) => self.parameter_armed = Some((spot.id, spot.lane.address)),
            ParamCommand::Delete(spot) => {
                self.session
                    .delete_parameter_curve(spot.id, spot.lane.address, spot.index)?;
                self.reload()?;
            }
            ParamCommand::TrackProperties(spot) => {
                if self.workspace.active != Some(spot.id) {
                    self.activate(Some(spot.id))?;
                }
                let properties = self
                    .session
                    .parameter_track_properties(spot.id, spot.lane.address)?;
                self.dialog = Some(Dialog::ParameterTrack(ParamTrackForm {
                    spot,
                    properties,
                    page: ParamTrackPage::Groups,
                    group_first: None,
                    group_drag: None,
                }));
                self.focus_chrome(Command::Parameter(ParamCommand::TrackGroupList));
            }
            ParamCommand::TrackPage(page) => {
                if let Some(Dialog::ParameterTrack(form)) = &mut self.dialog {
                    form.page = page;
                    form.group_first = None;
                }
                self.focus_chrome(Command::Parameter(command));
            }
            ParamCommand::TrackGroupList => {
                if !self.close_parameter_track_group()
                    && let Some(Dialog::ParameterTrack(form)) = &mut self.dialog
                    && form.properties.issue.is_empty()
                {
                    let group = form.selected_group().unwrap_or(1);
                    form.group_first = Some(
                        group
                            .saturating_sub(PARAM_TRACK_GROUP_ROWS / 2)
                            .clamp(1, PARAM_TRACK_GROUPS - PARAM_TRACK_GROUP_ROWS + 1),
                    );
                    self.focus_chrome(Command::Parameter(ParamCommand::TrackGroup(group)));
                }
            }
            ParamCommand::TrackGroupScroll(delta) => {
                if let Some(Dialog::ParameterTrack(form)) = &mut self.dialog
                    && let Some(first) = &mut form.group_first
                {
                    *first = first
                        .saturating_add_signed(delta)
                        .clamp(1, PARAM_TRACK_GROUPS - PARAM_TRACK_GROUP_ROWS + 1);
                    let group = *first;
                    self.focus_chrome(Command::Parameter(ParamCommand::TrackGroup(group)));
                }
            }
            ParamCommand::TrackGroup(group) => {
                if let Some(Dialog::ParameterTrack(form)) = &self.dialog {
                    let spot = form.spot;
                    self.session.set_parameter_track_group(
                        spot.id,
                        spot.lane.address.track,
                        group,
                    )?;
                    self.close_parameter_track_group();
                    self.reload()?;
                }
            }
            ParamCommand::TrackObjectField(_) => {}
            ParamCommand::TrackFlag(flag) => {
                if let Some(Dialog::ParameterTrack(form)) = &self.dialog
                    && !matches!(flag, ParamTrackFlag::Unavailable(_))
                    && form.properties.issue.is_empty()
                {
                    self.session.set_parameter_track_flag(
                        form.spot.id,
                        form.spot.lane.address.track,
                        flag == ParamTrackFlag::Clock,
                        !flag.value(&form.properties),
                    )?;
                    self.reload()?;
                }
            }
            ParamCommand::SelectEchoCurves(spot) => {
                if self.workspace.active != Some(spot.id) {
                    self.activate(Some(spot.id))?;
                }
                let indices = self
                    .parameter_curves(spot)
                    .unwrap_or(&[])
                    .iter()
                    .map(|curve| curve.index)
                    .collect();
                self.select_echo(spot, indices);
            }
            ParamCommand::TargetMode(tools) => {
                if let Some(Dialog::AddParameter(form)) = &mut self.dialog {
                    if tools != form.stage.tools() {
                        form.select_stage(if tools {
                            ParamStage::SegmentTools
                        } else {
                            ParamStage::PathDmos
                        });
                    }
                }
            }
            ParamCommand::TargetStage(stage) => {
                if let Some(Dialog::AddParameter(form)) = &mut self.dialog {
                    form.select_stage(stage);
                }
                self.focus_chrome(Command::Menu(Menu::ParameterChoice(ParamChoice::Stage)));
            }
            ParamCommand::Target(choice, index) => {
                if let Some(Dialog::AddParameter(form)) = &mut self.dialog {
                    if form
                        .targets
                        .get(index)
                        .is_some_and(|target| form.stage.includes(target))
                    {
                        form.selected = Some(index);
                        form.notice = None;
                    }
                }
                self.focus_chrome(Command::Menu(Menu::ParameterChoice(choice)));
            }
            ParamCommand::Edit(spot) | ParamCommand::InspectEcho(spot) => {
                if self.workspace.active != Some(spot.id) {
                    self.activate(Some(spot.id))?;
                }
                if !curve_editable(spot.lane) {
                    return Ok(());
                }
                let saved = self
                    .parameter_curves(spot)
                    .and_then(|curves| curves.iter().find(|curve| curve.index == spot.index))
                    .copied();
                let mut scope = ParamScope::Single;
                if matches!(command, ParamCommand::InspectEcho(_)) {
                    let indices = self.echo_indices(spot.id, spot.lane.address);
                    if indices.len() > 1 && indices.contains(&spot.index) {
                        scope = ParamScope::Group(indices.to_vec());
                    } else if saved.is_none() {
                        scope = ParamScope::Empty;
                        self.select_echo(spot, Vec::new());
                    } else {
                        self.select_echo(spot, vec![spot.index]);
                    }
                }
                let value = if let Some(value) = saved {
                    value
                } else if spot.lane.waves_in_gain() {
                    let snap = self
                        .workspace
                        .window(spot.id)
                        .map_or(SnapMode::Grid, |win| win.snap);
                    let start =
                        self.session
                            .snap_sequence(spot.lane.address.track, spot.time, snap)?;
                    self.session
                        .default_parameter_curve(spot.id, spot.lane.address.track, start)?
                } else {
                    ParamCurve {
                        index: u64::MAX,
                        start: spot.time,
                        end: (spot.time + QUARTER).min(self.session.length()),
                        from: 1.0,
                        to: 1.0,
                        shape: 2,
                        flags: 0,
                    }
                };
                self.focus(TIMELINE);
                let reference_milliseconds =
                    self.vertical_active() && spot.lane.uses_vertical_clock();
                self.dialog = Some(Dialog::Parameter(ParamForm {
                    spot,
                    value,
                    clock: parameter_clock(&self.session, spot, value, reference_milliseconds)?,
                    reference_milliseconds,
                    scope,
                    field: None,
                    notice: None,
                }));
            }
            ParamCommand::Field(field) => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &mut self.dialog
                    && matches!(form.scope, ParamScope::Single)
                    && clock_component(field)
                        .is_none_or(|(_, component)| form.reference_milliseconds && component != 2)
                {
                    self.editor.set_text(&form.text(field));
                    form.field = Some(field);
                    self.focus(NAME);
                    self.editor
                        .driver(&mut self.fonts, &mut self.layouts)
                        .select_all();
                }
            }
            ParamCommand::ClockStep(field, up) => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &mut self.dialog
                    && matches!(form.scope, ParamScope::Single)
                    && form.reference_milliseconds
                    && let Some((row, component)) = clock_component(field)
                    && component != 2
                    && let Some(clock) = form.clock
                {
                    let step = [60_000, 1000, 0, 1][component];
                    let entered = clock[row] + if up { step } else { -step };
                    let mut value = form.value;
                    if i32::try_from(entered).is_ok()
                        && form.set_time(&mut value, row, entered, self.session.length())
                    {
                        form.clock = Some([value.start, value.end, value.end - value.start]);
                        form.value = value;
                        form.notice = None;
                    } else {
                        form.notice = Some(format!("Enter a valid {}", form.field_label(field)));
                    }
                }
            }
            ParamCommand::Shape(shape) => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &mut self.dialog
                    && matches!(form.scope, ParamScope::Single)
                {
                    form.value.shape = shape;
                }
            }
            ParamCommand::StartMode(flags) => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &mut self.dialog
                    && matches!(form.scope, ParamScope::Single)
                    && matches!(form.spot.lane.kind, 2 | 4)
                {
                    form.value.flags = flags;
                }
            }
            ParamCommand::StartFromCurrent => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &self.dialog
                {
                    if let ParamScope::Group(indices) = &form.scope {
                        let any_current = self
                            .echo_group_curves(form.spot, indices)
                            .iter()
                            .any(|curve| curve.flags == 1);
                        let edit = if any_current {
                            EchoGroupEdit::UseStoredStart
                        } else {
                            EchoGroupEdit::StartFromCurrent
                        };
                        self.edit_echo_group(edit)?;
                    } else if let Some(Dialog::Parameter(form)) = &mut self.dialog
                        && matches!(form.scope, ParamScope::Single)
                    {
                        form.value.flags = u32::from(form.value.flags != 1);
                    }
                }
            }
            ParamCommand::NeutralValue => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &mut self.dialog
                    && matches!(form.scope, ParamScope::Single)
                {
                    form.value.flags = if form.value.flags == 2 { 0 } else { 2 };
                }
            }
            ParamCommand::Flip(horizontal) => {
                if self.commit_parameter_field()?
                    && let Some(Dialog::Parameter(form)) = &mut self.dialog
                {
                    match form.scope {
                        ParamScope::Single if horizontal => {
                            std::mem::swap(&mut form.value.from, &mut form.value.to)
                        }
                        ParamScope::Single => {
                            let maximum = maximum(form.spot.lane) as f32;
                            form.value.from = maximum - form.value.from;
                            form.value.to = maximum - form.value.to;
                        }
                        ParamScope::Group(_) if !horizontal => {
                            self.edit_echo_group(EchoGroupEdit::FlipVertical)?
                        }
                        _ => {}
                    }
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
        let mut curve = form.value;
        let component = clock_component(field);
        let row = component.map_or(field, |(row, _)| row);
        let valid = if row < 3 {
            let mut entered = text.parse::<i32>().ok().map(i64::from).filter(|value| {
                form.spot.lane.kind == 2 || (0..=self.session.length()).contains(value)
            });
            if let Some((row, column)) = component {
                entered = entered.zip(form.clock).and_then(|(value, clock)| {
                    let range = [i64::MAX, 59, 0, 999][column];
                    let minimum = if row == 2 { 0 } else { -range };
                    if column == 2 || !(minimum..=range).contains(&value) {
                        return None;
                    }
                    let mut parts = clock_parts(clock[row], row);
                    parts[column] = value;
                    let milliseconds = 60_000 * parts[0] + 1000 * parts[1] + parts[3];
                    i32::try_from(milliseconds).ok().map(i64::from)
                });
            }
            let tick = if let (Some(ms), Some(clock)) = (entered, form.clock)
                && !form.reference_milliseconds
            {
                // An untouched whole-millisecond display must preserve the stored endpoint.
                if clock[row] == ms {
                    Some([curve.start, curve.end, curve.end - curve.start][row])
                } else {
                    let origin = if row == 2 {
                        self.session.score_seconds(form.spot.id, curve.start)?
                    } else {
                        0.0
                    };
                    let converted = self
                        .session
                        .score_ticks(form.spot.id, origin + ms as f64 / 1000.0)?;
                    Some(if row == 2 {
                        converted - curve.start
                    } else {
                        converted
                    })
                }
            } else {
                entered
            };
            tick.is_some_and(|tick| form.set_time(&mut curve, row, tick, self.session.length()))
        } else if let Ok(value) = text.parse::<f32>() {
            if value.is_finite()
                && (matches!(form.spot.lane.kind, 2 | 4)
                    || (0.0..=maximum(form.spot.lane) as f32).contains(&value))
            {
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
            form.notice = Some(format!("Enter a valid {}", form.field_label(field)));
            return Ok(false);
        }
        form.clock = parameter_clock(&self.session, form.spot, curve, form.reference_milliseconds)?;
        form.value = curve;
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
        if !matches!(form.scope, ParamScope::Single) {
            return self.dismiss_dialog();
        }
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

    pub(super) fn submit_add_parameter(&mut self) -> Result<(), String> {
        let Some(Dialog::AddParameter(form)) = &mut self.dialog else {
            return Ok(());
        };
        let Some(target) = form.selected().filter(|target| target.enabled()) else {
            return Ok(());
        };
        if let Err(error) =
            self.session
                .add_parameter(form.spot.id, form.spot.lane.address.track, target)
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
                4 => "WavesReverb / InGain".into(),
                _ => "Saved parameter".into(),
            };
            classic::raised(marks, Rect::new(row.x0, row.y0, graph.x0, row.y1), PANEL);
            if lane.kind == 2 || lane.kind == 0 {
                let captions: &[&str] = match (lane.kind, lane.parameter_index) {
                    (0, _) => &["Parameter"],
                    (_, 0) => &["Echo", "Wet/Dry", "Mix"],
                    _ => &["Echo", "Feedback"],
                };
                for (line, label) in captions.iter().enumerate() {
                    let top = row.y0 + 3.0 + line as f64 * 14.0;
                    self.label_fit_at_size(
                        marks,
                        label,
                        Rect::new(row.x0 + 4.0, top, graph.x0 - 2.0, top + 15.0),
                        INK,
                        9.0,
                        true,
                    );
                }
            } else if lane.waves_in_gain() {
                for (line, label) in ["Waves", "Reverb", "InGain"].into_iter().enumerate() {
                    self.label(
                        marks,
                        label,
                        row.x0 + 4.0,
                        row.y0 + 3.0 + line as f64 * 15.0,
                    );
                }
            } else {
                self.label_fit(
                    marks,
                    &title,
                    Rect::new(row.x0 + 4.0, row.y0 + 3.0, graph.x0 - 3.0, row.y0 + 20.0),
                    INK,
                );
            }
            classic::sunken(marks, graph, WHITE);
            if lane.kind != 0 {
                let selected = self.echo_indices(id, lane.address);
                marks.push(Mark::PushClip(graph.inset(-1.0)));
                for curve in curves {
                    if !lane.reference_time || lane.kind == 2 {
                        let selected = selected.contains(&curve.index);
                        let color = if selected {
                            [255, 0, 0]
                        } else if lane.kind == 2 {
                            [0, 0, 255]
                        } else {
                            classic::SELECTION
                        };
                        Self::paint_param_curve(marks, graph, lane, curve, start, zoom, color);
                        if lane.kind == 2 && !flat_reference_echo(lane, curve) {
                            let bounds = echo_curve_extent(graph, lane, curve, start, zoom);
                            Self::paint_echo_curve_frame(marks, bounds, selected);
                        }
                    }
                }
                if let Some(drag) = &self.echo_drag
                    && drag.spot.id == id
                    && drag.spot.lane.address == lane.address
                    && self.pointer.distance(drag.origin) >= 3.0
                {
                    let (preview, _) = self.preview_echo_drag(drag, length);
                    for curve in preview {
                        let bounds =
                            echo_curve_extent(graph, lane, curve, start, zoom).intersect(graph);
                        if !bounds.is_zero_area() {
                            classic::focus(marks, bounds, INK);
                        }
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
                marks.push(Mark::PopClip);
            }
            self.controls.push(Control::new(
                Command::Parameter(ParamCommand::Lane(id, lane.address)),
                row,
                title,
            ));
        }
    }

    fn paint_echo_curve_frame(marks: &mut Vec<Mark>, bounds: Rect, selected: bool) {
        let width = if selected { 0.75 } else { 1.0 };
        for x in [bounds.x0, bounds.x1 - width] {
            marks.push(Mark::Rect(
                Rect::new(x, bounds.y0, x + width, bounds.y1),
                INK,
            ));
        }
        for y in [bounds.y0, bounds.y1 - width] {
            marks.push(Mark::Rect(
                Rect::new(bounds.x0, y, bounds.x1, y + width),
                INK,
            ));
        }
        if selected {
            let xs = [bounds.x0, bounds.center().x, bounds.x1];
            let ys = [bounds.y0, bounds.center().y, bounds.y1];
            for (column, x) in xs.into_iter().enumerate() {
                for (row, y) in ys.into_iter().enumerate() {
                    if (column, row) != (1, 1) {
                        marks.push(Mark::Rect(Rect::from_center_size((x, y), (2.5, 2.5)), INK));
                    }
                }
            }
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
        if flat_reference_echo(lane, curve) {
            if (graph.x0..graph.x1).contains(&begin) {
                marks.push(Mark::Rect(
                    Rect::new(
                        begin,
                        curve_y(graph, f64::from(curve.from), lane),
                        begin + 1.0,
                        graph.y1 - 2.0,
                    ),
                    color,
                ));
            }
            return;
        }
        let baseline = if lane.waves_in_gain() {
            marks.push(Mark::Rect(
                Rect::new(left, graph.y0 + 2.0, right, graph.y1 - 2.0),
                [215, 223, 235],
            ));
            graph.y1 - 1.0
        } else if lane.kind == 2 {
            graph.y1 - 1.0
        } else {
            graph.y1 - 2.0
        };
        let mut path = vello_gpu::kurbo::BezPath::new();
        path.move_to((left, baseline));
        for step in 0..=20 {
            let x = left + (right - left) * f64::from(step) / 20.0;
            let value = curve.value((x - begin) / (end - begin));
            path.line_to((x, curve_y(graph, value, lane)));
        }
        path.line_to((right, baseline));
        path.close_path();
        marks.push(Mark::Path(path, color));
    }

    pub(super) fn refresh_parameter_track(&mut self) -> Result<(), String> {
        if let Some(Dialog::ParameterTrack(form)) = &mut self.dialog {
            form.properties = self
                .session
                .parameter_track_properties(form.spot.id, form.spot.lane.address)?;
        }
        Ok(())
    }

    pub(super) fn close_parameter_track_group(&mut self) -> bool {
        if let Some(Dialog::ParameterTrack(form)) = &mut self.dialog
            && form.group_first.take().is_some()
        {
            form.group_drag = None;
            self.focus_chrome(Command::Parameter(ParamCommand::TrackGroupList));
            return true;
        }
        false
    }

    fn parameter_track_bounds(&self) -> Rect {
        Rect::from_center_size(self.sections.dialog.center(), (462.0, 256.0))
    }

    fn parameter_track_group_dropdown(bounds: Rect) -> Rect {
        Rect::from_origin_size((bounds.x0 + 109.0, bounds.y0 + 75.0), (98.0, 24.0))
    }

    fn parameter_track_group_list(height: f64, dropdown: Rect, first: u32) -> (Rect, ScrollBar) {
        let list_height = f64::from(PARAM_TRACK_GROUP_ROWS) * 18.0 + 6.0;
        let top = dropdown.y1.min(height - list_height - 2.0);
        let list = Rect::new(dropdown.x0, top, dropdown.x1, top + list_height);
        let scrollbar = ScrollBar::vertical(
            Rect::new(list.x1 - 17.0, list.y0 + 2.0, list.x1 - 2.0, list.y1 - 2.0),
            f64::from(first - 1),
            f64::from(PARAM_TRACK_GROUPS),
            f64::from(PARAM_TRACK_GROUP_ROWS),
        );
        (list, scrollbar)
    }

    pub(super) fn press_parameter_track_group_thumb(&mut self) -> bool {
        let Some(Dialog::ParameterTrack(form)) = &self.dialog else {
            return false;
        };
        let Some(first) = form.group_first else {
            return false;
        };
        let dropdown = Self::parameter_track_group_dropdown(self.parameter_track_bounds());
        let height = self
            .window
            .inner_size()
            .to_logical::<f64>(self.window.scale_factor())
            .height;
        let (_, scroll) = Self::parameter_track_group_list(height, dropdown, first);
        if scroll.thumb.contains(self.pointer)
            && let Some(Dialog::ParameterTrack(form)) = &mut self.dialog
        {
            form.group_drag = Some(ParamGroupDrag {
                origin_y: self.pointer.y,
                first,
                pixels_per_row: (scroll.track.height() - scroll.thumb.height()) / scroll.maximum,
            });
            self.pressed = None;
            true
        } else {
            false
        }
    }

    pub(super) fn drag_parameter_track_group_thumb(&mut self) -> bool {
        let Some(Dialog::ParameterTrack(form)) = &mut self.dialog else {
            return false;
        };
        let Some(drag) = &form.group_drag else {
            return false;
        };
        let step = ((self.pointer.y - drag.origin_y) / drag.pixels_per_row).round() as i32;
        let first = drag
            .first
            .saturating_add_signed(step)
            .clamp(1, PARAM_TRACK_GROUPS - PARAM_TRACK_GROUP_ROWS + 1);
        form.group_first = Some(first);
        self.focus_chrome(Command::Parameter(ParamCommand::TrackGroup(first)));
        true
    }

    pub(super) fn release_parameter_track_group_thumb(&mut self) -> bool {
        if let Some(Dialog::ParameterTrack(form)) = &mut self.dialog {
            return form.group_drag.take().is_some();
        }
        false
    }

    pub(super) fn move_parameter_track_group(&mut self, key: NamedKey) -> bool {
        let Some(Dialog::ParameterTrack(form)) = &mut self.dialog else {
            return false;
        };
        let Some(first) = &mut form.group_first else {
            return false;
        };
        let focused = match self.chrome_focus {
            Some(Command::Parameter(ParamCommand::TrackGroup(group))) => group,
            _ => *first,
        };
        let group = match key {
            NamedKey::ArrowUp => focused.saturating_sub(1).max(1),
            NamedKey::ArrowDown => (focused + 1).min(PARAM_TRACK_GROUPS),
            NamedKey::PageUp => focused.saturating_sub(PARAM_TRACK_GROUP_ROWS).max(1),
            NamedKey::PageDown => (focused + PARAM_TRACK_GROUP_ROWS).min(PARAM_TRACK_GROUPS),
            NamedKey::Home => 1,
            NamedKey::End => PARAM_TRACK_GROUPS,
            _ => return false,
        };
        *first = (*first)
            .clamp(
                group.saturating_sub(PARAM_TRACK_GROUP_ROWS - 1).max(1),
                group,
            )
            .min(PARAM_TRACK_GROUPS - PARAM_TRACK_GROUP_ROWS + 1);
        self.focus_chrome(Command::Parameter(ParamCommand::TrackGroup(group)));
        true
    }

    pub(super) fn wheel_parameter_track_group(&mut self, scroll: MouseScrollDelta) -> bool {
        if !matches!(self.dialog, Some(Dialog::ParameterTrack(ref form)) if form.group_first.is_some())
        {
            return false;
        }
        let delta = match scroll {
            MouseScrollDelta::LineDelta(_, y) => -y as i32,
            MouseScrollDelta::PixelDelta(p) => {
                -(p.y / (18.0 * self.window.scale_factor())).round() as i32
            }
        };
        if delta != 0 {
            self.command(Command::Parameter(ParamCommand::TrackGroupScroll(delta)));
        }
        true
    }

    pub(super) fn paint_parameter_track(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::ParameterTrack(form)) = &self.dialog else {
            return;
        };
        let bounds = self.parameter_track_bounds();
        let rect = |x, y, w, h| Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (w, h));
        let page = form.page;
        let issue = form.properties.issue.clone();
        let enabled = issue.is_empty();
        let group_label = form.group_label();
        let current_group = form.selected_group();
        let first = form.group_first;
        let dragging_group = form.group_drag.is_some();
        let flags =
            [ParamTrackFlag::Play, ParamTrackFlag::Clock].map(|flag| flag.value(&form.properties));
        let object_fields = [
            ("Object", form.properties.object.clone()),
            ("PChannels", form.properties.channels.clone()),
            (
                "Stage / Buffer / Object Index",
                form.properties.address.clone(),
            ),
            ("Time Format", form.properties.time_format.clone()),
        ];
        self.paint_dialog_frame(marks, bounds, "Parameter Control Track Properties");
        for (page_id, label, x, width) in [
            (
                ParamTrackPage::Groups,
                "Track Group Assignment",
                12.0,
                171.0,
            ),
            (ParamTrackPage::Flags, "Flags", 183.0, 64.0),
            (ParamTrackPage::Object, "Object", 247.0, 76.0),
        ] {
            let mut tab = Control::new(
                Command::Parameter(ParamCommand::TrackPage(page_id)),
                rect(x, 30.0, width, 25.0),
                label,
            );
            tab.selected = page_id == page;
            self.control(marks, tab);
        }
        let dropdown = Self::parameter_track_group_dropdown(bounds);
        match page {
            ParamTrackPage::Groups => {
                self.label(marks, "Track Group", bounds.x0 + 18.0, bounds.y0 + 79.0);
                self.paint_classic_combo(
                    marks,
                    Control::new(
                        Command::Parameter(ParamCommand::TrackGroupList),
                        dropdown,
                        group_label,
                    )
                    .enabled(enabled),
                );
                self.label_fit(
                    marks,
                    "Parameter Control tracks belong to a single Track Group.",
                    rect(18.0, 110.0, 416.0, 20.0),
                    INK,
                );
            }
            ParamTrackPage::Flags => {
                self.paint_parameter_track_flags(marks, bounds, flags, enabled)
            }
            ParamTrackPage::Object => {
                for (row, (label, value)) in object_fields.into_iter().enumerate() {
                    if row >= 2 && value.is_empty() {
                        continue;
                    }
                    let y = 73.0 + row as f64 * 28.0;
                    self.label_fit(marks, label, rect(18.0, y + 3.0, 173.0, 20.0), INK);
                    let mut field = Control::new(
                        Command::Parameter(ParamCommand::TrackObjectField(label)),
                        rect(194.0, y, 248.0, 23.0),
                        value,
                    )
                    .enabled(false);
                    field.widget = Widget::Field;
                    self.control(marks, field);
                }
            }
        }
        if !enabled {
            self.label_fit(marks, &issue, rect(18.0, 191.0, 423.0, 20.0), [145, 14, 14]);
        }
        self.control(
            marks,
            Control::new(
                Command::Answer(Answer::Ok),
                rect(372.0, 220.0, 75.0, 24.0),
                "Close",
            ),
        );
        if let Some(first) = first {
            self.paint_parameter_track_groups(
                marks,
                size,
                dropdown,
                first,
                current_group,
                dragging_group,
            );
        }
    }

    fn paint_parameter_track_flags(
        &mut self,
        marks: &mut Vec<Mark>,
        bounds: Rect,
        values: [bool; 2],
        enabled: bool,
    ) {
        use ParamTrackFlag::{Clock, Play, Unavailable};
        let controls = [
            (Play, true, 0, 0),
            (Unavailable("Enable Control"), false, 0, 1),
            (Unavailable("Send Notifications"), false, 0, 2),
            (Clock, true, 0, 3),
            (Unavailable("Audition (Design) Only"), false, 0, 4),
            (Unavailable("Recompose on Play"), false, 0, 6),
            (Unavailable("Recompose on Loop"), false, 0, 7),
            (Unavailable("Override Primary"), false, 1, 0),
            (Unavailable("Override All"), false, 1, 1),
            (Unavailable("Fallback"), false, 1, 2),
            (
                Unavailable("Controlling Segment: Override Primary"),
                false,
                1,
                3,
            ),
            (
                Unavailable("Controlling Segment: Override Notification"),
                false,
                1,
                4,
            ),
            (Unavailable("Transition: Use settings from"), false, 1, 5),
            (Unavailable("Start of Source Segment"), false, 1, 6),
            (Unavailable("Current in Source Segment"), false, 1, 7),
            (Unavailable("Start of Destination Segment"), false, 1, 8),
        ];
        for (flag, editable, column, row) in controls {
            let x = bounds.x0 + if column == 0 { 14.0 } else { 178.0 };
            let y = bounds.y0 + 62.0 + f64::from(row) * 17.0;
            let mut checkbox = Control::new(
                Command::Parameter(ParamCommand::TrackFlag(flag)),
                Rect::from_origin_size((x, y), (if column == 0 { 166.0 } else { 277.0 }, 17.0)),
                flag.label(),
            )
            .enabled(editable && enabled);
            checkbox.widget = if column == 1 && row >= 6 {
                Widget::Radio
            } else {
                Widget::Check
            };
            checkbox.selected = match flag {
                Play => values[0],
                Clock => values[1],
                Unavailable(_) => false,
            };
            self.control(marks, checkbox);
        }
    }

    fn paint_parameter_track_groups(
        &mut self,
        marks: &mut Vec<Mark>,
        size: LogicalSize<f64>,
        dropdown: Rect,
        first: u32,
        selected: Option<u32>,
        dragging: bool,
    ) {
        let (list, scrollbar) = Self::parameter_track_group_list(size.height, dropdown, first);
        classic::raised(marks, list, WHITE);
        self.controls
            .retain(|control| control.command == Command::Parameter(ParamCommand::TrackGroupList));
        for group in first..first + PARAM_TRACK_GROUP_ROWS {
            let top = list.y0 + 3.0 + f64::from(group - first) * 18.0;
            self.control(
                marks,
                Control::new(
                    Command::Parameter(ParamCommand::TrackGroup(group)),
                    Rect::new(list.x0 + 3.0, top, list.x1 - 18.0, top + 18.0),
                    group.to_string(),
                )
                .row(selected == Some(group)),
            );
        }
        let pressed = if dragging {
            Some(scrollbar.thumb)
        } else {
            match self.pressed {
                Some(Command::Parameter(ParamCommand::TrackGroupScroll(-1)))
                    if scrollbar.left.contains(self.pointer) =>
                {
                    Some(scrollbar.left)
                }
                Some(Command::Parameter(ParamCommand::TrackGroupScroll(1)))
                    if scrollbar.right.contains(self.pointer) =>
                {
                    Some(scrollbar.right)
                }
                _ => None,
            }
        };
        scrollbar.paint(marks, pressed);
        let page_up = Rect::new(
            scrollbar.track.x0,
            scrollbar.track.y0,
            scrollbar.track.x1,
            scrollbar.thumb.y0,
        );
        let page_down = Rect::new(
            scrollbar.track.x0,
            scrollbar.thumb.y1,
            scrollbar.track.x1,
            scrollbar.track.y1,
        );
        for (bounds, delta, label) in [
            (scrollbar.left, -1, "Scroll up"),
            (scrollbar.right, 1, "Scroll down"),
            (
                page_up,
                -(PARAM_TRACK_GROUP_ROWS as i32),
                "Previous track groups",
            ),
            (
                page_down,
                PARAM_TRACK_GROUP_ROWS as i32,
                "Next track groups",
            ),
        ] {
            if !bounds.is_zero_area() {
                self.controls.push(
                    Control::new(
                        Command::Parameter(ParamCommand::TrackGroupScroll(delta)),
                        bounds,
                        label,
                    )
                    .enabled(if delta < 0 {
                        first > 1
                    } else {
                        first + PARAM_TRACK_GROUP_ROWS <= PARAM_TRACK_GROUPS
                    }),
                );
            }
        }
    }

    pub(super) fn paint_add_parameter(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::AddParameter(form)) = &self.dialog else {
            return;
        };
        let stage = form.stage;
        let notice = form.notice.clone();
        let enabled = form.selected().is_some_and(ParamTarget::enabled);
        let (object, parameter) =
            form.selected()
                .map_or((String::new(), String::new()), |target| {
                    let (object, parameter) = target.labels();
                    (object.into(), parameter.into())
                });
        let channels = form
            .selected()
            .and_then(|target| {
                (!target.performance()).then(|| {
                    if target.channel() > MAX_PCHANNEL {
                        "All".into()
                    } else {
                        (u64::from(target.channel()) + 1).to_string()
                    }
                })
            })
            .unwrap_or_default();
        let bounds = Rect::from_center_size(self.sections.dialog.center(), (422.0, 233.0));
        let (x, y) = (bounds.x0, bounds.y0);
        self.paint_dialog_frame(marks, bounds, "Add Parameter");
        for (tools, label, offset) in [(false, "DMOs", 16.0), (true, "Tools", 109.0)] {
            let mut control = Control::new(
                Command::Parameter(ParamCommand::TargetMode(tools)),
                Rect::from_origin_size((x + offset, y + 34.0), (86.0, 21.0)),
                label,
            );
            control.widget = Widget::Radio;
            control.selected = stage.tools() == tools;
            self.control(marks, control);
        }
        for (choice, label, row) in [
            (ParamChoice::Stage, stage.label().into(), 0.0),
            (ParamChoice::Object, object, 1.0),
            (ParamChoice::Parameter, parameter, 3.0),
        ] {
            let top = y + 60.0 + row * 26.0;
            self.label(marks, choice.label(), x + 16.0, top + 3.0);
            let selectable = choice == ParamChoice::Stage || !label.is_empty();
            self.paint_classic_combo(
                marks,
                Control::new(
                    Command::Menu(Menu::ParameterChoice(choice)),
                    Rect::from_origin_size((x + 118.0, top), (288.0, 22.0)),
                    label,
                )
                .enabled(selectable),
            );
        }
        self.label(marks, "PChannels", x + 16.0, y + 115.0);
        self.label(marks, &channels, x + 121.0, y + 115.0);
        if let Some(notice) = notice {
            self.label_fit(
                marks,
                &notice,
                Rect::new(x + 14.0, y + 166.0, bounds.x1 - 12.0, y + 190.0),
                [145, 14, 14],
            );
        }
        for (answer, label, offset) in [(Answer::Ok, "OK", 165.0), (Answer::Cancel, "Cancel", 82.0)]
        {
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::from_origin_size((bounds.x1 - offset, bounds.y1 - 34.0), (71.0, 23.0)),
                    label,
                )
                .enabled(answer == Answer::Cancel || enabled),
            );
        }
        if let Some((menu @ Menu::ParameterChoice(_), anchor)) = self.menu {
            self.controls
                .retain(|control| control.command == Command::Menu(menu));
            self.paint_popup(marks, size, menu, anchor, None);
        }
    }

    pub(super) fn paint_parameter_dialog(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::Parameter(form)) = &self.dialog else {
            return;
        };
        let bounds = self.param_dialog();
        let field = form.field;
        let single = matches!(form.scope, ParamScope::Single);
        let split_clock = form.reference_milliseconds;
        let group = match &form.scope {
            ParamScope::Group(indices) => self.echo_group_curves(form.spot, indices),
            _ => Vec::new(),
        };
        let clock_values: Vec<_> = group
            .iter()
            .map(|&curve| {
                parameter_clock(&self.session, form.spot, curve, form.reference_milliseconds)
                    .ok()
                    .flatten()
            })
            .collect();
        let input_fields = if split_clock {
            (CLOCK_COMPONENT_BASE..CLOCK_COMPONENT_BASE + 12)
                .chain(3..5)
                .collect::<Vec<_>>()
        } else {
            (0..PARAM_FIELDS.len()).collect()
        };
        let fields: Vec<_> = input_fields
            .into_iter()
            .map(|field| {
                let value = if single {
                    form.text(field)
                } else {
                    let mut entries = group
                        .iter()
                        .zip(&clock_values)
                        .map(|(&curve, &clock)| ParamForm::value_text(curve, clock, field));
                    let first = entries.next().unwrap_or_default();
                    if entries.all(|other| other == first) {
                        first
                    } else {
                        "----------".into()
                    }
                };
                (field, form.field_label(field), value)
            })
            .collect();
        let shape_value = if single {
            Some(form.value.shape)
        } else {
            group
                .first()
                .map(|curve| curve.shape)
                .filter(|&shape| group.iter().all(|curve| curve.shape == shape))
        };
        let shape = PARAM_SHAPES
            .iter()
            .find(|(shape, _)| Some(*shape) == shape_value)
            .map_or(
                if shape_value.is_some() {
                    "Saved Shape"
                } else {
                    "----------"
                },
                |(shape, text)| form.shape_label(*shape, text),
            );
        let waves = form.spot.lane.waves_in_gain();
        let echo = form.spot.lane.kind == 2;
        let mode = PARAM_START_MODES
            .get(form.value.flags as usize)
            .copied()
            .unwrap_or("Saved Start Mode");
        let can_flip =
            single && !waves && matches!(form.value.shape, 2 | 16) && form.value.flags == 0;
        let can_edit_group = group.len() > 1 && group.iter().copied().all(editable_echo_curve);
        let can_flip_vertical = echo
            && (can_edit_group
                || single && form.value.flags == 0 && editable_echo_curve(form.value));
        let current = if single {
            form.value.flags == 1
        } else {
            group.iter().any(|curve| curve.flags == 1)
        };
        let mixed = !single && current && group.iter().any(|curve| curve.flags != 1);
        let neutral = single && form.value.flags == 2;
        let notice = form.notice.clone();
        self.paint_dialog_frame(marks, bounds, "Curve Properties");
        if split_clock {
            for (column, label) in CLOCK_COLUMNS.into_iter().enumerate() {
                let first = self.param_field(CLOCK_COMPONENT_BASE + column);
                self.label(marks, label, first.x0 + 3.0, first.y0 - 15.0);
            }
            for (row, label) in PARAM_FIELDS[..3].iter().enumerate() {
                let first = self.param_field(CLOCK_COMPONENT_BASE + row * 4);
                self.label(marks, label, bounds.x0 + 12.0, first.y0 + 4.0);
            }
        }
        for (index, label, value) in fields {
            let rect = self.param_field(index);
            let component = clock_component(index);
            if component.is_none() {
                self.label_fit(
                    marks,
                    label,
                    Rect::new(bounds.x0 + 12.0, rect.y0 + 4.0, rect.x0 - 5.0, rect.y1),
                    INK,
                );
            }
            let editable = single && component.is_none_or(|(_, column)| column != 2);
            let mut entry =
                Control::new(Command::Parameter(ParamCommand::Field(index)), rect, value)
                    .enabled(editable);
            entry.widget = Widget::Field;
            if field == Some(index) && self.focus == NAME {
                self.paint_field(marks, rect, true, &self.window.clone());
                self.controls.push(entry);
            } else {
                self.control(marks, entry);
            }
            if component.is_some() {
                for up in [true, false] {
                    let y = if up { rect.y0 } else { rect.center().y };
                    self.control(
                        marks,
                        Control::new(
                            Command::Parameter(ParamCommand::ClockStep(index, up)),
                            Rect::from_origin_size((rect.x1, y), (14.0, rect.height() / 2.0)),
                            format!("{} {label}", if up { "Increase" } else { "Decrease" }),
                        )
                        .enabled(editable),
                    );
                }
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
        self.paint_classic_combo(
            marks,
            Control::new(Command::Menu(Menu::ParameterShape), shape_box, shape).enabled(single),
        );
        if waves {
            let rect = self.param_field(6);
            self.label(marks, "Start Mode", bounds.x0 + 12.0, rect.y0 + 4.0);
            self.paint_classic_combo(
                marks,
                Control::new(Command::Menu(Menu::ParameterStartMode), rect, mode),
            );
        }
        if echo {
            let row = self.param_field(6);
            for (command, label, x, enabled, checked, mixed) in [
                (
                    ParamCommand::StartFromCurrent,
                    "Start From Current",
                    bounds.x0 + 13.0,
                    single || can_edit_group,
                    current,
                    mixed,
                ),
                (
                    ParamCommand::NeutralValue,
                    "Neutral Value",
                    bounds.x0 + 223.0,
                    single,
                    neutral,
                    false,
                ),
            ] {
                let mut checkbox = Control::new(
                    Command::Parameter(command),
                    Rect::from_origin_size((x, row.y0), (200.0, row.height())),
                    label,
                )
                .enabled(enabled);
                checkbox.widget = if mixed {
                    Widget::CheckMixed
                } else {
                    Widget::Check
                };
                checkbox.selected = checked;
                self.control(marks, checkbox);
            }
        }
        if let Some(notice) = notice {
            self.label_fit(
                marks,
                &notice,
                self.param_field(if waves || echo { 7 } else { 6 }),
                [145, 14, 14],
            );
        } else if waves {
            self.label(
                marks,
                "Playback uses the AudioPath's default reverb gain.",
                bounds.x0 + 12.0,
                self.param_field(7).y0 + 4.0,
            );
        }
        let bottom = bounds.y1 - 35.0;
        self.control(
            marks,
            Control::new(
                Command::Parameter(ParamCommand::Flip(true)),
                Rect::from_origin_size((bounds.x0 + 13.0, bottom), (132.0, 24.0)),
                "Flip Horizontal",
            )
            .enabled(can_flip),
        );
        if echo {
            self.control(
                marks,
                Control::new(
                    Command::Parameter(ParamCommand::Flip(false)),
                    Rect::from_origin_size((bounds.x0 + 150.0, bottom), (115.0, 24.0)),
                    "Flip Vertical",
                )
                .enabled(can_flip_vertical),
            );
        }
        let buttons: &[(Answer, &str)] = if single {
            &[(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
        } else {
            &[(Answer::Ok, "Close")]
        };
        for (index, &(answer, title)) in buttons.iter().enumerate() {
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::from_origin_size(
                        (
                            bounds.x1 - 89.0 - (buttons.len() - 1 - index) as f64 * 82.0,
                            bottom,
                        ),
                        (77.0, 24.0),
                    ),
                    title,
                ),
            );
        }
        if let Some((menu @ (Menu::ParameterShape | Menu::ParameterStartMode), anchor)) = self.menu
        {
            self.controls
                .retain(|control| control.command == Command::Menu(menu));
            self.paint_popup(marks, size, menu, anchor, None);
        }
    }
}

impl ParamForm {
    pub(super) fn field_label(&self, field: usize) -> &'static str {
        if let Some((row, column)) = clock_component(field) {
            CLOCK_COMPONENT_LABELS[row][column]
        } else if field < CLOCK_FIELDS.len() && self.clock.is_some() {
            CLOCK_FIELDS[field]
        } else {
            PARAM_FIELDS[field]
        }
    }

    fn text(&self, field: usize) -> String {
        Self::value_text(self.value, self.clock, field)
    }

    fn value_text(curve: ParamCurve, clock: Option<[i64; 3]>, field: usize) -> String {
        if let Some((row, column)) = clock_component(field) {
            return clock.map_or_else(String::new, |clock| {
                clock_parts(clock[row], row)[column].to_string()
            });
        }
        if let Some(clock) = clock
            && field < clock.len()
        {
            return clock[field].to_string();
        }
        match field {
            0 => curve.start.to_string(),
            1 => curve.end.to_string(),
            2 => (curve.end - curve.start).to_string(),
            3 => curve.from.to_string(),
            _ => curve.to.to_string(),
        }
    }

    fn set_time(&self, curve: &mut ParamCurve, row: usize, value: i64, length: i64) -> bool {
        let maximum = if self.spot.lane.kind == 2 {
            i64::from(i32::MAX)
        } else {
            length
        };
        match row {
            0 if value + (curve.end - curve.start) <= maximum => {
                curve.end = value + curve.end - curve.start;
                curve.start = value;
            }
            1 if (curve.start..=maximum).contains(&value) => curve.end = value,
            2 if value >= 0 && curve.start + value <= maximum => curve.end = curve.start + value,
            _ => return false,
        }
        true
    }

    pub(super) fn supports_shape(&self, shape: u32) -> bool {
        matches!(self.spot.lane.kind, 2 | 4) || shape <= 2
    }

    pub(super) fn shape_label(&self, shape: u32, shared: &'static str) -> &'static str {
        match (matches!(self.spot.lane.kind, 2 | 4), shape) {
            (true, 4) => "Exponential",
            (true, 8) => "Logarithmic",
            _ => shared,
        }
    }

    pub(super) fn start_mode_selected(&self, flags: u32) -> bool {
        self.value.flags == flags
    }
}
