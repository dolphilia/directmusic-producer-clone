#include <producer/formats/dls_conditions.h>
#include <optional>

namespace producer::formats::directmusic {
namespace {
enum class Op : std::uint16_t {
    bitAnd=1, bitOr, bitXor, add, subtract, multiply, divide, logicalAnd, logicalOr,
    less, lessEqual, greater, greaterEqual, equal, logicalNot, constant, query, querySupported
};

using Value = std::optional<std::uint32_t>;
Value binary(Op op, Value left, Value right) {
    if (op == Op::logicalAnd && (left == 0u || right == 0u)) return 0;
    if (op == Op::logicalOr && ((left && *left) || (right && *right))) return 1;
    if (!left || !right) return {};
    const auto a=*left, b=*right;
    switch (op) {
        case Op::bitAnd: return a & b;
        case Op::bitOr: return a | b;
        case Op::bitXor: return a ^ b;
        case Op::add: return a + b;
        case Op::subtract: return a - b;
        case Op::multiply: return a * b;
        case Op::divide: return a / b;
        case Op::logicalAnd: return a && b;
        case Op::logicalOr: return a || b;
        case Op::less: return a < b;
        case Op::lessEqual: return a <= b;
        case Op::greater: return a > b;
        case Op::greaterEqual: return a >= b;
        case Op::equal: return a == b;
        default: return {};
    }
}
}

DlsCondition evaluateDlsCondition(ByteView bytes, const DlsQueries& queries) {
    if (bytes.size() > 65536) return DlsCondition::unsupported;
    std::array<Value,256> stack{};
    std::size_t depth=0;
    while (!bytes.empty()) {
        if (bytes.size() < 2) return DlsCondition::invalid;
        const auto op=static_cast<Op>(read16(bytes,0));
        bytes=bytes.subspan(2);
        if (op >= Op::constant && op <= Op::querySupported) {
            const auto size=op == Op::constant ? 4u : 16u;
            if (bytes.size() < size) return DlsCondition::invalid;
            if (depth == stack.size()) return DlsCondition::unsupported;
            Value operand;
            if (op == Op::constant) operand=read32(bytes,0);
            else {
                const auto found=queries.find(readGuid(bytes,0));
                if (op == Op::querySupported) operand=found != queries.end();
                else if (found != queries.end()) operand=found->second;
            }
            stack[depth++]=operand;
            bytes=bytes.subspan(size);
        } else if (op == Op::logicalNot) {
            if (depth == 0) return DlsCondition::invalid;
            if (auto& value=stack[depth-1]; value) value=!*value;
        } else if (op >= Op::bitAnd && op <= Op::equal) {
            if (depth < 2) return DlsCondition::invalid;
            // CDL pops the left operand first, then the right operand.
            const auto left=stack[--depth];
            const auto right=stack[depth-1];
            if (op == Op::divide && right == 0u) return DlsCondition::invalid;
            stack[depth-1]=binary(op,left,right);
        } else return DlsCondition::unsupported;
    }
    if (depth != 1) return DlsCondition::invalid;
    if (!stack[0]) return DlsCondition::unsupported;
    return *stack[0] ? DlsCondition::match : DlsCondition::mismatch;
}

DlsCondition dlsCondition(const Chunk& owner, const DlsQueries& queries) {
    const Chunk* expression=nullptr;
    for (const auto& child:owner.children) if (child.id == "cdl ") {
        if (expression) return DlsCondition::invalid;
        expression=&child;
    }
    return expression ? evaluateDlsCondition(expression->data,queries) : DlsCondition::unconditional;
}

}
