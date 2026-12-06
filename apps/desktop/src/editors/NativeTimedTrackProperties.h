#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

class NativeTimedTrackProperties final : public AppKitPropertiesContent {
public:
    enum Flag { play, control, notifications, clockTime, designOnly, overridePrimary, overrideAll, fallback,
        overridePrimaryControl, overrideNotificationControl, recomposeOnPlay, recomposeOnLoop, transition, flagCount };

    struct FlagValue {
        bool checked = false, enabled = false;
    };

    struct SignpostLabels {
        std::string tab, groupField, groupCaption, groupHint, activityField, activityFrame;
        std::array<std::string, 5> activities;
    };

    struct SingleGroupLabels {
        std::string field, caption, hint;
    };

    struct TrackTabs {
        struct Tab {
            std::string title;
            int width;
            bool operator==(const Tab&) const = default;
        };
        std::vector<Tab> tabs;
        std::size_t selected = 0;
        bool arrowNavigation = false;
        bool parameter = false;
        bool pattern = false;
        bool showGroups = false;
        bool operator==(const TrackTabs&) const = default;
    };

    struct Labels {
        std::array<std::string, 2> tabs;
        std::string group, playback, control, compose;
        std::array<std::string, flagCount> flags;
        std::array<std::string, 3> transitionSources;
        std::string clockTimeHint, designOnlyHint;
        std::optional<SignpostLabels> signpost;
        std::optional<SingleGroupLabels> patternGroup;
        bool insetTabs = false;
        std::optional<TrackTabs> externalTabs;
    };

    struct State {
        std::uint32_t groups = 0;
        bool groupsEditable = false;
        std::array<FlagValue, flagCount> flags;
        std::array<bool, 3> transitionSources{};
        std::string groupCaption;
        std::optional<std::size_t> activity;
    };

    struct Actions {
        std::function<void(std::uint32_t)> changeGroups;
        std::function<void(Flag, bool)> changeFlag;
        std::function<void(std::size_t)> changeActivity;
        std::function<void(std::size_t)> pageSelected;
        std::function<void(std::size_t, bool keepTabFocus)> externalTabSelected;
    };

    NativeTimedTrackProperties(Labels, Actions);
    ~NativeTimedTrackProperties() override;

    void update(State);
    void restorePage(std::size_t);
    void focusTrackFlag();
    bool snapshotChoices(const char* path) const;
    void* attach(void* windowContent) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
