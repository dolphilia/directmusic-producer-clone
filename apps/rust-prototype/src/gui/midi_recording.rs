use super::*;

impl Views {
    pub(super) fn watch_midi_connections(&self) -> bool {
        self.workspace
            .performance
            .as_ref()
            .is_some_and(|settings| settings.input.is_some() || settings.output.is_some())
            || self.midi_output.is_some()
    }

    pub(super) fn update_midi_connections(&mut self) {
        let now = Instant::now();
        if now < self.next_midi_poll || !self.watch_midi_connections() {
            return;
        }
        self.next_midi_poll = now + Duration::from_millis(500);
        match self.session.poll_midi_connections() {
            Ok((true, _)) => {
                self.pending_start = None;
                self.pending_stop = None;
                self.status = "MIDI device disconnected".into();
            }
            Ok((false, true)) => self.status = "MIDI device reconnected".into(),
            Ok((false, false)) => return,
            Err(error) => self.report(Err(error), ""),
        }
        self.window.request_redraw();
    }

    fn midi_record_source(&self) -> Option<DocumentId> {
        if self.playing {
            self.workspace.sounding
        } else {
            self.workspace.primary
        }
    }

    pub(super) fn can_record_midi(&self) -> bool {
        self.midi_recording.is_some()
            || (self.transitions.is_empty()
                && self.midi_record_source().is_some()
                && self.session.midi_record_ready())
    }

    pub(super) fn toggle_midi_recording(&mut self) -> Result<(), String> {
        if self.midi_recording.is_some() {
            return self.session.stop_transport(true);
        }
        if !self.can_record_midi() {
            return Ok(());
        }
        let Some(id) = self.midi_record_source() else {
            return Ok(());
        };
        self.prepare_audio_output()?;
        self.remember_timeline();
        let window = self
            .workspace
            .window(id)
            .or_else(|| self.workspace.closed_windows.get(&id));
        let cursor = window.map_or(0, |window| window.cursor);
        let track = window
            .and_then(|window| window.part())
            .map(|part| part.track);
        self.session.begin_midi_record(id, track, cursor)?;
        self.midi_recording = Some(id);
        if !self.playing {
            self.workspace.sounding = Some(id);
            self.playing = true;
            self.playhead = cursor;
            self.pending_start = Some(Instant::now() + Duration::from_secs(1));
        }
        self.status = "Recording MIDI".into();
        Ok(())
    }

    pub(super) fn update_midi_recording(&mut self) {
        if self.midi_recording.is_none() {
            return;
        }
        let result = match self.session.poll_midi_record() {
            Ok(None) => return,
            Ok(Some((id, dropped))) => self.refresh_midi_recording(id).map(|()| dropped),
            Err(error) => {
                let _ = self.refresh_documents();
                Err(error)
            }
        };
        self.midi_recording = None;
        let pending = self.after_midi_take.take();
        match result {
            Ok(true) => self.report(
                Err("MIDI capacity interrupted recording. The retained portion is available; Undo removes the take.".into()),
                "",
            ),
            Ok(false) => {
                self.status = "MIDI take recorded".into();
                if let Some(pending) = pending {
                    self.request(pending);
                }
            }
            Err(error) => self.report(Err(error), ""),
        }
        self.window.request_redraw();
    }

    fn refresh_midi_recording(&mut self, id: DocumentId) -> Result<(), String> {
        if self.workspace.active == Some(id) {
            self.replace_note_selection([]);
            return self.reload();
        }
        if let Some(window) = self
            .workspace
            .windows
            .iter_mut()
            .find(|window| window.id == id)
        {
            window.notes = self.session.recorded_sequence(id)?;
            window.selected_notes.clear();
        }
        self.refresh_documents()
    }
}
