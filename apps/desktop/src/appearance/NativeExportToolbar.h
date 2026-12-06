#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeExportToolbar final {
public:
    enum class Control { waveBrowse, waveCapture, midiBrowse, midiCapture, discardMidi, count };
    enum class Destination { wave, midi };

    struct State {
        std::string title, tooltip;
        bool enabled = false, selected = false;
        bool operator==(const State&) const = default;
    };

    NativeExportToolbar();
    ~NativeExportToolbar();

    void connect(std::function<void(Control)> activate, std::function<void(Control)> showOptions);
    void setDestination(Destination, std::string caption, std::string tooltip);
    void setControl(Control, State);
    void setDiscardVisible(bool);
    int contentWidth() const;
    int heightForWidth(int) const;
    void attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost);
    void focus(Control);
    bool displayed() const;
    bool hovered(Control) const;
    void* menuHost() const;
    sequence::Rect menuAnchor(Control) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class NativeRangeExportToolbar final {
public:
    explicit NativeRangeExportToolbar(std::function<void()> cancel);
    ~NativeRangeExportToolbar();

    int place(void* windowContent, int top, int width);
    void detach();
    void setProgress(double fraction, std::string status, bool cancellable);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
