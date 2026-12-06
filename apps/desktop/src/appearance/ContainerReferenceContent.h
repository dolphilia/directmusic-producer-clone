#pragma once

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {
class ContainerReferenceContent {
public:
    struct Labels {
        std::string title;
        std::array<std::string, 3> tabs;
        std::array<float, 3> tabTextHeights;
        std::string name, source, alias, membership, keep, cacheNote;
    };
    struct Value {
        std::string alias;
        bool keep;
    };
    using Finish = std::function<void(std::optional<Value>)>;

    ContainerReferenceContent(Labels, Value, bool readOnlyAlias, Finish);
    ~ContainerReferenceContent();
    static constexpr int width() { return 550; }
    static constexpr int height() { return 260; }
    bool attach(void*);
    void detach();
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}
