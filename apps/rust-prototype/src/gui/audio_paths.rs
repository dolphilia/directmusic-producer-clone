use super::*;
use crate::bridge::{PathBuffer, PathChange, PathOperation, PathRoute};
use crate::classic::{self, PANEL, WHITE};
use crate::drawing::Mark;

const EFFECTS: [&str; 5] = ["Saved Effect", "Waves Reverb", "Echo", "FileOutput", "Send"];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum PathField {
    Port(u64),
    Route(u64, u64),
    Levels(u64),
    Buses(u64),
    Effect(u64, u64, u8),
    Send(u64, u64),
}

impl PathField {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Port(_) => "First PChannel, count",
            Self::Route(..) => "First PChannel, count, Buffer numbers",
            Self::Levels(_) => "Volume and pan (hundredths)",
            Self::Buses(_) => "Channels, bus numbers",
            Self::Effect(..) => "Instance name",
            Self::Send(..) => "Target Buffer, attenuation (hundredths dB)",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum PathCommand {
    Buffer(u64),
    Port(u64),
    Route(u64, u64),
    Effect(u64, u64),
    AddBuffer(u8, bool),
    RemoveBuffer(u64),
    RemoveRoute(u64, u64),
    Edit(PathField),
    MoveEffect(u64, u64, u64),
    RemoveEffect(u64, u64),
    Palette(u8),
}

#[derive(Default)]
pub(super) struct AudioPathEditor {
    buffers: Vec<PathBuffer>,
    routes: Vec<(PathRoute, Vec<u32>)>,
    buffer: Option<u64>,
    effect: Option<u64>,
    route: Option<(u64, u64)>,
}

impl AudioPathEditor {
    pub(super) fn refresh(
        &mut self,
        session: &Session,
        address: ExtensionAddress,
    ) -> Result<(), String> {
        self.buffers = session.audio_path_buffers(address)?;
        self.routes = session.audio_path_routes(address)?;
        self.buffer = self
            .buffer
            .filter(|index| self.buffers.get(*index as usize).is_some());
        self.effect = self.effect.filter(|index| {
            self.buffer
                .and_then(|buffer| self.buffers[buffer as usize].effects.get(*index as usize))
                .is_some()
        });
        self.route = self.route.filter(|&(port, route)| {
            self.routes
                .iter()
                .any(|(row, _)| row.port == port && row.route == route)
        });
        Ok(())
    }

    fn field(&self, field: PathField) -> Result<String, String> {
        match field {
            PathField::Port(u64::MAX) => Ok("1, 16".into()),
            PathField::Port(port) => self
                .routes
                .iter()
                .find(|(row, _)| row.port == port && row.route == u64::MAX)
                .map(|(row, _)| format!("{}, {}", u64::from(row.base) + 1, row.count))
                .ok_or("Choose a Port".into()),
            PathField::Route(port, route) => {
                let (row, buffers) = self
                    .routes
                    .iter()
                    .find(|(row, _)| row.port == port && row.route == route)
                    .ok_or("Choose a Port or Mix Group")?;
                let mut fields = vec![u64::from(row.base) + 1, u64::from(row.count)];
                fields.extend(buffers.iter().map(|&index| u64::from(index) + 1));
                Ok(fields
                    .iter()
                    .map(u64::to_string)
                    .collect::<Vec<_>>()
                    .join(", "))
            }
            PathField::Levels(buffer) => {
                let row = self.buffers.get(buffer as usize).ok_or("Choose a Buffer")?;
                Ok(format!("{}, {}", row.volume, row.pan))
            }
            PathField::Buses(buffer) => {
                let row = self.buffers.get(buffer as usize).ok_or("Choose a Buffer")?;
                let mut fields = vec![row.channels];
                fields.extend(&row.buses);
                Ok(fields
                    .iter()
                    .map(u32::to_string)
                    .collect::<Vec<_>>()
                    .join(", "))
            }
            PathField::Effect(_, _, kind) if kind != 0 => Ok(EFFECTS[kind as usize].into()),
            PathField::Effect(buffer, effect, _) => self
                .buffers
                .get(buffer as usize)
                .and_then(|row| row.effects.get(effect as usize))
                .map(|row| row.name.clone())
                .ok_or("Choose an Effect".into()),
            PathField::Send(_, u64::MAX) => {
                let target = self
                    .buffers
                    .iter()
                    .find(|row| row.mix_in)
                    .ok_or("Add a Mix-in Buffer first")?;
                Ok(format!("{}, -600", target.index + 1))
            }
            PathField::Send(buffer, effect) => {
                let row = self
                    .buffers
                    .get(buffer as usize)
                    .and_then(|row| row.effects.get(effect as usize))
                    .ok_or("Choose a Send")?;
                Ok(format!(
                    "{}, {}",
                    row.target.saturating_add(1),
                    row.attenuation
                ))
            }
        }
    }
}

fn numbers(value: &str) -> Result<Vec<i32>, String> {
    value
        .split(|c: char| c == ',' || c.is_whitespace())
        .filter(|part| !part.is_empty())
        .map(|part| {
            part.parse::<i32>()
                .map_err(|_| "Enter integer values separated by commas".into())
        })
        .collect()
}

fn index(number: i32) -> Result<u32, String> {
    if number < 1 {
        return Err("Enter numbers starting at 1".into());
    }
    Ok((number - 1) as u32)
}

impl Views {
    pub(super) fn edit_audio_path_field(
        &mut self,
        field: PathField,
        input: &str,
    ) -> Result<(), String> {
        let address = self
            .extension_editor
            .as_ref()
            .ok_or("Open an AudioPath")?
            .address;
        let values = if matches!(field, PathField::Effect(..)) {
            Vec::new()
        } else {
            numbers(input)?
        };
        let indices: Vec<u32>;
        let change = match (field, values.as_slice()) {
            (PathField::Port(port), [first, count]) if *count > 0 => PathChange {
                index: port,
                values: [index(*first)? as i32, *count],
                ..PathChange::new(if port == u64::MAX {
                    PathOperation::AddPort
                } else {
                    PathOperation::PortRange
                })
            },
            (PathField::Route(port, route), [first, count, buffers @ ..])
                if *count > 0 && !buffers.is_empty() =>
            {
                indices = buffers
                    .iter()
                    .map(|&number| index(number))
                    .collect::<Result<_, _>>()?;
                PathChange {
                    index: port,
                    item: route,
                    values: [index(*first)? as i32, *count],
                    indices: &indices,
                    ..PathChange::new(PathOperation::Route)
                }
            }
            (PathField::Levels(buffer), [volume, pan]) => PathChange {
                index: buffer,
                values: [*volume, *pan],
                ..PathChange::new(PathOperation::Levels)
            },
            (PathField::Buses(buffer), [channels, buses @ ..]) if (1..=2).contains(channels) => {
                indices = buses
                    .iter()
                    .map(|&bus| u32::try_from(bus).map_err(|_| "Bus numbers must be nonnegative"))
                    .collect::<Result<_, _>>()?;
                PathChange {
                    index: buffer,
                    values: [*channels, 0],
                    indices: &indices,
                    ..PathChange::new(PathOperation::Buses)
                }
            }
            (PathField::Effect(buffer, effect, kind), _) => PathChange {
                index: buffer,
                item: effect,
                values: [i32::from(kind), 0],
                name: input,
                ..PathChange::new(if kind == 0 {
                    PathOperation::EffectName
                } else {
                    PathOperation::Effect
                })
            },
            (PathField::Send(buffer, effect), [target, attenuation]) => PathChange {
                index: buffer,
                item: effect,
                target: u64::from(index(*target)?),
                values: [*attenuation, 0],
                ..PathChange::new(if effect == u64::MAX {
                    PathOperation::Send
                } else {
                    PathOperation::SetSend
                })
            },
            _ => return Err(format!("Enter {}", field.label())),
        };
        self.session.edit_audio_path(address, change)?;
        self.dismiss_dialog()?;
        self.refresh_documents()?;
        self.refresh_extension()
    }

    pub(super) fn audio_path_command(&mut self, command: PathCommand) -> Result<(), String> {
        let Some(editor) = &mut self.extension_editor else {
            return Ok(());
        };
        let address = editor.address;
        let path = &mut editor.path;
        let change = match command {
            PathCommand::Buffer(buffer) => {
                path.buffer = Some(buffer);
                path.effect = None;
                return Ok(());
            }
            PathCommand::Effect(buffer, effect) => {
                path.buffer = Some(buffer);
                path.effect = Some(effect);
                return Ok(());
            }
            PathCommand::Port(port) => {
                path.route = Some((port, u64::MAX));
                return Ok(());
            }
            PathCommand::Route(port, route) => {
                path.route = Some((port, route));
                return Ok(());
            }
            PathCommand::Edit(field) => {
                let input = path.field(field)?;
                self.begin_input(InputKind::AudioPathField(field), &input);
                return Ok(());
            }
            PathCommand::Palette(kind) => {
                let buffer = path.buffer.ok_or("Choose a Buffer")?;
                let field = if kind == 4 {
                    PathField::Send(buffer, u64::MAX)
                } else {
                    PathField::Effect(buffer, path.effect.unwrap_or(u64::MAX), kind)
                };
                let input = path.field(field)?;
                self.begin_input(InputKind::AudioPathField(field), &input);
                return Ok(());
            }
            PathCommand::AddBuffer(channels, mix_in) => PathChange {
                values: [i32::from(channels), i32::from(mix_in)],
                ..PathChange::new(PathOperation::AddBuffer)
            },
            PathCommand::RemoveBuffer(index) => PathChange {
                index,
                ..PathChange::new(PathOperation::RemoveBuffer)
            },
            PathCommand::RemoveRoute(index, item) => PathChange {
                index,
                item,
                ..PathChange::new(PathOperation::RemoveRoute)
            },
            PathCommand::MoveEffect(index, item, target) => PathChange {
                index,
                item,
                target,
                ..PathChange::new(PathOperation::MoveEffect)
            },
            PathCommand::RemoveEffect(index, item) => PathChange {
                index,
                item,
                ..PathChange::new(PathOperation::RemoveEffect)
            },
        };
        self.session.edit_audio_path(address, change)?;
        if let PathCommand::MoveEffect(_, _, target) = command {
            path.effect = Some(target);
        }
        self.refresh_documents()?;
        self.refresh_extension()
    }

    pub(super) fn audio_path_menu(&self, menu: Menu) -> Vec<(Command, String, bool)> {
        let Some(editor) = &self.extension_editor else {
            return Vec::new();
        };
        let path = &editor.path;
        let mut output = Vec::new();
        let mut add = |command, label: &str, enabled| {
            output.push((Command::AudioPath(command), label.into(), enabled))
        };
        match menu {
            Menu::AudioPathAddBuffer => {
                for (channels, mix_in, label) in [
                    (1, false, "Mono Buffer"),
                    (2, false, "Stereo Buffer"),
                    (2, true, "Stereo Mix-in"),
                    (0, true, "Environmental Reverb"),
                ] {
                    add(PathCommand::AddBuffer(channels, mix_in), label, true);
                }
            }
            Menu::AudioPathBuffer(buffer) => {
                let valid = path.buffers.get(buffer as usize).is_some();
                add(
                    PathCommand::Edit(PathField::Levels(buffer)),
                    "Volume and Pan…",
                    valid,
                );
                add(
                    PathCommand::Edit(PathField::Buses(buffer)),
                    "Edit Buses…",
                    valid,
                );
                add(PathCommand::RemoveBuffer(buffer), "Delete Buffer", valid);
            }
            Menu::AudioPathRoute(port, route) => {
                add(
                    PathCommand::Edit(PathField::Port(port)),
                    "Port Range…",
                    true,
                );
                add(
                    PathCommand::Edit(PathField::Route(port, u64::MAX)),
                    "Add Mix Group…",
                    true,
                );
                if route != u64::MAX {
                    add(
                        PathCommand::Edit(PathField::Route(port, route)),
                        "Edit Mix Group…",
                        true,
                    );
                    add(
                        PathCommand::RemoveRoute(port, route),
                        "Delete Mix Group",
                        true,
                    );
                }
            }
            Menu::AudioPathEffect(buffer, effect) => {
                if let Some(row) = path.buffers.get(buffer as usize)
                    && let Some(item) = row.effects.get(effect as usize)
                {
                    add(
                        PathCommand::Edit(if item.kind == 4 {
                            PathField::Send(buffer, effect)
                        } else {
                            PathField::Effect(buffer, effect, 0)
                        }),
                        if item.kind == 4 {
                            "Send Properties…"
                        } else {
                            "Effect Name…"
                        },
                        item.kind != 0,
                    );
                    add(
                        PathCommand::MoveEffect(buffer, effect, effect.saturating_sub(1)),
                        "Move Earlier",
                        effect > 0,
                    );
                    add(
                        PathCommand::MoveEffect(buffer, effect, effect + 1),
                        "Move Later",
                        (effect as usize + 1) < row.effects.len(),
                    );
                    add(
                        PathCommand::RemoveEffect(buffer, effect),
                        "Delete Effect",
                        true,
                    );
                }
            }
            _ => {}
        }
        output
    }

    pub(super) fn audio_path_context(&mut self) -> bool {
        let command = self
            .controls
            .iter()
            .rev()
            .find(|control| control.bounds.contains(self.pointer))
            .map(|control| control.command);
        let menu = match command {
            Some(Command::AudioPath(PathCommand::Port(port))) => {
                Menu::AudioPathRoute(port, u64::MAX)
            }
            Some(Command::AudioPath(PathCommand::Route(port, route))) => {
                Menu::AudioPathRoute(port, route)
            }
            Some(Command::AudioPath(PathCommand::Buffer(buffer))) => Menu::AudioPathBuffer(buffer),
            Some(Command::AudioPath(PathCommand::Effect(buffer, effect))) => {
                Menu::AudioPathEffect(buffer, effect)
            }
            _ => return false,
        };
        self.menu = Some((menu, self.pointer));
        self.submenu = None;
        true
    }

    pub(super) fn paint_audio_path(&mut self, marks: &mut Vec<Mark>, frame: Rect) {
        let Some(editor) = &self.extension_editor else {
            return;
        };
        let path = &editor.path;
        let address = editor.address;
        let buffers = path.buffers.clone();
        let routes = path.routes.clone();
        let buffer = path.buffer;
        let effect = path.effect;
        let route = path.route;
        let top = frame.y0 + 74.0;
        let y = frame.y0 + 33.0;
        let table = Rect::new(frame.x0 + 9.0, top, frame.x1 - 116.0, frame.y1 - 36.0);
        let palette = Rect::new(table.x1 + 7.0, top, frame.x1 - 8.0, table.y1);
        let graph = ExtensionAddress {
            document: address.document,
            scope: if address.scope == 0 { 1 } else { 2 },
        };
        let graph_command = if self
            .session
            .extension_exists(graph, ExtensionKind::ToolGraph)
        {
            ExtensionCommand::Open(graph, ExtensionKind::ToolGraph)
        } else {
            ExtensionCommand::Embed(graph, ExtensionKind::ToolGraph, 0)
        };
        let buttons = [
            (
                Command::AudioPath(PathCommand::Edit(PathField::Port(u64::MAX))),
                "Add Port…",
                86.0,
                true,
            ),
            (
                Command::Menu(Menu::AudioPathAddBuffer),
                "Add Buffer…",
                96.0,
                true,
            ),
            (Command::Extension(graph_command), "ToolGraph…", 94.0, true),
            (
                Command::Extension(ExtensionCommand::Embed(
                    ExtensionAddress {
                        document: self.workspace.primary.unwrap_or_default(),
                        scope: 1,
                    },
                    ExtensionKind::AudioPath,
                    address.document,
                )),
                "Assign to Primary",
                123.0,
                address.scope == 0 && self.workspace.primary.is_some(),
            ),
        ];
        let mut x = table.x0;
        for (command, title, width, enabled) in buttons {
            self.control(
                marks,
                Control::new(
                    command,
                    Rect::from_origin_size((x, y), (width, 22.0)),
                    title,
                )
                .enabled(enabled),
            );
            x += width + 5.0;
        }
        let offsets = [0.0, 0.26, 0.41, 0.60, 1.0];
        let columns: Vec<_> = offsets
            .windows(2)
            .map(|span| {
                Rect::new(
                    table.x0 + table.width() * span[0],
                    top,
                    table.x0 + table.width() * span[1],
                    table.y1,
                )
            })
            .collect();
        for (area, title) in
            columns
                .iter()
                .copied()
                .zip(["Mix Group", "Bus", "Buffer", "Effects List"])
        {
            classic::sunken(marks, area, WHITE);
            classic::raised(marks, Rect::new(area.x0, top, area.x1, top + 22.0), PANEL);
            self.label_fit(
                marks,
                title,
                Rect::new(area.x0 + 4.0, top + 3.0, area.x1 - 2.0, top + 21.0),
                INK,
            );
        }
        self.label_fit(
            marks,
            "Effect Palette",
            Rect::new(palette.x0, top - 20.0, palette.x1, top),
            INK,
        );
        classic::sunken(marks, palette, WHITE);
        for kind in 1..=4 {
            self.control(
                marks,
                Control::new(
                    Command::AudioPath(PathCommand::Palette(kind)),
                    Rect::from_origin_size(
                        (palette.x0 + 2.0, top + 2.0 + f64::from(kind - 1) * 24.0),
                        (palette.width() - 4.0, 23.0),
                    ),
                    EFFECTS[kind as usize],
                )
                .enabled(buffer.is_some()),
            );
        }
        let capacity = ((table.height() - 23.0) / 24.0).floor().max(0.0) as usize;
        let mut used = std::collections::BTreeSet::new();
        let mut visible = Vec::new();
        for (item, indices) in &routes {
            if indices.is_empty() {
                visible.push((Some(*item), None));
            }
            for &number in indices {
                used.insert(u64::from(number));
                visible.push((Some(*item), buffers.get(number as usize)));
            }
        }
        visible.extend(
            buffers
                .iter()
                .filter(|row| !used.contains(&row.index))
                .map(|row| (None, Some(row))),
        );
        let selected_row = visible
            .iter()
            .position(|(_, row)| row.is_some_and(|row| Some(row.index) == buffer));
        let first = selected_row.map_or(0, |row| (row + 1).saturating_sub(capacity));
        for (offset, (item, row)) in visible.into_iter().skip(first).take(capacity).enumerate() {
            let y = top + 23.0 + offset as f64 * 24.0;
            if let Some(item) = item {
                let command = if item.route == u64::MAX {
                    PathCommand::Port(item.port)
                } else {
                    PathCommand::Route(item.port, item.route)
                };
                self.control(
                    marks,
                    Control::new(
                        Command::AudioPath(command),
                        Rect::new(columns[0].x0 + 2.0, y, columns[0].x1 - 2.0, y + 22.0),
                        format!(
                            "{} {}–{}",
                            if item.route == u64::MAX {
                                "Port"
                            } else {
                                "PCh"
                            },
                            u64::from(item.base) + 1,
                            u64::from(item.base) + u64::from(item.count)
                        ),
                    )
                    .row(route == Some((item.port, item.route))),
                );
            } else if row.is_some_and(|buffer| buffer.mix_in) {
                self.label_fit(
                    marks,
                    "Mix-in",
                    Rect::new(columns[0].x0 + 5.0, y + 2.0, columns[0].x1 - 2.0, y + 22.0),
                    INK,
                );
            }
            let Some(row) = row else { continue };
            let selected = buffer == Some(row.index);
            let buses = row
                .buses
                .iter()
                .map(|bus| match bus {
                    0 => "L".into(),
                    1 => "R".into(),
                    _ => bus.to_string(),
                })
                .collect::<Vec<String>>()
                .join(", ");
            self.label_fit(
                marks,
                &buses,
                Rect::new(columns[1].x0 + 4.0, y + 2.0, columns[1].x1 - 2.0, y + 22.0),
                INK,
            );
            self.control(
                marks,
                Control::new(
                    Command::AudioPath(PathCommand::Buffer(row.index)),
                    Rect::new(columns[2].x0 + 2.0, y, columns[2].x1 - 2.0, y + 22.0),
                    &row.name,
                )
                .row(selected),
            );
            let visible = row
                .effects
                .len()
                .min(((columns[3].width() - 4.0) / 66.0).max(1.0) as usize);
            let first_effect = if selected {
                effect.map_or(0, |index| (index as usize + 1).saturating_sub(visible))
            } else {
                0
            };
            let effect_width = (columns[3].width() - 4.0) / visible.max(1) as f64;
            for (index, item) in row
                .effects
                .iter()
                .skip(first_effect)
                .take(visible)
                .enumerate()
            {
                let text = if item.kind == 4 && item.target != u64::MAX {
                    format!("Send to {}", item.target + 1)
                } else {
                    item.name.clone()
                };
                self.control(
                    marks,
                    Control::new(
                        Command::AudioPath(PathCommand::Effect(row.index, item.index)),
                        Rect::from_origin_size(
                            (columns[3].x0 + 2.0 + index as f64 * effect_width, y),
                            (effect_width, 22.0),
                        ),
                        text,
                    )
                    .row(selected && effect == Some(item.index)),
                );
            }
        }
        if let Some(row) = buffer.and_then(|index| buffers.get(index as usize)) {
            let detail = format!(
                "{} channels · Volume {} · Pan {}{}",
                row.channels,
                row.volume,
                row.pan,
                if row.port != u64::MAX {
                    format!(" · Port {}", row.port + 1)
                } else {
                    String::new()
                }
            );
            self.label_fit(
                marks,
                &detail,
                Rect::new(table.x0 + 2.0, table.y1 + 7.0, table.x1, frame.y1 - 4.0),
                INK,
            );
        }
    }
}
