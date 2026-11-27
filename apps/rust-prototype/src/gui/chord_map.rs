use super::*;
use crate::bridge::{ChordMapEdge, ChordMapNode};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ChordMapCommand {
    Open(DocumentId),
    Close,
    Add(u16),
    Select(u16),
    DeleteNode,
    Edge(u64),
    DeleteEdge(u64),
    Signpost,
}

#[derive(Clone, Copy)]
struct MoveNode {
    node: u16,
    pointer: Point,
    origin: Point,
}

pub(super) struct ChordMapEditor {
    pub(super) id: DocumentId,
    pub(super) nodes: Vec<ChordMapNode>,
    pub(super) edges: Vec<(u16, Vec<ChordMapEdge>)>,
    pub(super) selected: Option<u16>,
    drag: Option<MoveNode>,
}

impl Views {
    pub(super) fn chord_map_graph(&self) -> Rect {
        let bounds = self.style_editor_bounds();
        Rect::new(
            bounds.x0 + 12.0,
            bounds.y0 + 64.0,
            bounds.x1 - 12.0,
            bounds.y1 - 114.0,
        )
    }

    pub(super) fn chord_node_rect(&self, node: ChordMapNode, index: usize) -> Rect {
        let graph = self.chord_map_graph();
        let position = if node.positioned {
            Point::new(f64::from(node.x), f64::from(node.y))
        } else {
            Point::new(
                17.0 + (index % 5) as f64 * 102.0,
                18.0 + (index / 5) as f64 * 53.0,
            )
        };
        let position = if let Some(drag) = self
            .chord_map
            .as_ref()
            .and_then(|map| map.drag)
            .filter(|drag| drag.node == node.id)
        {
            drag.origin + (self.pointer - drag.pointer)
        } else {
            position
        };
        let x = position.x.clamp(3.0, (graph.width() - 83.0).max(3.0));
        let y = position.y.clamp(3.0, (graph.height() - 31.0).max(3.0));
        Rect::from_origin_size((graph.x0 + x, graph.y0 + y), (80.0, 26.0))
    }

    pub(super) fn close_chord_map(&mut self) -> Result<(), String> {
        if self.chord_map.take().is_some() {
            self.focus(TIMELINE);
            self.load_property_field()?;
        }
        Ok(())
    }

    pub(super) fn refresh_chord_map(&mut self) -> Result<(), String> {
        if let Some(map) = &mut self.chord_map {
            map.nodes = self.session.chord_map_nodes(map.id)?;
            map.edges = map
                .nodes
                .iter()
                .map(|node| {
                    self.session
                        .chord_map_edges(map.id, node.id)
                        .map(|edges| (node.id, edges))
                })
                .collect::<Result<_, _>>()?;
            if !map.nodes.iter().any(|node| Some(node.id) == map.selected) {
                map.selected = map.nodes.first().map(|node| node.id);
            }
        }
        Ok(())
    }

    pub(super) fn press_chord_node(&mut self, command: Command) {
        let Command::ChordMap(ChordMapCommand::Select(id)) = command else {
            return;
        };
        let Some(map) = &self.chord_map else {
            return;
        };
        let Some((index, node)) = map
            .nodes
            .iter()
            .copied()
            .enumerate()
            .find(|(_, node)| node.id == id)
        else {
            return;
        };
        let rect = self.chord_node_rect(node, index);
        let graph = self.chord_map_graph();
        let origin = Point::new(rect.x0 - graph.x0, rect.y0 - graph.y0);
        if let Some(map) = &mut self.chord_map {
            map.selected = Some(id);
            map.drag = Some(MoveNode {
                node: id,
                pointer: self.pointer,
                origin,
            });
        }
    }

    pub(super) fn release_chord_node(&mut self) -> bool {
        let graph = self.chord_map_graph();
        let Some(map) = &mut self.chord_map else {
            return false;
        };
        let Some(drag) = map.drag.take() else {
            return false;
        };
        let delta = self.pointer - drag.pointer;
        if delta.hypot() >= 4.0 {
            let point = drag.origin + delta;
            let x = point.x.clamp(3.0, (graph.width() - 83.0).max(3.0)).round() as i32;
            let y = point.y.clamp(3.0, (graph.height() - 31.0).max(3.0)).round() as i32;
            let result = self
                .session
                .move_chord_map_node(map.id, drag.node, (x, y))
                .and_then(|()| {
                    self.refresh_chord_map()?;
                    self.refresh_documents()
                });
            self.report(result, "Move ChordMap Node");
        }
        true
    }

    pub(super) fn chord_map_command(&mut self, command: ChordMapCommand) -> Result<(), String> {
        if let ChordMapCommand::Open(id) = command {
            self.property_focus_lost();
            if self.dialog.is_some() {
                return Ok(());
            }
            self.close_script()?;
            self.close_extension()?;
            self.close_style()?;
            self.close_wave()?;
            self.close_dls_editor()?;
            self.close_band_child();
            self.chord_map = Some(ChordMapEditor {
                id,
                nodes: Vec::new(),
                edges: Vec::new(),
                selected: None,
                drag: None,
            });
            self.workspace.tree = Some(id);
            self.focus(TIMELINE);
            return self.refresh_chord_map();
        }
        if command == ChordMapCommand::Close {
            return self.close_chord_map();
        }
        let Some(map) = &mut self.chord_map else {
            return Ok(());
        };
        let id = map.id;
        match command {
            ChordMapCommand::Add(palette) => {
                map.selected = Some(self.session.add_chord_map_node(id, palette)?);
                self.refresh_chord_map()?;
                self.refresh_documents()?;
            }
            ChordMapCommand::Select(node) => map.selected = Some(node),
            ChordMapCommand::DeleteNode => {
                if let Some(node) = map.selected {
                    self.session.delete_chord_map_node(id, node)?;
                    self.refresh_chord_map()?;
                    self.refresh_documents()?;
                }
            }
            ChordMapCommand::Edge(index) => {
                if let Some(node) = map.selected {
                    let existing = map
                        .edges
                        .iter()
                        .find(|(from, _)| *from == node)
                        .and_then(|(_, edges)| edges.get(index as usize));
                    let settings = existing.copied().unwrap_or(ChordMapEdge {
                        target: map
                            .nodes
                            .iter()
                            .find(|other| other.id != node)
                            .map_or(node, |other| other.id),
                        weight: 50,
                        min_beats: 1,
                        max_beats: 4,
                        flags: 0,
                    });
                    let text = format!(
                        "{} {} {} {}",
                        settings.target, settings.weight, settings.min_beats, settings.max_beats
                    );
                    self.begin_input(
                        InputKind::ChordMapEdge(id, node, index, settings.flags),
                        &text,
                    );
                }
            }
            ChordMapCommand::DeleteEdge(index) => {
                if let Some(node) = map.selected {
                    self.session.delete_chord_map_edge(id, node, index)?;
                    self.refresh_chord_map()?;
                    self.refresh_documents()?;
                }
            }
            ChordMapCommand::Signpost => {
                if let Some(node) = map.selected {
                    self.begin_input(InputKind::ChordMapSignpost(id, node), "F");
                }
            }
            ChordMapCommand::Open(_) | ChordMapCommand::Close => unreachable!(),
        }
        Ok(())
    }
}
