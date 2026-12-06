#pragma once

#include "NativeToolbarChoice.h"

#include <cstdint>

namespace desktop {

class NativeTransportToolbar final {
public:
    enum class Control { fromStart, play, record, transition, tempoUp, tempoDown, modifier, count };
    static constexpr int contentWidth = 388;

    struct State {
        std::string title, caption, tooltip;
        const char* icon = nullptr;
        bool enabled = false, actionAvailable = true, selected = false, retainIconColour = false;
        bool operator==(const State&) const = default;
    };
    struct Actions {
        std::function<void(Control, bool controlDown)> activate;
        std::function<void(Control)> showOptions;
        std::function<void(int)> choosePrimary;
        std::function<void()> applyTempo;
    };

    NativeTransportToolbar();
    ~NativeTransportToolbar();

    void connect(Actions, const std::string& tempoTitle, const std::string& tempoTooltip);
    void attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost);
    void setControl(Control, State);
    void setControlEnabled(Control, bool);
    void setPrimaryChoices(std::vector<NativeToolbarChoice::Item>);
    void setPrimarySelection(int, const std::string& placeholder);
    void setPrimaryTooltip(const std::string&);

    std::string tempoText() const;
    void setTempoText(const std::string&);
    void setTempoAppearance(bool enabled, std::uint32_t ink);
    void focus(Control);
    bool hovered(Control) const;
    bool hasPlaybackControlFocus() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
