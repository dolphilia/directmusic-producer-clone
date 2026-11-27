use super::*;
use crate::bridge::ScriptRoutine;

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
}

pub(super) struct ScriptEditor {
    pub(super) id: DocumentId,
    pub(super) source: String,
    pub(super) routines: Vec<ScriptRoutine>,
    pub(super) selected: Option<usize>,
    pub(super) source_line: usize,
}

impl Views {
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
            ScriptCommand::Messages => self.script_messages_visible = !self.script_messages_visible,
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
                    self.editor.set_text(&editor.source);
                    self.dialog = Some(Dialog::ScriptSource(editor.id));
                    self.focus(NAME);
                }
            }
            ScriptCommand::ApplySource => {
                if let Some(Dialog::ScriptSource(id)) = self.dialog {
                    let source = self.editor.text().to_string();
                    self.session.set_script_source(id, &source)?;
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
