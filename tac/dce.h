#ifndef DCE_H
#define DCE_H

#include "tac.h"
#include <string>
#include <vector>

/*
 * DeadCodeEliminator
 *  - Walks the steps from last to first, remembering which names are still needed.
 *  - A step stays only if the name it sets is needed later.
 *  - There are no jumps in the language, so one walk is enough.
 */
class DeadCodeEliminator {
public:
    // outputs: the variables whose last value is the result of the program
    static void eliminate(std::vector<TacInst> &tac, const std::vector<std::string> &outputs);
};

#endif // DCE_H
