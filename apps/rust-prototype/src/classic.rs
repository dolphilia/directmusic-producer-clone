use vello_gpu::kurbo::{BezPath, Circle, Point, Rect, Shape};

use crate::drawing::{Mark, Rgb};

pub const FACE: Rgb = [192, 192, 192];
pub const PANEL: Rgb = [236, 236, 236];
pub const WORKSPACE: Rgb = [168, 168, 168];
pub const WHITE: Rgb = [255, 255, 255];
pub const INK: Rgb = [0, 0, 0];
pub const SHADOW: Rgb = [128, 128, 128];
pub const DARK: Rgb = [64, 64, 64];
pub const SELECTION: Rgb = [0, 0, 128];

#[derive(Clone, Copy, Default)]
pub struct State {
    pub enabled: bool,
    pub pressed: bool,
    pub selected: bool,
    pub focused: bool,
}

pub fn rgb(value: u32) -> Rgb {
    [(value >> 16) as u8, (value >> 8) as u8, value as u8]
}

pub fn colour_swatch(marks: &mut Vec<Mark>, bounds: Rect, value: u32, state: State) {
    let border = bounds.inset(-2.0);
    if state.selected {
        marks.push(Mark::Rect(border.inset(1.0), INK));
    }
    let area = border.inset(2.0);
    sunken(marks, area, rgb(value));
    if state.pressed || state.focused {
        focus(marks, bounds.inset(-1.0), INK);
    }
}

pub fn slider_fraction(bounds: Rect, x: f64) -> f64 {
    ((x - bounds.x0 - 4.0) / (bounds.width() - 8.0).max(1.0)).clamp(0.0, 1.0)
}

pub fn slider(marks: &mut Vec<Mark>, bounds: Rect, fraction: f64, state: State) {
    let track = Rect::new(
        bounds.x0 + 4.0,
        bounds.center().y - 1.0,
        bounds.x1 - 4.0,
        bounds.center().y + 2.0,
    );
    sunken(marks, track, FACE);
    let x = track.x0 + track.width() * fraction;
    let thumb = Rect::from_center_size((x, bounds.center().y), (6.0, 13.0));
    if state.pressed {
        sunken(marks, thumb, FACE);
    } else {
        raised(marks, thumb, FACE);
    }
    if state.focused {
        focus(marks, bounds.inset(-1.0), INK);
    }
}

pub fn checkbox(marks: &mut Vec<Mark>, rect: Rect, state: State, mixed: bool) -> Rgb {
    let box_rect = Rect::new(
        rect.x0 + 3.0,
        rect.center().y - 7.0,
        rect.x0 + 17.0,
        rect.center().y + 7.0,
    );
    let color = if state.enabled { INK } else { SHADOW };
    sunken(
        marks,
        box_rect,
        if state.enabled && !state.pressed {
            WHITE
        } else {
            FACE
        },
    );
    if mixed {
        marks.push(Mark::Rect(
            Rect::from_center_size(box_rect.center(), (7.0, 3.0)),
            color,
        ));
    } else if state.selected {
        let (x, y) = (box_rect.x0, box_rect.y0);
        let mut tick = BezPath::new();
        tick.move_to((x + 3.0, y + 6.0));
        tick.line_to((x + 6.0, y + 9.0));
        tick.line_to((x + 11.0, y + 3.0));
        tick.line_to((x + 11.0, y + 6.0));
        tick.line_to((x + 6.0, y + 12.0));
        tick.line_to((x + 3.0, y + 9.0));
        tick.close_path();
        marks.push(Mark::Path(tick, color));
    }
    if state.focused {
        focus(
            marks,
            Rect::new(rect.x0 + 20.0, rect.y0 + 2.0, rect.x1 - 2.0, rect.y1 - 2.0),
            INK,
        );
    }
    color
}

pub fn radio(marks: &mut Vec<Mark>, rect: Rect, state: State) -> Rgb {
    let center = Point::new(rect.x0 + 10.0, rect.center().y);
    let color = if state.enabled { INK } else { SHADOW };
    let face = if state.enabled && !state.pressed {
        WHITE
    } else {
        FACE
    };
    for (radius, fill) in [(7.0, WHITE), (6.0, DARK), (4.5, face)] {
        marks.push(Mark::Path(Circle::new(center, radius).to_path(0.1), fill));
    }
    if state.selected {
        marks.push(Mark::Path(Circle::new(center, 2.7).to_path(0.1), color));
    }
    if state.focused {
        focus(
            marks,
            Rect::new(rect.x0 + 20.0, rect.y0 + 2.0, rect.x1 - 2.0, rect.y1 - 2.0),
            INK,
        );
    }
    color
}

fn edges(marks: &mut Vec<Mark>, rect: Rect, top_left: Rgb, bottom_right: Rgb) {
    let Rect { x0, y0, x1, y1 } = rect;
    marks.extend([
        Mark::Rect(Rect::new(x0, y0, x1, y0 + 1.0), top_left),
        Mark::Rect(Rect::new(x0, y0 + 1.0, x0 + 1.0, y1), top_left),
        Mark::Rect(Rect::new(x0 + 1.0, y1 - 1.0, x1, y1), bottom_right),
        Mark::Rect(Rect::new(x1 - 1.0, y0 + 1.0, x1, y1 - 1.0), bottom_right),
    ]);
}

pub fn raised(marks: &mut Vec<Mark>, rect: Rect, face: Rgb) {
    marks.push(Mark::Rect(rect, face));
    edges(marks, rect, WHITE, DARK);
    edges(marks, rect.inset(-1.0), PANEL, SHADOW);
}

pub fn sunken(marks: &mut Vec<Mark>, rect: Rect, fill: Rgb) {
    marks.push(Mark::Rect(rect, fill));
    edges(marks, rect, SHADOW, WHITE);
    edges(marks, rect.inset(-1.0), DARK, PANEL);
}

pub fn focus(marks: &mut Vec<Mark>, rect: Rect, color: Rgb) {
    for x in (rect.x0.ceil() as i32..rect.x1 as i32).step_by(2) {
        let x = f64::from(x);
        for y in [rect.y0, rect.y1 - 1.0] {
            marks.push(Mark::Rect(Rect::new(x, y, x + 1.0, y + 1.0), color));
        }
    }
    for y in (rect.y0.ceil() as i32 + 1..rect.y1 as i32 - 1).step_by(2) {
        let y = f64::from(y);
        for x in [rect.x0, rect.x1 - 1.0] {
            marks.push(Mark::Rect(Rect::new(x, y, x + 1.0, y + 1.0), color));
        }
    }
}

pub fn button(marks: &mut Vec<Mark>, rect: Rect, state: State) -> (f64, Rgb) {
    let down = state.enabled && (state.pressed || state.selected);
    if down {
        sunken(marks, rect, FACE);
    } else {
        raised(marks, rect, PANEL);
    }
    if state.enabled && state.focused {
        focus(marks, rect.inset(-4.0), INK);
    }
    (
        if down { 1.0 } else { 0.0 },
        if state.enabled { INK } else { SHADOW },
    )
}

pub fn row(marks: &mut Vec<Mark>, rect: Rect, state: State) -> Rgb {
    let color = if state.selected {
        marks.push(Mark::Rect(rect, SELECTION));
        WHITE
    } else if state.enabled {
        INK
    } else {
        SHADOW
    };
    if state.focused {
        focus(marks, rect.inset(-1.0), color);
    }
    color
}

pub fn title(marks: &mut Vec<Mark>, rect: Rect, active: bool) {
    let (left, right) = if active {
        (SELECTION, [16, 132, 208])
    } else {
        (SHADOW, [176, 176, 176])
    };
    let steps = (rect.width() as i32).clamp(1, 48);
    for i in 0..steps {
        let shade = std::array::from_fn(|channel| {
            let start = f64::from(left[channel]);
            let end = f64::from(right[channel]);
            (start + (end - start) * f64::from(i) / f64::from((steps - 1).max(1))).round() as u8
        });
        let x0 = rect.x0 + (rect.width() * f64::from(i) / f64::from(steps)).round();
        let x1 = if i + 1 == steps {
            rect.x1
        } else {
            rect.x0 + (rect.width() * f64::from(i + 1) / f64::from(steps)).round()
        };
        marks.push(Mark::Rect(Rect::new(x0, rect.y0, x1, rect.y1), shade));
    }
}

pub fn drop_arrow(marks: &mut Vec<Mark>, rect: Rect, offset: f64, color: Rgb) {
    spin_arrow(marks, rect, offset, color, false);
}

pub fn gear(marks: &mut Vec<Mark>, rect: Rect, offset: f64, color: Rgb) {
    let center = rect.center();
    let point = |r: f64, turn: f64| {
        let (sin, cos) = (turn * std::f64::consts::TAU).sin_cos();
        (center.x + offset + r * cos, center.y + offset + r * sin)
    };
    let mut outline = BezPath::new();
    outline.move_to(point(5.0, 0.0));
    for tooth in 0..8 {
        for (radius, flank) in [(5.0, 0.0), (7.0, 0.18), (7.0, 0.52), (5.0, 0.7)] {
            outline.line_to(point(radius, (f64::from(tooth) + flank) / 8.0));
        }
    }
    outline.close_path();
    outline.move_to(point(2.4, 0.0));
    for side in 1..16 {
        outline.line_to(point(2.4, -f64::from(side) / 16.0));
    }
    outline.close_path();
    marks.push(Mark::Path(outline, color));
}

pub fn spin_arrow(marks: &mut Vec<Mark>, rect: Rect, offset: f64, color: Rgb, up: bool) {
    let x = rect.center().x + offset;
    let y = rect.center().y + offset;
    let direction = if up { -1.0 } else { 1.0 };
    let mut arrow = BezPath::new();
    arrow.move_to((x - 4.0, y - 2.0 * direction));
    arrow.line_to((x + 4.0, y - 2.0 * direction));
    arrow.line_to((x, y + 3.0 * direction));
    arrow.close_path();
    marks.push(Mark::Path(arrow, color));
}

pub fn submenu_arrow(marks: &mut Vec<Mark>, rect: Rect, color: Rgb) {
    let x = rect.x1 - 10.0;
    let y = rect.center().y;
    let mut arrow = BezPath::new();
    arrow.move_to((x - 2.0, y - 4.0));
    arrow.line_to((x + 3.0, y));
    arrow.line_to((x - 2.0, y + 4.0));
    arrow.close_path();
    marks.push(Mark::Path(arrow, color));
}

#[derive(Clone, Copy)]
pub struct ScrollBar {
    pub left: Rect,
    pub right: Rect,
    pub track: Rect,
    pub thumb: Rect,
    pub maximum: f64,
    vertical: bool,
}

impl ScrollBar {
    pub fn new(rect: Rect, position: f64, content: f64, visible: f64) -> Self {
        Self::along_axis(rect, position, content, visible, false)
    }

    pub fn vertical(rect: Rect, position: f64, content: f64, visible: f64) -> Self {
        Self::along_axis(rect, position, content, visible, true)
    }

    fn along_axis(rect: Rect, position: f64, content: f64, visible: f64, vertical: bool) -> Self {
        let orient = |rect: Rect| {
            if vertical {
                Rect::new(rect.y0, rect.x0, rect.y1, rect.x1)
            } else {
                rect
            }
        };
        let rect = orient(rect);
        let arrow = rect.height().min(rect.width() / 3.0);
        let left = Rect::new(rect.x0, rect.y0, rect.x0 + arrow, rect.y1);
        let right = Rect::new(rect.x1 - arrow, rect.y0, rect.x1, rect.y1);
        let track = Rect::new(left.x1, rect.y0, right.x0, rect.y1);
        let maximum = (content - visible).max(0.0);
        let ratio = if content > 0.0 {
            (visible / content).min(1.0)
        } else {
            1.0
        };
        let width = (track.width() * ratio).max(14.0).min(track.width());
        let x = track.x0
            + if maximum > 0.0 {
                (track.width() - width) * (position / maximum).clamp(0.0, 1.0)
            } else {
                0.0
            };
        let thumb = Rect::new(x, rect.y0, x + width, rect.y1);
        Self {
            left: orient(left),
            right: orient(right),
            track: orient(track),
            thumb: orient(thumb),
            maximum,
            vertical,
        }
    }

    pub fn paint(self, marks: &mut Vec<Mark>, pressed: Option<Rect>) {
        marks.push(Mark::Rect(self.track, [216, 216, 216]));
        for (rect, left) in [(self.left, true), (self.right, false)] {
            let (offset, color) = button(
                marks,
                rect,
                State {
                    enabled: self.maximum > 0.0,
                    pressed: pressed == Some(rect),
                    ..State::default()
                },
            );
            let center = rect.center();
            let direction = if left { -1.0 } else { 1.0 };
            for step in 0..4 {
                let step = f64::from(step);
                let point = (3.0 - step) * direction + offset;
                let stroke = if self.vertical {
                    let y = center.y + point;
                    Rect::new(
                        center.x + offset - step,
                        y,
                        center.x + offset + step + 1.0,
                        y + 1.0,
                    )
                } else {
                    let x = center.x + point;
                    Rect::new(
                        x,
                        center.y + offset - step,
                        x + 1.0,
                        center.y + offset + step + 1.0,
                    )
                };
                marks.push(Mark::Rect(stroke, color));
            }
        }
        if self.maximum > 0.0 {
            button(
                marks,
                self.thumb,
                State {
                    enabled: true,
                    pressed: pressed == Some(self.thumb),
                    ..State::default()
                },
            );
        }
    }
}
