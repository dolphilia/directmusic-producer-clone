#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeHelpArticle final {
public:
    struct Row {
        std::string text;
        std::string rightColumn;
        std::string anchor;
        std::string target;
        float textSize;
        int gap;
        bool bold;
        bool table;
    };

    struct Actions {
        std::function<void(const std::string&)> open;
        std::function<void()> close;
        std::function<void()> print;
        std::function<void(bool backwards)> focusBeyondArticle;
    };

    NativeHelpArticle(bool japanese, Actions);
    ~NativeHelpArticle();

    void attach(void* parent, sequence::Rect frame, float textScale);
    void detach();
    void setTopic(std::string title, std::vector<Row>);
    void scrollTo(double);
    double scrollOffset() const;
    double anchorOffset(const std::string&) const;
    bool hasFocus() const;
    void focus();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
