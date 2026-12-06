#pragma once

#include "../appearance/AppKitHorizontalScrollbar.h"
#include "../sequence/IntegerGeometry.h"
#include <juce_events/juce_events.h>

class TimelineScrollBar final {
public:
    explicit TimelineScrollBar(int minimumThumb = 0) : minimumThumb_(minimumThumb) {}

    void setBounds(desktop::sequence::IntRect rectangle) { bounds_ = rectangle; }
    void setBounds(int x, int y, int width, int height) { setBounds({x, y, width, height}); }
    auto getBounds() const { return bounds_; }
    void setAutoHide(bool hide) { autoHide_ = hide; }
    void setVisible(bool visible) { visible_ = visible; }
    bool isVisible() const {
        return visible_ && (!autoHide_ || (current_.getLength() > 0 && current_.getLength() < limits_.getLength()));
    }

    void setTitle(juce::String title) { title_ = title.toStdString(); }
    void setSingleStepSize(double size) { lineStep_ = size; }
    double getMinimumRangeLimit() const { return limits_.getStart(); }
    double getMaximumRangeLimit() const { return limits_.getEnd(); }
    double getCurrentRangeStart() const { return current_.getStart(); }
    double getCurrentRangeSize() const { return current_.getLength(); }

    void setRangeLimits(double minimum, double maximum, juce::NotificationType notification) {
        if (const juce::Range<double> next{minimum, maximum}; next != limits_) {
            limits_ = next;
            setRange(current_, notification);
        }
    }
    void setCurrentRange(double start, double extent, juce::NotificationType notification) {
        setRange({start, start + extent}, notification);
    }
    void setCurrentRangeStart(double start, juce::NotificationType notification) {
        setRange(current_.movedToStartAt(start), notification);
    }

    desktop::AppKitHorizontalScrollbar::Range nativeRange(double pageFraction = 1) const {
        return {limits_.getLength(), current_.getLength(), current_.getStart() - limits_.getStart(),
            lineStep_, limits_.getStart(), pageFraction};
    }

    void placeTrackInput(void* host, desktop::sequence::Rect frame, desktop::sequence::Rect clip,
                         std::function<void()> mousePress) {
        if (!host || !isVisible() || clip.empty()) {
            if (trackInput_) trackInput_->detach();
            return;
        }
        if (!trackInput_) {
            trackInput_ = std::make_unique<desktop::AppKitVerticalScrollbar>(title_,
                [this](double offset) {
                    setCurrentRangeStart(limits_.getStart() + offset, juce::sendNotificationSync);
                    syncTrackRange();
                }, "Timeline track scrollbar", desktop::AppKitHorizontalScrollbar::ArrowExtent::thickness, 1,
                desktop::AppKitVerticalScrollbar::TrackInput{static_cast<float>(minimumThumb_), std::move(mousePress)});
        }
        trackInput_->attachRange(host, frame, nativeRange(), clip);
    }

    void syncTrackRange() {
        if (trackInput_ && trackInput_->attached()) trackInput_->setRange(nativeRange());
    }

    std::function<void(double)> moved;

private:
    void setRange(juce::Range<double> range, juce::NotificationType notification) {
        range = limits_.constrainRange(range);
        if (current_ == range) return;
        current_ = range;
        if (notification == juce::sendNotificationSync && moved) moved(range.getStart());
    }

    desktop::sequence::IntRect bounds_;
    juce::Range<double> limits_{0, 1}, current_{0, 1};
    std::string title_;
    std::unique_ptr<desktop::AppKitVerticalScrollbar> trackInput_;
    const int minimumThumb_;
    double lineStep_ = 0.1;
    bool autoHide_ = true, visible_ = false;
};
