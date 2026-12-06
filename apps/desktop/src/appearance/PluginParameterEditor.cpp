#include "PluginParameterEditor.h"

#include "NativePluginParameterWindow.h"
#include "Vst3Editor.h"

#include <juce_audio_processors_headless/juce_audio_processors_headless.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <vector>

namespace desktop {
namespace {
using Window = NativePluginParameterWindow;
using Kind = Window::Kind;

juce::StringArray discreteValueNames(juce::AudioProcessorParameter& parameter, int steps) {
    juce::StringArray names;
    if (!parameter.isDiscrete() || steps < 3 || steps >= 1000) return names;

    bool namedValue = vst3ParameterUsesList(parameter);
    for (int index = 0; index < steps; ++index) {
        const auto normalized = static_cast<float>(index) / static_cast<float>(steps - 1);
        auto text = parameter.getText(normalized, 128).trim();
        if (text.isEmpty() || names.contains(text)) return {};
        const auto number = text.trimCharactersAtStart(juce::String::fromUTF8("+-.−,"));
        if (number.isNotEmpty() && !juce::CharacterFunctions::isDigit(number[0])
            && number[0] != 0x221e && !number.startsWithIgnoreCase("inf"))
            namedValue = true;
        names.add(std::move(text));
    }
    return namedValue ? names : juce::StringArray{};
}

class Parameter final : private juce::AudioProcessorParameter::Listener {
public:
    Parameter(juce::AudioProcessorParameter& parameter, int depth, Window::Item& item) : parameter_(parameter) {
        const auto steps = parameter_.getNumSteps();
        item = {Kind::slider, depth, parameter_.getName(128).toStdString(), {}};
        if (parameter_.isBoolean()) {
            item.kind = Kind::toggle;
        } else if (steps == 2) {
            item.kind = Kind::radio;
            choices_ = parameter_.getAllValueStrings();
            for (int i = 0; i < 2; ++i) {
                radioLabels_.add(parameter_.getText(static_cast<float>(i), 16));
                item.choices.push_back(radioLabels_[i].toStdString());
            }
        } else {
            if (steps > 1 && steps < 1000) choices_ = parameter_.getAllValueStrings();
            if (choices_.isEmpty()) {
                choices_ = discreteValueNames(parameter_, steps);
                indexedChoices_ = !choices_.isEmpty();
            }
            if (!choices_.isEmpty() && std::abs(steps - choices_.size()) <= 1) {
                item.kind = Kind::menu;
                for (const auto& value : choices_) item.choices.push_back(value.toStdString());
            } else {
                item.interval = steps > 1 && steps != juce::AudioProcessor::getDefaultNumParameterSteps()
                    ? 1.0 / (steps - 1.0) : 0.0;
                item.defaultValue = parameter_.getDefaultValue();
            }
        }
        kind_ = item.kind;
        parameter_.addListener(this);
    }

    ~Parameter() override {
        parameter_.removeListener(this);
        end();
    }

    void begin() {
        if (dragging_) return;
        parameter_.beginChangeGesture();
        dragging_ = true;
    }

    void end() {
        if (!dragging_) return;
        dragging_ = false;
        parameter_.endChangeGesture();
        dirty_.store(true, std::memory_order_relaxed);
    }

    void set(double value) {
        if (!std::isfinite(value)) return;
        const auto normalized = static_cast<float>(std::clamp(value, 0.0, 1.0));
        if (normalized == parameter_.getValue()) return;
        if (!dragging_) parameter_.beginChangeGesture();
        parameter_.setValueNotifyingHost(normalized);
        if (!dragging_) parameter_.endChangeGesture();
    }

    void select(int index) {
        if (kind_ == Kind::toggle) set(index == 1 ? 1 : 0);
        else if (kind_ == Kind::radio && juce::isPositiveAndBelow(index, radioLabels_.size()))
            set(choices_.isEmpty() ? static_cast<float>(index) : parameter_.getValueForText(radioLabels_[index]));
        else if (kind_ == Kind::menu && juce::isPositiveAndBelow(index, choices_.size()))
            set(indexedChoices_ ? static_cast<float>(index) / static_cast<float>(choices_.size() - 1)
                                : parameter_.getValueForText(choices_[index]));
    }

    bool needsRefresh(bool metadata) {
        return (dirty_.exchange(false, std::memory_order_relaxed) || metadata) && !dragging_;
    }

    Window::Reading reading() const {
        const auto input = parameter_.getValue();
        const auto normalized = std::isfinite(input) ? std::clamp(input, 0.0f, 1.0f) : 0.0f;
        const auto text = parameter_.getCurrentValueAsText();
        auto selected = choices_.indexOf(text);
        switch (kind_) {
            case Kind::toggle: selected = normalized >= 0.5f; break;
            case Kind::radio: selected = selected < 0 ? normalized > 0.5f : selected == 1; break;
            case Kind::menu:
                if (selected < 0) selected = juce::roundToInt(normalized * (choices_.size() - 1));
                break;
            default: break;
        }
        return {parameter_.getName(128).toStdString(), parameter_.getLabel().toStdString(), text.toStdString(), normalized, selected};
    }

private:
    void parameterValueChanged(int, float) override { dirty_.store(true, std::memory_order_relaxed); }
    void parameterGestureChanged(int, bool) override {}

    juce::AudioProcessorParameter& parameter_;
    Kind kind_ = Kind::slider;
    juce::StringArray choices_, radioLabels_;
    std::atomic<bool> dirty_{true};
    bool indexedChoices_ = false;
    bool dragging_ = false;
};
}

struct PluginParameterEditor::Impl final : private juce::Timer, private juce::AudioProcessorListener {
    Impl(juce::AudioProcessor& processor, void* owner, const Place& place, std::string title, std::function<void()> closed)
        : processor_(processor), closed_(std::move(closed)) {
        std::vector<Window::Item> items;
        append(processor_.getParameterTree(), 0, items);
        const auto placement = place(Window::initialSize(items));
        window_ = std::make_unique<Window>(owner, placement, std::move(title), std::move(items),
            [this](std::size_t row, Window::Change change, double value) { edit(row, change, value); },
            [this] { stop(); if (closed_) closed_(); });
        refresh(true);
        processor_.addListener(this);
        listening_ = true;
        startTimerHz(30);
    }

    ~Impl() override { stop(); }
    bool isVisible() const { return window_->isVisible(); }
    void raise() { window_->raise(); }
    bool snapshot(const char* path) const { return window_->snapshot(path); }

private:
    void append(const juce::AudioProcessorParameterGroup& group, int depth, std::vector<Window::Item>& items) {
        for (const auto* node : group) {
            if (auto* parameter = node->getParameter(); parameter && parameter->isAutomatable()) {
                auto& item = items.emplace_back();
                rows_.push_back(std::make_unique<Parameter>(*parameter, depth, item));
            }
            if (const auto* child = node->getGroup()) {
                const auto first = items.size();
                items.push_back({Kind::group, depth, child->getName().toStdString(), {}});
                rows_.emplace_back();
                append(*child, depth + 1, items);
                if (items.size() == first + 1) {
                    items.pop_back();
                    rows_.pop_back();
                }
            }
        }
    }

    void edit(std::size_t index, Window::Change change, double value) {
        if (index >= rows_.size() || !rows_[index]) return;
        auto& row = *rows_[index];
        switch (change) {
            case Window::Change::begin: row.begin(); return;
            case Window::Change::value: row.set(value); break;
            case Window::Change::end: row.end(); break;
            case Window::Change::choice: row.select(static_cast<int>(value)); break;
        }
        window_->update(index, row.reading());
    }

    void stop() {
        stopTimer();
        if (listening_) processor_.removeListener(this);
        listening_ = false;
        rows_.clear();
    }

    void refresh(bool metadata) {
        for (std::size_t i = 0; i < rows_.size(); ++i)
            if (const auto& row = rows_[i]; row && row->needsRefresh(metadata))
                window_->update(i, row->reading());
    }

    void timerCallback() override { refresh(metadataDirty_.exchange(false, std::memory_order_relaxed)); }
    void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails& details) override {
        if (details.parameterInfoChanged) metadataDirty_.store(true, std::memory_order_relaxed);
    }

    juce::AudioProcessor& processor_;
    std::function<void()> closed_;
    std::vector<std::unique_ptr<Parameter>> rows_;
    std::unique_ptr<Window> window_;
    std::atomic<bool> metadataDirty_{false};
    bool listening_ = false;
};

PluginParameterEditor::PluginParameterEditor(juce::AudioProcessor& processor, void* owner, Place place,
                                             std::string title, std::function<void()> closed)
    : impl_(std::make_unique<Impl>(processor, owner, place, std::move(title), std::move(closed))) {}
PluginParameterEditor::~PluginParameterEditor() = default;
bool PluginParameterEditor::isVisible() const { return impl_->isVisible(); }
void PluginParameterEditor::raise() { impl_->raise(); }
bool PluginParameterEditor::snapshot(const char* path) const { return impl_->snapshot(path); }

}
