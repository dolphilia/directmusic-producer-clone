#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class NativeChordConnectionProperties final : public AppKitPropertiesContent {
public:
    enum Field { weight, minimum, maximum, fieldCount };
    using Values = std::array<std::optional<std::uint16_t>, fieldCount>;
    struct Labels {
        std::string tab, weight, length, hint, minimum, maximum;
    };
    using Edit = std::function<void(Field,const std::string&,int)>;

    NativeChordConnectionProperties(Labels, Edit);
    ~NativeChordConnectionProperties() override;
    void update(Values, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
