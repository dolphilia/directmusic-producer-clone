#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

class NativeScriptRoutineProperties final : public AppKitPropertiesContent {
public:
    using Positions = std::array<std::string, 5>;

    struct Source {
        int id;
        std::string label;
        std::vector<std::string> routines;
        bool available;
    };

    struct Values {
        int source = 1;
        std::string routine;
        int delivery = 0;
        Positions positions;
    };

    struct Settings {
        std::array<std::string, 2> choiceLabels;
        std::array<std::string, 4> deliveryLabels;
        std::array<std::string, 5> positionLabels;
        std::string timingLabel;
        std::string emptySelection;
        std::vector<Source> sources;
        Values saved;
        bool enabled;
        bool showSavedTiming;
    };

    using Commit = std::function<std::optional<Values>(Values)>;
    NativeScriptRoutineProperties(Settings, Commit);
    ~NativeScriptRoutineProperties() override;

    void* attach(void* windowContent) override;
    void detach() override;
    bool snapshotChoices(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
