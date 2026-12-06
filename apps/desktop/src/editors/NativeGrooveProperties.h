#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeGrooveProperties final : public AppKitPropertiesContent {
public:
    enum class Field { type, level, range, noGroove, repeat, position };
    struct Labels {
        std::string tab, embellishment, custom, groove, none, noGroove, repeat, repeatHint, position;
        std::array<std::string, 7> commands;
        std::array<std::string, 6> repeats;
    };
    struct State {
        int command = 0, groove = 0, range = 0, repeat = 0;
        std::string position;
    };
    using Edit = std::function<void(Field, const std::string&)>;

    NativeGrooveProperties(Labels, Edit);
    ~NativeGrooveProperties() override;
    void update(State, bool reset);
    bool snapshotRepeat(const char* path) const;
    bool snapshotEmbellishment(const char* path) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
