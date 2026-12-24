#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "tac.h"
#include <string>
#include <vector>

/*
 * Optimizer
 *  - Works out maths on known numbers early:       2.0 * 3.0      becomes 6
 *  - Uses the original instead of a copy:          y = x; z = y   becomes z = x
 *  - Puts a result straight into its variable:     $0 = a + b; x = $0   becomes x = a + b
 *  The result of the program must stay exactly the same. The tests check this.
 */
class Optimizer {
public:
    static void useKnownValues(std::vector<TacInst> &tac);
    static void joinCopies(std::vector<TacInst> &tac);
};

#endif // OPTIMIZER_H
