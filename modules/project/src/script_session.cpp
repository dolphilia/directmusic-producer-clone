#include <producer/project/script_session.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <cmath>
#include <limits>
#include <span>
#include <set>
#include <utility>

namespace producer::project {
namespace {
std::atomic_uint64_t nextInstance{1};
constexpr std::size_t maxTokens=65536,maxLineTokens=256,maxNesting=32;
constexpr std::uint32_t isSecondary=1,atGrid=8,atBeat=16,atMeasure=32,atMarker=64,atImmediate=128,
    playIntro=4096,playEnd=16384,noCutoff=131072;
constexpr std::array constants{
    std::pair{"issecondary",isSecondary},std::pair{"atgrid",atGrid},std::pair{"atbeat",atBeat},
    std::pair{"atmeasure",atMeasure},std::pair{"atmarker",atMarker},std::pair{"atimmediate",atImmediate},std::pair{"playintro",playIntro},
    std::pair{"playend",playEnd},std::pair{"nocutoff",noCutoff}
};

std::string folded(std::string_view name) {
    std::string result(name);
    for(auto& c:result)if(c>='A'&&c<='Z')c=static_cast<char>(c+('a'-'A'));
    return result;
}
bool nameStart(char c) {
    return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_';
}
bool digit(char c){return c>='0'&&c<='9';}
enum class TokenKind { word,string,number,symbol };
struct Token {TokenKind kind;std::string text;std::size_t line,column;};
struct Line {
    std::size_t number;
    std::vector<Token> tokens;
};
using Lines=std::span<const Line>;

std::vector<Line> scan(std::string_view source) {
    if(source.starts_with("\xef\xbb\xbf"))source.remove_prefix(3);
    std::vector<Line> result;
    std::size_t count=0,number=1,lineStart=0;
    Line line{number,{}};
    const auto finish=[&]{
        if(!line.tokens.empty())result.push_back(std::move(line));
        line={number,{}};
    };
    for(std::size_t i=0;i<source.size();){
        const auto column=i-lineStart+1;
        const auto c=source[i++];
        if(c==' '||c=='\t')continue;
        if(c=='\r'||c=='\n'){
            if(c=='\r'&&i<source.size()&&source[i]=='\n')++i;
            ++number;
            lineStart=i;
            if(!line.tokens.empty()&&line.tokens.back().kind==TokenKind::word&&line.tokens.back().text=="_"){
                line.tokens.pop_back();
                continue;
            }
            finish();
            continue;
        }
        if(c==':'){finish();continue;}
        if(c=='\''){
            while(i<source.size()&&source[i]!='\r'&&source[i]!='\n')++i;
            continue;
        }
        if(++count>maxTokens||line.tokens.size()>=maxLineTokens)throw ScriptError(number,"Script token capacity exceeded");
        if(nameStart(c)){
            const auto start=i-1;
            while(i<source.size()&&(nameStart(source[i])||digit(source[i])))++i;
            auto name=std::string(source.substr(start,i-start));
            if(line.tokens.empty()&&folded(name)=="rem"){
                while(i<source.size()&&source[i]!='\r'&&source[i]!='\n')++i;
            }else line.tokens.push_back({TokenKind::word,std::move(name),number,column});
            continue;
        }
        if(c=='"'){
            std::string value;
            bool closed=false;
            while(i<source.size()&&source[i]!='\r'&&source[i]!='\n'){
                const auto ch=source[i++];
                if(ch=='"'){
                    if(i==source.size()||source[i]!='"'){closed=true;break;}
                    ++i;
                }
                value+=ch;
            }
            if(!closed)throw ScriptError(number,"Unterminated string");
            line.tokens.push_back({TokenKind::string,std::move(value),number,column});
            continue;
        }
        if(digit(c)){
            const auto start=i-1;
            while(i<source.size()&&digit(source[i]))++i;
            if(i<source.size()&&source[i]=='.'){
                ++i;
                while(i<source.size()&&digit(source[i]))++i;
            }
            line.tokens.push_back({TokenKind::number,std::string(source.substr(start,i-start)),number,column});
            continue;
        }
        std::string symbol(1,c);
        if(i<source.size()&&((c=='<'&&(source[i]=='='||source[i]=='>'))||(c=='>'&&source[i]=='=')))symbol+=source[i++];
        line.tokens.push_back({TokenKind::symbol,std::move(symbol),number,column});
    }
    finish();
    return result;
}
bool is(const Token& token,std::string_view word) {
    return token.kind!=TokenKind::string&&folded(token.text)==word;
}
bool starts(const Line& line,std::string_view first,std::string_view second={}) {
    return !line.tokens.empty()&&is(line.tokens[0],first)&&
        (second.empty()||(line.tokens.size()>1&&is(line.tokens[1],second)));
}
class Reader {
public:
    explicit Reader(const Line& line):line_(line){}
    std::size_t line() const noexcept {return line_.number;}
    bool done() const noexcept {return cursor_==line_.tokens.size();}
    bool at(std::string_view text) const {return !done()&&is(line_.tokens[cursor_],text);}
    bool take(std::string_view text) {if(!at(text))return false;++cursor_;return true;}
    void need(std::string_view text){if(!take(text))fail("Expected '"+std::string(text)+"'");}
    void finish(){if(!done())fail("Unsupported or unexpected syntax near '"+peek().text+"'");}
    [[noreturn]] void fail(const std::string& why) const {throw ScriptError(line(),why);}
    const Token& peek() const {if(done())fail("Unexpected end of statement");return line_.tokens[cursor_];}
    Token next(){auto token=peek();++cursor_;return token;}
    std::string name(){
        const auto token=next();
        if(token.kind!=TokenKind::word||!nameStart(token.text.front()))fail("Expected a name");
        return token.text;
    }
private:
    const Line& line_;
    std::size_t cursor_=0;
};

enum class ExprKind { literal,variable,unary,binary,isObject,isPlaying };
struct Expr {
    ExprKind kind;
    std::string name={};
    ScriptValue value={};
    std::vector<Expr> operands={};
};
int precedence(const Token& token) {
    if(token.kind==TokenKind::string)return 0;
    const auto op=folded(token.text);
    if(op=="or")return 1;
    if(op=="and")return 2;
    if(op=="="||op=="<>"||op=="<"||op==">"||op=="<="||op==">=")return 4;
    if(op=="&")return 5;
    if(op=="+"||op=="-")return 6;
    if(op=="*"||op=="/"||op=="mod")return 7;
    return 0;
}
Expr expression(Reader&,int=1,std::size_t=0);
Expr operand(Reader& reader,std::size_t depth) {
    if(depth>=maxNesting)reader.fail("Expression nesting limit exceeded");
    if(reader.done())throw ScriptSyntaxError(reader.line(),"Expected an expression");
    if(reader.take("(")){
        auto value=expression(reader,1,depth+1);
        if(reader.done())throw ScriptSyntaxError(reader.line(),"Expected ')'");
        reader.need(")");
        return value;
    }
    const auto token=reader.next();
    if(token.kind==TokenKind::string)return {ExprKind::literal,{},token.text};
    if(token.kind==TokenKind::number){
        // macOS 14's libc++ does not provide floating-point from_chars.
        const auto dot=token.text.find('.');
        const auto integral=std::string_view(token.text).substr(0,dot);
        std::uint64_t whole=0;
        const auto parsed=std::from_chars(integral.data(),integral.data()+integral.size(),whole);
        if(parsed.ec!=std::errc{}||whole>9007199254740991ULL)reader.fail("Numeric literal is out of range");
        double value=static_cast<double>(whole);
        if(dot!=std::string::npos){
            double place=.1;
            for(std::size_t i=dot+1;i<token.text.size();++i){value+=(token.text[i]-'0')*place;place*=.1;}
        }
        return {ExprKind::literal,{},value};
    }
    const auto name=folded(token.text);
    if(name=="+"||name=="-"||name=="not")
        return {ExprKind::unary,name,{}, {expression(reader,name=="not"?3:8,depth+1)}};
    if(token.kind!=TokenKind::word)reader.fail("Expected an expression");
    if(name=="true"||name=="false")return {ExprKind::literal,{},name=="true"};
    if(name=="empty")return {ExprKind::literal};
    if(name=="isobject"){
        reader.need("(");
        auto value=expression(reader,1,depth+1);
        reader.need(")");
        return {ExprKind::isObject,{},{},{std::move(value)}};
    }
    if(reader.take(".")){
        reader.need("isplaying");
        return {ExprKind::isPlaying,token.text};
    }
    return {ExprKind::variable,token.text};
}
Expr expression(Reader& reader,int level,std::size_t depth) {
    auto left=operand(reader,depth);
    while(!reader.done()){
        const auto power=precedence(reader.peek());
        if(power<level)break;
        const auto op=folded(reader.next().text);
        left={ExprKind::binary,op,{}, {std::move(left),expression(reader,power+1,depth+1)}};
    }
    return left;
}

enum class Dialect { vbScript, audioVBScript };
enum class Op { dim,constant,assign,trace,load,play,stop,call,branch,selectCase };
struct Statement {
    struct Case {
        std::size_t line;
        std::vector<Expr> matches;
        std::vector<Statement> body;
    };
    Op op;
    std::size_t line;
    std::string name={},target={};
    std::optional<Expr> value={};
    std::vector<Statement> yes={},no={};
    std::vector<Case> cases={};
};
std::optional<Expr> arguments(Reader& reader) {
    if(reader.done())return {};
    if(reader.take("(")){
        if(reader.take(")"))return {};
        auto value=expression(reader);
        if(reader.at(","))reader.fail("Additional Play/Stop arguments are outside the supported audition syntax");
        reader.need(")");
        return value;
    }
    auto value=expression(reader);
    if(reader.at(","))reader.fail("Additional Play/Stop arguments are outside the supported audition syntax");
    return value;
}
std::vector<Statement> simple(Reader& r) {
    const auto line=r.line();
    if(r.take("dim")){
        std::vector<Statement> out;
        do {out.push_back({Op::dim,line,r.name()});}while(r.take(","));
        r.finish();
        return out;
    }
    if(r.take("const")){
        std::vector<Statement> out;
        do {
            const auto name=r.name();r.need("=");
            out.push_back({Op::constant,line,name,{},expression(r)});
        }while(r.take(","));
        r.finish();
        return out;
    }
    const bool call=r.take("call"),set=!call&&r.take("set");
    if(!call&&!set)r.take("let");
    auto name=r.name();
    if(!set&&(folded(name)=="trace"||folded(name)=="performance")){
        if(folded(name)=="performance"){r.need(".");r.need("trace");}
        auto value=expression(r);
        r.finish();
        return {{Op::trace,line,{},{},std::move(value)}};
    }
    if(!call&&r.take("=")){
        if(!set){
            auto value=expression(r);
            r.finish();
            return {{Op::assign,line,std::move(name),{},std::move(value)}};
        }
        auto alias=r.name();
        r.need(".");
        r.need("play");
        auto flags=arguments(r);
        r.finish();
        return {{Op::play,line,std::move(alias),std::move(name),std::move(flags)}};
    }
    if(set)r.fail("Expected a PlayingSegment assignment using Set variable = alias.Play(...)");
    if(r.take(".")){
        const auto member=folded(r.name());
        if(member=="load"){
            if(r.take("("))r.need(")");
            r.finish();
            return {{Op::load,line,std::move(name)}};
        }
        if(member!="play"&&member!="stop")r.fail("Unsupported object method '"+member+"'");
        auto flags=arguments(r);
        r.finish();
        return {{member=="play"?Op::play:Op::stop,line,std::move(name),{},std::move(flags)}};
    }
    if(r.take("("))r.need(")");
    r.finish();
    return {{Op::call,line,std::move(name)}};
}
std::vector<Statement> compile(Lines lines,std::size_t& i,Dialect dialect,std::size_t depth=0);

Statement compileSelect(Reader& reader,Lines lines,std::size_t& i,Dialect dialect,std::size_t depth) {
    reader.need("select");
    reader.need("case");
    if(dialect==Dialect::audioVBScript){
        constexpr auto message="Select Case is not supported in AudioVBScript";
        if(reader.done())throw ScriptSyntaxError(reader.line(),message);
        const auto& token=reader.peek();
        throw ScriptSyntaxError(token.line,message,ScriptSourcePosition{token.line,token.column,token.text});
    }
    Statement selection{Op::selectCase,reader.line(),{},{},expression(reader)};
    reader.finish();
    while(i<lines.size()&&starts(lines[i],"case")){
        Reader clause(lines[i++]);
        clause.need("case");
        if(!selection.cases.empty()&&selection.cases.back().matches.empty())
            throw ScriptSyntaxError(clause.line(),"Case Else must be the last case");
        Statement::Case arm{clause.line(),{},{}};
        if(!clause.take("else")){
            do {arm.matches.push_back(expression(clause));}while(clause.take(","));
        }
        clause.finish();
        arm.body=compile(lines,i,dialect,depth+1);
        selection.cases.push_back(std::move(arm));
    }
    if(i==lines.size()||!starts(lines[i],"end","select"))
        throw ScriptSyntaxError(reader.line(),"Expected Case or End Select");
    Reader end(lines[i++]);
    end.need("end");
    end.need("select");
    end.finish();
    return selection;
}

Statement readIfCondition(Reader& reader) {
    Statement branch{Op::branch,reader.line(),{},{},expression(reader)};
    if(reader.done())throw ScriptSyntaxError(reader.line(),"Expected 'then'");
    reader.need("then");
    return branch;
}

std::vector<Statement> compile(Lines lines,std::size_t& i,Dialect dialect,std::size_t depth) {
    if(depth>=maxNesting)throw ScriptError(i<lines.size()?lines[i].number:0,"Statement nesting limit exceeded");
    std::vector<Statement> result;
    while(i<lines.size()){
        const auto& line=lines[i];
        if(starts(line,"else")||starts(line,"elseif")||starts(line,"end","if")||
            starts(line,"case")||starts(line,"end","select"))break;
        ++i;
        Reader reader(line);
        if(starts(line,"select","case")){
            result.push_back(compileSelect(reader,lines,i,dialect,depth));
            continue;
        }
        if(!reader.take("if")){
            auto statements=simple(reader);
            result.insert(result.end(),std::make_move_iterator(statements.begin()),std::make_move_iterator(statements.end()));
            continue;
        }
        auto branch=readIfCondition(reader);
        if(!reader.done())branch.yes=simple(reader);
        else {
            auto* clause=&branch;
            auto clauseDepth=depth+1;
            clause->yes=compile(lines,i,dialect,clauseDepth);
            while(i<lines.size()&&starts(lines[i],"elseif")){
                Reader other(lines[i++]);
                other.need("elseif");
                auto alternative=readIfCondition(other);
                other.finish();
                ++clauseDepth;
                alternative.yes=compile(lines,i,dialect,clauseDepth);
                clause->no.push_back(std::move(alternative));
                clause=&clause->no.back();
            }
            if(i<lines.size()&&starts(lines[i],"else")){
                Reader other(lines[i++]);other.need("else");other.finish();
                clause->no=compile(lines,i,dialect,clauseDepth);
            }
            if(i==lines.size())throw ScriptSyntaxError(line.number,"Missing End If");
            Reader end(lines[i++]);end.need("end");end.need("if");end.finish();
        }
        result.push_back(std::move(branch));
    }
    return result;
}
std::vector<Statement> compile(Lines lines,Dialect dialect) {
    std::size_t cursor=0;
    auto result=compile(lines,cursor,dialect);
    if(cursor!=lines.size())throw ScriptSyntaxError(lines[cursor].number,
        starts(lines[cursor],"case")||starts(lines[cursor],"end","select")?
            "Unexpected Case or End Select":"Unexpected Else or End If");
    return result;
}
struct Routine {std::vector<Statement> body;std::string issue;std::size_t errorLine=0;};
using RoutineMap=std::map<std::string,Routine>;
using Variables=std::map<std::string,ScriptVariable>;
struct Scope {Variables values;std::map<std::string,ScriptValue> constants;};
struct ProgramData {
    bool explicitNames=false;
    std::vector<Statement> global;
    Variables declaredVariables;
    std::vector<ScriptRoutine> routines;
    RoutineMap procedures;
};
void validateCalls(const std::vector<Statement>& statements,const RoutineMap& routines) {
    for(const auto& statement:statements){
        if(statement.op==Op::call&&!routines.contains(folded(statement.name)))
            throw ScriptError(statement.line,"Unknown routine or unsupported statement '"+statement.name+"'");
        validateCalls(statement.yes,routines);
        validateCalls(statement.no,routines);
        for(const auto& arm:statement.cases)validateCalls(arm.body,routines);
    }
}
ProgramData parse(const std::string& source,Dialect dialect) {
    ProgramData result;
    const auto lines=scan(source);
    std::vector<Line> globals;
    for(std::size_t i=0;i<lines.size();){
        const auto& line=lines[i++];
        Reader header(line);
        if(header.take("option")){
            header.need("explicit");header.finish();
            if(result.explicitNames||!globals.empty()||!result.routines.empty())header.fail("Option Explicit belongs at the start of the Script");
            result.explicitNames=true;
            continue;
        }
        if(!header.take("public"))header.take("private");
        if(!header.take("sub")){
            globals.push_back(line);
            continue;
        }
        const auto name=header.name(),key=folded(name);
        auto [procedure,inserted]=result.procedures.try_emplace(key);
        if(!inserted)header.fail("Duplicate routine '"+name+"'");
        try{
            if(header.take("("))header.need(")");
            header.finish();
        }catch(const ScriptError& e){
            procedure->second.issue=e.what();procedure->second.errorLine=e.line();
        }
        const auto begin=i;
        while(i<lines.size()&&!starts(lines[i],"end","sub")){
            if(starts(lines[i],"sub")||starts(lines[i],"public","sub")||starts(lines[i],"private","sub"))
                header.fail("Missing End Sub before the next routine");
            ++i;
        }
        if(i==lines.size())header.fail("Missing End Sub");
        Reader end(lines[i++]);end.need("end");end.need("sub");end.finish();
        bool syntaxError=false;
        std::optional<ScriptSourcePosition> syntaxPosition;
        if(procedure->second.issue.empty())try{
            procedure->second.body=compile(Lines(lines).subspan(begin,i-begin-1),dialect);
        }catch(const ScriptError& e){
            procedure->second.issue=e.what();procedure->second.errorLine=e.line();
            syntaxError=dynamic_cast<const ScriptSyntaxError*>(&e)!=nullptr;
            syntaxPosition=e.position();
        }
        result.routines.push_back({name,line.number,procedure->second.issue,syntaxError,std::move(syntaxPosition)});
    }
    result.global=compile(globals,dialect);
    for(const auto& statement:result.global)
        if(statement.op==Op::dim)
            result.declaredVariables.try_emplace(folded(statement.name),ScriptVariable{statement.name,{}});
    validateCalls(result.global,result.procedures);
    for(auto& routine:result.routines){
        auto& procedure=result.procedures.at(folded(routine.name));
        if(!procedure.issue.empty())continue;
        try{validateCalls(procedure.body,result.procedures);}
        catch(const ScriptError& e){procedure.issue=routine.issue=e.what();procedure.errorLine=e.line();}
    }
    return result;
}

double number(const ScriptValue& value,std::size_t line) {
    if(const auto* numeric=std::get_if<double>(&value))return *numeric;
    if(const auto* boolean=std::get_if<bool>(&value))return *boolean?-1:0;
    if(std::holds_alternative<std::monostate>(value))return 0;
    throw ScriptError(line,"Expected a number");
}
bool equal(const ScriptValue& a,const ScriptValue& b,std::size_t line) {
    if(std::holds_alternative<std::string>(a)||std::holds_alternative<std::string>(b))return a==b;
    return number(a,line)==number(b,line);
}
std::int32_t integer(const ScriptValue& value,std::size_t line) {
    const auto n=number(value,line);
    if(n<INT32_MIN||n>INT32_MAX||std::trunc(n)!=n)throw ScriptError(line,"Expected a signed 32-bit integer");
    return static_cast<std::int32_t>(n);
}
bool truth(const ScriptValue& value,std::size_t line) {return number(value,line)!=0;}
std::optional<ScriptValue> builtIn(std::string_view key) {
    for(const auto& [name,value]:constants)if(key==name)return ScriptValue(static_cast<double>(value));
    return {};
}
ScriptBoundary playbackBoundary(std::uint32_t flags,std::size_t line) {
    switch(flags&(atGrid|atBeat|atMeasure|atMarker|atImmediate)){
        case 0:case atImmediate:return ScriptBoundary::immediate;
        case atGrid:return ScriptBoundary::grid;
        case atBeat:return ScriptBoundary::beat;
        case atMeasure:return ScriptBoundary::measure;
        case atMarker:return ScriptBoundary::playMarker;
        default:throw ScriptError(line,"Choose one playback boundary");
    }
}
class Evaluation {
public:
    Evaluation(const ProgramData& program,Scope global,const ScriptSession::IsPlaying& active)
        :globals(std::move(global)),program_(program),active_(active){}
    Scope globals;
    std::vector<ScriptAction> actions;
    void runGlobal(){execute(program_.global,globals,0);}
    void invoke(std::string_view name,std::size_t line=0,std::size_t depth=0){
        if(depth>=maxNesting)throw ScriptError(line,"Routine nesting limit exceeded");
        const auto found=program_.procedures.find(folded(name));
        if(found==program_.procedures.end())throw ScriptError(line,"Unknown routine or unsupported statement '"+std::string(name)+"'");
        if(!found->second.issue.empty()){
            const auto prefix="Line "+std::to_string(found->second.errorLine)+": ";
            throw ScriptError(found->second.errorLine,found->second.issue.substr(prefix.size()));
        }
        Scope local;
        execute(found->second.body,local,depth+1);
    }
private:
    const ProgramData& program_;
    const ScriptSession::IsPlaying& active_;
    std::size_t steps_=0;

    std::optional<ScriptValue> find(std::string_view name,const Scope& local) const {
        const auto key=folded(name);
        if(const auto found=local.values.find(key);found!=local.values.end())return found->second.value;
        if(const auto found=local.constants.find(key);found!=local.constants.end())return found->second;
        if(const auto found=globals.values.find(key);found!=globals.values.end())return found->second.value;
        if(const auto found=globals.constants.find(key);found!=globals.constants.end())return found->second;
        return builtIn(key);
    }
    void assign(const std::string& name,ScriptValue value,Scope& local,std::size_t line){
        const auto key=folded(name);
        if(local.constants.contains(key)||globals.constants.contains(key)||builtIn(key))
            throw ScriptError(line,"Cannot assign to constant '"+name+"'");
        if(auto found=local.values.find(key);found!=local.values.end())found->second.value=std::move(value);
        else if(auto found=globals.values.find(key);found!=globals.values.end())found->second.value=std::move(value);
        else {
            if(program_.explicitNames)throw ScriptError(line,"Undeclared variable '"+name+"'");
            local.values.emplace(key,ScriptVariable{name,std::move(value)});
        }
    }
    ScriptValue variable(std::string_view name,const Scope& scope,std::size_t line) const {
        if(auto value=find(name,scope))return std::move(*value);
        throw ScriptError(line,"Unknown variable or constant '"+std::string(name)+"'");
    }
    bool playing(PlayingSegment instance) const {
        for(auto it=actions.rbegin();it!=actions.rend();++it){
            if(it->kind==ScriptActionKind::stop&&(it->instance==instance||
                (!it->instance.id&&folded(it->text)==folded(instance.alias))))return false;
            if(it->kind==ScriptActionKind::play&&it->instance==instance)
                return it->boundary==ScriptBoundary::immediate;
        }
        return active_&&active_(instance);
    }
    ScriptValue evaluate(const Expr& expr,const Scope& scope,std::size_t line) const {
        switch(expr.kind){
            case ExprKind::literal:return expr.value;
            case ExprKind::variable:return variable(expr.name,scope,line);
            case ExprKind::isPlaying:{
                const auto value=variable(expr.name,scope,line);
                const auto* instance=std::get_if<PlayingSegment>(&value);
                if(!instance)throw ScriptError(line,"IsPlaying requires a PlayingSegment");
                return playing(*instance);
            }
            case ExprKind::isObject:return std::holds_alternative<PlayingSegment>(evaluate(expr.operands[0],scope,line));
            case ExprKind::unary:{
                const auto a=evaluate(expr.operands[0],scope,line);
                if(expr.name=="not"){
                    if(const auto* flag=std::get_if<bool>(&a))return !*flag;
                    return static_cast<double>(~integer(a,line));
                }
                return (expr.name=="-"?-1:1)*number(a,line);
            }
            case ExprKind::binary:break;
        }
        const auto a=evaluate(expr.operands[0],scope,line);
        const auto b=evaluate(expr.operands[1],scope,line);
        const auto& op=expr.name;
        if(op=="&"||(op=="+"&&std::holds_alternative<std::string>(a)&&std::holds_alternative<std::string>(b))){
            auto text=scriptValueText(a)+scriptValueText(b);
            if(text.size()>65536)throw ScriptError(line,"Script string capacity exceeded");
            return text;
        }
        if(op=="and"||op=="or"){
            if(std::holds_alternative<bool>(a)&&std::holds_alternative<bool>(b))
                return op=="and"?(truth(a,line)&&truth(b,line)):(truth(a,line)||truth(b,line));
            const auto x=integer(a,line),y=integer(b,line);
            return static_cast<double>(op=="and"?x&y:x|y);
        }
        if(op=="=")return equal(a,b,line);
        if(op=="<>")return !equal(a,b,line);
        const auto x=number(a,line),y=number(b,line);
        if(op=="<")return x<y;
        if(op==">")return x>y;
        if(op=="<=")return x<=y;
        if(op==">=")return x>=y;
        if((op=="/"||op=="mod")&&y==0)throw ScriptError(line,"Division by zero");
        const auto n=op=="+"?x+y:op=="-"?x-y:op=="*"?x*y:op=="/"?x/y:std::fmod(x,y);
        if(!std::isfinite(n))throw ScriptError(line,"Numeric overflow");
        return n;
    }
    void addAction(ScriptAction action){
        if(actions.size()>=128)throw ScriptError(action.line,"Script action capacity exceeded");
        actions.push_back(std::move(action));
    }
    void step(std::size_t line){
        if(++steps_>8192)throw ScriptError(line,"Script instruction capacity exceeded");
    }
    void executeSelect(const Statement& statement,Scope& local,std::size_t depth){
        const auto value=evaluate(*statement.value,local,statement.line);
        for(const auto& arm:statement.cases){
            if(arm.matches.empty()||std::ranges::any_of(arm.matches,[&](const auto& match){
                step(arm.line);
                return equal(value,evaluate(match,local,arm.line),arm.line);
            })){
                execute(arm.body,local,depth);
                return;
            }
        }
    }
    void execute(const std::vector<Statement>& body,Scope& local,std::size_t depth){
        for(const auto& statement:body){
            const auto& [op,line,name,target,value,yes,no,cases]=statement;
            step(line);
            switch(op){
                case Op::dim:
                case Op::constant:{
                    const auto key=folded(name);
                    if(local.values.contains(key)||local.constants.contains(key)||builtIn(key))
                        throw ScriptError(line,"Name redefined '"+name+"'");
                    if(op==Op::dim)local.values.emplace(key,ScriptVariable{name,{}});
                    else local.constants.emplace(key,evaluate(*value,local,line));
                    break;
                }
                case Op::assign:assign(name,evaluate(*value,local,line),local,line);break;
                case Op::trace:{
                    const auto text=scriptValueText(evaluate(*value,local,line));
                    addAction({ScriptActionKind::trace,line,text,{}});
                    break;
                }
                case Op::load:addAction({ScriptActionKind::load,line,name,{}});break;
                case Op::play:{
                    const auto flags=value?static_cast<std::uint32_t>(integer(evaluate(*value,local,line),line)):0;
                    if(flags&~(isSecondary|atGrid|atBeat|atMeasure|atMarker|atImmediate|playIntro|playEnd|noCutoff))
                        throw ScriptError(line,"Unsupported Segment.Play flags");
                    if((flags&playIntro)&&(flags&isSecondary))
                        throw ScriptError(line,"PlayIntro requires a Primary Segment");
                    if((flags&playEnd)&&(flags&(isSecondary|playIntro)))
                        throw ScriptError(line,"PlayEnd requires a Primary Segment and cannot be combined with PlayIntro");
                    const PlayingSegment instance{nextInstance.fetch_add(1,std::memory_order_relaxed),name};
                    addAction({ScriptActionKind::play,line,name,instance,bool(flags&isSecondary),playbackBoundary(flags,line),
                        bool(flags&playIntro),bool(flags&noCutoff),bool(flags&playEnd)});
                    if(!target.empty())assign(target,instance,local,line);
                    break;
                }
                case Op::stop:{
                    const auto flags=value?integer(evaluate(*value,local,line),line):0;
                    if(flags!=0&&flags!=atImmediate)throw ScriptError(line,"Only immediate Script Stop is supported");
                    const auto targetValue=find(name,local);
                    const auto* instance=targetValue?std::get_if<PlayingSegment>(&*targetValue):nullptr;
                    if(targetValue&&!instance)throw ScriptError(line,"Stop requires a Segment alias or PlayingSegment");
                    addAction({ScriptActionKind::stop,line,instance?std::string{}:name,instance?*instance:PlayingSegment{}});
                    break;
                }
                case Op::call:invoke(name,line,depth);break;
                case Op::branch:execute(truth(evaluate(*value,local,line),line)?yes:no,local,depth);break;
                case Op::selectCase:executeSelect(statement,local,depth);break;
            }
        }
    }
};
}

struct ScriptSession::Program {ProgramData data;};
ScriptError::ScriptError(std::size_t line,const std::string& message,std::optional<ScriptSourcePosition> position)
    :std::runtime_error(line?"Line "+std::to_string(line)+": "+message:message),
    line_(line),position_(std::move(position)){}
std::string scriptValueText(const ScriptValue& value) {
    if(const auto* text=std::get_if<std::string>(&value))return *text;
    if(const auto* flag=std::get_if<bool>(&value))return *flag?"True":"False";
    if(const auto* instance=std::get_if<PlayingSegment>(&value))return "PlayingSegment "+std::to_string(instance->id);
    if(const auto* numeric=std::get_if<double>(&value)){
        std::array<char,64> buffer;
        const auto result=std::to_chars(buffer.data(),buffer.data()+buffer.size(),*numeric);
        if(result.ec==std::errc{})return std::string(buffer.data(),result.ptr);
    }
    return {};
}
ScriptSession::ScriptSession(const std::string& language,const std::string& source) {
    const auto dialect=folded(language);
    if(dialect!="vbscript"&&dialect!="audiovbscript")
        throw ScriptError(0,"Execution is available for the supported VBScript and AudioVBScript subset");
    program_=std::make_shared<const Program>(Program{
        parse(source,dialect=="vbscript"?Dialect::vbScript:Dialect::audioVBScript)});
}
const std::vector<ScriptRoutine>& ScriptSession::routines() const noexcept{return program_->data.routines;}
const std::map<std::string,ScriptVariable>& ScriptSession::declaredVariables() const noexcept {
    return program_->data.declaredVariables;
}
const ScriptRoutine* ScriptSession::firstSyntaxError() const noexcept {
    const auto& entries=routines();
    const auto error=std::ranges::find_if(entries,&ScriptRoutine::syntaxError);
    return error==entries.end()?nullptr:&*error;
}
void ScriptSession::reset() noexcept {
    constants_.clear();
    variables_.clear();
    initialized_=false;
}
bool ScriptSession::canAffectAudio(std::string_view routine) const {
    const auto& data=program_->data;
    std::set<std::string> visited;
    const auto check=[&](auto&& self,const std::vector<Statement>& body,std::size_t depth)->bool {
        if(depth>=maxNesting&&!body.empty())return true;
        for(const auto& statement:body){
            if(statement.op==Op::play||statement.op==Op::stop)return true;
            if(statement.op==Op::call){
                const auto key=folded(statement.name);
                const auto found=data.procedures.find(key);
                if(found==data.procedures.end()||!found->second.issue.empty())return true;
                if(visited.insert(key).second&&self(self,found->second.body,depth+1))return true;
            }
            if(self(self,statement.yes,depth+1)||self(self,statement.no,depth+1))return true;
            for(const auto& arm:statement.cases)if(self(self,arm.body,depth+1))return true;
        }
        return false;
    };
    const auto found=data.procedures.find(folded(routine));
    return found==data.procedures.end()||!found->second.issue.empty()||
        check(check,data.global,0)||check(check,found->second.body,0);
}
std::vector<ScriptAction> ScriptSession::initialize(const IsPlaying& active) {
    Evaluation evaluation(program_->data,{},active);
    evaluation.runGlobal();
    constants_=std::move(evaluation.globals.constants);
    variables_=std::move(evaluation.globals.values);
    initialized_=true;
    return std::move(evaluation.actions);
}
std::vector<ScriptAction> ScriptSession::call(std::string_view routine,const IsPlaying& active) {
    if(!initialized_)throw ScriptError(0,"Initialize the Script before calling a routine");
    Evaluation evaluation(program_->data,{variables_,constants_},active);
    evaluation.invoke(routine);
    variables_=std::move(evaluation.globals.values);
    return std::move(evaluation.actions);
}
void ScriptSession::setValue(std::string_view name,ScriptValue value) {
    if(!initialized_)throw ScriptError(0,"Initialize the Script before editing variables");
    const auto found=variables_.find(folded(name));
    if(found==variables_.end())throw ScriptError(0,"Unknown Script variable");
    if(const auto* number=std::get_if<double>(&value);number&&!std::isfinite(*number))
        throw ScriptError(0,"Enter a finite Script value");
    if(const auto* text=std::get_if<std::string>(&value);text&&text->size()>65536)
        throw ScriptError(0,"Script string capacity exceeded");
    found->second.value=std::move(value);
}
}
