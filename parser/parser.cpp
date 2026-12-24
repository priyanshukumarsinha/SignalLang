#include "parser.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>

using namespace std;

Parser::Parser(Lexer *lexer_, SymbolTable *sym_, ErrorHandler *err_)
    : lexer(lexer_), sym(sym_), err(err_), depth(0) {
    // initialize lookahead
    cur = lexer->getNextToken();
}

// consume one token and return the newly consumed token (old cur)
Token Parser::nextToken() {
    Token old = cur;
    cur = lexer->getNextToken();
    return old;
}

static string describe(const Token &t) {
    return t.kind == TokenKind::END_OF_FILE ? "the end of the file" : "'" + t.lexeme + "'";
}

void Parser::advance() {
    cur = lexer->getNextToken();
}

bool Parser::accept(TokenKind k) {
    if (cur.kind == k) {
        advance();
        return true;
    }
    return false;
}

bool Parser::expect(TokenKind k) {
    if (cur.kind == k) {
        advance();
        return true;
    }
    // report syntax error
    static const map<TokenKind, string> names = { {TokenKind::ASSIGN, "'='"}, {TokenKind::SEMICOLON, "';'"}, {TokenKind::RPAREN, "')'"} };
    syntaxError("expected " + names.at(k) + ", got " + describe(cur), cur);
    return false;
}

void Parser::syntaxError(const std::string &msg, const Token &t) {
    if (err) {
        // report with token position if available
        err->reportError(ErrorPhase::SYNTAX, msg, t.line, t.column);
    } else {
        cerr << "[Syntax] (line " << t.line << "," << t.column << "): " << msg << "\n";
    }
}

/* ---------------- parse entry ---------------- */
bool Parser::parse() {
    bool ok = true;
    // program := statement* EOF
    while (cur.kind != TokenKind::END_OF_FILE) {
        bool s = parseStatement();
        if (!s) {
            // on syntax error, attempt simple recovery: skip tokens until semicolon or EOF
            ok = false;
            while (cur.kind != TokenKind::SEMICOLON && cur.kind != TokenKind::END_OF_FILE) {
                advance();
            }
            if (cur.kind == TokenKind::SEMICOLON) advance(); // skip sentinel
            // continue parsing next statement
        }
    }
    return ok;
}

/* ---------------- statement ----------------
   statement := IDENT ASSIGN expression SEMICOLON
*/
bool Parser::parseStatement() {
    // require IDENT
    if (cur.kind != TokenKind::IDENT) {
        syntaxError("expected a variable name at the start of a statement, got " + describe(cur), cur);
        return false;
    }

    // store LHS name and position
    string lhsName = cur.lexeme;
    int lhsLine = cur.line;
    nextToken(); // consume IDENT

    // expect '='
    if (!expect(TokenKind::ASSIGN)) return false;

    // parse expression
    if (!parseExpression()) {
        return false;
    }

    // expect ';'
    if (!expect(TokenKind::SEMICOLON)) {
        // If semicolon missing, try to continue
        return false;
    }

    // Semantic handling: declare/define LHS variable if needed.
    // If symbol exists and was dummy -> update; else insert as variable (type float).
    SymbolEntry *entry = sym->lookup(lhsName);
    if (entry) {
        if (entry->is_dummy) {
            // update placeholder to concrete variable
            sym->updateEntry(lhsName, [lhsLine](SymbolEntry &e){
                e.kind = "variable";
                e.type = "float";
                e.is_dummy = false;
                e.decl_line = lhsLine;
            });
        } else {
            // already declared — okay
        }
    } else {
        // Insert new variable in current scope
        SymbolEntry e(lhsName, "variable", "float", sym->currentScope(), lhsLine);
        sym->insert(e);
    }

    return true;
}

/* ---------------- expression parsing ----------------
   expression := term ( (PLUS|MINUS) term )*
*/
bool Parser::parseExpression() {
    if (!parseTerm()) return false;
    while (cur.kind == TokenKind::PLUS || cur.kind == TokenKind::MINUS) {
        // consume operator
        advance();
        if (!parseTerm()) {
            return false;
        }
    }
    return true;
}

/* ---------------- term parsing ----------------
   term := factor ( (STAR|SLASH) factor )*
*/
bool Parser::parseTerm() {
    if (!parseFactor()) return false;
    while (cur.kind == TokenKind::STAR || cur.kind == TokenKind::SLASH) {
        advance();
        if (!parseFactor()) {
            return false;
        }
    }
    return true;
}

/* ---------------- factor parsing ----------------
   factor := IDENT | FLOAT_LIT | '-' factor | '(' expression ')'
*/
bool Parser::parseFactor() {
    if (cur.kind == TokenKind::IDENT) {
        // IDENT in expression -> mark used
        string name = cur.lexeme;
        sym->markUsed(name);
        // consume
        advance();
        return true;
    } else if (cur.kind == TokenKind::FLOAT_LIT) {
        // numeric literal
        if (!isfinite(strtod(cur.lexeme.c_str(), nullptr))) {
            syntaxError("this number is too large", cur);
            return false;
        }
        advance();
        return true;
    } else if (cur.kind == TokenKind::MINUS || cur.kind == TokenKind::LPAREN) {
        return parseNested(cur.kind == TokenKind::LPAREN);
    } else {
        syntaxError("expected a variable, a number or '(', got " + describe(cur), cur);
        return false;
    }
}

// Each bracket or minus sign calls the parser again, so a limit keeps
// thousands of them from using up the memory of the program
bool Parser::parseNested(bool isBracket) {
    if (depth >= 200) {
        syntaxError("too many brackets or minus signs inside each other", cur);
        return false;
    }
    depth++;
    advance();
    bool ok = isBracket ? parseExpression() && expect(TokenKind::RPAREN) : parseFactor();
    depth--;
    return ok;
}
