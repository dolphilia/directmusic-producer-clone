#pragma once

#include "../appearance/AppKitPropertiesContent.h"
#include "NativeTimedPositionControls.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

class NativeSegmentTriggerProperties final : public AppKitPropertiesContent {
public:
    struct Source {
        std::string label, name;
        std::vector<std::string> motifs;
    };

    struct Values {
        bool motif = false, secondary = false, controlling = false;
        bool marker = false, afterPrepare = false, useAudioPath = false;
        int segment = 0, style = 0, motifChoice = 0;
        int boundary = 0, align = -1, invalidation = -1;
        NativeTimedPositionControls::Values positions;
    };

    struct Boundary {
        std::string caption;
        bool isDefault = false, aligned = false, queue = false;
    };

    struct Settings {
        std::array<std::string, 2> tabs, types, roles, timing, paths;
        std::array<std::string, 4> frames, alignment;
        std::array<std::string, 3> invalidation;
        std::string controlling, marker, alignMessage, defaultInvalidation;
        std::string segmentCaption, styleCaption, motifCaption, chooseStyle, noMotif;
        std::string performance, audioPath;
        NativeTimedPositionControls::Values positionLabels;
        std::vector<Source> segments, styles;
        std::vector<Boundary> boundaries;
        Values saved;
        bool enabled = false, editable = false;
    };

    using Commit = std::function<std::optional<NativeTimedPositionControls::Values>(const Values&)>;
    NativeSegmentTriggerProperties(Settings, int selectedPage, Commit);
    ~NativeSegmentTriggerProperties() override;

    int selectedPage() const;
    bool snapshotChoices(const char*) const;
    void* attach(void* windowContent) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
