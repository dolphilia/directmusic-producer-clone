use super::*;
use crate::bridge::{WaveInfo, WavePoint, WaveSource};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub(super) enum PcmCommand {
    Copy,
    Cut,
    Paste,
    Delete,
}

impl PcmCommand {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Copy => "Copy",
            Self::Cut => "Cut",
            Self::Paste => "Paste",
            Self::Delete => "Delete",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum WaveCommand {
    Import,
    Open(DocumentId),
    Pool,
    Extract,
    Close,
    Canvas,
    Scroll,
    Zoom(Zoom),
    Fit,
    Play,
    LoopPlay,
    Stop,
    SetLoop,
    SnapToZero,
    BestLoopEnd,
    CloneLoop,
    ClearLoop,
    Insert,
    Trim,
    Scale,
    Pcm(PcmCommand),
    SelectAll,
    CopyToDls(DocumentId),
}

#[derive(Clone, Copy)]
enum WaveDrag {
    Selection(u64),
    Scroll { pointer: f64, first: u64 },
    ScrollStep,
}

pub(super) struct WaveEditor {
    pub(super) source: WaveSource,
    pub(super) info: WaveInfo,
    pub(super) visible: Range<u64>,
    pub(super) selection: Range<u64>,
    pub(super) points: Vec<WavePoint>,
    drag: Option<WaveDrag>,
}

impl WaveEditor {
    fn update_plot(&mut self, session: &Session) -> Result<(), String> {
        self.points.resize(
            (self.visible.end - self.visible.start).min(720) as usize,
            WavePoint::default(),
        );
        session.wave_plot(self.source, self.visible.clone(), &mut self.points)
    }

    fn frame_at(&self, bounds: Rect, x: f64) -> u64 {
        let fraction = ((x - bounds.x0) / bounds.width()).clamp(0.0, 1.0);
        self.visible.start
            + (fraction * (self.visible.end - self.visible.start) as f64).round() as u64
    }

    pub(super) fn x_at(&self, bounds: Rect, frame: u64) -> f64 {
        let span = (self.visible.end - self.visible.start).max(1);
        let offset = frame.clamp(self.visible.start, self.visible.end) - self.visible.start;
        bounds.x0 + offset as f64 * bounds.width() / span as f64
    }
}

impl Views {
    pub(super) fn media_document(&self) -> Option<DocumentId> {
        self.script_editor
            .as_ref()
            .map(|editor| editor.id)
            .or_else(|| self.chord_map.as_ref().map(|editor| editor.id))
            .or_else(|| {
                self.style_editor
                    .as_ref()
                    .map(|editor| editor.source.document)
            })
            .or_else(|| self.wave_editor.as_ref().map(|editor| editor.source.id))
            .or_else(|| self.dls_editor.as_ref().map(|editor| editor.id))
            .or_else(|| {
                self.extension_editor
                    .as_ref()
                    .map(|editor| editor.address.document)
            })
    }

    pub(super) fn wave_bounds(&self) -> Rect {
        self.dls_editor_bounds()
    }

    pub(super) fn wave_canvas(&self) -> Rect {
        let bounds = self.wave_bounds();
        Rect::new(
            bounds.x0 + 12.0,
            bounds.y0 + 89.0,
            bounds.x1 - 12.0,
            bounds.y1 - 56.0,
        )
    }

    pub(super) fn wave_scroll(&self) -> Option<ScrollBar> {
        let editor = self.wave_editor.as_ref()?;
        let canvas = self.wave_canvas();
        Some(ScrollBar::new(
            Rect::new(canvas.x0, canvas.y1 + 4.0, canvas.x1, canvas.y1 + 20.0),
            editor.visible.start as f64,
            editor.info.frames as f64,
            (editor.visible.end - editor.visible.start) as f64,
        ))
    }

    fn open_wave(&mut self, source: WaveSource) -> Result<(), String> {
        let info = self.session.wave_info(source)?;
        let mut editor = WaveEditor {
            source,
            info,
            visible: 0..info.frames,
            selection: 0..0,
            points: Vec::new(),
            drag: None,
        };
        editor.update_plot(&self.session)?;
        self.property_focus_lost();
        if self.dialog.is_some() {
            return Ok(());
        }
        self.close_script()?;
        self.close_extension()?;
        self.close_style()?;
        self.close_chord_map()?;
        self.session.stop_audition()?;
        self.focus(TIMELINE);
        self.close_band_child();
        if source.pool.is_none() {
            self.workspace.tree = Some(source.id);
            self.dls_editor = None;
        }
        self.wave_editor = Some(editor);
        Ok(())
    }

    pub(super) fn close_wave(&mut self) -> Result<(), String> {
        if self.wave_editor.take().is_some() {
            self.session.stop_audition()?;
            self.focus(TIMELINE);
            self.load_property_field()?;
        }
        Ok(())
    }

    pub(super) fn refresh_wave(&mut self) -> Result<(), String> {
        let Some(editor) = &mut self.wave_editor else {
            return Ok(());
        };
        let info = self.session.wave_info(editor.source)?;
        if info.frames != editor.info.frames {
            editor.visible = 0..info.frames;
            editor.selection = 0..0;
        }
        editor.info = info;
        editor.update_plot(&self.session)
    }

    fn set_wave_view(&mut self, first: u64, span: u64) -> Result<(), String> {
        let Some(editor) = &mut self.wave_editor else {
            return Ok(());
        };
        let span = span.min(editor.info.frames);
        let first = first.min(editor.info.frames - span);
        let range = first..first + span;
        if editor.visible != range {
            editor.visible = range;
            editor.update_plot(&self.session)?;
        }
        Ok(())
    }

    pub(super) fn press_wave(&mut self, command: Command) -> Result<(), String> {
        let bounds = self.wave_canvas();
        let scroll = self.wave_scroll();
        let Some(editor) = &mut self.wave_editor else {
            return Ok(());
        };
        if command == Command::Wave(WaveCommand::Canvas) {
            let frame = editor.frame_at(bounds, self.pointer.x);
            let anchor = if self.modifiers.shift_key() {
                editor.selection.start
            } else {
                frame
            };
            editor.selection = anchor.min(frame)..anchor.max(frame);
            editor.drag = Some(WaveDrag::Selection(anchor));
        } else if let Some(scroll) = scroll {
            let position = editor.visible.start;
            if scroll.thumb.contains(self.pointer) && scroll.maximum > 0.0 {
                editor.drag = Some(WaveDrag::Scroll {
                    pointer: self.pointer.x,
                    first: position,
                });
            } else {
                let span = editor.visible.end - editor.visible.start;
                let step = if scroll.track.contains(self.pointer) {
                    span
                } else {
                    (span / 10).max(1)
                };
                let first = if self.pointer.x <= scroll.thumb.x0 {
                    position.saturating_sub(step)
                } else {
                    position.saturating_add(step)
                };
                editor.drag = Some(WaveDrag::ScrollStep);
                self.set_wave_view(first, span)?;
            }
        }
        Ok(())
    }

    pub(super) fn drag_wave(&mut self) -> Result<(), String> {
        let bounds = self.wave_canvas();
        let scroll = self.wave_scroll();
        let Some(editor) = &mut self.wave_editor else {
            return Ok(());
        };
        match editor.drag {
            Some(WaveDrag::Selection(anchor)) => {
                let frame = editor.frame_at(bounds, self.pointer.x);
                editor.selection = anchor.min(frame)..anchor.max(frame);
            }
            Some(WaveDrag::Scroll { pointer, first }) => {
                let scroll = scroll.expect("Wave has a scrollbar while dragging");
                let travel = scroll.track.width() - scroll.thumb.width();
                if travel > 0.0 {
                    let delta = (self.pointer.x - pointer) * scroll.maximum / travel;
                    let span = editor.visible.end - editor.visible.start;
                    self.set_wave_view((first as f64 + delta).round().max(0.0) as u64, span)?;
                }
            }
            _ => {}
        }
        Ok(())
    }

    pub(super) fn release_wave(&mut self) -> bool {
        let Some(editor) = &mut self.wave_editor else {
            return false;
        };
        let Some(drag) = editor.drag.take() else {
            return false;
        };
        if matches!(drag, WaveDrag::Selection(_)) && !self.workspace.wave_unsnapped {
            match self
                .session
                .snap_wave_selection(editor.source, editor.selection.clone())
            {
                Ok(range) => editor.selection = range,
                Err(error) => self.report(Err(error), ""),
            }
        }
        true
    }

    pub(super) fn wheel_wave(&mut self, scroll: MouseScrollDelta) -> bool {
        if self.dialog.is_some()
            || self.menu.is_some()
            || !self.wave_bounds().contains(self.pointer)
        {
            return false;
        }
        let Some(editor) = &self.wave_editor else {
            return false;
        };
        let delta = match scroll {
            MouseScrollDelta::LineDelta(x, y) => f64::from(if x == 0.0 { y } else { x }) * 24.0,
            MouseScrollDelta::PixelDelta(point) => {
                (if point.x == 0.0 { point.y } else { point.x }) / self.window.scale_factor()
            }
        };
        let span = editor.visible.end - editor.visible.start;
        let first = (editor.visible.start as f64 - delta * span as f64 / self.wave_canvas().width())
            .round()
            .max(0.0) as u64;
        let result = self.set_wave_view(first, span);
        if result.is_err() {
            self.report(result, "");
        }
        true
    }

    pub(super) fn scale_wave_pcm(&mut self, percent: u32) -> Result<(), String> {
        let source = self
            .wave_editor
            .as_ref()
            .ok_or("Open a Wave document")?
            .source;
        self.session.edit_wave(source, Some(percent), 0..0)?;
        self.refresh_wave()?;
        self.refresh_documents()?;
        self.status = "Scale PCM".into();
        Ok(())
    }

    pub(super) fn wave_pcm_enabled(&self, command: PcmCommand) -> bool {
        self.wave_editor
            .as_ref()
            .is_some_and(|editor| match command {
                PcmCommand::Paste => self.session.wave_pcm_can_paste(editor.source),
                _ => !editor.selection.is_empty(),
            })
    }

    fn edit_wave_clipboard(&mut self, command: PcmCommand) -> Result<(), String> {
        let Some(editor) = &self.wave_editor else {
            return Ok(());
        };
        let prior = editor.info.frames;
        let selection = editor.selection.clone();
        self.session
            .wave_pcm_clipboard(editor.source, command as u8, selection.clone())?;
        if command != PcmCommand::Copy {
            self.refresh_wave()?;
            self.refresh_documents()?;
            self.refresh_dls_regions()?;
            if let Some(editor) = &mut self.wave_editor {
                let cursor = selection.start.min(editor.info.frames);
                editor.selection = if command == PcmCommand::Paste {
                    cursor..cursor + editor.info.frames.saturating_sub(prior)
                } else {
                    cursor..cursor
                };
            }
        }
        self.status = format!("{} PCM", command.label());
        Ok(())
    }

    pub(super) fn wave_command(&mut self, command: WaveCommand) -> Result<(), String> {
        match command {
            WaveCommand::Import => {
                if let Some(path) = rfd::FileDialog::new()
                    .set_parent(&*self.window)
                    .add_filter("PCM Wave", &["wav"])
                    .pick_file()
                {
                    let id = self.session.import_wave(&path)?;
                    self.refresh_documents()?;
                    self.open_wave(WaveSource { id, pool: None })?;
                }
            }
            WaveCommand::Open(id) => self.open_wave(WaveSource { id, pool: None })?,
            WaveCommand::Pool | WaveCommand::Extract => {
                let collection = self.dls_editor.as_ref().ok_or("Open a DLS Collection")?;
                let pool = collection.wave.ok_or("Select a Wave from the pool")?;
                let mut source = WaveSource {
                    id: collection.id,
                    pool: Some(pool),
                };
                if command == WaveCommand::Extract {
                    source = WaveSource {
                        id: self.session.extract_dls_wave(source.id, pool)?,
                        pool: None,
                    };
                    self.refresh_documents()?;
                }
                self.open_wave(source)?;
            }
            WaveCommand::Close => self.close_wave()?,
            WaveCommand::Canvas | WaveCommand::Scroll => {}
            WaveCommand::Scale => self.begin_input(InputKind::WaveScale, "100"),
            WaveCommand::SnapToZero => {
                self.workspace.wave_unsnapped = !self.workspace.wave_unsnapped
            }
            WaveCommand::Stop => self.session.stop_audition()?,
            WaveCommand::Pcm(edit) => self.edit_wave_clipboard(edit)?,
            WaveCommand::SelectAll => {
                if let Some(editor) = &mut self.wave_editor {
                    editor.selection = 0..editor.info.frames;
                }
            }
            WaveCommand::CopyToDls(destination) => {
                let source = self
                    .wave_editor
                    .as_ref()
                    .ok_or("Open a Wave document")?
                    .source;
                if source.pool.is_some() {
                    return Err("Choose a standalone Wave document".into());
                }
                let pool = self.session.copy_wave_to_dls(source.id, destination)?;
                self.refresh_documents()?;
                self.open_dls_editor(destination)?;
                self.select_dls_wave(pool);
                self.status = "Copy Wave to DLS".into();
            }
            command => {
                let Some(editor) = &self.wave_editor else {
                    return Ok(());
                };
                let source = editor.source;
                let selection = editor.selection.clone();
                let total = editor.info.frames;
                match command {
                    WaveCommand::Fit => self.set_wave_view(0, total)?,
                    WaveCommand::Zoom(zoom) => {
                        let before = editor.visible.end - editor.visible.start;
                        let span = match zoom {
                            Zoom::In => before.div_ceil(2).max(1),
                            Zoom::Out => before.saturating_mul(2).min(total),
                        };
                        let cursor = if selection.is_empty() {
                            editor.visible.start + before / 2
                        } else {
                            selection.start + (selection.end - selection.start) / 2
                        };
                        self.set_wave_view(cursor.saturating_sub(span / 2), span)?;
                    }
                    WaveCommand::Play | WaveCommand::LoopPlay => {
                        let looping = command == WaveCommand::LoopPlay;
                        let range = if looping || selection.is_empty() {
                            0..total
                        } else {
                            selection
                        };
                        self.prepare_audio_output()?;
                        self.session.audition_wave(source, range, looping)?;
                        self.status = "Wave audition".into();
                    }
                    WaveCommand::Insert => {
                        let id = self.workspace.primary.ok_or("Select a Primary Segment")?;
                        let tick = self.workspace.window(id).map_or(0, |window| window.cursor);
                        self.place_wave_in(
                            id,
                            source.id,
                            None,
                            tick,
                            (!selection.is_empty()).then_some(selection),
                        )?;
                    }
                    WaveCommand::Trim => {
                        self.session.edit_wave(source, None, selection)?;
                        self.refresh_wave()?;
                        self.refresh_documents()?;
                        self.refresh_dls_regions()?;
                        self.status = "Trim PCM".into();
                    }
                    WaveCommand::SetLoop => {
                        self.session.set_wave_loop(source.id, selection)?;
                        self.refresh_wave()?;
                        self.refresh_documents()?;
                        self.status = "Set Loop from Selection".into();
                    }
                    WaveCommand::BestLoopEnd | WaveCommand::CloneLoop | WaveCommand::ClearLoop => {
                        let (operation, label) = match command {
                            WaveCommand::BestLoopEnd => (0, "Find Best Loop End"),
                            WaveCommand::CloneLoop => (1, "Clone Loop"),
                            _ => (2, "Clear Sample Loop"),
                        };
                        self.session
                            .wave_loop_tool(source.id, operation, selection)?;
                        self.refresh_wave()?;
                        self.refresh_documents()?;
                        self.status = label.into();
                    }
                    _ => unreachable!(),
                }
            }
        }
        Ok(())
    }
}
