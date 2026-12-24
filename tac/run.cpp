#include "run.h"
#include <cstdio>
#include <cstdlib>

using namespace std;

double toNumber(const string &text) {
    return strtod(text.c_str(), nullptr);
}

string toText(double value) {
    char text[40];
    for (int digits = 1; digits <= 17; digits++) {
        snprintf(text, sizeof(text), "%.*g", digits, value);
        if (toNumber(text) == value) break;
    }
    return text;
}

double calculate(TACOp op, double a, double b) {
    switch (op) {
        case TACOp::ADD: return a + b;
        case TACOp::SUB: return a - b;
        case TACOp::MUL: return a * b;
        case TACOp::DIV: return a / b;
        default: return a;
    }
}

map<string, double> runSteps(const vector<TacInst> &tac, map<string, double> values) {
    auto valueOf = [&](const string &operand) { return isNumber(operand) ? toNumber(operand) : values[operand]; };
    for (const TacInst &i : tac) {
        double a = valueOf(i.arg1);
        values[i.dest] = i.arg2.empty() ? a : calculate(i.op, a, valueOf(i.arg2));
    }
    return values;
}
