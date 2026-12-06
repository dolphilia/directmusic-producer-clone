#pragma once

#include "TextChoiceContent.h"

namespace desktop {

class ExportRangeContent {
public:
    static constexpr auto title = "Export Audio";
    static constexpr int width() { return 388; }
    static constexpr int height() { return 299; }

    struct Range {
        std::string begin;
        std::string end;
        int sampleRate;
    };
    using Finish = std::function<void(std::optional<Range>)>;

    ExportRangeContent(std::string segmentLength, Finish);
    bool attach(void* parent);
    void detach();
    bool snapshot(const char* path) const;

private:
    TextChoiceContent content_;
};

}
