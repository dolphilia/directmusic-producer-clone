#pragma once

#include "AppKitControlButtons.h"
#include "ClassicButtonPaint.h"
#include "ClassicTextInput.h"
#include "NativeAppKitWindow.h"
#include "ProducerText.h"
#include "PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace desktop {

class DesignerControls final {
    using Rect = sequence::Rect;

public:
    struct Button {
        explicit Button(std::string label) : caption(std::move(label)) {}
        void setEnabled(bool value) { enabled = value; }
        bool isEnabled() const { return enabled; }
        void setVisible(bool value) { visible = value; }
        void setTitle(std::string title) { accessibilityTitle = std::move(title); }

        const std::string caption;
        std::string accessibilityTitle;
        std::function<void()> onClick;
        Rect bounds;
        bool enabled = true;
        bool visible = true;
    };

    struct Appearance {
        float buttonTextHeight;
        float japaneseButtonTextHeight;
        bool highlightButtonsOnHover;
        std::uint32_t nameFocusOutline;
    };

    struct KeyView {
        sequence::Point position;
        void* view;
    };

    DesignerControls(sequence::ViewOptions options, std::string nameLabel, const std::string& committedName,
                     const bool& valid, const std::string& notice, std::function<void(std::string)> rename,
                     std::initializer_list<Button*> buttons, std::function<void(sequence::Painter&)> paintDividers,
                     Appearance appearance = {11, 10, false, 0})
        : committedName_(committedName), valid_(valid), notice_(notice), models_(buttons), appearance_(appearance),
          paintDividers_(std::move(paintDividers)), surface_([this](auto& painter) { paint(painter); }, std::move(options)),
          name_(std::move(nameLabel), {}, nameActions(std::move(rename)), nameStyle(appearance_.nameFocusOutline)),
          buttons_(captions(), [this](std::size_t index) {
              const auto& model = *models_[index];
              if (model.visible && model.enabled)
                  if (const auto action = model.onClick) action();
          }, [this](std::size_t index) {
              if (attached()) surface_.invalidate(models_[index]->bounds);
          }, true, {}, true) {}

    void setActive(bool active) {
        if (active_ == active) return;
        active_ = active;
        refresh();
    }

    void updateName(bool preserveEditing = false) {
        if (!valid_ || !preserveEditing || !name_.focused()) name_.setText(committedName_);
        name_.setEnabled(valid_);
        refresh();
    }

    void layout(Rect bounds, Rect name, Rect status) {
        bounds_ = bounds;
        nameBounds_ = name;
        statusBounds_ = status;
    }

    void present(void* host, std::initializer_list<KeyView> views) {
        host_ = host;
        keyViews_.assign(views);
        std::erase_if(keyViews_, [](const auto& item) { return !item.view; });
        refresh();
    }

    void refresh() {
        if (!NativeAppKitWindow::viewIsShowing(host_) || bounds_.empty()) {
            name_.detach(false);
            buttons_.detach();
            surface_.detach();
            return;
        }

        surface_.attach(host_, bounds_);
        if (active_ && !nameBounds_.empty()) name_.attach(host_, nameBounds_, bounds_, ClassicTextInput::Host::peer);
        else name_.detach(false);

        auto keys = keyViews_;
        if (name_.attached()) keys.push_back({{nameBounds_.x, nameBounds_.y}, name_.accessibilityHandle()});
        std::vector<AppKitControlButtons::Placement> placements(models_.size());
        for (std::size_t index = 0; index < models_.size(); ++index) {
            const auto& model = *models_[index];
            const auto clip = model.bounds.intersect(bounds_);
            if (!model.visible || clip.empty()) continue;
            placements[index] = {model.bounds, clip, model.enabled};
            buttons_.setTitle(index, model.accessibilityTitle.empty() ? model.caption : model.accessibilityTitle);
            keys.push_back({{model.bounds.x, model.bounds.y}, buttons_.nativeButton(index)});
        }
        buttons_.attachInView(host_, placements);
        buttons_.setStatusText(host_, statusBounds_.intersect(bounds_), notice_);
        std::ranges::sort(keys, {}, [](const auto& item) { return std::tuple{item.position.y, item.position.x}; });
        std::vector<void*> order;
        order.reserve(keys.size());
        for (const auto& key : keys) order.push_back(key.view);
        NativeAppKitWindow::connectKeyViews(order);
        surface_.invalidate(bounds_);
    }

    bool attached() const { return surface_.attached(); }
    void invalidate(Rect area) { if (attached()) surface_.invalidate(area); }
    bool focusName() { return valid_ && name_.attached() && name_.focus(); }

    bool focusButton(const Button& button) {
        const auto found = std::ranges::find(models_, &button);
        return attached() && found != models_.end() && buttons_.focus(static_cast<std::size_t>(found - models_.begin()));
    }

    static void paintDivider(sequence::Painter& painter, Rect bounds, bool active) {
        if (bounds.empty()) return;
        if (active) painter.fill(bounds, 0x190000ff);
        const auto diameter = std::min(bounds.width, bounds.height) * 0.8f;
        painter.ellipse({bounds.x + (bounds.width - diameter) / 2, bounds.y + (bounds.height - diameter) / 2,
            diameter, diameter}, active ? 0xffe6e6e6 : 0x80e6e6e6);
    }

private:
    const std::string& committedName_;
    const bool& valid_;
    const std::string& notice_;
    const std::vector<Button*> models_;
    const Appearance appearance_;
    const std::function<void(sequence::Painter&)> paintDividers_;
    sequence::View surface_;
    ClassicTextInput name_;
    AppKitControlButtons buttons_;
    std::vector<KeyView> keyViews_;
    void* host_ = nullptr;
    Rect bounds_, nameBounds_, statusBounds_;
    bool active_ = false;

    std::vector<std::string> captions() const {
        std::vector<std::string> titles;
        titles.reserve(models_.size());
        for (const auto* model : models_) titles.push_back(model->caption);
        return titles;
    }

    ClassicTextInput::Actions nameActions(std::function<void(std::string)> rename) {
        ClassicTextInput::Actions actions;
        actions.submit = std::move(rename);
        actions.cancel = [this](bool restore) { if (restore) name_.setText(committedName_); };
        actions.tab = [this](bool backwards) {
            NativeAppKitWindow::focusSiblingView(name_.accessibilityHandle(), backwards);
        };
        return actions;
    }

    static ClassicTextInput::Style nameStyle(std::uint32_t focusOutline) {
        ClassicTextInput::Style style;
        style.border = ClassicTextInput::Border::simpleInset;
        style.textInset = {4, 0};
        style.editingInset = {3, 2};
        style.centreUnfocusedText = true;
        style.focusedOutlineColour = focusOutline;
        return style;
    }

    void paint(sequence::Painter& painter) const {
        paintPropertyNumberBevel(painter, nameBounds_, valid_, 0xffffffff);
        const Rect caption{nameBounds_.x + 4, nameBounds_.y, nameBounds_.width - 8, nameBounds_.height};
        painter.text(caption, committedName_, sequence::Font::caption, 12, valid_ ? 0xff000000 : 0xff777777,
            sequence::TextAlignment::left, 1, true);
        for (std::size_t index = 0; index < models_.size(); ++index) {
            const auto& model = *models_[index];
            if (!model.visible) continue;
            const auto height = producerJapaneseTextHeight(juce::String(model.caption), appearance_.buttonTextHeight,
                appearance_.japaneseButtonTextHeight);
            paintClassicButton(painter, model.bounds, {model.caption, height, model.enabled,
                appearance_.highlightButtonsOnHover && buttons_.hovered(index), buttons_.pressed(index), false,
                buttons_.focused(index), 4, 0.7f});
        }
        paintDividers_(painter);
        if (!notice_.empty()) {
            const Rect status{statusBounds_.x + 5, statusBounds_.y + 1, statusBounds_.width - 10, statusBounds_.height - 2};
            painter.text(status, notice_, sequence::Font::caption, 15, 0xff000000,
                sequence::TextAlignment::left, 0.7f, true);
        }
    }
};

}
