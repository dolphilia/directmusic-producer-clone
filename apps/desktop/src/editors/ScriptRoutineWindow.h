#pragma once

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class ScriptRoutineWindow {
public:
    struct Script {
        std::string label;
        std::vector<std::string> routines;
    };

    using PositionFields = std::array<std::string, 5>;
    static constexpr int noneId = 1;
    static constexpr int firstScriptId = 2;

    struct Values {
        int scriptId;
        std::string routine;
        int delivery;
        PositionFields positions;
    };

    struct Options {
        Values initial;
        std::vector<Script> scripts;
        bool allowUnassigned;
        bool showNone;
        bool editable;
    };

    using Translate = std::function<std::string(const char*)>;
    using Apply = std::function<void(Values)>;

    ScriptRoutineWindow(Options, const Translate&);
    ~ScriptRoutineWindow();
    bool show(void* owner, Apply);
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
