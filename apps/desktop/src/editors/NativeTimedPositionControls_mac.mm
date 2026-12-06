#include "NativeTimedPositionControls.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
using Layout = desktop::NativeTimedPositionControls::Layout;
constexpr std::array fieldX{70, 138, 206, 70, 138};

constexpr Region fieldFrame(std::size_t i, Layout layout) {
    const auto x = static_cast<float>(fieldX[i]);
    if (layout == Layout::band) return {70 + 67 * static_cast<float>(i % 3), i < 3 ? 15.0f : 39.0f, 43, 16};
    if (layout == Layout::lyric) return {x - 3, i < 3 ? 16.0f : 38.0f, 43, 16};
    return {x, i < 3 ? 17.0f : 32.0f, 42, 14};
}

constexpr Region spinFrame(std::size_t i, std::size_t direction, Layout layout) {
    const auto field = fieldFrame(i, layout);
    const auto height = field.height / 2;
    return {field.right(), field.y + static_cast<float>(direction) * height, 15, height};
}

constexpr Region captionFrame(std::size_t i, Layout layout) {
    if (layout == Layout::band) {
        if (i < 2) return {0, i ? 39.0f : 15.0f, 67, 16};
        return {70 + 67 * static_cast<float>(i - 2), 0, 58, 14};
    }
    if (layout == Layout::lyric) {
        if (i < 2) return {0, i ? 38.0f : 16.0f, 67, 16};
        return {static_cast<float>(fieldX[i - 2] - 3), 0, 58, 14};
    }
    if (i < 2) return {0, i ? 32.0f : 17.0f, 66, 14};
    return {static_cast<float>(fieldX[i - 2]), 0, 60, 14};
}
NSRect cocoa(Region frame) { return NSMakeRect(frame.x, frame.y, frame.width, frame.height); }

std::int64_t readInteger(const std::string& text) {
    std::int64_t value = 0;
    std::from_chars(text.data(), text.data() + text.size(), value);
    return value;
}

}

namespace desktop {

struct NativeTimedPositionControls::Impl {
    Labels labels;
    Actions actions;
    const bool alignBelongs;
    const Layout geometry;
    Values saved;
    bool enabled = false, changing = false;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::array<std::unique_ptr<PropertyNumberInput>, fieldX.size()> numbers;
    std::array<ProducerClassicSpinButton*, fieldX.size() * 2> spins{};
    Region bounds{};
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Timed event fields unavailable",
        .failureVariable = "PRODUCER_TIMED_EVENT_FIELDS_SURFACE_FAILURE",
        .surfaceName = "Timed event fields", .stackBelowSubviews = true}};

    Impl(Labels labels, Actions actions, bool alignBelongs, Layout geometry)
        : labels(std::move(labels)), actions(std::move(actions)), alignBelongs(alignBelongs), geometry(geometry) {
        const bool lyric = geometry == Layout::lyric;
        const bool band = geometry == Layout::band;
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            auto label = captionFrame(i, geometry);
            if (band) label = {label.x + 1, label.y + 1, label.width - 2, label.height - 2};
            addClassicDialogLabel(root, label, this->labels.captions[i].c_str());
            const bool signedInput = !(lyric || band) || (band && i == 2);
            numbers[i] = std::make_unique<PropertyNumberInput>(this->labels.fields[i], signedInput ? 11 : 10, PropertyNumberInput::Actions{
                .submit = [this, i](std::string text, int delta) { commit(i, text, delta); },
                .cancel = [this] { update(saved, enabled); },
                .tab = [this, i](bool backwards) { tab(i, backwards); },
                .focusChanged = [this] { face.invalidate(bounds); },
                .blur = [this, i](const std::string& text) { if (text != saved[i]) commit(i, text); },
                .submitOnTab = lyric, .spinsWithArrowKeys = band, .handlesTabKey = true},
                signedInput ? "0123456789-" : "0123456789", lyric || band ? 10.5f : 9.5f,
                sequence::Point{lyric || band ? 2.0f : 1.0f, 0},
                band ? PropertyNumberInput::Selection::system : PropertyNumberInput::Selection::light);
            numbers[i]->setDrawsUnfocusedText(band);
            for (std::size_t direction = 0; direction < 2; ++direction) {
                auto* spin = [ProducerClassicSpinButton new];
                const auto name = lyric || band ? (direction ? "Decrease " : "Increase ") + this->labels.fields[i]
                    : this->labels.fields[i] + (direction ? " down" : " up");
                spin.title = [NSString stringWithUTF8String:name.c_str()];
                spin.frame = cocoa(spinFrame(i, direction, geometry));
                spin.target = spin;
                spin.action = @selector(invoke:);
                spin.buttonType = NSButtonTypeMomentaryPushIn;
                spin->preservesMouseFocus = YES;
                spin->redraw = [this] { face.invalidate(bounds); };
                spin->activate = [this, i, direction] { step(i, direction ? -1 : 1); };
                spins[i * 2 + direction] = spin;
                [root addSubview:spin];
                [spin release];
            }
        }
    }

    ~Impl() {
        detach();
        [root release];
    }

    void commit(std::size_t field, const std::string& text, int delta = 0) {
        if (!enabled || changing || !root.window.isVisible) return;
        if (actions.commitField) {
            if (delta || text != saved[field]) actions.commitField(field, text, delta);
        } else if (actions.commit) actions.commit();
    }

    void tab(std::size_t i, bool backwards) {
        if ((backwards && i == 0) || (!backwards && i + 1 == numbers.size())) {
            if (actions.leave) actions.leave(backwards);
        } else numbers[backwards ? i - 1 : i + 1]->focus();
    }

    void step(std::size_t index, int delta) {
        if (actions.commitField) {
            commit(index, numbers[index]->text(), delta);
            return;
        }
        const auto current = std::clamp<std::int64_t>(readInteger(numbers[index]->text()), INT32_MIN, INT32_MAX);
        const auto next = std::to_string(std::clamp<std::int64_t>(current + delta, INT32_MIN, INT32_MAX));
        const bool moveBelongs = alignBelongs && index == 0 && current == readInteger(numbers[3]->text())
            && readInteger(numbers[1]->text()) == readInteger(numbers[4]->text());
        numbers[index]->update(next, enabled, false);
        if (moveBelongs) numbers[3]->update(next, enabled, false);
        commit(index, next);
        if (index == 0 || index == 2) numbers[index]->focus();
    }

    void update(Values values, bool available) {
        changing = true;
        saved = std::move(values);
        enabled = available;
        for (std::size_t i = 0; i < numbers.size(); ++i) numbers[i]->update(saved[i], enabled, false);
        for (auto* spin : spins) spin.enabled = enabled;
        changing = false;
        face.invalidate(bounds);
    }

    void attach(NSView* windowContent, Region frame) {
        if (!windowContent || frame.empty()) { detach(); return; }
        root.frame = cocoa(frame);
        if (root.superview != windowContent) [windowContent addSubview:root];
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            const auto field = fieldFrame(i, geometry);
            if (geometry == Layout::lyric) numbers[i]->attach(root, field);
            else if (geometry == Layout::band)
                numbers[i]->attach(root, {field.x + 1, field.y + 1, field.width - 2, field.height - 2}, {}, PropertyNumberInput::Host::parent);
            else numbers[i]->attach(root, {field.x + 1, field.y + 1, field.width - 2, field.height - 2});
        }
        bounds = {0, 0, frame.width, frame.height};
        face.attach(root, bounds);
        face.invalidate(bounds);
    }

    void detach() {
        changing = true;
        for (auto* spin : spins) {
            [spin stopRepeating];
            [spin resetPointerTracking];
        }
        for (const auto& number : numbers) number->detach();
        face.detach();
        [root removeFromSuperview];
        changing = false;
    }

    void paint(sequence::Painter& painter) const {
        const auto ink = enabled ? 0xff000000 : 0xff808080;
        for (std::size_t i = 0; i < labels.captions.size(); ++i)
            painter.text(captionFrame(i, geometry), labels.captions[i], sequence::Font::caption, 11, ink);
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            const auto frame = fieldFrame(i, geometry);
            if (enabled) {
                const auto focused = numbers[i]->focused();
                if (geometry == Layout::band) paintPropertyNumberBevel(painter, frame, true);
                else if (geometry == Layout::lyric) {
                    paintPropertyNumberBevel(painter, frame, true);
                    if (!focused) painter.text({frame.x + 3, frame.y, frame.width - 5, frame.height}, numbers[i]->text(),
                        sequence::Font::caption, 10.5f, ink);
                } else paintTimedPositionNumber(painter, frame, focused ? std::string{} : numbers[i]->text(), 11, focused);
            } else {
                painter.fill(frame, 0xffc7c7c7);
                painter.fill({frame.x, frame.y, frame.width, 1}, 0xffa0a0a0);
                painter.fill({frame.x, frame.y, 1, frame.height}, 0xffa0a0a0);
                painter.fill({frame.x, frame.bottom() - 1, frame.width, 1}, 0xffffffff);
            }
            for (std::size_t direction = 0; direction < 2; ++direction)
                paintPropertySpin(painter, spinFrame(i, direction, geometry), direction == 0, enabled,
                    spins[i * 2 + direction]->pressed == YES);
        }
    }
};

NativeTimedPositionControls::NativeTimedPositionControls(Labels labels, Actions actions, bool alignBelongs, Layout layout)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), alignBelongs, layout)) {}
NativeTimedPositionControls::~NativeTimedPositionControls() = default;
void NativeTimedPositionControls::attach(void* parent, sequence::Rect frame) { impl_->attach(static_cast<NSView*>(parent), frame); }
void NativeTimedPositionControls::detach() { impl_->detach(); }
void NativeTimedPositionControls::update(Values values, bool enabled) { impl_->update(std::move(values), enabled); }
NativeTimedPositionControls::Values NativeTimedPositionControls::fields() const {
    Values values;
    for (std::size_t i = 0; i < values.size(); ++i) values[i] = impl_->numbers[i]->text();
    return values;
}
void NativeTimedPositionControls::focusFirst() { impl_->numbers.front()->focus(); }
void NativeTimedPositionControls::focusLast() { impl_->numbers.back()->focus(); }
bool NativeTimedPositionControls::hasFocus() const {
    return std::ranges::any_of(impl_->numbers, [](const auto& field) { return field->focused(); });
}

}
