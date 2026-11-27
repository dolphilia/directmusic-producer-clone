use super::*;

const BOUNDARIES: [&str; 8] = [
    "Now",
    "Next Beat",
    "Next Bar",
    "Segment End",
    "Next Play Marker",
    "Next Grid",
    "Default",
    "Append to Primary Queue",
];
const INVALIDATION: [&str; 4] = [
    "Use Destination's Default",
    "Don't Cut Off",
    "Don't Cut Off Secondary Segs",
    "Cut Off (Regenerate Secondary Segs)",
];

pub(super) struct TransitionForm {
    source: DocumentId,
    entries: Vec<(DocumentId, String)>,
    choices: [usize; 4],
    pub(super) popup: Option<TransitionField>,
}

impl TransitionForm {
    pub(super) fn choice(&self, field: TransitionField) -> usize {
        self.choices[field as usize]
    }

    pub(super) fn labels(&self, field: TransitionField) -> Vec<&str> {
        match field {
            TransitionField::Destination => self
                .entries
                .iter()
                .map(|(_, label)| label.as_str())
                .collect(),
            TransitionField::Start => BOUNDARIES.to_vec(),
            TransitionField::Bridge => std::iter::once("Direct")
                .chain(self.entries.iter().map(|(_, label)| label.as_str()))
                .collect(),
            TransitionField::Invalidation => INVALIDATION.to_vec(),
        }
    }
}

#[derive(Clone, Copy)]
pub(super) struct PendingTransition {
    token: u64,
    destination: DocumentId,
    bridge: Option<DocumentId>,
    appended: bool,
}

impl Views {
    pub(super) fn show_transition(&mut self) {
        let Some(source) = self.workspace.sounding.filter(|_| self.playing) else {
            return;
        };
        let entries: Vec<_> = self
            .workspace
            .documents
            .iter()
            .filter(|doc| doc.segment)
            .map(|doc| (doc.id, doc.label()))
            .collect();
        let Some(destination) = entries
            .iter()
            .position(|(id, _)| *id != source && self.workspace.primary == Some(*id))
            .or_else(|| entries.iter().position(|(id, _)| *id != source))
        else {
            return;
        };
        self.dialog = Some(Dialog::Transition(TransitionForm {
            source,
            entries,
            choices: [
                destination,
                if self.transitions.is_empty() { 2 } else { 7 },
                0,
                0,
            ],
            popup: None,
        }));
        self.focus_chrome(Command::TransitionOptions(TransitionField::Destination));
    }

    pub(super) fn toggle_transition_options(&mut self, field: TransitionField) {
        if let Some(Dialog::Transition(form)) = &mut self.dialog {
            form.popup = (form.popup != Some(field)).then_some(field);
            if form.popup.is_some() {
                self.chrome_focus = Some(Command::ChooseTransition(field, form.choice(field)));
            }
        }
    }

    pub(super) fn choose_transition(&mut self, field: TransitionField, index: usize) {
        if let Some(Dialog::Transition(form)) = &mut self.dialog {
            form.choices[field as usize] = index;
            form.popup = None;
            self.focus_chrome(Command::TransitionOptions(field));
        }
    }

    pub(super) fn submit_transition(&mut self) -> Result<(), String> {
        let Some(Dialog::Transition(form)) = self.dialog.take() else {
            return Ok(());
        };
        if Some(form.source) != self.workspace.sounding || !self.playing {
            return Err("The source Segment has stopped or changed".into());
        }
        let destination = form.entries[form.choice(TransitionField::Destination)].0;
        let bridge = form
            .choice(TransitionField::Bridge)
            .checked_sub(1)
            .map(|index| form.entries[index].0);
        let (token, appended) = self.session.request_transition(Transition {
            source: form.source,
            destination,
            bridge: bridge.unwrap_or(0),
            boundary: form.choice(TransitionField::Start) as u8,
            invalidation: form.choice(TransitionField::Invalidation) as u8,
        })?;
        let pending = PendingTransition {
            token,
            bridge,
            destination,
            appended,
        };
        if appended {
            self.transitions.push(pending);
        } else {
            self.transitions.retain(|request| request.appended);
            self.transitions.insert(0, pending);
            self.workspace.primary = Some(destination);
        }
        self.focus(TIMELINE);
        self.status = if appended {
            "Primary queued"
        } else {
            "Transition queued"
        }
        .into();
        Ok(())
    }

    pub(super) fn sync_transitions(&mut self) -> Result<(), String> {
        while let Some(request) = self.transitions.first().copied() {
            match self.session.transition_status(request.token)? {
                TransitionPhase::Idle | TransitionPhase::Waiting => break,
                TransitionPhase::Bridge => {
                    self.playing = true;
                    self.workspace.sounding = request.bridge;
                    break;
                }
                TransitionPhase::Started => {
                    self.playing = true;
                    self.workspace.sounding = Some(request.destination);
                    self.workspace.primary = Some(request.destination);
                }
                TransitionPhase::Cancelled => {}
            }
            self.transitions.remove(0);
        }
        Ok(())
    }
}
