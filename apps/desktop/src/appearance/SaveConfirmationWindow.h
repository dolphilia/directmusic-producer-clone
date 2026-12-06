#pragma once

#include <functional>
#include <memory>
#include <string>

namespace desktop {

enum class DocumentCloseChoice { cancel, save, saveAll, discard, discardAll };

class SaveConfirmationWindow {
public:
    SaveConfirmationWindow(std::string message, bool batch);
    ~SaveConfirmationWindow();
    bool show(void* ownerView, std::function<void(DocumentCloseChoice)> closed);
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
