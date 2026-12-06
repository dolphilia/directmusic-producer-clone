#pragma once

#include "../sequence/SequenceRaster.h"

#include <uicomponents/core.h>

#include <memory>
#include <optional>

namespace desktop {

class RetainedClassicCheckbox {
public:
    RetainedClassicCheckbox(sequence::Rect bounds, const char* caption, bool checked);
    bool available() const { return id_ != UIC_NONE; }
    void setBounds(sequence::Rect bounds);
    void setVisible(bool visible);
    std::optional<bool> toggle();
    bool paint(sequence::Painter&, float textHeight, bool enabled, bool pressed, bool focused) const;

private:
    std::unique_ptr<UicContext, decltype(&uic_destroy)> ui_{nullptr, uic_destroy};
    UicId id_ = UIC_NONE;
};

}
