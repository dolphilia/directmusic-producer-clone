#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeHelpContents final {
public:
    struct Topic {
        std::string id, parent, title;
    };

    struct Actions {
        std::function<void(const std::string&)> open;
        std::function<void(bool backwards)> focusBeyond;
        std::function<void()> close, print;
    };

    NativeHelpContents(bool japanese, std::vector<Topic>, Actions);
    ~NativeHelpContents();
    void attach(void* parent, sequence::Rect);
    void detach();
    void select(const std::string& id);
    void focus();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
