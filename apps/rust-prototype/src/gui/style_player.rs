use super::*;
use crate::bridge::{StyleBand, StylePattern, StylePlayerPreview, StylePlayerSettings};

pub(super) const SHAPES: [&str; 9] = [
    "Falling", "Level", "Loopable", "Loud", "Peaking", "Quiet", "Random", "Rising", "Song",
];
pub(super) const ACTIVITIES: [&str; 4] = ["0 - Most active", "1", "2", "3 - Least active"];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum PlayerField {
    Name,
    Measures,
    Seed,
    MotifMeasure,
}

impl PlayerField {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Name => "Segment Name",
            Self::Measures => "Length (measures)",
            Self::Seed => "Seed",
            Self::MotifMeasure => "Motif Start Measure",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum PlayerChoice {
    Style,
    ChordMap,
    Harmony,
    Shape,
    Activity,
    Variation,
    Motif,
    Band,
}

impl PlayerChoice {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Style => "Style",
            Self::ChordMap => "ChordMap",
            Self::Harmony => "Harmony Segment",
            Self::Shape => "Shape",
            Self::Activity => "Harmonic Activity",
            Self::Variation => "Variation",
            Self::Motif => "Motif",
            Self::Band => "Band",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum PlayerCommand {
    Open,
    Field(PlayerField),
    Choose(PlayerChoice, u64),
    Intro,
    Ending,
    Preview(bool),
    Stop(bool),
    AuditionMotif(u64),
    About,
    Generate(bool),
    Cancel,
}

pub(super) struct StylePlayer {
    pub(super) name: String,
    pub(super) settings: StylePlayerSettings,
    pub(super) field: Option<PlayerField>,
    pub(super) notice: Option<String>,
    pub(super) bands: Vec<StyleBand>,
    pub(super) motifs: Vec<StylePattern>,
    pub(super) preview: StylePlayerPreview,
    pub(super) playing_motif: Option<u64>,
    pub(super) about: bool,
    preview_inputs: Option<StylePlayerSettings>,
    initial_length: u16,
}

impl StylePlayer {
    pub(super) fn field_text(&self, field: PlayerField) -> String {
        match field {
            PlayerField::Name => self.name.clone(),
            PlayerField::Measures => self.settings.measures.to_string(),
            PlayerField::Seed => self.settings.seed.to_string(),
            PlayerField::MotifMeasure => self.settings.motif_measure.to_string(),
        }
    }

    pub(super) fn value(&self, choice: PlayerChoice) -> u64 {
        let settings = self.settings;
        match choice {
            PlayerChoice::Style => settings.style,
            PlayerChoice::ChordMap => settings.chord_map,
            PlayerChoice::Harmony => settings.harmony,
            PlayerChoice::Band => settings.band,
            PlayerChoice::Motif => settings.motif,
            PlayerChoice::Shape => u64::from(settings.shape),
            PlayerChoice::Activity => u64::from(settings.activity),
            PlayerChoice::Variation => u64::from(settings.variation),
        }
    }
}

impl Views {
    pub(super) fn style_player_bounds(&self) -> Rect {
        Rect::from_center_size(self.sections.dialog.center(), (626.0, 425.0))
    }

    pub(super) fn player_field_bounds(&self, field: PlayerField) -> Rect {
        let rect = self.style_player_bounds();
        let (x, y, width) = match field {
            PlayerField::Name => (155.0, 37.0, 457.0),
            PlayerField::Measures => (155.0, 181.0, 146.0),
            PlayerField::Seed => (466.0, 181.0, 146.0),
            PlayerField::MotifMeasure => (466.0, 219.0, 146.0),
        };
        Rect::from_origin_size((rect.x0 + x, rect.y0 + y), (width, 24.0))
    }

    pub(super) fn commit_player_field(&mut self) -> bool {
        let Some(Dialog::StylePlayer(form)) = &mut self.dialog else {
            return true;
        };
        let Some(field) = form.field else {
            return true;
        };
        let input = self.editor.text().to_string();
        let text = input.trim();
        let number = text.parse::<u32>().ok();
        let valid = match field {
            PlayerField::Name if !text.is_empty() => {
                form.name = text.to_owned();
                true
            }
            PlayerField::Measures | PlayerField::MotifMeasure
                if number
                    .is_some_and(|n| n <= 1024 && (n > 0 || field == PlayerField::Measures)) =>
            {
                let number = number.unwrap_or(1) as u16;
                if field == PlayerField::Measures {
                    form.settings.measures = number;
                } else {
                    form.settings.motif_measure = number;
                }
                true
            }
            PlayerField::Seed if number.is_some() => {
                form.settings.seed = number.unwrap_or(0);
                true
            }
            _ => false,
        };
        if !valid {
            form.notice = Some(format!("Enter a valid {}", field.label()));
            self.focus(NAME);
            return false;
        }
        form.notice = None;
        form.field = None;
        self.focus(TIMELINE);
        true
    }

    pub(super) fn update_style_player_preview(&mut self) -> bool {
        let Some(Dialog::StylePlayer(form)) = &mut self.dialog else {
            return false;
        };
        if !form.preview.playing && !form.preview.motif_playing {
            return false;
        }
        if let Ok(status) = self.session.style_player_preview() {
            if form.preview != status {
                form.preview = status;
                if !status.motif_playing {
                    form.playing_motif = None;
                }
                self.window.request_redraw();
            }
        }
        form.preview.playing || form.preview.motif_playing
    }

    pub(super) fn player_command(&mut self, command: PlayerCommand) -> Result<(), String> {
        if command == PlayerCommand::Open {
            self.property_focus_lost();
            if self.dialog.is_some() {
                return Ok(());
            }
            let selected = self.media_document().or(self.workspace.active);
            let settings = self.session.style_player_settings(selected)?;
            self.session.stop_style_player_preview(false, true)?;
            let name = if settings.output != 0 {
                self.workspace.name(Some(settings.output)).to_owned()
            } else {
                format!("{} Arrangement", self.workspace.name(Some(settings.style)))
            };
            let bands = self.session.style_bands(settings.style)?;
            let motifs = self
                .session
                .style_patterns(StyleSource::standalone(settings.style))?
                .into_iter()
                .filter(|row| row.motif)
                .collect();
            self.focus(TIMELINE);
            self.dialog = Some(Dialog::StylePlayer(StylePlayer {
                name,
                settings,
                bands,
                motifs,
                notice: None,
                field: None,
                preview: StylePlayerPreview::default(),
                playing_motif: None,
                about: false,
                preview_inputs: None,
                initial_length: settings.measures,
            }));
            return Ok(());
        }
        if command == PlayerCommand::Cancel {
            self.session.stop_style_player_preview(false, true)?;
            return self.dismiss_dialog();
        }
        if !self.commit_player_field() {
            return Ok(());
        }
        let Some(Dialog::StylePlayer(form)) = &mut self.dialog else {
            return Ok(());
        };
        match command {
            PlayerCommand::Field(field) => {
                self.editor.set_text(&form.field_text(field));
                form.field = Some(field);
                self.focus(NAME);
                self.editor
                    .driver(&mut self.fonts, &mut self.layouts)
                    .select_all();
            }
            PlayerCommand::Choose(choice, value) => match choice {
                PlayerChoice::Style => {
                    let replacement = self.session.style_bands(value)?;
                    let motifs = self
                        .session
                        .style_patterns(StyleSource::standalone(value))?
                        .into_iter()
                        .filter(|row| row.motif)
                        .collect();
                    let previous = format!(
                        "{} Arrangement",
                        self.workspace.name(Some(form.settings.style))
                    );
                    if form.name == previous {
                        form.name = format!("{} Arrangement", self.workspace.name(Some(value)));
                    }
                    form.settings.style = value;
                    form.settings.band = u64::MAX;
                    form.settings.motif = u64::MAX;
                    form.bands = replacement;
                    form.motifs = motifs;
                }
                PlayerChoice::ChordMap => form.settings.chord_map = value,
                PlayerChoice::Harmony => form.settings.harmony = value,
                PlayerChoice::Shape => form.settings.shape = value as u8,
                PlayerChoice::Activity => form.settings.activity = value as u8,
                PlayerChoice::Variation => form.settings.variation = value as u8,
                PlayerChoice::Motif => form.settings.motif = value,
                PlayerChoice::Band => form.settings.band = value,
            },
            PlayerCommand::Intro => form.settings.intro = !form.settings.intro,
            PlayerCommand::Ending => form.settings.ending = !form.settings.ending,
            PlayerCommand::Stop(motif) => {
                self.session.stop_style_player_preview(motif, false)?;
                form.preview = self.session.style_player_preview()?;
                if motif {
                    form.playing_motif = None;
                }
            }
            PlayerCommand::About => form.about = !form.about,
            PlayerCommand::AuditionMotif(pattern) => {
                let (style, band) = (form.settings.style, form.settings.band);
                self.prepare_audio_output()?;
                self.session
                    .preview_style_player_motif(style, pattern, band)?;
                if let Some(Dialog::StylePlayer(form)) = &mut self.dialog {
                    form.preview = self.session.style_player_preview()?;
                    form.playing_motif = Some(pattern);
                }
            }
            PlayerCommand::Preview(recompose) => {
                let mut settings = form.settings;
                if recompose && settings.measures == 0 {
                    form.notice = Some("Enter a nonzero Length to recompose".into());
                    return Ok(());
                }
                let replay = settings.measures == 0
                    && (form.preview_inputs.is_some() || settings.output != 0)
                    || (!recompose && form.preview_inputs == Some(settings));
                if settings.measures == 0 {
                    settings.measures = form.initial_length;
                }
                self.prepare_audio_output()?;
                let result = if replay {
                    self.session.replay_style_player(settings.output)
                } else {
                    self.session
                        .compose_style("StylePlayer Preview", &settings, true)
                        .map(|_| ())
                };
                if let Some(Dialog::StylePlayer(form)) = &mut self.dialog {
                    form.notice = result.err();
                    if form.notice.is_none() {
                        if !replay {
                            form.preview_inputs = Some(settings);
                        }
                        form.preview = self.session.style_player_preview()?;
                    }
                }
            }
            PlayerCommand::Generate(_) => {
                let (name, settings) = (form.name.clone(), form.settings);
                if settings.measures == 0 {
                    form.notice = Some("Enter a nonzero Length to compose".into());
                    return Ok(());
                }
                match self.session.compose_style(&name, &settings, false) {
                    Ok(id) => {
                        self.session.stop_style_player_preview(false, true)?;
                        self.dialog = None;
                        self.focus(TIMELINE);
                        self.refresh_documents()?;
                        self.activate(Some(id))?;
                        if command == PlayerCommand::Generate(true) {
                            if self.playing {
                                self.button(5);
                            }
                            self.workspace.primary = Some(id);
                            self.button(4);
                        }
                    }
                    Err(error) => {
                        if let Some(Dialog::StylePlayer(form)) = &mut self.dialog {
                            form.notice = Some(error);
                        }
                    }
                }
            }
            PlayerCommand::Open | PlayerCommand::Cancel => unreachable!(),
        }
        Ok(())
    }
}
