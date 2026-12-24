#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "errorHandler/errorHandler.h"
#include "lexer/lexer.h"
#include "lexer/token.h"
#include "parser/parser.h"
#include "symbolTable/symbolTable.h"
#include "tac/dce.h"
#include "tac/optimizer.h"
#include "tac/run.h"
#include "tac/tacGen.h"

using namespace std;

// Converts enum TokenKind to readable string
static string tokenKindToString(TokenKind kind) {
    switch (kind) {
        case TokenKind::IDENT:       return "IDENT";
        case TokenKind::FLOAT_LIT:   return "FLOAT_LIT";
        case TokenKind::SEMICOLON:   return "SEMICOLON";
        case TokenKind::PLUS:        return "PLUS";
        case TokenKind::MINUS:       return "MINUS";
        case TokenKind::STAR:        return "STAR";
        case TokenKind::SLASH:       return "SLASH";
        case TokenKind::ASSIGN:      return "ASSIGN";
        case TokenKind::LPAREN:      return "LPAREN";
        case TokenKind::RPAREN:      return "RPAREN";
        case TokenKind::END_OF_FILE: return "EOF";
        default:                     return "UNKNOWN";
    }
}

static int usage(const char *program) {
    cerr << "Usage: " << program << " <file.signal>                       shows the steps before and after\n"
         << "       " << program << " <file.signal> --run a=1.5 b=2       also works out the outputs\n"
         << "       " << program << " <file.signal> --tokens              shows what the lexer sees\n"
         << "       " << program << " <file.signal> --symbols             shows the symbol table\n";
    return 1;
}

static void printTokens(const string &source) {
    Lexer lexer;
    cout << left << setw(12) << "TOKEN" << setw(20) << "LEXEME" << setw(8) << "LINE" << "COL\n";
    for (const Token &t : lexer.tokenize(source)) {
        if (t.kind == TokenKind::END_OF_FILE) break;
        cout << setw(12) << tokenKindToString(t.kind) << setw(20) << t.lexeme << setw(8) << t.line << t.column << "\n";
    }
}

// Variables that are read before anything is stored in them
static vector<string> findInputs(const vector<TacInst> &tac) {
    vector<string> inputs;
    set<string> known;
    for (const TacInst &i : tac) {
        for (const string &name : i.reads()) {
            if (!isTemp(name) && known.insert(name).second) inputs.push_back(name);
        }
        known.insert(i.dest);
    }
    return inputs;
}

// The results of a program are the variables whose names start with "output".
// Without any, every variable counts as a result, so nothing wanted is lost
static vector<string> findOutputs(const vector<TacInst> &tac, bool &isNamed) {
    vector<string> all, named;
    set<string> seen;
    for (const TacInst &i : tac) {
        if (isTemp(i.dest) || !seen.insert(i.dest).second) continue;
        all.push_back(i.dest);
        if (i.dest.compare(0, 6, "output") == 0) named.push_back(i.dest);
    }
    isNamed = !named.empty();
    return isNamed ? named : all;
}

static string join(const vector<string> &names) {
    string text;
    for (const string &name : names) text += (text.empty() ? "" : ", ") + name;
    return text.empty() ? "none" : text;
}

// Reads a=1.5 into values. Returns false if it is not in that form
static bool readValue(const string &text, map<string, double> &values) {
    size_t equals = text.find('=');
    if (equals == string::npos || equals == 0 || equals + 1 == text.size()) return false;
    size_t used = 0;
    double value;
    try { value = stod(text.substr(equals + 1), &used); }
    catch (const exception &) { return false; }
    if (equals + 1 + used != text.size()) return false;
    values[text.substr(0, equals)] = value;
    return true;
}

static int runProgram(const vector<TacInst> &before, const vector<TacInst> &after, const vector<string> &inputs,
                      const vector<string> &outputs, const map<string, double> &values) {
    for (const string &name : inputs) {
        if (values.count(name) == 0) {
            cerr << "ERROR: give a value for '" << name << "', for example " << name << "=1.5\n";
            return 1;
        }
    }
    for (const auto &v : values) {
        if (find(inputs.begin(), inputs.end(), v.first) == inputs.end()) {
            cerr << "ERROR: '" << v.first << "' is not an input of this program\n";
            return 1;
        }
    }
    map<string, double> first = runSteps(before, values), second = runSteps(after, values);
    cout << "\nResult\n";
    bool isSame = true;
    for (const string &name : outputs) {
        double a = first[name], b = second[name];
        isSame = isSame && (a == b || (isnan(a) && isnan(b)));
        cout << "  " << name << " = " << toText(b) << "\n";
    }
    cout << (isSame ? "  The steps before and after give the same result.\n" : "  WRONG: the steps before and after differ.\n");
    return isSame ? 0 : 2;
}

int main(int argc, char *argv[]) {
    if (argc < 2) return usage(argv[0]);
    string option = argc > 2 ? argv[2] : "";
    if (argc > 2 && option != "--run" && option != "--tokens" && option != "--symbols") return usage(argv[0]);
    map<string, double> values;
    for (int i = 3; i < argc; i++) {
        if (option != "--run" || !readValue(argv[i], values)) return usage(argv[0]);
    }

    ifstream file(argv[1]);
    if (!file) {
        cerr << "ERROR: could not open " << argv[1] << "\n";
        return 1;
    }
    stringstream buffer;
    buffer << file.rdbuf();
    string source = buffer.str();

    if (option == "--tokens") {
        printTokens(source);
        return 0;
    }

    // 1. Check the grammar and fill the symbol table
    ErrorHandler err;
    SymbolTable sym(&err);
    Lexer lexer(&sym, &err);
    lexer.setSource(source);
    if (!Parser(&lexer, &sym, &err).parse()) {
        for (const CompilerError &e : err.getAll()) cerr << "ERROR: line " << e.line << ":" << e.column << ", " << e.message << "\n";
        return 1;
    }
    if (option == "--symbols") {
        sym.dump();
        return 0;
    }

    // 2. Write the steps
    vector<TacInst> before;
    lexer.setSource(source);
    TACGenerator(&lexer, &sym, &err).generate(before);
    vector<string> inputs = findInputs(before);
    bool isNamed;
    vector<string> outputs = findOutputs(before, isNamed);

    // 3. Clean them up
    vector<TacInst> after = before;
    Optimizer::useKnownValues(after);
    DeadCodeEliminator::eliminate(after, outputs);
    Optimizer::joinCopies(after);

    cout << "Before: " << before.size() << " steps\n";
    TACGenerator::print(before);
    cout << "\nAfter: " << after.size() << " steps\n";
    TACGenerator::print(after);
    cout << "\nInputs: " << join(inputs) << "\nOutputs: " << join(outputs) << "\n";
    if (!isNamed && !outputs.empty()) {
        cout << "Note: no variable starts with \"output\", so every variable is kept as a result.\n";
    }
    if (isNamed) {
        for (const TacInst &i : before) {
            const SymbolEntry *entry = isTemp(i.dest) ? nullptr : sym.lookup(i.dest);
            bool isOutput = find(outputs.begin(), outputs.end(), i.dest) != outputs.end();
            if (entry != nullptr && !entry->is_used && !isOutput) {
                cout << "Warning: '" << i.dest << "' on line " << entry->decl_line << " is never used.\n";
                sym.markUsed(i.dest); // say it once
            }
        }
    }
    return option == "--run" ? runProgram(before, after, inputs, outputs, values) : 0;
}
