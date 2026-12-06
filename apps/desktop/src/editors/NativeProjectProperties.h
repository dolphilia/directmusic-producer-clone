#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <memory>
#include <string>

namespace desktop {

class NativeProjectProperties final : public AppKitPropertiesContent {
public:
    explicit NativeProjectProperties(std::array<std::string, 2> captions);
    ~NativeProjectProperties() override;

    void update(std::array<std::string, 2> values);
    void* attach(void* windowContent) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
