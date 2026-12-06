#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

class AudioPathBusesContent {
public:
    struct Value {
        unsigned channels;
        std::vector<std::uint32_t> buses;
    };

    static constexpr std::array availableNames{"Mono", "Stereo (L+R)", "Reverb Send", "Chorus Send", "Left", "Right"};
    struct State {
        Value value;
        std::vector<std::string> names;
        std::array<bool, availableNames.size()> canAdd;
        bool canAccept;
    };

    enum class Edit { add, remove, reset };
    using Update = std::function<State(Edit, int row)>;
    using Finish = std::function<void(std::optional<Value>)>;

    static constexpr int width() { return 507; }
    static constexpr int height() { return 299; }

    AudioPathBusesContent(State, Update, Finish);
    ~AudioPathBusesContent();
    bool attach(void* parent);
    void detach();
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

}
