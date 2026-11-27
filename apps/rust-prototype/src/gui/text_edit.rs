use super::*;
use crate::classic;
use crate::drawing::Mark;
use parley::editing::Selection;
use std::collections::VecDeque;
use std::ops::{Deref, DerefMut};

const HISTORY_LIMIT: usize = 64;
pub(super) const TEXT_MENU_ID: NodeId = NodeId(1 << 61);

struct DraftSnapshot {
    text: String,
    selection: Selection,
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum EditGroup {
    Typing,
    Backspace,
    Delete,
}

pub(super) struct TextDraft {
    editor: PlainEditor<()>,
    undo: VecDeque<DraftSnapshot>,
    redo: Vec<DraftSnapshot>,
    group: Option<(EditGroup, Instant, Range<usize>)>,
}

impl TextDraft {
    pub(super) fn new(size: f32) -> Self {
        Self {
            editor: PlainEditor::new(size),
            undo: VecDeque::new(),
            redo: Vec::new(),
            group: None,
        }
    }

    pub(super) fn set_text(&mut self, text: &str) {
        self.editor.set_text(text);
        self.undo.clear();
        self.redo.clear();
        self.break_group();
    }

    pub(super) fn break_group(&mut self) {
        self.group = None;
    }

    fn snapshot(&self) -> DraftSnapshot {
        DraftSnapshot {
            text: self.editor.text().to_string(),
            selection: *self.editor.raw_selection(),
        }
    }

    pub(super) fn edit(
        &mut self,
        group: Option<EditGroup>,
        change: impl FnOnce(&mut PlainEditor<()>),
    ) {
        let before = self.snapshot();
        let now = Instant::now();
        let continuation = self
            .group
            .as_ref()
            .filter(|(kind, until, selection)| {
                group == Some(*kind) && now < *until && before.selection.text_range() == *selection
            })
            .map(|(_, until, _)| *until);
        change(&mut self.editor);
        if self.editor.text() != before.text.as_str() {
            if continuation.is_none() {
                if self.undo.len() == HISTORY_LIMIT {
                    self.undo.pop_front();
                }
                self.undo.push_back(before);
            }
            self.redo.clear();
        }
        self.group = group.map(|kind| {
            let until = continuation.unwrap_or(now + Duration::from_millis(200));
            (kind, until, self.editor.raw_selection().text_range())
        });
    }

    fn step_history(
        &mut self,
        undo: bool,
        fonts: &mut FontContext,
        layouts: &mut LayoutContext<()>,
    ) {
        self.break_group();
        let current = self.snapshot();
        let next = if undo {
            self.undo.pop_back().inspect(|_| self.redo.push(current))
        } else {
            self.redo.pop().inspect(|_| self.undo.push_back(current))
        };
        if let Some(next) = next {
            self.editor.set_text(&next.text);
            self.editor
                .driver(fonts, layouts)
                .set_selection(next.selection);
        }
    }
}

impl Deref for TextDraft {
    type Target = PlainEditor<()>;

    fn deref(&self) -> &Self::Target {
        &self.editor
    }
}

impl DerefMut for TextDraft {
    fn deref_mut(&mut self) -> &mut Self::Target {
        &mut self.editor
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum TextCommand {
    Cut,
    Copy,
    Paste,
    Delete,
    SelectAll,
    Undo,
    Redo,
}

impl TextCommand {
    const ALL: [Self; 7] = [
        Self::Cut,
        Self::Copy,
        Self::Paste,
        Self::Delete,
        Self::SelectAll,
        Self::Undo,
        Self::Redo,
    ];

    fn label(self) -> &'static str {
        match self {
            Self::Cut => "Cut",
            Self::Copy => "Copy",
            Self::Paste => "Paste",
            Self::Delete => "Delete",
            Self::SelectAll => "Select All",
            Self::Undo => "Undo",
            Self::Redo => "Redo",
        }
    }

    fn enabled(self, draft: &TextDraft) -> bool {
        match self {
            Self::Copy => draft.selected_text().is_some(),
            Self::Undo => !draft.undo.is_empty(),
            Self::Redo => !draft.redo.is_empty(),
            _ => true,
        }
    }
}

pub(super) struct TextMenu {
    window: WindowId,
    anchor: Point,
    pub(super) focus: Option<TextCommand>,
}

#[derive(Clone, Copy)]
pub(super) struct TextFieldHit {
    pub(super) bounds: Rect,
    pub(super) activate: Option<Command>,
}

pub(super) struct TextSelectionDrag {
    window: WindowId,
    field: Rect,
    origin: Point,
    anchor: (f32, f32),
    move_anchor: bool,
    moved: bool,
}

pub(super) struct TextClick {
    window: WindowId,
    field: Rect,
    position: Point,
    time: Instant,
}

pub(super) fn text_field_at(
    controls: &[Control],
    drawn: Option<Rect>,
    point: Point,
) -> Option<TextFieldHit> {
    let control = controls
        .iter()
        .rev()
        .find(|item| item.bounds.contains(point));
    if let Some(bounds) = drawn.filter(|rect| rect.contains(point))
        && control.is_none_or(|item| item.bounds == bounds)
    {
        return Some(TextFieldHit {
            bounds,
            activate: None,
        });
    }
    control
        .filter(|item| item.enabled && item.widget == Widget::Field)
        .map(|item| TextFieldHit {
            bounds: item.bounds,
            activate: Some(item.command),
        })
}

pub(super) fn text_action_at(controls: &[Control], point: Point) -> Option<TextCommand> {
    controls.iter().find_map(|control| match control.command {
        Command::Text(action) if control.enabled && control.bounds.contains(point) => Some(action),
        _ => None,
    })
}

pub(super) const TEXT_FIELD_INSET_X: f64 = 5.0;
pub(super) const TEXT_FIELD_INSET_Y: f64 = 3.0;

impl Command {
    pub(super) fn is_text_field(self) -> bool {
        matches!(
            self,
            Self::CurveField(_)
                | Self::LoopField(_)
                | Self::StartField(_)
                | Self::LengthField(_)
                | Self::NoteBatchField(_)
                | Self::TempoField(_)
                | Self::MeterField(_)
                | Self::AudioRangeField(_)
                | Self::BandChannelInput
                | Self::DlsRangeField(_)
                | Self::Harmony(HarmonyCommand::Name)
                | Self::Timed(TimedCommand::Field(_))
                | Self::Player(PlayerCommand::Field(_))
                | Self::WaveProperty(WavePropertyCommand::Field(..))
                | Self::NoteColour(ColourCommand::Field(_))
                | Self::Parameter(ParamCommand::Field(_))
                | Self::WaveStreaming(WaveStreamingCommand::Edit)
        )
    }
}

impl Views {
    pub(super) fn focus_text_control(
        &mut self,
        command: Command,
        bounds: Rect,
        drawn: Option<Rect>,
    ) {
        if self.focus != NAME || drawn != Some(bounds) {
            self.activate_text_field(TextFieldHit {
                bounds,
                activate: Some(command),
            });
        }
    }

    pub(super) fn main_text_hit(&self) -> Option<TextFieldHit> {
        if self.field_window_floating() {
            return None;
        }
        text_field_at(&self.controls, self.drawn_text_field, self.pointer)
    }

    fn activate_text_field(&mut self, hit: TextFieldHit) -> bool {
        if let Some(command) = hit.activate {
            self.focus_chrome(command);
            self.command(command);
        } else if self.field_available() {
            self.focus(NAME);
        }
        self.focus == NAME && self.field_available()
    }

    pub(super) fn press_text_field(
        &mut self,
        window: WindowId,
        point: Point,
        hit: TextFieldHit,
    ) -> bool {
        if self.menu.is_some() {
            return false;
        }
        let was_editing = self.focus == NAME && hit.activate.is_none();
        if !self.activate_text_field(hit) {
            return true;
        }
        self.pressed = None;
        if self.composition.is_some() {
            return true;
        }
        let now = Instant::now();
        let double = was_editing
            && self.last_text_click.take().is_some_and(|last| {
                last.window == window
                    && last.field == hit.bounds
                    && last.position.distance(point) <= 4.0
                    && now.duration_since(last.time) <= Duration::from_millis(400)
            });
        let x = point.x - hit.bounds.x0 - TEXT_FIELD_INSET_X;
        let (x, y) = if let Some(Dialog::ScriptSource(draft)) = &self.dialog {
            (
                (x + draft.left) as f32,
                (point.y - hit.bounds.y0 - TEXT_FIELD_INSET_Y + draft.scroll) as f32,
            )
        } else {
            (x as f32, 0.0)
        };
        let extend = was_editing && self.modifiers.shift_key();
        self.editor.break_group();
        let wrapped_width = (hit.bounds.width() - 2.0 * TEXT_FIELD_INSET_X).max(1.0) as f32;
        self.editor.set_width(
            (!matches!(self.dialog, Some(Dialog::ScriptSource(_)))).then_some(wrapped_width),
        );
        let mut driver = self.editor.driver(&mut self.fonts, &mut self.layouts);
        if double {
            driver.select_word_at_point(x, y);
        } else if extend {
            driver.shift_click_extension(x, y);
        } else if was_editing {
            driver.move_to_point(x, y);
        }
        self.text_selection_drag = Some(TextSelectionDrag {
            window,
            field: hit.bounds,
            origin: point,
            anchor: (x, y),
            move_anchor: !was_editing,
            moved: false,
        });
        if !double {
            self.last_text_click = Some(TextClick {
                window,
                field: hit.bounds,
                position: point,
                time: now,
            });
        }
        true
    }

    pub(super) fn drag_text_field(&mut self, window: WindowId, point: Point) -> bool {
        let Some(drag) = self
            .text_selection_drag
            .as_mut()
            .filter(|drag| drag.window == window)
        else {
            return false;
        };
        if !drag.moved && point.distance(drag.origin) < 2.0 {
            return true;
        }
        let x = point.x - drag.field.x0 - TEXT_FIELD_INSET_X;
        let (x, y) = if let Some(Dialog::ScriptSource(draft)) = &mut self.dialog {
            let relative_y = point.y - drag.field.y0 - TEXT_FIELD_INSET_Y;
            let x = draft.selection_coordinate(
                script::SourceAxis::Horizontal,
                x,
                drag.field.width() - TEXT_FIELD_INSET_X - 1.0,
            );
            let y = draft.selection_coordinate(
                script::SourceAxis::Vertical,
                relative_y,
                drag.field.height() - 2.0 * TEXT_FIELD_INSET_Y,
            );
            (x, y)
        } else {
            (x as f32, 0.0)
        };
        let mut driver = self.editor.driver(&mut self.fonts, &mut self.layouts);
        if drag.move_anchor {
            driver.move_to_point(drag.anchor.0, drag.anchor.1);
            drag.move_anchor = false;
        }
        driver.extend_selection_to_point(x, y);
        drag.moved = true;
        self.last_text_click = None;
        true
    }

    pub(super) fn end_text_drag(&mut self, window: WindowId) -> bool {
        if self
            .text_selection_drag
            .as_ref()
            .is_some_and(|drag| drag.window == window)
        {
            self.text_selection_drag = None;
            true
        } else {
            false
        }
    }

    pub(super) fn text_menu_in(&self, window: WindowId) -> bool {
        self.text_menu
            .as_ref()
            .is_some_and(|menu| menu.window == window)
    }

    pub(super) fn open_text_menu(
        &mut self,
        window: WindowId,
        point: Point,
        hit: TextFieldHit,
    ) -> bool {
        if self.menu.is_some() || !self.activate_text_field(hit) {
            return false;
        }
        self.last_text_click = None;
        self.cancel_composition();
        self.editor.break_group();
        self.text_menu = Some(TextMenu {
            window,
            anchor: point,
            focus: None,
        });
        true
    }

    pub(super) fn close_text_menu(&mut self, window: WindowId) -> bool {
        if !self.text_menu_in(window) {
            return false;
        }
        self.text_menu = None;
        true
    }

    pub(super) fn main_text_context(&mut self) -> bool {
        self.main_text_hit()
            .is_some_and(|hit| self.open_text_menu(self.window.id(), self.pointer, hit))
    }

    pub(super) fn text_menu_press(&mut self, window: WindowId, hit: Option<TextCommand>) {
        if let Some(hit) = hit {
            self.focus_text_action(hit);
        } else {
            self.close_text_menu(window);
        }
    }

    pub(super) fn focus_text_action(&mut self, action: TextCommand) {
        if let Some(menu) = &mut self.text_menu
            && action.enabled(&self.editor)
        {
            menu.focus = Some(action);
        }
    }

    pub(super) fn hover_text_action(&mut self, window: WindowId, action: Option<TextCommand>) {
        if let Some(menu) = self.text_menu.as_mut().filter(|menu| menu.window == window) {
            menu.focus = action;
        }
    }

    pub(super) fn text_action_focused(&self, command: Command) -> bool {
        matches!(command, Command::Text(action)
            if self.text_menu.as_ref().is_some_and(|menu| menu.focus == Some(action)))
    }

    pub(super) fn text_menu_key(
        &mut self,
        window: WindowId,
        field: Option<Rect>,
        key: Key<&str>,
    ) -> bool {
        let invoke = key == Key::Named(NamedKey::ContextMenu)
            || (key == Key::Named(NamedKey::F10) && self.modifiers.shift_key());
        if !self.text_menu_in(window) {
            if invoke
                && self.focus == NAME
                && let Some(field) = field
            {
                return self.open_text_menu(
                    window,
                    field.center(),
                    TextFieldHit {
                        bounds: field,
                        activate: None,
                    },
                );
            }
            return false;
        }
        match key {
            Key::Named(NamedKey::Escape | NamedKey::Tab) => {
                self.close_text_menu(window);
            }
            Key::Named(NamedKey::Enter | NamedKey::Space) => {
                if let Some(action) = self.text_menu.as_ref().and_then(|menu| menu.focus) {
                    self.perform_text_action(action);
                }
            }
            Key::Named(
                NamedKey::ArrowUp | NamedKey::ArrowDown | NamedKey::Home | NamedKey::End,
            ) => {
                let menu = self.text_menu.as_mut().unwrap();
                let items: Vec<_> = TextCommand::ALL
                    .into_iter()
                    .filter(|item| item.enabled(&self.editor))
                    .collect();
                let current = menu
                    .focus
                    .and_then(|action| items.iter().position(|item| *item == action));
                let last = items.len() - 1;
                let next = match key {
                    Key::Named(NamedKey::Home) => 0,
                    Key::Named(NamedKey::End) => last,
                    Key::Named(NamedKey::ArrowUp) => {
                        current.filter(|i| *i > 0).map_or(last, |i| i - 1)
                    }
                    _ => current.map_or(0, |i| (i + 1) % items.len()),
                };
                menu.focus = Some(items[next]);
            }
            _ => {}
        }
        true
    }

    pub(super) fn perform_text_action(&mut self, action: TextCommand) {
        self.text_menu = None;
        if self.focus != NAME || !action.enabled(&self.editor) {
            return;
        }
        self.editor.break_group();
        match action {
            TextCommand::Cut | TextCommand::Copy => {
                if let Some(selection) = self.editor.selected_text() {
                    match self.session.copy_text(selection) {
                        Ok(()) if action == TextCommand::Cut => self.delete_text_selection(),
                        Ok(()) => {}
                        Err(error) => self.status = error,
                    }
                }
            }
            TextCommand::Paste => match self.session.text_clipboard() {
                Ok(text) if !text.is_empty() => {
                    let text = if matches!(self.dialog, Some(Dialog::ScriptSource(_))) {
                        text.replace("\r\n", "\n")
                    } else {
                        text.replace(['\r', '\n'], " ")
                    };
                    self.insert_draft_text(&text, None);
                }
                Ok(_) => {}
                Err(error) => self.status = error,
            },
            TextCommand::Delete => self.delete_text_selection(),
            TextCommand::SelectAll => self
                .editor
                .driver(&mut self.fonts, &mut self.layouts)
                .select_all(),
            TextCommand::Undo | TextCommand::Redo => {
                self.editor.step_history(
                    action == TextCommand::Undo,
                    &mut self.fonts,
                    &mut self.layouts,
                );
                self.follow_script_caret();
            }
        }
    }

    fn delete_text_selection(&mut self) {
        self.follow_script_caret();
        let (fonts, layouts) = (&mut self.fonts, &mut self.layouts);
        self.editor.edit(None, |editor| {
            editor.driver(fonts, layouts).delete_selection()
        });
    }

    pub(super) fn insert_draft_text(&mut self, text: &str, group: Option<EditGroup>) {
        self.follow_script_caret();
        let (fonts, layouts) = (&mut self.fonts, &mut self.layouts);
        self.editor.edit(group, |editor| {
            editor
                .driver(fonts, layouts)
                .insert_or_replace_selection(text)
        });
    }

    pub(super) fn paint_text_menu(
        &mut self,
        marks: &mut Vec<Mark>,
        window: WindowId,
        size: LogicalSize<f64>,
    ) {
        let Some(menu) = self.text_menu.as_ref().filter(|menu| menu.window == window) else {
            return;
        };
        let anchor = menu.anchor;
        self.controls.clear();
        let width = 168.0_f64.min(size.width);
        let height = 149.0;
        let x = anchor.x.min((size.width - width).max(0.0));
        let y = anchor.y.min((size.height - height).max(0.0));
        classic::raised(
            marks,
            Rect::new(x, y, x + width, y + height),
            classic::PANEL,
        );
        let mut top = y + 3.0;
        for action in TextCommand::ALL {
            if matches!(action, TextCommand::SelectAll | TextCommand::Undo) {
                let line = Rect::new(x + 5.0, top + 2.0, x + width - 5.0, top + 3.0);
                marks.push(Mark::Rect(line, classic::SHADOW));
                marks.push(Mark::Rect(
                    line + vello_gpu::kurbo::Vec2::new(0.0, 1.0),
                    classic::WHITE,
                ));
                top += 5.0;
            }
            let row = Rect::new(x + 3.0, top, x + width - 3.0, top + 19.0);
            let command = Command::Text(action);
            self.control(
                marks,
                Control::new(command, row, self.application_text(action.label()))
                    .row(self.text_action_focused(command))
                    .enabled(action.enabled(&self.editor)),
            );
            top += 19.0;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn history_restores_multibyte_selection_and_resets_with_the_field() {
        let (mut fonts, mut layouts) = (FontContext::new(), LayoutContext::new());
        let mut draft = TextDraft::new(13.0);
        draft.set_text("前🙂後");
        let range = "前".len().."前🙂".len();
        draft
            .driver(&mut fonts, &mut layouts)
            .select_byte_range(range.start, range.end);
        draft.edit(None, |editor| {
            editor
                .driver(&mut fonts, &mut layouts)
                .insert_or_replace_selection("日本")
        });
        assert_eq!(draft.text(), "前日本後");
        draft.step_history(true, &mut fonts, &mut layouts);
        assert_eq!(draft.text(), "前🙂後");
        assert_eq!(draft.raw_selection().text_range(), range);
        assert!(TextCommand::Redo.enabled(&draft));
        draft.step_history(false, &mut fonts, &mut layouts);
        assert_eq!(draft.text(), "前日本後");
        draft.step_history(true, &mut fonts, &mut layouts);
        draft.edit(None, |editor| {
            editor.driver(&mut fonts, &mut layouts).delete_selection()
        });
        assert_eq!(draft.text(), "前後");
        assert!(!TextCommand::Redo.enabled(&draft));
        draft.set_text("next field");
        assert!(!TextCommand::Undo.enabled(&draft));
    }
}
