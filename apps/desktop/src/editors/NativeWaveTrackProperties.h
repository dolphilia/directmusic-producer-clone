#pragma once

#include "../appearance/NativeAppKitWindow.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeWaveTrackProperties final {
public:
    enum class Field { partName, channel, channelName, partGain, trackGain };
    enum class Choice { group, order, lock };

    using Key = NativeAppKitWindow::KeyStroke;

    struct Option {
        int id;
        std::string caption;
    };

    struct State {
        bool available = false, channelNameEditable = false;
        bool sync = false, reset = false;
        std::array<bool, 5> playback{};
        std::array<std::string, 5> text;
        std::array<int, 3> selected{};
        std::array<std::vector<Option>, 3> options;
        std::string unknownLock;
        std::int32_t partGain = 0, trackGain = 0;
    };

    struct Actions {
        std::function<void(Field, const std::string&, int)> edit;
        std::function<void(Choice, int)> choose;
        std::function<void(bool part, std::int32_t)> gain;
        std::function<void(bool sync, bool checked)> toggle;
        std::function<void()> focusChanged, close;
        std::function<bool(Key)> key;
    };

    NativeWaveTrackProperties(std::array<std::string, 4> tabs, Actions);
    ~NativeWaveTrackProperties();

    void* attach(void* contentView);
    void detach();
    void update(State);
    bool hasInputFocus() const;
    bool snapshotChoices(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace desktop
