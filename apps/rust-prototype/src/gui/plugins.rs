use super::*;
use crate::bridge::PluginInstrument;
use crate::classic;
use crate::drawing::Mark;

const VISIBLE_ROWS: usize = 8;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum PluginCommand {
    Open,
    Scan,
    Channel,
    Installed(usize),
    Assigned(u32),
    Page(bool, bool),
    Assign,
    Remove,
    Editor,
    Close,
}

pub(super) struct PluginForm {
    channel: u32,
    pub(super) editing: bool,
    selected: Option<usize>,
    assigned: Option<u32>,
    installed: Vec<PluginInstrument>,
    assignments: Vec<PluginInstrument>,
    first_installed: usize,
    first_assignment: usize,
    notice: Option<String>,
}

impl Views {
    fn plugins_bounds(&self) -> Rect {
        Rect::from_center_size(self.sections.dialog.center(), (654.0, 340.0))
    }

    pub(super) fn plugin_channel_bounds(&self) -> Rect {
        let rect = self.plugins_bounds();
        Rect::from_origin_size((rect.x0 + 104.0, rect.y0 + 41.0), (102.0, 25.0))
    }

    pub(super) fn commit_plugin_channel(&mut self) -> bool {
        let Some(Dialog::Plugins(form)) = &mut self.dialog else {
            return true;
        };
        if !form.editing {
            return true;
        }
        let value = self.editor.text().to_string();
        let Ok(channel @ 1..=MAX_PCHANNEL) = value.trim().parse() else {
            form.notice = Some("Enter a valid PChannel number".into());
            self.focus(NAME);
            return false;
        };
        form.channel = channel - 1;
        form.editing = false;
        form.notice = None;
        self.focus(TIMELINE);
        true
    }

    fn refresh_plugins(&mut self) -> Result<(), String> {
        if let Some(Dialog::Plugins(form)) = &mut self.dialog {
            form.installed = self.session.plugin_instruments(true)?;
            form.assignments = self.session.plugin_instruments(false)?;
            if let Some(channel) = form.assigned
                && !form.assignments.iter().any(|row| row.channel == channel)
            {
                form.assigned = None;
            }
            form.first_installed = form
                .first_installed
                .min(form.installed.len().saturating_sub(VISIBLE_ROWS));
            form.first_assignment = form
                .first_assignment
                .min(form.assignments.len().saturating_sub(VISIBLE_ROWS));
        }
        Ok(())
    }

    pub(super) fn update_plugins(&mut self) {
        match self.session.plugin_status() {
            Ok((pending, status)) => {
                let changed = self.plugins_pending != pending || self.plugins_status != status;
                self.plugins_pending = pending;
                self.plugins_status = status;
                if changed {
                    if let Err(error) = self.refresh_plugins() {
                        self.report(Err(error), "");
                    }
                    self.window.request_redraw();
                }
            }
            Err(error) => {
                self.plugins_pending = false;
                self.report(Err(error), "");
                self.window.request_redraw();
            }
        }
    }

    pub(super) fn plugin_command(&mut self, command: PluginCommand) -> Result<(), String> {
        if command == PluginCommand::Open {
            self.property_focus_lost();
            self.focus(TIMELINE);
            self.dialog = Some(Dialog::Plugins(PluginForm {
                channel: 0,
                editing: false,
                selected: None,
                assigned: None,
                installed: Vec::new(),
                assignments: Vec::new(),
                first_installed: 0,
                first_assignment: 0,
                notice: None,
            }));
            self.refresh_plugins()?;
            self.update_plugins();
            return Ok(());
        }
        if command == PluginCommand::Close {
            return self.dismiss_dialog();
        }
        if command != PluginCommand::Channel && !self.commit_plugin_channel() {
            return Ok(());
        }
        let Some(Dialog::Plugins(form)) = &mut self.dialog else {
            return Ok(());
        };
        form.notice = None;
        let result = match command {
            PluginCommand::Channel => {
                if !form.editing {
                    self.editor.set_text(&(form.channel + 1).to_string());
                    form.editing = true;
                }
                self.focus(NAME);
                return Ok(());
            }
            PluginCommand::Scan => {
                form.selected = None;
                form.first_installed = 0;
                self.session.scan_plugins()
            }
            PluginCommand::Installed(index) => {
                form.selected = Some(index);
                return Ok(());
            }
            PluginCommand::Assigned(channel) => {
                form.assigned = Some(channel);
                form.channel = channel;
                return Ok(());
            }
            PluginCommand::Page(assigned, previous) => {
                let (first, length) = if assigned {
                    (&mut form.first_assignment, form.assignments.len())
                } else {
                    (&mut form.first_installed, form.installed.len())
                };
                *first = if previous {
                    first.saturating_sub(VISIBLE_ROWS)
                } else {
                    (*first + VISIBLE_ROWS).min(length.saturating_sub(VISIBLE_ROWS))
                };
                return Ok(());
            }
            PluginCommand::Assign => self
                .session
                .assign_plugin(form.channel, form.selected.ok_or("Choose an instrument")?),
            PluginCommand::Remove => self
                .session
                .remove_plugin(form.assigned.ok_or("Select an assignment")?),
            PluginCommand::Editor => self
                .session
                .edit_plugin(form.assigned.ok_or("Select an assignment")?),
            PluginCommand::Open | PluginCommand::Close => unreachable!(),
        };
        if let Err(error) = result {
            form.notice = Some(error);
        } else {
            self.update_plugins();
            self.refresh_plugins()?;
        }
        Ok(())
    }

    pub(super) fn paint_plugins(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::Plugins(form)) = &self.dialog else {
            return;
        };
        let editing = form.editing;
        let channel = (form.channel + 1).to_string();
        let selected = form.selected;
        let assigned = form.assigned;
        let lists = [
            (form.assignments.clone(), form.first_assignment),
            (form.installed.clone(), form.first_installed),
        ];
        let live = form
            .assignments
            .iter()
            .find(|item| Some(item.channel) == assigned);
        let editor = live.is_some_and(|row| row.has_editor && row.ready);
        let problem = live
            .map(|item| &item.problem)
            .filter(|text| !text.is_empty());
        let notice = form
            .notice
            .clone()
            .or_else(|| problem.cloned())
            .or_else(|| self.plugins_status.clone());
        let enabled = !self.playing && !self.has_captures() && !self.plugins_pending;
        let bounds = self.plugins_bounds();
        let box_at = |x, y, width, height| {
            Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (width, height))
        };
        let control = |command, rect, name: &str, enabled| {
            Control::new(Command::Plugin(command), rect, name).enabled(enabled)
        };
        self.paint_dialog_frame(marks, bounds, "Plug-in Instruments");
        self.label_fit(marks, "PChannel", box_at(16.0, 44.0, 84.0, 20.0), INK);
        let field = self.plugin_channel_bounds();
        if editing {
            self.paint_field(marks, field, enabled, &self.window.clone());
        } else {
            self.control(
                marks,
                control(PluginCommand::Channel, field, &channel, enabled),
            );
        }
        self.control(
            marks,
            control(
                PluginCommand::Scan,
                box_at(333.0, 41.0, 185.0, 25.0),
                "Scan VST3 / AU",
                enabled,
            ),
        );
        for (side, (rows, first)) in lists.into_iter().enumerate() {
            let assignment = side == 0;
            let x = if assignment { 16.0 } else { 333.0 };
            let title = if assignment {
                "PChannel assignments"
            } else {
                "Installed instruments"
            };
            self.label_fit(marks, title, box_at(x, 74.0, 210.0, 18.0), INK);
            classic::sunken(marks, box_at(x, 96.0, 302.0, 166.0), classic::WHITE);
            let total = rows.len();
            for (row, item) in rows.into_iter().enumerate().skip(first).take(VISIBLE_ROWS) {
                let (command, label, active) = if assignment {
                    (
                        PluginCommand::Assigned(item.channel),
                        format!("{}  {} ({})", item.channel + 1, item.name, item.format),
                        assigned == Some(item.channel),
                    )
                } else {
                    (
                        PluginCommand::Installed(row),
                        format!("{} ({})", item.name, item.format),
                        selected == Some(row),
                    )
                };
                let rect = box_at(x + 3.0, 99.0 + (row - first) as f64 * 20.0, 296.0, 19.0);
                let mut button = Control::new(Command::Plugin(command), rect, &label);
                button.selected = active;
                self.control(marks, button);
            }
            self.control(
                marks,
                control(
                    PluginCommand::Page(assignment, true),
                    box_at(x + 239.0, 71.0, 29.0, 22.0),
                    "▲",
                    first != 0,
                ),
            );
            self.control(
                marks,
                control(
                    PluginCommand::Page(assignment, false),
                    box_at(x + 273.0, 71.0, 29.0, 22.0),
                    "▼",
                    first + VISIBLE_ROWS < total,
                ),
            );
        }
        if let Some(message) = notice.as_deref() {
            self.label_fit(marks, message, box_at(16.0, 269.0, 620.0, 20.0), INK);
        }
        for (command, label, x, width, active) in [
            (
                PluginCommand::Remove,
                "Remove",
                16.0,
                85.0,
                enabled && assigned.is_some(),
            ),
            (PluginCommand::Editor, "Open Editor", 106.0, 110.0, editor),
            (
                PluginCommand::Assign,
                "Assign",
                333.0,
                87.0,
                enabled && selected.is_some(),
            ),
            (PluginCommand::Close, "Close", 550.0, 85.0, true),
        ] {
            self.control(
                marks,
                control(command, box_at(x, 301.0, width, 25.0), label, active),
            );
        }
    }
}
