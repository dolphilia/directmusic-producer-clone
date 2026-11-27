use super::*;
use crate::{classic, drawing};
use drawing::Mark;

struct Topic {
    title: &'static str,
    text: &'static str,
    related: &'static [usize],
}

const TOPICS: [Topic; 7] = [
    Topic {
        title: "DirectMusic Producer",
        text: "A Project brings together Segments, instruments and reusable musical material. Use Contents to browse, Index to find a topic by name, or Search to look through the instructions.",
        related: &[1, 2, 3, 4, 5, 6],
    },
    Topic {
        title: "Segment",
        text: "Use File to create a Segment, then add tracks in its Timeline. Double-click a document in the Project Tree to open it. Use the Sequence Part header to expose notes and controllers.\n\nSelect the Primary target in Transport. Play starts at the beginning and Cursor starts from the edit position. Properties shows the stored start, loop and boundary. Use Save Project to keep the edited documents and references together.",
        related: &[2, 4, 6],
    },
    Topic {
        title: "Container",
        text: "Open a Container from the Project Tree and choose Add/Remove Files. A design-time link can be marked for embedding or reference when you export a runtime copy.\n\nSelect Script Content on the Script document to manage the aliases used in its routines. For a missing Project reference, restore the file in its saved location and choose Retry Reference.",
        related: &[1, 4],
    },
    Topic {
        title: "ToolGraph",
        text: "Open a ToolGraph from the Project Tree or the owner’s Embedded Objects menu. Select a PChannel Group, add a supported tool from the palette and assign its column to that group.\n\nMove a tool to change the processing order. Audition the affected PChannels after changing a tool or its parameters.",
        related: &[1, 6],
    },
    Topic {
        title: "Script Designer",
        text: "Open a Script from the Project Tree. Edit Source to change the routines. Select a routine and use Call Routine. Script Content maps aliases to the documents used by a routine.\n\nUse Script Track to call a routine from a Segment. Message Window shows Trace output and diagnostics.",
        related: &[2, 5, 1],
    },
    Topic {
        title: "Message Window",
        text: "Choose Add-Ins, then Message Window. Manual calls and Script Track calls both appear here. A track call includes its tick or output frame when available.\n\nUse a line number to find the failing statement in Source. Restore a missing reference or edit the routine, then run it again.",
        related: &[4, 2],
    },
    Topic {
        title: "AudioPath FileOutput",
        text: "Add FileOutput to the AudioPath effects of each buffer you want to record. Place it after the effects you want included, then assign that AudioPath to the Segment.\n\nOpen View, then Wave/MIDI Export Toolbar. Right-click Start WAV Capture and choose FileOutput Buffers. Set a name, start capture and play the Segment. Stop capture to write the WAVs. Mix records the stereo output.",
        related: &[1, 3, 4],
    },
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum HelpTab {
    Contents,
    Index,
    Search,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum HelpCommand {
    Open,
    Tab(HelpTab),
    Topic(usize),
    Back,
    Forward,
    Close,
}

pub(super) struct HelpPanel {
    tab: HelpTab,
    history: Vec<usize>,
    index: usize,
    open_contents: bool,
    return_dialog: Option<Box<Dialog>>,
    return_focus: usize,
    return_chrome: Option<Command>,
    return_text: String,
    return_selection: Range<usize>,
}

impl HelpPanel {
    pub(super) fn searching(&self) -> bool {
        self.tab == HelpTab::Search
    }

    fn matching_topics(&self, query: &str) -> Vec<usize> {
        if !self.searching() && self.tab == HelpTab::Contents {
            return if self.open_contents {
                (0..TOPICS.len()).collect()
            } else {
                vec![0]
            };
        }
        let query = query.trim().to_lowercase();
        let mut topics: Vec<_> = (1..TOPICS.len())
            .filter(|&index| {
                !self.searching()
                    || (!query.is_empty()
                        && (TOPICS[index].title.to_lowercase().contains(&query)
                            || TOPICS[index].text.to_lowercase().contains(&query)))
            })
            .collect();
        topics.sort_by_key(|&index| TOPICS[index].title);
        topics
    }
}

impl Views {
    fn help_bounds(&self) -> Rect {
        Rect::from_center_size(self.sections.dialog.center(), (744.0, 402.0))
    }

    pub(super) fn help_search_bounds(&self) -> Rect {
        let frame = self.help_bounds();
        Rect::from_origin_size((frame.x0 + 13.0, frame.y0 + 88.0), (198.0, 24.0))
    }

    pub(super) fn help_command(&mut self, command: HelpCommand) {
        if command == HelpCommand::Open {
            if matches!(self.dialog, Some(Dialog::Help(_))) {
                return;
            }
            self.cancel_composition();
            self.menu = None;
            self.submenu = None;
            self.dialog = Some(Dialog::Help(HelpPanel {
                tab: HelpTab::Contents,
                history: vec![0],
                index: 0,
                open_contents: true,
                return_dialog: self.dialog.take().map(Box::new),
                return_focus: self.focus,
                return_chrome: self.chrome_focus,
                return_text: self.editor.text().to_string(),
                return_selection: self.editor.raw_selection().text_range(),
            }));
            self.focus(TIMELINE);
            self.editor.set_text("");
            return;
        }
        if command == HelpCommand::Close {
            self.cancel_composition();
            if let Some(Dialog::Help(panel)) = self.dialog.take() {
                self.focus = TIMELINE;
                self.dialog = panel.return_dialog.map(|dialog| *dialog);
                self.editor.set_text(&panel.return_text);
                self.focus(panel.return_focus);
                self.chrome_focus = panel.return_chrome;
                self.editor
                    .driver(&mut self.fonts, &mut self.layouts)
                    .select_byte_range(panel.return_selection.start, panel.return_selection.end);
            }
            return;
        }
        let Some(Dialog::Help(panel)) = &mut self.dialog else {
            return;
        };
        match command {
            HelpCommand::Tab(tab) => {
                panel.tab = tab;
                self.focus(if tab == HelpTab::Search {
                    NAME
                } else {
                    TIMELINE
                });
            }
            HelpCommand::Topic(topic) => {
                if topic == 0 && panel.tab == HelpTab::Contents {
                    panel.open_contents = !panel.open_contents;
                }
                if topic != panel.history[panel.index] {
                    panel.history.truncate(panel.index + 1);
                    panel.history.push(topic);
                    panel.index += 1;
                }
            }
            HelpCommand::Back => panel.index = panel.index.saturating_sub(1),
            HelpCommand::Forward => panel.index = (panel.index + 1).min(panel.history.len() - 1),
            HelpCommand::Open | HelpCommand::Close => unreachable!(),
        }
    }

    pub(super) fn help_open_search_result(&mut self) {
        if let Some(Dialog::Help(panel)) = &self.dialog
            && let Some(topic) = panel
                .matching_topics(&self.editor.text().to_string())
                .first()
        {
            self.help_command(HelpCommand::Topic(*topic));
        }
    }

    pub(super) fn paint_help(&mut self, marks: &mut Vec<Mark>) {
        let Some(Dialog::Help(panel)) = &self.dialog else {
            return;
        };
        let tab = panel.tab;
        let page = panel.history[panel.index];
        let can_go_back = panel.index > 0;
        let can_go_forward = panel.index + 1 < panel.history.len();
        let open_contents = panel.open_contents;
        let query = self.editor.text().to_string();
        let visible = panel.matching_topics(&query);
        let frame = self.help_bounds();
        let rect = |x, y, w, h| Rect::from_origin_size((frame.x0 + x, frame.y0 + y), (w, h));
        self.paint_dialog_frame(marks, frame, "DirectMusic Producer Help");
        for (x, label, command, enabled) in [
            (13.0, "Back", HelpCommand::Back, can_go_back),
            (84.0, "Forward", HelpCommand::Forward, can_go_forward),
            (657.0, "Close", HelpCommand::Close, true),
        ] {
            self.control(
                marks,
                Control::new(Command::Help(command), rect(x, 35.0, 66.0, 25.0), label)
                    .enabled(enabled),
            );
        }
        for (index, (choice, label)) in [
            (HelpTab::Contents, "Contents"),
            (HelpTab::Index, "Index"),
            (HelpTab::Search, "Search"),
        ]
        .into_iter()
        .enumerate()
        {
            let mut button = Control::new(
                Command::Help(HelpCommand::Tab(choice)),
                rect(13.0 + index as f64 * 67.0, 66.0, 65.0, 21.0),
                label,
            );
            button.selected = choice == tab;
            self.control(marks, button);
        }
        classic::sunken(marks, rect(13.0, 92.0, 198.0, 292.0), classic::WHITE);
        if tab == HelpTab::Search {
            self.paint_field(marks, self.help_search_bounds(), true, &self.window.clone());
        }
        let list_top = if tab == HelpTab::Search { 116.0 } else { 96.0 };
        for (row, topic) in visible.iter().copied().enumerate() {
            let label = if tab == HelpTab::Contents && topic == 0 {
                if open_contents {
                    "− DirectMusic Producer"
                } else {
                    "+ DirectMusic Producer"
                }
            } else {
                TOPICS[topic].title
            };
            self.control(
                marks,
                Control::new(
                    Command::Help(HelpCommand::Topic(topic)),
                    rect(15.0, list_top + row as f64 * 22.0, 194.0, 21.0),
                    label,
                )
                .row(page == topic),
            );
        }
        if tab == HelpTab::Search && !query.trim().is_empty() && visible.is_empty() {
            self.label_fit(
                marks,
                "No matching topics.",
                rect(20.0, list_top, 183.0, 26.0),
                INK,
            );
        }
        let topic = &TOPICS[page];
        classic::sunken(marks, rect(221.0, 66.0, 510.0, 318.0), classic::WHITE);
        self.label_fit(marks, topic.title, rect(231.0, 77.0, 491.0, 25.0), INK);
        let mut builder = self
            .layouts
            .ranged_builder(&mut self.fonts, topic.text, 1.0, false);
        builder.push_default(StyleProperty::FontSize(14.0));
        let mut layout = builder.build(topic.text);
        layout.break_all_lines(Some(488.0));
        drawing::text(marks, &layout, frame.x0 + 232.0, frame.y0 + 108.0, INK);
        let y = 120.0 + f64::from(layout.height());
        for (row, &related) in topic.related.iter().enumerate() {
            self.control(
                marks,
                Control::new(
                    Command::Help(HelpCommand::Topic(related)),
                    rect(231.0, y + row as f64 * 22.0, 480.0, 20.0),
                    TOPICS[related].title,
                )
                .row(false),
            );
        }
    }
}
