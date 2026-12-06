#pragma once

#include "NativeToolbarChoice.h"

namespace desktop {

class NativeBookmarksToolbar {
public:
    static constexpr int contentWidth = 217;
    static int heightForWidth(int width);

    struct Actions {
        std::function<bool()> canRecall;
        std::function<void(int)> recall;
        std::function<void()> context, add, remove, removeAll;
    };
    NativeBookmarksToolbar();
    ~NativeBookmarksToolbar();

    void connect(Actions);
    void attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost);
    void setItems(std::vector<NativeToolbarChoice::Item>, int selected);
    void setSelected(int);
    int selected() const;
    std::string caption() const;
    void setControlState(bool canChoose, bool canAdd, bool canRemove, std::string choiceTooltip, std::string addTooltip);
    void showUpdateAction(std::string caption, bool enabled, std::function<void()>);
    void focusAdd();
    bool displayed() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
