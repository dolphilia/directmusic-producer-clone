#pragma once

#include "../sequence/SequenceRaster.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeTimedPositionControls final {
public:
    using Values = std::array<std::string, 5>;
    enum class Layout { compact, lyric, band };

    struct Labels {
        Values captions, fields;
    };

    struct Actions {
        std::function<void()> commit;
        std::function<void(bool backwards)> leave;
        std::function<void(std::size_t, const std::string&, int)> commitField{};
    };

    NativeTimedPositionControls(Labels, Actions, bool alignBelongsOnStartBarStep, Layout = Layout::compact);
    ~NativeTimedPositionControls();

    void attach(void* windowContent, sequence::Rect);
    void detach();
    void update(Values, bool enabled);
    Values fields() const;
    void focusFirst();
    void focusLast();
    bool hasFocus() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
