#ifndef TAC_H
#define TAC_H

#include <iostream>
#include <string>
#include <vector>

enum class TACOp {
    LOAD_CONST, // dest = number
    ASSIGN,     // dest = arg1
    ADD, SUB, MUL, DIV // dest = arg1 op arg2
};

// An operand is a variable, a number, or a temporary name.
// Temporary names start with '$', which no variable can, so the two never mix.
inline bool isTemp(const std::string &operand) {
    return !operand.empty() && operand[0] == '$';
}
inline bool isNumber(const std::string &operand) {
    return !operand.empty() && (isdigit((unsigned char)operand[0]) || operand[0] == '.' || operand[0] == '-');
}

struct TacInst {
    TACOp op;
    std::string dest; // the name that is set
    std::string arg1; // first operand. The number itself for LOAD_CONST
    std::string arg2; // second operand, only for + - * /

    // the names, not numbers, that this step needs
    std::vector<std::string> reads() const {
        std::vector<std::string> names;
        if (!arg1.empty() && !isNumber(arg1)) names.push_back(arg1);
        if (!arg2.empty() && !isNumber(arg2)) names.push_back(arg2);
        return names;
    }
};

inline char opSymbol(TACOp op) {
    switch (op) {
        case TACOp::ADD: return '+';
        case TACOp::SUB: return '-';
        case TACOp::MUL: return '*';
        case TACOp::DIV: return '/';
        default: return '=';
    }
}

inline void printTacLine(const TacInst &i, std::ostream &out = std::cout) {
    out << i.dest << " = " << i.arg1;
    if (!i.arg2.empty()) out << " " << opSymbol(i.op) << " " << i.arg2;
    out << "\n";
}

#endif // TAC_H
