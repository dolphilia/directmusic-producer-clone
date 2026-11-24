#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace producer::project {
struct PlayingSegment {
    std::uint64_t id=0;
    std::string alias={};
    bool operator==(const PlayingSegment&) const=default;
};
using ScriptValue=std::variant<std::monostate,double,bool,std::string,PlayingSegment>;
struct ScriptVariable {std::string name;ScriptValue value;};
struct ScriptSourcePosition {
    std::size_t line,column;
    std::string token;
};
struct ScriptRoutine {
    std::string name;
    std::size_t line;
    std::string issue;
    bool syntaxError=false;
    std::optional<ScriptSourcePosition> syntaxPosition={};
};
enum class ScriptActionKind { load,play,stop,trace };
enum class ScriptBoundary { immediate,grid,beat,measure,playMarker };
struct ScriptAction {
    ScriptActionKind kind;
    std::size_t line;
    std::string text;
    PlayingSegment instance;
    bool secondary=false;
    ScriptBoundary boundary=ScriptBoundary::immediate;
    bool intro=false;
    bool noCutoff=false;
    bool ending=false;
};
class ScriptError : public std::runtime_error {
public:
    ScriptError(std::size_t line,const std::string&,std::optional<ScriptSourcePosition> position={});
    std::size_t line() const noexcept {return line_;}
    const std::optional<ScriptSourcePosition>& position() const noexcept {return position_;}
private:
    std::size_t line_;
    std::optional<ScriptSourcePosition> position_;
};
class ScriptSyntaxError final : public ScriptError {
public:
    using ScriptError::ScriptError;
};

std::string scriptValueText(const ScriptValue&);

// Parse VBScript source into a bounded set of audition operations. Callers
// copy the session, validate and apply the returned actions, then adopt it.
class ScriptSession {
public:
    using IsPlaying=std::function<bool(PlayingSegment)>;
    ScriptSession(const std::string& language,const std::string& source);
    const std::vector<ScriptRoutine>& routines() const noexcept;
    const ScriptRoutine* firstSyntaxError() const noexcept;
    // Top-level Dim declarations are available without executing initialization.
    const std::map<std::string,ScriptVariable>& declaredVariables() const noexcept;
    const std::map<std::string,ScriptVariable>& variables() const noexcept {return variables_;}
    bool canAffectAudio(std::string_view routine) const;
    bool initialized() const noexcept {return initialized_;}
    void reset() noexcept;
    std::vector<ScriptAction> initialize(const IsPlaying& = {});
    std::vector<ScriptAction> call(std::string_view routine,const IsPlaying& = {});
    void setValue(std::string_view variable,ScriptValue);

private:
    struct Program;
    std::shared_ptr<const Program> program_;
    std::map<std::string,ScriptVariable> variables_;
    std::map<std::string,ScriptValue> constants_;
    bool initialized_=false;
};
}
