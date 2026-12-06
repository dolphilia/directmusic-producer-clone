#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeDocumentInfoProperties final : public AppKitPropertiesContent {
public:
    static constexpr std::size_t subject = 0, firstVersion = 3, information = 7, textFields = 8;

    struct Tab {
        std::string title;
        int width;
        bool operator==(const Tab&) const = default;
    };
    struct Labels {
        std::vector<Tab> tabs;
        std::size_t infoTab;
        bool arrowNavigation, editableGuid;
        std::array<std::string, textFields> fields;
        std::string version, editGuid, guid, file, scrollbar;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, textFields> text;
        std::string guid, file, notice;
        bool validVersion = true;
    };
    struct Actions {
        std::function<void(std::size_t, const std::string&)> edit;
        std::function<void()> editGuid;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativeDocumentInfoProperties(Labels, Actions);
    ~NativeDocumentInfoProperties() override;
    void update(State, bool reset);
    void focusFirst();
    void focusGuid();
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
