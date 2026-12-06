#pragma once

#include "../sequence/SequenceRaster.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeDlsAuditionControls {
public:
    enum class Action { add, remove, edit };
    struct Actions {
        std::function<void(int)> select;
        std::function<void(Action)> edit;
    };

    NativeDlsAuditionControls(std::string caption, std::string help,
        std::array<std::string, 3> buttonTitles, std::array<std::string, 3> buttonHelp, Actions);
    ~NativeDlsAuditionControls();

    void attach(void* host, sequence::Rect, sequence::Rect clip, bool insideHost);
    void detach();
    void setChoices(std::vector<std::string>, int selected);
    void setSelected(int);
    void focus(Action) const;
    void* profileOwnerView() const;
    bool displayed() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
