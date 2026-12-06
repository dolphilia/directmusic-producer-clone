#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace desktop {

class AppKitSheetWindow {
public:
    AppKitSheetWindow();
    ~AppKitSheetWindow();
    AppKitSheetWindow(const AppKitSheetWindow&) = delete;
    AppKitSheetWindow& operator=(const AppKitSheetWindow&) = delete;

    bool show(void* ownerView, const char* title, int width, int height, bool focusContent,
              std::function<bool(void*)> attach, std::function<void()> detach, std::function<void(bool)> complete);
    bool active() const;
    bool acceptsInput() const;
    void finish(bool accepted);

private:
    struct Session;
    std::shared_ptr<Session> session_;
};

template<typename Content, typename Value>
class AppKitContentSheet {
public:
    using Finish = std::function<void(std::optional<Value>)>;

    template<typename... Arguments>
    bool show(void* ownerView, const char* title, bool focusContent, Finish finish, Arguments&&... arguments) {
        if (window_.active()) return false;
        auto result = std::make_shared<std::optional<Value>>();
        auto content = std::make_shared<Content>(std::forward<Arguments>(arguments)...,
            [this, result](std::optional<Value> entered) {
                if (!window_.acceptsInput()) return;
                *result = std::move(entered);
                window_.finish(result->has_value());
            });
        if (!window_.show(ownerView, title, content->width(), content->height(), focusContent,
            [content](void* anchor) { return content->attach(anchor); }, [content] { content->detach(); },
            [finish = std::move(finish), result](bool accepted) {
                if (finish) finish(accepted ? std::move(*result) : std::nullopt);
            })) return false;
        content_ = std::move(content);
        title_ = title;
        return true;
    }

    bool snapshot(const char* title, const char* path) const {
        return title_ == title && snapshot(path);
    }

    bool snapshot(const char* path) const {
        return window_.acceptsInput() && content_ && content_->snapshot(path);
    }

    bool snapshotChoices(const char* path) const {
        return window_.acceptsInput() && content_ && content_->snapshotChoices(path);
    }

private:
    std::shared_ptr<Content> content_;
    std::string title_;
    AppKitSheetWindow window_;
};

}
