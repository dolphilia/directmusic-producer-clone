#pragma once

#include "SequenceRaster.h"

#include <functional>
#include <memory>
#include <optional>

namespace desktop {

enum class AppKitModalCaption { custom, system, clientDrawn };

class AppKitModalWindow {
public:
    AppKitModalWindow();
    ~AppKitModalWindow();
    AppKitModalWindow(const AppKitModalWindow&) = delete;
    AppKitModalWindow& operator=(const AppKitModalWindow&) = delete;

    bool show(void* ownerView, const char* title, int width, int height,
        std::function<bool(void*)> attach, std::function<void()> detach, std::function<void(int)> complete,
        AppKitModalCaption caption = AppKitModalCaption::custom,
        std::optional<sequence::Rect> screenContentBounds = std::nullopt, bool allowsModalOwner = false);
    void finish(int result);
    void close();
    bool active() const;
    bool visible() const;
    sequence::Rect screenBounds() const;
    void showInformation(const char* title, const char* message, std::function<void()> closed);

private:
    struct Session;
    std::shared_ptr<Session> session_;
};

}
