#include "NewFileDialog.h"
#include "../appearance/ProducerLook.h"
#include "../appearance/ReskiaRaster.h"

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

class NewFileForm final : public juce::Component, private juce::ListBoxModel, private juce::KeyListener {
public:
    explicit NewFileForm(bool includeProject) : firstType_(includeProject?0:1) {
        setSize(237, 302);
        for (auto* child : std::initializer_list<juce::Component*>{&typesLabel_, &types_, &nameLabel_, &name_,
                                                                    &defaultNames_, &ok_, &cancel_})
            addAndMakeVisible(*child);
        for (auto* label : {&typesLabel_, &nameLabel_}) {
            label->setFont(juce::FontOptions(11.0f));
            label->setColour(juce::Label::textColourId, juce::Colours::black);
            label->setBorderSize({});
        }
        types_.setTitle(TRANS("File Types"));
        types_.setRowHeight(12);
        types_.setOutlineThickness(1);
        types_.setMultipleSelectionEnabled(true);
        types_.setColour(juce::ListBox::backgroundColourId, juce::Colours::white);
        types_.setExplicitFocusOrder(1);
        types_.addKeyListener(this);
        types_.selectRow(0);

        name_.setTitle(TRANS("Name"));
        name_.setFont(juce::FontOptions(11.0f));
        name_.setIndents(3, 2);
        name_.setExplicitFocusOrder(2);
        name_.setColour(juce::TextEditor::textColourId, juce::Colours::black);
        name_.setColour(juce::TextEditor::highlightColourId, juce::Colour(0xff0066b8));
        name_.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
        name_.addKeyListener(this);
        name_.onTextChange = [this]{ updateNameState(); };
        defaultNames_.setExplicitFocusOrder(3);
        defaultNames_.addKeyListener(this);
        defaultNames_.setToggleState(true, juce::dontSendNotification);
        defaultNames_.onClick = [this]{
            updateNameState();
            if (!useDefaultName()) name_.grabKeyboardFocus();
        };

        ok_.setExplicitFocusOrder(4);
        cancel_.setExplicitFocusOrder(5);
        ok_.isDefault = [this]{ return !cancel_.hasKeyboardFocus(false); };
        cancel_.isDefault = [this]{ return cancel_.hasKeyboardFocus(false); };
        ok_.onClick = [this]{ onAccept(); };
        cancel_.onClick = [this]{ onCancel(); };
        updateNameState();
    }

    std::function<void()> onAccept, onCancel;

    void focusTypes() { types_.grabKeyboardFocus(); }
    bool canAccept() const { return types_.getNumSelectedRows() > 0 && (useDefaultName() || name_.getText().trim().isNotEmpty()); }
    bool useDefaultName() const { return defaultNames_.getToggleState(); }
    std::vector<NewFileChoice> choices() const {
        std::vector<NewFileChoice> selected;
        const auto customName = name_.getText().trim();
        for (int i = 0; i < types_.getNumSelectedRows(); ++i) {
            const auto& type = fileTypes[firstType_+types_.getSelectedRow(i)];
            selected.push_back({type.kind, useDefaultName() ? juce::String(type.name) : customName});
        }
        return selected;
    }

private:
    void resized() override {
        typesLabel_.setBounds(15, 0, 202, 18);
        types_.setBounds(15, 18, 202, 173);
        nameLabel_.setBounds(15, 201, 202, 17);
        name_.setBounds(15, 219, 202, 20);
        defaultNames_.setBounds(11, 240, 206, 22);
        ok_.setBounds(15, 270, 88, 21);
        cancel_.setBounds(129, 270, 88, 21);
    }

    void updateNameState() {
        const bool editable = !useDefaultName();
        name_.setColour(juce::TextEditor::backgroundColourId, editable ? juce::Colours::white : juce::Colour(0xffe9e9e9));
        name_.setEnabled(editable);
        name_.setReadOnly(!editable);
        ok_.setEnabled(canAccept());
    }

    int getNumRows() override { return static_cast<int>(std::size(fileTypes))-firstType_; }
    void selectedRowsChanged(int) override { types_.repaint(); ok_.setEnabled(canAccept()); }
    juce::String getNameForRow(int row) override { return TRANS(fileTypes[firstType_+row].name); }
    void paintListBoxItem(int row, juce::Graphics& output, int width, int height, bool selected) override {
        paintClassicControl(output, {0, 0, width, height}, "New file choice rows", [&](juce::Graphics& g) {
            if (selected) g.fillAll(juce::Colour(0xff0066b8));
            g.setColour(selected ? juce::Colours::white : juce::Colours::black);
            g.setFont(juce::FontOptions(11.0f));
            g.drawText(getNameForRow(row), 2, 0, width - 4, height, juce::Justification::centredLeft);
        });
    }

    using juce::Component::keyPressed;
    bool keyPressed(const juce::KeyPress& key, juce::Component*) override {
        if (key == juce::KeyPress::returnKey) { onAccept(); return true; }
        if (key == juce::KeyPress::escapeKey) { onCancel(); return true; }
        return false;
    }

    const int firstType_;
    juce::Label typesLabel_{"", TRANS("File Types:")}, nameLabel_{"", TRANS("Name:")};
    ProducerInsetTextEditor name_;
    ProducerCheckBox defaultNames_{TRANS("Use Default Names")};
    ProducerDialogButton ok_{"OK"}, cancel_{TRANS("Cancel")};
    ProducerChoiceList types_{"File Types", this};
};

class NewFileWindow final : public juce::DialogWindow {
public:
    NewFileWindow(juce::Component& owner,bool includeProject)
        : DialogWindow(TRANS("Create New File(s)"), juce::Colour(0xffefefef), false, false),form(includeProject) {
        setAssociatedComponent(&owner);
        setLookAndFeel(&owner.getLookAndFeel());
        setUsingNativeTitleBar(true);
        setContentNonOwned(&form, true);
        centreAroundComponent(&owner, getWidth(), getHeight());
        form.onAccept = [this]{ if (form.canAccept()) exitModalState(1); };
        form.onCancel = [this]{ closeButtonPressed(); };
        desktop::addAppOwnedWindowToDesktop(*this, "New file");
    }
    ~NewFileWindow() override { clearContentComponent(); }

    NewFileForm form;

private:
    void closeButtonPressed() override { exitModalState(0); }
    bool keyPressed(const juce::KeyPress& key) override {
        if (key == juce::KeyPress::escapeKey) { closeButtonPressed(); return true; }
        return DialogWindow::keyPressed(key);
    }
};
}

std::unique_ptr<juce::DialogWindow> newFileDialog(juce::Component& owner,
    std::function<void(std::vector<NewFileChoice>, bool)> accepted,bool includeProject) {
    auto window = std::make_unique<NewFileWindow>(owner,includeProject);
    window->enterModalState(true, juce::ModalCallbackFunction::create(
        [safe = juce::Component::SafePointer(window.get()), accepted = std::move(accepted)](int result) {
            if (!safe) return;
            safe->setVisible(false);
            if (result != 1 || !safe->form.canAccept()) return;
            accepted(safe->form.choices(), safe->form.useDefaultName());
        }), false);
    window->form.focusTypes();
    return window;
}
}
