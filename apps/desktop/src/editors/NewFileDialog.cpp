#include "NewFileDialog.h"
#include "../appearance/NativeAppKitWindow.h"
#include "../appearance/ProducerText.h"

namespace dm = producer::formats::directmusic;
namespace desktop {
namespace {
struct FileType {
    const char* name;
    dm::Kind kind;
};

constexpr FileType fileTypes[]{
    {"Project", dm::Kind::project},
    {"Audiopath", dm::Kind::audioPath},
    {"Band", dm::Kind::band},
    {"Chordmap", dm::Kind::chordMap},
    {"Container", dm::Kind::container},
    {"DLS Collection", dm::Kind::dls},
    {"Script", dm::Kind::script},
    {"Segment", dm::Kind::segment},
    {"Style", dm::Kind::style},
    {"Toolgraph", dm::Kind::toolGraph},
    {"Wave", dm::Kind::wave},
};

}

std::unique_ptr<NewFileDialog> newFileDialog(void* owner,
    std::function<void(std::vector<NewFileChoice>, bool)> accepted,bool includeProject) {
    const auto first = includeProject ? 0 : 1;
    std::vector<std::string> captions;
    for (std::size_t index = static_cast<std::size_t>(first); index < std::size(fileTypes); ++index)
        captions.push_back(TRANS(fileTypes[index].name).toStdString());
    const auto defaults = TRANS("Use Default Names");
    const auto cancel = TRANS("Cancel");
    NewFileWindow::Labels labels{TRANS("Create New File(s)").toStdString(), TRANS("File Types").toStdString(),
        TRANS("Name").toStdString(), TRANS("File Types:").toStdString(), TRANS("Name:").toStdString(),
        defaults.toStdString(), cancel.toStdString(), producerJapaneseTextHeight(defaults, 11, 9),
        producerJapaneseTextHeight(cancel, 11, 9)};
    auto dialog = std::make_unique<NewFileWindow>(std::move(labels), std::move(captions),
        [](const std::string& text) { return juce::String::fromUTF8(text.c_str()).trim().toStdString(); });
    const auto bounds = NativeAppKitWindow::centredContentBounds(owner, {NewFileWindow::width, NewFileWindow::height});
    if (!dialog->show(owner, bounds,
            [first, accepted = std::move(accepted)](const auto& rows, const std::string& name, bool useDefaultName) {
                if (!accepted) return;
                std::vector<NewFileChoice> choices;
                choices.reserve(rows.size());
                for (const auto row : rows) {
                    const auto& type = fileTypes[first + row];
                    choices.push_back({type.kind, useDefaultName ? juce::String(type.name) : juce::String::fromUTF8(name.c_str())});
                }
                accepted(std::move(choices), useDefaultName);
            })) return {};
    return dialog;
}
}
