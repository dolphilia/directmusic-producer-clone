#pragma once

#include "AppKitPropertiesContent.h"
#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>

namespace desktop {

class PropertiesPlaceholder final : public AppKitPropertiesContent {
public:
    struct Style {
        float textHeight;
        std::uint32_t background;
        float top = 0, left = 0;
    };

    PropertiesPlaceholder(std::string caption, Style);
    ~PropertiesPlaceholder() override;

    void* attach(void* windowContent) override;
    void detach() override;
    std::function<void()> close;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
