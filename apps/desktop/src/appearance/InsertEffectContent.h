#pragma once

#include "ClassicChoicePopup.h"

namespace desktop {

class InsertEffectContent {
public:
    struct Entry {
        ClassicPopupItem item;
        std::string defaultName;
    };

    struct Choice {
        int id;
        std::string name;
    };

    using Finish = std::function<void(std::optional<Choice>)>;
    static constexpr auto title = "Insert New Effect";
    static constexpr int width() { return 282; }
    static constexpr int height() { return 178; }

    InsertEffectContent(std::vector<Entry>, int selectedId, Finish);
    ~InsertEffectContent();
    bool attach(void* parent);
    void detach();
    bool snapshot(const char* path) const;
    bool snapshotChoices(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

}
