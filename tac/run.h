#ifndef RUN_H
#define RUN_H

#include "tac.h"
#include <map>
#include <string>
#include <vector>

double toNumber(const std::string &text);
// The shortest text that gives exactly the same number again
std::string toText(double value);
double calculate(TACOp op, double a, double b);

// Follows the steps, starting from the given values. Returns the value of every name at the end
std::map<std::string, double> runSteps(const std::vector<TacInst> &tac, std::map<std::string, double> values);

#endif // RUN_H
