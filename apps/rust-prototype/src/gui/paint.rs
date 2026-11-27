use super::*;
use crate::classic::{self, FACE, State, WHITE};
use crate::drawing::{self, Mark};
use crate::workspace::WindowMode;

impl Views {
    fn label_color(
        &mut self,
        marks: &mut Vec<Mark>,
        text: &str,
        x: f64,
        y: f64,
        color: drawing::Rgb,
    ) {
        let mut builder = self
            .layouts
            .ranged_builder(&mut self.fonts, text, 1.0, false);
        builder.push_default(StyleProperty::FontSize(13.0));
        let mut layout = builder.build(text);
        layout.break_all_lines(None);
        drawing::text(marks, &layout, x, y, color);
    }

    pub(super) fn label(&mut self, marks: &mut Vec<Mark>, text: &str, x: f64, y: f64) {
        self.label_color(marks, text, x, y, INK);
    }

    pub(super) fn label_fit(
        &mut self,
        marks: &mut Vec<Mark>,
        text: &str,
        rect: Rect,
        color: drawing::Rgb,
    ) {
        self.label_fit_at_size(marks, text, rect, color, 13.0, false);
    }

    pub(super) fn label_fit_at_size(
        &mut self,
        marks: &mut Vec<Mark>,
        text: &str,
        rect: Rect,
        color: drawing::Rgb,
        size: f32,
        bounded: bool,
    ) {
        if bounded && rect.width() <= 0.0 {
            return;
        }
        let mut builder = self
            .layouts
            .ranged_builder(&mut self.fonts, text, 1.0, false);
        builder.push_default(StyleProperty::FontSize(size));
        if bounded {
            builder.push_default(StyleProperty::LineBreak(parley::style::LineBreak::Anywhere));
        }
        let mut layout = builder.build(text);
        layout.break_all_lines(Some(rect.width().max(1.0) as f32));
        drawing::text_first_line(
            marks,
            &layout,
            rect.x0,
            rect.y0,
            color,
            bounded.then_some(rect.x1),
        );
    }

    pub(super) fn control(&mut self, marks: &mut Vec<Mark>, control: Control) {
        let focused = self.chrome_focus == Some(control.command)
            || self.text_action_focused(control.command)
            || matches!(control.command, Command::Button(index) if self.chrome_focus.is_none() && index == self.focus);
        let pressed =
            self.pressed == Some(control.command) && control.bounds.contains(self.pointer);
        let selected = control.selected
            || (self.menu.is_some()
                && control.widget == Widget::Row
                && control.enabled
                && control.bounds.contains(self.pointer));
        let state = State {
            enabled: control.enabled,
            pressed,
            selected,
            focused,
        };
        let (offset, color) = match control.widget {
            Widget::Button => classic::button(marks, control.bounds, state),
            Widget::Row | Widget::Menu => (0.0, classic::row(marks, control.bounds, state)),
            Widget::MessageRow(error) => {
                let color = classic::row(marks, control.bounds, state);
                (0.0, if error && !selected { [145, 14, 14] } else { color })
            }
            Widget::Caption => {
                if focused {
                    classic::focus(marks, control.bounds.inset(-1.0), WHITE);
                }
                (0.0, WHITE)
            }
            Widget::Field => {
                classic::sunken(
                    marks,
                    control.bounds,
                    if control.enabled { WHITE } else { FACE },
                );
                (
                    0.0,
                    if control.enabled {
                        INK
                    } else {
                        classic::SHADOW
                    },
                )
            }
            Widget::Check | Widget::CheckMixed => (
                0.0,
                classic::checkbox(
                    marks,
                    control.bounds,
                    state,
                    control.widget == Widget::CheckMixed,
                ),
            ),
            Widget::Radio => (0.0, classic::radio(marks, control.bounds, state)),
            Widget::Slider(level) => {
                classic::slider(
                    marks,
                    control.bounds,
                    f64::from(level) / f64::from(u16::MAX),
                    state,
                );
                self.controls.push(control);
                return;
            }
            Widget::Swatch(rgb) => {
                classic::colour_swatch(marks, control.bounds, rgb, state);
                self.controls.push(control);
                return;
            }
        };
        let padding = if matches!(
            control.widget,
            Widget::Check | Widget::CheckMixed | Widget::Radio
        ) {
            23.0
        } else if control.bounds.width() <= 21.0
            || matches!(control.command, Command::CycleVerticalRuler(_))
        {
            3.0
        } else {
            6.0
        };
        let height = (control.bounds.height() - 16.0) * 0.5;
        let rect = Rect::new(
            control.bounds.x0 + padding + offset,
            control.bounds.y0 + height + offset,
            control.bounds.x1 - 3.0,
            control.bounds.y1,
        );
        if let Command::MeterStep(up)
        | Command::CurveStep(_, up)
        | Command::LoopStep(_, up)
        | Command::LengthStep(_, up)
        | Command::NoteBatchStep(_, up)
        | Command::Parameter(ParamCommand::ClockStep(_, up))
        | Command::WaveProperty(WavePropertyCommand::Step(_, _, up))
        | Command::StartStep(_, up) = control.command
        {
            classic::spin_arrow(marks, control.bounds, offset, color, up);
        } else if control.command == Command::Application(ApplicationCommand::Open)
            && control.label.is_empty()
        {
            classic::gear(marks, control.bounds, offset, color);
        } else if (control.command == Command::Menu(Menu::Transport) && control.label == "▾")
            || control.command == Command::MeterOptions(MeterOptions::Grid)
        {
            classic::drop_arrow(marks, control.bounds, offset, color);
        } else {
            let mut label_rect = rect;
            if matches!(
                control.command,
                Command::Menu(Menu::Parts(_) | Menu::Snap)
                    | Command::Menu(Menu::SecondaryTarget(_) | Menu::SecondaryBoundary(_))
                    | Command::MeterOptions(MeterOptions::Beat)
                    | Command::ControllerPopup
                    | Command::CurveOptions(_)
                    | Command::TransitionOptions(_)
                    | Command::AudioRangeRates
                    | Command::BoundaryModes
                    | Command::AuditionModes
                    | Command::NoteBatchDivisions
                    | Command::Application(ApplicationCommand::LanguageMenu)
                    | Command::Menu(Menu::PartBand(..))
                    | Command::Menu(Menu::BandPatch)
                    | Command::Menu(Menu::DlsInstruments | Menu::DlsRates | Menu::DlsWaves)
                    | Command::DlsCollections
            ) {
                let mut arrow = control.bounds;
                arrow.x0 = arrow.x1 - 16.0;
                label_rect.x1 = arrow.x0;
                classic::drop_arrow(marks, arrow, offset, color);
            }
            let size = if matches!(control.command, Command::CycleVerticalRuler(_)) {
                10.0
            } else {
                13.0
            };
            self.label_fit_at_size(
                marks,
                &control.label,
                label_rect,
                color,
                size,
                matches!(control.command, Command::Timed(TimedCommand::Edit(_)))
                    || matches!(control.widget, Widget::MessageRow(_)),
            );
        }
        if matches!(control.command, Command::Submenu(_)) {
            classic::submenu_arrow(marks, control.bounds, color);
        }
        self.controls.push(control);
    }

    pub(super) fn paint_classic_combo(
        &mut self,
        marks: &mut Vec<Mark>,
        mut control: Control,
    ) {
        let bounds = control.bounds;
        let enabled = control.enabled;
        let arrow = Rect::new(
            bounds.x1 - 21.0,
            bounds.y0 + 1.0,
            bounds.x1 - 1.0,
            bounds.y1 - 1.0,
        );
        let pressed = self.pressed == Some(control.command) && arrow.contains(self.pointer);
        classic::sunken(marks, bounds, if enabled { WHITE } else { classic::PANEL });
        control.widget = Widget::Menu;
        self.control(marks, control);
        let (offset, color) = classic::button(
            marks,
            arrow,
            State {
                enabled,
                pressed,
                ..State::default()
            },
        );
        classic::drop_arrow(marks, arrow, offset, color);
    }

    fn paint_toolbar(&mut self, marks: &mut Vec<Mark>, width: f64) {
        marks.push(Mark::Rect(Rect::new(0.0, 0.0, width, 23.0), WHITE));
        let menus = if self.japanese {
            [
                (Menu::File, "File", 4.0, 63.0),
                (Menu::Edit, "Edit", 68.0, 39.0),
                (Menu::View, "View", 108.0, 42.0),
                (Menu::Window, "Window", 151.0, 80.0),
                (Menu::AddIns, "Add-Ins", 232.0, 68.0),
                (Menu::Help, "Help", 301.0, 52.0),
            ]
        } else {
            [
                (Menu::File, "File", 4.0, 36.0),
                (Menu::Edit, "Edit", 41.0, 39.0),
                (Menu::View, "View", 81.0, 42.0),
                (Menu::Window, "Window", 124.0, 67.0),
                (Menu::AddIns, "Add-Ins", 191.0, 68.0),
                (Menu::Help, "Help", 259.0, 52.0),
            ]
        };
        for (menu, label, x, w) in menus {
            let mut control = Control::new(
                Command::Menu(menu),
                Rect::new(x, 2.0, x + w, 22.0),
                self.application_text(label),
            );
            control.widget = Widget::Menu;
            control.selected = self.menu.is_some_and(|(current, _)| current == menu);
            self.control(marks, control);
        }
        classic::raised(marks, Rect::new(0.0, 23.0, width, 52.0), classic::PANEL);
        classic::raised(marks, Rect::new(0.0, 52.0, width, 80.0), classic::PANEL);
        for (index, label) in BUTTONS.iter().enumerate() {
            self.control(
                marks,
                Control::new(
                    Command::Button(index),
                    self.sections.buttons[index],
                    self.application_text(label),
                )
                .enabled(self.button_enabled(index)),
            );
        }
        if width >= 900.0 {
            self.control(
                marks,
                Control::new(
                    Command::Application(ApplicationCommand::Open),
                    Rect::new(850.0, 26.0, 892.0, 48.0),
                    "",
                ),
            );
        }
        let mut transport = Control::new(
            Command::Menu(Menu::Transport),
            self.sections.transport,
            self.workspace.name(self.workspace.primary),
        )
        .enabled(self.workspace.documents.iter().any(|doc| doc.segment));
        if transport.label.is_empty() {
            transport.label = "(None)".into();
        }
        let combo = transport.bounds;
        let arrow = Rect::new(
            combo.x1 - 21.0,
            combo.y0 + 1.0,
            combo.x1 - 1.0,
            combo.y1 - 1.0,
        );
        transport.bounds = Rect::new(combo.x0, combo.y0, arrow.x0, combo.y1);
        classic::sunken(marks, combo, WHITE);
        transport.widget = Widget::Menu;
        self.control(marks, transport);
        self.control(
            marks,
            Control::new(Command::Menu(Menu::Transport), arrow, "▾")
                .enabled(self.workspace.documents.iter().any(|doc| doc.segment)),
        );
        let snap = self.active_window().map_or(SnapMode::Grid, |win| win.snap);
        self.control(
            marks,
            Control::new(
                Command::Menu(Menu::Snap),
                Rect::new(454.0, 54.0, 565.0, 76.0),
                format!("Snap: {}", snap.label()),
            )
            .enabled(self.active_window().and_then(|win| win.part()).is_some()),
        );
        self.control(
            marks,
            Control::new(
                Command::PlayCursor,
                Rect::new(255.0, 54.0, 316.0, 76.0),
                if self.playing { "Boundary" } else { "Cursor" },
            )
            .enabled(self.workspace.primary.is_some()),
        );
        for (boundary, label, x) in [
            (StopBoundary::Beat, "Beat", 569.0),
            (StopBoundary::Measure, "Bar", 614.0),
        ] {
            let mut button = Control::new(
                Command::StopBoundary(boundary),
                Rect::new(x, 54.0, x + 42.0, 76.0),
                label,
            )
            .enabled(self.playing);
            button.selected = self.pending_stop == Some(boundary);
            self.control(marks, button);
        }
        let variation_label = if self.wave_variation == 0 {
            if self.application.vertical {
                "Auto"
            } else {
                "Wave: Auto"
            }
            .to_owned()
        } else {
            if self.application.vertical {
                format!("Var. {}", self.wave_variation)
            } else {
                format!("Wave: {}", self.wave_variation)
            }
        };
        self.control(
            marks,
            Control::new(
                Command::Menu(Menu::WaveVariations),
                Rect::new(
                    591.0,
                    26.0,
                    if self.application.vertical {
                        663.0
                    } else {
                        686.0
                    },
                    48.0,
                ),
                variation_label,
            )
            .enabled(self.workspace.primary.is_some() && self.transitions.is_empty()),
        );
        let mut follow = Control::new(
            Command::FollowTransport,
            Rect::new(662.0, 54.0, 746.0, 76.0),
            "Play Cursor",
        )
        .enabled(self.workspace.primary.is_some());
        follow.selected = !self.workspace.hold_edit_cursor;
        self.control(marks, follow);
        self.control(
            marks,
            Control::new(
                Command::ShowTransition,
                Rect::new(750.0, 54.0, 847.0, 76.0),
                "Transition…",
            )
            .enabled(
                self.playing
                    && self.midi_recording.is_none()
                    && self
                        .workspace
                        .documents
                        .iter()
                        .filter(|doc| doc.segment)
                        .count()
                        > 1,
            ),
        );
        self.control(
            marks,
            Control::new(
                Command::RecordMidi,
                Rect::new(850.0, 54.0, 896.0, 76.0),
                if self.midi_recording.is_some() {
                    "Stop Rec"
                } else {
                    "Rec"
                },
            )
            .enabled(self.can_record_midi()),
        );
        if self.application.vertical {
            let mut toggle = Control::new(
                Command::ToggleVertical,
                Rect::new(667.0, 26.0, 728.0, 48.0),
                self.application_text("Vertical"),
            )
            .enabled(self.active_window().is_some());
            toggle.selected = self.vertical_active();
            self.control(marks, toggle);
            let page_turn = self
                .active_window()
                .and_then(|win| win.vertical)
                .is_some_and(|view| view.page_turn);
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::VerticalPlayback),
                    Rect::new(731.0, 26.0, 849.0, 48.0),
                    self.application_text(vertical::playback_label(page_turn)),
                )
                .enabled(self.vertical_active()),
            );
        } else {
            self.control(
                marks,
                Control::new(Command::Panic, Rect::new(693.0, 26.0, 748.0, 48.0), "Panic")
                    .enabled(self.playing || self.has_secondaries()),
            );
        }
        for (command, label, x, width) in [
            (Command::ShowProperties, "Properties", 257.0, 80.0),
            (
                Command::Arrange(Arrangement::Cascade),
                "Cascade",
                340.0,
                67.0,
            ),
            (
                Command::Arrange(Arrangement::Horizontal),
                "Tile H",
                410.0,
                61.0,
            ),
            (
                Command::Arrange(Arrangement::Vertical),
                "Tile V",
                474.0,
                61.0,
            ),
            (Command::Zoom(Zoom::In), "+", 538.0, 23.0),
            (Command::Zoom(Zoom::Out), "−", 564.0, 23.0),
        ] {
            self.control(
                marks,
                Control::new(command, Rect::new(x, 26.0, x + width, 48.0), label)
                    .enabled(self.has_document),
            );
        }
        if self
            .active_window()
            .is_some_and(|win| !win.pattern_tracks.is_empty())
            && (!self.application.vertical || width >= 1000.0)
            && let Some(id) = self.workspace.active
        {
            let x = if self.application.vertical {
                894.0
            } else {
                691.0
            };
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::EmbeddedPatterns(id)),
                    Rect::new(x, 26.0, x + 95.0, 48.0),
                    "Patterns…",
                ),
            );
        }
        if self.workspace.secondary_visible && !self.workspace.secondary_floating {
            self.paint_secondaries(marks);
        }
        if self.workspace.capture_visible {
            self.paint_captures(marks, width);
        }
        if self.workspace.transport_options_visible {
            let top = 80.0 + 28.0 * (self.secondary_docked_rows()
                + usize::from(self.workspace.capture_visible)) as f64;
            classic::raised(marks, Rect::new(0.0, top, width, top + 28.0), classic::PANEL);
            let bounds = Rect::new(5.0, top + 3.0, 264.0, top + 25.0);
            self.paint_classic_combo(
                marks,
                Control::new(Command::Menu(Menu::DefaultAudioPath), bounds, self.default_audio_path_label())
                    .enabled(self.workspace.project_name.is_some()),
            );
        }
    }

    fn paint_captures(&mut self, marks: &mut Vec<Mark>, width: f64) {
        let top = 81.0 + self.secondary_docked_rows() as f64 * 28.0;
        let span = ((width - 10.0) / 2.0).min(418.0);
        for kind in CaptureKind::ALL {
            let x = 5.0 + kind as usize as f64 * span;
            let rect = |left, right| Rect::new(x + left, top, x + right, top + 22.0);
            let take = &self.captures[kind as usize];
            let phase = take.phase;
            let idle = phase == CapturePhase::Idle;
            let has_destination = take.destination.is_some();
            let name = take
                .destination
                .as_ref()
                .and_then(|path| path.file_name())
                .map_or_else(
                    || format!("{}…", kind.name()),
                    |name| name.to_string_lossy().into_owned(),
                );
            let browse = (span - 203.0).max(46.0);
            self.control(
                marks,
                Control::new(Command::ChooseCapture(kind), rect(0.0, browse), name).enabled(idle),
            );
            let mut control = Control::new(
                Command::ToggleCapture(kind),
                rect(browse + 3.0, span - 57.0),
                kind.action(phase),
            )
            .enabled(
                has_destination
                    && phase != CapturePhase::Finalizing
                    && (!idle
                        || kind == CaptureKind::Wave
                        || (!self.playing && !self.has_secondaries())),
            );
            control.selected = !idle;
            self.control(marks, control);
            self.control(
                marks,
                Control::new(
                    Command::CancelCapture(kind),
                    rect(span - 54.0, span - 3.0),
                    "Cancel",
                )
                .enabled(!idle),
            );
        }
    }

    pub(super) fn paint_secondaries(&mut self, marks: &mut Vec<Mark>) {
        if let Some(frame) = self.secondary_surface {
            self.controls
                .retain(|control| !frame.contains(control.bounds.center()));
            classic::raised(marks, frame, FACE);
            let caption = Rect::new(
                frame.x0 + 3.0,
                frame.y0 + 3.0,
                frame.x1 - 3.0,
                frame.y0 + 23.0,
            );
            classic::title(marks, caption, true);
            self.label_fit(
                marks,
                "Secondary Segment Toolbar",
                Rect::new(
                    caption.x0 + 5.0,
                    caption.y0 + 1.0,
                    caption.x1 - 22.0,
                    caption.y1,
                ),
                WHITE,
            );
            self.control(
                marks,
                Control::new(
                    Command::DockSecondaries,
                    Rect::new(
                        caption.x1 - 19.0,
                        caption.y0 + 2.0,
                        caption.x1 - 2.0,
                        caption.y1 - 1.0,
                    ),
                    "×",
                ),
            );
        }
        let strip = self.secondary_strip_bounds();
        self.scroll_secondaries(0);
        let visible = self.secondary_visible_rows();
        let count = self.workspace.secondary_count();
        let span = ((strip.width() - 132.0) / visible as f64).min(285.0);
        self.control(
            marks,
            Control::new(
                Command::SecondaryCount,
                Rect::new(strip.x0, strip.y0, strip.x0 + 52.0, strip.y0 + 22.0),
                count.to_string(),
            ),
        );
        self.control(
            marks,
            Control::new(
                Command::FloatSecondaries,
                Rect::new(strip.x0 + 55.0, strip.y0, strip.x0 + 126.0, strip.y0 + 22.0),
                if self.workspace.secondary_floating {
                    "Dock"
                } else {
                    "Float"
                },
            ),
        );
        let show_boundary = span >= 254.0;
        for (index, slot) in (self.secondary_scroll..count).take(visible).enumerate() {
            let x = strip.x0 + 132.0 + index as f64 * span;
            let controls = |left, right| Rect::new(x + left, strip.y0, x + right, strip.y0 + 22.0);
            let row = self.workspace.secondary_row(slot);
            let target = row.target;
            let choice = row.options.boundary;
            let active = self.secondary_activity(slot);
            let engaged = active.token != 0;
            self.control(
                marks,
                Control::new(
                    Command::SecondaryAudition(slot),
                    controls(0.0, 24.0),
                    (slot + 1).to_string(),
                ),
            );
            let mut play = Control::new(Command::PlaySecondary(slot), controls(26.0, 45.0), "▶")
                .enabled(
                    target.is_some_and(|id| self.workspace.document(id).is_some())
                        && !engaged
                        && self.secondary_rows_playing.contains(&None),
                );
            play.selected = engaged;
            self.control(marks, play);
            let mut stop = Control::new(Command::StopSecondary(slot), controls(47.0, 66.0), "■")
                .enabled(engaged);
            stop.selected = active.stopping;
            self.control(marks, stop);
            let label = if let Some(id) = target {
                let name = self.workspace.name(Some(id));
                row.motif
                    .as_ref()
                    .map_or_else(|| name.into(), |motif| format!("{name}: {motif}"))
            } else {
                "(None)".into()
            };
            let target_end = span - if show_boundary { 94.0 } else { 4.0 };
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::SecondaryTarget(slot)),
                    controls(68.0, target_end),
                    label,
                )
                .enabled(!engaged),
            );
            if show_boundary {
                self.control(
                    marks,
                    Control::new(
                        Command::Menu(Menu::SecondaryBoundary(slot)),
                        controls(target_end + 2.0, span - 4.0),
                        choice.label(),
                    )
                    .enabled(!engaged),
                );
            }
        }
        let bar = self.secondary_scrollbar();
        if bar.maximum > 0.0 {
            bar.paint(marks, self.secondary_scroll_drag.map(|_| bar.thumb));
            self.controls.push(Control::new(
                Command::ScrollSecondaries(-1),
                bar.left,
                "Previous Secondary slot",
            ));
            self.controls.push(Control::new(
                Command::ScrollSecondaries(1),
                bar.right,
                "Next Secondary slot",
            ));
        }
    }

    fn paint_tree(&mut self, marks: &mut Vec<Mark>) {
        let tree = self.sections.tree;
        classic::sunken(marks, tree, WHITE);
        let Some(name) = self.workspace.project_name.as_ref() else {
            return;
        };
        let sign = if self.workspace.tree_expanded {
            "−"
        } else {
            "+"
        };
        let name = format!(
            "{sign}  {name}{}",
            if self.session.project_dirty() {
                " *"
            } else {
                ""
            }
        );
        self.control(
            marks,
            Control::new(
                Command::ToggleTree,
                Rect::new(tree.x0 + 3.0, tree.y0 + 3.0, tree.x1 - 3.0, tree.y0 + 23.0),
                name,
            )
            .row(false),
        );
        if !self.workspace.tree_expanded {
            return;
        }
        let visible = ((tree.height() - 26.0) / 19.0).floor().max(0.0) as usize;
        let total = self.workspace.documents.len() + self.workspace.unavailable.len();
        self.workspace.tree_scroll = self
            .workspace
            .tree_scroll
            .min(total.saturating_sub(visible));
        let entries: Vec<_> = self
            .workspace
            .documents
            .iter()
            .map(|doc| {
                let name = format!("{}{}", doc.label(), if doc.dirty { " *" } else { "" });
                (
                    Command::SelectTree(doc.id),
                    name,
                    doc.segment
                        || matches!(
                            doc.kind,
                            DocumentKind::Dls
                                | DocumentKind::Wave
                                | DocumentKind::Style
                                | DocumentKind::ChordMap
                                | DocumentKind::Script
                                | DocumentKind::Container
                                | DocumentKind::ToolGraph
                                | DocumentKind::AudioPath
                        ),
                    self.workspace.tree == Some(doc.id),
                )
            })
            .chain(self.workspace.unavailable.iter().map(|row| {
                (
                    Command::RetryReference(row.reference),
                    format!("{} (Unavailable)", row.path),
                    true,
                    false,
                )
            }))
            .skip(self.workspace.tree_scroll)
            .take(visible)
            .collect();
        for (row, (command, name, enabled, selected)) in entries.into_iter().enumerate() {
            let y = tree.y0 + 23.0 + row as f64 * 19.0;
            let guide = tree.x0 + 12.0;
            marks.push(Mark::Rect(
                Rect::new(guide, y, guide + 1.0, y + 19.0),
                classic::SHADOW,
            ));
            marks.push(Mark::Rect(
                Rect::new(guide, y + 10.0, guide + 9.0, y + 11.0),
                classic::SHADOW,
            ));
            self.control(
                marks,
                Control::new(
                    command,
                    Rect::new(guide + 9.0, y, tree.x1 - 4.0, y + 18.0),
                    name,
                )
                .row(selected)
                .enabled(enabled),
            );
        }
    }

    fn paint_document(&mut self, marks: &mut Vec<Mark>, id: DocumentId, frame: Rect) {
        let active = self.workspace.active == Some(id);
        let Some(win) = self.workspace.window(id) else {
            return;
        };
        let mode = win.mode;
        let start = if active {
            self.start_tick
        } else {
            win.start_tick
        };
        let zoom = if active {
            self.pixels_per_beat
        } else {
            win.pixels_per_beat
        };
        let cursor = if active { self.cursor } else { win.cursor };
        let length = win.length;
        let title = format!(
            "Segment: {}{}",
            self.workspace.name(Some(id)),
            if self.workspace.document(id).is_some_and(|doc| doc.dirty) {
                " *"
            } else {
                ""
            }
        );
        self.controls.retain(|control| match control.command {
            Command::Window(_)
            | Command::Close(_)
            | Command::Maximize(_)
            | Command::Minimize(_)
            | Command::OpenTempo(..)
            | Command::OpenMeter(..)
            | Command::SelectPart(..)
            | Command::ToggleCc(_)
            | Command::TogglePart(..)
            | Command::BandEvent(..)
            | Command::Harmony(HarmonyCommand::Lane(..) | HarmonyCommand::Edit(..))
            | Command::Timed(TimedCommand::Lane(..) | TimedCommand::Edit(..))
            | Command::WaveTrack(WaveTrackCommand::Lane(..) | WaveTrackCommand::Select(..))
            | Command::ZoomKeyboard(..)
            | Command::Menu(Menu::Parts(_) | Menu::PartBand(..)) => {
                !frame.contains(control.bounds.center())
            }
            _ => true,
        });
        classic::raised(marks, frame, FACE);
        let caption = Rect::new(
            frame.x0 + 3.0,
            frame.y0 + 3.0,
            frame.x1 - 3.0,
            frame.y0 + 24.0,
        );
        classic::title(
            marks,
            caption,
            active && self.band_child.is_none() && self.media_document().is_none(),
        );
        let mut label = Control::new(
            Command::Window(id),
            Rect::new(
                caption.x0,
                caption.y0,
                caption.x1
                    - if mode == WindowMode::Minimized {
                        41.0
                    } else {
                        60.0
                    },
                caption.y1,
            ),
            title,
        );
        label.widget = Widget::Caption;
        self.control(marks, label);
        for (offset, command, label) in [
            (0, Command::Close(id), "×"),
            (
                1,
                Command::Maximize(id),
                if mode == WindowMode::Maximized {
                    "▣"
                } else {
                    "□"
                },
            ),
            (2, Command::Minimize(id), "−"),
        ] {
            let right = caption.x1 - 3.0 - f64::from(offset) * 19.0;
            if mode == WindowMode::Minimized && offset == 2 {
                continue;
            }
            self.control(
                marks,
                Control::new(
                    command,
                    Rect::new(right - 17.0, caption.y0 + 2.0, right, caption.y1 - 2.0),
                    label,
                ),
            );
        }
        if mode == WindowMode::Minimized {
            return;
        }
        match self.paint_vertical(marks, id, frame, active) {
            Ok(true) => return,
            Ok(false) => {}
            Err(error) => {
                self.status = error;
                return;
            }
        }
        let base = workspace::timeline(frame);
        let Some(win) = self.workspace.window(id) else {
            return;
        };
        let lane = win.timeline(frame);
        let ruler = Rect::new(base.x0, base.y0 - 22.0, lane.x1, base.y0);
        let keys = Rect::new(frame.x0 + 4.0, lane.y0, lane.x0, lane.y1);
        let tempo_rows = win
            .tempo_rows(frame)
            .map(|(header, rect)| {
                let events = win
                    .tempo
                    .iter()
                    .copied()
                    .filter(|event| event.track == header.track && event.index >= 0)
                    .collect::<Vec<_>>();
                (header, rect, events)
            })
            .collect::<Vec<_>>();
        let meter_rows = win
            .meter_rows(frame)
            .map(|(header, rect)| {
                let events = win
                    .meter
                    .iter()
                    .copied()
                    .filter(|event| event.track == header.track && event.index >= 0)
                    .collect::<Vec<_>>();
                (header, rect, events)
            })
            .collect::<Vec<_>>();
        let parts = win.parts.len();
        let part = win.part();
        let top = win.top_pitch(lane);
        let key_height = win.key_height();
        let keyboard_zoom = [win.can_zoom_pitch(true), win.can_zoom_pitch(false)];
        let band_rows: Vec<_> = win
            .band_rows(frame)
            .map(|(track, row)| {
                (
                    row,
                    win.bands
                        .iter()
                        .filter(|event| event.address.track == track)
                        .map(|event| (event.address, event.physical, event.name.clone()))
                        .collect::<Vec<_>>(),
                )
            })
            .collect();
        let timed_rows = win.timed_rows(frame);
        let timed_events = win.timed.clone();
        let harmony_rows = win.harmony_rows(frame);
        let harmony_events = win.harmony_events.clone();
        let wave_rows = win.wave_rows(frame);
        let wave_events = win.wave_events.clone();
        let selected_wave = win.selected_wave;
        let selected_wave_part = win.selected_wave_part;
        let part_band = part.filter(|_| !win.bands.is_empty()).map(|part| {
            let instrument = win
                .active_band(part, self.band_cursor(id))
                .and_then(|event| {
                    event
                        .instruments
                        .iter()
                        .find(|i| i.pchannel == part.channel)
                });
            instrument.map_or_else(|| "No Instrument".into(), |i| i.name.clone())
        });
        let part_rows: Vec<_> = win
            .part_rows(frame)
            .into_iter()
            .map(|row| {
                let notes = win
                    .notes
                    .iter()
                    .copied()
                    .filter(|note| (note.track, note.channel) == (row.part.track, row.part.channel))
                    .collect::<Vec<_>>();
                let scale = row.roll.map(|roll| {
                    (
                        win.part_top_pitch(row.part, roll),
                        win.part_key_height(row.part),
                    )
                });
                (row, notes, scale)
            })
            .collect();
        let pitch_bar = win.pitch_bar(lane);
        let cc = win.cc_layout(frame).map(|layout| {
            let label = if win.controllers.is_empty() {
                "No CC Tracks".into()
            } else {
                win.controllers
                    .iter()
                    .map(|controller| controller.label())
                    .collect::<Vec<_>>()
                    .join(", ")
            };
            (
                layout.summary,
                layout.split,
                label,
                layout.rows().collect::<Vec<_>>(),
                win.curves.clone(),
            )
        });
        classic::sunken(marks, lane, WHITE);
        classic::raised(marks, ruler, classic::PANEL);
        classic::sunken(marks, keys, [255, 255, 235]);
        for rect in tempo_rows
            .iter()
            .map(|(_, rect, _)| rect)
            .chain(meter_rows.iter().map(|(_, rect, _)| rect))
        {
            classic::sunken(
                marks,
                Rect::new(base.x0, rect.y0, rect.x1, rect.y1),
                [255, 255, 226],
            );
            classic::raised(
                marks,
                Rect::new(rect.x0, rect.y0, base.x0, rect.y1),
                classic::PANEL,
            );
        }
        let mut names = Vec::new();
        for row in 0..((lane.height() / key_height)
            .ceil()
            .clamp(0.0, f64::from(top) + 1.0) as u8)
        {
            let y = lane.y0 + f64::from(row) * key_height;
            let pitch = top.saturating_sub(row);
            if pitch % 12 == 0 && y + key_height <= lane.y1 {
                names.push((y, format!("C{}", pitch / 12)));
            }
            if matches!(pitch % 12, 1 | 3 | 6 | 8 | 10) {
                marks.push(Mark::Rect(
                    Rect::new(
                        keys.x0 + 2.0,
                        y,
                        keys.x1 - 9.0,
                        (y + key_height - 1.0).min(lane.y1),
                    ),
                    INK,
                ));
                marks.push(Mark::Rect(
                    Rect::new(
                        lane.x0 + 1.0,
                        y,
                        lane.x1 - 1.0,
                        (y + key_height - 1.0).min(lane.y1),
                    ),
                    [232, 232, 232],
                ));
            }
            if active && self.pressed_key == Some(pitch) {
                classic::sunken(
                    marks,
                    Rect::new(
                        keys.x0 + 2.0,
                        y,
                        keys.x1 - 2.0,
                        (y + key_height).min(lane.y1),
                    ),
                    [157, 191, 231],
                );
            }
            marks.push(Mark::Rect(
                Rect::new(lane.x0 + 1.0, y, lane.x1 - 1.0, (y + 1.0).min(lane.y1)),
                [195, 195, 195],
            ));
        }
        let position = |tick: i64| lane.x0 + (tick as f64 - start) * zoom / QUARTER as f64;
        let ticks_per_pt = QUARTER as f64 / zoom;
        let begin = start.ceil() as i64;
        let end =
            ((start + lane.width() * ticks_per_pt).ceil() as i64).clamp(begin, i64::from(i32::MAX));
        let mut lines =
            vec![crate::bridge::GridLine::default(); 4 + (lane.width() / 2.0).ceil() as usize];
        let grid_count = self
            .session
            .grid_lines(
                id,
                part.map(|part| part.track),
                begin,
                end,
                (2.0 * ticks_per_pt).ceil() as i64,
                &mut lines,
            )
            .unwrap_or_default();
        let lines = &lines[..grid_count];
        for line in lines {
            let x = position(line.tick);
            let color = match line.level {
                2 => INK,
                1 => [115, 115, 187],
                _ => [208, 208, 253],
            };
            marks.push(Mark::Rect(
                Rect::new(x, ruler.y0 + 1.0, x + 1.0, lane.y1),
                color,
            ));
        }
        for note in win.part_notes() {
            let preview = self
                .drag
                .as_ref()
                .filter(|_| active)
                .and_then(|drag| drag.preview.iter().find(|item| item.index == note.index));
            let display = preview.unwrap_or(note);
            let rect = workspace::note_bounds(
                lane,
                top,
                key_height,
                display.pitch,
                position(display.tick),
                position(display.tick.saturating_add(display.length)),
            );
            if !rect.is_zero_area() {
                marks.push(Mark::Rect(
                    rect,
                    if preview.is_some() || win.selected_notes.contains(&note.index) {
                        [190, 25, 25]
                    } else {
                        [30, 44, 200]
                    },
                ));
            }
        }
        if active && let Some(selection) = self.marquee_rect() {
            classic::focus(marks, selection, INK);
        }
        for (y, label) in names {
            self.label_fit(
                marks,
                &label,
                Rect::new(keys.x0 + 4.0, y - 1.0, keys.x1, y + key_height),
                INK,
            );
        }
        for (header, rect, events) in tempo_rows {
            self.label_fit(
                marks,
                "Tempo",
                Rect::new(rect.x0 + 4.0, rect.y0 + 2.0, base.x0, rect.y1),
                INK,
            );
            for event in events {
                let x = position(event.time);
                if x < base.x0 || x >= rect.x1 {
                    continue;
                }
                let occupied = Rect::new(x, rect.y0 + 1.0, (x + 49.0).min(rect.x1), rect.y1 - 1.0);
                self.control(
                    marks,
                    Control::new(
                        Command::OpenTempo(id, header.track, event.index),
                        occupied,
                        format!("{:.2}", event.bpm),
                    )
                    .row(false),
                );
            }
        }
        for (header, rect, events) in meter_rows {
            self.label_fit(
                marks,
                "TimeSig",
                Rect::new(rect.x0 + 4.0, rect.y0 + 2.0, base.x0, rect.y1),
                INK,
            );
            for event in events {
                let x = position(event.time);
                if x < base.x0 || x >= rect.x1 {
                    continue;
                }
                let occupied = Rect::new(x, rect.y0 + 1.0, (x + 49.0).min(rect.x1), rect.y1 - 1.0);
                self.control(
                    marks,
                    Control::new(
                        Command::OpenMeter(id, header.track, event.index),
                        occupied,
                        format!("{}/{}", event.beats, event.denominator),
                    )
                    .row(false),
                );
            }
        }
        for line in lines.iter().filter(|line| line.level == 2) {
            let x = position(line.tick);
            self.label_fit(
                marks,
                &line.measure.to_string(),
                Rect::new(x + 3.0, ruler.y0 + 2.0, lane.x1, ruler.y1),
                INK,
            );
        }
        let playhead = if !self.workspace.hold_edit_cursor
            && self.playing
            && self.workspace.sounding == Some(id)
        {
            self.playhead
        } else {
            cursor
        };
        let x = position(playhead);
        if x >= lane.x0 && x < lane.x1 {
            marks.push(Mark::Rect(
                Rect::new(x, ruler.y0, x + 1.0, lane.y1),
                [210, 25, 25],
            ));
        }
        let scrollbar = ScrollBar::new(
            Rect::new(lane.x0, base.y1, lane.x1, base.y1 + 16.0),
            start,
            length as f64,
            lane.width() * QUARTER as f64 / zoom,
        );
        let pressed = (active && self.scroll_drag.is_some()).then_some(scrollbar.thumb);
        scrollbar.paint(marks, pressed);
        if part.is_some() && lane.height() > 0.0 {
            let pressed = if active && self.pitch_drag.is_some() {
                Some(pitch_bar.thumb)
            } else if active {
                self.pitch_button
                    .map(|up| if up { pitch_bar.left } else { pitch_bar.right })
            } else {
                None
            };
            pitch_bar.paint(marks, pressed);
        }
        if let Some((summary, split, label, rows, curves)) = cc {
            classic::raised(marks, summary, classic::PANEL);
            let region = Rect::new(summary.x0, summary.y0, split, summary.y1);
            let has_controllers = label != "No CC Tracks";
            self.control(
                marks,
                Control::new(
                    Command::ToggleCc(id),
                    region,
                    if rows.is_empty() { "CC +" } else { "CC −" },
                )
                .enabled(has_controllers),
            );
            self.label_fit(
                marks,
                &label,
                Rect::new(split + 4.0, summary.y0 + 2.0, summary.x1, summary.y1),
                INK,
            );
            for (controller, row) in rows {
                let graph = Rect::new(split, row.y0, row.x1, row.y1);
                classic::sunken(
                    marks,
                    graph,
                    if self.armed_curve == Some(controller) && active {
                        [255, 255, 218]
                    } else {
                        WHITE
                    },
                );
                classic::raised(
                    marks,
                    Rect::new(row.x0, row.y0, split, row.y1),
                    classic::PANEL,
                );
                let label = if controller.kind == 4 && controller.data == 11 {
                    "Expr".into()
                } else {
                    controller.label()
                };
                self.label_fit(
                    marks,
                    &label,
                    Rect::new(row.x0 + 4.0, row.y0 + 2.0, split, row.y1),
                    INK,
                );
                let center = super::controllers::curve_y(controller, row, 0.0);
                if (row.y0..row.y1).contains(&center) {
                    marks.push(Mark::Rect(
                        Rect::new(split, center, row.x1, center + 1.0),
                        [120, 120, 155],
                    ));
                }
                for line in lines.iter().filter(|line| line.level > 0) {
                    let x = position(line.tick);
                    marks.push(Mark::Rect(
                        Rect::new(x, row.y0 + 1.0, x + 1.0, row.y1 - 1.0),
                        [208, 208, 225],
                    ));
                }
                let preview = self
                    .curve_drag
                    .as_ref()
                    .filter(|_| active)
                    .map(|drag| drag.preview)
                    .filter(|curve| curve.length > 0);
                for curve in curves.iter().copied().chain(preview) {
                    if curve.controller != controller {
                        continue;
                    }
                    let selected = active
                        && (self.selected_curve == Some(curve.index)
                            || preview.is_some_and(|item| {
                                item.tick == curve.tick && item.controller == controller
                            }));
                    Self::paint_cc_curve(marks, graph, curve, &position, selected);
                }
            }
        }
        for (row, notes, scale) in part_rows {
            let selected = part == Some(row.part);
            classic::raised(marks, row.header, classic::PANEL);
            let header = Rect::new(row.header.x0, row.header.y0, base.x0, row.header.y1);
            let mut toggle = Control::new(
                Command::TogglePart(id, row.part),
                header,
                format!(
                    "{} {}",
                    if row.roll.is_some() { "−" } else { "+" },
                    row.part.channel + 1
                ),
            );
            toggle.selected = active && selected;
            self.control(marks, toggle);
            if selected && let Some(instrument) = &part_band {
                self.control(
                    marks,
                    Control::new(
                        Command::Menu(Menu::PartBand(id, row.part)),
                        Rect::new(
                            base.x0 + 2.0,
                            row.header.y0 + 1.0,
                            (base.x0 + 138.0).min(row.header.x1),
                            row.header.y1 - 1.0,
                        ),
                        instrument,
                    ),
                );
            }
            if let Some(roll) = row.roll {
                if !selected && let Some((top, key_height)) = scale {
                    classic::sunken(marks, roll, WHITE);
                    let keyboard = Rect::new(header.x0, roll.y0, roll.x0, roll.y1);
                    classic::sunken(marks, keyboard, [255, 255, 235]);
                    for row in 0..((roll.height() / key_height)
                        .ceil()
                        .min(f64::from(top) + 1.0) as u8)
                    {
                        let y = roll.y0 + f64::from(row) * key_height;
                        let pitch = top - row;
                        if matches!(pitch % 12, 1 | 3 | 6 | 8 | 10) {
                            marks.push(Mark::Rect(
                                Rect::new(
                                    keyboard.x0 + 2.0,
                                    y,
                                    keyboard.x1 - 9.0,
                                    (y + key_height - 1.0).min(roll.y1),
                                ),
                                INK,
                            ));
                        } else if pitch % 12 == 0 {
                            self.label_fit(
                                marks,
                                &format!("C{}", pitch / 12),
                                Rect::new(
                                    keyboard.x0 + 4.0,
                                    y,
                                    keyboard.x1,
                                    (y + key_height).min(roll.y1),
                                ),
                                INK,
                            );
                        }
                        marks.push(Mark::Rect(
                            Rect::new(roll.x0 + 1.0, y, roll.x1 - 1.0, (y + 1.0).min(roll.y1)),
                            [195, 195, 195],
                        ));
                    }
                    for line in lines.iter().filter(|line| line.level > 0) {
                        let x = position(line.tick);
                        marks.push(Mark::Rect(
                            Rect::new(x, roll.y0 + 1.0, x + 1.0, roll.y1),
                            [208, 208, 225],
                        ));
                    }
                    for note in notes {
                        let rect = workspace::note_bounds(
                            roll,
                            top,
                            key_height,
                            note.pitch,
                            position(note.tick),
                            position(note.tick.saturating_add(note.length)),
                        );
                        if !rect.is_zero_area() {
                            marks.push(Mark::Rect(rect, [30, 44, 200]));
                        }
                    }
                }
            } else {
                let preview = Rect::new(base.x0, row.header.y0 + 1.0, lane.x1, row.header.y1 - 1.0);
                for note in notes {
                    let x = position(note.tick);
                    let y =
                        preview.y1 - 3.0 - f64::from(note.pitch) / 128.0 * (preview.height() - 6.0);
                    let rect = Rect::new(
                        x,
                        y,
                        position(note.tick.saturating_add(note.length)).max(x + 2.0),
                        y + 3.0,
                    )
                    .intersect(preview);
                    if !rect.is_zero_area() {
                        marks.push(Mark::Rect(rect, [30, 44, 200]));
                    }
                }
            }
        }
        self.paint_parameters(marks, id, frame, start, zoom);
        for (track, lower, row) in timed_rows {
            let header = Rect::new(row.x0, row.y0, base.x0, row.y1);
            let lane = Rect::new(base.x0, row.y0, row.x1, row.y1);
            let label = if lower { "Enter" } else { track.kind.label() };
            classic::raised(marks, header, classic::PANEL);
            classic::sunken(marks, lane, [255, 255, 231]);
            if let Some(selection) = &self.timed_selection
                && selection.anchor.id == id
                && selection.anchor.track == track
                && let Some((start, end)) = selection.range
            {
                let last = lines
                    .iter()
                    .find(|line| line.level >= 1 && line.tick > end)
                    .map_or(lane.x1, |line| position(line.tick));
                let area =
                    Rect::new(position(start), lane.y0 + 1.0, last, lane.y1 - 1.0).intersect(lane);
                if !area.is_zero_area() {
                    marks.push(Mark::Rect(area, [214, 230, 251]));
                    classic::focus(marks, area, classic::SELECTION);
                }
            }
            self.label_fit_at_size(marks, label, header.inset(-3.0), INK, 13.0, true);
            self.controls.push(Control::new(
                Command::Timed(TimedCommand::Lane(id, track, lower)),
                row,
                format!("{label} Track"),
            ));
            for line in lines.iter().filter(|line| {
                line.level
                    >= if track.kind == TimedKind::Command {
                        2
                    } else {
                        1
                    }
            }) {
                let x = position(line.tick);
                marks.push(Mark::Rect(
                    Rect::new(x, row.y0 + 1.0, x + 1.0, row.y1 - 1.0),
                    classic::SHADOW,
                ));
            }
            if let Some((_, events)) = timed_events
                .iter()
                .find(|(candidate, _)| *candidate == track)
            {
                let ordered = timed_tracks::timed_row_events(events, track.kind, lower);
                let captions = timed_tracks::timed_caption_cells(&ordered).flat_map(
                    |(items, next_anchor)| {
                        let foreground = items.last().map(|event| event.index);
                        items.iter().map(move |&event| (event, foreground, next_anchor))
                    },
                );
                let follows_beat = timed_tracks::follows_beat(track.kind);
                for (event, foreground, next_anchor) in captions {
                    if follows_beat
                        && self
                            .timed_front(id, track, event.anchor, events)
                            .is_some_and(|front| front.index != event.index)
                    {
                        continue;
                    }
                    let bounds = timed_tracks::timed_event_bounds(
                        row, start, zoom, base.x0, event, next_anchor,
                    );
                    if bounds.is_zero_area() {
                        continue;
                    }
                    let command = Command::Timed(TimedCommand::Edit(TimedSpot {
                        id,
                        track,
                        event: event.index,
                        tick: event.time,
                        lower,
                    }));
                    let label = if track.kind == TimedKind::Command {
                        let range = event.fields[2] / 2;
                        let low = event.fields[1].saturating_sub(range);
                        let high = (event.fields[1] + range).min(100);
                        format!(
                            "{} ({}–{}){}",
                            event.text,
                            low,
                            high,
                            if matches!(event.fields[3], 2 | 3) {
                                " [Seq]"
                            } else {
                                ""
                            }
                        )
                    } else if matches!(track.kind, TimedKind::Trigger | TimedKind::Script) {
                        if event.text.is_empty() {
                            event.reference_name.clone()
                        } else if track.kind == TimedKind::Script {
                            event.text.clone()
                        } else {
                            format!("{} / {}", event.reference_name, event.text)
                        }
                    } else {
                        event.text.clone()
                    };
                    let selected = self.timed_selection.as_ref().is_some_and(|selection| {
                        selection.anchor.id == id
                            && selection.anchor.track == track
                            && selection.events.contains(&event.index)
                    });
                    if selected
                        && let Some(drag) = &self.timed_drag
                        && drag.source.id == id
                        && drag.source.track == track
                        && let Some(target) = drag.destination
                    {
                        let target_x = position(event.anchor + target - drag.beat);
                        let target = Rect::from_origin_size(
                            (target_x, bounds.y0),
                            (bounds.width(), bounds.height()),
                        )
                        .intersect(lane);
                        if !target.is_zero_area() {
                            classic::focus(marks, target, classic::SELECTION);
                        }
                    }
                    let control = Control::new(command, bounds, label)
                        .row(selected || self.chrome_focus == Some(command));
                    if follows_beat || foreground == Some(event.index) {
                        self.control(marks, control);
                    } else {
                        self.controls.push(control);
                    }
                }
            }
        }
        for (track, row) in harmony_rows {
            let header = Rect::new(row.x0, row.y0, base.x0, row.y1);
            let lane = Rect::new(base.x0, row.y0, row.x1, row.y1);
            classic::raised(marks, header, classic::PANEL);
            classic::sunken(marks, lane, [255, 255, 231]);
            self.label_fit(marks, track.kind.label(), header.inset(-3.0), INK);
            self.controls.push(Control::new(
                Command::Harmony(HarmonyCommand::Lane(id, track)),
                row,
                format!("{} Track", track.kind.label()),
            ));
            for line in lines.iter().filter(|line| line.level == 2) {
                let x = position(line.tick);
                marks.push(Mark::Rect(
                    Rect::new(x, row.y0 + 1.0, x + 1.0, row.y1 - 1.0),
                    classic::SHADOW,
                ));
            }
            if let Some((_, events)) = harmony_events
                .iter()
                .find(|(candidate, _)| *candidate == track)
            {
                for event in events {
                    let bounds = harmony::harmony_event_bounds(row, start, zoom, base.x0, event);
                    if bounds.is_zero_area() {
                        continue;
                    }
                    let command = Command::Harmony(HarmonyCommand::Edit(HarmonySpot {
                        id,
                        track,
                        event: event.index,
                        tick: event.time,
                    }));
                    self.control(
                        marks,
                        Control::new(command, bounds, event.name())
                            .row(self.chrome_focus == Some(command)),
                    );
                }
            }
        }
        for (part, layer, row) in wave_rows {
            let header = Rect::new(row.x0, row.y0, base.x0, row.y1);
            let wave_lane = Rect::new(base.x0, row.y0, row.x1, row.y1);
            let label = if layer == 0 {
                format!("Wave {}", part.pchannel + 1)
            } else {
                format!("Layer {}", layer + 1)
            };
            let part_selected = active && selected_wave_part == Some(part.address);
            classic::raised(marks, header, if part_selected { classic::SELECTION } else { classic::PANEL });
            classic::sunken(marks, wave_lane, [252, 252, 232]);
            self.label_fit(marks, &label, header.inset(-3.0), if part_selected { WHITE } else { INK });
            self.controls.push(Control::new(
                Command::WaveTrack(WaveTrackCommand::Lane(id, part.address, layer)),
                row,
                format!(
                    "Wave Part PChannel {}, Layer {}",
                    part.pchannel + 1,
                    layer + 1
                ),
            ).row(part_selected));
            for line in lines.iter().filter(|line| line.level > 0) {
                let x = position(line.tick);
                marks.push(Mark::Rect(
                    Rect::new(x, row.y0 + 1.0, x + 1.0, row.y1 - 1.0),
                    classic::SHADOW,
                ));
            }
            for event in wave_events
                .iter()
                .filter(|event| event.address.part == part.address && event.layer == layer
                    && event.variations & part.visible_variations != 0)
            {
                let bounds = wave_track::wave_event_rect(event, wave_lane, start, zoom);
                if bounds.is_zero_area() {
                    continue;
                }
                let name = event.name();
                let label = if name.is_empty() { "Wave" } else { &name };
                self.control(
                    marks,
                    Control::new(
                        Command::WaveTrack(WaveTrackCommand::Select(id, event.address)),
                        bounds,
                        label,
                    )
                    .row(selected_wave == Some(event.address)),
                );
                if selected_wave != Some(event.address) && bounds.width() > 4.0 {
                    let right = bounds.x1 - 2.0;
                    marks.push(Mark::Rect(
                        Rect::new(right, bounds.y0, right + 1.0, bounds.y1),
                        classic::DARK,
                    ));
                }
            }
        }
        if let Some(target) = self.wave_drop_highlight(id) {
            classic::focus(marks, target.inset(-2.0), INK);
        }
        for (row, events) in band_rows {
            let grid = Rect::new(base.x0, row.y0, row.x1, row.y1);
            classic::sunken(marks, grid, [255, 255, 226]);
            classic::raised(
                marks,
                Rect::new(row.x0, row.y0, base.x0, row.y1),
                classic::PANEL,
            );
            self.label(marks, "Bands", row.x0 + 3.0, row.y0 + 2.0);
            for line in lines.iter().filter(|line| line.level > 0) {
                let x = position(line.tick);
                marks.push(Mark::Rect(
                    Rect::new(x, grid.y0 + 1.0, x + 1.0, grid.y1 - 1.0),
                    [182, 182, 211],
                ));
            }
            for (address, physical, name) in events {
                let x = position(physical);
                if !(grid.x0..grid.x1).contains(&x) {
                    continue;
                }
                self.control(
                    marks,
                    Control::new(
                        Command::BandEvent(id, address),
                        Rect::new(x, grid.y0 + 1.0, (x + 94.0).min(grid.x1), grid.y1 - 1.0),
                        name,
                    )
                    .row(false),
                );
            }
        }
        if let Some(part) = part {
            for (index, (zoom, label)) in
                [(Zoom::In, "+"), (Zoom::Out, "−")].into_iter().enumerate()
            {
                let x = ruler.x1 - 38.0 + index as f64 * 19.0;
                self.control(
                    marks,
                    Control::new(
                        Command::ZoomKeyboard(id, zoom),
                        Rect::new(x, ruler.y0 + 2.0, x + 18.0, ruler.y1 - 2.0),
                        label,
                    )
                    .enabled(keyboard_zoom[index]),
                );
            }
            let label = if parts <= 1 && part.channel == 0 {
                "Seq".into()
            } else {
                (part.channel + 1).to_string()
            };
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::Parts(id)),
                    Rect::new(keys.x0, ruler.y0, keys.x1, ruler.y1),
                    label,
                ),
            );
            if let Some(instrument) = part_band
                && parts <= 1
            {
                self.control(
                    marks,
                    Control::new(
                        Command::Menu(Menu::PartBand(id, part)),
                        Rect::new(
                            ruler.x1 - 174.0,
                            ruler.y0 + 2.0,
                            ruler.x1 - 41.0,
                            ruler.y1 - 2.0,
                        ),
                        instrument,
                    ),
                );
            }
        }
    }

    fn paint_cc_curve(
        marks: &mut Vec<Mark>,
        graph: Rect,
        curve: Curve,
        position: impl Fn(i64) -> f64,
        selected: bool,
    ) {
        let x0 = position(curve.tick);
        let x1 = position(curve.tick.saturating_add(curve.length)).max(x0 + 1.0);
        let left = x0.max(graph.x0);
        let right = x1.min(graph.x1);
        if left >= right {
            return;
        }
        let width = x1 - x0;
        let steps = (right - left).ceil().clamp(1.0, 72.0) as u32;
        let mut path = vello_gpu::kurbo::BezPath::new();
        let base =
            super::controllers::curve_y(curve.controller, graph, 0.0).clamp(graph.y0, graph.y1);
        path.move_to((left, base));
        for step in 0..=steps {
            let x = left + (right - left) * f64::from(step) / f64::from(steps);
            let value = super::controllers::curve_value(curve, (x - x0) / width);
            let y = super::controllers::curve_y(curve.controller, graph, value)
                .clamp(graph.y0, graph.y1);
            path.line_to((x, y));
        }
        path.line_to((right, base));
        path.close_path();
        let color = if !curve.supported {
            classic::SHADOW
        } else if selected {
            [184, 31, 31]
        } else {
            [55, 62, 193]
        };
        marks.push(Mark::Path(path, color));
    }

    fn paint_properties(&mut self, marks: &mut Vec<Mark>) {
        if !self.workspace.properties_visible
            || self.workspace.properties_floating
            || self.media_document().is_some()
        {
            return;
        }
        self.paint_properties_at(
            marks,
            self.properties_bounds(),
            self.sections.name,
            &self.window.clone(),
        );
    }

    pub(super) fn paint_properties_at(
        &mut self,
        marks: &mut Vec<Mark>,
        panel: Rect,
        name: Rect,
        window: &Window,
    ) {
        self.controls
            .retain(|control| !panel.contains(control.bounds.center()));
        let curve = self
            .dialog
            .is_none()
            .then(|| self.curve_for_properties())
            .flatten();
        classic::raised(marks, panel, classic::PANEL);
        let caption = Rect::new(
            panel.x0 + 3.0,
            panel.y0 + 3.0,
            panel.x1 - 3.0,
            panel.y0 + 23.0,
        );
        classic::title(marks, caption, self.focus == NAME);
        let title = if let Some(curve) = curve {
            format!("{} Curve Properties", curve.controller.label())
        } else {
            format!(
                "{} Properties",
                self.workspace.name(self.workspace.properties)
            )
        };
        self.label_fit(
            marks,
            &title,
            Rect::new(
                caption.x0 + 4.0,
                caption.y0 + 1.0,
                caption.x1 - 23.0,
                caption.y1,
            ),
            WHITE,
        );
        self.control(
            marks,
            Control::new(
                Command::ShowProperties,
                Rect::new(
                    caption.x1 - 19.0,
                    caption.y0 + 2.0,
                    caption.x1 - 2.0,
                    caption.y1 - 2.0,
                ),
                "×",
            ),
        );
        if let Some(curve) = curve {
            self.paint_curve_properties(marks, panel, curve, window);
            return;
        }
        let enabled = self.workspace.properties.is_some();
        for (index, page) in [
            PropertiesPage::Segment,
            PropertiesPage::Loop,
            PropertiesPage::Info,
            PropertiesPage::Boundary,
        ]
        .into_iter()
        .enumerate()
        {
            let offset = index as f64 * 76.0;
            let text = page.label();
            let command = Command::SelectTab(page);
            let selected = self.workspace.properties_page == page;
            let x = panel.x0 + 7.0 + offset;
            let mut tab = Control::new(
                command,
                Rect::new(x, panel.y0 + 27.0, x + 72.0, panel.y0 + 49.0),
                text,
            )
            .enabled(enabled);
            tab.selected = selected;
            self.control(marks, tab);
        }
        if self.workspace.properties_page == PropertiesPage::Loop {
            if self.dialog.is_none()
                && let Ok(Some((id, values))) = self.loop_values()
            {
                self.paint_loop_properties(marks, panel, window, id, values);
            }
            return;
        }
        if self.workspace.properties_page == PropertiesPage::Boundary {
            if self.dialog.is_none()
                && let Some(id) = self.workspace.properties
                && let Ok(values) = self.session.segment_boundary(id)
            {
                self.paint_boundary_properties(marks, panel, values);
            }
            return;
        }
        self.label(
            marks,
            if self.workspace.properties_page == PropertiesPage::Info {
                "Subject"
            } else {
                "Name"
            },
            panel.x0 + 10.0,
            name.y0 + 3.0,
        );
        if self.dialog.is_some() {
            classic::sunken(marks, name, WHITE);
            return;
        }
        if self.start_field.is_some() {
            classic::sunken(marks, name, WHITE);
            self.label_fit(
                marks,
                self.workspace
                    .name(self.workspace.properties)
                    .to_owned()
                    .as_str(),
                Rect::new(name.x0 + 5.0, name.y0 + 3.0, name.x1 - 5.0, name.y1),
                INK,
            );
        } else {
            self.paint_field(marks, name, enabled, window);
        }
        if self.workspace.properties_page == PropertiesPage::Segment
            && let Some(id) = self.workspace.properties
            && let Ok(timing) = self.session.segment_timing(id, false)
        {
            self.paint_segment_timing(marks, panel, window, timing);
        }
    }

    fn paint_boundary_properties(
        &mut self,
        marks: &mut Vec<Mark>,
        panel: Rect,
        values: crate::bridge::SegmentBoundary,
    ) {
        use super::segment_timing::BOUNDARY_MODES;
        let rect = |x, y, width, height| {
            Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, height))
        };
        for (x, y, width, height, label) in [
            (8.0, 60.0, 312.0, 82.0, "Performance Boundary"),
            (8.0, 153.0, 150.0, 116.0, "Valid Start"),
            (163.0, 153.0, 157.0, 68.0, "Timing"),
            (8.0, 280.0, 312.0, 84.0, "Cut Off"),
        ] {
            classic::sunken(marks, rect(x, y, width, height), classic::PANEL);
            self.label(marks, label, panel.x0 + x + 4.0, panel.y0 + y - 8.0);
        }
        for (command, y, label, selected, enabled) in [
            (
                Command::BoundaryMarker,
                69.0,
                "Start at Next Play Marker",
                values.marker,
                values.marker_editable,
            ),
            (
                Command::BoundaryDefaults,
                94.0,
                "Use Segment Defaults",
                values.use_default,
                false,
            ),
        ] {
            let mut button =
                Control::new(command, rect(14.0, y, 286.0, 19.0), label).enabled(enabled);
            button.widget = Widget::Check;
            button.selected = selected;
            self.control(marks, button);
        }
        let combo = rect(14.0, 118.0, 236.0, 20.0);
        let label = usize::try_from(values.mode)
            .ok()
            .and_then(|index| BOUNDARY_MODES.get(index))
            .map_or_else(
                || format!("Preserved: {}", values.mode_flags),
                |label| (*label).into(),
            );
        self.control(
            marks,
            Control::new(Command::BoundaryModes, combo, label).enabled(values.mode_editable),
        );
        self.label_fit(
            marks,
            if values.align && values.valid_start < 0 {
                "By Boundary (saved)"
            } else {
                "If no enter switchpoints"
            },
            rect(15.0, 165.0, 140.0, 18.0),
            INK,
        );
        for (choice, label) in ["Time", "Grid", "Beat", "Barline"].into_iter().enumerate() {
            let mut radio = Control::new(
                Command::BoundaryValidStart(choice as u8),
                rect(13.0, 184.0 + choice as f64 * 20.0, 140.0, 20.0),
                label,
            )
            .enabled(values.valid_start_editable);
            radio.widget = Widget::Radio;
            radio.selected = values.align && values.valid_start == choice as i32;
            self.control(marks, radio);
        }
        for (choice, label) in [
            "Don't Cut Off",
            "Don't Cut Off Secondary Segs",
            "Cut Off (Regenerate Secondary Segs)",
        ]
        .into_iter()
        .enumerate()
        {
            let mut radio = Control::new(
                Command::BoundaryCutOff(choice as u8),
                rect(13.0, 289.0 + choice as f64 * 22.0, 298.0, 20.0),
                label,
            )
            .enabled(values.cut_off >= 0);
            radio.widget = Widget::Radio;
            radio.selected = values.cut_off == choice as i32;
            self.control(marks, radio);
        }
        for (index, (after, label)) in [(false, "Quick Response"), (true, "After Prepare Time")]
            .into_iter()
            .enumerate()
        {
            let mut radio = Control::new(
                Command::BoundaryTiming(after),
                rect(169.0, 166.0 + index as f64 * 23.0, 149.0, 18.0),
                label,
            );
            radio.widget = Widget::Radio;
            radio.selected = values.after_prepare == after;
            self.control(marks, radio);
        }
        if self.boundary_popup {
            let popup = rect(14.0, 138.0, 236.0, 185.0);
            classic::raised(marks, popup, FACE);
            self.controls
                .retain(|control| !popup.contains(control.bounds.center()));
            for (index, mode) in BOUNDARY_MODES.into_iter().enumerate() {
                let bounds = rect(16.0, 141.0 + index as f64 * 20.0, 232.0, 20.0);
                self.control(
                    marks,
                    Control::new(Command::BoundaryMode(index as u8), bounds, mode)
                        .row(values.mode == index as i32),
                );
            }
        }
    }

    fn paint_segment_timing(
        &mut self,
        marks: &mut Vec<Mark>,
        panel: Rect,
        window: &Window,
        timing: crate::bridge::SegmentTiming,
    ) {
        let rect = |x, y, width, height| {
            Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, height))
        };
        self.label(marks, "Start Time", panel.x0 + 11.0, panel.y0 + 80.0);
        classic::sunken(marks, rect(8.0, 96.0, 313.0, 95.0), classic::PANEL);
        for (field, label) in ["Bar", "Beat", "Grid", "Tick", "Time Sig Group"]
            .into_iter()
            .enumerate()
        {
            let field = field as u8;
            let bounds = Self::start_field_rect(panel, field);
            let (x, y) = if field == 4 {
                (panel.x0 + 15.0, bounds.y0 + 2.0)
            } else {
                (bounds.x0 + 4.0, bounds.y0 - 14.0)
            };
            self.label(marks, label, x, y);
            let mut control = Control::new(
                Command::StartField(field),
                bounds,
                Self::start_field_value(timing, field).to_string(),
            );
            control.widget = Widget::Field;
            self.control(marks, control);
            if self.focus == NAME && self.start_field == Some(field) {
                self.paint_field(marks, bounds, true, window);
            }
            for up in [true, false] {
                let y = bounds.y0 + if up { 0.0 } else { 10.0 };
                self.control(
                    marks,
                    Control::new(
                        Command::StartStep(field, up),
                        Rect::new(bounds.x1, y, bounds.x1 + 13.0, y + 10.0),
                        if up { "Increase" } else { "Decrease" },
                    ),
                );
            }
        }
        for (command, bounds, label, selected, enabled) in [
            (
                Command::ExtendPrimaryMeter,
                rect(13.0, 148.0, 305.0, 20.0),
                "Extend Primary Time Signature",
                timing.extend_primary_meter,
                true,
            ),
            (
                Command::UseEmbeddedAudioPath,
                rect(13.0, 168.0, 306.0, 20.0),
                "Play on new instance of embedded AudioPath",
                timing.new_audio_path_instance,
                timing.has_audio_path,
            ),
        ] {
            let mut control = Control::new(command, bounds, label).enabled(enabled);
            control.widget = Widget::Check;
            control.selected = selected;
            self.control(marks, control);
        }
        self.label(
            marks,
            &format!("Initial Tempo    {:.2}", timing.initial_tempo),
            panel.x0 + 10.0,
            panel.y0 + 205.0,
        );
        let length = if timing.clock_length {
            Self::clock_length_text(timing.length_ms)
        } else {
            format!("{} Bars", timing.measures)
        };
        self.label(marks, "Length", panel.x0 + 177.0, panel.y0 + 205.0);
        self.control(
            marks,
            Control::new(
                Command::OpenSegmentLength,
                rect(230.0, 201.0, 90.0, 22.0),
                length,
            ),
        );
    }

    fn paint_loop_properties(
        &mut self,
        marks: &mut Vec<Mark>,
        panel: Rect,
        window: &Window,
        id: DocumentId,
        values: crate::bridge::SegmentLoop,
    ) {
        use super::loop_properties::{LOOP_CLOCK_START, LOOP_REPEAT};
        let rect = |x, y, width, height| {
            Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, height))
        };
        for (x, width, title) in [
            (8.0, 134.0, "Repeat"),
            (148.0, 174.0, "Clock Time Looping (ms)"),
        ] {
            classic::sunken(marks, rect(x, 58.0, width, 39.0), classic::PANEL);
            self.label(marks, title, panel.x0 + x + 4.0, panel.y0 + 51.0);
        }
        classic::sunken(marks, rect(8.0, 106.0, 314.0, 99.0), classic::PANEL);
        self.label(
            marks,
            "Music Time Looping",
            panel.x0 + 12.0,
            panel.y0 + 99.0,
        );
        for (column, heading) in ["Bar", "Beat", "Grid", "Tick"].into_iter().enumerate() {
            self.label(
                marks,
                heading,
                panel.x0 + 88.0 + column as f64 * 57.0,
                panel.y0 + 113.0,
            );
        }
        for (label, x, y) in [
            ("Loop Start", 16.0, 132.0),
            ("Loop End", 16.0, 157.0),
            ("Start", 168.0, 73.0),
            ("End", 246.0, 73.0),
        ] {
            self.label(marks, label, panel.x0 + x, panel.y0 + y);
        }
        for (command, label, bounds, selected) in [
            (
                Command::LoopInfinite,
                "Infinite",
                rect(77.0, 70.0, 63.0, 20.0),
                values.repeats == u32::MAX,
            ),
            (
                Command::LoopClock,
                "",
                rect(151.0, 70.0, 17.0, 20.0),
                values.clock_enabled,
            ),
        ] {
            let mut checkbox = Control::new(command, bounds, label);
            checkbox.widget = Widget::Check;
            checkbox.selected = selected;
            self.control(marks, checkbox);
        }
        for field in [LOOP_REPEAT, LOOP_CLOCK_START, 10, 0, 1, 2, 3, 4, 5, 6, 7] {
            let bounds = Self::loop_field_rect(panel, field);
            let enabled = Self::loop_field_enabled(values, field);
            let text = self.loop_field_value(id, values, field);
            let mut target =
                Control::new(Command::LoopField(field), bounds, &text).enabled(enabled);
            target.widget = Widget::Field;
            self.control(marks, target);
            if enabled && self.focus == NAME && self.loop_field == Some(field) {
                self.paint_field(marks, bounds, enabled, window);
            }
            if field < LOOP_CLOCK_START {
                for up in [true, false] {
                    let y = bounds.y0 + if up { 0.0 } else { 10.0 };
                    self.control(
                        marks,
                        Control::new(
                            Command::LoopStep(field, up),
                            Rect::new(bounds.x1, y, bounds.x1 + 13.0, y + 10.0),
                            if up { "Increase" } else { "Decrease" },
                        )
                        .enabled(enabled),
                    );
                }
            }
        }
        self.control(
            marks,
            Control::new(
                Command::LoopReset,
                rect(78.0, 181.0, 224.0, 20.0),
                "Reset Loop to Entire Segment",
            )
            .enabled(values.repeats > 0),
        );
    }

    fn paint_curve_properties(
        &mut self,
        marks: &mut Vec<Mark>,
        panel: Rect,
        curve: Curve,
        window: &Window,
    ) {
        use super::controllers::CURVE_SHAPES;
        let rect = |x, y, width, height| {
            Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, height))
        };
        for (x, label, reset) in [(7.0, "Curve(s)", false), (84.0, "Reset", true)] {
            let mut tab = Control::new(Command::CurveTab(reset), rect(x, 27.0, 72.0, 22.0), label);
            tab.selected = self.curve_reset_tab == reset;
            self.control(marks, tab);
        }
        let reset_enabled = curve.supported && curve.flags & 1 != 0;
        let columns_y = if self.curve_reset_tab { 109.0 } else { 56.0 };
        for (column, label) in ["Bar", "Beat", "Grid", "Tick"].into_iter().enumerate() {
            self.label(
                marks,
                label,
                panel.x0 + 86.0 + column as f64 * 59.0,
                panel.y0 + columns_y,
            );
        }
        let rows: &[(u8, &str)] = if self.curve_reset_tab {
            &[(3, "Reset Duration")]
        } else {
            &[(0, "Start Time"), (1, "End Time"), (2, "Duration")]
        };
        for &(row, title) in rows {
            let first = row * 4;
            let y = Self::curve_field_rect(panel, first).y0;
            self.label_fit(
                marks,
                title,
                Rect::new(panel.x0 + 7.0, y + 2.0, panel.x0 + 82.0, y + 20.0),
                INK,
            );
            let values = self
                .session
                .curve_time_fields(&curve, row)
                .unwrap_or_default();
            for (column, value) in values.into_iter().enumerate() {
                self.paint_curve_number(
                    marks,
                    panel,
                    first + column as u8,
                    value,
                    if row == 3 {
                        reset_enabled
                    } else {
                        curve.supported
                    },
                    window,
                );
            }
        }
        if self.curve_reset_tab {
            let mut toggle = Control::new(
                Command::CurveReset,
                rect(9.0, 53.0, 106.0, 22.0),
                "Enable Reset",
            )
            .enabled(curve.supported);
            toggle.widget = Widget::Check;
            toggle.selected = curve.flags & 1 != 0;
            self.control(marks, toggle);
            self.label(marks, "Reset Value", panel.x0 + 9.0, panel.y0 + 81.0);
            self.paint_curve_number(
                marks,
                panel,
                18,
                i64::from(curve.reset),
                reset_enabled,
                window,
            );
            let explanation = if curve.controller.kind == 3
                || (curve.controller.kind == 4 && curve.controller.data == 11)
            {
                [
                    "Reset applies when playback cuts off the curve",
                    "during playback or within the Reset Duration.",
                ]
            } else {
                [
                    "Reset restores the value when the curve is cut",
                    "off or the Reset Duration expires.",
                ]
            };
            for (index, line) in explanation.into_iter().enumerate() {
                self.label(
                    marks,
                    line,
                    panel.x0 + 9.0,
                    panel.y0 + 166.0 + index as f64 * 17.0,
                );
            }
            return;
        }
        for (field, label, value) in [
            (16, "Start Value", curve.start),
            (17, "End Value", curve.end),
        ] {
            self.label(
                marks,
                label,
                panel.x0 + 9.0,
                Self::curve_field_rect(panel, field).y0 + 2.0,
            );
            self.paint_curve_number(
                marks,
                panel,
                field,
                i64::from(value),
                curve.supported,
                window,
            );
        }
        self.label(marks, "Type", panel.x0 + 181.0, panel.y0 + 151.0);
        self.control(
            marks,
            Control::new(
                Command::CurveOptions(false),
                rect(211.0, 147.0, 108.0, 22.0),
                CURVE_SHAPES
                    .get(usize::from(curve.shape))
                    .copied()
                    .unwrap_or("Unknown"),
            )
            .enabled(curve.supported),
        );
        for (x, horizontal, label) in [
            (143.0, false, "Flip Vertical"),
            (227.0, true, "Flip Horizontal"),
        ] {
            self.control(
                marks,
                Control::new(
                    Command::FlipCurve(horizontal),
                    rect(x, 173.0, if horizontal { 93.0 } else { 83.0 }, 22.0),
                    label,
                )
                .enabled(curve.supported && (!horizontal || curve.shape != 1)),
            );
        }
        self.label(
            marks,
            "Start Value Source",
            panel.x0 + 9.0,
            panel.y0 + 202.0,
        );
        self.control(
            marks,
            Control::new(
                Command::CurveOptions(true),
                rect(136.0, 198.0, 184.0, 22.0),
                if curve.flags & 2 == 0 {
                    "Stored Value"
                } else {
                    "Current Value"
                },
            )
            .enabled(curve.supported),
        );
        self.label(
            marks,
            &format!("PChannel {}", curve.channel + 1),
            panel.x0 + 9.0,
            panel.y0 + 228.0,
        );
        self.label(
            marks,
            &format!("Controller   {}", curve.controller.label()),
            panel.x0 + 9.0,
            panel.y0 + 251.0,
        );
        if let Some(source) = self.curve_options {
            let options = if source {
                rect(136.0, 220.0, 184.0, 43.0)
            } else {
                rect(211.0, 169.0, 108.0, 103.0)
            };
            classic::raised(marks, options, FACE);
            if source {
                for (index, label) in ["Stored Value", "Current Value"].into_iter().enumerate() {
                    let current = index == 1;
                    self.control(
                        marks,
                        Control::new(
                            Command::CurveValueSource(current),
                            rect(139.0, 222.0 + index as f64 * 19.0, 178.0, 19.0),
                            label,
                        )
                        .row((curve.flags & 2 != 0) == current),
                    );
                }
            } else {
                for (index, (shape, &label)) in CURVE_SHAPES.iter().enumerate().rev().enumerate() {
                    self.control(
                        marks,
                        Control::new(
                            Command::CurveShape(shape as u8),
                            rect(214.0, 171.0 + index as f64 * 19.0, 102.0, 19.0),
                            label,
                        )
                        .row(curve.shape == shape as u8),
                    );
                }
            }
        }
    }

    fn paint_curve_number(
        &mut self,
        marks: &mut Vec<Mark>,
        panel: Rect,
        field: u8,
        value: i64,
        enabled: bool,
        window: &Window,
    ) {
        let rect = Self::curve_field_rect(panel, field);
        let editing = self.focus == NAME && self.curve_field == Some(field);
        let mut target =
            Control::new(Command::CurveField(field), rect, value.to_string()).enabled(enabled);
        target.widget = Widget::Field;
        self.control(marks, target);
        if editing || !enabled {
            if editing {
                self.paint_field(marks, rect, enabled, window);
            } else {
                classic::sunken(marks, rect, FACE);
                self.label_color(
                    marks,
                    &value.to_string(),
                    rect.x0 + 5.0,
                    rect.y0 + 2.0,
                    classic::SHADOW,
                );
            }
        }
        for up in [true, false] {
            let y = rect.y0 + if up { 0.0 } else { 10.0 };
            self.control(
                marks,
                Control::new(
                    Command::CurveStep(field, up),
                    Rect::new(rect.x1, y, rect.x1 + 13.0, y + 10.0),
                    if up { "Increase" } else { "Decrease" },
                )
                .enabled(enabled),
            );
        }
    }

    pub(super) fn paint_field(
        &mut self,
        marks: &mut Vec<Mark>,
        name: Rect,
        enabled: bool,
        window: &Window,
    ) {
        if enabled {
            self.drawn_text_field = Some(name);
        }
        classic::sunken(marks, name, if enabled { WHITE } else { FACE });
        let text_x = name.x0 + text_edit::TEXT_FIELD_INSET_X;
        let text_y = name.y0 + text_edit::TEXT_FIELD_INSET_Y;
        let text_width = (name.width() - 2.0 * text_edit::TEXT_FIELD_INSET_X).max(1.0);
        self.editor.set_width(Some(text_width as f32));
        let mut driver = self.editor.driver(&mut self.fonts, &mut self.layouts);
        let layout = driver.layout().clone();
        if self.focus == NAME && enabled {
            self.paint_editor_caret(
                marks, Point::new(text_x, text_y), name.inset(-2.0), window,
            );
        }
        drawing::text_first_line(marks, &layout, text_x, text_y, INK, None);
    }

    fn paint_editor_caret(&mut self, marks: &mut Vec<Mark>, origin: Point, viewport: Rect, window: &Window) {
        if viewport.width() < 1.0 || viewport.height() < 1.0 {
            return;
        }
        let translate = |area: parley::BoundingBox| {
            Rect::new(area.x0, area.y0, area.x1, area.y1) + origin.to_vec2()
        };
        for (selection, _) in self.editor.selection_geometry() {
            let rect = translate(selection).intersect(viewport);
            if !rect.is_zero_area() {
                marks.push(Mark::Rect(rect, [157, 191, 231]));
            }
        }
        if let Some(caret) = self.editor.cursor_geometry(1.0) {
            let rect = translate(caret).intersect(viewport);
            if !rect.is_zero_area() {
                marks.push(Mark::Rect(rect, INK));
            }
        }
        let ime = translate(self.editor.ime_cursor_area());
        let x = ime.x0.clamp(viewport.x0, viewport.x1 - 1.0);
        let y = ime.y0.clamp(viewport.y0, viewport.y1 - 1.0);
        let area = Rect::new(x, y, ime.x1.clamp(x + 1.0, viewport.x1), ime.y1.clamp(y + 1.0, viewport.y1));
        if self.ime_area != Some(area) {
            window.set_ime_cursor_area(
                LogicalPosition::new(area.x0, area.y0),
                LogicalSize::new(area.width(), area.height()),
            );
            self.ime_area = Some(area);
        }
    }

    pub(super) fn paint_dialog_frame(&mut self, marks: &mut Vec<Mark>, rect: Rect, title: &str) {
        self.controls.clear();
        classic::raised(marks, rect, classic::PANEL);
        classic::title(
            marks,
            Rect::new(rect.x0 + 3.0, rect.y0 + 3.0, rect.x1 - 3.0, rect.y0 + 24.0),
            true,
        );
        self.label_color(marks, title, rect.x0 + 8.0, rect.y0 + 5.0, WHITE);
    }

    fn paint_track_dialog(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>, chosen: u32) {
        let rect = Rect::from_center_size((size.width / 2.0, size.height / 2.0), (344.0, 292.0));
        let (x, y) = (rect.x0, rect.y0);
        let title = format!(
            "{} - Add New Tracks",
            self.workspace.name(self.workspace.active)
        );
        self.paint_dialog_frame(marks, rect, &title);
        let list = Rect::new(x + 13.0, y + 34.0, x + 226.0, y + 278.0);
        classic::sunken(marks, list, WHITE);
        for (index, &(name, bit)) in TRACK_CHOICES.iter().enumerate() {
            let top = list.y0 + 3.0 + index as f64 * 14.0;
            self.control(
                marks,
                Control::new(
                    Command::TrackChoice(index),
                    Rect::new(list.x0 + 3.0, top, list.x1 - 3.0, top + 14.0),
                    name,
                )
                .row(chosen & bit != 0)
                .enabled(bit != 0),
            );
        }
        for (index, (answer, label, enabled)) in [
            (Answer::Ok, "OK", chosen != 0),
            (Answer::Cancel, "Cancel", true),
        ]
        .into_iter()
        .enumerate()
        {
            let top = y + 34.0 + index as f64 * 29.0;
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::new(x + 240.0, top, rect.x1 - 14.0, top + 24.0),
                    label,
                )
                .enabled(enabled),
            );
        }
    }

    fn paint_meter_dialog(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::Meter(form)) = &self.dialog else {
            return;
        };
        let (field, values, options, error) = (
            form.field,
            form.values.clone(),
            form.options,
            form.error.clone(),
        );
        let original_denominator = form.entry.denominator;
        let rect = self.sections.tempo_dialog;
        let fields = self.sections.tempo_fields;
        self.paint_dialog_frame(marks, rect, "Change Time Signature");
        for (index, bounds) in fields.into_iter().enumerate() {
            self.label(marks, METER_FIELDS[index], rect.x0 + 12.0, bounds.y0 + 3.0);
            if index == 1 {
                self.control(
                    marks,
                    Control::new(
                        Command::MeterOptions(MeterOptions::Beat),
                        bounds,
                        &values[index],
                    ),
                );
            } else if index == field {
                self.paint_field(marks, bounds, true, &self.window.clone());
            } else {
                let mut control = Control::new(Command::MeterField(index), bounds, &values[index]);
                control.widget = Widget::Field;
                self.control(marks, control);
            }
        }
        let beats = fields[0];
        let center = beats.center().y;
        for (up, top, bottom) in [(true, beats.y0, center), (false, center, beats.y1)] {
            self.control(
                marks,
                Control::new(
                    Command::MeterStep(up),
                    Rect::new(beats.x1, top, beats.x1 + 21.0, bottom),
                    "",
                ),
            );
        }
        let grid = fields[2];
        self.control(
            marks,
            Control::new(
                Command::MeterOptions(MeterOptions::Grid),
                Rect::new(grid.x1, grid.y0, grid.x1 + 21.0, grid.y1),
                "",
            ),
        );
        if let Some(error) = error {
            self.label_fit(
                marks,
                &error,
                Rect::new(rect.x0 + 15.0, rect.y0 + 155.0, rect.x1 - 15.0, rect.y1),
                [115, 0, 0],
            );
        }
        for (index, (answer, label)) in [(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
            .into_iter()
            .enumerate()
        {
            let right = rect.x1 - 100.0 + index as f64 * 87.0;
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::new(right - 77.0, rect.y1 - 36.0, right, rect.y1 - 11.0),
                    label,
                ),
            );
        }
        if let Some(options) = options {
            let (anchor, choices) = match options {
                MeterOptions::Beat => {
                    let mut values = vec![1, 2, 4, 8, 16, 32];
                    if original_denominator > 32 {
                        values.push(original_denominator);
                    }
                    (fields[1], values)
                }
                MeterOptions::Grid => (fields[2], (1..=9).collect()),
            };
            let center_field = if options == MeterOptions::Beat { 1 } else { 2 };
            let selected = values[center_field].parse::<u8>().ok();
            let top = anchor
                .y1
                .min(size.height - 21.0 * choices.len() as f64 - 6.0);
            let popup = Rect::new(
                anchor.x0,
                top,
                anchor.x1,
                top + 21.0 * choices.len() as f64 + 6.0,
            );
            classic::raised(marks, popup, WHITE);
            self.controls.clear();
            for (index, value) in choices.into_iter().enumerate() {
                let y = top + 3.0 + index as f64 * 21.0;
                self.control(
                    marks,
                    Control::new(
                        Command::MeterOption(value),
                        Rect::new(popup.x0 + 3.0, y, popup.x1 - 3.0, y + 21.0),
                        value.to_string(),
                    )
                    .row(selected == Some(value)),
                );
            }
        }
    }

    fn paint_controller_form(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::Controller(form)) = &self.dialog else {
            return;
        };
        let (choice, offset, popup, error) =
            (form.choice, form.offset, form.popup, form.error.clone());
        let rect = self.sections.dialog;
        let dropdown = Rect::new(
            rect.x0 + 14.0,
            rect.y0 + 57.0,
            rect.x0 + 300.0,
            rect.y0 + 79.0,
        );
        self.paint_dialog_frame(marks, rect, "Add New CC Track");
        self.label(marks, "Control Change type", rect.x0 + 14.0, rect.y0 + 34.0);
        self.control(
            marks,
            Control::new(
                Command::ControllerPopup,
                dropdown,
                Controller::from_choice(choice).label(),
            ),
        );
        for (index, (answer, label)) in [(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
            .into_iter()
            .enumerate()
        {
            let y = rect.y0 + 36.0 + index as f64 * 29.0;
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::new(rect.x1 - 93.0, y, rect.x1 - 11.0, y + 24.0),
                    label,
                ),
            );
        }
        if matches!(choice, 3 | 4) && !popup {
            let parameter = self.sections.controller_parameter;
            self.label(marks, "RPN/NRPN Type", rect.x0 + 14.0, parameter.y0 + 3.0);
            self.paint_field(marks, parameter, true, &self.window.clone());
            if choice == 3 && self.editor.text().to_string() == "0" {
                self.label(
                    marks,
                    "Pitch Bend Range",
                    parameter.x1 + 8.0,
                    parameter.y0 + 3.0,
                );
            }
        }
        if let Some(error) = error {
            self.label_fit(
                marks,
                &error,
                Rect::new(
                    rect.x0 + 14.0,
                    rect.y1 - 24.0,
                    rect.x1 - 12.0,
                    rect.y1 - 2.0,
                ),
                [115, 0, 0],
            );
        }
        if popup {
            let height = CC_CHOICE_ROWS as f64 * 18.0 + 6.0;
            let y0 = dropdown.y1.min(size.height - height - 2.0);
            let list = Rect::new(dropdown.x0, y0, dropdown.x1, y0 + height);
            classic::raised(marks, list, WHITE);
            self.controls.clear();
            let scrollbar = ScrollBar::vertical(
                Rect::new(list.x1 - 17.0, list.y0 + 2.0, list.x1 - 2.0, list.y1 - 2.0),
                offset as f64,
                Controller::COUNT as f64,
                CC_CHOICE_ROWS as f64,
            );
            for index in offset..offset + CC_CHOICE_ROWS {
                let top = list.y0 + 3.0 + (index - offset) as f64 * 18.0;
                self.control(
                    marks,
                    Control::new(
                        Command::ChooseController(index),
                        Rect::new(list.x0 + 3.0, top, list.x1 - 18.0, top + 18.0),
                        Controller::from_choice(index).label(),
                    )
                    .row(choice == index),
                );
            }
            scrollbar.paint(marks, None);
            for (bounds, delta) in [(scrollbar.left, -1), (scrollbar.right, 1)] {
                self.controls.push(Control::new(
                    Command::ScrollControllers(delta),
                    bounds,
                    if delta < 0 {
                        "Scroll up"
                    } else {
                        "Scroll down"
                    },
                ));
            }
            for (top, bottom, delta) in [
                (
                    scrollbar.track.y0,
                    scrollbar.thumb.y0,
                    -(CC_CHOICE_ROWS as i16),
                ),
                (
                    scrollbar.thumb.y1,
                    scrollbar.track.y1,
                    CC_CHOICE_ROWS as i16,
                ),
            ] {
                self.controls.push(Control::new(
                    Command::ScrollControllers(delta),
                    Rect::new(scrollbar.track.x0, top, scrollbar.track.x1, bottom),
                    if delta < 0 {
                        "Previous controllers"
                    } else {
                        "Next controllers"
                    },
                ));
            }
        }
    }

    fn paint_wave_properties(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        use wave_properties::{WaveField, WavePage};
        let Some(Dialog::WaveProperties(form)) = &self.dialog else {
            return;
        };
        let bounds = self.wave_properties_bounds();
        let rect = |x, y, w, h| Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (w, h));
        let page = form.page;
        let value = form.value;
        let field = form.field;
        let loop_enabled = form.loop_enabled;
        let lock_length = form.lock_length;
        let lock_end = form.lock_end;
        let lock_loop_length = form.lock_loop_length;
        let loop_source = form.media.is_some_and(|media| media.frames >= 2);
        let time_columns = form.time_columns(WaveField::Start);
        let notice = form.notice.clone();
        let fields: Vec<_> = page
            .fields()
            .iter()
            .map(|&field| {
                let time = (matches!(page, WavePage::Wave | WavePage::Loop)
                    || field == WaveField::Logical)
                    .then(|| {
                        (
                            form.time_columns(field),
                            form.time_fields(&self.session, field),
                            form.sample_count(&self.session, field),
                        )
                    });
                (field, form.field_value(field), time, form.editable(field))
            })
            .collect();
        let name = if value.source == 0 {
            "(Missing Wave)".to_owned()
        } else {
            self.workspace.name(Some(value.source)).to_owned()
        };
        self.controls.clear();
        self.paint_dialog_frame(marks, bounds, "Wave Properties");
        for (index, candidate) in WavePage::ALL.into_iter().enumerate() {
            let mut tab = Control::new(
                Command::WaveProperty(WavePropertyCommand::Page(candidate)),
                rect(10.0 + index as f64 * 106.0, 29.0, 103.0, 23.0),
                candidate.label(),
            );
            tab.selected = page == candidate;
            self.control(marks, tab);
        }
        if matches!(page, WavePage::Wave | WavePage::Loop) {
            for (index, heading) in time_columns.iter().enumerate() {
                if let Some(heading) = heading {
                    self.label_fit(
                        marks,
                        heading,
                        rect(126.0 + index as f64 * 52.0, 92.0, 48.0, 18.0),
                        INK,
                    );
                }
            }
            self.label_fit(marks, "Samples", rect(347.0, 92.0, 89.0, 18.0), INK);
        }
        match page {
            WavePage::Wave => {
                self.label(marks, "Wave", bounds.x0 + 14.0, bounds.y0 + 68.0);
                self.control(
                    marks,
                    Control::new(
                        Command::Menu(Menu::WaveSources),
                        rect(126.0, 62.0, 254.0, 23.0),
                        name,
                    )
                    .enabled(
                        self.workspace
                            .documents
                            .iter()
                            .any(|doc| doc.kind == DocumentKind::Wave),
                    ),
                );
                for (index, (action, label, selected)) in [
                    (WavePropertyCommand::LockEnd, "Lock End", lock_end),
                    (WavePropertyCommand::LockLength, "Lock Length", lock_length),
                ]
                .into_iter()
                .enumerate()
                {
                    let mut lock = Control::new(
                        Command::WaveProperty(action),
                        rect(14.0 + index as f64 * 112.0, 263.0, 110.0, 22.0),
                        label,
                    )
                    .enabled(value.source != 0);
                    lock.widget = Widget::Check;
                    lock.selected = selected;
                    self.control(marks, lock);
                }
                self.control(
                    marks,
                    Control::new(
                        Command::WaveProperty(WavePropertyCommand::OpenSource),
                        rect(14.0, 304.0, 100.0, 24.0),
                        "Open Wave",
                    )
                    .enabled(value.source != 0 && notice.is_none()),
                );
            }
            WavePage::Loop => {
                let mut toggle = Control::new(
                    Command::WaveProperty(WavePropertyCommand::Loop),
                    rect(14.0, 62.0, 100.0, 23.0),
                    "Use Loop",
                )
                .enabled(loop_source);
                toggle.widget = Widget::Check;
                toggle.selected = loop_enabled;
                self.control(marks, toggle);
                let mut lock = Control::new(
                    Command::WaveProperty(WavePropertyCommand::LockLoopLength),
                    rect(126.0, 62.0, 145.0, 23.0),
                    "Lock Loop Length",
                )
                .enabled(loop_enabled);
                lock.widget = Widget::Check;
                lock.selected = lock_loop_length;
                self.control(marks, lock);
            }
            WavePage::Performance => {
                for (index, heading) in ["Bar", "Beat"].into_iter().enumerate() {
                    self.label_fit(
                        marks,
                        heading,
                        rect(126.0 + index as f64 * 52.0, 208.0, 48.0, 18.0),
                        INK,
                    );
                }
                for (bit, label, x, y, width) in [
                    (0x04, "Don't Cut Off", 14.0, 175.0, 119.0),
                    (0x20, "Loop Independent of Segment", 145.0, 175.0, 260.0),
                    (0x02, "Stream this event", 14.0, 260.0, 240.0),
                ] {
                    let mut flag = Control::new(
                        Command::WaveProperty(WavePropertyCommand::Flag(bit)),
                        rect(x, y, width, 22.0),
                        label,
                    );
                    flag.widget = Widget::Check;
                    flag.selected = value.flags & bit != 0;
                    self.control(marks, flag);
                }
            }
            WavePage::Variations => {
                for bit in 0..32u8 {
                    let x = 14.0 + f64::from(bit % 8) * 51.0;
                    let y = 70.0 + f64::from(bit / 8) * 31.0;
                    let mut option = Control::new(
                        Command::WaveProperty(WavePropertyCommand::Variation(bit)),
                        rect(x, y, 48.0, 23.0),
                        (bit + 1).to_string(),
                    )
                    .enabled(value.part_variations & (1 << bit) != 0);
                    option.widget = Widget::Check;
                    option.selected = value.variations & (1 << bit) != 0;
                    self.control(marks, option);
                }
            }
        }
        for (index, (item, number, time, enabled)) in fields.into_iter().enumerate() {
            let field_bounds =
                self.wave_property_field_bounds(index, item, time.as_ref().map(|_| 0));
            self.label_fit(
                marks,
                item.label(),
                Rect::new(
                    bounds.x0 + 14.0,
                    field_bounds.y0 + 3.0,
                    field_bounds.x0 - 5.0,
                    field_bounds.y1,
                ),
                INK,
            );
            let performance = item.performance_range();
            if let Some((low, high)) = performance {
                let slider_bounds = self.wave_slider_bounds(index);
                let mut slider = Control::new(
                    Command::WaveProperty(WavePropertyCommand::Slider(item)),
                    slider_bounds,
                    "",
                );
                let fraction = (number.clamp(low, high) - low) as f64 / (high - low) as f64;
                slider.widget = Widget::Slider((fraction * f64::from(u16::MAX)).round() as u16);
                self.control(marks, slider);
                self.label_fit(
                    marks,
                    if matches!(item, WaveField::Volume | WaveField::VolumeRange) {
                        "dB"
                    } else {
                        "S/Tones"
                    },
                    rect(386.0, field_bounds.y0 - bounds.y0 + 3.0, 55.0, 18.0),
                    INK,
                );
            }
            let mut entries = if let Some((columns, values, samples)) = time {
                if let Some(samples) = samples {
                    self.label_fit(
                        marks,
                        &samples.to_string(),
                        Rect::from_origin_size(
                            (bounds.x0 + 347.0, field_bounds.y0 + 3.0),
                            (89.0, 20.0),
                        ),
                        INK,
                    );
                }
                columns
                    .into_iter()
                    .enumerate()
                    .filter_map(|(column, heading)| {
                        heading?;
                        let value = values.as_ref().ok().map(|value| value[column].to_string());
                        Some((
                            Some(column),
                            self.wave_property_field_bounds(index, item, Some(column)),
                            value,
                        ))
                    })
                    .collect::<Vec<_>>()
            } else {
                vec![(None, field_bounds, Some(item.display_value(number)))]
            };
            if item.loop_index().is_some() {
                entries.push((
                    None,
                    self.wave_property_field_bounds(index, item, None),
                    Some(number.to_string()),
                ));
            }
            for (column, bounds, value) in entries {
                if column.is_some() || item.loop_index().is_some() || performance.is_some() {
                    let suffix = if performance.is_some() {
                        ""
                    } else if item == WaveField::Logical {
                        column.map_or("", |index| ["Bar", "Beat"][index])
                    } else {
                        column
                            .and_then(|column| time_columns[column])
                            .unwrap_or("samples")
                    };
                    let prefix = if item.loop_index().is_some() {
                        "Loop "
                    } else {
                        ""
                    };
                    for (up, y0, y1) in [
                        (true, bounds.y0, bounds.center().y),
                        (false, bounds.center().y, bounds.y1),
                    ] {
                        let verb = if up { "Increase" } else { "Decrease" };
                        self.control(
                            marks,
                            Control::new(
                                Command::WaveProperty(WavePropertyCommand::Step(item, column, up)),
                                Rect::new(bounds.x1, y0, bounds.x1 + 13.0, y1),
                                format!("{verb} {prefix}{} {suffix}", item.label()).trim_end(),
                            )
                            .enabled(enabled && value.is_some()),
                        );
                    }
                }
                let command = Command::WaveProperty(WavePropertyCommand::Field(item, column));
                let mut entry = Control::new(command, bounds, value.as_deref().unwrap_or("—"))
                    .enabled(enabled && value.is_some());
                entry.widget = Widget::Field;
                if field == Some((item, column)) && self.focus == NAME {
                    self.paint_field(marks, bounds, true, &self.window.clone());
                    self.controls.push(entry);
                } else {
                    self.control(marks, entry);
                }
            }
        }
        if let Some(message) = notice {
            let area = rect(122.0, 296.0, 146.0, 43.0);
            let mut builder = self
                .layouts
                .ranged_builder(&mut self.fonts, &message, 1.0, false);
            builder.push_default(StyleProperty::FontSize(12.0));
            let mut layout = builder.build(&message);
            layout.break_all_lines(Some(area.width() as f32));
            drawing::text(marks, &layout, area.x0, area.y0, [146, 13, 13]);
        }
        for (index, (answer, label)) in [(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
            .into_iter()
            .enumerate()
        {
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    rect(270.0 + index as f64 * 83.0, 304.0, 79.0, 24.0),
                    label,
                ),
            );
        }
        if let Some((Menu::WaveSources, anchor)) = self.menu {
            self.controls
                .retain(|control| control.command == Command::Menu(Menu::WaveSources));
            self.paint_popup(marks, size, Menu::WaveSources, anchor, None);
        }
    }

    fn paint_style_player(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::StylePlayer(form)) = &self.dialog else {
            return;
        };
        let bounds = self.style_player_bounds();
        let rect = |x, y, w, h| Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (w, h));
        let about = form.about;
        let preview = form.preview;
        let playing_motif = form.playing_motif;
        let motifs: Vec<_> = form
            .motifs
            .iter()
            .take(4)
            .map(|motif| (motif.index, motif.name().into_owned()))
            .collect();
        let field = form.field;
        let settings = form.settings;
        let notice = form.notice.clone();
        let editing = settings.output != 0;
        let name = |id| {
            if id == 0 {
                "None".to_owned()
            } else {
                self.workspace.name(Some(id)).to_owned()
            }
        };
        let band = form
            .bands
            .iter()
            .find(|row| row.index == settings.band)
            .map_or_else(|| "Default Band".into(), |row| row.name().into_owned());
        let motif = form
            .motifs
            .iter()
            .find(|row| row.index == settings.motif)
            .map_or_else(|| "None".into(), |row| row.name().into_owned());
        let choices = [
            (PlayerChoice::Style, 12.0, 72.0, name(settings.style), true),
            (
                PlayerChoice::ChordMap,
                323.0,
                72.0,
                name(settings.chord_map),
                true,
            ),
            (
                PlayerChoice::Harmony,
                12.0,
                109.0,
                name(settings.harmony),
                true,
            ),
            (
                PlayerChoice::Shape,
                323.0,
                109.0,
                style_player::SHAPES
                    .get(settings.shape as usize)
                    .copied()
                    .unwrap_or("Unknown")
                    .into(),
                true,
            ),
            (
                PlayerChoice::Band,
                12.0,
                145.0,
                band,
                !form.bands.is_empty(),
            ),
            (
                PlayerChoice::Activity,
                323.0,
                145.0,
                style_player::ACTIVITIES
                    .get(settings.activity as usize)
                    .copied()
                    .unwrap_or("Unknown")
                    .into(),
                true,
            ),
            (
                PlayerChoice::Motif,
                12.0,
                219.0,
                motif,
                !form.motifs.is_empty(),
            ),
            (
                PlayerChoice::Variation,
                12.0,
                256.0,
                if settings.variation == 0 {
                    "Auto".to_owned()
                } else {
                    format!("Variation {}", settings.variation)
                },
                true,
            ),
        ];
        let fields = [
            PlayerField::Name,
            PlayerField::Measures,
            PlayerField::Seed,
            PlayerField::MotifMeasure,
        ]
        .map(|item| (item, form.field_text(item)));
        self.controls.clear();
        self.paint_dialog_frame(marks, bounds, "StylePlayer");
        for (item, text) in fields {
            let field_rect = self.player_field_bounds(item);
            self.label_fit(
                marks,
                item.label(),
                Rect::new(
                    field_rect.x0 - 143.0,
                    field_rect.y0 + 4.0,
                    field_rect.x0 - 3.0,
                    field_rect.y1,
                ),
                INK,
            );
            let mut control = Control::new(
                Command::Player(PlayerCommand::Field(item)),
                field_rect,
                text,
            )
            .enabled(item != PlayerField::MotifMeasure || settings.motif != u64::MAX);
            if field == Some(item) && self.focus == NAME {
                self.paint_field(marks, field_rect, true, &self.window.clone());
                self.controls.push(control);
            } else {
                control.widget = Widget::Field;
                self.control(marks, control);
            }
        }
        for (choice, x, y, label, enabled) in choices {
            self.label_fit(marks, choice.label(), rect(x, y + 4.0, 140.0, 20.0), INK);
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::Player(choice)),
                    rect(x + 143.0, y, 146.0, 24.0),
                    label,
                )
                .enabled(enabled),
            );
        }
        for (x, command, label, checked) in [
            (323.0, PlayerCommand::Intro, "Intro", settings.intro),
            (403.0, PlayerCommand::Ending, "End", settings.ending),
        ] {
            let mut check =
                Control::new(Command::Player(command), rect(x, 256.0, 77.0, 24.0), label);
            check.widget = Widget::Check;
            check.selected = checked;
            self.control(marks, check);
        }
        if let Some(message) = notice {
            self.label_fit(
                marks,
                &message,
                rect(12.0, 281.0, 600.0, 18.0),
                [145, 12, 12],
            );
        }
        for (x, width, command, label, enabled) in [
            (
                12.0,
                146.0,
                PlayerCommand::Preview(true),
                "Recompose Preview",
                true,
            ),
            (
                162.0,
                118.0,
                PlayerCommand::Preview(false),
                "Play Preview",
                true,
            ),
            (
                284.0,
                118.0,
                PlayerCommand::Stop(false),
                "Stop Preview",
                preview.playing,
            ),
        ] {
            self.control(
                marks,
                Control::new(Command::Player(command), rect(x, 302.0, width, 25.0), label)
                    .enabled(enabled),
            );
        }
        let progress = rect(410.0, 304.0, 202.0, 21.0);
        classic::sunken(marks, progress, WHITE);
        if preview.playing && preview.length > 0 {
            let fraction = (preview.tick as f64 / preview.length as f64).clamp(0.0, 1.0);
            marks.push(Mark::Rect(
                Rect::new(
                    progress.x0 + 2.0,
                    progress.y0 + 2.0,
                    progress.x0 + 2.0 + (progress.width() - 4.0) * fraction,
                    progress.y1 - 2.0,
                ),
                classic::SELECTION,
            ));
        }
        for slot in 0..4 {
            let entry = motifs.get(slot);
            let (index, name) = entry.map_or((u64::MAX, "No Motif"), |(index, name)| {
                (*index, name.as_str())
            });
            let mut button = Control::new(
                Command::Player(PlayerCommand::AuditionMotif(index)),
                rect(12.0 + slot as f64 * 121.0, 337.0, 117.0, 24.0),
                name,
            )
            .enabled(entry.is_some());
            button.selected = playing_motif == Some(index);
            self.control(marks, button);
        }
        self.control(
            marks,
            Control::new(
                Command::Player(PlayerCommand::Stop(true)),
                rect(496.0, 337.0, 116.0, 24.0),
                "Stop Motif",
            )
            .enabled(preview.motif_playing),
        );
        for (x, width, command, label) in [
            (
                12.0,
                112.0,
                Command::Player(PlayerCommand::Generate(false)),
                if editing { "Recompose" } else { "Compose" },
            ),
            (
                128.0,
                163.0,
                Command::Player(PlayerCommand::Generate(true)),
                if editing {
                    "Recompose & Play"
                } else {
                    "Compose & Play"
                },
            ),
            (
                296.0,
                134.0,
                Command::Menu(Menu::StylePlayerWindow),
                "StylePlayer Menu",
            ),
            (
                530.0,
                82.0,
                Command::Player(PlayerCommand::Cancel),
                "Cancel",
            ),
        ] {
            self.control(
                marks,
                Control::new(command, rect(x, 386.0, width, 25.0), label),
            );
        }
        if let Some((menu @ (Menu::Player(_) | Menu::StylePlayerWindow), anchor)) = self.menu {
            self.controls
                .retain(|control| control.command == Command::Menu(menu));
            self.paint_popup(marks, size, menu, anchor, None);
            if let Some((menu, parent)) = self.submenu {
                self.paint_popup(
                    marks,
                    size,
                    menu,
                    Point::new(parent.x1, parent.y0 - 3.0),
                    Some(parent),
                );
            }
        }
        if about {
            self.controls.clear();
            let panel = Rect::from_center_size(bounds.center(), (316.0, 118.0));
            self.paint_dialog_frame(marks, panel, "About StylePlayer");
            self.label_fit(
                marks,
                concat!("StylePlayer Version ", env!("CARGO_PKG_VERSION")),
                Rect::new(
                    panel.x0 + 14.0,
                    panel.y0 + 41.0,
                    panel.x1 - 14.0,
                    panel.y0 + 66.0,
                ),
                INK,
            );
            self.control(
                marks,
                Control::new(
                    Command::Player(PlayerCommand::About),
                    Rect::new(
                        panel.x1 - 91.0,
                        panel.y1 - 39.0,
                        panel.x1 - 14.0,
                        panel.y1 - 15.0,
                    ),
                    "OK",
                ),
            );
        }
    }

    fn paint_harmony(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::Harmony(form)) = &self.dialog else {
            return;
        };
        let bounds = self.harmony_bounds();
        let rect = |x, y, w, h| Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (w, h));
        let spot = form.spot;
        let level = form.level;
        let value = form.levels[level as usize];
        let name = form.name.clone();
        let mask = form.mask;
        let notice = form.notice.clone();
        self.controls.clear();
        self.paint_dialog_frame(
            marks,
            bounds,
            &format!("{} Properties", spot.track.kind.label()),
        );
        if spot.track.kind == HarmonyKind::Chord {
            for index in 0..4u8 {
                let mut tab = Control::new(
                    Command::Harmony(HarmonyCommand::Level(index)),
                    rect(12.0 + 116.0 * f64::from(index), 31.0, 112.0, 23.0),
                    format!("Level {}", index + 1),
                );
                tab.selected = index == level;
                self.control(marks, tab);
            }
            self.label(marks, "Chord Name", bounds.x0 + 13.0, bounds.y0 + 65.0);
            let field_bounds = self.harmony_name_bounds();
            let mut control =
                Control::new(Command::Harmony(HarmonyCommand::Name), field_bounds, name);
            if self.focus == NAME {
                self.paint_field(marks, field_bounds, true, &self.window.clone());
                self.controls.push(control);
            } else {
                control.widget = Widget::Field;
                self.control(marks, control);
            }
            for (index, (scale, mask, root, label)) in [
                (false, value.chord, value.root, "Chord"),
                (true, value.scale, value.scale_root, "Scale"),
            ]
            .into_iter()
            .enumerate()
            {
                let y = 94.0 + index as f64 * 66.0;
                self.label(marks, label, bounds.x0 + 13.0, bounds.y0 + y);
                let label = format!("Root: {}", harmony::CHORD_PITCHES[usize::from(root % 12)]);
                self.control(
                    marks,
                    Control::new(
                        Command::Menu(Menu::ChordRoot(scale)),
                        rect(86.0, y, 81.0, 21.0),
                        label,
                    ),
                );
                for note in 0..24u8 {
                    let x = 13.0 + f64::from(note) * 19.4;
                    let mut key = Control::new(
                        Command::Harmony(HarmonyCommand::Key(scale, note)),
                        rect(x, y + 24.0, 18.0, 26.0),
                        harmony::CHORD_PITCHES[usize::from((root + note) % 12)],
                    );
                    key.selected = mask & (1 << note) != 0;
                    self.control(marks, key);
                }
            }
        } else {
            for (index, (bit, label)) in harmony::SIGNPOST_BITS.into_iter().enumerate() {
                let x = 15.0 + (index % 7) as f64 * 65.0;
                let y = 56.0 + (index / 7) as f64 * 34.0;
                let mut check = Control::new(
                    Command::Harmony(HarmonyCommand::SignpostMask(bit)),
                    rect(x, y, 48.0, 24.0),
                    label,
                );
                check.widget = Widget::Check;
                check.selected = mask & bit != 0;
                self.control(marks, check);
            }
            let mut cadence = Control::new(
                Command::Harmony(HarmonyCommand::SignpostMask(0x8000)),
                rect(16.0, 135.0, 128.0, 27.0),
                "Cadence",
            );
            cadence.widget = Widget::Check;
            cadence.selected = mask & 0x8000 != 0;
            self.control(marks, cadence);
        }
        if let Some(message) = notice {
            self.label_fit(
                marks,
                &message,
                rect(14.0, 239.0, 275.0, 20.0),
                [145, 14, 14],
            );
        }
        for (index, (answer, label)) in [(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
            .into_iter()
            .enumerate()
        {
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    rect(316.0 + index as f64 * 83.0, 240.0, 78.0, 26.0),
                    label,
                ),
            );
        }
        if let Some((menu @ Menu::ChordRoot(_), anchor)) = self.menu {
            self.controls
                .retain(|control| control.command == Command::Menu(menu));
            self.paint_popup(marks, size, menu, anchor, None);
        }
    }

    fn paint_timed(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::Timed(form)) = &self.dialog else {
            return;
        };
        let bounds = self.timed_dialog_bounds();
        let kind = form.spot.track.kind;
        let field = form.field;
        let notice = form.notice.clone();
        let values = form.value.fields;
        let boundary_page = form.boundary_page;
        let can_submit = form.can_submit();
        let valid_start_enabled = form.valid_start_enabled();
        let can_choose_routine = form.value.reference != 0;
        let fields: Vec<_> = form
            .fields()
            .iter()
            .map(|&item| (item, form.field_text(item)))
            .collect();
        let options: Vec<_> = match kind {
            TimedKind::Command => vec![
                (
                    TimedChoice::Command,
                    "Embellishment",
                    timed_tracks::COMMAND_LABELS
                        .get(values[0] as usize)
                        .copied()
                        .unwrap_or("Saved Command"),
                ),
                (
                    TimedChoice::Repeat,
                    "Repeat Pattern",
                    timed_tracks::REPEAT_LABELS
                        .get(values[3] as usize)
                        .copied()
                        .unwrap_or("Saved Mode"),
                ),
            ],
            TimedKind::Lyric => vec![(
                TimedChoice::Timing,
                "Timing",
                match values[0] {
                    8 => "Before Time Stamp",
                    16 => "At Time Stamp",
                    32 => "At Queue Time",
                    _ => "Saved Timing",
                },
            )],
            TimedKind::Marker => vec![(
                TimedChoice::Marker,
                "Type",
                if values[0] == 0 {
                    "Play Marker"
                } else {
                    "Enter Switch Point"
                },
            )],
            TimedKind::Mute => Vec::new(),
            TimedKind::Trigger if boundary_page => [
                (TimedChoice::Boundary, "Start Boundary"),
                (TimedChoice::ValidStart, "Valid Start"),
                (TimedChoice::Invalidation, "Invalidation"),
                (TimedChoice::AudioPath, "AudioPath"),
            ]
            .into_iter()
            .map(|(choice, title)| (choice, title, form.label(choice)))
            .collect(),
            TimedKind::Trigger => {
                let mut options = vec![
                    (
                        TimedChoice::TriggerKind,
                        "Reference Type",
                        form.label(TimedChoice::TriggerKind),
                    ),
                    (
                        TimedChoice::Reference,
                        if form.reference_kind() == DocumentKind::Style {
                            "Style"
                        } else {
                            "Segment"
                        },
                        form.label(TimedChoice::Reference),
                    ),
                    (
                        TimedChoice::Role,
                        "Segment Type",
                        form.label(TimedChoice::Role),
                    ),
                ];
                if form.reference_kind() == DocumentKind::Style {
                    options.push((
                        TimedChoice::Routine,
                        "Motif",
                        form.label(TimedChoice::Routine),
                    ));
                }
                options
            }
            TimedKind::Script => [
                (TimedChoice::Reference, "Script"),
                (TimedChoice::Routine, "Routine"),
                (TimedChoice::Delivery, "Timing"),
            ]
            .into_iter()
            .map(|(choice, title)| (choice, title, form.label(choice)))
            .collect(),
        };
        let options: Vec<_> = options
            .into_iter()
            .map(|(choice, title, current)| (choice, title, current.to_owned()))
            .collect();
        self.controls.clear();
        self.paint_dialog_frame(marks, bounds, &format!("{} Properties", kind.label()));
        if kind == TimedKind::Trigger {
            for (index, (page, label)) in [(false, "Segment"), (true, "Boundary")]
                .into_iter()
                .enumerate()
            {
                let mut tab = Control::new(
                    Command::Timed(TimedCommand::BoundaryPage(page)),
                    Rect::from_origin_size(
                        (bounds.x0 + 11.0 + index as f64 * 92.0, bounds.y0 + 30.0),
                        (90.0, 23.0),
                    ),
                    label,
                );
                tab.selected = boundary_page == page;
                self.control(marks, tab);
            }
        }
        for (index, (item, text)) in fields.iter().enumerate() {
            let rect = self.timed_field_bounds(index);
            self.label_fit(
                marks,
                item.label(),
                Rect::new(bounds.x0 + 14.0, rect.y0 + 4.0, rect.x0 - 5.0, rect.y1),
                INK,
            );
            let mut control = Control::new(Command::Timed(TimedCommand::Field(*item)), rect, text);
            if field == Some(*item) && self.focus == NAME {
                self.paint_field(marks, rect, true, &self.window.clone());
                self.controls.push(control);
            } else {
                control.widget = Widget::Field;
                self.control(marks, control);
            }
        }
        for (index, (choice, title, current)) in options.into_iter().enumerate() {
            let rect = self.timed_field_bounds(fields.len() + index);
            self.label_fit(
                marks,
                title,
                Rect::new(bounds.x0 + 14.0, rect.y0 + 4.0, rect.x0 - 5.0, rect.y1),
                INK,
            );
            self.control(
                marks,
                Control::new(Command::Menu(Menu::TimedOptions(choice)), rect, current).enabled(
                    (choice != TimedChoice::ValidStart || valid_start_enabled)
                        && (choice != TimedChoice::Routine || can_choose_routine),
                ),
            );
        }
        if let Some(notice) = notice {
            self.label_fit(
                marks,
                &notice,
                Rect::from_origin_size((bounds.x0 + 13.0, bounds.y1 - 62.0), (430.0, 19.0)),
                [145, 14, 14],
            );
        }
        for (index, (answer, label)) in [(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
            .into_iter()
            .enumerate()
        {
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::from_origin_size(
                        (bounds.x1 - 172.0 + index as f64 * 81.0, bounds.y1 - 35.0),
                        (77.0, 24.0),
                    ),
                    label,
                )
                .enabled(answer != Answer::Ok || can_submit),
            );
        }
        if let Some((menu @ Menu::TimedOptions(_), anchor)) = self.menu {
            self.controls
                .retain(|control| control.command == Command::Menu(menu));
            self.paint_popup(marks, size, menu, anchor, None);
        }
    }

    fn paint_overlays(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        if matches!(self.dialog, Some(Dialog::ContainerFiles(_))) {
            self.paint_container_files(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Parameter(_))) {
            self.paint_parameter_dialog(marks, size);
            return;
        }
        if matches!(self.dialog, Some(Dialog::ParameterTrack(_))) {
            self.paint_parameter_track(marks, size);
            return;
        }
        if matches!(self.dialog, Some(Dialog::AddParameter(_))) {
            self.paint_add_parameter(marks, size);
            return;
        }
        if matches!(self.dialog, Some(Dialog::ScriptSource(_))) {
            self.paint_script_source(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Timed(_))) {
            self.paint_timed(marks, size);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Harmony(_))) {
            self.paint_harmony(marks, size);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Plugins(_))) {
            self.paint_plugins(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Performance(_))) {
            self.paint_performance(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Help(_))) {
            self.paint_help(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::ApplicationSettings(_))) {
            self.paint_application_settings(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::StylePlayer(_))) {
            self.paint_style_player(marks, size);
            return;
        }
        if matches!(self.dialog, Some(Dialog::WaveProperties(_))) {
            self.paint_wave_properties(marks, size);
            return;
        }
        if matches!(self.dialog, Some(Dialog::WaveStreaming(_))) {
            self.paint_wave_streaming(marks, size);
            return;
        }
        if matches!(self.dialog, Some(Dialog::NoteColour(_))) {
            self.paint_note_colour(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::ChooseDls(_))) {
            self.paint_dls_choice(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::BandChannels(_))) {
            self.paint_band_channels(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::NoteBatch(_))) {
            self.paint_note_batch(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Audition(_))) {
            self.paint_secondary_audition(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::SegmentLength(_))) {
            self.paint_segment_length(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::AudioRange(_))) {
            self.paint_audio_range(marks);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Transition(_))) {
            self.paint_transition_dialog(marks, size);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Controller(_))) {
            self.paint_controller_form(marks, size);
            return;
        }
        if let Some(Dialog::Tracks { chosen, .. }) = self.dialog {
            self.paint_track_dialog(marks, size, chosen);
            return;
        }
        if matches!(self.dialog, Some(Dialog::Meter(_))) {
            self.paint_meter_dialog(marks, size);
            return;
        }
        if let Some(Dialog::Tempo(form)) = &self.dialog {
            let rect = self.sections.tempo_dialog;
            let (field, values, error) = (form.field, form.values.clone(), form.error.clone());
            self.paint_dialog_frame(marks, rect, "Tempo Properties");
            for (index, bounds) in self.sections.tempo_fields.into_iter().enumerate() {
                self.label(marks, TEMPO_FIELDS[index], rect.x0 + 15.0, bounds.y0 + 3.0);
                if index == field {
                    self.paint_field(marks, bounds, true, &self.window.clone());
                } else {
                    let mut control =
                        Control::new(Command::TempoField(index), bounds, &values[index]);
                    control.widget = Widget::Field;
                    self.control(marks, control);
                }
            }
            if let Some(error) = error {
                self.label_fit(
                    marks,
                    &error,
                    Rect::new(rect.x0 + 15.0, rect.y0 + 155.0, rect.x1 - 15.0, rect.y1),
                    [115, 0, 0],
                );
            }
            for (index, (answer, label)) in [(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
                .into_iter()
                .enumerate()
            {
                let right = rect.x1 - 100.0 + index as f64 * 87.0;
                self.control(
                    marks,
                    Control::new(
                        Command::Answer(answer),
                        Rect::new(right - 77.0, rect.y1 - 36.0, right, rect.y1 - 11.0),
                        label,
                    ),
                );
            }
            return;
        }
        if let Some(dialog) = &self.dialog {
            let input = match dialog {
                Dialog::Input(kind) => Some(*kind),
                _ => None,
            };
            let channel_status = if let Some(InputKind::SequencePart(groups)) = input {
                Some(self.sequence_channel(groups))
            } else {
                None
            };
            let (title, message, answers) = match dialog {
                Dialog::Confirm(_, message) => (
                    "DirectMusic Producer",
                    Some(message.clone()),
                    &[
                        ("Save", Answer::Save),
                        ("Discard", Answer::Discard),
                        ("Cancel", Answer::Cancel),
                    ][..],
                ),
                Dialog::Error(message) => (
                    "DirectMusic Producer",
                    Some(message.clone()),
                    &[("OK", Answer::Ok)][..],
                ),
                Dialog::DeletePatternDisplay { multiple, .. } => (
                    "Delete Pattern Part(s)",
                    Some(
                        if *multiple {
                            "Delete the selected Pattern Part display?"
                        } else {
                            "Delete the selected Pattern Part reference?"
                        }
                        .into(),
                    ),
                    &[("Delete", Answer::Ok), ("Cancel", Answer::Cancel)][..],
                ),
                Dialog::Input(InputKind::SequencePart(_)) => (
                    "Add New Part",
                    channel_status.map(|(_, status)| status.into()),
                    &[("Create New Part", Answer::Ok), ("Close", Answer::Cancel)][..],
                ),
                Dialog::Input(kind) => (
                    kind.title(),
                    None,
                    &[("OK", Answer::Ok), ("Cancel", Answer::Cancel)][..],
                ),
                Dialog::Tracks { .. }
                | Dialog::Tempo(_)
                | Dialog::Meter(_)
                | Dialog::Transition(_)
                | Dialog::AudioRange(_)
                | Dialog::SegmentLength(_)
                | Dialog::Audition(_)
                | Dialog::NoteBatch(_)
                | Dialog::NoteColour(_)
                | Dialog::BandChannels(_)
                | Dialog::WaveProperties(_)
                | Dialog::WaveStreaming(_)
                | Dialog::StylePlayer(_)
                | Dialog::Plugins(_)
                | Dialog::Performance(_)
                | Dialog::Help(_)
                | Dialog::ApplicationSettings(_)
                | Dialog::Harmony(_)
                | Dialog::Timed(_)
                | Dialog::Parameter(_)
                | Dialog::ParameterTrack(_)
                | Dialog::AddParameter(_)
                | Dialog::ContainerFiles(_)
                | Dialog::ScriptSource(_)
                | Dialog::ChooseDls(_)
                | Dialog::Controller(_) => unreachable!(),
            };
            let rect = self.sections.dialog;
            let (x, y) = (rect.x0, rect.y0);
            self.paint_dialog_frame(marks, rect, title);
            if let Some(message) = message {
                let mut builder =
                    self.layouts
                        .ranged_builder(&mut self.fonts, &message, 1.0, false);
                builder.push_default(StyleProperty::FontSize(13.0));
                let mut layout = builder.build(&message);
                layout.break_all_lines(Some(388.0));
                drawing::text(
                    marks,
                    &layout,
                    x + 15.0,
                    y + if input.is_some() { 81.0 } else { 42.0 },
                    INK,
                );
            }
            if let Some(kind) = input {
                self.label(marks, kind.field(), x + 10.0, y + 50.0);
                self.paint_field(
                    marks,
                    self.sections.dialog_field,
                    true,
                    &self.window.clone(),
                );
            }
            let button_width = if matches!(input, Some(InputKind::SequencePart(_))) {
                124.0
            } else {
                89.0
            };
            for (index, (label, answer)) in answers.iter().enumerate() {
                let left = x + 415.0 - (answers.len() - index) as f64 * button_width;
                let enabled = *answer != Answer::Ok
                    || channel_status.is_none_or(|(number, _)| number.is_some());
                self.control(
                    marks,
                    Control::new(
                        Command::Answer(*answer),
                        Rect::new(left, y + 109.0, left + button_width - 8.0, y + 135.0),
                        *label,
                    )
                    .enabled(enabled),
                );
            }
            return;
        }
        let Some((menu, point)) = self.menu else {
            return;
        };
        self.controls
            .retain(|control| matches!(control.command, Command::Menu(_)));
        self.paint_popup(marks, size, menu, point, None);
        if let Some((menu, parent)) = self.submenu {
            self.paint_popup(
                marks,
                size,
                menu,
                Point::new(parent.x1, parent.y0 - 3.0),
                Some(parent),
            );
        }
    }

    pub(super) fn paint_popup(
        &mut self,
        marks: &mut Vec<Mark>,
        size: LogicalSize<f64>,
        menu: Menu,
        point: Point,
        parent: Option<Rect>,
    ) {
        let items = self.menu_items(menu);
        let width = if matches!(menu, Menu::ParameterChoice(_)) { 291.0 } else { 215.0 };
        let max_rows = ((size.height - 8.0) / 21.0).floor().max(1.0) as usize;
        let height = items.len().min(max_rows) as f64 * 21.0 + 6.0;
        let x = if let Some(parent) = parent
            && point.x + width > size.width
        {
            (parent.x0 - width).max(0.0)
        } else {
            point.x.min(size.width - width - 1.0).max(0.0)
        };
        let y = point.y.min(size.height - height);
        classic::raised(
            marks,
            Rect::new(x, y, x + width, y + height),
            classic::PANEL,
        );
        for (index, (command, label, enabled)) in items.into_iter().take(max_rows).enumerate() {
            let top = y + 3.0 + index as f64 * 21.0;
            let selected_motif = if let Command::SecondaryMotif(slot, owner, _) = command {
                let row = self.workspace.secondary_row(slot);
                row.target == Some(owner)
                    && row.motif.is_some_and(|motif| {
                        label == format!("{}: {motif}", self.workspace.name(Some(owner)))
                    })
            } else {
                false
            };
            let label = if matches!(menu, Menu::File | Menu::Edit | Menu::View | Menu::Help) {
                self.application_text(&label).to_owned()
            } else {
                label
            };
            self.control(
                marks,
                Control::new(
                    command,
                    Rect::new(x + 3.0, top, x + width - 3.0, top + 21.0),
                    label,
                )
                .row(
                    self.submenu
                        .is_some_and(|(menu, _)| command == Command::Submenu(menu))
                        || matches!(command, Command::SelectPart(id, part)
                            if self.workspace.window(id).and_then(|win| win.part()) == Some(part))
                        || matches!(command, Command::SelectSnap(snap)
                            if self.active_window().is_some_and(|win| win.snap == snap))
                        || (command == Command::ToggleVertical && self.vertical_active())
                        || matches!(command, Command::VerticalPlayback(page_turn)
                            if self.active_window().and_then(|win| win.vertical).is_some_and(|view| view.page_turn == page_turn))
                        || matches!(command, Command::ToggleVerticalClock(clock)
                            if self.active_window().and_then(|win| win.vertical)
                                .is_some_and(|view| if clock { view.ruler_clock } else { view.ruler_music }))
                        || matches!(command, Command::WaveStreaming(WaveStreamingCommand::Select(option, selected))
                            if matches!(&self.dialog, Some(Dialog::WaveStreaming(form)) if form.is_selected(option, selected)))
                        || matches!(command, Command::Style(StyleCommand::Display(index))
                            if self.style_editor.as_ref().is_some_and(|editor| editor.display == index))
                        || matches!(command, Command::SecondaryTarget(slot, target)
                            if { let row = self.workspace.secondary_row(slot); row.target == target && row.motif.is_none() })
                        || selected_motif
                        || matches!(command, Command::SecondaryBoundary(slot, boundary)
                            if self.workspace.secondary_row(slot).options.boundary == boundary)
                        || matches!(command, Command::WaveTrack(WaveTrackCommand::Variation(choice))
                            if self.wave_variation == choice)
                        || matches!(command, Command::DefaultAudioPathPreset(preset)
                            if self.workspace.audio_path_document.is_none() && self.workspace.audio_path_preset == preset)
                        || matches!(command, Command::DefaultAudioPathDocument(id)
                            if self.workspace.audio_path_document == Some(id))
                        || matches!(command, Command::Parameter(choice)
                            if matches!(&self.dialog, Some(Dialog::AddParameter(form)) if form.choice_selected(choice)))
                        || matches!(command, Command::Parameter(ParamCommand::StartMode(flags))
                            if matches!(&self.dialog, Some(Dialog::Parameter(form)) if form.start_mode_selected(flags)))
                        || matches!(command, Command::WaveTrack(WaveTrackCommand::ToggleVisible(id, address, bit))
                            if self.workspace.window(id).and_then(|win| win.wave_part(address))
                                .is_some_and(|part| part.visible_variations & (1 << bit) != 0))
                        || matches!(command, Command::Player(PlayerCommand::Choose(choice, value))
                            if matches!(&self.dialog, Some(Dialog::StylePlayer(form)) if form.value(choice) == value))
                        || matches!(command, Command::Performance(PerformanceCommand::Select(choice, index))
                            if matches!(&self.dialog, Some(Dialog::Performance(form)) if form.selected(choice, index)))
                        || matches!(command, Command::Style(StyleCommand::ToggleNoteVariation(bit))
                            if self.style_editor.as_ref().and_then(StyleEditor::note).is_some_and(|note| note.variations & (1 << bit) != 0))
                        || matches!(command, Command::WaveProperty(WavePropertyCommand::Source(id))
                            if matches!(&self.dialog, Some(Dialog::WaveProperties(form)) if form.value.source == id))
                        || matches!(command, Command::SelectWaveCaptureSource(value) if self.file_output_capture == value)
                        || (command == Command::Wave(WaveCommand::SnapToZero) && !self.workspace.wave_unsnapped)
                        || (command == Command::Script(ScriptCommand::Messages) && self.script_messages_visible)
                        || (command == Command::ShowSecondaries
                            && self.workspace.secondary_visible)
                        || (command == Command::ShowCaptures && self.workspace.capture_visible)
                        || (command == Command::ShowTransportOptions && self.workspace.transport_options_visible)
                        || (command == Command::MeterStatus(MeterCommand::Output) && self.workspace.output_meters_visible)
                        || (command == Command::MeterStatus(MeterCommand::Synth) && self.workspace.synth_meter_visible),
                )
                .enabled(enabled),
            );
        }
    }

    pub(super) fn paint(&mut self) -> Result<(), String> {
        let begin = Instant::now();
        let physical_size = self.window.inner_size();
        let scale = self.window.scale_factor();
        let size = physical_size.to_logical::<f64>(scale);
        let frames = self.layout();
        self.sync_transitions()?;
        self.sync_playback_position()?;
        self.sync_secondaries()?;

        let mut marks = vec![Mark::Rect(
            Rect::new(0.0, 0.0, size.width, size.height),
            classic::PANEL,
        )];
        marks.push(Mark::Rect(self.sections.workspace, classic::WORKSPACE));
        self.controls.clear();
        self.drawn_text_field = None;
        self.paint_toolbar(&mut marks, size.width);
        self.paint_tree(&mut marks);
        for (id, frame) in frames {
            self.paint_document(&mut marks, id, frame);
        }
        self.paint_properties(&mut marks);
        if self.extension_editor.is_some() {
            self.paint_extension(&mut marks);
        } else if self.script_editor.is_some() {
            self.paint_script_editor(&mut marks);
        } else if self.chord_map.is_some() {
            self.paint_chord_map(&mut marks);
        } else if self.style_editor.is_some() {
            self.paint_style_editor(&mut marks);
        } else if self.wave_editor.is_some() {
            self.paint_wave_editor(&mut marks);
        } else {
            self.paint_dls_editor(&mut marks);
        }
        self.paint_band_child(&mut marks);
        if self.script_messages_visible {
            self.paint_script_messages(&mut marks)?;
        }
        self.paint_meters(&mut marks)?;
        let backend = if self.use_cpal { "CPAL" } else { "JUCE" };
        let sounding = self.workspace.name(self.workspace.sounding);
        let primary = self.workspace.name(self.workspace.primary);
        let mut transport = if self.playing {
            format!(
                "Playing {sounding}   {} ticks   Next: {primary}",
                self.playhead
            )
        } else {
            format!("Stopped   {primary}")
        };
        if let Some(id) = self.midi_recording {
            transport = format!("Recording {}    {transport}", self.workspace.name(Some(id)));
        }
        if self.playing
            && let Some((tick, lyric)) = self.session.lyric_status()?
        {
            transport.push_str(&format!("   {tick}: {lyric}"));
        }
        if self.transport_status.control_secondary {
            transport.push_str(&format!(
                "   Control Secondary {:.2} BPM",
                self.transport_status.current_tempo
            ));
        }
        let position = self.transport_display()?;
        let footer = Rect::new(1.0, size.height - 22.0, size.width - 1.0, size.height - 1.0);
        classic::sunken(&mut marks, footer, classic::PANEL);
        let status = format!(
            "{transport}{position}     {} · {backend} · {}",
            self.drawing.label(),
            self.status
        );
        self.label_fit(&mut marks, &status, footer.inset(-5.0), INK);
        if let Some(export) = &self.audio_export {
            let (phase, fraction) = (export.phase, export.fraction.clamp(0.0, 1.0));
            let pane = Rect::new(
                footer.x1 - 312.0,
                footer.y0 + 1.0,
                footer.x1 - 2.0,
                footer.y1 - 1.0,
            );
            classic::raised(&mut marks, pane, FACE);
            let bar = Rect::new(
                pane.x0 + 116.0,
                pane.y0 + 3.0,
                pane.x1 - 64.0,
                pane.y1 - 3.0,
            );
            classic::sunken(&mut marks, bar, WHITE);
            let fill = bar.inset(-2.0);
            marks.push(Mark::Rect(
                Rect::new(fill.x0, fill.y0, fill.x0 + fraction * fill.width(), fill.y1),
                classic::SELECTION,
            ));
            let label = match phase {
                AudioExportPhase::Preparing => "Preparing…".into(),
                AudioExportPhase::Cancelling => "Cancelling…".into(),
                AudioExportPhase::Publishing => "Saving…".into(),
                _ => format!("Exporting {:.0}%", fraction * 100.0),
            };
            self.label(&mut marks, &label, pane.x0 + 4.0, pane.y0 + 1.0);
            self.control(
                &mut marks,
                Control::new(
                    Command::CancelAudioExport,
                    Rect::new(pane.x1 - 60.0, pane.y0 + 1.0, pane.x1 - 1.0, pane.y1 - 1.0),
                    "Cancel",
                )
                .enabled(matches!(
                    phase,
                    AudioExportPhase::Preparing | AudioExportPhase::Rendering
                )),
            );
        }
        if self.dialog.is_some() {
            self.drawn_text_field = None;
        }
        self.paint_overlays(&mut marks, size);
        self.paint_text_menu(&mut marks, self.window.id(), size);

        self.window.pre_present_notify();
        if let Err(error) = self.drawing.draw(physical_size, scale, &marks) {
            if matches!(self.drawing, Drawing::Cpu(_)) {
                return Err(error);
            }
            self.status = format!("CPU fallback · {error}");
            self.drawing = Drawing::cpu(self.window.clone())?;
            self.window.request_redraw();
        }
        if let Some(profile) = &mut self.frame_profile {
            let slot_mask = |predicate: fn(&SecondaryStatus) -> bool| {
                self.secondaries
                    .iter()
                    .enumerate()
                    .filter(|(_, status)| predicate(status))
                    .fold(0, |mask, (slot, _)| mask | (1 << slot))
            };
            let interval_us = profile
                .latest_frame
                .map_or(0, |last| begin.duration_since(last).as_micros());
            profile.latest_frame = Some(begin);
            profile.frames.push(FrameSample {
                elapsed_us: begin.duration_since(profile.origin).as_micros(),
                interval_us,
                draw_us: begin.elapsed().as_micros(),
                playing: self.playing,
                playhead: self.playhead,
                start_tick: self.start_tick,
                pixels_per_beat: self.pixels_per_beat,
                secondary_waiting: slot_mask(|status| status.waiting),
                secondary_active: slot_mask(|status| status.active),
                secondary_stopping: slot_mask(|status| status.stopping),
                current_tempo: self.transport_status.current_tempo,
                control_secondary: self.transport_status.control_secondary,
                sounding_document: self.workspace.sounding.unwrap_or(0),
                preview: match &self.dialog {
                    Some(Dialog::StylePlayer(form)) => form.preview,
                    _ => Default::default(),
                },
            });
        }
        Ok(())
    }

    fn paint_transition_dialog(&mut self, marks: &mut Vec<Mark>, size: LogicalSize<f64>) {
        let Some(Dialog::Transition(form)) = &self.dialog else {
            return;
        };
        let fields = [
            (TransitionField::Destination, "Destination"),
            (TransitionField::Start, "Start"),
            (TransitionField::Bridge, "Bridge"),
            (TransitionField::Invalidation, "Invalidation"),
        ];
        let values = fields.map(|(field, _)| form.labels(field)[form.choice(field)].to_string());
        let popup = form.popup.map(|field| {
            (
                field,
                form.choice(field),
                form.labels(field)
                    .into_iter()
                    .map(str::to_owned)
                    .collect::<Vec<_>>(),
            )
        });
        let dialog = Rect::from_center_size((size.width * 0.5, size.height * 0.5), (424.0, 205.0));
        self.paint_dialog_frame(marks, dialog, "Transition");
        let bounds = |field: TransitionField| {
            let top = dialog.y0 + 35.0 + field as usize as f64 * 29.0;
            Rect::new(dialog.x0 + 120.0, top, dialog.x1 - 15.0, top + 23.0)
        };
        for ((field, label), value) in fields.into_iter().zip(values) {
            let rect = bounds(field);
            self.label(marks, label, dialog.x0 + 14.0, rect.y0 + 3.0);
            self.control(
                marks,
                Control::new(Command::TransitionOptions(field), rect, value),
            );
        }
        for (i, (answer, caption)) in [(Answer::Ok, "Queue"), (Answer::Cancel, "Cancel")]
            .into_iter()
            .enumerate()
        {
            let left = dialog.x1 - 176.0 + i as f64 * 84.0;
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::new(left, dialog.y1 - 34.0, left + 78.0, dialog.y1 - 11.0),
                    caption,
                ),
            );
        }
        if let Some((field, chosen, labels)) = popup {
            let anchor = bounds(field);
            let max_rows = ((size.height - 8.0) / 19.0).floor().max(1.0) as usize;
            let height = labels.len().min(max_rows) as f64 * 19.0 + 4.0;
            let y = anchor.y1.min(size.height - height);
            let options = Rect::new(anchor.x0, y, anchor.x1, y + height);
            classic::raised(marks, options, FACE);
            self.controls
                .retain(|control| !options.contains(control.bounds.center()));
            for (index, label) in labels.into_iter().take(max_rows).enumerate() {
                let top = y + 2.0 + index as f64 * 19.0;
                self.control(
                    marks,
                    Control::new(
                        Command::ChooseTransition(field, index),
                        Rect::new(anchor.x0 + 2.0, top, anchor.x1 - 2.0, top + 19.0),
                        label,
                    )
                    .row(chosen == index),
                );
            }
        }
    }

    fn paint_secondary_audition(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::Audition(form)) = &self.dialog else {
            return;
        };
        let (options, popup) = (form.options, form.popup);
        let center = self.sections.workspace.center();
        let panel = Rect::from_origin_size((center.x - 243.0, center.y - 127.0), (486.0, 254.0));
        let rect = |x, y, width, height| {
            Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, height))
        };
        self.paint_dialog_frame(marks, panel, "Secondary Segment Audition Options");
        for (x, y, width, height, label) in [
            (10.0, 38.0, 220.0, 108.0, "Performance Boundary"),
            (245.0, 38.0, 227.0, 117.0, "Align Options"),
            (245.0, 169.0, 227.0, 48.0, "Timing"),
        ] {
            classic::sunken(marks, rect(x, y, width, height), classic::PANEL);
            self.label(marks, label, panel.x0 + x + 5.0, panel.y0 + y - 8.0);
        }
        for (command, label, y, checked, enabled) in [
            (
                Command::AuditionMarker,
                "Start at Next Marker",
                54.0,
                options.marker,
                !options.boundary.aligned() && options.boundary != SecondaryBoundary::Queue,
            ),
            (
                Command::AuditionControlling,
                "Controlling Segment",
                150.0,
                options.controlling,
                true,
            ),
        ] {
            let mut control =
                Control::new(command, rect(15.0, y, 207.0, 21.0), label).enabled(enabled);
            control.widget = Widget::Check;
            control.selected = checked;
            self.control(marks, control);
        }
        let combo = rect(20.0, 94.0, 199.0, 23.0);
        self.control(
            marks,
            Control::new(
                Command::AuditionModes,
                combo,
                AuditionForm::boundary_label(options.boundary),
            ),
        );
        self.label_fit(
            marks,
            "If no enter switchpoints, switch",
            rect(252.0, 43.0, 212.0, 17.0),
            INK,
        );
        let mut radio = |command, state, enabled, bounds, label| {
            let mut control = Control::new(command, bounds, label).enabled(enabled);
            control.widget = Widget::Radio;
            control.selected = state;
            self.control(marks, control);
        };
        for (index, label) in [
            "at any Time",
            "on any Grid",
            "on any Beat",
            "on any Barline",
        ]
        .into_iter()
        .enumerate()
        {
            let entry = index as u8 + 1;
            radio(
                Command::AuditionEntry(entry),
                options.valid_start.max(1) == entry,
                options.boundary.aligned(),
                rect(252.0, 62.0 + index as f64 * 21.0, 211.0, 20.0),
                label,
            );
        }
        for (index, (cut, label)) in [
            (2, "Don't Cut Off"),
            (1, "Don't Cut Off Secondary Segs"),
            (0, "Cut Off (Regenerate 2ndary Segs)"),
        ]
        .into_iter()
        .enumerate()
        {
            radio(
                Command::AuditionCutOff(cut),
                options.cut_off == cut,
                true,
                rect(17.0, 173.0 + index as f64 * 21.0, 225.0, 20.0),
                label,
            );
        }
        for (index, (prepare, label)) in [(false, "Quick Response"), (true, "After Prepare Time")]
            .into_iter()
            .enumerate()
        {
            radio(
                Command::AuditionPrepare(prepare),
                options.prepare == prepare,
                true,
                rect(252.0, 175.0 + index as f64 * 19.0, 207.0, 18.0),
                label,
            );
        }
        for (index, (answer, label)) in [(Answer::Ok, "OK"), (Answer::Cancel, "Cancel")]
            .into_iter()
            .enumerate()
        {
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    rect(274.0 + index as f64 * 104.0, 225.0, 92.0, 22.0),
                    label,
                ),
            );
        }
        if popup {
            let bounds = rect(20.0, 117.0, 220.0, 204.0);
            classic::raised(marks, bounds, FACE);
            self.controls
                .retain(|control| !bounds.contains(control.bounds.center()));
            for (index, boundary) in AuditionForm::BOUNDARIES.into_iter().enumerate() {
                self.control(
                    marks,
                    Control::new(
                        Command::AuditionMode(boundary),
                        rect(22.0, 119.0 + index as f64 * 20.0, 216.0, 20.0),
                        AuditionForm::boundary_label(boundary),
                    )
                    .row(options.boundary == boundary),
                );
            }
        }
    }

    fn paint_segment_length(&mut self, marks: &mut Vec<Mark>) {
        let preview = self.length_preview(false);
        let Some(Dialog::SegmentLength(form)) = &self.dialog else {
            return;
        };
        let (clock, pickup, field, values) =
            (form.clock, form.pickup, form.field, form.values.clone());
        let enabled = std::array::from_fn::<_, 5, _>(|index| form.field_enabled(index as u8));
        let panel = self.length_dialog_rect();
        self.paint_dialog_frame(marks, panel, "Segment Length");
        let rect = |x, y, width, height| {
            Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, height))
        };
        for (mode, label, y) in [(false, "Number Measures", 54.0), (true, "Clocktime", 111.0)] {
            let mut target =
                Control::new(Command::LengthMode(mode), rect(10.0, y, 143.0, 22.0), label);
            target.widget = Widget::Radio;
            target.selected = clock == mode;
            self.control(marks, target);
        }
        for (index, label) in LENGTH_FIELDS.into_iter().enumerate() {
            let row = index as u8;
            let bounds = Self::length_field_rect(panel, row);
            let (x, y) = if row == 4 {
                (panel.x0 + 14.0, bounds.y0 + 2.0)
            } else {
                (bounds.x0, bounds.y0 - 17.0)
            };
            self.label(marks, label, x, y);
            let mut control = Control::new(Command::LengthField(row), bounds, &values[index])
                .enabled(enabled[index]);
            control.widget = Widget::Field;
            self.control(marks, control);
            if row == field && self.focus == NAME && enabled[index] {
                self.paint_field(marks, bounds, true, &self.window.clone());
            }
            for up in [true, false] {
                let y = bounds.y0 + if up { 0.0 } else { 10.0 };
                self.control(
                    marks,
                    Control::new(
                        Command::LengthStep(row, up),
                        Rect::new(bounds.x1, y, bounds.x1 + 13.0, y + 10.0),
                        if up { "Increase" } else { "Decrease" },
                    )
                    .enabled(enabled[index]),
                );
            }
        }
        let mut checkbox = Control::new(
            Command::LengthPickup,
            rect(10.0, 189.0, 185.0, 23.0),
            "Display pick-up bar",
        );
        checkbox.widget = Widget::Check;
        checkbox.selected = pickup;
        self.control(marks, checkbox);
        match &preview {
            Ok(value) if clock => self.label(
                marks,
                &format!("({} Measures)", value.measures),
                panel.x0 + 378.0,
                panel.y0 + 114.0,
            ),
            Ok(value) if value.clock_length => self.label(
                marks,
                &format!("({})", Self::clock_length_text(value.length_ms)),
                panel.x0 + 243.0,
                panel.y0 + 57.0,
            ),
            Err(error) => {
                self.label_fit(marks, error, rect(208.0, 157.0, 285.0, 47.0), [115, 0, 0])
            }
            _ => {}
        }
        for (answer, label, y) in [(Answer::Ok, "OK", 33.0), (Answer::Cancel, "Cancel", 60.0)] {
            self.control(
                marks,
                Control::new(Command::Answer(answer), rect(405.0, y, 90.0, 22.0), label)
                    .enabled(answer == Answer::Cancel || preview.is_ok()),
            );
        }
    }

    fn paint_script_editor(&mut self, marks: &mut Vec<Mark>) {
        let Some(editor) = &self.script_editor else {
            return;
        };
        let frame = self.style_editor_bounds();
        let rect = |x, y, width, height| {
            Rect::from_origin_size((frame.x0 + x, frame.y0 + y), (width, height))
        };
        let title = format!("Script Designer: {}", self.workspace.name(Some(editor.id)));
        let list = rect(12.0, 80.0, 171.0, frame.height() - 92.0);
        let source = Rect::new(list.x1 + 9.0, list.y0, frame.x1 - 12.0, list.y1);
        let routines: Vec<_> = editor
            .routines
            .iter()
            .take((list.height() / 19.0).floor() as usize)
            .map(|row| (row.name.clone(), !row.issue.is_empty(), row.line))
            .collect();
        let selected = editor.selected;
        let first_line = editor.source_line;
        let lines: Vec<_> = editor
            .source
            .lines()
            .skip(first_line)
            .take((source.height() / 16.0).floor() as usize)
            .map(str::to_owned)
            .collect();
        self.controls
            .retain(|control| !frame.contains(control.bounds.center()));
        classic::raised(marks, frame, FACE);
        classic::title(marks, rect(3.0, 3.0, frame.width() - 6.0, 21.0), true);
        self.label_fit(
            marks,
            &title,
            rect(8.0, 4.0, frame.width() - 37.0, 18.0),
            WHITE,
        );
        self.control(
            marks,
            Control::new(
                Command::Script(ScriptCommand::Close),
                rect(frame.width() - 24.0, 5.0, 17.0, 17.0),
                "×",
            ),
        );
        for (command, x, width, label, enabled) in [
            (
                ScriptCommand::Run,
                12.0,
                105.0,
                "Call Routine",
                selected.is_some(),
            ),
            (
                ScriptCommand::EditSource,
                123.0,
                109.0,
                "Edit Source…",
                true,
            ),
            (
                ScriptCommand::Messages,
                238.0,
                126.0,
                "Message Window",
                true,
            ),
        ] {
            self.control(
                marks,
                Control::new(Command::Script(command), rect(x, 33.0, width, 22.0), label)
                    .enabled(enabled),
            );
        }
        for (bounds, label) in [(list, "Routines"), (source, "Source")] {
            self.label_fit(
                marks,
                label,
                Rect::new(bounds.x0 + 2.0, bounds.y0 - 19.0, bounds.x1, bounds.y0),
                INK,
            );
            classic::sunken(marks, bounds, WHITE);
        }
        for (index, (name, bad, line)) in routines.into_iter().enumerate() {
            let y = list.y0 + 1.0 + index as f64 * 19.0;
            let label = if bad {
                format!("{name} · line {line}")
            } else {
                name
            };
            self.control(
                marks,
                Control::new(
                    Command::Script(ScriptCommand::Routine(index)),
                    Rect::new(list.x0 + 1.0, y, list.x1 - 1.0, y + 19.0),
                    label,
                )
                .row(selected == Some(index)),
            );
        }
        for (row, line) in lines.iter().enumerate() {
            let y = source.y0 + 2.0 + row as f64 * 16.0;
            self.label_fit(
                marks,
                &(first_line + row + 1).to_string(),
                Rect::new(source.x0 + 4.0, y, source.x0 + 38.0, y + 16.0),
                classic::DARK,
            );
            self.label_fit(
                marks,
                line,
                Rect::new(source.x0 + 44.0, y, source.x1 - 4.0, y + 16.0),
                INK,
            );
        }
    }

    fn paint_script_messages(&mut self, marks: &mut Vec<Mark>) -> Result<(), String> {
        self.messages.update(self.session.script_messages()?);
        let frame = self.message_bounds();
        self.controls
            .retain(|control| !frame.contains(control.bounds.center()));
        classic::raised(marks, frame, FACE);
        let title = Rect::new(
            frame.x0 + 3.0,
            frame.y0 + 3.0,
            frame.x1 - 3.0,
            frame.y0 + 24.0,
        );
        classic::title(marks, title, true);
        self.label_fit(marks, "Message Window", title.inset(-4.0), WHITE);
        self.control(
            marks,
            Control::new(
                Command::Script(ScriptCommand::MessageClose),
                Rect::from_origin_size((frame.x1 - 24.0, frame.y0 + 5.0), (17.0, 17.0)),
                "×",
            ),
        );
        self.control(
            marks,
            Control::new(
                Command::Script(ScriptCommand::MessageClear),
                Rect::from_origin_size((frame.x1 - 88.0, frame.y0 + 5.0), (58.0, 17.0)),
                "Clear",
            ).enabled(!self.messages.rows.is_empty()),
        );
        let list = self.message_list_bounds();
        classic::sunken(marks, list, WHITE);
        let bar = self.message_scrollbar();
        let pressed_scroll = match self.pressed {
            Some(Command::Script(ScriptCommand::MessageScroll(-1))) => Some(bar.left),
            Some(Command::Script(ScriptCommand::MessageScroll(1))) => Some(bar.right),
            _ if self.messages.drag.is_some() => Some(bar.thumb),
            _ => None,
        };
        bar.paint(marks, pressed_scroll);
        self.controls.extend([
            Control::new(Command::Script(ScriptCommand::MessageScroll(-1)), bar.left, "Scroll Messages Up")
                .enabled(self.messages.position() > 0),
            Control::new(Command::Script(ScriptCommand::MessageScroll(1)), bar.right, "Scroll Messages Down")
                .enabled((self.messages.position() as f64) < bar.maximum),
        ]);
        let messages = self.messages.visible().to_vec();
        for (index, message) in messages.into_iter().enumerate() {
            let y = list.y0 + 2.0 + index as f64 * 19.0;
            let label = if message.frame != 0 {
                format!(
                    "{} ticks / frame {}   {}",
                    message.time, message.frame, message.text
                )
            } else {
                message.text
            };
            let mut control = Control::new(
                Command::Script(ScriptCommand::MessageRow(message.sequence)),
                Rect::new(list.x0 + 2.0, y, bar.track.x0 - 1.0, y + 19.0),
                label,
            ).row(self.messages.selected == Some(message.sequence));
            control.widget = Widget::MessageRow(message.error);
            self.control(
                marks,
                control,
            );
        }
        Ok(())
    }

    fn paint_script_source(&mut self, marks: &mut Vec<Mark>) {
        let frame = self.script_source_bounds();
        let field = self.script_source_field();
        self.paint_dialog_frame(marks, frame, "Edit Script Source");
        classic::sunken(marks, field, WHITE);
        self.editor.set_width(None);
        let (width, height, line_height) = {
            let layout = self.editor.layout(&mut self.fonts, &mut self.layouts);
            let line_height = layout.get(0).map_or(16.0, |line| f64::from(line.metrics().line_height));
            (f64::from(layout.full_width()) + 1.0, f64::from(layout.height()), line_height.max(1.0))
        };
        if let Some(Dialog::ScriptSource(draft)) = &mut self.dialog {
            draft.width = width;
        }
        let text = self.script_source_text();
        self.drawn_text_field = Some(text);
        let viewport = self.script_source_viewport();
        let gutters = [script::SourceAxis::Vertical, script::SourceAxis::Horizontal]
            .map(|axis| (axis, self.script_source_gutter(axis)));
        let caret = self.editor.ime_cursor_area();
        let Some(Dialog::ScriptSource(draft)) = &mut self.dialog else { return; };
        draft.update_layout(height, line_height, viewport, caret);
        let origin = Point::new(text.x0 + text_edit::TEXT_FIELD_INSET_X - draft.left, viewport.y0 - draft.scroll);
        let bars = gutters.map(|(axis, gutter)| gutter.map(|gutter| {
            let bar = draft.scrollbar(axis, gutter, viewport);
            (bar, draft.pressed_bounds(axis, bar))
        }));
        marks.push(Mark::PushClip(viewport));
        if self.focus == NAME {
            self.paint_editor_caret(marks, origin, viewport, &self.window.clone());
        }
        let layout = self.editor.layout(&mut self.fonts, &mut self.layouts);
        drawing::text_in_viewport(marks, layout, origin.x, origin.y, INK, viewport);
        marks.push(Mark::PopClip);
        for (bar, pressed) in bars.into_iter().flatten() {
            bar.paint(marks, pressed);
        }
        for (index, (command, label)) in [
            (ScriptCommand::ApplySource, "Apply"),
            (ScriptCommand::CancelSource, "Cancel"),
        ]
        .into_iter()
        .enumerate()
        {
            self.control(
                marks,
                Control::new(
                    Command::Script(command),
                    Rect::from_origin_size(
                        (frame.x1 - 176.0 + index as f64 * 82.0, frame.y1 - 35.0),
                        (78.0, 24.0),
                    ),
                    label,
                ),
            );
        }
    }

    fn paint_chord_map(&mut self, marks: &mut Vec<Mark>) {
        let Some(map) = &self.chord_map else {
            return;
        };
        let frame = self.style_editor_bounds();
        let graph = self.chord_map_graph();
        let rect = |x, y, w, h| Rect::from_origin_size((frame.x0 + x, frame.y0 + y), (w, h));
        let title = format!("ChordMap: {}", self.workspace.name(Some(map.id)));
        let selected = map.selected;
        let edges = map.edges.clone();
        let nodes: Vec<_> = map
            .nodes
            .iter()
            .copied()
            .enumerate()
            .map(|(index, node)| (node, self.chord_node_rect(node, index)))
            .collect();
        self.controls
            .retain(|control| !frame.contains(control.bounds.center()));
        classic::raised(marks, frame, FACE);
        classic::title(marks, rect(3.0, 3.0, frame.width() - 6.0, 21.0), true);
        self.label_fit(
            marks,
            &title,
            rect(8.0, 4.0, frame.width() - 37.0, 18.0),
            WHITE,
        );
        self.control(
            marks,
            Control::new(
                Command::ChordMap(ChordMapCommand::Close),
                rect(frame.width() - 24.0, 5.0, 17.0, 17.0),
                "×",
            ),
        );
        for (command, label, x, width, enabled) in [
            (
                Command::Menu(Menu::ChordPalette),
                "Add Chord…",
                12.0,
                94.0,
                true,
            ),
            (
                Command::ChordMap(ChordMapCommand::DeleteNode),
                "Delete Chord",
                112.0,
                100.0,
                selected.is_some(),
            ),
            (
                Command::ChordMap(ChordMapCommand::Edge(u64::MAX)),
                "Add Connection…",
                218.0,
                119.0,
                nodes.len() > 1,
            ),
            (
                Command::ChordMap(ChordMapCommand::Signpost),
                "Add Signpost…",
                343.0,
                109.0,
                selected.is_some(),
            ),
        ] {
            self.control(
                marks,
                Control::new(command, rect(x, 33.0, width, 22.0), label).enabled(enabled),
            );
        }
        classic::sunken(marks, graph, WHITE);
        for (from, connections) in &edges {
            let Some((_, origin)) = nodes.iter().find(|(node, _)| node.id == *from) else {
                continue;
            };
            for connection in connections {
                let Some((_, target)) = nodes.iter().find(|(node, _)| node.id == connection.target)
                else {
                    continue;
                };
                let start = origin.center();
                let end = target.center();
                let delta = end - start;
                let length = delta.hypot();
                if length < 1.0 {
                    continue;
                }
                let axis = delta / length;
                let normal = vello_gpu::kurbo::Vec2::new(-axis.y, axis.x);
                let mut line = vello_gpu::kurbo::BezPath::new();
                line.move_to(start - normal * 0.8);
                line.line_to(start + normal * 0.8);
                line.line_to(end + normal * 0.8);
                line.line_to(end - normal * 0.8);
                line.close_path();
                let color = if selected == Some(*from) {
                    [0, 0, 128]
                } else {
                    [96, 96, 96]
                };
                marks.push(Mark::Path(line, color));
                let midpoint = start.midpoint(end);
                let mut arrow = vello_gpu::kurbo::BezPath::new();
                arrow.move_to(midpoint + axis * 5.0);
                arrow.line_to(midpoint - axis * 4.0 + normal * 4.0);
                arrow.line_to(midpoint - axis * 4.0 - normal * 4.0);
                arrow.close_path();
                marks.push(Mark::Path(arrow, color));
            }
        }
        for (node, bounds) in nodes {
            let mut control = Control::new(
                Command::ChordMap(ChordMapCommand::Select(node.id)),
                bounds,
                format!("{} · {}", node.id, node.name()),
            );
            control.selected = selected == Some(node.id);
            self.control(marks, control);
        }
        if let Some((from, connections)) = edges.iter().find(|(from, _)| selected == Some(*from)) {
            let y = frame.height() - 107.0;
            self.label_fit(
                marks,
                &format!("Connections from {from}"),
                rect(13.0, y, frame.width() - 27.0, 19.0),
                INK,
            );
            for (index, edge) in connections.iter().take(3).enumerate() {
                let y = y + 20.0 + index as f64 * 24.0;
                self.control(
                    marks,
                    Control::new(
                        Command::ChordMap(ChordMapCommand::Edge(index as u64)),
                        rect(14.0, y, frame.width() - 113.0, 22.0),
                        format!(
                            "To {}   Weight {}   {}–{} beats",
                            edge.target, edge.weight, edge.min_beats, edge.max_beats
                        ),
                    )
                    .row(false),
                );
                self.control(
                    marks,
                    Control::new(
                        Command::ChordMap(ChordMapCommand::DeleteEdge(index as u64)),
                        rect(frame.width() - 91.0, y, 78.0, 22.0),
                        "Delete",
                    ),
                );
            }
        }
    }

    fn paint_style_editor(&mut self, marks: &mut Vec<Mark>) {
        let Some(editor) = &self.style_editor else {
            return;
        };
        let frame = self.style_editor_bounds();
        let roll = self.style_roll_bounds();
        let title = if editor.source.embedded() {
            "Pattern Track"
        } else {
            "Style Designer"
        };
        let name = format!(
            "{title}: {}",
            self.workspace.name(Some(editor.source.document))
        );
        let rect = |x, y, w, h| Rect::from_origin_size((frame.x0 + x, frame.y0 + y), (w, h));
        let patterns = editor
            .patterns
            .iter()
            .map(|row| {
                (
                    row.index,
                    row.name().into_owned(),
                    row.motif,
                    row.measures,
                    row.groove_low,
                    row.groove_high,
                    row.parts,
                )
            })
            .collect::<Vec<_>>();
        let parts = editor
            .parts
            .iter()
            .map(|row| {
                (
                    row.reference,
                    row.pchannel,
                    row.name().into_owned(),
                    row.shared,
                )
            })
            .collect::<Vec<_>>();
        let selected_pattern = editor.pattern;
        let selected_part = editor.reference;
        let selected_note = editor.selected;
        let display = editor.display;
        let embedded = editor.source.embedded();
        let motif = editor
            .patterns
            .iter()
            .any(|row| row.index == editor.pattern && row.motif);
        let choices = editor.choices;
        let part = editor.part();
        let note = editor.note();
        let top = editor.top_pitch();
        let length = editor.length();
        let notes: Vec<_> = editor
            .notes
            .iter()
            .filter(|note| note.pitch <= 127 && editor.note_visible(**note))
            .map(|&note| {
                let note = editor.drawn_note(note);
                (note, editor.note_bounds(roll, note))
            })
            .collect();
        self.controls
            .retain(|control| !frame.contains(control.bounds.center()));
        classic::raised(marks, frame, FACE);
        classic::title(marks, rect(3.0, 3.0, frame.width() - 6.0, 21.0), true);
        self.label_fit(
            marks,
            &name,
            rect(8.0, 4.0, frame.width() - 38.0, 18.0),
            WHITE,
        );
        self.control(
            marks,
            Control::new(
                Command::Style(StyleCommand::Close),
                rect(frame.width() - 24.0, 5.0, 17.0, 17.0),
                "×",
            ),
        );
        let mut x = 12.0;
        for (command, label, width, enabled) in [
            (
                StyleCommand::NewPattern(false),
                "New Pattern…",
                101.0,
                !embedded,
            ),
            (
                StyleCommand::NewPattern(true),
                "New Motif…",
                90.0,
                !embedded,
            ),
            (
                StyleCommand::Play(false),
                "Audition",
                69.0,
                !patterns.is_empty(),
            ),
            (StyleCommand::Play(true), "Loop", 47.0, !patterns.is_empty()),
            (StyleCommand::Stop, "Stop", 48.0, true),
            (
                StyleCommand::Unique,
                "Make Part Unique",
                119.0,
                part.is_some_and(|part| part.shared),
            ),
            (
                StyleCommand::Choices,
                "Variation Choices",
                116.0,
                part.is_some(),
            ),
        ] {
            if embedded && matches!(command, StyleCommand::NewPattern(_)) {
                continue;
            }
            let mut button =
                Control::new(Command::Style(command), rect(x, 32.0, width, 22.0), label)
                    .enabled(enabled);
            button.selected = command == StyleCommand::Choices && choices;
            self.control(marks, button);
            x += width + 4.0;
        }
        if embedded {
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::PatternDisplays),
                    rect(x, 32.0, 100.0, 22.0),
                    format!("Display {}", display + 1),
                )
                .enabled(part.is_some()),
            );
        }
        let panel_width = (frame.width() * 0.26).min(189.0);
        let list_height = (frame.height() - 105.0) * 0.48;
        let pattern_list = rect(12.0, 78.0, panel_width, list_height);
        let part_list = rect(12.0, 105.0 + list_height, panel_width, list_height);
        for (list, label) in [(pattern_list, "Patterns and Motifs"), (part_list, "Parts")] {
            self.label_fit(
                marks,
                label,
                Rect::new(list.x0, list.y0 - 20.0, list.x1, list.y0),
                INK,
            );
            classic::sunken(marks, list, WHITE);
        }
        for (index, (pattern, name, motif, ..)) in patterns
            .iter()
            .enumerate()
            .take((list_height / 19.0) as usize)
        {
            let y = pattern_list.y0 + 1.0 + index as f64 * 19.0;
            let name = if *motif {
                format!("Motif: {name}")
            } else {
                name.clone()
            };
            self.control(
                marks,
                Control::new(
                    Command::Style(StyleCommand::Pattern(*pattern)),
                    Rect::new(pattern_list.x0 + 1.0, y, pattern_list.x1 - 1.0, y + 19.0),
                    name,
                )
                .row(*pattern == selected_pattern),
            );
        }
        for (index, (reference, channel, name, shared)) in
            parts.iter().enumerate().take((list_height / 19.0) as usize)
        {
            let y = part_list.y0 + 1.0 + index as f64 * 19.0;
            let label = format!(
                "{} · {}{}",
                channel + 1,
                name,
                if *shared { " · Shared" } else { "" }
            );
            self.control(
                marks,
                Control::new(
                    Command::Style(StyleCommand::Part(*reference)),
                    Rect::new(part_list.x0 + 1.0, y, part_list.x1 - 1.0, y + 19.0),
                    label,
                )
                .row(*reference == selected_part),
            );
        }
        if !embedded {
            let y = frame.height() - 38.0;
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::StyleBands(false)),
                    rect(12.0, y, 75.0, 23.0),
                    "Bands…",
                ),
            );
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::StyleBands(true)),
                    rect(92.0, y, 109.0, 23.0),
                    "Default Band…",
                ),
            );
        }
        let panel_left = frame.x0 + 19.0 + panel_width;
        if let Some((_, _, _, measures, low, high, count)) =
            patterns.iter().find(|row| row.0 == selected_pattern)
        {
            self.label_fit(
                marks,
                &format!("{measures} measures   Groove {low}–{high}   {count} Parts"),
                Rect::new(
                    panel_left,
                    frame.y0 + 62.0,
                    frame.x1 - 12.0,
                    frame.y0 + 83.0,
                ),
                INK,
            );
        }
        let Some(part) = part else {
            return;
        };
        if choices {
            let width = (frame.x1 - panel_left - 18.0) / 4.0;
            for (index, word) in part.choices.into_iter().enumerate() {
                let x = panel_left + (index % 4) as f64 * width;
                let y = roll.y0 + (index / 4) as f64 * 28.0;
                self.control(
                    marks,
                    Control::new(
                        Command::Style(StyleCommand::EditChoices(index as u8)),
                        Rect::new(x, y, x + width - 4.0, y + 24.0),
                        format!("{}  {:08X}", index + 1, word),
                    ),
                );
            }
            return;
        }
        self.control(
            marks,
            Control::new(
                Command::Style(StyleCommand::NoteVariations),
                Rect::new(
                    panel_left,
                    frame.y0 + 78.0,
                    panel_left + 132.0,
                    frame.y0 + 97.0,
                ),
                "Note Variations…",
            )
            .enabled(note.is_some()),
        );
        self.control(
            marks,
            Control::new(
                if embedded {
                    Command::Menu(Menu::NoteColours)
                } else {
                    Command::Style(StyleCommand::Groove)
                },
                Rect::new(
                    panel_left + 136.0,
                    frame.y0 + 78.0,
                    panel_left + 261.0,
                    frame.y0 + 97.0,
                ),
                if embedded {
                    "Note Colors…"
                } else {
                    "Groove Range…"
                },
            ),
        );
        if motif {
            self.control(
                marks,
                Control::new(
                    Command::Style(StyleCommand::MotifSpan),
                    Rect::new(
                        panel_left + 266.0,
                        frame.y0 + 78.0,
                        panel_left + 366.0,
                        frame.y0 + 97.0,
                    ),
                    "Start / Loop…",
                ),
            );
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::MotifBoundaries),
                    Rect::new(
                        panel_left + 370.0,
                        frame.y0 + 78.0,
                        panel_left + 459.0,
                        frame.y0 + 97.0,
                    ),
                    "Boundary…",
                ),
            );
        }
        let keys = Rect::new(panel_left, roll.y0, roll.x0, roll.y1);
        classic::sunken(marks, keys, WHITE);
        classic::sunken(marks, roll, WHITE);
        self.controls.push(Control::new(
            Command::Style(StyleCommand::Roll),
            roll,
            "Pattern piano roll",
        ));
        for index in 0..((roll.height() / 12.0).ceil() as u8).min(top + 1) {
            let y = roll.y0 + f64::from(index) * 12.0;
            let pitch = top - index;
            if matches!(pitch % 12, 1 | 3 | 6 | 8 | 10) {
                marks.push(Mark::Rect(
                    Rect::new(roll.x0, y, roll.x1, (y + 12.0).min(roll.y1)),
                    [235, 235, 235],
                ));
            }
            if pitch % 12 == 0 {
                self.label_fit(
                    marks,
                    &format!("C{}", pitch / 12),
                    Rect::new(keys.x0 + 1.0, y, keys.x1, (y + 12.0).min(keys.y1)),
                    INK,
                );
            }
        }
        let subdivision =
            (QUARTER * 4 / i64::from(part.denominator.max(1)) / i64::from(part.grids.max(1)))
                .max(1);
        if length / subdivision < 512 {
            for tick in (0..length).step_by(subdivision as usize) {
                let x = roll.x0 + tick as f64 * roll.width() / length as f64;
                let major = tick % (subdivision * i64::from(part.grids.max(1))) == 0;
                marks.push(Mark::Rect(
                    Rect::new(x, roll.y0, x + 1.0, roll.y1),
                    if major {
                        classic::SHADOW
                    } else {
                        [210, 210, 230]
                    },
                ));
            }
        }
        for (note, bounds) in notes {
            if bounds.is_zero_area() {
                continue;
            }
            marks.push(Mark::Rect(
                bounds,
                classic::rgb(if selected_note == Some(note.index) {
                    part.selected_colour
                } else {
                    part.unselected_colour
                }),
            ));
            self.controls.push(
                Control::new(
                    Command::Style(StyleCommand::Note(note.index)),
                    bounds,
                    format!(
                        "Note {}, tick {}, length {}",
                        note.pitch, note.tick, note.duration
                    ),
                )
                .row(selected_note == Some(note.index)),
            );
        }
    }

    fn paint_wave_editor(&mut self, marks: &mut Vec<Mark>) {
        let Some(editor) = &self.wave_editor else {
            return;
        };
        let bounds = self.wave_bounds();
        let canvas = self.wave_canvas();
        let scroll = self.wave_scroll().expect("Wave editor has a scrollbar");
        let selected = !editor.selection.is_empty();
        let pool = editor.source.pool.is_some();
        let info = editor.info;
        let name = self.workspace.name(Some(editor.source.id));
        let title = if let (Some(dls), Some(index)) = (&self.dls_editor, editor.source.pool) {
            let wave = dls.waves.get(index as usize).map_or("", String::as_str);
            format!("{name} · {wave}")
        } else {
            format!("Wave: {name}")
        };
        let rect = |x, y, width, height| {
            Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (width, height))
        };
        let foreground = [0, 38, 108];
        self.controls
            .retain(|control| !bounds.contains(control.bounds.center()));
        classic::raised(marks, bounds, FACE);
        let caption = rect(3.0, 3.0, bounds.width() - 6.0, 21.0);
        classic::title(marks, caption, true);
        classic::sunken(marks, canvas, WHITE);
        if selected {
            let begin = editor.x_at(canvas, editor.selection.start);
            let end = editor.x_at(canvas, editor.selection.end);
            if begin < end {
                marks.push(Mark::Rect(
                    Rect::new(begin, canvas.y0 + 1.0, end, canvas.y1 - 1.0),
                    [202, 221, 250],
                ));
            }
        }
        let channels = usize::from(info.channels.min(2));
        for channel in 0..channels {
            let height = (canvas.height() - 6.0) / channels as f64;
            let center = canvas.y0 + 3.0 + (channel as f64 + 0.5) * height;
            marks.push(Mark::Rect(
                Rect::new(canvas.x0 + 1.0, center, canvas.x1 - 1.0, center + 1.0),
                classic::SHADOW,
            ));
            for (position, point) in editor.points.iter().enumerate() {
                let (low, high) = if channel == 0 {
                    (point.left_low, point.left_high)
                } else {
                    (point.right_low, point.right_high)
                };
                let x = canvas.x0
                    + (position as f64 + 0.5) * canvas.width() / editor.points.len() as f64;
                let y0 = center - f64::from(high) * height * 0.47;
                let y1 = center - f64::from(low) * height * 0.47;
                marks.push(Mark::Rect(
                    Rect::new(x, y0, (x + 1.0).min(canvas.x1), y1.max(y0 + 1.0)),
                    foreground,
                ));
            }
        }
        if info.loop_length > 0 {
            let start = u64::from(info.loop_start);
            let end = start + u64::from(info.loop_length);
            for frame in [start, end] {
                if editor.visible.contains(&frame) {
                    let x = editor.x_at(canvas, frame);
                    marks.push(Mark::Rect(
                        Rect::new(x, canvas.y0, x + 1.0, canvas.y1),
                        [165, 39, 29],
                    ));
                }
            }
        }
        let selection = format!(
            "Selection {}–{}   Loop {} + {}",
            editor.selection.start, editor.selection.end, info.loop_start, info.loop_length
        );
        let description = format!(
            "{} Hz   {}-bit   {} channel(s)   Frames {}–{} of {}",
            info.sample_rate,
            info.bits,
            info.channels,
            editor.visible.start,
            editor.visible.end,
            info.frames
        );
        let fit = editor.visible.start == 0 && editor.visible.end == info.frames;
        let can_zoom = editor.visible.end - editor.visible.start > 1;
        self.label_fit(
            marks,
            &title,
            rect(8.0, 5.0, bounds.width() - 38.0, 18.0),
            WHITE,
        );
        self.control(
            marks,
            Control::new(
                Command::Wave(WaveCommand::Close),
                rect(bounds.width() - 24.0, 5.0, 17.0, 17.0),
                "×",
            ),
        );
        let mut x = 12.0;
        for (command, label, width, enabled) in [
            (WaveCommand::Play, "Play", 48.0, info.frames > 0),
            (
                WaveCommand::LoopPlay,
                "Play Loop",
                77.0,
                info.loop_length > 0,
            ),
            (WaveCommand::Stop, "Stop", 48.0, true),
            (WaveCommand::Scale, "Scale PCM…", 86.0, info.frames > 0),
            (WaveCommand::Trim, "Trim PCM", 79.0, selected),
            (WaveCommand::SetLoop, "Set Loop", 71.0, selected && !pool),
            (
                WaveCommand::Insert,
                "Insert",
                54.0,
                !pool && self.workspace.primary.is_some(),
            ),
        ] {
            self.control(
                marks,
                Control::new(Command::Wave(command), rect(x, 34.0, width, 22.0), label)
                    .enabled(enabled),
            );
            x += width + 5.0;
        }
        if !pool {
            self.control(
                marks,
                Control::new(
                    Command::WaveStreaming(WaveStreamingCommand::Open),
                    rect(x, 34.0, 112.0, 22.0),
                    "Streaming…",
                ),
            );
        }
        let mut x = 12.0;
        for (command, label, enabled) in [
            (WaveCommand::Zoom(Zoom::Out), "−", !fit),
            (WaveCommand::Zoom(Zoom::In), "+", can_zoom),
            (WaveCommand::Fit, "Fit", !fit),
        ] {
            self.control(
                marks,
                Control::new(Command::Wave(command), rect(x, 63.0, 42.0, 20.0), label)
                    .enabled(enabled),
            );
            x += 47.0;
        }
        self.label_fit(
            marks,
            &description,
            rect(
                x + 5.0,
                65.0,
                bounds.width() - x - if pool { 17.0 } else { 135.0 },
                18.0,
            ),
            INK,
        );
        if !pool {
            self.control(
                marks,
                Control::new(
                    Command::Menu(Menu::WaveCollections),
                    rect(bounds.width() - 124.0, 63.0, 112.0, 20.0),
                    "Copy to DLS…",
                )
                .enabled(
                    self.workspace
                        .documents
                        .iter()
                        .any(|doc| doc.kind == DocumentKind::Dls),
                ),
            );
        }
        self.label_fit(
            marks,
            &selection,
            rect(12.0, bounds.height() - 26.0, bounds.width() - 24.0, 19.0),
            INK,
        );
        if self.chrome_focus == Some(Command::Wave(WaveCommand::Canvas)) {
            classic::focus(marks, canvas.inset(-3.0), INK);
        }
        self.controls.push(Control::new(
            Command::Wave(WaveCommand::Canvas),
            canvas,
            format!("Waveform, {selection}"),
        ));
        let scroll_rect = Rect::new(
            scroll.left.x0,
            scroll.left.y0,
            scroll.right.x1,
            scroll.right.y1,
        );
        let pressed = (self.pressed == Some(Command::Wave(WaveCommand::Scroll)))
            .then(|| {
                [scroll.left, scroll.right, scroll.thumb]
                    .into_iter()
                    .find(|part| part.contains(self.pointer))
            })
            .flatten();
        scroll.paint(marks, pressed);
        self.controls.push(
            Control::new(
                Command::Wave(WaveCommand::Scroll),
                scroll_rect,
                "Wave horizontal scrollbar",
            )
            .enabled(!fit),
        );
    }

    fn paint_dls_editor(&mut self, marks: &mut Vec<Mark>) {
        let Some(editor) = &self.dls_editor else {
            return;
        };
        let owner = editor.id;
        let wave = editor
            .wave
            .and_then(|index| editor.waves.get(index as usize))
            .cloned();
        let loop_draft = editor.loop_draft;
        let bounds = self.dls_editor_bounds();
        let title = self.workspace.name(Some(editor.id)).to_owned();
        let instrument = editor.selected_instrument().cloned();
        let region = editor.selected_region().cloned();
        let regions: Vec<_> = editor
            .regions
            .iter()
            .skip(editor.scroll)
            .take(self.visible_dls_regions())
            .cloned()
            .collect();
        let field = editor.field;
        let eligible = editor
            .regions
            .iter()
            .filter(|row| row.condition <= 1)
            .count();
        let mismatches = editor
            .regions
            .iter()
            .filter(|row| row.condition == 2)
            .count();
        let unresolved = editor.regions.len() - eligible - mismatches;
        let rect = |x, y, width, height| {
            Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (width, height))
        };
        self.controls
            .retain(|control| !bounds.contains(control.bounds.center()));
        classic::raised(marks, bounds, FACE);
        let caption = Rect::new(
            bounds.x0 + 3.0,
            bounds.y0 + 3.0,
            bounds.x1 - 3.0,
            bounds.y0 + 24.0,
        );
        classic::title(marks, caption, true);
        self.label_fit(
            marks,
            &format!("DLS Collection: {title}"),
            caption.inset(-5.0),
            WHITE,
        );
        self.control(
            marks,
            Control::new(
                Command::CloseDls,
                rect(bounds.width() - 24.0, 5.0, 17.0, 17.0),
                "×",
            ),
        );
        let (name, patch) = instrument.as_ref().map_or(("", String::new()), |item| {
            (
                item.name.as_str(),
                format!(
                    "MSB {}   LSB {}   Patch {}",
                    (item.bank >> 8) & 127,
                    item.bank & 127,
                    item.program
                ),
            )
        });
        let combo = bounds.width() * 0.29;
        self.control(
            marks,
            Control::new(
                Command::Menu(Menu::DlsInstruments),
                rect(12.0, 34.0, combo, 22.0),
                name,
            )
            .enabled(instrument.is_some()),
        );
        self.label_fit(marks, &patch, rect(20.0 + combo, 37.0, combo, 20.0), INK);
        let rate = match self.workspace.dls_audition_rate {
            44100 => "44.1 kHz",
            48000 => "48 kHz",
            96000 => "96 kHz",
            _ => "Internal Synth",
        };
        let right = bounds.width() - 12.0;
        let preview = if bounds.width() >= 590.0 { 62.0 } else { 48.0 };
        self.control(
            marks,
            Control::new(
                Command::Menu(Menu::DlsRates),
                rect(right - 2.0 * preview - 122.0, 34.0, 112.0, 22.0),
                rate,
            ),
        );
        self.control(
            marks,
            Control::new(
                Command::DlsPreview,
                rect(right - 2.0 * preview - 4.0, 34.0, preview, 22.0),
                "Preview",
            )
            .enabled(instrument.is_some()),
        );
        self.control(
            marks,
            Control::new(
                Command::DlsStop,
                rect(right - preview, 34.0, preview, 22.0),
                "Stop",
            ),
        );

        let keyboard = rect(12.0, 65.0, bounds.width() - 24.0, 40.0);
        classic::sunken(marks, keyboard, WHITE);
        let width = keyboard.width() / 128.0;
        if instrument.is_some() {
            for pitch in 0..128u8 {
                let x = keyboard.x0 + f64::from(pitch) * width;
                let bounds = Rect::new(x, keyboard.y0, x + width, keyboard.y1);
                let dark = matches!(pitch % 12, 1 | 3 | 6 | 8 | 10);
                let pressed = self.pressed == Some(Command::DlsKey(pitch));
                let eligible = region
                    .as_ref()
                    .is_some_and(|r| (r.keys[0]..=r.keys[1]).contains(&u16::from(pitch)));
                let color = match (dark, pressed, eligible) {
                    (_, true, _) => [117, 164, 226],
                    (true, _, _) => INK,
                    (_, _, true) => [220, 231, 251],
                    _ => WHITE,
                };
                marks.push(Mark::Rect(
                    Rect::new(bounds.x0, bounds.y0, bounds.x1 - 0.6, bounds.y1),
                    color,
                ));
                self.controls.push(Control::new(
                    Command::DlsKey(pitch),
                    bounds,
                    format!("MIDI key {pitch}"),
                ));
            }
        }

        for (x, width, command, label, enabled) in [
            (
                12.0,
                118.0,
                Command::DlsImportWave(owner),
                "Insert Wave…",
                true,
            ),
            (
                135.0,
                117.0,
                Command::DlsAddInstrument(owner, false),
                "Add Instrument",
                wave.is_some(),
            ),
            (
                257.0,
                (bounds.width() - 525.0).clamp(70.0, 220.0),
                Command::Menu(Menu::DlsWaves),
                wave.as_deref().unwrap_or("Wave pool"),
                wave.is_some(),
            ),
            (
                right - 244.0,
                112.0,
                Command::Wave(WaveCommand::Pool),
                "Open Pool Wave",
                wave.is_some(),
            ),
            (
                right - 127.0,
                127.0,
                Command::Wave(WaveCommand::Extract),
                "Create Wave Document",
                wave.is_some(),
            ),
        ] {
            self.control(
                marks,
                Control::new(command, rect(x, 111.0, width, 22.0), label).enabled(enabled),
            );
        }

        let table = Rect::new(
            bounds.x0 + 12.0,
            bounds.y0 + 140.0,
            bounds.x1 - 12.0,
            bounds.y1 - 90.0,
        );
        classic::sunken(marks, table, WHITE);
        let header = Rect::new(
            table.x0 + 1.0,
            table.y0 + 1.0,
            table.x1 - 1.0,
            table.y0 + 22.0,
        );
        classic::raised(marks, header, FACE);
        self.label(marks, "Region", header.x0 + 5.0, header.y0 + 1.0);
        self.control(
            marks,
            Control::new(
                Command::Menu(Menu::DlsRegionActions),
                Rect::new(
                    header.x1 - 115.0,
                    header.y0 + 1.0,
                    header.x1 - 2.0,
                    header.y1 - 1.0,
                ),
                "Region Actions…",
            )
            .enabled(instrument.is_some()),
        );
        self.label(marks, "Wave", header.x0 + 88.0, header.y0 + 1.0);
        self.label(
            marks,
            "Condition",
            header.x0 + header.width() * 0.66,
            header.y0 + 1.0,
        );
        for (index, row) in regions.into_iter().enumerate() {
            let y = header.y1 + index as f64 * 21.0;
            let bounds = Rect::new(header.x0, y, header.x1, y + 21.0);
            let condition = match row.condition {
                0 => "Unconditional",
                1 => "Match",
                2 => "Condition false",
                _ => "Unresolved",
            };
            let control = Control::new(
                Command::DlsRegion(row.index),
                bounds,
                format!("Region {}, {}, {condition}", row.index + 1, row.wave_name),
            )
            .row(region.as_ref().is_some_and(|r| r.index == row.index));
            let color = classic::row(
                marks,
                bounds,
                State {
                    enabled: true,
                    selected: control.selected,
                    focused: self.chrome_focus == Some(control.command),
                    pressed: self.pressed == Some(control.command) && bounds.contains(self.pointer),
                },
            );
            let condition_x = bounds.x0 + bounds.width() * 0.66;
            self.label_fit(
                marks,
                &format!("Region {}", row.index + 1),
                Rect::new(bounds.x0 + 5.0, y + 2.0, bounds.x0 + 84.0, bounds.y1),
                color,
            );
            self.label_fit(
                marks,
                &row.wave_name,
                Rect::new(bounds.x0 + 88.0, y + 2.0, condition_x - 3.0, bounds.y1),
                color,
            );
            self.label_fit(
                marks,
                condition,
                Rect::new(condition_x, y + 2.0, bounds.x1 - 3.0, bounds.y1),
                color,
            );
            self.controls.push(control);
        }
        if let Some(region) = region {
            self.label(marks, "Note Range", bounds.x0 + 14.0, bounds.y1 - 70.0);
            self.label(
                marks,
                "Velocity Range",
                bounds.x0 + bounds.width() * 0.5 + 10.0,
                bounds.y1 - 70.0,
            );
            self.label(
                marks,
                "Loop (frames)",
                bounds.x0 + bounds.width() * 0.5 + 10.0,
                bounds.y1 - 43.0,
            );
            let loop_frames = loop_draft.unwrap_or(region.loop_frames);
            for (index, value) in [
                u32::from(region.keys[0]),
                u32::from(region.keys[1]),
                u32::from(region.velocity[0]),
                u32::from(region.velocity[1]),
                loop_frames[0],
                loop_frames[1],
            ]
            .into_iter()
            .enumerate()
            {
                let bounds = self.dls_field_bounds(index);
                let mut control =
                    Control::new(Command::DlsRangeField(index), bounds, value.to_string());
                control.widget = Widget::Field;
                self.control(marks, control);
                if field == Some(index) && self.focus == NAME {
                    self.paint_field(marks, bounds, true, &self.window.clone());
                }
            }
            self.label(
                marks,
                &format!(
                    "Root {}   Key Group {}{}",
                    region.unity_note,
                    region.key_group,
                    if region.options & 1 != 0 {
                        "   Allow Note Overlap"
                    } else {
                        ""
                    }
                ),
                bounds.x0 + 14.0,
                bounds.y1 - 47.0,
            );
        }
        self.label_fit(marks, &format!("DLS audition: {eligible} eligible, {mismatches} condition false, {unresolved} unresolved"),
            rect(12.0, bounds.height() - 21.0, bounds.width() - 20.0, 19.0), INK);
    }

    fn paint_band_child(&mut self, marks: &mut Vec<Mark>) {
        let Some(child) = &self.band_child else {
            return;
        };
        let frame = self.band_child_bounds();
        let table = self.band_table_bounds();
        let mixer = self.band_mixer_bounds();
        let travel = mixer.inset(-vello_gpu::kurbo::Insets::uniform_xy(12.0, 10.0));
        let visible = self.visible_band_rows();
        let offset = child
            .scroll
            .min(child.instruments.len().saturating_sub(visible));
        let selected = child.selected;
        let selected_values = child
            .instrument()
            .map(|i| (self.band_mix_values(i), i.keys, i.flags));
        let rows: Vec<_> = child
            .instruments
            .iter()
            .skip(offset)
            .take(visible)
            .cloned()
            .collect();
        let mut markers: Vec<_> = child
            .instruments
            .iter()
            .filter(|i| i.flags & 1 != 0)
            .map(|i| (i.pchannel, self.band_mix_values(i)))
            .collect();
        markers.sort_by_key(|(channel, _)| Some(*channel) == selected);
        let title = format!(
            "Band: {} – {}",
            self.workspace.name(Some(child.owner)),
            child.name
        );
        self.controls
            .retain(|control| !frame.contains(control.bounds.center()));
        classic::raised(marks, frame, FACE);
        let caption = Rect::new(
            frame.x0 + 3.0,
            frame.y0 + 3.0,
            frame.x1 - 3.0,
            frame.y0 + 24.0,
        );
        classic::title(marks, caption, true);
        self.label_fit(marks, &title, caption.inset(-5.0), WHITE);
        let close = Rect::new(
            caption.x1 - 21.0,
            caption.y0 + 2.0,
            caption.x1 - 4.0,
            caption.y1 - 2.0,
        );
        self.control(marks, Control::new(Command::CloseBand, close, "×"));

        classic::sunken(marks, table, WHITE);
        let header = Rect::new(
            table.x0 + 1.0,
            table.y0 + 1.0,
            table.x1 - 1.0,
            table.y0 + 24.0,
        );
        classic::raised(marks, header, FACE);
        let columns = [0.0, 0.102, 0.306, 0.552, 0.642, 0.752, 1.0];
        let column = |index: usize, rect: Rect| {
            Rect::new(
                rect.x0 + rect.width() * columns[index] + 3.0,
                rect.y0 + 2.0,
                rect.x0 + rect.width() * columns[index + 1] - 3.0,
                rect.y1,
            )
        };
        for (index, label) in ["PCh#", "PCh Name", "Instrument", "Oct", "Trans", "Priority"]
            .into_iter()
            .enumerate()
        {
            self.label_fit(marks, label, column(index, header), INK);
        }
        for (index, i) in rows.into_iter().enumerate() {
            let y = header.y1 + index as f64 * 18.0;
            let bounds = Rect::new(table.x0 + 1.0, y, table.x1 - 1.0, y + 18.0);
            let highlight = Some(i.pchannel) == selected;
            let mut control = Control::new(
                Command::BandRow(i.pchannel),
                bounds,
                format!("PChannel {} {}", i.pchannel + 1, i.name),
            )
            .row(highlight);
            let color = classic::row(
                marks,
                bounds,
                State {
                    enabled: true,
                    focused: self.chrome_focus == Some(control.command),
                    pressed: self.pressed == Some(control.command) && bounds.contains(self.pointer),
                    selected: highlight,
                },
            );
            let shift = if i.flags & 0x80 != 0 { i.transpose } else { 0 };
            let priority = if i.flags & 0x2000 != 0 {
                i.priority.to_string()
            } else {
                "Standard".into()
            };
            for (col, value) in [
                (i.pchannel + 1).to_string(),
                (i.pchannel + 1).to_string(),
                i.name,
                (shift / 12).to_string(),
                if shift % 12 == 0 {
                    "None".into()
                } else {
                    (shift % 12).to_string()
                },
                priority,
            ]
            .into_iter()
            .enumerate()
            {
                let ink = if !highlight && col == 2 && i.flags & 1 == 0 {
                    classic::SHADOW
                } else {
                    color
                };
                self.label_fit(marks, &value, column(col, bounds), ink);
            }
            control.selected = highlight;
            self.controls.push(control);
        }
        classic::sunken(marks, mixer, [191, 191, 191]);
        for x in ((mixer.x0 + 8.0).ceil() as i32..mixer.x1.floor() as i32).step_by(8) {
            let x = f64::from(x);
            marks.push(Mark::Rect(
                Rect::new(x, mixer.y0, x + 1.0, mixer.y1),
                [155, 155, 155],
            ));
        }
        for y in ((mixer.y0 + 8.0).ceil() as i32..mixer.y1.floor() as i32).step_by(8) {
            let y = f64::from(y);
            marks.push(Mark::Rect(
                Rect::new(mixer.x0, y, mixer.x1, y + 1.0),
                [155, 155, 155],
            ));
        }
        let mix_point = |pan: u8, volume: u8| {
            Point::new(
                travel.x0 + travel.width() * f64::from(pan) / 127.0,
                travel.y1 - travel.height() * f64::from(volume) / 127.0,
            )
        };
        let mid = mix_point(63, 63);
        marks.push(Mark::Rect(
            Rect::new(mid.x, mixer.y0, mid.x + 1.0, mixer.y1),
            [142, 137, 92],
        ));
        marks.push(Mark::Rect(
            Rect::new(mixer.x0, mid.y, mixer.x1, mid.y + 1.0),
            [142, 137, 92],
        ));
        for (channel, (pan, volume)) in markers {
            let label = (channel + 1).to_string();
            let mark = Rect::from_center_size(mix_point(pan, volume), (24.0, 20.0));
            let active = selected == Some(channel);
            classic::raised(marks, mark, if active { [213, 39, 35] } else { FACE });
            self.label_fit(
                marks,
                &label,
                mark.inset(-4.0),
                if active { WHITE } else { INK },
            );
            self.controls.push(Control::new(
                Command::BandMix(channel),
                mark,
                format!("PChannel {label} Pan {pan} Volume {volume}"),
            ));
        }
        let tools = table.y1 + 7.0;
        self.control(
            marks,
            Control::new(
                Command::EditBandChannels,
                Rect::from_origin_size((table.x0, tools), (165.0, 22.0)),
                "Add/Remove PChannels",
            ),
        );
        for (x, command, label) in [
            (170.0, Command::Menu(Menu::BandPatch), "Instrument"),
            (266.0, Command::ChooseDls, "Assign DLS…"),
        ] {
            self.control(
                marks,
                Control::new(
                    command,
                    Rect::from_origin_size((table.x0 + x, tools), (91.0, 22.0)),
                    label,
                )
                .enabled(selected.is_some()),
            );
        }
        let keys = Rect::new(table.x0, frame.y1 - 40.0, mixer.x1, frame.y1 - 9.0);
        self.label(marks, "DLS Download Keys (0–127)", keys.x0, keys.y0 - 19.0);
        for (index, (enabled, label)) in [(true, "All Keys"), (false, "No Keys")]
            .into_iter()
            .enumerate()
        {
            let x = keys.x1 - 132.0 + index as f64 * 67.0;
            self.control(
                marks,
                Control::new(
                    Command::BandKeys(enabled),
                    Rect::from_origin_size((x, keys.y0 - 23.0), (63.0, 20.0)),
                    label,
                )
                .enabled(selected.is_some()),
            );
        }
        if let Some(((pan, volume), mask, flags)) = selected_values {
            let pan = match pan {
                63 => "C".into(),
                0..63 => format!("L{}", 63 - pan),
                _ => format!("R{}", pan - 63),
            };
            self.label(
                marks,
                &format!("Pan {pan}   Vol {volume}"),
                table.x0 + 367.0,
                tools + 2.0,
            );
            let width = keys.width() / 128.0;
            for key in 0..128 {
                let dark = matches!(key % 12, 1 | 3 | 6 | 8 | 10);
                let marked = flags & 0x10 != 0 && mask[key / 32] & (1 << (key % 32)) != 0;
                let color = match (dark, marked) {
                    (true, true) => [96, 124, 164],
                    (false, true) => [168, 194, 232],
                    (true, false) => INK,
                    (false, false) => WHITE,
                };
                let x = keys.x0 + key as f64 * width;
                marks.push(Mark::Rect(
                    Rect::new(x, keys.y0, x + width - 0.5, keys.y1),
                    color,
                ));
            }
        }
    }

    fn paint_band_channels(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::BandChannels(form)) = &self.dialog else {
            return;
        };
        let (channels, selected, scroll, text, add_enabled) = (
            form.channels.clone(),
            form.selected,
            form.scroll,
            form.input.clone(),
            self.pending_band_channel(form).is_some(),
        );
        let panel = self.band_channels_bounds();
        let rect = |x, y, width, height| {
            Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, height))
        };
        self.paint_dialog_frame(marks, panel, "Add/Remove PChannels");
        self.label(marks, "PChannels", panel.x0 + 14.0, panel.y0 + 32.0);
        let list = rect(14.0, 52.0, 150.0, 138.0);
        classic::sunken(marks, list, WHITE);
        for (row, value) in channels.into_iter().skip(scroll).take(7).enumerate() {
            self.control(
                marks,
                Control::new(
                    Command::BandChannelSelect(value),
                    rect(17.0, 55.0 + row as f64 * 19.0, 144.0, 19.0),
                    (value + 1).to_string(),
                )
                .row(selected == Some(value)),
            );
        }
        self.label(marks, "Add PChannel", panel.x0 + 187.0, panel.y0 + 34.0);
        let input = self.band_channel_input_bounds();
        self.label(marks, "PChannel", panel.x0 + 172.0, input.y0 + 2.0);
        let mut field = Control::new(Command::BandChannelInput, input, text);
        field.widget = Widget::Field;
        self.control(marks, field);
        if self.focus == NAME {
            self.paint_field(marks, input, true, &self.window.clone());
        }
        self.control(
            marks,
            Control::new(
                Command::BandChannelAdd,
                rect(229.0, 95.0, 94.0, 22.0),
                "Add",
            )
            .enabled(add_enabled),
        );
        self.control(
            marks,
            Control::new(
                Command::BandChannelRemove,
                rect(14.0, 194.0, 150.0, 20.0),
                "Remove Selected",
            )
            .enabled(selected.is_some()),
        );
        self.control(
            marks,
            Control::new(
                Command::Answer(Answer::Ok),
                rect(181.0, 194.0, 79.0, 20.0),
                "OK",
            ),
        );
        self.control(
            marks,
            Control::new(
                Command::Answer(Answer::Cancel),
                rect(270.0, 194.0, 75.0, 20.0),
                "Cancel",
            ),
        );
    }

    fn paint_dls_choice(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::ChooseDls(form)) = &self.dialog else {
            return;
        };
        let collection = form.collection;
        let popup = form.popup;
        let collection_scroll = form.collection_scroll;
        let collections = form.collections.clone();
        let instruments: Vec<_> = form
            .instruments
            .iter()
            .skip(form.scroll)
            .take(7)
            .cloned()
            .collect();
        let selected = form.instrument;
        let patch = form
            .instruments
            .iter()
            .find(|i| Some(i.index) == selected)
            .map_or(form.original_patch, |i| {
                (i.bank & 0x8000_0000) | ((i.bank & 0x7f7f) << 8) | (i.program & 127)
            });
        let panel = self.dls_choice_bounds();
        let rect = |x, y, width, height| {
            Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, height))
        };
        self.paint_dialog_frame(marks, panel, "Choose DLS Instrument");
        self.label(marks, "DLS Collections", panel.x0 + 15.0, panel.y0 + 31.0);
        let name = collections
            .iter()
            .find(|(id, _)| Some(*id) == collection)
            .map_or("", |(_, label)| label);
        self.control(
            marks,
            Control::new(Command::DlsCollections, rect(15.0, 52.0, 360.0, 22.0), name)
                .enabled(!collections.is_empty()),
        );
        self.label(marks, "Instruments", panel.x0 + 15.0, panel.y0 + 81.0);
        classic::sunken(marks, rect(15.0, 100.0, 360.0, 135.0), WHITE);
        for (row, instrument) in instruments.into_iter().enumerate() {
            self.control(
                marks,
                Control::new(
                    Command::DlsInstrument(instrument.index),
                    rect(17.0, 101.0 + row as f64 * 19.0, 356.0, 19.0),
                    instrument.name,
                )
                .row(Some(instrument.index) == selected),
            );
        }
        for (index, (label, value)) in [
            ("Bank Hi", (patch >> 16) & 127),
            ("Bank Lo", (patch >> 8) & 127),
            ("Patch", patch & 127),
        ]
        .into_iter()
        .enumerate()
        {
            self.label(
                marks,
                &format!("{label} {value}"),
                panel.x0 + 15.0 + index as f64 * 68.0,
                panel.y0 + 244.0,
            );
        }
        self.control(
            marks,
            Control::new(
                Command::Answer(Answer::Ok),
                rect(225.0, 241.0, 71.0, 22.0),
                "OK",
            )
            .enabled(collection.is_some() && selected.is_some()),
        );
        self.control(
            marks,
            Control::new(
                Command::Answer(Answer::Cancel),
                rect(304.0, 241.0, 71.0, 22.0),
                "Cancel",
            ),
        );
        if popup {
            let list = rect(
                15.0,
                74.0,
                360.0,
                collections.len().min(8) as f64 * 19.0 + 4.0,
            );
            classic::raised(marks, list, FACE);
            self.controls
                .retain(|control| !list.contains(control.bounds.center()));
            for (index, (id, name)) in collections
                .into_iter()
                .skip(collection_scroll)
                .take(8)
                .enumerate()
            {
                self.control(
                    marks,
                    Control::new(
                        Command::DlsCollection(id),
                        rect(17.0, 76.0 + index as f64 * 19.0, 356.0, 19.0),
                        name,
                    )
                    .row(Some(id) == collection),
                );
            }
        }
    }

    fn paint_note_batch(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::NoteBatch(form)) = &self.dialog else {
            return;
        };
        let (options, values, field, popup, has_selection) = (
            form.options,
            form.values.clone(),
            form.field,
            form.popup,
            form.has_selection,
        );
        let enabled = std::array::from_fn::<_, 5, _>(|field| form.field_enabled(field));
        let ready = self.note_batch_valid(form);
        let velocity = options.velocity;
        let panel = self.note_batch_rect(velocity);
        let rect = |x, y, width, height| {
            Rect::from_origin_size((panel.x0 + x, panel.y0 + y), (width, height))
        };
        let title = if velocity {
            "Edit Velocity"
        } else {
            "Quantize"
        };
        self.paint_dialog_frame(marks, panel, title);
        let group = rect(12.0, 34.0, 290.0, 83.0);
        classic::sunken(marks, group, classic::PANEL);
        let target = rect(21.0, 26.0, if velocity { 126.0 } else { 94.0 }, 18.0);
        marks.push(Mark::Rect(target, classic::PANEL));
        self.label(
            marks,
            if velocity {
                "Edit Velocity Target"
            } else {
                "Quantize Target"
            },
            target.x0 + 3.0,
            target.y0,
        );
        for (index, label) in ["Selected Notes", "Part", "All Parts in Sequence"]
            .into_iter()
            .enumerate()
        {
            let target = index as u8 + 1;
            let mut control = Control::new(
                Command::NoteBatchTarget(target),
                rect(22.0, 44.0 + index as f64 * 22.0, 254.0, 21.0),
                label,
            )
            .enabled(target != 1 || has_selection);
            control.widget = Widget::Radio;
            control.selected = options.target == target;
            self.control(marks, control);
        }
        for (answer, label, y) in [(Answer::Ok, "OK", 43.0), (Answer::Cancel, "Cancel", 72.0)] {
            self.control(
                marks,
                Control::new(Command::Answer(answer), rect(344.0, y, 101.0, 23.0), label)
                    .enabled(ready || answer == Answer::Cancel),
            );
        }
        if velocity {
            for (limit, label, y) in [(false, "Offset", 130.0), (true, "Limit Range", 177.0)] {
                let mut control = Control::new(
                    Command::NoteBatchLimit(limit),
                    rect(12.0, y, 93.0, 22.0),
                    label,
                );
                control.widget = Widget::Radio;
                control.selected = options.limit == limit;
                self.control(marks, control);
            }
            for (percent, label, y) in [(true, "%", 123.0), (false, "linear", 147.0)] {
                let mut control = Control::new(
                    Command::NoteBatchPercent(percent),
                    rect(341.0, y, 99.0, 22.0),
                    label,
                )
                .enabled(!options.limit);
                control.widget = Widget::Radio;
                control.selected = options.percent == percent;
                self.control(marks, control);
            }
        } else {
            classic::sunken(marks, rect(12.0, 134.0, 290.0, 44.0), classic::PANEL);
            let caption = rect(21.0, 126.0, 50.0, 17.0);
            marks.push(Mark::Rect(caption, classic::PANEL));
            self.label(marks, "Change", caption.x0 + 3.0, caption.y0);
            for (duration, label, x, selected) in [
                (false, "Start Time(s)", 21.0, options.starts),
                (true, "Duration(s)", 155.0, options.durations),
            ] {
                let mut control = Control::new(
                    Command::NoteBatchChange(duration),
                    rect(x, 149.0, 136.0, 22.0),
                    label,
                );
                control.widget = Widget::Check;
                control.selected = selected;
                self.control(marks, control);
            }
            self.label(marks, "Divide Beat into", panel.x0 + 13.0, panel.y0 + 196.0);
            self.control(
                marks,
                Control::new(
                    Command::NoteBatchDivisions,
                    rect(118.0, 191.0, 80.0, 23.0),
                    options.divisions.to_string(),
                ),
            );
        }
        let visible = if velocity { 0..4 } else { 4..5 };
        for index in visible {
            let bounds = self.note_batch_field_rect(velocity, index);
            self.label_color(
                marks,
                BATCH_FIELDS[index],
                bounds.x0 - if index == 4 { 62.0 } else { 36.0 },
                bounds.y0 + 3.0,
                if enabled[index] { INK } else { classic::SHADOW },
            );
            let mut control = Control::new(Command::NoteBatchField(index), bounds, &values[index])
                .enabled(enabled[index]);
            control.widget = Widget::Field;
            self.control(marks, control);
            if field == Some(index) && self.focus == NAME && enabled[index] {
                self.paint_field(marks, bounds, true, &self.window.clone());
            }
            for up in [true, false] {
                let y = bounds.y0 + if up { 0.0 } else { 11.0 };
                self.control(
                    marks,
                    Control::new(
                        Command::NoteBatchStep(index, up),
                        Rect::new(bounds.x1, y, bounds.x1 + 15.0, y + 11.0),
                        if up { "Increase" } else { "Decrease" },
                    )
                    .enabled(enabled[index]),
                );
            }
        }
        if popup {
            let list = rect(118.0, 191.0 - 154.0, 195.0, 154.0);
            classic::raised(marks, list, FACE);
            self.controls
                .retain(|control| !list.contains(control.bounds.center()));
            for index in 0..24 {
                let value = index + 1;
                let x = list.x0 + 2.0 + f64::from(index / 8) * 64.0;
                let y = list.y0 + 2.0 + f64::from(index % 8) * 19.0;
                let symbol = match value {
                    1 => "  ♩",
                    2 | 3 => "  ♪",
                    4 | 6 => "  ♬",
                    _ => "",
                };
                self.control(
                    marks,
                    Control::new(
                        Command::NoteBatchDivision(value),
                        Rect::from_origin_size((x, y), (63.0, 19.0)),
                        format!("{value}{symbol}"),
                    )
                    .row(options.divisions == value),
                );
            }
        }
    }

    fn paint_audio_range(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::AudioRange(form)) = &self.dialog else {
            return;
        };
        let (field, values, error, rate, popup) = (
            form.field,
            form.values.clone(),
            form.error.clone(),
            form.rate,
            form.popup,
        );
        let rect = self.sections.tempo_dialog;
        self.paint_dialog_frame(marks, rect, "Export Audio");
        for (index, label) in RANGE_FIELDS.into_iter().enumerate() {
            let bounds = self.sections.tempo_fields[index];
            self.label(marks, label, rect.x0 + 15.0, bounds.y0 + 3.0);
            if index == field {
                self.paint_field(marks, bounds, true, &self.window.clone());
            } else {
                let mut control =
                    Control::new(Command::AudioRangeField(index), bounds, &values[index]);
                control.widget = Widget::Field;
                self.control(marks, control);
            }
        }
        let anchor = self.sections.tempo_fields[2];
        self.label(marks, "Sample Rate", rect.x0 + 15.0, anchor.y0 + 3.0);
        self.control(
            marks,
            Control::new(Command::AudioRangeRates, anchor, rate.to_string()),
        );
        if let Some(error) = error {
            self.label_fit(
                marks,
                &error,
                Rect::new(
                    rect.x0 + 15.0,
                    rect.y0 + 136.0,
                    rect.x1 - 15.0,
                    rect.y0 + 156.0,
                ),
                [115, 0, 0],
            );
        }
        for (answer, caption, left, right) in [
            (Answer::Ok, "Choose File…", 201.0, 100.0),
            (Answer::Cancel, "Cancel", 94.0, 13.0),
        ] {
            self.control(
                marks,
                Control::new(
                    Command::Answer(answer),
                    Rect::new(
                        rect.x1 - left,
                        rect.y1 - 35.0,
                        rect.x1 - right,
                        rect.y1 - 11.0,
                    ),
                    caption,
                ),
            );
        }
        if popup {
            let bounds = Rect::new(anchor.x0, anchor.y1, anchor.x1, anchor.y1 + 61.0);
            classic::raised(marks, bounds, FACE);
            self.controls
                .retain(|control| !bounds.contains(control.bounds.center()));
            for (index, choice) in RANGE_RATES.into_iter().enumerate() {
                let top = bounds.y0 + 2.0 + index as f64 * 19.0;
                self.control(
                    marks,
                    Control::new(
                        Command::ChooseAudioRate(choice),
                        Rect::new(bounds.x0 + 2.0, top, bounds.x1 - 2.0, top + 19.0),
                        choice.to_string(),
                    )
                    .row(choice == rate),
                );
            }
        }
    }

    fn sync_playback_position(&mut self) -> Result<(), String> {
        if !self.playing {
            return Ok(());
        }
        let status = self.session.audio_status()?;
        if let Some((token, document)) = self.session.script_primary()?
            && token != self.last_script_launch
        {
            self.last_script_launch = token;
            self.workspace.sounding = Some(document);
            self.workspace.primary = Some(document);
        }
        self.transport_status = status;
        self.playhead = status.tick;
        if status.playing
            || self
                .pending_start
                .is_some_and(|date| Instant::now() >= date)
        {
            self.pending_start = None;
        }
        self.playing = status.playing || self.pending_start.is_some();
        let follow = !self.workspace.hold_edit_cursor;
        if let Some(id) = self.workspace.sounding {
            if follow || !self.playing {
                self.update_vertical_playhead(id, status.tick, self.playing);
            }
            if let Some(win) = self
                .workspace
                .windows
                .iter_mut()
                .find(|win| win.id == id)
                .or_else(|| self.workspace.closed_windows.get_mut(&id))
            {
                if follow || !self.playing {
                    win.transport_elapsed = status.transport_elapsed;
                }
                if !self.playing && follow {
                    win.cursor = if status.transport_ended {
                        0
                    } else {
                        status.tick
                    };
                    if status.transport_ended {
                        win.start_tick = 0.0;
                    }
                    if self.workspace.active == Some(id) {
                        self.cursor = win.cursor;
                        self.start_tick = win.start_tick;
                    }
                }
            }
            if follow && self.playing && self.workspace.active == Some(id) {
                let extent = self.sections.timeline.width() * QUARTER as f64 / self.pixels_per_beat;
                let tick = status.tick as f64;
                if tick < self.start_tick || tick >= self.start_tick + extent {
                    self.start_tick = (tick - extent * 0.1).max(0.0);
                    self.clamp_scroll();
                    if let Some(win) = self.workspace.window_mut(id) {
                        win.start_tick = self.start_tick;
                    }
                }
            }
        }
        if !self.playing {
            self.workspace.sounding = None;
            if self.pending_stop.take().is_some() {
                self.status = format!("Stopped at {} ticks", status.tick);
            }
        }
        Ok(())
    }

    fn transport_display(&self) -> Result<String, String> {
        let Some(id) = self.workspace.active.or(self.workspace.primary) else {
            return Ok(String::new());
        };
        let (elapsed, offset) = if self.playing
            && !self.workspace.hold_edit_cursor
            && self.workspace.sounding == Some(id)
        {
            (
                self.transport_status.transport_elapsed,
                self.transport_status.transport_offset,
            )
        } else {
            let win = self.workspace.window(id);
            let cursor = if self.workspace.active == Some(id) {
                self.cursor
            } else {
                win.map_or(0, |win| win.cursor)
            };
            (
                win.map_or(0.0, |win| win.transport_elapsed),
                self.session.score_seconds(id, cursor)?,
            )
        };
        Ok(format!(
            "   Elapsed {}   Offset {}",
            transport_time(elapsed),
            transport_time(offset)
        ))
    }
}

fn transport_time(seconds: f64) -> String {
    let millis = (seconds * 1000.0).round() as u64;
    format!(
        "{:02}:{:02}:{:02}.{:03}",
        millis / 3_600_000,
        millis / 60_000 % 60,
        millis / 1_000 % 60,
        millis % 1_000
    )
}
