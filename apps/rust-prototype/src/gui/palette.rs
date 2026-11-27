use super::*;
use crate::drawing::Mark;

const FIELD: Rect = Rect::new(76.0, 55.0, 318.0, 79.0);
const BOUNDS: Rect = Rect::new(0.0, 0.0, 328.0, 166.0);

pub(super) struct PropertiesPanel {
    pub(super) window: Arc<Window>,
    drawing: Drawing,
    access: accesskit_winit::Adapter,
    controls: Vec<Control>,
    pointer: Point,
    pressed: Option<Command>,
    visible: bool,
    bounds: Rect,
}

impl PropertiesPanel {
    fn open(
        events: &ActiveEventLoop,
        proxy: EventLoopProxy<accesskit_winit::Event>,
        owner: &Window,
        cpu: bool,
        saved_position: Option<(f64, f64)>,
    ) -> Result<Self, String> {
        let mut attributes = Window::default_attributes()
            .with_title("Properties")
            .with_inner_size(LogicalSize::new(BOUNDS.width(), BOUNDS.height()))
            .with_decorations(false)
            .with_resizable(false)
            .with_visible(false);
        if let Ok(position) = owner.outer_position() {
            let scale = owner.scale_factor();
            let position = position.to_logical::<f64>(scale);
            let size = owner.inner_size().to_logical::<f64>(scale);
            let (x, y) = saved_position.unwrap_or((size.width - BOUNDS.width() - 12.0, 138.0));
            attributes = attributes.with_position(LogicalPosition::new(
                position.x + x.clamp(0.0, size.width - 40.0),
                position.y + y.clamp(0.0, size.height - 26.0),
            ));
        }
        let window = Arc::new(
            events
                .create_window(attributes)
                .map_err(|error| error.to_string())?,
        );
        let access = accesskit_winit::Adapter::with_event_loop_proxy(events, &window, proxy);
        window.set_visible(true);
        let (drawing, _) = Drawing::new(window.clone(), cpu)?;
        #[cfg(target_os = "macos")]
        crate::bridge::attach_palette(owner, &window);
        window.request_redraw();
        Ok(Self {
            window,
            drawing,
            access,
            controls: Vec::new(),
            pointer: Point::ZERO,
            pressed: None,
            visible: true,
            bounds: BOUNDS,
        })
    }

    fn action_at(&self) -> Option<Command> {
        self.controls
            .iter()
            .rev()
            .find(|control| control.enabled && control.bounds.contains(self.pointer))
            .map(|control| control.command)
    }

    fn paint(&mut self, views: &mut Views) -> Result<(), String> {
        let mut bounds = BOUNDS;
        if views.curve_for_properties().is_some() {
            bounds.y1 = super::controllers::CURVE_PROPERTIES_HEIGHT;
        } else if views.workspace.properties_page == PropertiesPage::Loop {
            bounds.y1 = super::loop_properties::LOOP_PROPERTIES_HEIGHT;
        } else if views.workspace.properties_page == PropertiesPage::Boundary {
            bounds.y1 = super::segment_timing::BOUNDARY_PROPERTIES_HEIGHT;
        } else if views.workspace.properties_page == PropertiesPage::Segment
            && views.workspace.properties.is_some()
        {
            bounds.y1 = 231.0;
        }
        if bounds != self.bounds {
            self.bounds = bounds;
            let _ = self
                .window
                .request_inner_size(LogicalSize::new(bounds.width(), bounds.height()));
        }
        let mut marks: Vec<Mark> = Vec::new();
        let main_controls = std::mem::take(&mut views.controls);
        let main_pointer = std::mem::replace(&mut views.pointer, self.pointer);
        let main_pressed = std::mem::replace(&mut views.pressed, self.pressed);
        views.paint_properties_at(&mut marks, bounds, FIELD, &self.window);
        self.controls = std::mem::replace(&mut views.controls, main_controls);
        views.pointer = main_pointer;
        views.pressed = main_pressed;

        let size = self.window.inner_size();
        let scale = self.window.scale_factor();
        self.window.pre_present_notify();
        if let Err(error) = self.drawing.draw(size, scale, &marks) {
            if matches!(self.drawing, Drawing::Cpu(_)) {
                return Err(error);
            }
            self.drawing = Drawing::cpu(self.window.clone())?;
            self.window.request_redraw();
        }
        self.update_accessibility(views);
        Ok(())
    }

    fn update_accessibility(&mut self, views: &Views) {
        let scale = self.window.scale_factor();
        let bounds = |rect: Rect| {
            accesskit::Rect::new(
                rect.x0 * scale,
                rect.y0 * scale,
                rect.x1 * scale,
                rect.y1 * scale,
            )
        };
        let mut nodes = Vec::new();
        let mut focus = NodeId(0);
        if views.workspace.properties.is_some()
            && views.dialog.is_none()
            && views.curve_for_properties().is_none()
            && views.workspace.properties_page != PropertiesPage::Loop
            && views.workspace.properties_page != PropertiesPage::Boundary
        {
            let mut name = Node::new(Role::TextInput);
            name.set_label(if views.workspace.properties_page == PropertiesPage::Info {
                "Segment Subject"
            } else {
                "Segment name"
            });
            name.set_value(if views.start_field.is_some() {
                views.workspace.name(views.workspace.properties).to_owned()
            } else {
                views.editor.text().to_string()
            });
            name.set_bounds(bounds(FIELD));
            name.add_action(Action::Focus);
            nodes.push((NodeId(1), name));
            if views.focus == NAME && views.start_field.is_none() {
                focus = NodeId(1);
            }
        }
        for (index, control) in self.controls.iter().enumerate() {
            let id = NodeId(index as u64 + 2);
            let role = match control.command {
                Command::SelectTab(_) | Command::CurveTab(_) => Role::Tab,
                Command::CurveField(_) | Command::LoopField(_) | Command::StartField(_) => {
                    Role::TextInput
                }
                Command::CurveOptions(_) => Role::ComboBox,
                Command::BoundaryModes => Role::ComboBox,
                Command::BoundaryMode(_) => Role::ListBoxOption,
                Command::BoundaryValidStart(_)
                | Command::BoundaryTiming(_)
                | Command::BoundaryCutOff(_) => Role::RadioButton,
                Command::CurveShape(_) | Command::CurveValueSource(_) => Role::ListBoxOption,
                Command::CurveReset
                | Command::LoopInfinite
                | Command::LoopClock
                | Command::BoundaryMarker
                | Command::BoundaryDefaults
                | Command::ExtendPrimaryMeter
                | Command::UseEmbeddedAudioPath => Role::CheckBox,
                _ => Role::Button,
            };
            let mut node = Node::new(role);
            node.set_label(match control.command {
                Command::ShowProperties => "Close Properties",
                Command::CurveField(field) => Views::curve_field_label(field),
                Command::LoopField(field) => Views::loop_field_label(field),
                Command::StartField(field) => Views::start_field_label(field),
                Command::LoopClock => "Clock Time Looping",
                _ => control.label.as_str(),
            });
            node.set_bounds(bounds(control.bounds));
            if matches!(role, Role::Tab | Role::ListBoxOption) {
                node.set_selected(control.selected);
            }
            if control.command == Command::BoundaryModes {
                node.set_expanded(views.boundary_popup);
            }
            if matches!(role, Role::CheckBox | Role::RadioButton) {
                node.set_toggled(if control.selected {
                    accesskit::Toggled::True
                } else {
                    accesskit::Toggled::False
                });
            }
            if let Command::CurveField(field) = control.command {
                if views.focus == NAME && views.curve_field == Some(field) {
                    focus = id;
                    node.set_value(views.editor.text().to_string());
                } else {
                    node.set_value(&control.label);
                }
            }
            if let Command::LoopField(field) = control.command {
                if views.focus == NAME && views.loop_field == Some(field) {
                    focus = id;
                    node.set_value(views.editor.text().to_string());
                } else {
                    node.set_value(&control.label);
                }
            }
            if let Command::StartField(field) = control.command {
                if views.focus == NAME && views.start_field == Some(field) {
                    focus = id;
                    node.set_value(views.editor.text().to_string());
                } else {
                    node.set_value(&control.label);
                }
            }
            if control.enabled {
                node.add_action(Action::Focus);
                node.add_action(Action::Click);
            } else {
                node.set_disabled();
            }
            if views.chrome_focus == Some(control.command) {
                focus = id;
            }
            nodes.push((id, node));
        }
        let mut root = Node::new(Role::Window);
        root.set_label("Properties");
        root.set_children(nodes.iter().map(|(id, _)| *id).collect::<Vec<_>>());
        nodes.push((NodeId(0), root));
        self.access.update_if_active(|| TreeUpdate {
            nodes,
            focus,
            tree: Some(TreeInfo::new(NodeId(0))),
            tree_id: TreeId::ROOT,
        });
    }

    fn event(&mut self, views: &mut Views, event: &WindowEvent) {
        self.access.process_event(&self.window, event);
        match event {
            WindowEvent::CloseRequested => views.command(Command::ShowProperties),
            WindowEvent::RedrawRequested => {
                if let Err(error) = self.paint(views) {
                    views.workspace.properties_floating = false;
                    views.report(Err(error), "");
                }
                return;
            }
            WindowEvent::Focused(false) => {
                views.cancel_composition();
                views.property_focus_lost();
                self.pressed = None;
                self.window.set_ime_allowed(false);
            }
            _ if views.dialog.is_some() => return,
            WindowEvent::Focused(true) => self.window.set_ime_allowed(
                views.focus == NAME && views.field_available() && views.field_ime_allowed(),
            ),
            WindowEvent::ModifiersChanged(modifiers) => views.modifiers = modifiers.state(),
            WindowEvent::CursorMoved { position, .. } => {
                let position = position.to_logical::<f64>(self.window.scale_factor());
                self.pointer = Point::new(position.x, position.y);
            }
            WindowEvent::MouseInput {
                button: MouseButton::Left,
                state,
                ..
            } => {
                match state {
                    ElementState::Pressed => {
                        self.pressed = self.action_at();
                        if views.boundary_popup
                            && !matches!(
                                self.pressed,
                                Some(Command::BoundaryModes | Command::BoundaryMode(_))
                            )
                        {
                            views.boundary_popup = false;
                        }
                        if let Some(command) = self.pressed {
                            views.focus_chrome(command);
                        } else if FIELD.contains(self.pointer)
                            && views.field_available()
                            && views.curve_for_properties().is_none()
                            && views.workspace.properties_page != PropertiesPage::Loop
                        {
                            let was_editing = views.focus == NAME;
                            if views.start_field.is_some() {
                                views.focus(TIMELINE);
                            }
                            views.focus(NAME);
                            if was_editing && views.composition.is_none() {
                                views
                                    .editor
                                    .driver(&mut views.fonts, &mut views.layouts)
                                    .move_to_point(
                                        (self.pointer.x - FIELD.x0 - 5.0) as f32,
                                        (self.pointer.y - FIELD.y0 - 3.0) as f32,
                                    );
                            }
                        } else if self.pointer.y < 24.0 {
                            let _ = self.window.drag_window();
                        }
                    }
                    ElementState::Released => {
                        if let Some(command) = self
                            .pressed
                            .take()
                            .filter(|command| Some(*command) == self.action_at())
                        {
                            views.command(command);
                        }
                    }
                }
                self.window.set_ime_allowed(
                    views.focus == NAME && views.field_available() && views.field_ime_allowed(),
                );
            }
            WindowEvent::KeyboardInput { event, .. } if event.state == ElementState::Pressed => {
                if event.logical_key == Key::Named(NamedKey::Tab) && views.composition.is_none() {
                    let mut targets: Vec<_> = self
                        .controls
                        .iter()
                        .filter(|control| {
                            control.enabled
                                && !matches!(
                                    control.command,
                                    Command::LoopStep(..) | Command::StartStep(..)
                                )
                        })
                        .map(|control| Some(control.command))
                        .collect();
                    if views.field_available()
                        && views.curve_for_properties().is_none()
                        && views.workspace.properties_page != PropertiesPage::Loop
                    {
                        targets.push(None);
                    }
                    views.focus_next(&targets, views.modifiers.shift_key());
                } else {
                    views.key(event.clone());
                }
                self.window.set_ime_allowed(
                    views.focus == NAME && views.field_available() && views.field_ime_allowed(),
                );
            }
            WindowEvent::Ime(event) => views.ime(event.clone()),
            WindowEvent::Resized(_)
            | WindowEvent::ScaleFactorChanged { .. }
            | WindowEvent::Occluded(false) => {}
            _ => return,
        }
        self.window.request_redraw();
        views.window.request_redraw();
    }
}

impl Views {
    pub(super) fn view_palette_event(&mut self, id: WindowId, event: &WindowEvent) -> bool {
        if self
            .palette
            .as_ref()
            .is_none_or(|panel| panel.window.id() != id)
        {
            return false;
        }
        let mut panel = self.palette.take().unwrap();
        panel.event(self, event);
        self.palette = Some(panel);
        true
    }

    pub(super) fn view_palette_access(&mut self, event: &accesskit_winit::Event) -> bool {
        if self
            .palette
            .as_ref()
            .is_none_or(|panel| panel.window.id() != event.window_id)
        {
            return false;
        }
        let mut panel = self.palette.take().unwrap();
        match &event.window_event {
            accesskit_winit::WindowEvent::InitialTreeRequested => panel.update_accessibility(self),
            accesskit_winit::WindowEvent::ActionRequested(request) if self.dialog.is_none() => {
                if request.target_node == NodeId(1)
                    && self.field_available()
                    && self.curve_for_properties().is_none()
                {
                    self.focus(NAME);
                    panel.window.set_ime_allowed(true);
                } else if let Some(control) = request
                    .target_node
                    .0
                    .checked_sub(2)
                    .and_then(|index| panel.controls.get(index as usize))
                    .filter(|control| control.enabled)
                {
                    self.focus_chrome(control.command);
                    if request.action == Action::Click
                        || matches!(control.command, Command::CurveField(_))
                    {
                        self.command(control.command);
                    }
                }
                panel.window.request_redraw();
                self.window.request_redraw();
            }
            _ => {}
        }
        self.palette = Some(panel);
        true
    }

    pub(super) fn update_palette(
        &mut self,
        events: &ActiveEventLoop,
        proxy: &EventLoopProxy<accesskit_winit::Event>,
        cpu: bool,
    ) {
        let wanted = self.workspace.properties_floating && self.workspace.properties_visible;
        if wanted && self.palette.is_none() && self.dialog.is_none() {
            match PropertiesPanel::open(
                events,
                proxy.clone(),
                &self.window,
                cpu || matches!(self.drawing, Drawing::Cpu(_)),
                self.workspace.properties_position,
            ) {
                Ok(panel) => self.palette = Some(panel),
                Err(error) => {
                    self.workspace.properties_floating = false;
                    self.report(Err(error), "");
                    self.window.request_redraw();
                }
            }
        } else if !wanted && self.palette.is_some() {
            self.remember_palette_position();
            self.close_palette();
            self.window.focus_window();
            self.window.request_redraw();
        } else if let Some(panel) = &mut self.palette {
            let visible = self.dialog.is_none();
            if panel.visible != visible {
                panel.visible = visible;
                panel.window.set_visible(visible);
                if visible {
                    panel.window.request_redraw();
                } else {
                    self.window.focus_window();
                }
            }
        }
    }

    pub(super) fn close_palette(&mut self) {
        if let Some(panel) = self.palette.take() {
            panel.window.set_ime_allowed(false);
            #[cfg(target_os = "macos")]
            {
                crate::bridge::deactivate_ime(&panel.window);
                crate::bridge::detach_palette(&panel.window);
            }
        }
    }

    pub(super) fn remember_palette_position(&mut self) {
        let Some(panel) = &self.palette else { return };
        if let (Ok(owner), Ok(palette)) =
            (self.window.outer_position(), panel.window.outer_position())
        {
            let scale = self.window.scale_factor();
            let owner = owner.to_logical::<f64>(scale);
            let palette = palette.to_logical::<f64>(scale);
            self.workspace.properties_position = Some((palette.x - owner.x, palette.y - owner.y));
        }
    }
}
