#pragma once

#include "../sequence/SequenceRaster.h"

#include <optional>
#include <string>

namespace desktop {

class ScriptSourceInput {
public:
    enum class Host { peer, nextToPeer };

    struct Actions {
        std::function<void()> changed;
        std::function<void()> blurred;
        std::function<void(bool redo)> changeHistory;
        std::function<bool(bool redo)> canChangeHistory;
        std::function<void()> submit;
        std::function<void()> cancel;
        std::function<bool(bool backwards)> tab;
    };

    struct Style {
        std::string title;
        bool wrap = false;
        std::string tooltip{};
        bool submitOnReturn = false;
    };

    explicit ScriptSourceInput(Actions);
    ScriptSourceInput(Actions, Style);
    ~ScriptSourceInput();
    ScriptSourceInput(const ScriptSourceInput&) = delete;
    ScriptSourceInput& operator=(const ScriptSourceInput&) = delete;

    bool attach(void* parent, sequence::Rect frame, std::optional<sequence::Rect> clip = std::nullopt,
                Host host = Host::nextToPeer);
    void detach();
    bool attached() const;
    void* accessibilityHandle() const { return editor; }
    bool focused() const;
    void focus();
    bool hasMarkedText() const;
    std::string text() const;
    void setText(const std::string&);
    void setEditable(bool);

private:
    void* scroll;
    void* editor;
    void* eventMonitor;
    void* clipView = nullptr;
};

}
