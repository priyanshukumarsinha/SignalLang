#include "errorHandlerTest.h"
#include "symbolTableTest.h"

int main() {
    ErrorHandlerTest errors;
    errors.runAll();
    SymbolTableTest symbols;
    symbols.runAll();
    return 0;
}
