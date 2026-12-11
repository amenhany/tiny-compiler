#ifndef TC_PARSE_PARSER_H
#define TC_PARSE_PARSER_H

#include "tc/AST/Nodes.h"
#include "tc/Lexer/Lexer.h"
#include "tc/Support/SourceMgr.h"

#include <string>

namespace tc {
class Parser {
public:
  Parser(tc::Lexer &lexer, tc::SourceMgr &srcMgr);

  tc::ast::StmtPtr parseProgram();

private:
  bool check(tc::Token::TokenType type) const;
  bool match(tc::Token::TokenType type);
  bool expect(tc::Token::TokenType type, const char *what);
  void advance();
  void syntaxError(const std::string &message, const char *loc = nullptr);

  tc::ast::StmtPtr stmtSequence();
  tc::ast::StmtPtr statement();
  tc::ast::StmtPtr ifStmt();
  tc::ast::StmtPtr repeatStmt();
  tc::ast::StmtPtr assignStmt();
  tc::ast::StmtPtr readStmt();
  tc::ast::StmtPtr writeStmt();
  tc::ast::ExprPtr exp();
  tc::ast::ExprPtr simpleExp();
  tc::ast::ExprPtr term();
  tc::ast::ExprPtr factor();

  tc::Lexer &lexer_;
  tc::SourceMgr &srcMgr_;
  tc::Token curToken_;
};
} // namespace tc

#endif
