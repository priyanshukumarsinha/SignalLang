#include "dce.h"
#include <algorithm>
#include <unordered_set>

using namespace std;

void DeadCodeEliminator::eliminate(vector<TacInst> &tac, const vector<string> &outputs) {
    unordered_set<string> needed(outputs.begin(), outputs.end());
    vector<TacInst> kept;

    for (auto it = tac.rbegin(); it != tac.rend(); ++it) {
        if (needed.count(it->dest) == 0) continue;
        // This step gives the value, so any earlier value of the same name is not needed.
        // Its own inputs are added after that, because of steps such as x = x + y
        needed.erase(it->dest);
        for (const string &name : it->reads()) needed.insert(name);
        kept.push_back(*it);
    }
    reverse(kept.begin(), kept.end());
    tac.swap(kept);
}
