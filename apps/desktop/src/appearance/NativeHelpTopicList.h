#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeHelpTopicList final {
public:
    struct Result { std::string title, reference; };
    struct Matches { std::vector<Result> topics; bool queryActive; };

    struct Actions {
        std::function<Matches(const std::string&)> match;
        std::function<void(const std::string&)> open;
        std::function<void(bool backwards)> focusBeyondList;
        std::function<void()> close, print;
    };

    NativeHelpTopicList(bool japanese, bool searchBody, Actions);
    ~NativeHelpTopicList();
    void attach(void* parent, sequence::Rect frame);
    void detach();
    void focusQuery();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
