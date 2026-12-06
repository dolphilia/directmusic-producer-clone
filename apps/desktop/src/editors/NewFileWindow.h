#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NewFileWindow {
public:
    struct Labels {
        std::string title, types, name, typesLabel, nameLabel, defaults, cancel;
        float defaultsHeight = 11, cancelHeight = 11;
    };
    using NormalizeName = std::function<std::string(const std::string&)>;
    using Accept = std::function<void(std::vector<int> selected, std::string name, bool defaultNames)>;

    NewFileWindow(Labels, std::vector<std::string> types, NormalizeName);
    ~NewFileWindow();
    bool show(void* owner, sequence::Rect screenContentBounds, Accept);
    bool snapshot(const char* path) const;

    static constexpr int width = 237, height = 302;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
