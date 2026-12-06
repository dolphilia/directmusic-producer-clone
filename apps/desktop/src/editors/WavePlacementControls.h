#pragma once

#include "NativeWaveItemProperties.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ProducerText.h"
#include <juce_events/juce_events.h>
#include <cmath>

namespace desktop::wave_placement {

using Rect = sequence::Rect;
using Pane = NativeWaveItemProperties;

class Control {
public:
    explicit Control(Pane::Kind kind) : kind_(kind) {}
    virtual ~Control() = default;
    virtual void append(std::vector<Pane::Control>& result, sequence::Point origin, bool enabled, bool document) const {
        if (!visible_ || bounds_.empty()) return;
        const auto area = Rect{bounds_.x + origin.x, bounds_.y + origin.y, bounds_.width, bounds_.height};
        Pane::Control control{.id = this, .kind = kind_, .bounds = area,
            .caption = {}, .title = title_.toStdString(), .tooltip = tooltip_.toStdString(),
            .enabled = enabled && enabled_, .choices = {}};
        describe(control, document);
        result.push_back(std::move(control));
    }

    void setBounds(Rect area) { bounds_ = area; }
    void setBounds(float x, float y, float width, float height) { setBounds({x, y, width, height}); }
    Rect getBounds() const { return bounds_; }
    void setVisible(bool value) { visible_ = value; }
    bool isVisible() const { return visible_; }
    void setEnabled(bool value) { enabled_ = value; }
    bool isEnabled() const { return enabled_; }
    void setTitle(juce::String title) { title_ = std::move(title); }
    const juce::String& getTitle() const { return title_; }
    void setTooltip(juce::String tip) { tooltip_ = std::move(tip); }

protected:
    const Pane::Kind kind_;
    Rect bounds_;
    bool enabled_ = true, visible_ = true;
    juce::String title_, tooltip_;
    virtual void describe(Pane::Control&, bool) const {}
};

class Group : public Control {
public:
    Group() : Control(Pane::Kind::group) {}
    void add(Control& control, bool visible = true) {
        children_.push_back(&control);
        control.setVisible(visible);
    }
    void append(std::vector<Pane::Control>& result, sequence::Point origin, bool enabled, bool document) const override {
        if (!visible_) return;
        origin.x += bounds_.x;
        origin.y += bounds_.y;
        for (const auto* child : children_) child->append(result, origin, enabled && enabled_, document);
    }

private:
    std::vector<Control*> children_;
};

class Label final : public Control {
public:
    Label() : Control(Pane::Kind::label) {}
    void setText(const juce::String& value, juce::NotificationType) { text_ = value; }
    void setInk(std::uint32_t ink) { ink_ = ink; }
    void setBackground(std::uint32_t colour) { background_ = colour; }
    void setTextHeight(float height) { textHeight_ = height; }
    bool inset = false;

private:
    juce::String text_;
    std::uint32_t ink_ = 0xff000000, background_ = 0;
    float textHeight_ = 12;

    void describe(Pane::Control& control, bool document) const override {
        control.caption = text_.toStdString();
        control.textHeight = document && juce::LocalisedStrings::getCurrentMappings()
            ? producerJapaneseTextHeight(text_, textHeight_, std::min(textHeight_, 11.0f)) : textHeight_;
        control.ink = control.enabled ? ink_ : ((ink_ & 0x00ffffff) | (((ink_ >> 24) + 1) / 2 << 24));
        control.background = background_;
        control.framed = inset;
    }
};

class Input final : public Control {
public:
    Input() : Control(Pane::Kind::input), input_("", "", ClassicTextInput::Actions{
        .submit = [this](std::string) { invoke(onReturnKey); },
        .cancel = [this](bool restore) { if (restore) invoke(onEscapeKey); },
        .change = [this](std::string) { invoke(onTextChange); },
        .tab = [this](bool backwards) {
            if (onTab && onTab(backwards)) return;
            if (const auto move = moveFocus_) move(backwards);
        },
        .focusChanged = [this] { if (const auto changed = focusChanged) changed(); }}, style()) {}
    ~Input() override { detach(); }

    juce::String getText() const { return juce::String(input_.text()); }
    void setText(const juce::String& value, bool notify) {
        if (getText() == value) return;
        input_.setText(value.toStdString());
        if (notify) if (const auto change = onTextChange) change();
    }
    void setDescription(juce::String value) { description_ = std::move(value); }
    const juce::String& getDescription() const { return description_; }
    void* attach(void* host, Rect bounds, bool enabled, std::function<void(bool)> moveFocus,
                 std::function<void()> refresh) {
        moveFocus_ = std::move(moveFocus);
        refresh_ = std::move(refresh);
        input_.setTitle(title_.toStdString());
        input_.setTooltip(tooltip_.toStdString());
        if (enabled != appearanceEnabled_) {
            appearanceEnabled_ = enabled;
            input_.setEnabled(enabled);
            input_.setColours(enabled ? 0xff000000 : 0xff646464, enabled ? 0xffffffff : 0xffdedede);
        }
        return input_.attach(host, bounds, {}, ClassicTextInput::Host::peer) ? input_.accessibilityHandle() : nullptr;
    }
    void detach() {
        input_.detach(false);
        moveFocus_ = {};
        refresh_ = {};
    }
    bool focusInView() { return input_.attached() && input_.focus(); }
    std::function<void()> onReturnKey, onEscapeKey, onTextChange, focusChanged;
    std::function<bool(bool)> onTab;

private:
    JUCE_DECLARE_WEAK_REFERENCEABLE(Input)
    juce::String description_;
    ClassicTextInput input_;
    std::function<void(bool)> moveFocus_;
    std::function<void()> refresh_;
    std::optional<bool> appearanceEnabled_;

    static ClassicTextInput::Style style() {
        ClassicTextInput::Style result;
        result.size = 10.5f;
        result.border = ClassicTextInput::Border::simpleInset;
        result.textInset = {2, 0};
        result.editingInset = {2, 0};
        return result;
    }
    void invoke(std::function<void()> action) {
        const juce::WeakReference<Input> safe(this);
        if (action) action();
        if (safe && refresh_) refresh_();
    }
};

class Button : public Control {
public:
    explicit Button(std::string_view text = {}, Pane::Kind kind = Pane::Kind::button)
        : Control(kind), caption_(std::string(text)) {}
    void setButtonText(juce::String text) { caption_ = std::move(text); }
    const juce::String& getButtonText() const { return caption_; }
    void setToggleState(bool state, juce::NotificationType) { selected_ = state; }
    bool getToggleState() const { return selected_; }
    void click() {
        if (!enabled_) return;
        if (kind_ == Pane::Kind::check || kind_ == Pane::Kind::lock) selected_ = !selected_;
        if (const auto click = onClick) click();
    }

    std::function<void()> onClick;

private:
    juce::String caption_;
    bool selected_ = false;
    void describe(Pane::Control& control, bool) const override {
        control.caption = caption_.toStdString();
        control.selected = selected_;
        if (kind_ == Pane::Kind::check) control.textHeight = producerJapaneseTextHeight(caption_, 12, 10);
        if (kind_ == Pane::Kind::button) control.textHeight = producerActionTextHeight(caption_);
    }
};

class Check final : public Button {
public:
    explicit Check(std::string_view caption = {}) : Button(caption, Pane::Kind::check) {}
};

class Lock final : public Button {
public:
    explicit Lock(std::string_view caption) : Button(caption, Pane::Kind::lock) {}
};

class Spin final : public Button {
public:
    explicit Spin(bool increase) : Button({}, Pane::Kind::spin) { setToggleState(increase, juce::dontSendNotification); }
};

class Slider final : public Control {
public:
    Slider() : Control(Pane::Kind::slider) {}
    void setRange(double minimum, double maximum) { minimum_ = minimum; maximum_ = maximum; }
    double getValue() const { return value_; }
    double getMinimum() const { return minimum_; }
    double getMaximum() const { return maximum_; }
    void setValue(double value, juce::NotificationType notification) {
        value = std::clamp(std::round(value * 100) / 100, minimum_, maximum_);
        if (value == value_) return;
        value_ = value;
        if (notification != juce::dontSendNotification) if (const auto changed = onValueChange) changed();
    }
    std::function<void()> onValueChange, resetToDefault;

private:
    double value_ = 0, minimum_ = 0, maximum_ = 1;
    void describe(Pane::Control& control, bool) const override {
        control.value = value_;
        control.minimum = minimum_;
        control.maximum = maximum_;
    }
};

class Choice final : public Control {
public:
    explicit Choice(int rowHeight) : Control(Pane::Kind::choice), rowHeight_(rowHeight) {}
    void clear(juce::NotificationType) { choices_.clear(); selected_ = 0; }
    int getNumItems() const { return static_cast<int>(choices_.size()); }
    int getSelectedId() const { return selected_; }
    void addItem(const juce::String& text, int id) {
        choices_.push_back({id, text.toStdString(), producerJapaneseTextHeight(text, 12, 10.6f), true});
    }
    void addItemList(const juce::StringArray& items, int firstId) {
        for (const auto& text : items) addItem(text, firstId++);
    }
    void setSelectedId(int id, juce::NotificationType notification) {
        if (id == selected_) return;
        selected_ = id;
        if (notification != juce::dontSendNotification) if (const auto changed = onChange) changed();
    }
    std::function<void()> onChange;

private:
    const int rowHeight_;
    int selected_ = 0;
    std::vector<ClassicPopupItem> choices_;
    void describe(Pane::Control& control, bool document) const override {
        const auto selected = std::ranges::find(choices_, selected_, &ClassicPopupItem::id);
        if (selected != choices_.end()) control.caption = selected->caption;
        control.textHeight = producerJapaneseTextHeight(control.caption.c_str(), 11, 10.6f);
        control.choices = choices_;
        control.selectedItem = selected_;
        if (document) control.choiceRowHeight = rowHeight_;
    }
};

} // namespace desktop::wave_placement
