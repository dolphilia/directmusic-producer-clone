use super::*;
use crate::classic;
use crate::drawing::Mark;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum MeterCommand {
    Output,
    Synth,
    ResetSynth,
    AllNotesOff,
    ClearOutput,
    Channel(u32, bool),
    Rename(u32),
    Page(bool),
}

impl Views {
    pub(super) fn meter_command(&mut self, command: MeterCommand) -> Result<(), String> {
        match command {
            MeterCommand::Output => {
                self.workspace.output_meters_visible = !self.workspace.output_meters_visible
            }
            MeterCommand::Synth => {
                self.workspace.synth_meter_visible = !self.workspace.synth_meter_visible
            }
            MeterCommand::ResetSynth => self.session.reset_synth_meter()?,
            MeterCommand::AllNotesOff => {
                self.session.output_all_notes_off()?;
                self.pending_start = None;
                self.pending_stop = None;
                self.playing = false;
                self.workspace.sounding = None;
                self.status = "All Notes Off".into();
            }
            MeterCommand::ClearOutput => self.session.clear_output_mutes()?,
            MeterCommand::Channel(channel, solo) => {
                self.session.toggle_output_mute(channel, solo)?
            }
            MeterCommand::Rename(channel) => {
                let name = self
                    .workspace
                    .output_names
                    .get(&channel)
                    .cloned()
                    .unwrap_or_default();
                self.begin_input(InputKind::OutputChannel(channel), &name);
            }
            MeterCommand::Page(previous) => {
                self.first_output_meter = if previous {
                    self.first_output_meter
                        .saturating_sub(self.visible_output_meters)
                } else {
                    self.first_output_meter + self.visible_output_meters
                };
            }
        }
        Ok(())
    }

    fn meter_frame(
        &mut self,
        marks: &mut Vec<Mark>,
        bounds: Rect,
        title: &str,
        toggle: MeterCommand,
    ) {
        self.controls
            .retain(|control| !bounds.contains(control.bounds.center()));
        classic::raised(marks, bounds, classic::FACE);
        let caption = Rect::new(
            bounds.x0 + 3.0,
            bounds.y0 + 3.0,
            bounds.x1 - 3.0,
            bounds.y0 + 24.0,
        );
        classic::title(marks, caption, true);
        self.label_fit(
            marks,
            title,
            Rect::new(caption.x0 + 5.0, caption.y0, caption.x1 - 22.0, caption.y1),
            classic::WHITE,
        );
        self.control(
            marks,
            Control::new(
                Command::MeterStatus(toggle),
                Rect::from_origin_size((caption.x1 - 20.0, caption.y0 + 2.0), (17.0, 17.0)),
                "×",
            ),
        );
    }

    pub(super) fn paint_meters(&mut self, marks: &mut Vec<Mark>) -> Result<(), String> {
        let area = self.sections.workspace;
        if self.workspace.synth_meter_visible {
            let width = 336.0f64.min(area.width() - 16.0);
            let frame = Rect::from_origin_size((area.x0 + 8.0, area.y0 + 8.0), (width, 158.0));
            let meter = self.session.synth_meter()?;
            self.meter_frame(marks, frame, "Synth Status", MeterCommand::Synth);
            for (row, (label, value)) in [
                (
                    "CPU",
                    format!(
                        "{:.1}%  ·  Peak {:.1}% at {:.3} s",
                        meter.cpu, meter.peak_cpu, meter.peak_cpu_seconds
                    ),
                ),
                (
                    "Voices",
                    format!(
                        "{}  ·  Peak {} at {:.3} s",
                        meter.voices, meter.peak_voices, meter.peak_voices_seconds
                    ),
                ),
                (
                    "Loaded PCM",
                    format!("{:.1} KiB", meter.loaded_pcm_bytes as f64 / 1024.0),
                ),
                ("Output latency", format!("{:.1} ms", meter.latency_ms)),
            ]
            .into_iter()
            .enumerate()
            {
                let y = frame.y0 + 30.0 + row as f64 * 22.0;
                self.label_fit(
                    marks,
                    label,
                    Rect::new(frame.x0 + 8.0, y, frame.x0 + 104.0, y + 20.0),
                    classic::INK,
                );
                self.label_fit(
                    marks,
                    &value,
                    Rect::new(frame.x0 + 110.0, y, frame.x1 - 8.0, y + 20.0),
                    classic::INK,
                );
            }
            self.control(
                marks,
                Control::new(
                    Command::MeterStatus(MeterCommand::ResetSynth),
                    Rect::from_origin_size((frame.x1 - 76.0, frame.y1 - 32.0), (66.0, 22.0)),
                    "Reset",
                ),
            );
        }
        if self.workspace.output_meters_visible {
            let bottom = area.y1
                - if self.script_messages_visible {
                    151.0
                } else {
                    8.0
                };
            let frame = Rect::new(area.x0 + 8.0, bottom - 143.0, area.x1 - 8.0, bottom);
            self.meter_frame(marks, frame, "Output Status", MeterCommand::Output);
            let meters = self.session.output_meters()?;
            let channel_width = 135.0;
            self.visible_output_meters =
                ((frame.width() - 16.0) / channel_width).floor().max(1.0) as usize;
            self.first_output_meter = self
                .first_output_meter
                .min(meters.len().saturating_sub(self.visible_output_meters));
            let first = self.first_output_meter;
            let label = if meters.is_empty() {
                "Play to show active PChannels".into()
            } else {
                format!(
                    "PChannels {}–{} of {}",
                    first + 1,
                    (first + self.visible_output_meters).min(meters.len()),
                    meters.len()
                )
            };
            self.label_fit(
                marks,
                &label,
                Rect::from_origin_size((frame.x0 + 8.0, frame.y0 + 30.0), (260.0, 22.0)),
                classic::INK,
            );
            for (index, meter) in meters
                .iter()
                .skip(first)
                .take(self.visible_output_meters)
                .enumerate()
            {
                let x = frame.x0 + 8.0 + index as f64 * channel_width;
                let label = self.workspace.output_names.get(&meter.channel).map_or_else(
                    || format!("PChannel {}", meter.channel + 1),
                    |name| format!("{}  {name}", meter.channel + 1),
                );
                self.control(
                    marks,
                    Control::new(
                        Command::MeterStatus(MeterCommand::Rename(meter.channel)),
                        Rect::from_origin_size((x, frame.y0 + 57.0), (126.0, 20.0)),
                        label,
                    ),
                );
                let level = Rect::from_origin_size((x, frame.y0 + 81.0), (126.0, 13.0));
                classic::sunken(marks, level, classic::WHITE);
                let peak = f64::from(meter.peak).clamp(0.0, 1.0);
                let fill = Rect::new(
                    level.x0 + 2.0,
                    level.y0 + 2.0,
                    level.x0 + 2.0 + (level.width() - 4.0) * peak,
                    level.y1 - 2.0,
                );
                marks.push(Mark::Rect(
                    fill,
                    if meter.blocked {
                        classic::DARK
                    } else {
                        [0, 119, 60]
                    },
                ));
                for (column, label, solo, selected) in [
                    (0, "Mute", false, meter.muted),
                    (1, "Solo", true, meter.solo),
                ] {
                    let mut button = Control::new(
                        Command::MeterStatus(MeterCommand::Channel(meter.channel, solo)),
                        Rect::from_origin_size(
                            (x + column as f64 * 65.0, frame.y0 + 104.0),
                            (60.0, 23.0),
                        ),
                        label,
                    );
                    button.selected = selected;
                    self.control(marks, button);
                }
            }
            for (offset, width, label, command, enabled) in [
                (
                    336.0,
                    110.0,
                    "All Notes Off",
                    MeterCommand::AllNotesOff,
                    true,
                ),
                (220.0, 34.0, "◀", MeterCommand::Page(true), first > 0),
                (
                    180.0,
                    34.0,
                    "▶",
                    MeterCommand::Page(false),
                    first + self.visible_output_meters < meters.len(),
                ),
                (
                    139.0,
                    130.0,
                    "Clear Mute / Solo",
                    MeterCommand::ClearOutput,
                    meters.iter().any(|row| row.solo || row.muted),
                ),
            ] {
                self.control(
                    marks,
                    Control::new(
                        Command::MeterStatus(command),
                        Rect::from_origin_size((frame.x1 - offset, frame.y0 + 29.0), (width, 23.0)),
                        label,
                    )
                    .enabled(enabled),
                );
            }
        }
        Ok(())
    }
}
