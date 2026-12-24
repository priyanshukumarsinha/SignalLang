#include "optimizer.h"
#include "run.h"
#include <cmath>
#include <unordered_map>

using namespace std;

void Optimizer::useKnownValues(vector<TacInst> &tac) {
    // For a name: the number or the variable that holds the same value right now
    unordered_map<string, string> same;

    for (TacInst &i : tac) {
        for (string *operand : { &i.arg1, &i.arg2 }) {
            auto known = same.find(*operand);
            if (known != same.end()) *operand = known->second;
        }

        bool isMaths = !i.arg2.empty();
        if (isMaths && isNumber(i.arg1) && isNumber(i.arg2)) {
            double value = calculate(i.op, toNumber(i.arg1), toNumber(i.arg2));
            // Dividing by zero is left for the person to see when it runs
            if (isfinite(value)) i = { TACOp::LOAD_CONST, i.dest, toText(value), "" };
        } else if (!isMaths) {
            i.op = isNumber(i.arg1) ? TACOp::LOAD_CONST : TACOp::ASSIGN;
        }

        // i.dest changes now, so nothing is the same as its old value any more
        same.erase(i.dest);
        for (auto it = same.begin(); it != same.end();) {
            if (it->second == i.dest) it = same.erase(it);
            else ++it;
        }
        // Temporary names are used again and again, so they are never kept as an original
        if (i.arg2.empty() && i.arg1 != i.dest && !isTemp(i.arg1)) same[i.dest] = i.arg1;
    }
}

void Optimizer::joinCopies(vector<TacInst> &tac) {
    vector<TacInst> joined;
    for (const TacInst &i : tac) {
        // A temporary name is read exactly once, so if this is where it is read, it is not needed
        bool isCopyOfLast = i.op == TACOp::ASSIGN && isTemp(i.arg1) && !joined.empty() && joined.back().dest == i.arg1;
        if (isCopyOfLast) joined.back().dest = i.dest;
        else joined.push_back(i);
    }
    tac.swap(joined);
}
