#pragma once

#include "../sequence/SequenceRaster.h"

#include <producer/engine/renderer.h>
#include <producer/formats/project.h>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

struct SecondaryAuditionOptions {
    using Boundary = producer::formats::directmusic::BookmarkSecondary::Boundary;
    using CutOff = producer::formats::directmusic::BookmarkSecondary::CutOff;
    Boundary boundary = Boundary::saved;
    producer::engine::ValidStart validStart = producer::engine::ValidStart::boundary;
    bool marker = false;
    bool prepare = false;
    bool controlling = false;
    CutOff cutOff = CutOff::regenerate;
    std::optional<producer::engine::LaunchInvalidation> invalidation() const noexcept;
};

class SecondaryAuditionWindow {
public:
    using Translate = std::function<std::string(const char*)>;
    using Apply = std::function<void(SecondaryAuditionOptions)>;
    static constexpr int width = 446, height = 216;

    SecondaryAuditionWindow(SecondaryAuditionOptions, const Translate&);
    ~SecondaryAuditionWindow();
    bool show(void* owner, sequence::Rect screenBounds, Apply);
    bool active() const;
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
