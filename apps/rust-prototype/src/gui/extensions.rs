use super::*;
use crate::bridge::{ContainerEdit, ContainerEntry, GraphTool};
use crate::classic::{self, PANEL, WHITE};
use crate::drawing::Mark;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ExtensionField {
    Alias(u64),
    Group(u64),
    Gain(u64),
    ToolName(u64),
}

impl ExtensionField {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Alias(_) => "Alias",
            Self::Group(_) => "PChannels",
            Self::Gain(_) => "Velocity Gain",
            Self::ToolName(_) => "Name",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ExtensionCommand {
    Open(ExtensionAddress, ExtensionKind),
    Embed(ExtensionAddress, ExtensionKind, DocumentId),
    Close,
    Member(u64),
    AddFiles,
    StageAdd(DocumentId, bool),
    StageRemove(u64),
    ResetFiles,
    Resolve,
    Locate,
    PlayAlias,
    Keep,
    ToggleFolder,
    EmbedPayload,
    Edit(ExtensionField),
    Export(DocumentId),
    Group(u64),
    RemoveGroup,
    Tool(u64),
    AddTool,
    RemoveTool,
    ToggleTool(u64, u64),
    MoveTool(bool),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum MemberKey {
    Existing(u64),
    Added(DocumentId, bool),
}

pub(super) struct ContainerFiles {
    initial: Vec<ContainerEntry>,
    staged: Vec<(MemberKey, ContainerEntry)>,
    address: ExtensionAddress,
}

impl ContainerFiles {
    fn reset(&mut self) {
        self.staged = self
            .initial
            .iter()
            .map(|row| (MemberKey::Existing(row.index), row.clone()))
            .collect();
    }
}

pub(super) struct ExtensionEditor {
    pub(super) address: ExtensionAddress,
    kind: ExtensionKind,
    members: Vec<ContainerEntry>,
    tools: Vec<GraphTool>,
    groups: Vec<Vec<u32>>,
    member: Option<u64>,
    tool: Option<u64>,
    group: u64,
    pub(super) path: AudioPathEditor,
}

fn selected_member(editor: &ExtensionEditor) -> Option<&ContainerEntry> {
    editor
        .members
        .iter()
        .find(|row| Some(row.index) == editor.member)
}

fn member_edit(row: &ContainerEntry, alias: String, keep: bool, reference: bool) -> ContainerEdit {
    ContainerEdit::Properties {
        index: row.index,
        alias,
        keep,
        reference,
    }
}

fn channel_text(channels: &[u32]) -> String {
    channels
        .iter()
        .map(|channel| (u64::from(*channel) + 1).to_string())
        .collect::<Vec<_>>()
        .join(", ")
}

fn channel_input(text: &str) -> Result<Vec<u32>, String> {
    let mut channels: Vec<_> = text
        .split(|c: char| c == ',' || c.is_whitespace())
        .filter(|part| !part.is_empty())
        .map(|part| {
            part.parse::<u32>()
                .ok()
                .filter(|channel| (1..=MAX_PCHANNEL + 1).contains(channel))
                .map(|channel| channel - 1)
                .ok_or("Enter one or more PChannel numbers")
        })
        .collect::<Result<_, _>>()?;
    if channels.is_empty() {
        return Err("Enter one or more PChannel numbers".into());
    }
    channels.sort_unstable();
    channels.dedup();
    Ok(channels)
}

impl Views {
    pub(super) fn extension_kind(&self, id: DocumentId) -> Option<ExtensionKind> {
        match self.workspace.document(id)?.kind {
            DocumentKind::Container => Some(ExtensionKind::Container),
            DocumentKind::ToolGraph => Some(ExtensionKind::ToolGraph),
            DocumentKind::AudioPath => Some(ExtensionKind::AudioPath),
            _ => None,
        }
    }

    pub(super) fn close_extension(&mut self) -> Result<(), String> {
        if self.extension_editor.take().is_some() {
            self.property_focus_lost();
            self.focus(TIMELINE);
            self.load_property_field()?;
        }
        Ok(())
    }

    pub(super) fn refresh_extension(&mut self) -> Result<(), String> {
        let Some(editor) = &mut self.extension_editor else {
            return Ok(());
        };
        if !self.session.extension_exists(editor.address, editor.kind) {
            return self.close_extension();
        }
        match editor.kind {
            ExtensionKind::Container => {
                editor.members = self.session.container_entries(editor.address)?;
                if selected_member(editor).is_none() {
                    editor.member = None;
                }
            }
            ExtensionKind::ToolGraph => {
                editor.tools = self.session.graph_tools(editor.address)?;
                editor.groups = self.session.tool_groups(editor.address)?;
                editor.tool = editor
                    .tool
                    .filter(|index| (*index as usize) < editor.tools.len());
                editor.group = editor.group.min(editor.groups.len() as u64);
            }
            ExtensionKind::AudioPath => editor.path.refresh(&self.session, editor.address)?,
        }
        Ok(())
    }

    pub(super) fn edit_extension_field(
        &mut self,
        field: ExtensionField,
        value: &str,
    ) -> Result<(), String> {
        let editor = self.extension_editor.as_ref().ok_or("Open a designer")?;
        let address = editor.address;
        match field {
            ExtensionField::Alias(index) => {
                let row = editor
                    .members
                    .get(index as usize)
                    .ok_or("Choose a Container member")?;
                self.session.container_edit(
                    address,
                    &[member_edit(row, value.into(), row.keep, row.reference)],
                )?;
            }
            ExtensionField::Group(index) => {
                self.session
                    .edit_tool_group(address, index, &channel_input(value)?)?
            }
            ExtensionField::Gain(index) => {
                let gain = value.parse::<f32>().map_err(|_| "Enter a Velocity Gain")?;
                self.session.edit_tool(address, index, None, Some(gain))?;
            }
            ExtensionField::ToolName(index) => {
                self.session.edit_tool(address, index, Some(value), None)?
            }
        }
        self.dismiss_dialog()?;
        self.refresh_documents()?;
        self.refresh_extension()
    }

    pub(super) fn accept_container_files(&mut self) -> Result<(), String> {
        let Some(Dialog::ContainerFiles(form)) = &self.dialog else {
            return Ok(());
        };
        let removals = form
            .initial
            .iter()
            .rev()
            .filter(|row| {
                !form
                    .staged
                    .iter()
                    .any(|(key, _)| *key == MemberKey::Existing(row.index))
            })
            .map(|row| ContainerEdit::Remove(row.index));
        let additions = form.staged.iter().filter_map(|(key, _)| match key {
            MemberKey::Added(source, reference) => Some(ContainerEdit::Add {
                source: *source,
                reference: *reference,
            }),
            _ => None,
        });
        let changes: Vec<_> = removals.chain(additions).collect();
        self.session.container_edit(form.address, &changes)?;
        self.dismiss_dialog()?;
        self.refresh_documents()?;
        self.refresh_extension()
    }

    pub(super) fn extension_command(&mut self, command: ExtensionCommand) -> Result<(), String> {
        match command {
            ExtensionCommand::Embed(address, kind, source) => {
                self.session.extension_embed(address, kind, source)?;
                self.refresh_documents()?;
                return self.extension_command(ExtensionCommand::Open(address, kind));
            }
            ExtensionCommand::Open(address, kind) => {
                self.property_focus_lost();
                if self.dialog.is_some() {
                    return Ok(());
                }
                self.close_style()?;
                self.close_wave()?;
                self.close_dls_editor()?;
                self.close_chord_map()?;
                self.close_script()?;
                self.close_band_child();
                self.extension_editor = Some(ExtensionEditor {
                    address,
                    kind,
                    members: Vec::new(),
                    tools: Vec::new(),
                    groups: Vec::new(),
                    member: None,
                    tool: None,
                    group: 0,
                    path: AudioPathEditor::default(),
                });
                self.workspace.tree = Some(address.document);
                self.focus(TIMELINE);
                return self.refresh_extension();
            }
            ExtensionCommand::Close => {
                if let Some(editor) = &self.extension_editor {
                    self.request(Pending::CloseEditor(editor.address.document));
                }
                return Ok(());
            }
            ExtensionCommand::Export(id) => {
                let extension = match self.workspace.document(id).map(|doc| doc.kind) {
                    Some(DocumentKind::ToolGraph) => "tgr",
                    Some(DocumentKind::Container) => "con",
                    Some(DocumentKind::Script) => "spt",
                    _ => "sgt",
                };
                if let Some(path) = rfd::FileDialog::new()
                    .set_parent(&*self.window)
                    .set_title("Export Runtime")
                    .set_file_name(format!("{}.{extension}", self.workspace.name(Some(id))))
                    .add_filter("Runtime document", &[extension])
                    .save_file()
                {
                    self.session.export_runtime(id, &path)?;
                }
                return Ok(());
            }
            ExtensionCommand::StageAdd(id, reference) => {
                if let Some(Dialog::ContainerFiles(form)) = &mut self.dialog
                    && let Some(doc) = self.workspace.document(id)
                {
                    form.staged.push((
                        MemberKey::Added(id, reference),
                        ContainerEntry {
                            index: u64::MAX,
                            source: id,
                            name: doc.name.clone(),
                            alias: String::new(),
                            filename: doc.path.file_name().map_or_else(String::new, |file| {
                                file.to_string_lossy().into_owned()
                            }),
                            kind: doc.kind,
                            reference,
                            embedded: false,
                            keep: false,
                        },
                    ));
                }
                return Ok(());
            }
            ExtensionCommand::StageRemove(index) => {
                if let Some(Dialog::ContainerFiles(form)) = &mut self.dialog {
                    form.staged.remove(index as usize);
                }
                return Ok(());
            }
            ExtensionCommand::ResetFiles => {
                if let Some(Dialog::ContainerFiles(form)) = &mut self.dialog {
                    form.reset();
                }
                return Ok(());
            }
            _ => {}
        }
        let Some(editor) = &mut self.extension_editor else {
            return Ok(());
        };
        let address = editor.address;
        let row = selected_member(editor).cloned();
        match command {
            ExtensionCommand::Member(index) => editor.member = Some(index),
            ExtensionCommand::Group(group) => editor.group = group,
            ExtensionCommand::Tool(index) => editor.tool = Some(index),
            ExtensionCommand::AddFiles => {
                let mut form = ContainerFiles {
                    initial: editor.members.clone(),
                    staged: Vec::new(),
                    address,
                };
                form.reset();
                self.dialog = Some(Dialog::ContainerFiles(form));
            }
            ExtensionCommand::Resolve => {
                let row = row.ok_or("Choose a Container member")?;
                self.session.container_resolve(address, row.index)?;
                self.status = format!("Resolved {}", row.name);
            }
            ExtensionCommand::Locate => {
                let row = row
                    .filter(|row| row.source != 0)
                    .ok_or("The source file is not in the Project Tree")?;
                self.select_tree(row.source)?;
            }
            ExtensionCommand::PlayAlias => {
                let alias = row.ok_or("Choose a Segment alias")?.alias;
                self.prepare_audio_output()?;
                self.session.container_play(address, &alias)?;
            }
            ExtensionCommand::Keep | ExtensionCommand::ToggleFolder => {
                let row = row.ok_or("Choose a Container member")?;
                let keep = row.keep ^ (command == ExtensionCommand::Keep);
                let reference = row.reference ^ (command == ExtensionCommand::ToggleFolder);
                self.session.container_edit(
                    address,
                    &[member_edit(&row, row.alias.clone(), keep, reference)],
                )?;
            }
            ExtensionCommand::EmbedPayload => {
                let row = row
                    .filter(|row| row.source != 0)
                    .ok_or("Choose a member with a Project source")?;
                self.session.container_edit(
                    address,
                    &[ContainerEdit::Embed {
                        index: row.index,
                        source: row.source,
                    }],
                )?;
            }
            ExtensionCommand::Edit(field) => {
                let input = match field {
                    ExtensionField::Alias(_) => row.ok_or("Choose a Container member")?.alias,
                    ExtensionField::Group(index) => editor
                        .groups
                        .get(index as usize)
                        .map_or(String::new(), |group| channel_text(group)),
                    ExtensionField::Gain(index) => editor
                        .tools
                        .get(index as usize)
                        .and_then(|row| row.gain)
                        .ok_or("This Tool's parameters are unavailable")?
                        .to_string(),
                    ExtensionField::ToolName(index) => editor
                        .tools
                        .get(index as usize)
                        .ok_or("Choose a Tool")?
                        .name
                        .clone(),
                };
                self.begin_input(InputKind::ExtensionField(field), &input);
                return Ok(());
            }
            ExtensionCommand::AddTool => {
                let group = editor
                    .group
                    .checked_sub(1)
                    .and_then(|index| editor.groups.get(index as usize));
                self.session
                    .insert_tool(address, group.map_or(&[], Vec::as_slice))?;
                editor.tool = Some(editor.tools.len() as u64);
            }
            ExtensionCommand::RemoveGroup => {
                let group = editor
                    .group
                    .checked_sub(1)
                    .ok_or("Choose a PChannel Group")?;
                self.session.edit_tool_group(address, group, &[])?;
                editor.group = 0;
            }
            ExtensionCommand::RemoveTool => self
                .session
                .remove_tool(address, editor.tool.ok_or("Choose a Tool")?)?,
            ExtensionCommand::MoveTool(earlier) => {
                let from = editor.tool.ok_or("Choose a Tool")?;
                let to = if earlier {
                    from.saturating_sub(1)
                } else {
                    (from + 1).min(editor.tools.len() as u64 - 1)
                };
                self.session.move_tool(address, from, to)?;
                editor.tool = Some(to);
            }
            ExtensionCommand::ToggleTool(group, index) => {
                let row = editor.tools.get(index as usize).ok_or("Choose a Tool")?;
                let (channels, enabled) = if group == 0 {
                    (Vec::new(), !row.enabled || !row.channels.is_empty())
                } else {
                    let group = editor
                        .groups
                        .get(group as usize - 1)
                        .ok_or("Choose a PChannel Group")?;
                    let full = group.iter().all(|channel| row.channels.contains(channel));
                    let mut channels = row.channels.clone();
                    if full {
                        channels.retain(|channel| !group.contains(channel));
                    } else {
                        channels.extend(
                            group
                                .iter()
                                .copied()
                                .filter(|channel| !row.channels.contains(channel)),
                        );
                    }
                    let enabled = !channels.is_empty();
                    (channels, enabled)
                };
                self.session
                    .assign_tool(address, index, &channels, enabled)?;
                editor.tool = Some(index);
                editor.group = group;
            }
            _ => {}
        }
        self.refresh_documents()?;
        self.refresh_extension()
    }

    pub(super) fn paint_extension(&mut self, marks: &mut Vec<Mark>) {
        let Some(editor) = &self.extension_editor else {
            return;
        };
        let frame = self.style_editor_bounds();
        let kind = editor.kind;
        let title = format!(
            "{}: {}",
            kind.label(),
            self.workspace.name(Some(editor.address.document))
        );
        self.controls
            .retain(|control| !frame.contains(control.bounds.center()));
        classic::raised(marks, frame, PANEL);
        let title_bar = Rect::new(
            frame.x0 + 3.0,
            frame.y0 + 3.0,
            frame.x1 - 3.0,
            frame.y0 + 24.0,
        );
        classic::title(marks, title_bar, true);
        self.label_fit(marks, &title, title_bar.inset(-4.0), WHITE);
        self.control(
            marks,
            Control::new(
                Command::Extension(ExtensionCommand::Close),
                Rect::from_origin_size((frame.x1 - 23.0, frame.y0 + 5.0), (17.0, 17.0)),
                "×",
            ),
        );
        match kind {
            ExtensionKind::Container => self.paint_container(marks, frame),
            ExtensionKind::ToolGraph => self.paint_graph_tools(marks, frame),
            ExtensionKind::AudioPath => self.paint_audio_path(marks, frame),
        }
    }

    fn extension_buttons(
        &mut self,
        marks: &mut Vec<Mark>,
        frame: Rect,
        y: f64,
        buttons: &[(ExtensionCommand, &str, f64, bool)],
    ) {
        let mut x = frame.x0 + 10.0;
        for (command, title, width, enabled) in buttons {
            let rect = Rect::from_origin_size((x, y), (*width, 23.0));
            self.control(
                marks,
                Control::new(Command::Extension(*command), rect, *title).enabled(*enabled),
            );
            x = rect.x1 + 5.0;
        }
    }

    fn paint_container(&mut self, marks: &mut Vec<Mark>, frame: Rect) {
        let Some(editor) = &self.extension_editor else {
            return;
        };
        let rows = editor.members.clone();
        let selected = selected_member(editor).cloned();
        let id = editor.address.document;
        let standalone = editor.address.scope == 0;
        let width = (frame.width() - 30.0) / 2.0;
        let left = Rect::from_origin_size(
            (frame.x0 + 10.0, frame.y0 + 83.0),
            (width, frame.height() - 166.0),
        );
        let right = left + vello_gpu::kurbo::Vec2::new(width + 10.0, 0.0);
        self.extension_buttons(
            marks,
            frame,
            frame.y0 + 33.0,
            &[
                (ExtensionCommand::AddFiles, "Add/Remove Files…", 146.0, true),
                (
                    ExtensionCommand::Export(id),
                    "Export Runtime…",
                    115.0,
                    standalone,
                ),
                (
                    ExtensionCommand::Resolve,
                    "Resolve",
                    74.0,
                    selected.is_some(),
                ),
                (
                    ExtensionCommand::Locate,
                    "Locate in Tree",
                    104.0,
                    selected.as_ref().is_some_and(|row| row.source != 0),
                ),
            ],
        );
        for (reference, area, heading) in [
            (false, left, "Embed Runtime"),
            (true, right, "Reference Runtime"),
        ] {
            self.label_fit(
                marks,
                heading,
                Rect::new(area.x0, area.y0 - 20.0, area.x1, area.y0),
                INK,
            );
            classic::sunken(marks, area, WHITE);
            for (offset, row) in rows
                .iter()
                .filter(|row| row.reference == reference)
                .take((area.height() / 20.0) as usize)
                .enumerate()
            {
                let top = area.y0 + 1.0 + offset as f64 * 20.0;
                let text = if row.alias.is_empty() {
                    row.name.clone()
                } else {
                    format!("{}   [{}]", row.name, row.alias)
                };
                self.control(
                    marks,
                    Control::new(
                        Command::Extension(ExtensionCommand::Member(row.index)),
                        Rect::new(area.x0 + 2.0, top, area.x1 - 2.0, top + 19.0),
                        text,
                    )
                    .row(
                        selected
                            .as_ref()
                            .is_some_and(|selected| selected.index == row.index),
                    ),
                );
            }
        }
        let Some(row) = selected else { return };
        let label = if row.embedded {
            "Embedded data".into()
        } else {
            row.filename.clone()
        };
        self.label_fit(
            marks,
            &label,
            Rect::new(left.x0, left.y1 + 4.0, right.x1, left.y1 + 22.0),
            INK,
        );
        self.extension_buttons(
            marks,
            frame,
            left.y1 + 25.0,
            &[
                (
                    ExtensionCommand::Edit(ExtensionField::Alias(row.index)),
                    "Change Identifier…",
                    135.0,
                    true,
                ),
                (
                    ExtensionCommand::Keep,
                    if row.keep { "Keep ✓" } else { "Keep" },
                    60.0,
                    true,
                ),
                (
                    ExtensionCommand::ToggleFolder,
                    "Change Folder",
                    97.0,
                    !row.embedded,
                ),
                (
                    ExtensionCommand::EmbedPayload,
                    "Embed Data",
                    82.0,
                    !row.embedded && row.source != 0,
                ),
                (
                    ExtensionCommand::PlayAlias,
                    "Play Alias",
                    75.0,
                    row.kind == DocumentKind::Segment && !row.alias.is_empty(),
                ),
            ],
        );
    }

    pub(super) fn paint_container_files(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::ContainerFiles(form)) = &self.dialog else {
            return;
        };
        let frame = Rect::from_center_size(self.sections.dialog.center(), (630.0, 351.0));
        let staged = form.staged.clone();
        let owner = form.address.document;
        let script = self
            .workspace
            .document(owner)
            .is_some_and(|doc| doc.kind == DocumentKind::Script);
        let docs: Vec<_> = self
            .workspace
            .documents
            .iter()
            .filter(|doc| doc.id != owner && doc.kind != DocumentKind::Unknown)
            .cloned()
            .collect();
        self.paint_dialog_frame(marks, frame, "Add/Remove Files");
        let x = frame.x0;
        let y = frame.y0 + 54.0;
        let columns = [
            Rect::new(x + 11.0, y, x + 244.0, y + 244.0),
            Rect::new(x + 251.0, y, x + 430.0, y + 244.0),
            Rect::new(x + 437.0, y, x + 618.0, y + 244.0),
        ];
        for (area, title) in
            columns
                .into_iter()
                .zip(["Project Files", "Embed Runtime", "Reference Runtime"])
        {
            self.label_fit(marks, title, Rect::new(area.x0, y - 20.0, area.x1, y), INK);
            classic::sunken(marks, area, WHITE);
        }
        for (offset, doc) in docs.iter().take(12).enumerate() {
            let top = y + 2.0 + offset as f64 * 20.0;
            self.label_fit(
                marks,
                &doc.name,
                Rect::new(x + 15.0, top, x + 173.0, top + 19.0),
                INK,
            );
            for (index, reference) in [false, true].into_iter().enumerate() {
                let enabled = !staged.iter().any(|(_, item)| {
                    item.source == doc.id && (script || reference == item.reference)
                });
                self.control(
                    marks,
                    Control::new(
                        Command::Extension(ExtensionCommand::StageAdd(doc.id, reference)),
                        Rect::from_origin_size(
                            (x + 173.0 + index as f64 * 33.0, top),
                            (31.0, 18.0),
                        ),
                        if reference { "Ref" } else { "Add" },
                    )
                    .enabled(enabled),
                );
            }
        }
        for (column, reference) in [false, true].into_iter().enumerate() {
            let area = columns[column + 1];
            for (offset, (index, (_, row))) in staged
                .iter()
                .enumerate()
                .filter(|(_, (_, row))| row.reference == reference)
                .take(12)
                .enumerate()
            {
                let top = y + 2.0 + offset as f64 * 20.0;
                self.label_fit(
                    marks,
                    &row.name,
                    Rect::new(area.x0 + 4.0, top, area.x1 - 27.0, top + 19.0),
                    INK,
                );
                self.control(
                    marks,
                    Control::new(
                        Command::Extension(ExtensionCommand::StageRemove(index as u64)),
                        Rect::from_origin_size((area.x1 - 25.0, top), (22.0, 18.0)),
                        "×",
                    ),
                );
            }
        }
        self.extension_buttons(
            marks,
            frame,
            frame.y1 - 37.0,
            &[(ExtensionCommand::ResetFiles, "Reset", 72.0, true)],
        );
        for (index, (answer, label)) in [(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
            .into_iter()
            .enumerate()
        {
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::from_origin_size(
                        (frame.x1 - 176.0 + index as f64 * 83.0, frame.y1 - 37.0),
                        (78.0, 23.0),
                    ),
                    label,
                ),
            );
        }
    }

    fn paint_graph_tools(&mut self, marks: &mut Vec<Mark>, frame: Rect) {
        let Some(editor) = &self.extension_editor else {
            return;
        };
        let groups = editor.groups.clone();
        let group = editor.group;
        let tools = editor.tools.clone();
        let selected = editor.tool.and_then(|index| tools.get(index as usize));
        let id = editor.address.document;
        let standalone = editor.address.scope == 0;
        self.extension_buttons(
            marks,
            frame,
            frame.y0 + 33.0,
            &[
                (
                    ExtensionCommand::Edit(ExtensionField::Group(u64::MAX)),
                    "Insert Group…",
                    100.0,
                    true,
                ),
                (
                    ExtensionCommand::Edit(ExtensionField::Group(group.saturating_sub(1))),
                    "Edit Group…",
                    95.0,
                    group > 0,
                ),
                (
                    ExtensionCommand::RemoveGroup,
                    "Delete Group",
                    95.0,
                    group > 0,
                ),
                (
                    ExtensionCommand::Export(id),
                    "Export Runtime…",
                    116.0,
                    standalone,
                ),
            ],
        );
        let top = frame.y0 + 85.0;
        let bottom = frame.y1 - 50.0;
        let left = Rect::new(frame.x0 + 10.0, top, frame.x0 + 133.0, bottom);
        let middle = Rect::new(left.x1 + 5.0, top, frame.x1 - 132.0, bottom);
        let palette = Rect::new(middle.x1 + 5.0, top, frame.x1 - 10.0, bottom);
        for (area, title) in [
            (left, "PChannel Group"),
            (middle, "ToolGraph"),
            (palette, "Tool Palette"),
        ] {
            self.label_fit(
                marks,
                title,
                Rect::new(area.x0 + 2.0, top - 19.0, area.x1, top),
                INK,
            );
            classic::sunken(marks, area, WHITE);
        }
        self.control(
            marks,
            Control::new(
                Command::Extension(ExtensionCommand::AddTool),
                palette
                    .with_origin(Point::new(palette.x0, top + 2.0))
                    .with_size((palette.width(), 23.0)),
                "Velocity Tool",
            ),
        );
        let column = 89.0;
        let visible = ((middle.width() - 4.0) / column).floor() as usize;
        let first = selected.map_or(0, |tool| (tool.index as usize + 1).saturating_sub(visible));
        for (offset, tool) in tools.iter().skip(first).take(visible).enumerate() {
            self.control(
                marks,
                Control::new(
                    Command::Extension(ExtensionCommand::Tool(tool.index)),
                    Rect::from_origin_size(
                        (middle.x0 + 2.0 + offset as f64 * column, top + 2.0),
                        (column - 1.0, 21.0),
                    ),
                    &tool.name,
                )
                .row(selected.is_some_and(|selected| selected.index == tool.index)),
            );
        }
        for (index, channels) in std::iter::once(&[][..])
            .chain(groups.iter().map(Vec::as_slice))
            .take(((bottom - top - 27.0) / 22.0).max(0.0) as usize)
            .enumerate()
        {
            let y = top + 25.0 + index as f64 * 22.0;
            let title = if channels.is_empty() {
                "All PChannels".into()
            } else {
                channel_text(channels)
            };
            self.control(
                marks,
                Control::new(
                    Command::Extension(ExtensionCommand::Group(index as u64)),
                    Rect::from_origin_size((left.x0 + 2.0, y), (left.width() - 4.0, 20.0)),
                    title,
                )
                .row(group == index as u64),
            );
            for (offset, tool) in tools.iter().skip(first).take(visible).enumerate() {
                let on = tool.enabled
                    && if index == 0 {
                        tool.channels.is_empty()
                    } else {
                        !tool.channels.is_empty()
                            && channels
                                .iter()
                                .all(|channel| tool.channels.contains(channel))
                    };
                let mut control = Control::new(
                    Command::Extension(ExtensionCommand::ToggleTool(index as u64, tool.index)),
                    Rect::from_origin_size(
                        (middle.x0 + 2.0 + offset as f64 * column, y),
                        (column - 1.0, 20.0),
                    ),
                    if on { "On" } else { "Off" },
                );
                control.widget = Widget::Check;
                control.selected = on;
                self.control(marks, control);
            }
        }
        if let Some(tool) = selected {
            self.extension_buttons(
                marks,
                frame,
                frame.y1 - 38.0,
                &[
                    (
                        ExtensionCommand::Edit(ExtensionField::ToolName(tool.index)),
                        "Name…",
                        69.0,
                        true,
                    ),
                    (
                        ExtensionCommand::Edit(ExtensionField::Gain(tool.index)),
                        "Gain…",
                        70.0,
                        tool.gain.is_some(),
                    ),
                    (
                        ExtensionCommand::MoveTool(true),
                        "Move Left",
                        80.0,
                        tool.index > 0,
                    ),
                    (
                        ExtensionCommand::MoveTool(false),
                        "Move Right",
                        82.0,
                        (tool.index as usize + 1) < tools.len(),
                    ),
                    (ExtensionCommand::RemoveTool, "Delete Tool", 82.0, true),
                ],
            );
        }
    }
}
