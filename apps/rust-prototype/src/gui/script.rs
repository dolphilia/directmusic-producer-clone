use super::*;
use crate::bridge::{ScriptMessage, ScriptRoutine};

pub(super) const MESSAGE_LIST_ID: NodeId = NodeId(1 << 62);
pub(super) const SCRIPT_SOURCE_SCROLL_ID: NodeId = NodeId((1 << 61) + 1);
pub(super) const SCRIPT_SOURCE_HORIZONTAL_ID: NodeId = NodeId((1 << 61) + 2);
pub(super) const MESSAGE_ROWS: usize = 5;

pub(super) fn message_row_id(sequence: u64) -> NodeId {
    NodeId((1 << 63) | sequence)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ScriptCommand {
    Open(DocumentId),
    Close,
    Routine(usize),
    Run,
    EditSource,
    ApplySource,
    CancelSource,
    Messages,
    MessageClose,
    MessageClear,
    MessageRow(u64),
    MessageScroll(isize),
}

pub(super) struct ScriptEditor {
    pub(super) id: DocumentId,
    pub(super) source: String,
    pub(super) routines: Vec<ScriptRoutine>,
    pub(super) selected: Option<usize>,
    pub(super) source_line: usize,
}

pub(super) struct ScriptSourceDraft {
    id: DocumentId,
    pub(super) scroll: f64,
    pub(super) left: f64,
    content: f64,
    pub(super) width: f64,
    line_height: f64,
    follow_caret: bool,
    pressed: Option<(SourceAxis, SourceScrollPress)>,
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum SourceAxis {
    Vertical,
    Horizontal,
}

impl SourceAxis {
    fn coordinate(self, point: Point) -> f64 {
        match self {
            Self::Vertical => point.y,
            Self::Horizontal => point.x,
        }
    }

    fn length(self, rect: Rect) -> f64 {
        match self {
            Self::Vertical => rect.height(),
            Self::Horizontal => rect.width(),
        }
    }
}

#[derive(Clone, Copy)]
enum SourceScrollPress {
    Up,
    Down,
    Track,
    Thumb { pointer: f64, scroll: f64 },
}

impl ScriptSourceDraft {
    fn new(id: DocumentId) -> Self {
        Self {
            id,
            scroll: 0.0,
            left: 0.0,
            content: 0.0,
            width: 0.0,
            line_height: 16.0,
            follow_caret: false,
            pressed: None,
        }
    }

    pub(super) fn update_layout(
        &mut self,
        height: f64,
        line_height: f64,
        visible: Rect,
        caret: parley::BoundingBox,
    ) {
        self.content = height;
        self.line_height = line_height;
        let width = visible.width() - (text_edit::TEXT_FIELD_INSET_X - 2.0);
        if std::mem::take(&mut self.follow_caret) {
            self.scroll = self.scroll.max(caret.y1 - visible.height()).min(caret.y0);
            self.left = self.left.max(caret.x1 - width).min(caret.x0);
        }
        self.scroll = self.scroll.clamp(0.0, (height - visible.height()).max(0.0));
        self.left = self.left.clamp(0.0, (self.width - width).max(0.0));
    }

    pub(super) fn position(&self, axis: SourceAxis) -> f64 {
        match axis {
            SourceAxis::Vertical => self.scroll,
            SourceAxis::Horizontal => self.left,
        }
    }

    fn scroll_to(&mut self, axis: SourceAxis, position: f64, maximum: f64) {
        self.follow_caret = false;
        let position = position.clamp(0.0, maximum);
        match axis {
            SourceAxis::Vertical => self.scroll = position,
            SourceAxis::Horizontal => self.left = position,
        }
    }

    pub(super) fn selection_coordinate(
        &mut self,
        axis: SourceAxis,
        coordinate: f64,
        visible: f64,
    ) -> f32 {
        let within = coordinate.clamp(0.0, visible);
        let outside = coordinate - within;
        if outside != 0.0 {
            let step = outside.clamp(-self.line_height, self.line_height);
            let content = match axis {
                SourceAxis::Vertical => self.content,
                SourceAxis::Horizontal => self.width,
            };
            self.scroll_to(
                axis,
                self.position(axis) + step,
                (content - visible).max(0.0),
            );
        }
        (self.position(axis) + within) as f32
    }

    pub(super) fn scrollbar(&self, axis: SourceAxis, gutter: Rect, viewport: Rect) -> ScrollBar {
        match axis {
            SourceAxis::Vertical => {
                ScrollBar::vertical(gutter, self.scroll, self.content, viewport.height())
            }
            SourceAxis::Horizontal => ScrollBar::new(
                gutter,
                self.left,
                self.width,
                viewport.width() - (text_edit::TEXT_FIELD_INSET_X - 2.0),
            ),
        }
    }

    pub(super) fn pressed_bounds(&self, axis: SourceAxis, bar: ScrollBar) -> Option<Rect> {
        match self.pressed {
            Some((pressed, SourceScrollPress::Up)) if pressed == axis => Some(bar.left),
            Some((pressed, SourceScrollPress::Down)) if pressed == axis => Some(bar.right),
            Some((pressed, SourceScrollPress::Thumb { .. })) if pressed == axis => Some(bar.thumb),
            _ => None,
        }
    }
}

#[derive(Default)]
pub(super) struct MessageHistory {
    pub(super) rows: Vec<ScriptMessage>,
    pub(super) selected: Option<u64>,
    top: Option<u64>,
    pub(super) drag: Option<(f64, usize)>,
}

impl MessageHistory {
    fn maximum(&self) -> usize {
        self.rows.len().saturating_sub(MESSAGE_ROWS)
    }

    pub(super) fn position(&self) -> usize {
        self.top.map_or(self.maximum(), |sequence| {
            self.rows
                .partition_point(|row| row.sequence < sequence)
                .min(self.maximum())
        })
    }

    fn set_position(&mut self, position: usize) {
        self.top = (position < self.maximum()).then(|| self.rows[position].sequence);
    }

    pub(super) fn visible(&self) -> &[ScriptMessage] {
        let start = self.position();
        &self.rows[start..(start + MESSAGE_ROWS).min(self.rows.len())]
    }

    fn select(&mut self, index: usize) {
        self.selected = Some(self.rows[index].sequence);
        let start = self.position();
        self.set_position(start.clamp(index.saturating_sub(MESSAGE_ROWS - 1), index));
    }

    pub(super) fn update(&mut self, rows: Vec<ScriptMessage>) {
        let previous = self.rows.last().map(|row| row.sequence);
        self.rows = rows;
        if let Some(index) = self
            .rows
            .iter()
            .rposition(|row| row.error && previous.is_none_or(|sequence| row.sequence > sequence))
        {
            self.select(index);
        } else if self
            .selected
            .is_some_and(|selected| !self.rows.iter().any(|row| row.sequence == selected))
        {
            self.selected = None;
        }
        if self.rows.is_empty() {
            self.top = None;
        }
    }
}

impl Views {
    pub(super) fn message_bounds(&self) -> Rect {
        let area = self.sections.workspace;
        Rect::new(area.x0 + 8.0, area.y1 - 144.0, area.x1 - 8.0, area.y1 - 8.0)
    }

    pub(super) fn message_list_bounds(&self) -> Rect {
        let frame = self.message_bounds();
        Rect::new(
            frame.x0 + 4.0,
            frame.y0 + 28.0,
            frame.x1 - 4.0,
            frame.y1 - 4.0,
        )
    }

    pub(super) fn message_scrollbar(&self) -> ScrollBar {
        let list = self.message_list_bounds().inset(-2.0);
        ScrollBar::vertical(
            Rect::new(list.x1 - 16.0, list.y0, list.x1, list.y1),
            self.messages.position() as f64,
            self.messages.rows.len() as f64,
            MESSAGE_ROWS as f64,
        )
    }

    pub(super) fn scroll_messages(&mut self, rows: isize) {
        let position = self.messages.position().saturating_add_signed(rows);
        self.messages.set_position(position);
        if matches!(self.chrome_focus, Some(Command::Script(ScriptCommand::MessageScroll(-1)))
                if self.messages.position() == 0)
            || matches!(self.chrome_focus, Some(Command::Script(ScriptCommand::MessageScroll(1)))
                if self.messages.position() == self.messages.maximum())
        {
            self.chrome_focus = Some(Command::Script(ScriptCommand::MessageClose));
        }
    }

    pub(super) fn message_wheel(&mut self, delta: MouseScrollDelta) -> bool {
        if !self.script_messages_visible
            || self.dialog.is_some()
            || self.menu.is_some()
            || !self.message_bounds().contains(self.pointer)
        {
            return false;
        }
        let rows = match delta {
            MouseScrollDelta::LineDelta(_, y) => f64::from(y),
            MouseScrollDelta::PixelDelta(p) => p.y / 19.0,
        };
        if rows != 0.0 {
            self.scroll_messages(-rows.signum() as isize * rows.abs().round().max(1.0) as isize);
        }
        true
    }

    pub(super) fn press_message_scrollbar(&mut self) -> bool {
        if !self.script_messages_visible || self.dialog.is_some() || self.menu.is_some() {
            return false;
        }
        let bar = self.message_scrollbar();
        if bar.maximum == 0.0 || !bar.track.contains(self.pointer) {
            return false;
        }
        if bar.thumb.contains(self.pointer) {
            self.messages.drag = Some((self.pointer.y, self.messages.position()));
        } else {
            self.scroll_messages(if self.pointer.y < bar.thumb.y0 {
                -(MESSAGE_ROWS as isize)
            } else {
                MESSAGE_ROWS as isize
            });
        }
        true
    }

    pub(super) fn drag_message_scrollbar(&mut self) -> bool {
        let Some((origin, position)) = self.messages.drag else {
            return false;
        };
        let bar = self.message_scrollbar();
        let travel = bar.track.height() - bar.thumb.height();
        if travel > 0.0 {
            let shift = ((self.pointer.y - origin) * bar.maximum / travel).round() as isize;
            self.messages
                .set_position(position.saturating_add_signed(shift));
        }
        true
    }

    pub(super) fn message_key(&mut self, key: Key<&str>) -> bool {
        if self.dialog.is_some() || self.menu.is_some() {
            return false;
        }
        let Some(Command::Script(ScriptCommand::MessageRow(sequence))) = self.chrome_focus else {
            return false;
        };
        let rows = &self.messages.rows;
        if rows.is_empty() {
            return false;
        }
        let index = rows.partition_point(|row| row.sequence < sequence);
        let next = match key {
            Key::Named(NamedKey::ArrowUp) => index.saturating_sub(1),
            Key::Named(NamedKey::ArrowDown) => index + 1,
            Key::Named(NamedKey::PageUp) => index.saturating_sub(MESSAGE_ROWS),
            Key::Named(NamedKey::PageDown) => index + MESSAGE_ROWS,
            Key::Named(NamedKey::Home) => 0,
            Key::Named(NamedKey::End) => rows.len() - 1,
            _ => return false,
        }
        .min(rows.len() - 1);
        self.chrome_focus = Some(Command::Script(ScriptCommand::MessageRow(
            rows[next].sequence,
        )));
        self.messages.select(next);
        true
    }

    pub(super) fn script_source_bounds(&self) -> Rect {
        let center = self.sections.dialog.center();
        Rect::from_center_size(center, (650.0, 354.0))
    }

    pub(super) fn script_source_field(&self) -> Rect {
        let bounds = self.script_source_bounds();
        Rect::new(
            bounds.x0 + 13.0,
            bounds.y0 + 37.0,
            bounds.x1 - 13.0,
            bounds.y1 - 46.0,
        )
    }

    pub(super) fn script_source_text(&self) -> Rect {
        let field = self.script_source_field();
        let horizontal = matches!(&self.dialog, Some(Dialog::ScriptSource(draft))
            if draft.width > field.width() - 18.0 - text_edit::TEXT_FIELD_INSET_X);
        let bottom = if horizontal {
            field.y1 - 17.0
        } else {
            field.y1
        };
        Rect::new(field.x0, field.y0, field.x1 - 17.0, bottom)
    }

    pub(super) fn script_source_viewport(&self) -> Rect {
        let text = self.script_source_text();
        Rect::new(
            text.x0 + 2.0,
            text.y0 + text_edit::TEXT_FIELD_INSET_Y,
            text.x1 - 1.0,
            text.y1 - text_edit::TEXT_FIELD_INSET_Y,
        )
    }

    pub(super) fn script_source_gutter(&self, axis: SourceAxis) -> Option<Rect> {
        let field = self.script_source_field();
        let text = self.script_source_text();
        match axis {
            SourceAxis::Vertical => Some(Rect::new(
                text.x1,
                field.y0 + 2.0,
                field.x1 - 2.0,
                text.y1 - 2.0,
            )),
            SourceAxis::Horizontal if text.y1 < field.y1 => Some(Rect::new(
                field.x0 + 2.0,
                text.y1,
                text.x1 - 2.0,
                field.y1 - 2.0,
            )),
            SourceAxis::Horizontal => None,
        }
    }

    pub(super) fn follow_script_caret(&mut self) {
        if let Some(Dialog::ScriptSource(draft)) = &mut self.dialog {
            draft.follow_caret = true;
        }
    }

    pub(super) fn scroll_script_draft(&mut self, delta: MouseScrollDelta) -> bool {
        if self.text_menu.is_some() || !self.script_source_field().contains(self.pointer) {
            return false;
        }
        let shift = self.modifiers.shift_key();
        let scale = self.window.scale_factor();
        let axis = match delta {
            MouseScrollDelta::LineDelta(x, y) if f32::abs(x) > f32::abs(y) || shift => {
                SourceAxis::Horizontal
            }
            MouseScrollDelta::PixelDelta(p) if f64::abs(p.x) > f64::abs(p.y) || shift => {
                SourceAxis::Horizontal
            }
            _ => SourceAxis::Vertical,
        };
        let viewport = self.script_source_viewport();
        let gutter = self.script_source_gutter(axis);
        let Some(Dialog::ScriptSource(draft)) = &mut self.dialog else {
            return false;
        };
        if let Some(gutter) = gutter {
            let distance = match delta {
                MouseScrollDelta::LineDelta(x, y) => {
                    let value = if axis == SourceAxis::Horizontal && x != 0.0 {
                        x
                    } else {
                        y
                    };
                    f64::from(value) * draft.line_height * 3.0
                }
                MouseScrollDelta::PixelDelta(p) => {
                    let value = if axis == SourceAxis::Horizontal && p.x != 0.0 {
                        p.x
                    } else {
                        p.y
                    };
                    value / scale
                }
            };
            let bar = draft.scrollbar(axis, gutter, viewport);
            draft.scroll_to(axis, draft.position(axis) - distance, bar.maximum);
        }
        true
    }

    pub(super) fn press_script_scrollbar(&mut self) -> bool {
        let viewport = self.script_source_viewport();
        let hit = [SourceAxis::Vertical, SourceAxis::Horizontal]
            .into_iter()
            .find_map(|axis| {
                self.script_source_gutter(axis)
                    .filter(|gutter| gutter.contains(self.pointer))
                    .map(|gutter| (axis, gutter))
            });
        let (Some((axis, gutter)), Some(Dialog::ScriptSource(draft))) = (hit, &mut self.dialog)
        else {
            return false;
        };
        self.pressed = None;
        let bar = draft.scrollbar(axis, gutter, viewport);
        if bar.maximum == 0.0 {
            return true;
        }
        let position = draft.position(axis);
        let pressed = if bar.left.contains(self.pointer) {
            draft.scroll_to(axis, position - draft.line_height, bar.maximum);
            SourceScrollPress::Up
        } else if bar.right.contains(self.pointer) {
            draft.scroll_to(axis, position + draft.line_height, bar.maximum);
            SourceScrollPress::Down
        } else if bar.thumb.contains(self.pointer) {
            SourceScrollPress::Thumb {
                pointer: axis.coordinate(self.pointer),
                scroll: position,
            }
        } else {
            let page = (axis.length(viewport) - draft.line_height).max(draft.line_height);
            let shift = if axis.coordinate(self.pointer) < axis.coordinate(bar.thumb.origin()) {
                -page
            } else {
                page
            };
            draft.scroll_to(axis, position + shift, bar.maximum);
            SourceScrollPress::Track
        };
        draft.pressed = Some((axis, pressed));
        true
    }

    pub(super) fn drag_script_scrollbar(&mut self) -> bool {
        let viewport = self.script_source_viewport();
        let Some(Dialog::ScriptSource(draft)) = &self.dialog else {
            return false;
        };
        let Some((axis, pressed)) = draft.pressed else {
            return false;
        };
        if let SourceScrollPress::Thumb { pointer, scroll } = pressed
            && let Some(gutter) = self.script_source_gutter(axis)
            && let Some(Dialog::ScriptSource(draft)) = &mut self.dialog
        {
            let bar = draft.scrollbar(axis, gutter, viewport);
            let travel = axis.length(bar.track) - axis.length(bar.thumb);
            if travel > 0.0 {
                draft.scroll_to(
                    axis,
                    scroll + (axis.coordinate(self.pointer) - pointer) * bar.maximum / travel,
                    bar.maximum,
                );
            }
        }
        true
    }

    pub(super) fn release_script_scrollbar(&mut self) -> bool {
        if let Some(Dialog::ScriptSource(draft)) = &mut self.dialog {
            draft.pressed.take().is_some()
        } else {
            false
        }
    }

    pub(super) fn use_script_font(&mut self, script: bool) {
        let monospace: StyleProperty<()> = parley::GenericFamily::Monospace.into();
        let styles = self.editor.edit_styles();
        if script {
            styles.insert(monospace);
        } else {
            styles.remove(std::mem::discriminant(&monospace));
        }
    }

    pub(super) fn script_scroll_action(
        &mut self,
        axis: SourceAxis,
        request: &accesskit::ActionRequest,
    ) {
        let viewport = self.script_source_viewport();
        let Some(gutter) = self.script_source_gutter(axis) else {
            return;
        };
        let Some(Dialog::ScriptSource(draft)) = &mut self.dialog else {
            return;
        };
        let bar = draft.scrollbar(axis, gutter, viewport);
        let current = draft.position(axis);
        let position = match request.action {
            Action::Increment => current + draft.line_height,
            Action::Decrement => current - draft.line_height,
            Action::ScrollUp | Action::ScrollLeft => current - axis.length(viewport),
            Action::ScrollDown | Action::ScrollRight => current + axis.length(viewport),
            Action::SetValue => match request.data {
                Some(accesskit::ActionData::NumericValue(value)) if value.is_finite() => value,
                _ => return,
            },
            _ => return,
        };
        draft.scroll_to(axis, position, bar.maximum);
    }

    pub(super) fn script_navigation(
        &mut self,
        key: &Key<&str>,
        whole_document: bool,
        extend: bool,
    ) -> bool {
        let Some(Dialog::ScriptSource(draft)) = &self.dialog else {
            return false;
        };
        let Key::Named(
            key @ (NamedKey::ArrowUp
            | NamedKey::ArrowDown
            | NamedKey::Home
            | NamedKey::End
            | NamedKey::PageUp
            | NamedKey::PageDown),
        ) = key
        else {
            return false;
        };
        let page_lines = (self.script_source_viewport().height() / draft.line_height)
            .floor()
            .max(1.0) as usize;
        self.editor.break_group();
        let mut editor = self.editor.driver(&mut self.fonts, &mut self.layouts);
        match (*key, whole_document, extend) {
            (NamedKey::Home, true, false) | (NamedKey::ArrowUp, true, false) => {
                editor.move_to_text_start()
            }
            (NamedKey::End, true, false) | (NamedKey::ArrowDown, true, false) => {
                editor.move_to_text_end()
            }
            (NamedKey::Home, true, true) | (NamedKey::ArrowUp, true, true) => {
                editor.select_to_text_start()
            }
            (NamedKey::End, true, true) | (NamedKey::ArrowDown, true, true) => {
                editor.select_to_text_end()
            }
            (NamedKey::Home, false, false) => editor.move_to_line_start(),
            (NamedKey::Home, false, true) => editor.select_to_line_start(),
            (NamedKey::End, false, false) => editor.move_to_line_end(),
            (NamedKey::End, false, true) => editor.select_to_line_end(),
            _ => {
                let up = matches!(key, NamedKey::ArrowUp | NamedKey::PageUp);
                let lines = if matches!(key, NamedKey::PageUp | NamedKey::PageDown) {
                    page_lines
                } else {
                    1
                };
                for _ in 0..lines {
                    match (up, extend) {
                        (true, false) => editor.move_up(),
                        (false, false) => editor.move_down(),
                        (true, true) => editor.select_up(),
                        (false, true) => editor.select_down(),
                    }
                }
            }
        }
        self.follow_script_caret();
        true
    }

    pub(super) fn close_script(&mut self) -> Result<(), String> {
        if self.script_editor.take().is_some() {
            self.focus(TIMELINE);
            self.load_property_field()?;
        }
        Ok(())
    }

    pub(super) fn refresh_script(&mut self) -> Result<(), String> {
        if let Some(editor) = &mut self.script_editor {
            let selected = editor
                .selected
                .and_then(|index| editor.routines.get(index))
                .map(|row| row.name.clone());
            editor.source = self.session.script_source(editor.id)?;
            editor.routines = self.session.script_routines(editor.id)?;
            editor.selected = selected
                .and_then(|name| editor.routines.iter().position(|row| row.name == name))
                .or_else(|| (!editor.routines.is_empty()).then_some(0));
        }
        Ok(())
    }

    pub(super) fn scroll_script_source(&mut self, delta: MouseScrollDelta) -> bool {
        if self.dialog.is_some()
            || self.menu.is_some()
            || !self.style_editor_bounds().contains(self.pointer)
        {
            return false;
        }
        let Some(editor) = &mut self.script_editor else {
            return false;
        };
        let delta = match delta {
            MouseScrollDelta::LineDelta(_, y) => f64::from(y),
            MouseScrollDelta::PixelDelta(p) => p.y,
        };
        editor.source_line = if delta > 0.0 {
            editor.source_line.saturating_sub(3)
        } else {
            editor
                .source_line
                .saturating_add(3)
                .min(editor.source.lines().count().saturating_sub(1))
        };
        true
    }

    pub(super) fn script_command(&mut self, command: ScriptCommand) -> Result<(), String> {
        match command {
            ScriptCommand::Open(id) => {
                self.property_focus_lost();
                if self.dialog.is_some() {
                    return Ok(());
                }
                self.close_style()?;
                self.close_wave()?;
                self.close_dls_editor()?;
                self.close_chord_map()?;
                self.close_extension()?;
                self.close_band_child();
                self.script_editor = Some(ScriptEditor {
                    id,
                    source: String::new(),
                    routines: Vec::new(),
                    selected: None,
                    source_line: 0,
                });
                self.workspace.tree = Some(id);
                self.focus(TIMELINE);
                self.refresh_script()?;
            }
            ScriptCommand::Close => {
                if let Some(editor) = &self.script_editor {
                    self.request(Pending::CloseEditor(editor.id));
                }
            }
            ScriptCommand::Messages if !self.script_messages_visible => {
                self.script_messages_visible = true;
            }
            ScriptCommand::Messages | ScriptCommand::MessageClose => {
                self.script_messages_visible = false;
                self.session.clear_script_messages();
                self.messages = MessageHistory::default();
                self.chrome_focus = self
                    .script_editor
                    .is_some()
                    .then_some(Command::Script(ScriptCommand::Messages));
            }
            ScriptCommand::MessageClear => {
                self.session.clear_script_messages();
                self.messages = MessageHistory::default();
                self.chrome_focus = Some(Command::Script(ScriptCommand::MessageClose));
            }
            ScriptCommand::MessageRow(sequence) => {
                if let Some(index) = self
                    .messages
                    .rows
                    .iter()
                    .position(|row| row.sequence == sequence)
                {
                    self.messages.select(index);
                }
            }
            ScriptCommand::MessageScroll(rows) => self.scroll_messages(rows),
            ScriptCommand::Routine(index) => {
                if let Some(editor) = &mut self.script_editor {
                    editor.selected = Some(index);
                    if let Some(row) = editor.routines.get(index) {
                        editor.source_line = (row.line as usize).saturating_sub(2);
                    }
                }
            }
            ScriptCommand::EditSource => {
                if let Some(editor) = &self.script_editor {
                    self.editor.set_text(&editor.source.replace("\r\n", "\n"));
                    self.dialog = Some(Dialog::ScriptSource(ScriptSourceDraft::new(editor.id)));
                    self.use_script_font(true);
                    self.focus(NAME);
                }
            }
            ScriptCommand::ApplySource => {
                if let Some(Dialog::ScriptSource(draft)) = &self.dialog
                    && let Some(editor) = &self.script_editor
                {
                    let source = self.editor.text().to_string();
                    let source = script_source_for_save(&editor.source, &source);
                    self.session.set_script_source(draft.id, &source)?;
                    self.use_script_font(false);
                    self.dialog = None;
                    self.focus(TIMELINE);
                    self.refresh_script()?;
                    self.refresh_documents()?;
                }
            }
            ScriptCommand::CancelSource => self.dismiss_dialog()?,
            ScriptCommand::Run => {
                let Some(editor) = &self.script_editor else {
                    return Ok(());
                };
                let id = editor.id;
                let Some(routine) = editor
                    .selected
                    .and_then(|index| editor.routines.get(index))
                    .map(|row| row.name.clone())
                else {
                    return Ok(());
                };
                self.prepare_audio_output()?;
                let queued_primary = self.session.call_script(id, &routine)?;
                self.script_messages_visible = true;
                if queued_primary && !self.playing {
                    self.playing = true;
                    self.pending_start = Some(Instant::now() + Duration::from_secs(1));
                }
            }
        }
        Ok(())
    }
}

fn script_source_for_save(original: &str, edited: &str) -> String {
    let original_lf = original.replace("\r\n", "\n");
    if original_lf == edited {
        original.to_owned()
    } else if original.contains("\r\n") {
        edited.replace('\n', "\r\n")
    } else {
        edited.to_owned()
    }
}

#[cfg(test)]
mod tests {
    use super::{
        MessageHistory, Rect, ScriptMessage, ScriptSourceDraft, SourceAxis, script_source_for_save,
    };

    #[test]
    fn source_viewport_keeps_manual_scroll_and_reveals_the_caret_on_edit() {
        let mut draft = ScriptSourceDraft::new(1);
        draft.width = 1000.0;
        let viewport = Rect::new(0.0, 0.0, 300.0, 260.0);
        let top = parley::BoundingBox::new(0.0, 12.0, 1.0, 28.0);
        draft.update_layout(800.0, 16.0, viewport, top);
        draft.scroll_to(SourceAxis::Vertical, 400.0, 540.0);
        draft.update_layout(800.0, 16.0, viewport, top);
        assert_eq!(draft.scroll, 400.0);
        assert_eq!(
            draft.selection_coordinate(SourceAxis::Vertical, 282.0, 260.0),
            676.0
        );
        draft.follow_caret = true;
        draft.update_layout(800.0, 16.0, viewport, top);
        assert_eq!(draft.scroll, 12.0);
        draft.follow_caret = true;
        let bottom = parley::BoundingBox::new(999.0, 779.0, 1000.0, 795.0);
        draft.update_layout(800.0, 16.0, viewport, bottom);
        assert_eq!(draft.scroll, 535.0);
        assert_eq!(draft.left, 703.0);
        draft.width = 120.0;
        draft.update_layout(120.0, 16.0, viewport, top);
        assert_eq!(draft.scroll, 0.0);
        assert_eq!(draft.left, 0.0);
    }

    #[test]
    fn script_edits_keep_existing_line_endings() {
        assert_eq!(script_source_for_save("a\r\nb\n", "a\nb\n"), "a\r\nb\n");
        assert_eq!(
            script_source_for_save("a\r\nb\r\n", "a\n日本\n"),
            "a\r\n日本\r\n"
        );
        assert_eq!(script_source_for_save("a\nb\n", "a\n日本\n"), "a\n日本\n");
    }

    #[test]
    fn message_history_anchors_scrolled_rows_across_appends_and_eviction() {
        let rows = |first, last, error| {
            (first..=last)
                .map(|sequence| ScriptMessage {
                    sequence,
                    time: 0,
                    frame: 0,
                    text: sequence.to_string(),
                    error: error == Some(sequence),
                })
                .collect()
        };
        let mut history = MessageHistory::default();
        history.update(rows(1, 7, None));
        assert_eq!(history.visible()[0].sequence, 3);
        history.select(0);
        history.update(rows(1, 8, None));
        assert_eq!(history.visible()[0].sequence, 1);
        assert_eq!(history.selected, Some(1));
        history.update(rows(2, 9, None));
        assert_eq!(history.visible()[0].sequence, 2);
        assert_eq!(history.selected, None);
        history.update(rows(3, 10, Some(10)));
        assert_eq!(history.visible().last().unwrap().sequence, 10);
        assert_eq!(history.selected, Some(10));
    }
}
