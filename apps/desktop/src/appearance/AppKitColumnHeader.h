#pragma once

#include "AppKitTableHeaderInput.h"
#include "ChoiceListPaint.h"
#include "ProducerText.h"
#include "TableColumns.h"
#include "../sequence/SequenceView.h"

#include <cmath>
#include <optional>

namespace desktop {

class AppKitColumnHeader final {
    using Rect = sequence::Rect;
    using Event = AppKitTableHeaderInput::Event;

public:
    AppKitColumnHeader(std::string label, sequence::ViewOptions options, TableColumns& columns,
                       std::function<void()> columnsChanged)
        : columns_(columns), columnsChanged_(std::move(columnsChanged)),
          surface_([this](auto& painter) { paint(painter); }, std::move(options)),
          input_(std::move(label), {
              .pointer = [this](const Event& event) { pointer(event); },
              .resizeCursor = [this](float x) { return drag_ || gripAt(x + offset_) >= 0; },
              .cancelDrag = [this] { return cancelResize(); }, .focusOnPress = false}) {}

    void place(void* host, Rect frame, int offset) {
        local_ = {0, 0, frame.width, frame.height};
        offset_ = offset;
        if (!host || frame.empty()) {
            input_.detach();
            surface_.detach();
            if (drag_) {
                columns_.restore(std::move(drag_->before));
                drag_.reset();
            }
            hovered_ = pressed_ = -1;
            return;
        }
        surface_.attach(host, frame);
        input_.attach(host, frame);
        std::vector<AppKitTableHeaderInput::Column> captions;
        captions.reserve(columns_.size());
        for (int column = 0; column < static_cast<int>(columns_.size()); ++column) {
            const auto visible = bounds(column).intersect(local_);
            if (!visible.empty()) captions.push_back({visible, columns_[static_cast<std::size_t>(column)].title.toStdString()});
        }
        input_.setColumns(captions);
        surface_.invalidate(local_);
    }

private:
    struct Resize { TableColumns::State before; int column, width; };

    Rect bounds(int column) const {
        return {static_cast<float>(columns_.start(column) - offset_), 0,
            static_cast<float>(columns_.width(column)), local_.height};
    }

    int gripAt(float x) const {
        for (int column = 0; column < static_cast<int>(columns_.size()); ++column) {
            if (columns_[static_cast<std::size_t>(column)].resizable && std::abs(x - columns_.start(column + 1)) <= 3)
                return column;
        }
        return -1;
    }

    int columnAt(float x) const {
        for (int column = 0; column < static_cast<int>(columns_.size()); ++column) {
            const auto cell = bounds(column);
            if (x >= cell.x && x < cell.right()) return column;
        }
        return -1;
    }

    bool cancelResize() {
        if (!drag_) return false;
        columns_.restore(std::move(drag_->before));
        drag_.reset();
        hovered_ = pressed_ = -1;
        columnsChanged_();
        return true;
    }

    void pointer(const Event& event) {
        using Phase = AppKitTableHeaderInput::Phase;
        const auto x = juce::roundToInt(event.local.x);
        const auto grip = gripAt(static_cast<float>(x + offset_));
        const auto column = grip < 0 ? columnAt(static_cast<float>(x)) : -1;
        switch (event.phase) {
            case Phase::move: hovered_ = column; break;
            case Phase::exit: hovered_ = -1; break;
            case Phase::press:
                if (event.contextMenu) return;
                pressed_ = hovered_ = column;
                if (grip >= 0) drag_ = Resize{columns_.state(), grip, columns_.width(grip)};
                break;
            case Phase::drag:
                if (drag_ && columns_.resize(drag_->column, drag_->width + juce::roundToInt(event.deltaX))) columnsChanged_();
                break;
            case Phase::release:
                pressed_ = -1;
                hovered_ = column;
                drag_.reset();
                break;
        }
        surface_.invalidate(local_);
    }

    void paint(sequence::Painter& painter) const {
        paintClassicHeader(painter, local_);
        for (int column = 0; column < static_cast<int>(columns_.size()); ++column) {
            const auto& caption = columns_[static_cast<std::size_t>(column)].title;
            paintClassicHeaderColumn(painter, bounds(column), caption.toRawUTF8(), hovered_ == column, pressed_ == column,
                producerJapaneseTextHeight(caption, 11, 13));
        }
    }

    TableColumns& columns_;
    const std::function<void()> columnsChanged_;
    Rect local_;
    int offset_ = 0, hovered_ = -1, pressed_ = -1;
    std::optional<Resize> drag_;
    sequence::View surface_;
    AppKitTableHeaderInput input_;
};

}
