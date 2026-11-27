use super::*;
use crate::drawing::Mark;

const STRIP_HEIGHT: f64 = 73.0;

pub(super) struct SecondaryWindow {
    pub(super) window: Arc<Window>,
    drawing: Drawing,
    access: accesskit_winit::Adapter,
    controls: Vec<Control>,
    pointer: Point,
    pressed: Option<Command>,
    menu: Option<(Menu, Point)>,
    height: f64,
    visible: bool,
}

impl Drop for SecondaryWindow {
    fn drop(&mut self) {
        #[cfg(target_os = "macos")]
        crate::bridge::detach_palette(&self.window);
    }
}

impl SecondaryWindow {
    fn open(
        events: &ActiveEventLoop,
        proxy: EventLoopProxy<accesskit_winit::Event>,
        owner: &Window,
        position: Option<(f64, f64)>,
        cpu: bool,
    ) -> Result<Self, String> {
        let mut attributes = Window::default_attributes()
            .with_title("Secondary Segment Toolbar")
            .with_inner_size(LogicalSize::new(710.0, STRIP_HEIGHT))
            .with_min_inner_size(LogicalSize::new(326.0, STRIP_HEIGHT))
            .with_decorations(false)
            .with_visible(false);
        if let Ok(origin) = owner.outer_position() {
            let scale = owner.scale_factor();
            let origin = origin.to_logical::<f64>(scale);
            let (x, y) = position.unwrap_or((82.0, 120.0));
            attributes = attributes.with_position(LogicalPosition::new(origin.x + x, origin.y + y));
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
            menu: None,
            height: STRIP_HEIGHT,
            visible: true,
        })
    }

    fn with_controls<R>(&mut self, views: &mut Views, run: impl FnOnce(&mut Views) -> R) -> R {
        std::mem::swap(&mut views.controls, &mut self.controls);
        std::mem::swap(&mut views.pointer, &mut self.pointer);
        std::mem::swap(&mut views.pressed, &mut self.pressed);
        std::mem::swap(&mut views.menu, &mut self.menu);
        let width = self
            .window
            .inner_size()
            .to_logical::<f64>(self.window.scale_factor())
            .width;
        views.secondary_surface = Some(Rect::new(0.0, 0.0, width, STRIP_HEIGHT));
        let result = run(views);
        views.secondary_surface = None;
        std::mem::swap(&mut views.menu, &mut self.menu);
        std::mem::swap(&mut views.pressed, &mut self.pressed);
        std::mem::swap(&mut views.pointer, &mut self.pointer);
        std::mem::swap(&mut views.controls, &mut self.controls);
        result
    }

    fn paint(&mut self, views: &mut Views) -> Result<(), String> {
        let size = self.window.inner_size();
        let scale = self.window.scale_factor();
        let logical = size.to_logical::<f64>(scale);
        let mut marks = vec![Mark::Rect(
            Rect::new(0.0, 0.0, logical.width, logical.height),
            crate::classic::PANEL,
        )];
        self.with_controls(views, |views| {
            views.controls.clear();
            views.paint_secondaries(&mut marks);
            if let Some((menu, anchor)) = views.menu {
                views.controls.clear();
                views.paint_popup(&mut marks, logical, menu, anchor, None);
            }
        });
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
        let mut nodes = Vec::new();
        let mut focus = NodeId(0);
        for (index, control) in self.controls.iter().enumerate() {
            let id = NodeId(index as u64 + 1);
            let role = match control.command {
                Command::Menu(Menu::SecondaryTarget(_) | Menu::SecondaryBoundary(_)) => {
                    Role::ComboBox
                }
                Command::SecondaryTarget(..)
                | Command::SecondaryMotif(..)
                | Command::SecondaryBoundary(..) => Role::ListBoxOption,
                _ => Role::Button,
            };
            let mut node = Node::new(role);
            let name = match control.command {
                Command::PlaySecondary(slot) => format!("Play Secondary {}", slot + 1),
                Command::StopSecondary(slot) => format!("Stop Secondary {}", slot + 1),
                Command::SecondaryCount => "Number of Secondary slots".into(),
                Command::DockSecondaries => "Dock Secondary Segment Toolbar".into(),
                Command::SecondaryAudition(slot) => {
                    format!("Audition Options for Secondary {}", slot + 1)
                }
                _ => control.label.clone(),
            };
            node.set_label(name);
            let rect = control.bounds;
            node.set_bounds(accesskit::Rect::new(
                rect.x0 * scale,
                rect.y0 * scale,
                rect.x1 * scale,
                rect.y1 * scale,
            ));
            if matches!(role, Role::ListBoxOption) {
                node.set_selected(control.selected);
            }
            if control.enabled {
                node.add_action(Action::Focus);
                node.add_action(Action::Click);
                if views.chrome_focus == Some(control.command) {
                    focus = id;
                }
            } else {
                node.set_disabled();
            }
            nodes.push((id, node));
        }
        let mut root = Node::new(Role::Window);
        root.set_label("Secondary Segment Toolbar");
        root.set_children(nodes.iter().map(|node| node.0).collect::<Vec<_>>());
        nodes.push((NodeId(0), root));
        self.access.update_if_active(|| TreeUpdate {
            nodes,
            focus,
            tree: Some(TreeInfo::new(NodeId(0))),
            tree_id: TreeId::ROOT,
        });
    }

    fn resize_for_menu(&mut self, views: &Views) {
        let height = self.menu.map_or(STRIP_HEIGHT, |(menu, anchor)| {
            let rows = views.menu_items(menu).len().min(14);
            (anchor.y + 21.0 * rows as f64 + 8.0).max(STRIP_HEIGHT)
        });
        if height != self.height {
            self.height = height;
            let scale = self.window.scale_factor();
            let width = self.window.inner_size().to_logical::<f64>(scale).width;
            let _ = self
                .window
                .request_inner_size(LogicalSize::new(width, height));
        }
    }

    fn event(&mut self, views: &mut Views, event: &WindowEvent) {
        self.access.process_event(&self.window, event);
        match event {
            WindowEvent::CloseRequested => views.command(Command::DockSecondaries),
            WindowEvent::RedrawRequested => {
                if let Err(error) = self.paint(views) {
                    views.workspace.secondary_floating = false;
                    views.report(Err(error), "");
                }
                return;
            }
            WindowEvent::Moved(_) => remember_secondary_position(views, &self.window),
            WindowEvent::Focused(true) => {
                views.menu = None;
                views.submenu = None;
            }
            WindowEvent::Focused(false) => {
                self.pressed = None;
                self.menu = None;
                views.secondary_scroll_drag = None;
            }
            WindowEvent::ModifiersChanged(modifiers) => views.modifiers = modifiers.state(),
            WindowEvent::CursorMoved { position, .. } => {
                let position = position.to_logical::<f64>(self.window.scale_factor());
                self.pointer = Point::new(position.x, position.y);
                self.with_controls(views, Views::update_secondary_scroll_drag);
            }
            WindowEvent::MouseWheel { delta, .. } if views.dialog.is_none() => {
                self.with_controls(views, |views| views.wheel(*delta));
            }
            WindowEvent::MouseInput { button, state, .. } if views.dialog.is_none() => {
                let title_drag = self.with_controls(views, |views| {
                    let command = views
                        .controls
                        .iter()
                        .rev()
                        .find(|control| control.bounds.contains(views.pointer) && control.enabled)
                        .map(|control| control.command);
                    match (*button, *state) {
                        (MouseButton::Left, ElementState::Pressed) => {
                            if views.menu.is_none() && views.press_secondary_scrollbar() {
                                return false;
                            }
                            views.pressed = command;
                            if let Some(command) = command {
                                views.focus_chrome(command);
                            } else if views.menu.take().is_none() && views.pointer.y <= 24.0 {
                                return true;
                            }
                        }
                        (MouseButton::Left, ElementState::Released) => {
                            views.secondary_scroll_drag = None;
                            if let Some(command) = views
                                .pressed
                                .take()
                                .filter(|pressed| Some(*pressed) == command)
                            {
                                views.command(command);
                            }
                        }
                        (MouseButton::Right, ElementState::Pressed) => {
                            if let Some(
                                Command::PlaySecondary(slot)
                                | Command::StopSecondary(slot)
                                | Command::SecondaryAudition(slot),
                            ) = command
                            {
                                views.command(Command::SecondaryAudition(slot));
                            }
                        }
                        _ => {}
                    }
                    false
                });
                if title_drag {
                    let _ = self.window.drag_window();
                }
            }
            WindowEvent::KeyboardInput { event, .. }
                if event.state == ElementState::Pressed && views.dialog.is_none() =>
            {
                self.with_controls(views, |views| views.key(event.clone()));
            }
            WindowEvent::Resized(_) | WindowEvent::ScaleFactorChanged { .. } => {}
            _ => return,
        }
        self.resize_for_menu(views);
        self.window.request_redraw();
        views.window.request_redraw();
    }
}

fn remember_secondary_position(views: &mut Views, window: &Window) {
    if let (Ok(parent), Ok(child)) = (views.window.outer_position(), window.outer_position()) {
        let parent = parent.to_logical::<f64>(views.window.scale_factor());
        let child = child.to_logical::<f64>(window.scale_factor());
        views.workspace.secondary_position = Some((child.x - parent.x, child.y - parent.y));
    }
}

impl Views {
    pub(super) fn remember_secondary_window_position(&mut self) {
        if let Some(window) = self
            .secondary_window
            .as_ref()
            .map(|panel| panel.window.clone())
        {
            remember_secondary_position(self, &window);
        }
    }

    pub(super) fn secondary_window_event(&mut self, id: WindowId, event: &WindowEvent) -> bool {
        if self
            .secondary_window
            .as_ref()
            .is_none_or(|panel| panel.window.id() != id)
        {
            return false;
        }
        let mut panel = self.secondary_window.take().unwrap();
        panel.event(self, event);
        self.secondary_window = Some(panel);
        true
    }

    pub(super) fn secondary_window_access(&mut self, event: &accesskit_winit::Event) -> bool {
        if self
            .secondary_window
            .as_ref()
            .is_none_or(|panel| panel.window.id() != event.window_id)
        {
            return false;
        }
        let mut panel = self.secondary_window.take().unwrap();
        match &event.window_event {
            accesskit_winit::WindowEvent::InitialTreeRequested => panel.update_accessibility(self),
            accesskit_winit::WindowEvent::ActionRequested(request) if self.dialog.is_none() => {
                if let Some(command) = request
                    .target_node
                    .0
                    .checked_sub(1)
                    .and_then(|index| panel.controls.get(index as usize))
                    .filter(|control| control.enabled)
                    .map(|control| control.command)
                {
                    panel.with_controls(self, |views| {
                        views.focus_chrome(command);
                        if request.action == Action::Click {
                            views.command(command);
                        }
                    });
                    panel.resize_for_menu(self);
                    panel.window.request_redraw();
                    self.window.request_redraw();
                }
            }
            _ => {}
        }
        self.secondary_window = Some(panel);
        true
    }

    pub(super) fn update_secondary_window(
        &mut self,
        events: &ActiveEventLoop,
        proxy: &EventLoopProxy<accesskit_winit::Event>,
        cpu: bool,
    ) {
        let wanted = self.workspace.secondary_visible && self.workspace.secondary_floating;
        let modal = self.dialog.is_some();
        if wanted && self.secondary_window.is_none() && !modal {
            match SecondaryWindow::open(
                events,
                proxy.clone(),
                &self.window,
                self.workspace.secondary_position,
                cpu || matches!(self.drawing, Drawing::Cpu(_)),
            )
            .and_then(|mut panel| {
                panel.paint(self)?;
                Ok(panel)
            }) {
                Ok(panel) => self.secondary_window = Some(panel),
                Err(error) => {
                    self.workspace.secondary_floating = false;
                    self.report(Err(error), "");
                    self.window.request_redraw();
                }
            }
        } else if !wanted {
            if let Some(panel) = self.secondary_window.take() {
                remember_secondary_position(self, &panel.window);
                drop(panel);
                self.window.focus_window();
                self.window.request_redraw();
            }
        } else if let Some(panel) = &mut self.secondary_window
            && panel.visible == modal
        {
            panel.visible = !modal;
            panel.window.set_visible(!modal);
            if modal {
                self.window.focus_window();
            } else {
                panel.window.request_redraw();
            }
        }
    }
}
