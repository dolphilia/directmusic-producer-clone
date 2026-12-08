#pragma once

#include "HalionReferenceAudit.h"

#include <functional>

namespace desktop {
class HalionReferenceWindow {
public:
    HalionReferenceWindow();
    ~HalionReferenceWindow();
    bool show(void* owner,const std::string& title,HalionReferenceAudit,
        std::function<bool()> canApply,std::function<void(std::size_t)> changed);
    bool active() const;
private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
