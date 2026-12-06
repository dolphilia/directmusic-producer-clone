#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class TextEntryContent {
public:
    static constexpr int width() { return 350; }
    struct Layout {
        const char* title;
        std::string description;
        const char* fieldCaption;
        const char* acceptCaption;
        int acceptWidth;
        const char* failureStatus;
        const char* failureVariable;
        bool selectInitialText = false;
        std::string fieldTitle = "Name";
        std::size_t digitLimit = 0;
    };
    using Finish = std::function<void(std::optional<std::string>)>;

    TextEntryContent(Layout, std::string initialText, Finish);
    ~TextEntryContent();
    bool attach(void* parent);
    void detach();
    bool snapshot(const char* path) const;
    int height() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

class AppKitTextEntrySheet {
public:
    AppKitTextEntrySheet();
    ~AppKitTextEntrySheet();
    AppKitTextEntrySheet(const AppKitTextEntrySheet&) = delete;
    AppKitTextEntrySheet& operator=(const AppKitTextEntrySheet&) = delete;

    bool show(void* ownerView, TextEntryContent::Layout, std::string initialText, TextEntryContent::Finish);
    bool snapshot(const char* title, const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
