#include "AudioPathEditor.h"
#include "../appearance/AudioPathBusesContent.h"
#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../appearance/AppKitColumnHeader.h"
#include "../appearance/ChoiceListPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicContextMenu.h"
#include "../appearance/NativeAppKitWindow.h"
#include "../appearance/NativeDragPreview.h"
#include "../appearance/TableColumns.h"
#include "../appearance/ViewportWheel.h"
#include <producer/formats/directmusic.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace dm=producer::formats::directmusic;
using producer::formats::Chunk;
namespace {
using ChoiceForm = desktop::TextChoiceContent;

ChoiceForm::Form audioPathForm(const char* title, const char* instruction, int width, int height, float buttonTop,
                               const char* status, const char* failureVariable) {
    const auto apply = TRANS("Apply");
    const auto cancel = TRANS("Cancel");
    const float applyWidth = apply == "Apply" ? 57 : 46;
    const float cancelWidth = cancel == "Cancel" ? 61 : 73;
    const auto left = std::floor((width - applyWidth - cancelWidth - 16) / 2);
    return {width, height, {left, buttonTop, applyWidth, 28}, {left + applyWidth + 16, buttonTop, cancelWidth, 28},
        TRANS(title).toStdString(), TRANS(instruction).toStdString(), apply.toStdString(), cancel.toStdString(),
        status, failureVariable, title, false, true};
}

ChoiceForm::Field audioPathChoice(const char* label, const juce::StringArray& names, int selected, int formWidth) {
    ChoiceForm::Choices choices{{}, selected};
    for (int i = 0; i < names.size(); ++i) {
        const auto name = names[i];
        choices.items.push_back({i + 1, name.toStdString(), producerJapaneseTextHeight(name, 12, 11), true});
    }
    const auto width = juce::roundToInt(formWidth * 0.8f);
    const auto left = static_cast<float>((formWidth - width) / 2);
    return {{left, 104, static_cast<float>(width), 22}, TRANS(label).toStdString(), std::move(choices), label};
}

ChoiceForm::Field audioPathTextField(const char* label, const juce::String& value, int formWidth, float top,
                                    bool readOnly = false) {
    const auto width = juce::roundToInt(formWidth * 0.8f);
    const auto left = static_cast<float>((formWidth - width + 1) / 2);
    return {{left, top, static_cast<float>(width), 22}, TRANS(label).toStdString(), value.toStdString(), label,
        true, readOnly};
}

std::int64_t integer(juce::String value,std::int64_t low,std::int64_t high) {
    const auto input=value.trim().toStdString();std::int64_t number=0;
    const auto end=input.data()+input.size();
    const auto parsed=std::from_chars(input.data(),end,number);
    if(parsed.ec!=std::errc{}||parsed.ptr!=end||number<low||number>high)
        throw std::runtime_error("Enter a whole number within the field's range");
    return number;
}
juce::String channels(std::uint32_t base,std::uint32_t count) {
    const auto first=juce::String(static_cast<juce::int64>(base)+1);
    return count==1?first:first+"–"+juce::String(static_cast<juce::int64>(base)+count);
}
enum MixColumn { mixGroupColumn=1,busColumn,bufferColumn,effectsColumn };
constexpr int aecItem=1,fileOutputItem=6,wavesItem=10;
constexpr std::array paletteNames{"AEC","Chorus","Compressor","Distortion","Echo","FileOutput","Flanger",
    "Gargle","ParamEq","WavesReverb"};
bool availableEffect(int item) {return item==fileOutputItem||item==wavesItem;}
juce::String nextEffectName(int item,const std::vector<dm::AudioPathEffect>& effects) {
    const juce::String base=paletteNames[static_cast<std::size_t>(item-1)];
    for(std::size_t index=1;;++index){
        const auto name=base+juce::String(index);
        if(std::none_of(effects.begin(),effects.end(),[&](const auto& effect){return effect.name==name.toStdString();}))
            return name;
    }
}


std::vector<desktop::InsertEffectContent::Entry> effectChoices(const std::vector<dm::AudioPathEffect>& effects) {
    std::vector<desktop::InsertEffectContent::Entry> choices;
    choices.reserve(paletteNames.size());
    for (std::size_t i = 0; i < paletteNames.size(); ++i) {
        const auto id = static_cast<int>(i) + 1;
        const std::string name = paletteNames[i];
        const auto enabled = availableEffect(id);
        choices.push_back({{id, name + " : " + name, 11, enabled}, enabled ? nextEffectName(id, effects).toStdString() : ""});
    }
    return choices;
}

juce::String typeName(const dm::AudioPathEffect& effect) {
    if(effect.classId==dm::fileOutputClass)return "FileOutput";
    if(effect.classId==dm::wavesReverbClass)return "Waves Reverb";
    if(effect.classId==dm::audioSendClass)return "Send";
    return "Unsupported effect";
}
constexpr std::uint32_t effectColour=0xff000080;
constexpr int minEffectPaletteWidth = 105, maxEffectPaletteWidth = 255;


using desktop::NativeAppKitWindow;
namespace seq = desktop::sequence;

seq::Point centre(seq::Rect area) { return {area.x + area.width / 2, area.y + area.height / 2}; }

struct EffectCaption {
    std::string name;
    int width;
};

void paintEffectCaptions(desktop::sequence::Painter& painter, desktop::sequence::Rect bounds,
                         const std::vector<EffectCaption>& captions, std::optional<std::size_t> selected) {
    painter.clip(bounds, [&] {
        auto x = bounds.x + 1.0f;
        for (std::size_t index = 0; index < captions.size() && x < bounds.right(); ++index) {
            const auto& caption = captions[index];
            const auto width = static_cast<float>(caption.width);
            const bool highlighted = selected == index;
            if (highlighted) painter.fill({x, bounds.y + 1, width - 1, bounds.height - 2}, effectColour);
            painter.text({x + 4, bounds.y + 1, width - 9, bounds.height - 2}, caption.name,
                desktop::sequence::Font::caption, 12, highlighted ? 0xffffffff : 0xff000000,
                desktop::sequence::TextAlignment::left, 1, true);
            painter.fill({x + width - 1, bounds.y + 3, 1, bounds.height - 6}, 0xffa9a9a9);
            x += width;
        }
    });
}

constexpr int effectPaletteRowHeight = 21;
constexpr desktop::ChoiceListStyle effectPaletteStyle{.selection = effectColour, .inset = 5,
    .highlightDisabled = true, .disabledText = 0xff696969, .selectedDisabledText = 0xffffffff, .ellipsize = true};
constexpr auto effectPaletteAvailableHelp = "Drag to a buffer's Effects List";
constexpr auto effectPaletteUnavailableHelp = "This effect is unavailable for insertion";

void paintEffectPaletteRow(desktop::sequence::Painter& painter, desktop::sequence::Rect bounds,
                           int row, bool selected) {
    desktop::paintClassicChoiceRow(painter, bounds, paletteNames[static_cast<std::size_t>(row)], selected,
                                  availableEffect(row + 1), effectPaletteStyle, 12);
}


juce::String busLabel(std::uint32_t bus) {
    switch(bus){
    case dm::audioBusLeft:return "Left";
    case dm::audioBusRight:return "Right";
    case dm::audioBusReverbSend:return "Reverb Send";
    case dm::audioBusChorusSend:return "Chorus Send";
    default:return "Bus "+juce::String(bus);
    }
}
enum BusChoice { mono, stereo, reverb, chorus, left, right };

class AudioPathBusDraft {
public:
    explicit AudioPathBusDraft(const dm::AudioPathBuffer& buffer)
        : originalChannels(buffer.channels), initial(dm::audioPathInputBuses(buffer)),
          value{originalChannels, initial} {}

    const desktop::AudioPathBusesContent::Value& current() const { return value; }

    bool canAdd(int row) const {
        if (row == mono || row == stereo) return value.buses.empty();
        if ((row != left && row != right) || value.buses.size() >= 2) return false;
        const auto bus = row == left ? dm::audioBusLeft : dm::audioBusRight;
        return std::ranges::find(value.buses, bus) == value.buses.end();
    }

    void add(int row) {
        if (!canAdd(row)) return;
        value.channels = row == mono ? 1 : 2;
        if (row == mono || row == stereo || row == left) value.buses.push_back(dm::audioBusLeft);
        if (row == stereo || row == right) value.buses.push_back(dm::audioBusRight);
    }

    void remove(int row) {
        if (row >= 0 && static_cast<std::size_t>(row) < value.buses.size())
            value.buses.erase(value.buses.begin() + row);
    }

    void reset() {
        value.channels = originalChannels;
        value.buses = {dm::audioBusLeft};
        if (value.channels == 2) value.buses.push_back(dm::audioBusRight);
    }

    bool canAccept() const {
        return (value.channels == originalChannels && value.buses == initial)
            || dm::validAudioPathInputBuses(value.channels, value.buses);
    }

    juce::String label(std::uint32_t bus) const {
        return value.channels == 1 && bus == dm::audioBusLeft ? "Mono" : busLabel(bus);
    }

private:
    unsigned originalChannels;
    std::vector<std::uint32_t> initial;
    desktop::AudioPathBusesContent::Value value;
};

using BusesForm = desktop::AudioPathBusesContent;

BusesForm::State busState(const AudioPathBusDraft& draft) {
    BusesForm::State state{draft.current(), {}, {}, draft.canAccept()};
    for (auto bus : state.value.buses) state.names.push_back(draft.label(bus).toStdString());
    for (std::size_t row = 0; row < state.canAdd.size(); ++row)
        state.canAdd[row] = draft.canAdd(static_cast<int>(row));
    return state;
}
}


class AudioPathEditor::EffectPalette final {
public:
    explicit EffectPalette(AudioPathEditor& owner) : owner_(owner) {
        std::vector<desktop::ClassicPopupItem> items;
        items.reserve(paletteNames.size());
        for (std::size_t index = 0; index < paletteNames.size(); ++index)
            items.push_back({static_cast<int>(index), paletteNames[index], 12, availableEffect(static_cast<int>(index + 1))});
        list_.setItems(std::move(items), -1, false);
    }

    void place(void* host, seq::Rect frame) {
        auto heading = frame.removeFromTop(24);
        bounds_ = frame;
        if (host && !heading.empty()) {
            heading_.attach(host, heading);
            heading_.invalidate({0, 0, heading.width, heading.height});
            const desktop::AppKitControlButtons::Label label{heading, "Effect Palette"};
            captions_.setLabels(host, std::span(&label, 1));
        } else {
            heading_.detach();
            captions_.detach();
        }
        if (!host || frame.empty() || frame.height < effectPaletteRowHeight) {
            if (host_) detachRows();
        } else if (host == host_) {
            list_.setFrame(frame);
        } else {
            detachRows();
            host_ = list_.attach(host, frame) ? host : nullptr;
        }
    }

    seq::Rect bounds() const { return bounds_; }
    void* nativeView() const { return host_ ? list_.nativeView() : nullptr; }

    bool snapshotDrag(const juce::File& file) const {
        return file.getParentDirectory().createDirectory() && preview_.writePNG(file.getFullPathName().toRawUTF8());
    }

private:
    struct Drag {
        int item;
        seq::Rect bounds;
        seq::Point offset;
        std::uint64_t revision;
    };

    void insertEffect(int row) {
        if (availableEffect(row + 1)) owner_.insertEffect(row + 1);
    }

    void detachRows() {
        drag_.reset();
        preview_.close();
        list_.detach();
        host_ = nullptr;
    }

    void handleDrag(const desktop::ClassicChoiceList::RowDrag& event) {
        using Phase = desktop::ClassicChoiceList::RowDrag::Phase;
        if (event.phase == Phase::begin) {
            if (!host_ || event.rowBounds.empty() || !owner_.valid_ || !availableEffect(event.row + 1)) return;
            const auto row = event.rowBounds;
            const seq::Point offset{std::clamp(row.x - event.pointer.x, -row.width, 0.0f),
                               std::clamp(row.y - event.pointer.y, -row.height, 0.0f)};
            drag_ = Drag{event.row + 1, {event.pointer.x + offset.x, event.pointer.y + offset.y, row.width, row.height},
                         offset, owner_.document->revision()};
            const seq::Rect size{0, 0, row.width, row.height};
            preview_.show(host_, drag_->bounds, [size, row = event.row, selected = list_.selectedRow() == event.row](auto& painter) {
                painter.withOpacity(size, 0.6f, [&] { paintEffectPaletteRow(painter, size, row, selected); });
            }, {"Effect drag unavailable", {}, false, "PRODUCER_AUDIOPATH_PALETTE_DRAG_SURFACE_FAILURE",
                "AudioPath effect palette drag"}, [this] { finishDrag(false); });
        } else if (event.phase == Phase::move && drag_) {
            drag_->bounds.x = event.pointer.x + drag_->offset.x;
            drag_->bounds.y = event.pointer.y + drag_->offset.y;
            preview_.move(drag_->bounds);
        } else if (event.phase == Phase::end) {
            releaseDrag(event.pointer);
        }
    }

    void releaseDrag(seq::Point);
    void finishDrag(bool accepted) {
        const auto previous = std::exchange(drag_, {});
        if (!previous) return;
        auto* view = nativeView();
        if (accepted || !view) {
            preview_.dismiss(std::nullopt);
            return;
        }
        const auto destination = centre(NativeAppKitWindow::viewBoundsOnScreen(view, {0, 0, bounds_.width, bounds_.height}));
        const auto shape = previous->bounds;
        preview_.dismiss(seq::Rect{destination.x - shape.width / 2, destination.y - shape.height / 2, shape.width, shape.height});
    }

    AudioPathEditor& owner_;
    void* host_ = nullptr;
    seq::Rect bounds_;
    std::optional<Drag> drag_;
    desktop::NativeDragPreview preview_;
    desktop::sequence::View heading_{[this](auto& painter) {
        painter.text({9, 1, bounds_.width - 18, 22}, "Effect Palette", desktop::sequence::Font::caption, 15, 0xff000000);
    }, {"Heading unavailable", {}, false, "PRODUCER_AUDIOPATH_PALETTE_HEADING_SURFACE_FAILURE",
        "AudioPath effect palette heading"}};
    desktop::AppKitControlButtons captions_{std::span<const std::string>{}, {}, {}, false};
    desktop::ClassicChoiceList list_{{
        .label = "Effect Palette", .rowHeight = effectPaletteRowHeight, .row = effectPaletteStyle,
        .failureVariable = "PRODUCER_AUDIOPATH_PALETTE_SURFACE_FAILURE", .surfaceName = "AudioPath effect palette",
        .unavailableStatus = "Effect Palette unavailable", .unavailableTooltip = effectPaletteUnavailableHelp,
        .viewportColour = 0xffffffff, .onDoubleClick = [this](int row) { insertEffect(row); },
        .singleSelectionKeyboard = true, .classicScrollbar = true,
        .onActivate = [this](int row) { insertEffect(row); }, .documentKeyLoop = true,
        .onShortcut = [this](auto key) {
            const auto row = list_.selectedRow();
            return !key.command && !key.control && !key.option && (key.code == 36 || key.code == 76)
                && row >= 0 && !availableEffect(row + 1);
        },
        .activateOnSingleClick = false, .onRowDrag = [this](const auto& event) { handleDrag(event); },
        .availableTooltip = effectPaletteAvailableHelp
    }, {}};
};

class AudioPathEditor::MixTable final
{

    AudioPathEditor& owner_;

public:
    explicit MixTable(AudioPathEditor& editor) : owner_(editor) { createNativeRows(); }

    void place(void* host, seq::Rect bounds) {
        frame_ = bounds;
        headerFrame_ = bounds.removeFromTop(rowHeight);
        auto body = bounds;
        const bool vertical = rowCount() * rowHeight > body.height;
        fitColumns(static_cast<int>(body.width) - (vertical ? scrollbarWidth : 0));
        const bool horizontal = columns_.width() > (body.width - (vertical ? scrollbarWidth : 0));
        horizontalFrame_ = horizontal ? body.removeFromBottom(scrollbarWidth) : seq::Rect{};
        verticalFrame_ = rowCount() * rowHeight > body.height ? body.removeFromRight(scrollbarWidth) : seq::Rect{};
        if (!vertical && !verticalFrame_.empty()) fitColumns(static_cast<int>(body.width));
        if (!horizontalFrame_.empty()) horizontalFrame_.width = body.width;
        bodyFrame_ = body;
        bodyFrame_.height = std::min(body.height, static_cast<float>(rowCount()) * rowHeight);
        host_ = host;

        auto* rowsHost = bodyFrame_.height >= rowHeight && !bodyFrame_.empty() ? host : nullptr;
        if (rowsHost != nativeHost_) {
            resetNativeDrag();
            nativeRows_->detach();
            nativeHost_ = rowsHost && nativeRows_->attach(rowsHost, bodyFrame_) ? rowsHost : nullptr;
        } else if (nativeHost_) {
            nativeRows_->setFrame(bodyFrame_);
        }
        setOffset(offsetX_, offsetY_);
        refreshColumnPresentation();
    }

    seq::Rect bounds() const { return bodyFrame_; }
    bool hasNativeFocus() const { return nativeHost_ && nativeRows_->hasKeyboardFocus(); }
    void* nativeView() const { return nativeHost_ ? nativeRows_->nativeView() : nullptr; }

    bool focusNativeRows() {
        if (!nativeHost_) return false;
        nativeRows_->focus();
        return true;
    }

    std::function<void(int)> paletteDropTarget(seq::Point screen) {
        if (!nativeHost_) return {};
        const auto target = nativeEffectTarget(screen);
        if (!target) return {};
        return [this, target = *target](int item) {
            owner_.selectMixRow(target.row, effectAt(target.row, target.x));
            owner_.insertEffect(item);
        };
    }

    bool snapshotEffectCellDrag(const juce::File& file) const {
        return nativeHost_ && nativeDrag_ && file.getParentDirectory().createDirectory()
            && nativePreview_.writePNG(file.getFullPathName().toRawUTF8());
    }

    bool syncing = false;

    void updateContent() {
        updateEffectCaptions();
        syncNativeItems();
        place(host_, frame_);
    }

    void select(int row) {
        const juce::ScopedValueSetter guard(syncing, true);
        nativeRows_->setSelectedRow(row, true);
    }

private:
    void reorderEffect(int row, std::size_t from, std::optional<std::size_t> position) {
        owner_.selectMixRow(row, position);
        if (!owner_.buffer_) return;
        const auto buffer = *owner_.buffer_;
        const auto count = owner_.path_.buffers[buffer].effects.size();
        if (!count || from >= count) return;
        const auto to = position.value_or(count - 1);
        owner_.commit("Reorder AudioPath Effect", [&](auto& path) {
            dm::moveAudioPathEffect(path, buffer, from, to);
            owner_.effect_ = to;
        });
    }

    static constexpr int unlimited = std::numeric_limits<int>::max();
    static constexpr int rowHeight = 24;
    static constexpr int scrollbarWidth = 18;

    struct EffectTarget {
        int row, x;
    };
    struct EffectPress {
        int row;
        std::size_t buffer, effect;
        seq::Point offset;
        std::uint64_t revision;
    };
    struct EffectDrag {
        EffectPress press;
        seq::Rect bounds;
    };

    void createNativeRows() {
        using List = desktop::ClassicChoiceList;
        nativeRows_ = std::make_unique<List>(List::Style{
            .label = "AudioPath signal routing", .rowHeight = rowHeight, .row = {},
            .failureVariable = "PRODUCER_AUDIOPATH_EFFECT_CELL_SURFACE_FAILURE", .surfaceName = "AudioPath routing rows",
            .unavailableStatus = "AudioPath routing unavailable", .viewportColour = 0xffffffff,
            .onDoubleClick = [this](int row) { editColumn(row == clickedRow_ ? clickedColumn_ : 0); },
            .paintRow = [this](auto& painter, auto bounds, int row, bool selected) {
                bounds.x -= offsetX_;
                bounds.width = static_cast<float>(columns_.width());
                painter.fill(bounds, selected ? 0xffe2edf6 : 0xffffffff);
                for (int column = mixGroupColumn; column <= effectsColumn; ++column) {
                    auto cell = columnBounds(column);
                    cell.x += bounds.x;
                    cell.y = bounds.y;
                    if (!cell.intersect(painter.dirty()).empty()) paintRoutingCell(painter, cell, row, column);
                }
            },
            .accessibleCells = [this](int row, auto bounds) { return nativeCells(row, bounds); },
            .singleSelectionKeyboard = true,
            .onActivate = [this](int) { owner_.editBuses(); },
            .showScrollbar = false, .frameInset = 0, .documentKeyLoop = true,
            .onContextMenu = [this](int row, auto screen) {
                const auto point = desktop::NativeAppKitWindow::viewPointFromScreen(nativeRows_->nativeView(), screen);
                clickNativeRow(row, point, true);
            },
            .onRowClick = [this](int row, auto point) { clickNativeRow(row, point, false); },
            .onScroll = [this](int offset) {
                offsetY_ = offset;
                updateScrollbars();
            },
            .activateOnSingleClick = false,
            .onRowDrag = [this](const auto& event) { dragNativeEffect(event); },
            .onWheel = [this](float x, float y, bool shift) { return scrollWheel(x, y, shift); }
        }, [this](int row) { if (!syncing) owner_.selectMixRow(row); });
    }

    void syncNativeItems() {
        std::vector<desktop::ClassicPopupItem> items;
        items.reserve(owner_.mixRows_.size());
        for (int row = 0; row < rowCount(); ++row)
            items.push_back({row, "Row " + std::to_string(row + 1), 12, true});
        nativeRows_->setItems(std::move(items), nativeRows_->selectedRow(), false);
    }

    seq::Rect columnBounds(int column) const {
        return {float(columns_.start(column - 1)), 0, float(columns_.width(column - 1)), rowHeight};
    }

    void fitColumns(int width) {
        if (width == fittedWidth_) return;
        fittedWidth_ = width;
        columns_.fit(width);
    }

    void updateScrollbars() {
        if (host_ && !verticalFrame_.empty()) {
            vertical_.attachRange(host_, verticalFrame_, {double(rowCount()) * rowHeight,
                bodyFrame_.height, double(offsetY_), rowHeight}, frame_);
        } else vertical_.detach();
        if (host_ && !horizontalFrame_.empty()) {
            horizontal_.attachRange(host_, horizontalFrame_, {double(columns_.width()),
                bodyFrame_.width, double(offsetX_), 20}, frame_);
        } else horizontal_.detach();
    }

    void setOffset(int x, int y) {
        const int previousX = offsetX_;
        offsetX_ = std::clamp(x, 0, std::max(0, columns_.width() - static_cast<int>(bodyFrame_.width)));
        offsetY_ = std::clamp(y, 0, std::max(0, rowCount() * rowHeight - static_cast<int>(bodyFrame_.height)));
        if (nativeHost_) nativeRows_->setScrollOffset(offsetY_);
        if (offsetX_ != previousX) refreshColumnPresentation();
        else updateScrollbars();
    }

    bool scrollWheel(float x, float y, bool shift) {
        const auto delta = desktop::viewportWheelOffset(x, y, shift, false,
            !horizontalFrame_.empty(), !verticalFrame_.empty(), 20, rowHeight);
        if (delta[0] == 0 && delta[1] == 0) return false;
        setOffset(offsetX_ + delta[0], offsetY_ + delta[1]);
        return true;
    }

    void refreshColumnPresentation() {
        header_.place(host_, headerFrame_, offsetX_);
        if (nativeHost_) nativeRows_->refreshPresentation();
        updateScrollbars();
    }

    std::optional<std::size_t> bufferForRow(int row) const {
        return juce::isPositiveAndBelow(row, rowCount()) ? owner_.mixRows_[static_cast<std::size_t>(row)].buffer
                                                         : std::nullopt;
    }

    std::optional<std::size_t> effectAt(int row, int x) const {
        const auto& captions = captionsFor(bufferForRow(row));
        int end = 1;
        for (std::size_t index = 0; index < captions.size(); ++index) {
            end += captions[index].width;
            if (x < end) return index;
        }
        return {};
    }

    int columnAt(int x) const {
        for (int column = mixGroupColumn; column <= effectsColumn; ++column)
            if (x < columnBounds(column).right()) return column;
        return 0;
    }

    std::vector<desktop::ClassicChoiceList::AccessibleCell> nativeCells(int row, desktop::sequence::Rect bounds) const {
        std::vector<desktop::ClassicChoiceList::AccessibleCell> cells;
        for (int column = mixGroupColumn; column <= effectsColumn; ++column) {
            const auto cell = columnBounds(column);
            const auto x = bounds.x + cell.x - offsetX_;
            juce::String title = routingCaption(row, column);
            if (column == effectsColumn) {
                juce::StringArray names;
                for (const auto& caption : captionsFor(bufferForRow(row))) names.add(juce::String(caption.name));
                title = names.isEmpty() ? juce::String("Effects List") : "Effects List: " + names.joinIntoString(" | ");
            }
            cells.push_back({{x, bounds.y, cell.width, bounds.height}, title.toStdString()});
        }
        return cells;
    }

    void clickNativeRow(int row, desktop::sequence::Point point, bool context) {
        nativePress_.reset();
        const auto x = static_cast<int>(point.x) + offsetX_;
        clickedRow_ = row;
        clickedColumn_ = columnAt(x);
        const auto buffer = bufferForRow(row);
        const auto relativeX = x - columns_.start(effectsColumn - 1);
        const auto effect = clickedColumn_ == effectsColumn && buffer ? effectAt(row, relativeX) : std::nullopt;
        owner_.selectMixRow(row, effect);
        if (context) {
            owner_.showCellMenu(clickedColumn_);
        } else if (effect) {
            const auto top = row * rowHeight - offsetY_;
            nativePress_ = EffectPress{row, *buffer, *effect, {float(relativeX), point.y - top},
                owner_.document->revision()};
        }
    }

    std::optional<EffectTarget> nativeEffectTarget(desktop::sequence::Point screen) const {
        using Window = desktop::NativeAppKitWindow;
        auto* view = nativeRows_->nativeView();
        if (Window::viewBlockedByModal(view) || !Window::screenPointHitsView(view, screen)) return {};
        const auto point = Window::viewPointFromScreen(view, screen);
        const int x = static_cast<int>(point.x) + offsetX_;
        const int row = (static_cast<int>(point.y) + offsetY_) / rowHeight;
        if (columnAt(x) != effectsColumn || !bufferForRow(row)) return {};
        return EffectTarget{row, x - columns_.start(effectsColumn - 1)};
    }

    seq::Rect nativeEffectBounds(int row) const {
        auto cell = columnBounds(effectsColumn);
        cell.x += bodyFrame_.x - offsetX_;
        cell.y = bodyFrame_.y + row * rowHeight - offsetY_;
        return cell;
    }

    void dragNativeEffect(const desktop::ClassicChoiceList::RowDrag& event) {
        using Phase = desktop::ClassicChoiceList::RowDrag::Phase;
        if (!nativePress_) return;
        const auto press = *nativePress_;
        if (press.revision != owner_.document->revision()) {
            finishNativeDrag(false);
            return;
        }
        if (event.phase == Phase::end) {
            const auto target = nativeDrag_ ? nativeEffectTarget(event.pointer) : std::nullopt;
            const bool accepted = target && bufferForRow(target->row) == press.buffer;
            finishNativeDrag(accepted);
            if (accepted) reorderEffect(target->row, press.effect, effectAt(target->row, target->x));
            return;
        }
        if (!host_) return;
        const auto point = NativeAppKitWindow::viewPointFromScreen(host_, event.pointer);
        const seq::Point position{point.x - press.offset.x, point.y - press.offset.y};
        if (nativeDrag_) {
            nativeDrag_->bounds.x = position.x;
            nativeDrag_->bounds.y = position.y;
            nativePreview_.move(nativeDrag_->bounds);
            return;
        }
        const auto bounds = nativeEffectBounds(press.row);
        const seq::Rect shape{0, 0, bounds.width, bounds.height};
        nativeDrag_ = EffectDrag{press, {position.x, position.y, shape.width, shape.height}};
        nativePreview_.showEmbedded(host_, owner_.bounds_, nativeDrag_->bounds, owner_.palette_->bounds(),
            [shape, captions = captionsFor(press.buffer), selected = owner_.effect_, offset = press.offset](auto& painter) {
                painter.withOpacity(shape, 0.6f, [&] { paintEffectCaptions(painter, shape, captions, selected); });
                painter.fadeOutside(shape, {static_cast<float>(offset.x), static_cast<float>(offset.y)}, 150, 400);
            }, {"Effect reorder unavailable", {}, false, "PRODUCER_AUDIOPATH_EFFECT_CELL_DRAG_SURFACE_FAILURE",
                "AudioPath effect cell drag"}, [this] { finishNativeDrag(false); });
    }

    void resetNativeDrag() {
        nativePress_.reset();
        nativeDrag_.reset();
        nativePreview_.close();
    }

    void finishNativeDrag(bool accepted) {
        nativePress_.reset();
        if (const auto previous = std::exchange(nativeDrag_, {})) {
            const auto target = centre(nativeEffectBounds(previous->press.row));
            const auto shape = previous->bounds;
            nativePreview_.dismiss(accepted ? std::nullopt : std::optional(seq::Rect{
                target.x - shape.width / 2, target.y - shape.height / 2, shape.width, shape.height}));
        }
    }

    std::unique_ptr<desktop::ClassicChoiceList> nativeRows_;
    void* host_ = nullptr;
    void* nativeHost_ = nullptr;
    seq::Rect frame_, headerFrame_, bodyFrame_, verticalFrame_, horizontalFrame_;
    int fittedWidth_ = -1, offsetX_ = 0, offsetY_ = 0;
    desktop::TableColumns columns_{{{"Mix Group", 152, 65, unlimited, true}, {"Bus", 102, 40, unlimited, true},
        {"Buffer", 150, 65, unlimited, true}, {"Effects List", 246, 110, unlimited, true}}};
    desktop::AppKitColumnHeader header_{"AudioPath signal routing columns",
        {"Unavailable", {}, false, "PRODUCER_TABLE_HEADER_SURFACE_FAILURE", "AudioPath routing heading"}, columns_, [this] {
            setOffset(offsetX_, offsetY_);
            refreshColumnPresentation();
        }};
    desktop::AppKitVerticalScrollbar vertical_{"AudioPath signal routing vertical scroll",
        [this](double offset) { setOffset(offsetX_, juce::roundToInt(offset)); }, "Fixed table vertical scrollbar",
        desktop::AppKitHorizontalScrollbar::ArrowExtent::extended, rowHeight};
    desktop::AppKitHorizontalScrollbar horizontal_{"AudioPath signal routing horizontal scroll",
        [this](double offset) { setOffset(juce::roundToInt(offset), offsetY_); },
        desktop::AppKitHorizontalScrollbar::WheelAxis::horizontal, "Fixed table horizontal scrollbar",
        desktop::AppKitHorizontalScrollbar::ArrowExtent::extended, 20};
    int clickedRow_ = -1, clickedColumn_ = 0;
    std::optional<EffectPress> nativePress_;
    std::optional<EffectDrag> nativeDrag_;
    desktop::NativeDragPreview nativePreview_;

    void updateEffectCaptions() {
        effectCaptions_.clear();
        effectCaptions_.resize(owner_.path_.buffers.size());
        for (std::size_t index = 0; index < effectCaptions_.size(); ++index) {
            auto& captions = effectCaptions_[index];
            const auto count = owner_.path_.buffers[index].effects.size();
            captions.reserve(count);
            for (std::size_t effect = 0; effect < count; ++effect) {
                auto name = owner_.effectName(index, effect).toStdString();
                const auto width = desktop::sequence::measureText(name, desktop::sequence::Font::caption, 12);
                captions.push_back({std::move(name), std::clamp(static_cast<int>(std::lround(width)) + 12, 40, 220)});
            }
        }
    }

    const std::vector<EffectCaption>& captionsFor(std::optional<std::size_t> buffer) const {
        static const std::vector<EffectCaption> empty;
        return buffer && *buffer < effectCaptions_.size() ? effectCaptions_[*buffer] : empty;
    }

    std::vector<std::vector<EffectCaption>> effectCaptions_;

    void paintRoutingCell(desktop::sequence::Painter& painter, desktop::sequence::Rect bounds, int row, int column) const {
        if (column == effectsColumn) {
            if (juce::isPositiveAndBelow(row, rowCount())) {
                const auto buffer = owner_.mixRows_[static_cast<std::size_t>(row)].buffer;
                const auto selected = owner_.buffer_ == buffer ? owner_.effect_ : std::nullopt;
                paintEffectCaptions(painter, bounds, captionsFor(buffer), selected);
            }
            return;
        }
        const auto value = routingCaption(row, column);
        painter.text({bounds.x + 4, bounds.y, bounds.width - 8, bounds.height}, value.toRawUTF8(),
                     desktop::sequence::Font::caption, 12, 0xff000000, desktop::sequence::TextAlignment::left, 1, true);
    }

    int rowCount() const { return static_cast<int>(owner_.mixRows_.size()); }

    juce::String routingCaption(int row, int column) const {
        if (!juce::isPositiveAndBelow(row, rowCount())) return {};
        const auto& item = owner_.mixRows_[static_cast<std::size_t>(row)];
        if (column == mixGroupColumn) return item.group;
        if (column == busColumn) return item.buffer ? owner_.busName(*item.buffer) : juce::String{};
        if (column == bufferColumn) return item.buffer ? owner_.bufferName(*item.buffer) : juce::String("Disconnected");
        return {};
    }



    void editColumn(int column) {
        if (column == mixGroupColumn && owner_.port_) {
            if (owner_.route_) owner_.editRoute(false);
            else owner_.editPort(false);
        } else if (column == busColumn) owner_.editBuses();
        else if (column == bufferColumn && owner_.bufferEditable()) owner_.editBuffer();
        else if (column == effectsColumn && owner_.buffer_) {
            if (owner_.effect_) owner_.editEffect();
            else owner_.insertEffect();
        }
    }
};

void AudioPathEditor::EffectPalette::releaseDrag(seq::Point screen) {
    const auto target = drag_ && owner_.valid_ && drag_->revision == owner_.document->revision()
        ? owner_.mix_->paletteDropTarget(screen) : std::function<void(int)>{};
    const auto item = target ? drag_->item : 0;
    finishDrag(static_cast<bool>(target));
    if (target) target(item);
}


AudioPathEditor::AudioPathEditor(std::shared_ptr<producer::project::Document> source,bool embedded)
    :DocumentEditor(std::move(source)),embedded_(embedded),mix_(std::make_unique<MixTable>(*this)),
     palette_(std::make_unique<EffectPalette>(*this)) {
    chrome_ = std::make_unique<desktop::DesignerControls>(
        desktop::sequence::ViewOptions{"AudioPath Designer controls unavailable", {}, false,
            "PRODUCER_AUDIOPATH_DESIGNER_SURFACE_FAILURE", "AudioPath Designer controls"},
        "AudioPath Name", pathName_, valid_, notice_, [this](const std::string& name) { rename(name); },
        std::initializer_list{&assign_, &addPort_, &addRoute_, &editRoute_, &deleteRoute_, &addBuffer_,
            &editBuffer_, &deleteBuffer_, &addEffect_, &addSend_, &editEffect_, &deleteEffect_, &effectUp_, &effectDown_},
        [this](auto& painter) {
            desktop::DesignerControls::paintDivider(painter, dividerFrame_, dividerHighlighted_);
        });
    using Divider = desktop::AppKitPaneControl;
    dividerInput_ = std::make_unique<Divider>(Divider::Kind::editorDivider, Divider::Actions{
        .begin = [this](seq::Point point) { dividerDrag_ = DividerDrag{point.x, paletteWidth_, paletteFraction_}; },
        .move = [this](seq::Point point) {
            if (dividerDrag_) setPaletteWidth(dividerDrag_->width + juce::roundToInt(dividerDrag_->start - point.x));
        },
        .end = [this](seq::Point point) {
            if (const auto drag = std::exchange(dividerDrag_, {}))
                setPaletteWidth(drag->width + juce::roundToInt(drag->start - point.x));
        },
        .cancel = [this] {
            const auto drag = std::exchange(dividerDrag_, {});
            if (!drag) return false;
            dividerInput_->finishTracking();
            paletteFraction_ = drag->fraction;
            resizeEditor(static_cast<int>(bounds_.width), static_cast<int>(bounds_.height));
            return true;
        },
        .resize = [this](int width) { setPaletteWidth(width); },
        .highlight = [this](bool value) {
            dividerHighlighted_ = value;
            chrome_->invalidate(dividerFrame_);
        }}, "Effect Palette width");
    assign_.setVisible(!embedded_);
    assign_.onClick=[this]{if(assignToPrimary)assignToPrimary();};
    addPort_.onClick=[this]{editPort(true);};
    addRoute_.onClick=[this]{editRoute(true);};
    editRoute_.onClick=[this]{if(route_)editRoute(false);else editPort(false);};
    deleteRoute_.onClick=[this]{
        commit("Remove PChannel Route",[&](auto& path){dm::deleteAudioPathRoute(path,*port_,*route_);route_.reset();});
        restoreFocusIfDisabled(deleteRoute_);
    };
    addBuffer_.onClick=[this]{addBuffer();};
    editBuffer_.onClick=[this]{editBuffer();};
    deleteBuffer_.onClick=[this]{
        commit("Remove AudioPath Buffer",[&](auto& path){dm::deleteAudioPathBuffer(path,*buffer_);buffer_.reset();effect_.reset();});
        restoreFocusIfDisabled(deleteBuffer_);
    };
    addSend_.onClick=[this]{editSend(true);};
    addEffect_.onClick=[this]{insertEffect();};
    editEffect_.onClick=[this]{editEffect();};
    deleteEffect_.onClick=[this]{
        commit("Remove AudioPath Effect",[&](auto& path){dm::deleteAudioPathEffect(path,*buffer_,*effect_);effect_.reset();});
        restoreFocusIfDisabled(deleteEffect_);
    };
    effectUp_.onClick=[this]{
        reorderEffect(-1);
        restoreFocusIfDisabled(effectUp_);
    };
    effectDown_.onClick=[this]{
        reorderEffect(1);
        restoreFocusIfDisabled(effectDown_);
    };
    resizeEditor(900, 480);
    refreshDocument();
}
AudioPathEditor::~AudioPathEditor()=default;
void AudioPathEditor::setDirectEditorView(void* view) {
    directView_ = view;
    placeNativeControls();
}

bool AudioPathEditor::focusDirectEditor() {
    return mix_->focusNativeRows() || chrome_->focusName();
}

void* AudioPathEditor::nativePresentationAnchor() const {
    return directView_;
}

void AudioPathEditor::restoreFocusIfDisabled(const Button& button) {
    if (directView_ && !button.isEnabled()) mix_->focusNativeRows();
}

void AudioPathEditor::placeNativeControls() {
    auto* host = NativeAppKitWindow::viewIsShowing(directView_) ? directView_ : nullptr;
    mix_->place(host, mixFrame_);
    palette_->place(host, paletteFrame_);
    if (host && !dividerFrame_.empty()) {
        dividerInput_->attach(host, dividerFrame_);
        dividerInput_->setPaneWidth(paletteWidth_, minEffectPaletteWidth, maximumPaletteWidth_, true);
    } else {
        dividerDrag_.reset();
        dividerInput_->detach();
    }
    const auto table = mix_->bounds();
    const auto palette = palette_->bounds();
    chrome_->present(host, {
        {{table.x, table.y}, mix_->nativeView()},
        {{palette.x, palette.y}, palette_->nativeView()}
    });
}

void AudioPathEditor::setDocumentActive(bool active) {
    chrome_->setActive(active);
}

bool AudioPathEditor::hasNativeDesigner() const {
    return chrome_->attached();
}

bool AudioPathEditor::snapshotForm(const juce::File& file) const {
    if (!file.getParentDirectory().createDirectory()) return false;
    const auto path = file.getFullPathName();
    return insertEffectSheet_.snapshot(path.toRawUTF8()) || busesSheet_.snapshot(path.toRawUTF8()) || choiceSheet_.snapshot(path.toRawUTF8());
}
bool AudioPathEditor::snapshotChoices(const juce::File& file) const {
    if (!file.getParentDirectory().createDirectory()) return false;
    const auto path = file.getFullPathName();
    return insertEffectSheet_.snapshotChoices(path.toRawUTF8()) || choiceSheet_.snapshotChoices(path.toRawUTF8()) || busesSheet_.snapshot(path.toRawUTF8());
}
bool AudioPathEditor::snapshotPaletteDrag(const juce::File& file) const {
    return palette_->snapshotDrag(file);
}
bool AudioPathEditor::snapshotEffectCellDrag(const juce::File& file) const {
    return mix_->snapshotEffectCellDrag(file);
}
std::string AudioPathEditor::title() const {
    return (TRANS("AudioPath")+": "+(embedded_?document->name()+" / ":std::string{})+juce::String(pathName_)).toStdString();
}
void AudioPathEditor::setNotice(std::string text) {
    notice_ = std::move(text);
}
void AudioPathEditor::refreshDocument() {
    try{
        const auto* root=embedded_?dm::embeddedAudioPath(document->root()):&document->root();
        if(!root)throw std::runtime_error("This Segment has no embedded AudioPath.");
        path_=dm::inspectAudioPath(*root);pathName_=dm::documentName(*root);valid_=true;
        setNotice({});
    }catch(const std::exception& e){
        path_={};valid_=false;setNotice(e.what());
    }
    chrome_->updateName();
    if(port_&&*port_>=path_.ports.size())port_.reset();
    if(route_&&(!port_||*route_>=path_.ports[*port_].routes.size()))route_.reset();
    if(buffer_&&*buffer_>=path_.buffers.size())buffer_.reset();
    if(effect_&&(!buffer_||*effect_>=path_.buffers[*buffer_].effects.size()))effect_.reset();
    if(!port_&&!path_.ports.empty())port_=0;
    syncRows();
}
juce::String AudioPathEditor::bufferName(std::size_t i) const {
    const auto& b=path_.buffers.at(i);
    const auto kind=b.id==dm::environmentalBufferId?"Environmental Reverb":b.mixIn()?"Mix-in":"Input";
    const auto channel=b.channels==1?"Mono":b.channels==2?"Stereo":"Unknown layout";
    return juce::String(i+1)+"  "+(b.name.empty()?juce::String(channel)+" "+kind:juce::String(b.name));
}
juce::String AudioPathEditor::effectName(std::size_t buffer,std::size_t effect) const {
    const auto& value=path_.buffers.at(buffer).effects.at(effect);
    if(!value.name.empty())return value.name;
    if(value.classId==dm::audioSendClass){
        const auto target=dm::audioPathDestination(path_,buffer,value.sendTo);
        return "Send to "+(target?bufferName(*target):juce::String("Missing buffer"));
    }
    return typeName(value);
}
juce::String AudioPathEditor::busName(std::size_t i) const {
    const auto& buffer=path_.buffers[i];
    if(buffer.mixIn())return {};
    if(buffer.flags&dm::audioBufferPredefined)return "Default";
    if(buffer.buses.size()==2&&buffer.buses.front()==dm::audioBusLeft&&buffer.buses.back()==dm::audioBusRight)
        return "Stereo (L+R)";
    if(buffer.channels==1&&buffer.buses.size()==1&&buffer.buses.front()==dm::audioBusLeft)return "Mono";
    juce::StringArray names;
    for(const auto bus:buffer.buses)names.add(busLabel(bus));
    return names.joinIntoString(", ");
}
void AudioPathEditor::syncRows() {
    mixRows_.clear();
    std::vector<bool> routed(path_.buffers.size());
    std::size_t group=0;
    for(std::size_t p=0;p<path_.ports.size();++p){
        const auto& port=path_.ports[p];
        if(port.routes.empty())mixRows_.push_back({p,{},{},channels(port.base,port.count)+" Port "+juce::String(p+1)});
        for(std::size_t i=0;i<port.routes.size();++i){
            const auto& route=port.routes[i];
            auto title=channels(route.base,route.count)+": Mix Group "+juce::String(++group);
            if(route.buffers.empty())mixRows_.push_back({p,i,{},title});
            for(const auto buffer:route.buffers){
                mixRows_.push_back({p,i,buffer,title});
                title.clear();
                routed[buffer]=true;
            }
        }
    }
    for(std::size_t i=0;i<routed.size();++i)if(!routed[i])
        mixRows_.push_back({{},{},i,path_.buffers[i].mixIn()?"Mix-in "+juce::String(++group):juce::String("Unassigned")});
    const auto match=std::find_if(mixRows_.begin(),mixRows_.end(),[&](const auto& row){
        return row.buffer==buffer_&&row.port==port_&&row.route==route_;
    });
    const auto selected=match==mixRows_.end()?std::find_if(mixRows_.begin(),mixRows_.end(),[&](const auto& row){
        return buffer_?row.buffer==buffer_:row.port==port_&&row.route==route_;
    }):match;
    const juce::ScopedValueSetter guard(mix_->syncing,true);
    mix_->updateContent();
    if(selected!=mixRows_.end()){
        const auto row=static_cast<int>(selected-mixRows_.begin());
        mix_->select(row);
        selectMixRow(row,effect_);
    }else if(!mixRows_.empty()){
        mix_->select(0);
        selectMixRow(0);
    }else{
        mix_->select(-1);
        syncControls();
    }
}
void AudioPathEditor::selectMixRow(int row,std::optional<std::size_t> effect) {
    if(row<0||static_cast<std::size_t>(row)>=mixRows_.size())return;
    const auto& target=mixRows_[static_cast<std::size_t>(row)];
    if(target.port)port_=target.port;
    route_=target.route;
    buffer_=target.buffer;
    effect_=effect;
    mix_->select(row);
    syncControls();
}
bool AudioPathEditor::bufferEditable() const {
    if(!buffer_)return false;
    const auto& buffer=path_.buffers[*buffer_];
    return !(buffer.flags&dm::audioBufferPredefined)||buffer.id==dm::stereoBufferId||buffer.id==dm::monoBufferId;
}
bool AudioPathEditor::busesEditable() const {
    if(!bufferEditable())return false;
    const auto& buffer=path_.buffers[*buffer_];
    return !buffer.mixIn()&&!(buffer.capabilities&dm::audioBuffer3d)&&(buffer.channels==1||buffer.channels==2);
}
void AudioPathEditor::syncControls() {
    addPort_.setEnabled(valid_);
    addRoute_.setEnabled(bool(port_));
    editRoute_.setEnabled(bool(port_));
    deleteRoute_.setEnabled(bool(route_));
    addBuffer_.setEnabled(valid_);
    deleteBuffer_.setEnabled(bool(buffer_));
    assign_.setEnabled(valid_&&bool(assignToPrimary));
    const bool editable=bufferEditable();
    editBuffer_.setEnabled(buffer_.has_value());
    addEffect_.setEnabled(editable);
    bool canSend=false;
    if(editable)for(std::size_t i=0;i<path_.buffers.size();++i)
        if(dm::audioPathCanSend(path_,*buffer_,i)){canSend=true;break;}
    addSend_.setEnabled(canSend);
    const auto count=buffer_?path_.buffers[*buffer_].effects.size():0;
    const bool selected=effect_&&*effect_<count;
    editEffect_.setEnabled(selected);
    deleteEffect_.setEnabled(selected&&editable);
    effectUp_.setEnabled(selected&&editable&&*effect_>0);
    effectDown_.setEnabled(selected&&editable&&*effect_+1<count);
    chrome_->refresh();
}
void AudioPathEditor::showCellMenu(int column) {
    std::vector<desktop::ClassicContextMenu::Item> rows;
    std::vector<std::function<void()>> actions;
    const auto addAction = [&](const juce::String& title, bool enabled, std::function<void()> perform) {
        actions.push_back(std::move(perform));
        rows.push_back({static_cast<int>(actions.size()), title, enabled});
    };
    const auto addSeparator = [&] { rows.push_back(desktop::ClassicContextMenu::Item::separator()); };
    const auto add = [&](const char* name, Button& button) {
        addAction(name, button.isEnabled(), [safe = Reference(this), &button] {
            if (safe && button.isEnabled())
                if (const auto action = button.onClick) action();
        });
    };
    if(column==effectsColumn){
        add("Insert Effect...",addEffect_);add("Insert Send...",addSend_);
        addSeparator();
        add("Move Earlier",effectUp_);add("Move Later",effectDown_);add("Delete Effect",deleteEffect_);
        add("Properties",editEffect_);
    }else if(column==mixGroupColumn){
        add("Add Port...",addPort_);add("Add Route...",addRoute_);
        if(port_)addAction(TRANS("Port Properties..."),true,[safe=Reference(this)]{
            if(safe&&safe->port_)safe->editPort(false);
        });
        add("Route Properties...",editRoute_);add("Remove Route",deleteRoute_);
    }else{
        addAction(TRANS("Add/Remove Buses..."),busesEditable(),[safe=Reference(this)]{
            if(safe)safe->editBuses();
        });
        add("Add Buffer...",addBuffer_);add("Remove Buffer",deleteBuffer_);add("Properties",editBuffer_);
    }
    if (!cellMenu_) cellMenu_ = std::make_unique<desktop::ClassicContextMenu>();
    cellMenu_->openOnScreen(directView_, desktop::NativeAppKitWindow::pointerScreenPosition(), rows,
        "AudioPath cell menu", "PRODUCER_AUDIOPATH_CELL_MENU_SURFACE_FAILURE", {},
        [actions = std::move(actions)](int choice) {
            if (choice > 0 && static_cast<std::size_t>(choice) <= actions.size())
                actions[static_cast<std::size_t>(choice - 1)]();
        });
}

bool AudioPathEditor::snapshotContextMenu(const juce::File& file) const {
    return cellMenu_ && cellMenu_->snapshot(file);
}
void AudioPathEditor::rename(const std::string& name) {
    commit("Rename AudioPath", [&](auto& path) { dm::setDocumentName(path, name); });
}

void AudioPathEditor::commit(const std::string& label,const Edit& edit) {
    if(!valid_)return;
    try{
        const bool changedBytes=document->apply(label,[&](auto& root){
            auto* path=embedded_?root.find("RIFF","DMAP"):&root;
            if(!path)throw std::runtime_error("This Segment has no embedded AudioPath");
            edit(*path);(void)dm::inspectAudioPath(*path);
        });
        refreshDocument();if(changedBytes&&changed)changed();
    }catch(const std::exception& e){refreshDocument();if(failure)failure(e.what());}
}
void AudioPathEditor::showChoiceForm(ChoiceForm::Form form, std::vector<ChoiceForm::Field> fields,
                                    std::function<void(AudioPathEditor&, const ChoiceForm::Value&)> apply) {
    const auto title = form.title;
    const auto restoreRouting = mix_->hasNativeFocus();
    choiceSheet_.show(nativePresentationAnchor(), title.c_str(), true,
        [safe = Reference(this), restoreRouting, apply = std::move(apply),
         revision = document->revision()](std::optional<ChoiceForm::Value> value) {
            if (!safe) return;
            if (restoreRouting) safe->mix_->focusNativeRows();
            if (!value || safe->document->revision() != revision) return;
            try { apply(*safe, *value); }
            catch (const std::exception& error) { if (safe->failure) safe->failure(error.what()); }
        }, std::move(form), std::move(fields));
}
void AudioPathEditor::editPort(bool add) {
    const auto index=add?path_.ports.size():*port_;
    std::uint64_t base=0;
    for(const auto& p:path_.ports)base=std::max(base,std::uint64_t(p.base)+p.count);
    const auto current=add?dm::AudioPathPort{static_cast<std::uint32_t>(base),16,0,{}}:path_.ports[index];
    const auto title = add ? "Add Port" : "Port Properties";
    constexpr auto instruction = "Set the PChannel range.";
    const auto first = juce::String(static_cast<juce::int64>(current.base) + 1);
    const auto count = juce::String(current.count);
    const auto apply = [index,add](auto& editor, const juce::String& firstText, const juce::String& countText) {
        const auto base=static_cast<std::uint32_t>(integer(firstText,1,0xfffffffcu)-1);
        const auto count=static_cast<std::uint32_t>(integer(countText,1,0xfffffffcu));
        editor.commit(add?"Add AudioPath Port":"AudioPath Port Range",[&](auto& path){
            if(add){
                editor.port_=dm::addAudioPathPort(path,base,count);
                editor.route_.reset();editor.buffer_.reset();editor.effect_.reset();
            }else dm::setAudioPathPortRange(path,index,base,count);
        });
    };
    const auto extra = TRANS(instruction) == instruction ? 0 : 1;
    constexpr int width = 350;
    const auto firstTop = 104.0f + extra;
    showChoiceForm(audioPathForm(title, instruction, width, 234 + extra, 194 + extra,
                       "AudioPath Port display unavailable", "PRODUCER_AUDIOPATH_PORT_SURFACE_FAILURE"),
        {audioPathTextField("First PChannel", first, width, firstTop),
         audioPathTextField("PChannel Count", count, width, firstTop + 50)},
        [apply](auto& editor, const auto& values) {
            apply(editor, juce::String(std::get<std::string>(values[0])), juce::String(std::get<std::string>(values[1])));
        });
}
void AudioPathEditor::editRoute(bool add) {
    const auto port=*port_;const auto route=add?std::optional<std::size_t>{}:route_;
    const auto& parent=path_.ports[port];
    auto base=parent.base;
    for(const auto& existing:parent.routes)base=std::max(base,existing.base+existing.count);
    auto value=route?parent.routes[*route]:dm::AudioPathRoute{base,1,0,{}};
    const auto title = add ? "Add PChannel Route" : "Route Properties";
    constexpr auto instruction = "Enter buffer numbers in signal order. An empty list disconnects the range.";
    const auto first = juce::String(static_cast<juce::int64>(value.base) + 1);
    const auto count = juce::String(value.count);
    juce::StringArray ids;
    for (const auto i : value.buffers) ids.add(juce::String(i + 1));
    const auto buffers = ids.joinIntoString(", ");
    const auto apply = [port,route,initial=value](auto& editor, const juce::String& firstText, const juce::String& countText,
                                                 const juce::String& buffersText) {
        auto value = initial;
        value.base=static_cast<std::uint32_t>(integer(firstText,1,0xfffffffcu)-1);
        value.count=static_cast<std::uint32_t>(integer(countText,1,0xfffffffcu));
        value.buffers.clear();
        const auto text=buffersText.trim();
        if(text.isNotEmpty())for(const auto& token:juce::StringArray::fromTokens(text,",",""))
            value.buffers.push_back(static_cast<std::size_t>(integer(token,1,editor.path_.buffers.size())-1));
        editor.commit("PChannel Route",[&](auto& path){
            editor.route_=dm::setAudioPathRoute(path,port,route,value);
            editor.buffer_=value.buffers.empty()?std::nullopt:std::optional(value.buffers.front());
            editor.effect_.reset();
        });
    };
    const bool translated = TRANS(instruction) != instruction;
    const int width = translated ? (add ? 382 : 367) : 499;
    const auto firstTop = translated ? 119.0f : 104.0f;
    showChoiceForm(audioPathForm(title, instruction, width, translated ? 299 : 284, translated ? 256 : 242,
                       "AudioPath Route display unavailable", "PRODUCER_AUDIOPATH_ROUTE_SURFACE_FAILURE"),
        {audioPathTextField("First PChannel", first, width, firstTop),
         audioPathTextField("PChannel Count", count, width, firstTop + 50),
         audioPathTextField("Buffers", buffers, width, firstTop + 100)},
        [apply](auto& editor, const auto& values) {
            apply(editor, juce::String(std::get<std::string>(values[0])), juce::String(std::get<std::string>(values[1])),
                juce::String(std::get<std::string>(values[2])));
        });
}
void AudioPathEditor::addBuffer() {
    constexpr auto title = "Add Buffer";
    constexpr auto instruction = "Choose a synth input or a Send destination.";
    const juce::StringArray types{"Stereo Input", "Mono Input", "Stereo Mix-in", "Mono Mix-in", "Environmental Reverb"};
    const auto apply = [](AudioPathEditor& editor, int type) {
        editor.commit("Add AudioPath Buffer",[&](auto& path){
            editor.buffer_=type==5?dm::addEnvironmentalAudioBuffer(path):dm::addAudioPathBuffer(path,type%2?2:1,type>=3);
            editor.effect_.reset();
        });
    };
    constexpr int width = 350;
    showChoiceForm(audioPathForm(title, instruction, width, 184, 147, "Add Buffer display unavailable",
                       "PRODUCER_AUDIOPATH_ADD_BUFFER_SURFACE_FAILURE"),
                   {audioPathChoice("Buffer Type", types, 1, width)},
                   [apply](auto& editor, const auto& values) { apply(editor, std::get<int>(values[0])); });
}
void AudioPathEditor::editBuffer() {
    if(!buffer_)return;
    const auto index=*buffer_;const auto& value=path_.buffers[index];
    const bool editable=bufferEditable();
    const bool standard=value.flags&dm::audioBufferPredefined;
    const auto type=standard?"Standard buffer":"User Defined buffer";
    const auto description=juce::String(type)+" / "+bufferName(index)+" / "+juce::String(value.channels)+" channels";
    const auto note = standard && editable ? "Changing levels creates a User Defined buffer." : "";
    const auto apply = [index,editable](auto& editor,const juce::String& volumeText,const juce::String& panText){
        if(!editable)return;
        const auto volume=static_cast<std::int32_t>(integer(volumeText,-10000,0));
        const auto pan=static_cast<std::int32_t>(integer(panText,-10000,10000));
        editor.commit("AudioPath Buffer Levels",[&](auto& path){dm::setAudioPathBufferLevels(path,index,volume,pan);});
    };
    const auto descriptionWidth = desktop::sequence::measureText(description.toRawUTF8(), desktop::sequence::Font::caption, 15);
    const auto width = std::clamp(static_cast<int>(std::ceil(descriptionWidth)) + 20, 350, 560);
    const auto lines = std::clamp(static_cast<int>(std::ceil(descriptionWidth / (width - 20))), 1, 3);
    const auto extra = (lines - 1) * 15;
    const bool showNote = *note != '\0';
    const auto height = 259 + extra + (showNote ? 30 : 0);
    const auto firstTop = static_cast<float>(height - 130);
    auto form = audioPathForm("Buffer Properties", description.toRawUTF8(), width, height,
        juce::roundToInt(height * 0.95f) - 28, "AudioPath Buffer display unavailable", "PRODUCER_AUDIOPATH_BUFFER_LEVELS_SURFACE_FAILURE");
    if (showNote) {
        const auto noteWidth = static_cast<float>(juce::roundToInt(width * 0.8f));
        form.note = ChoiceForm::Note{{(width - noteWidth) / 2 + 5, 92.0f + extra, noteWidth - 10, 36}, note};
    }
    showChoiceForm(std::move(form),
        {audioPathTextField("Volume (-10000 to 0)", juce::String(value.volume), width, firstTop, !editable),
         audioPathTextField("Pan (-10000 to 10000)", juce::String(value.pan), width, firstTop + 50, !editable)},
        [apply](auto& editor, const auto& values) {
            apply(editor, juce::String(std::get<std::string>(values[0])), juce::String(std::get<std::string>(values[1])));
        });
}
void AudioPathEditor::editBuses() {
    if(!busesEditable())return;
    const auto index=*buffer_;
    const auto apply=[safe=Reference(this),index,revision=document->revision()]
        (const desktop::AudioPathBusesContent::Value& value){
        if(!safe)return;
        if(safe->document->revision()!=revision){
            if(safe->failure)safe->failure("The AudioPath changed. Reopen Add/Remove Buses.");
            return;
        }
        safe->commit("AudioPath Buses",[&](auto& path){
            dm::setAudioPathBufferBuses(path,index,value.channels,value.buses);
        });
    };
    auto draft = AudioPathBusDraft(path_.buffers[index]);
    auto state = busState(draft);
    const auto restoreRouting = mix_->hasNativeFocus();
    busesSheet_.show(nativePresentationAnchor(),"Add/Remove Buses",true,
        [safe=Reference(this),restoreRouting,apply](std::optional<BusesForm::Value> value){
            if (!safe) return;
            if (restoreRouting) safe->mix_->focusNativeRows();
            if(value)apply(*value);
        },std::move(state),
        [draft = std::move(draft)](BusesForm::Edit edit, int row) mutable {
            switch (edit) {
                case BusesForm::Edit::add: draft.add(row); break;
                case BusesForm::Edit::remove: draft.remove(row); break;
                case BusesForm::Edit::reset: draft.reset(); break;
            }
            return busState(draft);
        });
}
void AudioPathEditor::insertEffect(std::optional<int> paletteItem) {
    if(!bufferEditable())return;
    const auto buffer=*buffer_;
    const auto& effects=path_.buffers[buffer].effects;
    const auto at=effect_.value_or(effects.size());
    const auto apply=[safe=Reference(this),buffer,at,revision=document->revision()]
        (int item,const juce::String& name){
        if(!safe||!availableEffect(item))return;
        if(safe->document->revision()!=revision){
            if(safe->failure)safe->failure("The AudioPath changed. Reopen Insert New Effect.");
            return;
        }
        if(name.isEmpty()){
            if(safe->failure)safe->failure("Enter an effect instance name");
            return;
        }
        safe->commit("Insert AudioPath Effect",[&](auto& path){
            safe->effect_=dm::insertAudioPathEffect(path,buffer,at,
                item==fileOutputItem?dm::fileOutputClass:dm::wavesReverbClass,name.toStdString());
        });
    };
    insertEffectSheet_.show(nativePresentationAnchor(),desktop::InsertEffectContent::title,true,
        [safe=Reference(this),apply](std::optional<desktop::InsertEffectContent::Choice> choice){
            if(!safe)return;
            safe->mix_->focusNativeRows();
            if(choice)apply(choice->id,juce::String(choice->name).trim());
        },effectChoices(effects),paletteItem.value_or(aecItem));
}
void AudioPathEditor::editEffect() {
    if(!buffer_||!effect_)return;
    const auto buffer=*buffer_,index=*effect_;
    const auto& effect=path_.buffers[buffer].effects[index];
    if(effect.classId==dm::audioSendClass&&effect.attenuation){editSend(false);return;}
    const auto type=typeName(effect);
    const bool editable=bufferEditable()&&(effect.classId==dm::fileOutputClass||effect.classId==dm::wavesReverbClass);
    const auto status=effect.classId==dm::fileOutputClass?"Records this buffer from this position in the Effects List.":
        effect.classId==dm::wavesReverbClass?"Playback uses the built-in Waves Reverb settings.":"Stored effect data is retained.";
    const auto rename = [buffer, index, editable](AudioPathEditor& editor, const juce::String& name) {
        if (!editable) return;
        editor.commit("Rename AudioPath Effect", [&](auto& path) {
            dm::setAudioPathEffectName(path, buffer, index, name.trim().toStdString());
        });
    };
    const int width = effect.classId == dm::fileOutputClass ? 386 : 350;
    const auto fieldWidth = juce::roundToInt(width * 0.8f);
    const auto left = static_cast<float>((width - fieldWidth + 1) / 2);
    showChoiceForm(audioPathForm("Effect Properties", status, width, 234, 194,
                       "Effect Properties display unavailable", "PRODUCER_AUDIOPATH_EFFECT_PROPERTIES_SURFACE_FAILURE"),
        {{{left, 104, static_cast<float>(fieldWidth), 22}, TRANS("Effect Type").toStdString(),
            type.toStdString(), "Effect Type", true, true},
         {{left, 154, static_cast<float>(fieldWidth), 22}, TRANS("Instance name").toStdString(),
            effect.name, "Instance name", true, !editable, 255}},
        [rename](auto& editor, const auto& values) { rename(editor, juce::String(std::get<std::string>(values[1]))); });
}
void AudioPathEditor::editSend(bool add) {
    const auto buffer=*buffer_;const auto effect=add?std::optional<std::size_t>{}:effect_;
    const auto* current=effect?&path_.buffers[buffer].effects[*effect]:nullptr;
    const auto target=current?dm::audioPathDestination(path_,buffer,current->sendTo):std::nullopt;
    const auto attenuation=current?current->attenuation.value_or(0):0;
    std::vector<std::size_t> destinations;juce::StringArray names;int selected=1;
    for(std::size_t i=0;i<path_.buffers.size();++i)if(dm::audioPathCanSend(path_,buffer,i)){
        destinations.push_back(i);names.add(bufferName(i));if(target==i)selected=names.size();
    }
    if(destinations.empty())return;
    const auto before=add?effect_:std::nullopt;
    const auto title = add ? "Insert Send" : "Send Properties";
    constexpr auto instruction = "Choose a mix-in buffer and its send attenuation.";
    const auto gainLabel = TRANS("Attenuation (-10000 to 0)");
    const auto apply = [buffer,effect,before,destinations=std::move(destinations)]
                       (AudioPathEditor& editor,int choice,const juce::String& entered) {
        const auto target=destinations.at(static_cast<std::size_t>(choice-1));
        const auto gain=static_cast<std::int32_t>(integer(entered,-10000,0));
        editor.commit(effect?"AudioPath Send Properties":"Add AudioPath Send",[&](auto& path){
            if(effect)dm::setAudioPathSend(path,buffer,*effect,target,gain);
            else {
                const auto inserted=dm::addAudioPathSend(path,buffer,target,gain);
                if(before)dm::moveAudioPathEffect(path,buffer,inserted,*before);
                editor.effect_=before.value_or(inserted);
            }
        });
    };
    const auto width = TRANS(title) == title ? 350 : 382;
    auto destination = audioPathChoice("Destination", names, selected, width);
    const auto frame = destination.bounds;
    showChoiceForm(audioPathForm(title, instruction, width, 234, 194, "AudioPath Send display unavailable",
                       "PRODUCER_AUDIOPATH_SEND_SURFACE_FAILURE"),
                   {std::move(destination), {{frame.x, 154, frame.width, frame.height}, gainLabel.toStdString(),
                       juce::String(attenuation).toStdString(), "Attenuation", true}},
                   [apply](auto& editor, const auto& values) {
                       apply(editor, std::get<int>(values[0]), juce::String(std::get<std::string>(values[1])));
                   });
}
void AudioPathEditor::reorderEffect(int delta) {
    const auto target=static_cast<std::size_t>(static_cast<std::ptrdiff_t>(*effect_)+delta);
    commit("Reorder AudioPath Effect",[&](auto& path){dm::moveAudioPathEffect(path,*buffer_,*effect_,target);effect_=target;});
}
void AudioPathEditor::setPaletteWidth(int width) {
    const auto target = std::clamp(width, minEffectPaletteWidth, maximumPaletteWidth_);
    if (target == paletteWidth_) return;
    paletteFraction_ = target / std::max(1.0, static_cast<double>(bounds_.width - 17));
    resizeEditor(static_cast<int>(bounds_.width), static_cast<int>(bounds_.height));
}

void AudioPathEditor::resizeEditor(int width, int height) {
    bounds_ = {0, 0, float(width), float(height)};
    auto area = bounds_.reduced(6);
    auto header = area.removeFromTop(29);
    if (!embedded_) assign_.bounds = header.removeFromRight(146).reduced(2);
    const auto status = area.removeFromBottom(23);
    const auto footerRow = [](seq::Rect row, std::initializer_list<Button*> buttons) {
        const auto width = std::floor(row.width / buttons.size());
        for (auto* button : buttons) button->bounds = row.removeFromLeft(width).reduced(2);
    };
    auto footer = area.removeFromBottom(56);
    footerRow(footer.removeFromTop(28), {&addPort_, &addRoute_, &editRoute_, &deleteRoute_, &addBuffer_, &editBuffer_, &deleteBuffer_});
    footerRow(footer, {&addEffect_, &addSend_, &editEffect_, &deleteEffect_, &effectUp_, &effectDown_});
    constexpr int dividerWidth = 5;
    const auto available = area.width - dividerWidth;
    maximumPaletteWidth_ = std::clamp(static_cast<int>(available) - 260, minEffectPaletteWidth, maxEffectPaletteWidth);
    paletteWidth_ = std::clamp(juce::roundToInt(paletteFraction_ * available), minEffectPaletteWidth, maximumPaletteWidth_);
    paletteFrame_ = area.removeFromRight(static_cast<float>(paletteWidth_));
    dividerFrame_ = area.removeFromRight(dividerWidth);
    mixFrame_ = area;
    chrome_->layout(bounds_, header.reduced(2), status);
    placeNativeControls();
}
