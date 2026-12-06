#pragma once

#include "../sequence/SequenceRaster.h"

#include <array>
#include <string>

namespace desktop {

class NativeMainStatus {
public:
    enum class Field { message, note, elapsed, offset, mix, count };
    static constexpr float fontHeight = 11;
    using Layout = std::array<sequence::Rect, static_cast<std::size_t>(Field::count)>;

    NativeMainStatus();
    ~NativeMainStatus();
    void attach(void* windowContent, sequence::Rect strip, Layout);
    void setCaption(Field, std::string);
    void setVisible(Field, bool);
    void setTooltip(std::string);
    const std::string& caption(Field) const;
    sequence::Rect frame(Field) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
