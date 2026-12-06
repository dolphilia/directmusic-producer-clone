#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeScriptProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        std::array<std::string, 2> tabs, flags, info;
        std::string name, language;
    };
    struct State {
        std::string name, language, guid, file;
        std::array<bool, 2> flags{};
    };
    struct Actions {
        std::function<void(const std::string&)> rename, changeLanguage;
        std::function<void(std::size_t, bool)> changeFlag;
    };

    NativeScriptProperties(Labels, Actions);
    ~NativeScriptProperties() override;
    void update(State, bool reset);
    bool snapshotLanguage(const char*) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
