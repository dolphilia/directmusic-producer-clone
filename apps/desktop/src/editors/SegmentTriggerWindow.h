#pragma once

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class SegmentTriggerWindow {
public:
    struct Style {
        std::string label;
        std::vector<std::string> motifs;
    };

    struct Boundary {
        std::string label;
        bool aligned = false;
        bool usesTargetInvalidation = false;
        bool requiresPrimary = false;
    };

    struct Values {
        bool motif = false, secondary = false, controlling = false;
        int segmentId = 0, styleId = 0, motifId = 0;
        int boundaryId = 0, validStartId = 0, invalidationId = 0, audioPathId = 0;
        std::array<std::string, 5> positions;
    };

    struct Options {
        std::string title, issue;
        Values initial;
        std::vector<std::string> segments;
        std::vector<Style> styles;
        std::vector<Boundary> boundaries;
        std::vector<std::string> validStarts, invalidations;
    };

    using Translate = std::function<std::string(const char*)>;
    using Apply = std::function<void(Values)>;

    SegmentTriggerWindow(Options, const Translate&);
    ~SegmentTriggerWindow();
    bool show(void* owner, Apply);
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
