#include "ScriptEditor.h"
#include "../appearance/AppKitControlButtons.h"
#include "../appearance/ChoiceListPaint.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/ClassicMessageWindow.h"
#include "../appearance/NativeAppKitWindow.h"
#include "../appearance/ScriptSourceInput.h"
#include "../appearance/TextChoiceContent.h"
#include "../sequence/SequenceView.h"

#include <producer/formats/script.h>
#include <producer/project/references.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <locale>
#include <sstream>
#include <utility>

namespace dm=producer::formats::directmusic;
namespace project=producer::project;
namespace {
constexpr auto variableTitle = "Set Script Variable";

auto variableForm(ScriptEditor& owner, const std::string& name, std::string initialValue,
        int selectedType) {
    using desktop::sequence::Font;
    using desktop::sequence::measureParagraphHeight;
    using desktop::sequence::measureText;
    const auto monitorWidth = juce::roundToInt(desktop::NativeAppKitWindow::visibleScreenBounds(owner.directEditorView()).width);
    const auto width = std::clamp(static_cast<int>(std::ceil(measureText(name, Font::caption, 15))) + 40,
        350, std::max(350, monitorWidth * 7 / 10));
    const auto textWidth = static_cast<float>(width - 20);
    const auto textHeight = measureParagraphHeight(name, Font::caption, 15, textWidth);
    const auto lineHeight = measureParagraphHeight("M", Font::caption, 15, textWidth);
    const auto extraHeight = std::max(0, static_cast<int>(std::ceil(textHeight - lineHeight)));
    const auto height = 234 + extraHeight;
    const auto fieldLeft = static_cast<float>(width / 10);
    const auto fieldWidth = static_cast<float>(width * 8 / 10);
    const auto acceptLeft = static_cast<float>((width - 120) / 2);
    const auto buttonTop = std::round(static_cast<float>(height) * 0.95f) - 28;
    desktop::TextChoiceContent::Form form{width, height,
        {acceptLeft, buttonTop, 43, 28}, {acceptLeft + 59, buttonTop, 61, 28},
        variableTitle, name, "Set", "Cancel",
        "Set Script Variable display unavailable", "PRODUCER_SCRIPT_VARIABLE_SURFACE_FAILURE", variableTitle,
        false, true, 59.0f + static_cast<float>(extraHeight)};
    std::vector<desktop::TextChoiceContent::Field> fields{
        {{fieldLeft, static_cast<float>(104 + extraHeight), fieldWidth, 22}, "Type", desktop::TextChoiceContent::Choices{
            {{1, "Number", 12, true}, {2, "Boolean", 12, true}, {3, "Text", 12, true}}, selectedType}},
        {{fieldLeft, static_cast<float>(154 + extraHeight), fieldWidth, 22}, "Value", std::move(initialValue)}};
    return std::pair{std::move(form), std::move(fields)};
}

std::string sourceFromFile(const std::filesystem::path& path) {
    auto bytes=producer::formats::readFile(path);
    if(bytes.size()>=2&&((bytes[0]==0xff&&bytes[1]==0xfe)||(bytes[0]==0xfe&&bytes[1]==0xff))){
        const bool bigEndian=bytes[0]==0xfe;
        bytes.erase(bytes.begin(),bytes.begin()+2);
        if(bytes.size()%2)throw std::runtime_error("External source has incomplete UTF-16 data");
        if(bigEndian)for(std::size_t i=0;i<bytes.size();i+=2)std::swap(bytes[i],bytes[i+1]);
        if(bytes.size()<2||producer::formats::read16(bytes,bytes.size()-2)!=0)bytes.insert(bytes.end(),2,0);
        return producer::formats::decodeUtf16le(bytes);
    }
    std::string utf8(bytes.begin(),bytes.end());
    if(utf8.starts_with("\xef\xbb\xbf"))utf8.erase(0,3);
    return utf8;
}
project::ScriptValue inputValue(const juce::String& value, int type) {
    if(type==3)return value.toStdString();
    if(type==2){
        if(value.trim().equalsIgnoreCase("true"))return true;
        if(value.trim().equalsIgnoreCase("false"))return false;
        throw std::runtime_error("Enter True or False");
    }
    std::istringstream input(value.trim().toStdString());
    input.imbue(std::locale::classic());
    double number=0;
    if(!(input>>number)||!std::isfinite(number)||input.peek()!=std::char_traits<char>::eof())
        throw std::runtime_error("Enter a finite number");
    return number;
}
}

namespace {
constexpr int scriptRowHeight = 22;
constexpr desktop::ChoiceListStyle scriptRowStyle{
    .selection = 0xff000080, .inset = 5, .background = 0xfff4f4f4};
}

class ScriptEditor::Rows final {
public:
    struct Routine { juce::String name; bool unsupported; };
    std::vector<Routine> items;
    std::function<void()> selected, activated;
    std::function<void(desktop::sequence::Point)> contextMenu;

    void refresh() {
        std::vector<desktop::ClassicPopupItem> rows;
        rows.reserve(items.size());
        for (std::size_t index = 0; index < items.size(); ++index) {
            const auto& item = items[index];
            const auto caption = item.name + (item.unsupported ? "    [Unsupported]" : "");
            rows.push_back({static_cast<int>(index), caption.toStdString(), 12, true});
        }
        const auto selection = list_.selectedRows();
        list_.setItems(std::move(rows), -1, false);
        list_.setSelectedRows(selection, false);
    }

    int selectedRow() const { return list_.selectedRow(); }

    void selectRows(const juce::SparseSet<int>& rows) {
        std::vector<int> indices;
        indices.reserve(static_cast<std::size_t>(rows.size()));
        for (int index = 0; index < rows.size(); ++index) indices.push_back(rows[index]);
        list_.setSelectedRows(indices);
        if (selected) selected();
    }

    juce::StringArray selectedNames() const {
        juce::StringArray names;
        for (const auto row : list_.selectedRows())
            if (juce::isPositiveAndBelow(row, static_cast<int>(items.size())))
                names.add(items[static_cast<std::size_t>(row)].name);
        return names;
    }

    void place(void* host, desktop::sequence::Rect frame) {
        if (!desktop::NativeAppKitWindow::viewIsShowing(host) || frame.empty() || frame.height < scriptRowHeight) {
            if (host_) list_.detach();
            host_ = nullptr;
        } else if (host == host_) {
            list_.setFrame(frame);
        } else {
            list_.detach();
            host_ = list_.attach(host, frame) ? host : nullptr;
        }
    }

    bool restoreNativeFocus() {
        if (!host_) return false;
        list_.focus();
        return list_.hasKeyboardFocus();
    }
    bool hasNativeFocus() const { return host_ && list_.hasKeyboardFocus(); }
    void* nativeView() const { return host_ ? list_.nativeView() : nullptr; }

private:
    bool shortcut(desktop::ClassicChoiceList::Shortcut key) {
        if (key.option || key.command) return false;
        if (key.code == 48 && !key.control) {
            desktop::NativeAppKitWindow::focusSiblingView(nativeView(), key.shift);
            return true;
        }
        if (key.shift || (key.control ? key.code != 15 : key.code != 49)) return false;
        if (activated) activated();
        return true;
    }

    desktop::ClassicChoiceList list_{{
        .label = "Script Routines", .rowHeight = scriptRowHeight, .row = scriptRowStyle,
        .failureVariable = "PRODUCER_SCRIPT_ROUTINES_SURFACE_FAILURE", .surfaceName = "Script routine rows",
        .unavailableStatus = "Script rows unavailable", .viewportColour = 0xffffffff,
        .multipleSelection = true, .scrollbarLabel = "Script Routines vertical scroll",
        .onDoubleClick = [this](int) { if (activated) activated(); }, .classicScrollbar = true,
        .onActivate = [this](int) { if (activated) activated(); },
        .onShortcut = [this](auto key) { return shortcut(key); },
        .onContextMenu = [this](int, auto point) { if (contextMenu) contextMenu(point); }
    }, [this](int) { if (selected) selected(); }};
    void* host_ = nullptr;
};

class ScriptEditor::Variables final {
    using Rect = desktop::sequence::Rect;
public:
    explicit Variables(ScriptEditor& owner) : owner_(owner) {}
    std::function<void()> selected;

    void refresh(const project::ScriptSession* session) {
        const auto name = cell(list_.selectedRow(), 0);
        values_.clear();
        if (session) {
            const auto& variables = session->initialized() ? session->variables() : session->declaredVariables();
            for (const auto& [key, variable] : variables)
                values_.emplace_back(variable.name, std::holds_alternative<std::monostate>(variable.value)
                    ? "<Empty>" : project::scriptValueText(variable.value));
        }
        const auto found = std::find_if(values_.begin(), values_.end(), [&](const auto& item) { return item.first == name; });
        const int current = found == values_.end() ? -1 : static_cast<int>(found - values_.begin());
        std::vector<desktop::ClassicPopupItem> rows;
        rows.reserve(values_.size());
        for (std::size_t index = 0; index < values_.size(); ++index) {
            const auto& [key, value] = values_[index];
            rows.push_back({static_cast<int>(index), (key + ": " + value).toStdString(), 12, true});
        }
        list_.setItems(std::move(rows), current, false);
        if (auto* host = owner_.directEditorView()) place(host, bounds_);
    }

    int selectedRow() const { return list_.selectedRow(); }
    bool restoreNativeFocus() {
        if (!host_) return false;
        list_.focus();
        return list_.hasKeyboardFocus();
    }
    bool hasNativeFocus() const { return host_ && list_.hasKeyboardFocus(); }
    void* nativeView() const { return host_ ? list_.nativeView() : nullptr; }

    Rect columnHeading(int column) const {
        return {bounds_.x + column * columnWidth_, bounds_.y, columnWidth_, std::min(bounds_.height, float(scriptRowHeight))};
    }

    void place(void* host, Rect bounds) {
        bounds_ = bounds;
        if (!desktop::NativeAppKitWindow::viewIsShowing(host) || bounds.empty()) {
            heading_.detach();
            if (host_) list_.detach();
            host_ = nullptr;
            return;
        }
        const float headingHeight = std::min(float(scriptRowHeight), bounds.height);
        const Rect header{bounds.x, bounds.y, bounds.width, headingHeight};
        const Rect body{bounds.x, bounds.y + headingHeight, bounds.width, bounds.height - headingHeight};
        const bool scrolls = values_.size() * scriptRowHeight > static_cast<std::size_t>(body.height);
        const auto available = std::max(0.0f, bounds.width - (scrolls ? 18.0f : 0.0f));
        columnWidth_ = std::max(60.0f, std::floor(available / 2));
        heading_.attach(host, header);
        heading_.invalidate({0, 0, header.width, header.height});
        if (body.height < scriptRowHeight || body.empty()) {
            if (host_) list_.detach();
            host_ = nullptr;
        } else if (host == host_) {
            list_.setFrame(body);
            list_.refreshPresentation();
        } else {
            list_.detach();
            host_ = list_.attach(host, body) ? host : nullptr;
        }
    }

private:
    ScriptEditor& owner_;
    std::vector<std::pair<juce::String, juce::String>> values_;
    void* host_ = nullptr;
    Rect bounds_{};
    float columnWidth_ = 118;

    juce::String cell(int row, int column) const {
        if (!juce::isPositiveAndBelow(row, static_cast<int>(values_.size()))) return {};
        const auto& item = values_[static_cast<std::size_t>(row)];
        return column == 0 ? item.first : item.second;
    }

    Rect cellFrame(Rect row, int column) const {
        return {row.x + column * columnWidth_, row.y, columnWidth_, row.height};
    }

    bool shortcut(desktop::ClassicChoiceList::Shortcut key) {
        if (key.option || key.command) return false;
        if (key.code == 48 && !key.control) {
            desktop::NativeAppKitWindow::focusSiblingView(nativeView(), key.shift);
            return true;
        }
        if (key.code != 14 || !key.control || key.shift) return false;
        owner_.changeVariable();
        return true;
    }

    desktop::sequence::View heading_{[this](auto& painter) {
        const Rect header{0, 0, bounds_.width, std::min(bounds_.height, float(scriptRowHeight))};
        desktop::paintClassicHeader(painter, header);
        desktop::paintClassicHeaderColumn(painter, cellFrame(header, 0), "Name", false, false, 11);
        desktop::paintClassicHeaderColumn(painter, cellFrame(header, 1), "Value", false, false, 11);
    }, {"Unavailable", {}, false, "PRODUCER_TABLE_HEADER_SURFACE_FAILURE", "Script variables heading"}};

    desktop::ClassicChoiceList list_{{
        .label = "Script Variables", .rowHeight = scriptRowHeight, .row = scriptRowStyle,
        .failureVariable = "PRODUCER_SCRIPT_VARIABLE_ROWS_SURFACE_FAILURE", .surfaceName = "Script variable rows",
        .unavailableStatus = "Script rows unavailable", .viewportColour = 0xffffffff,
        .scrollbarLabel = "Script Variables vertical scroll",
        .paintRow = [this](auto& painter, Rect bounds, int row, bool selected) {
            painter.fill(bounds, selected ? scriptRowStyle.selection : scriptRowStyle.background);
            for (int column = 0; column < 2; ++column) {
                const auto area = cellFrame(bounds, column);
                const auto value = cell(row, column);
                painter.text({area.x + 5, area.y, area.width - 10, area.height}, value.toRawUTF8(),
                    desktop::sequence::Font::caption, 12, selected ? 0xffffffff : 0xff000000);
            }
        },
        .accessibleCells = [this](int row, Rect bounds) {
            return std::vector<desktop::ClassicChoiceList::AccessibleCell>{
                {cellFrame(bounds, 0), cell(row, 0).toStdString()}, {cellFrame(bounds, 1), cell(row, 1).toStdString()}};
        },
        .singleSelectionKeyboard = true, .classicScrollbar = true,
        .onActivate = [this](int) { owner_.changeVariable(); },
        .onShortcut = [this](auto key) { return shortcut(key); },
        .onContextMenu = [this](int, auto point) { owner_.showContextMenu(point, false); },
        .onRowClick = [this](int, auto point) { if (point.x >= columnWidth_) owner_.changeVariable(); }
    }, [this](int) { if (selected) selected(); }};
};

class ScriptEditor::DesignerChrome final {
    using Rect = desktop::sequence::Rect;
    using Window = desktop::NativeAppKitWindow;
    enum Button : std::size_t { properties, container, messages, adopt, refresh, call, initialize, variable, buttonCount };

public:
    explicit DesignerChrome(ScriptEditor& editor) : editor_(editor) {
        buttons_.setPreservesMouseFocus(messages, true);
    }

    void layout(int width, int height) {
        bounds_ = {0, 0, static_cast<float>(width), static_cast<float>(height)};
        auto area = bounds_.reduced(8);
        auto header = area.removeFromTop(29);
        frames_[properties] = header.removeFromLeft(137).reduced(2);
        frames_[container] = header.removeFromLeft(90).reduced(2);
        frames_[messages] = header.removeFromLeft(130).reduced(2);
        frames_[adopt] = editor_.sourceText_ ? Rect{} : header.removeFromLeft(133).reduced(2);
        labels_[0] = header;
        auto left = area.removeFromLeft(std::max(0.0f, area.width - std::max(225.0f, std::floor(area.width * 2 / 5))));
        labels_[1] = left.removeFromTop(22);
        sourceFrame_ = left.reduced(2);
        auto top = area.removeFromTop(std::floor(area.height / 2));
        auto routinesHeader = top.removeFromTop(26);
        frames_[refresh] = routinesHeader.removeFromRight(87).reduced(2);
        labels_[2] = routinesHeader;
        frames_[call] = top.removeFromBottom(26).removeFromRight(112).reduced(2);
        routinesFrame_ = top.reduced(2);
        auto variablesHeader = area.removeFromTop(26);
        frames_[initialize] = variablesHeader.removeFromRight(101).reduced(2);
        labels_[3] = variablesHeader;
        frames_[variable] = area.removeFromBottom(26).removeFromRight(119).reduced(2);
        variablesFrame_ = area.reduced(2);
        present();
    }

    void relayout() { layout(static_cast<int>(bounds_.width), static_cast<int>(bounds_.height)); }

    void syncActions() {
        const auto ready = editor_.session_ && editor_.session_->initialized();
        enabled_[refresh] = editor_.sourceText_.has_value();
        enabled_[initialize] = editor_.session_.has_value();
        enabled_[call] = editor_.session_ && editor_.routines_->selectedRow() >= 0;
        enabled_[variable] = ready && editor_.variables_->selectedRow() >= 0;
        captions_[initialize] = ready ? "Reinitialize" : "Initialize";
    }

    bool canCall() const { return enabled_[call]; }
    bool attached() const { return surface_.attached(); }

    std::optional<std::size_t> focusedButton() const {
        if (attached())
            for (std::size_t index = 0; index < frames_.size(); ++index)
                if (buttons_.focused(index)) return index;
        return std::nullopt;
    }

    bool focusButton(std::size_t index) { return attached() && buttons_.focus(index); }

    void present() {
        auto* host = editor_.directEditorView_;
        editor_.routines_->place(host, routinesFrame_);
        editor_.variables_->place(host, variablesFrame_);
        auto& source = *editor_.nativeSource_;
        if (!Window::viewIsShowing(host) || bounds_.empty()) {
            source.detach();
            buttons_.detach();
            surface_.detach();
            return;
        }
        surface_.attach(host, bounds_);
        const auto wasAttached = source.attached();
        if (sourceFrame_.empty() || !source.attach(host, sourceFrame_, bounds_, desktop::ScriptSourceInput::Host::peer)) {
            source.detach();
        } else if (!wasAttached) {
            juce::Logger::writeToLog("Script Source: AppKit text view");
        }
        placeControls(host);
        surface_.invalidate(bounds_);
    }

private:
    static constexpr int buttonKeyOrder[]{1, 2, 3, 4, 5, 7, 8, 10};
    ScriptEditor& editor_;
    std::array<std::string, buttonCount> captions_{"Script Properties...", "Container", "Message Window",
        "Use Inline Source...", "Refresh", "Call Routine(s)", "Initialize", "Set Variable..."};
    std::array<bool, buttonCount> enabled_{true, true, true, true, false, false, false, false};
    Rect bounds_{0, 0, 865, 580}, sourceFrame_{}, routinesFrame_{}, variablesFrame_{};
    std::array<Rect, buttonCount> frames_{};
    std::array<Rect, 4> labels_{};
    desktop::sequence::View surface_{[this](auto& painter) { paint(painter); },
        {"Script Designer controls unavailable", {}, false, "PRODUCER_SCRIPT_DESIGNER_SURFACE_FAILURE",
         "Script Designer controls"}};
    desktop::AppKitControlButtons buttons_{captions_, [this](std::size_t index) { activate(static_cast<Button>(index)); },
        [this](std::size_t index) { if (attached()) surface_.invalidate(frames_[index]); }, false, {}, true};

    std::array<std::string_view, 4> labelText() const { return {editor_.state_, "Source", "Routines", "Variables"}; }

    void placeControls(void* host) {
        std::array<desktop::AppKitControlButtons::Placement, buttonCount> placements{};
        std::vector<std::pair<int, void*>> keys;
        for (std::size_t index = 0; index < frames_.size(); ++index) {
            const auto clip = frames_[index].intersect(bounds_);
            if (clip.empty()) continue;
            placements[index] = {frames_[index], clip, enabled_[index]};
            buttons_.setTitle(index, captions_[index]);
            keys.emplace_back(buttonKeyOrder[index], buttons_.nativeButton(index));
        }
        buttons_.attachInView(host, placements);
        if (auto* routines = editor_.routines_->nativeView()) keys.emplace_back(6, routines);
        if (auto* variables = editor_.variables_->nativeView()) keys.emplace_back(9, variables);
        if (editor_.nativeSource_->attached()) keys.emplace_back(11, editor_.nativeSource_->accessibilityHandle());
        std::ranges::sort(keys, {}, &std::pair<int, void*>::first);
        std::vector<void*> order;
        order.reserve(keys.size());
        for (const auto& [position, view] : keys) order.push_back(view);
        Window::connectKeyViews(order);
        const auto titles = labelText();
        std::array<desktop::AppKitControlButtons::Label, 6> captions{};
        for (std::size_t index = 0; index < labels_.size(); ++index)
            captions[index] = {labels_[index].intersect(bounds_), titles[index]};
        captions[4] = {editor_.variables_->columnHeading(0).intersect(bounds_), "Name", true};
        captions[5] = {editor_.variables_->columnHeading(1).intersect(bounds_), "Value", true};
        buttons_.setLabels(host, captions);
    }

    void activate(Button button) {
        if (!enabled_[button]) return;
        switch (button) {
            case properties: if (editor_.flushSource() && editor_.openProperties) editor_.openProperties(); break;
            case container: if (editor_.openContainer) editor_.openContainer(); break;
            case messages: if (editor_.openMessages) editor_.openMessages(); break;
            case adopt: editor_.adoptSource(); break;
            case refresh: editor_.refreshSource(); break;
            case call: editor_.callRoutines(); break;
            case initialize: editor_.resetOrInitialize(); break;
            case variable: editor_.changeVariable(); break;
            case buttonCount: break;
        }
    }

    void paint(desktop::sequence::Painter& painter) const {
        using desktop::sequence::Font;
        using desktop::sequence::TextAlignment;
        const auto titles = labelText();
        for (std::size_t index = 0; index < labels_.size(); ++index) {
            const auto frame = labels_[index];
            if (titles[index].empty() || frame.empty()) continue;
            painter.text({frame.x + 5, frame.y + 1, frame.width - 10, frame.height - 2}, titles[index],
                Font::caption, 15, 0xff000000, TextAlignment::left, 0.7f, true);
        }
        for (std::size_t index = 0; index < frames_.size(); ++index) {
            if (frames_[index].empty()) continue;
            desktop::paintClassicButton(painter, frames_[index], {captions_[index], 11, enabled_[index],
                false, buttons_.pressed(index), false, buttons_.focused(index), 4, 0.7f});
        }
    }
};

ScriptEditor::ScriptEditor(std::shared_ptr<project::Document> owner,std::function<void(const std::string&,bool)> message,
    std::function<void(const juce::StringArray&)> diagnostic)
    :DocumentEditor(std::move(owner)),routines_(std::make_unique<Rows>()),
    variables_(std::make_unique<Variables>(*this)),report_(std::move(message)),reportDiagnostic_(std::move(diagnostic)) {
    desktop::ScriptSourceInput::Actions actions;
    actions.changed = [this] { draft_ = true; startTimer(450); };
    actions.blurred = [safe = Reference(this)] {
        if (!safe || safe->nativeHelpTransfer_) return;
        juce::MessageManager::callAsync([safe] { if (safe && !safe->nativeHelpTransfer_) safe->flushSource(); });
    };
    actions.changeHistory = [this](bool redo) { if (changeSourceHistory && flushSource()) changeSourceHistory(redo); };
    actions.canChangeHistory = [this](bool redo) { return redo ? !draft_ && document->canRedo() : draft_ || document->canUndo(); };
    nativeSource_ = std::make_unique<desktop::ScriptSourceInput>(std::move(actions));
    chrome_ = std::make_unique<DesignerChrome>(*this);
    routines_->selected=[this]{syncControls();};
    variables_->selected=[this]{syncControls();};
    routines_->activated=[this]{callRoutines();};
    routines_->contextMenu = [this](auto position) { showContextMenu(position, true); };
    refreshDocument(SessionUpdate::opening);
}
ScriptEditor::~ScriptEditor() {
    stopTimer();
    if(dismissInlineSource_)dismissInlineSource_();
}
void ScriptEditor::showContextMenu(desktop::sequence::Point position, bool routine) {
    const auto caption = routine ? TRANS("Call Routine(s)") : TRANS("Set Variable...");
    if (!contextMenu_) contextMenu_ = std::make_unique<desktop::ClassicContextMenu>();
    const std::array items{desktop::ClassicContextMenu::Item{1, caption, !routine || chrome_->canCall()}};
    const auto name = routine ? "Script routine menu" : "Script variable menu";
    const auto failure = routine ? "PRODUCER_SCRIPT_ROUTINE_MENU_SURFACE_FAILURE" : "PRODUCER_SCRIPT_VARIABLE_MENU_SURFACE_FAILURE";
    const auto finish = [safe = Reference(this), routine](int result) {
        if (!safe) return;
        if (routine) {
            safe->routines_->restoreNativeFocus();
            if (result == 1) safe->callRoutines();
        } else {
            safe->variables_->restoreNativeFocus();
            if (result == 1) safe->changeVariable();
        }
    };
    contextMenu_->openOnScreen(directEditorView_, position, items, name, failure, {.embed=routine}, finish);
}

bool ScriptEditor::snapshotContextMenu(const juce::File& file) const {
    return contextMenu_ && contextMenu_->snapshot(file);
}
void ScriptEditor::resizeEditor(int width, int height) {
    chrome_->layout(width, height);
}

void ScriptEditor::setDirectEditorView(void* view) {
    directEditorView_ = view;
    chrome_->present();
}

bool ScriptEditor::focusDirectEditor() {
    return routines_->restoreNativeFocus();
}

void* ScriptEditor::nativeDialogOwner() const {
    return directEditorView_;
}

bool ScriptEditor::hasNativeDesigner() const {
    return chrome_->attached();
}
std::optional<ScriptEditor::NativeFocus> ScriptEditor::nativeEditorFocus() const {
    if (routines_->hasNativeFocus()) return NativeFocus{.list=NativeListFocus::routines};
    if (variables_->hasNativeFocus()) return NativeFocus{.list=NativeListFocus::variables};
    if (auto button = chrome_->focusedButton()) return NativeFocus{.button=button};
    return std::nullopt;
}

bool ScriptEditor::restoreNativeEditorFocus(const NativeFocus& focus) {
    if (focus.button) return chrome_->focusButton(*focus.button);
    if (focus.list == NativeListFocus::routines) return routines_->restoreNativeFocus();
    if (focus.list == NativeListFocus::variables) return variables_->restoreNativeFocus();
    return false;
}

bool ScriptEditor::hasSourceFocus() const {
    return nativeSource_->focused();
}

bool ScriptEditor::beginNativeSourceHelpTransfer() {
    nativeHelpTransfer_ = nativeSource_->focused();
    return nativeHelpTransfer_;
}

void ScriptEditor::endNativeSourceHelpTransfer(bool restoreFocus) {
    if (!nativeHelpTransfer_) return;
    nativeHelpTransfer_ = false;
    if (restoreFocus && nativeSource_->attached() && desktop::NativeAppKitWindow::viewIsShowing(directEditorView_)) {
        nativeSource_->focus();
    }
}

void ScriptEditor::report(const std::string& text,bool selectMessage) {
    if(report_)report_(text,selectMessage);
}
void ScriptEditor::reportSyntaxError(const std::string& issue,
    const std::optional<project::ScriptSourcePosition>& position,SessionUpdate update) {
    if(!position||!reportDiagnostic_){
        report("Refresh — "+issue);
        return;
    }
    const auto formatNumber=[](std::size_t value){return juce::String(static_cast<juce::int64>(value));};
    const auto fileName=update==SessionUpdate::opening
        ?juce::String{}:juce::String(document->path().filename().string());
    reportDiagnostic_({
        "Script error in "+fileName+
            ", line "+formatNumber(position->line)+", column "+formatNumber(position->column)+".",
        "Near: "+juce::String(position->token),
        "Microsoft AudioVBScript syntax error: Invalid expression or missing line break",
        "Error Code: 0x88781223"
    });
}
void ScriptEditor::refreshDocument() {
    refreshDocument(SessionUpdate::replacing);
}
void ScriptEditor::refreshDocument(SessionUpdate update) {
    const auto data=dm::inspectScript(document->root());
    if(data.source!=sourceText_||data.language!=language_){
        const bool sourceChanged=data.source!=sourceText_;
        sourceText_=data.source;
        language_=data.language;
        if(sourceChanged&&!draft_){
            const auto text=juce::String(sourceText_.value_or(""));
            const auto normalized=text.replace("\r\n","\n").replaceCharacter('\r','\n');
            nativeSource_->setText(normalized.toStdString());
        }
        rebuildSession(update);
    }
    const auto state = sourceText_ ? juce::String(language_) + (session_ && session_->initialized() ? "  •  Initialized" : "")
                                   : "External source: " + juce::String(data.sourceFile);
    nativeSource_->setEditable(sourceText_.has_value());
    state_ = state.toStdString();
    chrome_->syncActions();
    chrome_->relayout();
}
void ScriptEditor::syncControls() {
    chrome_->syncActions();
    chrome_->present();
}
void ScriptEditor::refreshVariables() {
    variables_->refresh(session_?&*session_:nullptr);
    syncControls();
}
void ScriptEditor::rebuildSession(SessionUpdate update) {
    const auto selection=routines_->selectedNames();
    std::optional<project::ScriptSession> compiled;
    if(sourceText_)try{
        compiled.emplace(language_,*sourceText_);
        if(const auto* error=compiled->firstSyntaxError()){
            reportSyntaxError(error->issue,error->syntaxPosition,update);
            compiled.reset();
        }
    }catch(const project::ScriptError& e){reportSyntaxError(e.what(),e.position(),update);}
    catch(const std::exception& e){report(std::string("Refresh — ")+e.what());}
    if(update!=SessionUpdate::refreshing||!compiled||!session_)session_=std::move(compiled);
    auto& items=routines_->items;
    items.clear();
    if(session_)for(const auto& routine:session_->routines())
        items.push_back({juce::String(routine.name),!routine.issue.empty()});
    std::ranges::sort(items,[](const auto& left,const auto& right){
        return left.name.compareIgnoreCase(right.name)<0;
    });
    juce::SparseSet<int> rows;
    for(std::size_t i=0;i<items.size();++i)
        if(selection.contains(items[i].name))rows.addRange({static_cast<int>(i),static_cast<int>(i)+1});
    routines_->refresh();
    if(rows.isEmpty()&&!items.empty())rows.addRange({0,1});
    routines_->selectRows(rows);
    refreshVariables();
}
void ScriptEditor::recheckSavedSource() {
    if(sourceText_&&!session_)rebuildSession(SessionUpdate::replacing);
}
void ScriptEditor::refreshSource() {
    const bool pending=draft_;
    if(!flushSource())return;
    if(!pending)rebuildSession(SessionUpdate::refreshing);
    try{
        if(refreshReferences)refreshReferences();
    }catch(const std::exception& e){report(std::string("Refresh — ")+e.what());}
    refreshDocument();
}
void ScriptEditor::timerCallback(){
    if (!nativeHelpTransfer_) flushSource();
}
bool ScriptEditor::flushSource() {
    // The editor buffer includes the IME preedit. Keep the timer running until the IME commits or cancels it.
    if (nativeSource_->hasMarkedText()) return false;
    stopTimer();
    if(!draft_)return true;
    try {
        const auto entered = juce::String(nativeSource_->text());
        auto value=entered.toStdString();
        if(sourceText_&&sourceText_->find("\r\n")!=std::string::npos)
            value=entered.replace("\n","\r\n").toStdString();
        const bool applied=document->apply("Edit Script Source",[&](auto& root){dm::setScriptSource(root,value);});
        draft_=false;
        if(applied&&changed)changed();
        else refreshDocument();
        return true;
    }catch(const std::exception& e){report(e.what());return false;}
}
bool ScriptEditor::initialize(bool reportSuccess) {
    try {
        auto trial=*session_;
        const auto notifications=performActions(trial.initialize(isPlaying));
        session_=std::move(trial);
        for(const auto& notification:notifications)report("Initialize — "+notification);
        if(reportSuccess)report("Initialized");
        refreshDocument();
        refreshVariables();
        return true;
    }catch(const std::exception& e){report(std::string("Initialize — ")+e.what());return false;}
}
void ScriptEditor::resetOrInitialize() {
    if(!flushSource()||!session_||!performActions)return;
    if(!session_->initialized()){initialize(true);return;}
    session_->reset();
    report("Reinitialized — variables cleared");
    refreshDocument();
    refreshVariables();
}
void ScriptEditor::callRoutines() {
    if(!flushSource()||!session_||!performActions)return;
    const auto names=routines_->selectedNames();
    if(names.isEmpty()||(!session_->initialized()&&!initialize(false)))return;
    for(const auto& selected:names){
        const auto name=selected.toStdString();
        try{
            auto trial=*session_;
            const auto notifications=performActions(trial.call(name,isPlaying));
            session_=std::move(trial);
            if(notifications.empty())report("Called "+name,true);
            else for(std::size_t index=0;index<notifications.size();++index)
                report(name+" — "+notifications[index],index+1==notifications.size());
        }catch(const std::exception& e){report(name+" — "+e.what());}
    }
    refreshVariables();
}
void ScriptEditor::changeVariable() {
    if(!flushSource()||!session_||!session_->initialized())return;
    const auto row=variables_->selectedRow();
    if(row<0||static_cast<std::size_t>(row)>=session_->variables().size())return;
    const auto& selected=std::next(session_->variables().begin(),row)->second;
    const auto selectedType=std::holds_alternative<bool>(selected.value)?2:
        std::holds_alternative<std::string>(selected.value)?3:1;
    const auto initialValue = project::scriptValueText(selected.value);
    auto [form, fields] = variableForm(*this, selected.name, initialValue, selectedType);
    const auto nativeFocus = nativeEditorFocus();
    variableSheet_.show(nativeDialogOwner(), variableTitle, true,
        [safe=Reference(this), nativeFocus, name=selected.name]
        (std::optional<desktop::TextChoiceContent::Value> value) {
            if (!safe) return;
            if (nativeFocus) safe->restoreNativeEditorFocus(*nativeFocus);
            if (!value) return;
            safe->setVariable(name, juce::String(std::get<std::string>((*value)[1])), std::get<int>((*value)[0]));
        }, std::move(form), std::move(fields));
}

void ScriptEditor::setVariable(const std::string& name, const juce::String& value, int type) {
    if (!session_) return;
    try {
        session_->setValue(name, inputValue(value, type));
        refreshVariables();
    } catch (const std::exception& error) {
        report(error.what());
    }
}

bool ScriptEditor::snapshotVariableForm(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && variableSheet_.snapshot(file.getFullPathName().toRawUTF8());
}

bool ScriptEditor::snapshotVariableChoices(const juce::File& file) const {
    return file.getParentDirectory().createDirectory() && variableSheet_.snapshotChoices(file.getFullPathName().toRawUTF8());
}

void ScriptEditor::adoptSource() {
    const auto data=dm::inspectScript(document->root());
    if(data.source)return;
    if(document->path().empty()||data.sourceFile.empty()){
        report("The external source has no local file reference.");
        return;
    }
    const auto resolution=project::resolveReference(document->path(),data.sourceFile);
    if(!resolution.path){report(resolution.problem);return;}
    constexpr auto title="Use Inline Source";
    constexpr auto message="Copy the referenced file into this Script. Undo restores the external reference.";
    const auto finish=[safe=Reference(this),
                       path=*resolution.path,revision=document->revision()](int choice){
        if(!safe||choice!=1||safe->document->revision()!=revision)return;
        try{
            const auto text=sourceFromFile(path);
            if(safe->document->apply("Use Inline Script Source",[&](auto& root){dm::setScriptSource(root,text);})&&safe->changed)safe->changed();
        }catch(const std::exception& e){safe->report(e.what());}
    };
    if(auto dismiss=std::exchange(dismissInlineSource_,{}))dismiss();
    const auto nativeFocus = nativeEditorFocus();
    const auto finishNative = [safe=Reference(this), nativeFocus, finish](int choice) {
        finish(choice);
        if (safe && nativeFocus && !safe->restoreNativeEditorFocus(*nativeFocus))
            safe->nativeSource_->focus();
    };
    desktop::showClassicMessageWindow(nativeDialogOwner(),
        {.title=title,.message=message,.icon=desktop::MessageBoxIcon::none,
         .buttons={{"Copy Source",1},{"Cancel",0}},.cancelled=0,.compactButtons=true},
        finishNative,&dismissInlineSource_);
}
