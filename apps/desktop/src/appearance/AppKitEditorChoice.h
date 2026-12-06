#pragma once

#include "AppKitControlButtons.h"
#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "NativeAppKitWindow.h"
#include "ProducerText.h"
#include "../sequence/SequenceView.h"
#include <juce_events/juce_events.h>
#include <array>
#include <cmath>

namespace desktop {

class AppKitEditorChoice final {
public:
    enum class Placement { adjacent, alignSelection, preferOwner, list };

    explicit AppKitEditorChoice(int rowHeight, Placement placement = Placement::alignSelection, int visibleRows = 0)
        : rowHeight_(rowHeight), placement_(placement), visibleRows_(visibleRows) {
        button_.setChoiceKeyAction(0, [this](unsigned key, bool option) {
            if (key == 118 || (option && key == 125)) return open(false);
            if (option || key < 123 || key > 126) return false;
            selectRelative(key == 123 || key == 126 ? -1 : 1);
            return true;
        });
    }

    void setTitle(juce::String title) {
        title_ = std::move(title);
        button_.setTitle(0, title_.toStdString());
    }
    void setContextMenu(std::function<void(sequence::Rect)> menu) {
        button_.setChoiceContextMenu(0, std::move(menu));
    }
    void setBounds(sequence::Rect bounds) { bounds_ = bounds; }
    void setBounds(float x, float y, float width, float height) { setBounds({x, y, width, height}); }
    sequence::Rect bounds() const { return bounds_; }
    void setVisible(bool visible) { visible_ = visible; }
    bool isVisible() const { return visible_; }
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool isEnabled() const { return enabled_; }
    int getSelectedId() const { return selected_; }
    int getNumItems() const { return static_cast<int>(items_.size()); }
    int indexOfItemId(int id) const {
        const auto item = std::ranges::find(items_, id, &Item::id);
        return item == items_.end() ? -1 : static_cast<int>(item - items_.begin());
    }
    int getSelectedItemIndex() const { return indexOfItemId(selected_); }

    bool clipAlignedPopupAtScreenBottom = false;
    float alignedFaceJapaneseTextHeight = 15;
    float alignedPopupJapaneseTextHeight = 11;
    int minimumPopupWidth = 0;

    void clear(juce::NotificationType notification) {
        items_.clear();
        setSelectedId(0, notification);
    }
    void addItem(juce::String caption, int id) { items_.push_back({id, std::move(caption)}); }
    void setItemEnabled(int id, bool enabled) {
        const auto item = std::ranges::find(items_, id, &Item::id);
        if (item != items_.end()) item->enabled = enabled;
    }
    void addItemList(const juce::StringArray& captions, int firstId) {
        for (const auto& caption : captions) addItem(caption, firstId++);
    }
    void setSelectedId(int selected, juce::NotificationType notification) {
        if (selected_ == selected) return;
        selected_ = selected;
        refresh();
        if (notification != juce::dontSendNotification) if (const auto change = onChange) change();
    }
    void setSelectedItemIndex(int index, juce::NotificationType notification) {
        setSelectedId(index >= 0 && index < getNumItems() ? items_[static_cast<std::size_t>(index)].id : 0, notification);
    }

    void present(void* host, sequence::Rect clip, sequence::Point origin = {}) {
        const auto visible = bounds_.intersect(clip);
        if (!visible_ || visible.empty() || !host) {
            popup_.close();
            button_.detach();
            surface_.detach();
            return;
        }
        surface_.attach(host, bounds_.translated(origin));
        surface_.setContentClip(visible.translated({-bounds_.x, -bounds_.y}));
        button_.attachInView(host, std::array{AppKitControlButtons::Placement{
            bounds_.translated(origin), visible.translated(origin), enabled_}});
        refresh();
    }

    void* inputView() const { return surface_.attached() ? button_.nativeButton(0) : nullptr; }
    bool focus() { return isEnabled() && surface_.attached() && button_.focus(0); }
    void dismissPopup() {
        if (!popup_.visible()) return;
        popup_.close();
        refresh();
    }
    bool snapshot(const juce::File& path) const {
        return popup_.visible() && path.getParentDirectory().createDirectory()
            && popup_.writePNG(path.getFullPathName().toRawUTF8());
    }

    std::function<void()> onChange;

private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(AppKitEditorChoice)
    struct Item { int id; juce::String caption; bool enabled = true; };
    const int rowHeight_;
    const Placement placement_;
    const int visibleRows_;
    int selected_ = 0;
    bool visible_ = true, enabled_ = true;
    juce::String title_;
    std::vector<Item> items_;
    sequence::Rect bounds_;
    ClassicChoicePopup popup_;
    sequence::View surface_{[this](auto& painter) { paint(painter); },
        {"Combo display unavailable", {}, false, "PRODUCER_COMBO_SURFACE_FAILURE", "Classic combo face"}};
    AppKitControlButtons button_{std::array<std::string, 1>{""},
        [this](std::size_t) { open(false); }, [this](std::size_t) { repaint(); }, false, {}, true,
        std::array{AppKitControlButtons::Role::choice}, [this](std::size_t) { open(true); }};

    juce::String caption() const {
        const auto item = std::ranges::find(items_, selected_, &Item::id);
        return item == items_.end() ? juce::String{} : item->caption;
    }
    sequence::Rect localBounds() const { return {0, 0, bounds_.width, bounds_.height}; }
    void repaint() { surface_.invalidate(localBounds()); }
    void refresh() {
        if (!surface_.attached()) return;
        button_.setChoice(0, caption().toStdString(), popup_.visible());
        repaint();
    }
    void paint(sequence::Painter& painter) const {
        const auto value = caption();
        const bool aligned = placement_ == Placement::alignSelection;
        const bool expanded = popup_.visible();
        paintClassicCombo(painter, localBounds(), {.caption = value.toStdString(),
            .textHeight = aligned ? std::min(producerJapaneseTextHeight(value,15,alignedFaceJapaneseTextHeight), bounds_.height * 0.85f)
                                  : producerJapaneseTextHeight(value,11,10.6f),
            .background = enabled_ ? 0xffffffffu : 0xfff0f0f0u,
            .arrowInk = enabled_ ? 0xff000000u : 0xff808080u,
            .enabled = enabled_, .focused = enabled_ && button_.focused(0) && !expanded,
            .popupOpen = expanded, .placeholder = value.isEmpty(), .highlightFocusedValue = !aligned,
            .textInset = aligned ? 4.0f : 1.0f});
    }
    void selectRelative(int direction) {
        const auto current = indexOfItemId(selected_);
        const auto first = current < 0 ? 0 : current + direction;
        const auto step = current < 0 ? 1 : direction;
        for (auto index = first; index >= 0 && index < getNumItems(); index += step) {
            if (!items_[index].enabled) continue;
            setSelectedId(items_[index].id, juce::sendNotificationSync);
            return;
        }
    }
    bool open(bool mouseDown) {
        if (popup_.visible()) return true;
        auto* anchor = inputView();
        const bool aligned = placement_ == Placement::alignSelection;
        const bool list = placement_ == Placement::list;
        if (!enabled_ || !NativeAppKitWindow::viewIsShowing(anchor) || (!aligned && items_.empty())) return false;
        std::vector<ClassicPopupItem> items;
        items.reserve(std::max<std::size_t>(1, items_.size()));
        auto width = std::max(minimumPopupWidth, static_cast<int>(std::ceil(bounds_.width)));
        for (const auto& item : items_) {
            const auto text = item.caption.toStdString();
            const auto height = producerJapaneseTextHeight(item.caption, aligned ? 12.0f : 11.0f,
                aligned ? alignedPopupJapaneseTextHeight : 10.6f);
            if (!list)
                width = std::max(width, (aligned ? 32 : 4) + static_cast<int>(std::ceil(
                    sequence::measureText(text, sequence::Font::caption, height))));
            items.push_back({item.id, text, height, item.enabled});
        }
        if (items.empty()) {
            const auto empty = TRANS("(no choices)");
            const auto text = empty.toStdString();
            const auto height = producerJapaneseTextHeight(empty, 12, 11);
            width = std::max(width, 32 + static_cast<int>(std::ceil(
                sequence::measureText(text, sequence::Font::caption, height))));
            items.push_back({0, text, height, false});
        }
        const auto style = list ? ClassicPopupStyle::list : aligned ? ClassicPopupStyle::compactMenu : ClassicPopupStyle::combo;
        ClassicPopupOptions options{localBounds(), rowHeight_, width, selected_, aligned ? 0xff2d91e8u : 0xff0066b8u,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", style, visibleRows_};
        options.embedWhenFits = !list;
        options.alignSelectionWithAnchor = aligned;
        options.clipAlignedMenuAtScreenBottom = aligned && clipAlignedPopupAtScreenBottom;
        options.preferOwnerPlacement = placement_ == Placement::preferOwner;
        options.sideBorder = placement_ == Placement::adjacent ? 1 : 0;
        options.openedOnMouseDown = mouseDown;
        options.accessibilityLabel = title_.toStdString();
        const auto opened = popup_.open(anchor, options, std::move(items), [safe = juce::WeakReference(this)](int id) {
            if (!safe) return;
            safe->popup_.close();
            safe->refresh();
            safe->focus();
            if (id != 0) safe->setSelectedId(id, juce::sendNotificationSync);
        });
        if (opened) refresh();
        return opened;
    }
};

} // namespace desktop
