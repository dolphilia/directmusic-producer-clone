#pragma once

#include "NativeToolbarChoice.h"

#include <cstddef>
#include <span>

namespace desktop {

class NativeSecondaryToolbar {
public:
    enum class Activity { stopped, waiting, playing, stopping };
    struct Assignment {
        int selected;
        std::string missing;
    };
    struct Actions {
        std::function<void(std::size_t, int)> select;
        std::function<void(std::size_t, bool)> press;
        std::function<void(std::size_t)> options;
        std::function<void(int)> changeCount;
    };

    NativeSecondaryToolbar(int maximumRows, int shortcutRows, Actions);
    ~NativeSecondaryToolbar();
    void configure(std::string countTitle, std::string numberTitle, std::string segmentTitle, std::string clearTitle);
    void attach(void* host, sequence::Rect frame, sequence::Rect clip, bool floating);
    void setRowCount(int);
    int rowCount() const;
    int dockedWidth() const;
    int dockedHeight(int availableWidth) const;
    void setChoices(std::vector<NativeToolbarChoice::Item>, std::span<const Assignment>);
    void setActivity(std::size_t, Activity, bool canStart);
    std::string hoverStatus() const;
    bool displayed() const;
    void* nativeView() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
