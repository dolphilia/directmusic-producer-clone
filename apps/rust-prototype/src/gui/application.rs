use super::*;
use crate::drawing::Mark;
use crate::workspace::{ApplicationPreferences, InterfaceLanguage};
use std::collections::BTreeMap;
use std::sync::OnceLock;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub(super) enum ApplicationPage {
    #[default]
    General,
    Experimental,
    Shortcuts,
    Audio,
}

impl ApplicationPage {
    const ALL: [Self; 4] = [
        Self::General,
        Self::Experimental,
        Self::Shortcuts,
        Self::Audio,
    ];

    const fn label(self) -> &'static str {
        match self {
            Self::General => "General",
            Self::Experimental => "Experimental Features",
            Self::Shortcuts => "Keyboard Shortcuts",
            Self::Audio => "Audio / MIDI",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ApplicationCommand {
    Open,
    Page(ApplicationPage),
    LanguageMenu,
    Language(InterfaceLanguage),
    Reopen,
    EnableVertical,
    VerticalPlaybackMenu,
    VerticalPlayback(bool),
    AudioOptions,
    Close,
}

#[derive(Default)]
pub(super) struct ApplicationForm {
    page: ApplicationPage,
    pub(super) choosing_language: bool,
    pub(super) choosing_playback: bool,
}

const LANGUAGES: [(InterfaceLanguage, &str); 3] = [
    (InterfaceLanguage::System, "Follow System"),
    (InterfaceLanguage::English, "English"),
    (InterfaceLanguage::Japanese, "日本語"),
];

pub(super) fn uses_japanese(preferences: ApplicationPreferences) -> bool {
    match preferences.language {
        InterfaceLanguage::System => crate::bridge::system_prefers_japanese(),
        InterfaceLanguage::English => false,
        InterfaceLanguage::Japanese => true,
    }
}

impl Views {
    pub(super) fn application_popup_key(&mut self, key: Key<&str>) -> bool {
        if matches!(&self.dialog, Some(Dialog::ApplicationSettings(form)) if form.choosing_playback)
        {
            if let Key::Named(direction @ (NamedKey::ArrowUp | NamedKey::ArrowDown)) = key {
                self.focus_chrome(Command::Application(ApplicationCommand::VerticalPlayback(
                    direction == NamedKey::ArrowDown,
                )));
                return true;
            }
        }
        if !matches!(&self.dialog, Some(Dialog::ApplicationSettings(form)) if form.choosing_language)
        {
            return false;
        }
        let Key::Named(direction @ (NamedKey::ArrowUp | NamedKey::ArrowDown)) = key else {
            return false;
        };
        let selected = match self.chrome_focus {
            Some(Command::Application(ApplicationCommand::Language(language))) => language,
            _ => self.application.language,
        };
        let index = LANGUAGES
            .iter()
            .position(|entry| entry.0 == selected)
            .unwrap_or_default();
        let next = if direction == NamedKey::ArrowUp {
            index.saturating_sub(1)
        } else {
            (index + 1).min(LANGUAGES.len() - 1)
        };
        self.focus_chrome(Command::Application(ApplicationCommand::Language(
            LANGUAGES[next].0,
        )));
        true
    }

    pub(super) fn application_text<'a>(&self, english: &'a str) -> &'a str {
        static TEXT: OnceLock<BTreeMap<&'static str, &'static str>> = OnceLock::new();
        if !self.japanese {
            return english;
        }
        let dictionary = TEXT.get_or_init(|| {
            include_str!("../../../desktop/src/appearance/JapaneseText.inc")
                .lines()
                .filter_map(|line| {
                    let (key, value) = line
                        .strip_prefix('"')?
                        .strip_suffix('"')?
                        .split_once("\" = \"")?;
                    Some((key, value))
                })
                .collect()
        });
        dictionary.get(english).copied().unwrap_or(english)
    }

    pub(super) fn application_command(
        &mut self,
        command: ApplicationCommand,
    ) -> Result<(), String> {
        match command {
            ApplicationCommand::Open => {
                self.property_focus_lost();
                self.dialog = Some(Dialog::ApplicationSettings(ApplicationForm::default()));
                self.focus_chrome(Command::Application(ApplicationCommand::Page(
                    ApplicationPage::General,
                )));
            }
            ApplicationCommand::Close => self.dismiss_dialog()?,
            ApplicationCommand::AudioOptions => {
                self.dismiss_dialog()?;
                self.performance_command(PerformanceCommand::Open)?;
            }
            ApplicationCommand::Page(page) => {
                if let Some(Dialog::ApplicationSettings(form)) = &mut self.dialog {
                    form.page = page;
                    form.choosing_language = false;
                    form.choosing_playback = false;
                }
            }
            ApplicationCommand::LanguageMenu => {
                if let Some(Dialog::ApplicationSettings(form)) = &mut self.dialog {
                    form.choosing_language = !form.choosing_language;
                    if form.choosing_language {
                        self.focus_chrome(Command::Application(ApplicationCommand::Language(
                            self.application.language,
                        )));
                    }
                }
            }
            ApplicationCommand::Language(language) => {
                let next = ApplicationPreferences {
                    language,
                    ..self.application
                };
                next.write()?;
                self.application = next;
                if let Some(Dialog::ApplicationSettings(form)) = &mut self.dialog {
                    form.choosing_language = false;
                }
                self.focus_chrome(Command::Application(ApplicationCommand::LanguageMenu));
            }
            ApplicationCommand::Reopen => {
                let next = ApplicationPreferences {
                    reopen: !self.application.reopen,
                    ..self.application
                };
                next.write()?;
                self.application = next;
            }
            ApplicationCommand::EnableVertical => {
                let next = ApplicationPreferences {
                    vertical: !self.application.vertical,
                    ..self.application
                };
                next.write()?;
                self.application = next;
                if next.vertical && self.active_window().is_some() {
                    self.reload()?;
                }
            }
            ApplicationCommand::VerticalPlaybackMenu => {
                if let Some(Dialog::ApplicationSettings(form)) = &mut self.dialog {
                    form.choosing_playback = true;
                }
                self.focus_chrome(Command::Application(ApplicationCommand::VerticalPlayback(
                    self.application.vertical_page_turn,
                )));
            }
            ApplicationCommand::VerticalPlayback(page_turn) => {
                let next = ApplicationPreferences {
                    vertical_page_turn: page_turn,
                    ..self.application
                };
                next.write()?;
                self.application = next;
                if let Some(Dialog::ApplicationSettings(form)) = &mut self.dialog {
                    form.choosing_playback = false;
                }
                self.focus_chrome(Command::Application(
                    ApplicationCommand::VerticalPlaybackMenu,
                ));
            }
        }
        Ok(())
    }

    pub(super) fn paint_application_settings(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::ApplicationSettings(form)) = &self.dialog else {
            return;
        };
        let page = form.page;
        let choosing_language = form.choosing_language;
        let choosing_playback = form.choosing_playback;
        let bounds = Rect::from_center_size(self.sections.dialog.center(), (566.0, 314.0));
        let at = |x, y, width, height| {
            Rect::from_origin_size((bounds.x0 + x, bounds.y0 + y), (width, height))
        };
        self.paint_dialog_frame(marks, bounds, self.application_text("Settings"));
        crate::classic::sunken(marks, at(10.0, 38.0, 171.0, 223.0), crate::classic::WHITE);
        for (index, item) in ApplicationPage::ALL.into_iter().enumerate() {
            self.control(
                marks,
                Control::new(
                    Command::Application(ApplicationCommand::Page(item)),
                    at(13.0, 41.0 + index as f64 * 24.0, 165.0, 24.0),
                    self.application_text(item.label()),
                )
                .row(page == item),
            );
        }
        match page {
            ApplicationPage::General => {
                self.label_fit(
                    marks,
                    self.application_text("Display language:"),
                    at(199.0, 46.0, 138.0, 22.0),
                    INK,
                );
                let label = LANGUAGES
                    .iter()
                    .find(|choice| choice.0 == self.application.language)
                    .map_or("", |entry| entry.1);
                self.control(
                    marks,
                    Control::new(
                        Command::Application(ApplicationCommand::LanguageMenu),
                        at(341.0, 42.0, 199.0, 24.0),
                        self.application_text(label),
                    ),
                );
                self.label_fit(
                    marks,
                    self.application_text("Language changes take effect after restart."),
                    at(199.0, 79.0, 341.0, 22.0),
                    INK,
                );
                let mut check = Control::new(
                    Command::Application(ApplicationCommand::Reopen),
                    at(199.0, 118.0, 343.0, 24.0),
                    self.application_text("Reopen the last project at startup"),
                );
                check.widget = Widget::Check;
                check.selected = self.application.reopen;
                self.control(marks, check);
            }
            ApplicationPage::Experimental => {
                let mut check = Control::new(
                    Command::Application(ApplicationCommand::EnableVertical),
                    at(199.0, 44.0, 341.0, 24.0),
                    self.application_text("Enable Vertical mode"),
                );
                check.widget = Widget::Check;
                check.selected = self.application.vertical;
                self.control(marks, check);
                let label = if self.application.vertical {
                    INK
                } else {
                    crate::classic::SHADOW
                };
                self.label_fit(
                    marks,
                    self.application_text("Initial playback display:"),
                    at(199.0, 80.0, 141.0, 24.0),
                    label,
                );
                self.control(
                    marks,
                    Control::new(
                        Command::Application(ApplicationCommand::VerticalPlaybackMenu),
                        at(341.0, 80.0, 199.0, 24.0),
                        self.application_text(super::vertical::playback_label(
                            self.application.vertical_page_turn,
                        )),
                    )
                    .enabled(self.application.vertical),
                );
                self.label_fit(
                    marks,
                    self.application_text("Applies when a Segment first opens in Vertical mode."),
                    at(199.0, 115.0, 341.0, 24.0),
                    label,
                );
            }
            ApplicationPage::Shortcuts => {
                crate::classic::raised(marks, at(195.0, 39.0, 357.0, 23.0), crate::classic::FACE);
                self.label_fit(
                    marks,
                    self.application_text("Command"),
                    at(204.0, 44.0, 177.0, 18.0),
                    INK,
                );
                self.label_fit(
                    marks,
                    self.application_text("Shortcut"),
                    at(390.0, 44.0, 152.0, 18.0),
                    INK,
                );
                crate::classic::sunken(marks, at(195.0, 62.0, 357.0, 192.0), crate::classic::WHITE);
                for (index, (name, shortcut)) in [
                    ("Open", "⌘O"),
                    ("Save", "⌘S"),
                    ("Save Project", "⇧⌘S"),
                    ("Undo", "⌘Z"),
                    ("Redo", "⇧⌘Z"),
                    ("Play", "Space"),
                    ("Properties", "F11"),
                    ("Settings", "⌘,"),
                    ("Help", "F1"),
                ]
                .into_iter()
                .enumerate()
                {
                    let y = 67.0 + index as f64 * 20.0;
                    self.label_fit(
                        marks,
                        self.application_text(name),
                        at(204.0, y, 177.0, 18.0),
                        INK,
                    );
                    self.label_fit(marks, shortcut, at(390.0, y, 152.0, 18.0), INK);
                }
            }
            ApplicationPage::Audio => {
                self.label_fit(
                    marks,
                    self.application_text("Choose the audio device, buffer size and MIDI devices."),
                    at(198.0, 46.0, 351.0, 22.0),
                    INK,
                );
                self.control(
                    marks,
                    Control::new(
                        Command::Application(ApplicationCommand::AudioOptions),
                        at(198.0, 78.0, 280.0, 24.0),
                        self.application_text("MIDI/Performance Options..."),
                    ),
                );
            }
        }
        self.control(
            marks,
            Control::new(
                Command::Application(ApplicationCommand::Close),
                at(465.0, 275.0, 87.0, 24.0),
                self.application_text("Close"),
            ),
        );
        if choosing_language {
            let area = at(341.0, 67.0, 199.0, 70.0);
            crate::classic::raised(marks, area, crate::classic::FACE);
            self.controls.clear();
            for (index, (language, label)) in LANGUAGES.into_iter().enumerate() {
                self.control(
                    marks,
                    Control::new(
                        Command::Application(ApplicationCommand::Language(language)),
                        at(344.0, 70.0 + index as f64 * 21.0, 193.0, 21.0),
                        self.application_text(label),
                    )
                    .row(self.application.language == language),
                );
            }
        }
        if choosing_playback {
            crate::classic::raised(marks, at(341.0, 105.0, 199.0, 48.0), crate::classic::FACE);
            self.controls.clear();
            for (index, page_turn) in [false, true].into_iter().enumerate() {
                self.control(
                    marks,
                    Control::new(
                        Command::Application(ApplicationCommand::VerticalPlayback(page_turn)),
                        at(344.0, 108.0 + index as f64 * 21.0, 193.0, 21.0),
                        self.application_text(super::vertical::playback_label(page_turn)),
                    )
                    .row(self.application.vertical_page_turn == page_turn),
                );
            }
        }
    }
}
