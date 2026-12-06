#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <memory>
#include <string>

namespace desktop {

class NativeEmbeddedAudioPathProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        std::array<std::string, 2> tabs;
        std::array<std::string, 2> captions;
    };

    explicit NativeEmbeddedAudioPathProperties(Labels);
    ~NativeEmbeddedAudioPathProperties() override;
    void update(std::array<std::string, 2>, bool openOnFirstTab);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
