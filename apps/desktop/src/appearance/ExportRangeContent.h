#pragma once

#include "TextChoiceContent.h"

namespace desktop {

class ExportRangeContent {
public:
    static constexpr auto title = "Export Audio";
    static constexpr int width() { return 388; }
    int height() const { return content_.height(); }

    struct Range {
        std::string begin;
        std::string end;
        int sampleRate;
        bool splitHalion=false;
    };
    using Finish = std::function<void(std::optional<Range>)>;

    ExportRangeContent(std::string segmentLength, bool halionOutputs, Finish);
    bool attach(void* parent);
    void detach();
    bool snapshot(const char* path) const;

private:
    TextChoiceContent content_;
};

}
