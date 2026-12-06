#pragma once

#include "NativeToolbarChoice.h"

namespace desktop {

class NativeTransportOptionsControls {
public:
    static constexpr int contentWidth = 244;
    enum class Control { metronome, playCursor, midi, performance };
    struct Actions {
        std::function<void(Control, bool)> toggled;
        std::function<void()> metronomeOptions, performanceOptions;
        std::function<void(int)> audioPath;
    };

    NativeTransportOptionsControls();
    ~NativeTransportOptionsControls();

    void connect(Actions);
    void attach(void* host, sequence::Rect, sequence::Rect clip, bool insideHost);
    void setAudioPaths(std::vector<NativeToolbarChoice::Item>, int selected);
    void showAudioPaths();
    std::string audioPathCaption() const;
    void setToggle(Control, bool);
    bool toggle(Control) const;
    void setMetronomeEnabled(bool);
    bool displayed() const;
    std::string hoverHelp() const;
    void* ownerView() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
