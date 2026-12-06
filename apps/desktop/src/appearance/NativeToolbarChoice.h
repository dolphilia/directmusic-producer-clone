#pragma once

#include "NativeAppKitWindow.h"

#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeToolbarChoice {
public:
    struct Item {
        int id;
        std::string caption;
    };
    using Key = NativeAppKitWindow::KeyStroke;
    NativeToolbarChoice(std::string title, std::string tooltip, std::function<void(int)> selected,
                       std::function<void(sequence::Rect)> redraw);
    ~NativeToolbarChoice();

    void place(void* host, sequence::Rect frame);
    void setPlaceholder(std::string);
    void setEnabled(bool);
    void setTooltip(std::string);
    void setCaptionHeights(float latin, float japanese);
    void setTextEntry(std::function<void(std::string)> submit, std::function<void(bool)> tab);
    void setUnhandledKey(std::function<bool(Key)>);
    void setModelControlledMenu(std::function<bool()> canChoose, std::function<void()> context);
    void setItems(std::vector<Item>, int selected);
    void setSelected(int);
    int selected() const;
    void dismiss();
    bool focus();
    void show();
    void showContextAction(std::string caption, bool enabled, std::function<void()>);
    bool displayed() const;
    std::string caption() const;
    void paint(sequence::Painter&) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
