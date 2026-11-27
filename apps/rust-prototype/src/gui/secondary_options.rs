use super::*;
use crate::bridge::SecondaryOptions;

pub(super) struct AuditionForm {
    pub slot: usize,
    pub options: SecondaryOptions,
    pub popup: bool,
}

impl AuditionForm {
    pub const BOUNDARIES: [SecondaryBoundary; 10] = [
        SecondaryBoundary::Saved,
        SecondaryBoundary::Immediate,
        SecondaryBoundary::Grid,
        SecondaryBoundary::Beat,
        SecondaryBoundary::Measure,
        SecondaryBoundary::AlignBeat,
        SecondaryBoundary::AlignMeasure,
        SecondaryBoundary::AlignEnd,
        SecondaryBoundary::End,
        SecondaryBoundary::Queue,
    ];

    pub fn boundary_label(boundary: SecondaryBoundary) -> &'static str {
        match boundary {
            SecondaryBoundary::Saved => "Segment's Default",
            SecondaryBoundary::Grid => "Grid",
            SecondaryBoundary::Beat => "Beat",
            SecondaryBoundary::Measure => "Barline",
            SecondaryBoundary::End => "End of Segment",
            _ => boundary.label(),
        }
    }
}

impl Views {
    pub(super) fn play_secondary_row(&mut self, row: usize) -> Result<(), String> {
        let state = self.workspace.secondary_row(row);
        let Some(target) = state
            .target
            .filter(|_| self.secondary_engine_slot(row).is_none())
        else {
            return Ok(());
        };
        self.prepare_audio_output()?;
        for slot in 0..SECONDARY_SLOTS {
            if self.secondary_rows_playing[slot].is_some() {
                continue;
            }
            let active = self.session.secondary_status(slot)?;
            if active.active || active.waiting {
                continue;
            }
            let token = if let Some(name) = state.motif.as_deref() {
                let motif = self
                    .session
                    .style_patterns(StyleSource::standalone(target))?
                    .into_iter()
                    .find(|pattern| pattern.motif && pattern.name() == name)
                    .ok_or("The selected Motif is no longer available")?;
                self.session.start_secondary_motif(
                    target,
                    motif.index,
                    self.workspace.sounding.or(self.workspace.primary),
                    self.cursor,
                    slot,
                    state.options,
                )?
            } else {
                self.session.start_secondary(
                    target,
                    self.workspace.sounding,
                    slot,
                    state.options,
                )?
            };
            self.secondary_rows_playing[slot] = Some(row);
            self.secondaries[slot] = SecondaryStatus {
                token,
                waiting: true,
                ..SecondaryStatus::default()
            };
            return Ok(());
        }
        Err("All four Secondary playback slots are in use".into())
    }

    pub(super) fn secondary_docked_rows(&self) -> usize {
        if !self.workspace.secondary_visible || self.workspace.secondary_floating {
            return 0;
        }
        1 + usize::from(self.secondary_scrollbar().maximum > 0.0)
    }

    pub(super) fn secondary_strip_bounds(&self) -> Rect {
        if let Some(frame) = self.secondary_surface {
            return Rect::new(
                frame.x0 + 4.0,
                frame.y0 + 28.0,
                frame.x1 - 4.0,
                frame.y1 - 4.0,
            );
        }
        let width = self
            .window
            .inner_size()
            .to_logical::<f64>(self.window.scale_factor())
            .width;
        Rect::new(5.0, 81.0, width - 5.0, 125.0)
    }

    pub(super) fn secondary_visible_rows(&self) -> usize {
        let room = self.secondary_strip_bounds().width() - 132.0;
        (room / 180.0).floor().max(1.0) as usize
    }

    pub(super) fn secondary_scrollbar(&self) -> ScrollBar {
        let strip = self.secondary_strip_bounds();
        ScrollBar::new(
            Rect::new(strip.x0 + 132.0, strip.y0 + 25.0, strip.x1, strip.y0 + 39.0),
            self.secondary_scroll as f64,
            self.workspace.secondary_count() as f64,
            self.secondary_visible_rows() as f64,
        )
    }

    pub(super) fn scroll_secondaries(&mut self, delta: isize) {
        self.secondary_scroll = self.secondary_scroll.saturating_add_signed(delta).min(
            self.workspace
                .secondary_count()
                .saturating_sub(self.secondary_visible_rows()),
        );
    }

    pub(super) fn press_secondary_scrollbar(&mut self) -> bool {
        if !self.workspace.secondary_visible
            || self.workspace.secondary_floating && self.secondary_surface.is_none()
        {
            return false;
        }
        let bar = self.secondary_scrollbar();
        if bar.maximum <= 0.0 || !bar.left.union(bar.right).contains(self.pointer) {
            return false;
        }
        self.pressed = None;
        if bar.thumb.contains(self.pointer) {
            self.secondary_scroll_drag = Some((self.pointer.x, self.secondary_scroll));
        } else if bar.left.contains(self.pointer) {
            self.scroll_secondaries(-1);
        } else if bar.right.contains(self.pointer) {
            self.scroll_secondaries(1);
        } else {
            let page = self.secondary_visible_rows() as isize;
            self.scroll_secondaries(if self.pointer.x < bar.thumb.x0 {
                -page
            } else {
                page
            });
        }
        true
    }

    pub(super) fn update_secondary_scroll_drag(&mut self) {
        let Some((origin, position)) = self.secondary_scroll_drag else {
            return;
        };
        let scrollbar = self.secondary_scrollbar();
        let travel = scrollbar.track.width() - scrollbar.thumb.width();
        if travel > 0.0 {
            self.secondary_scroll = (position as f64
                + (self.pointer.x - origin) * scrollbar.maximum / travel)
                .round()
                .clamp(0.0, scrollbar.maximum) as usize;
        }
    }

    pub(super) fn open_secondary_audition(&mut self, slot: usize) {
        self.dialog = Some(Dialog::Audition(AuditionForm {
            slot,
            options: self.workspace.secondary_row(slot).options,
            popup: false,
        }));
        self.focus_chrome(Command::AuditionModes);
    }

    pub(super) fn edit_audition(&mut self, command: Command) {
        let Some(Dialog::Audition(form)) = &mut self.dialog else {
            return;
        };
        let options = &mut form.options;
        match command {
            Command::AuditionModes => {
                form.popup = !form.popup;
                if form.popup {
                    self.chrome_focus = Some(Command::AuditionMode(options.boundary));
                }
            }
            Command::AuditionMode(boundary) => {
                Self::set_audition_boundary(options, boundary);
                form.popup = false;
                self.chrome_focus = Some(Command::AuditionModes);
            }
            Command::AuditionMarker => options.marker = !options.marker,
            Command::AuditionControlling => options.controlling = !options.controlling,
            Command::AuditionEntry(entry) => options.valid_start = entry,
            Command::AuditionCutOff(cut) => options.cut_off = cut,
            Command::AuditionPrepare(prepare) => options.prepare = prepare,
            _ => {}
        }
    }

    pub(super) fn set_audition_boundary(
        options: &mut SecondaryOptions,
        boundary: SecondaryBoundary,
    ) {
        options.boundary = boundary;
        if boundary.aligned() && options.valid_start == 0 {
            options.valid_start = 1;
        }
    }

    pub(super) fn answer_audition(&mut self, answer: Answer) -> Result<(), String> {
        if let Some(Dialog::Audition(form)) = &self.dialog
            && answer == Answer::Ok
        {
            self.workspace
                .secondary_rows
                .entry(form.slot)
                .or_default()
                .options = form.options;
        }
        self.dismiss_dialog()
    }

    pub(super) fn audition_popup_key(&mut self, key: Key<&str>) -> bool {
        let Some(Dialog::Audition(form)) = &mut self.dialog else {
            return false;
        };
        if !form.popup {
            return false;
        }
        let current = match self.chrome_focus {
            Some(Command::AuditionMode(boundary)) => boundary,
            _ => form.options.boundary,
        };
        let choices = AuditionForm::BOUNDARIES;
        let selected = choices
            .iter()
            .position(|boundary| *boundary == current)
            .unwrap_or(0);
        let direction = match key {
            Key::Named(NamedKey::Escape) => {
                form.popup = false;
                self.chrome_focus = Some(Command::AuditionModes);
                return true;
            }
            Key::Named(NamedKey::ArrowDown) => 1,
            Key::Named(NamedKey::ArrowUp) => choices.len() - 1,
            _ => return false,
        };
        self.chrome_focus = Some(Command::AuditionMode(
            choices[(selected + direction) % choices.len()],
        ));
        true
    }
}
