#include "tc/Parse/Parser.h"

#include <charconv>
#include <memory>
#include <string>
#include <utility>

namespace tc {
using tc::Token;
using tc::ast::ExprPtr;
using tc::ast::StmtPtr;

static std::string spellingOf(const Token &token) {
  return std::string(token.spelling.data(), token.spelling.size());
}

Parser::Parser(tc::Lexer &lexer, tc::SourceMgr &srcMgr)
    : lexer_(lexer), srcMgr_(srcMgr), curToken_(lexer_.getToken()) {}

bool Parser::check(Token::TokenType type) const {
  return curToken_.type == type;
}

bool Parser::match(Token::TokenType type) {
  if (!check(type))
    return false;
  advance();
  return true;
}

bool Parser::expect(Token::TokenType type, const char *what) {
  if (check(type)) {
    advance();
    return true;
  }

  std::string message = std::string("expected ") + what + ", got " +
                        Token::getTokenName(curToken_.type);
  syntaxError(message);
  return false;
}

void Parser::advance() { curToken_ = lexer_.getToken(); }

void Parser::syntaxError(const std::string &message, const char *loc) {
  const char *errorLoc = loc ? loc : curToken_.spelling.data();
  if (!check(Token::ERROR))
    srcMgr_.printMessage(errorLoc, "syntax error", message.c_str());
}

StmtPtr Parser::parseProgram() {
  StmtPtr root = stmtSequence();
  if (!root)
    return nullptr;

  if (!check(Token::ENDFILE)) {
    syntaxError("expected end of file");
    return nullptr;
  }
  return root;
}

StmtPtr Parser::stmtSequence() {
  auto seq = std::make_unique<tc::ast::StmtSeq>(curToken_.spelling.data());

  StmtPtr first = statement();
  if (!first)
    return nullptr;
  seq->children.push_back(std::move(first));

  while (check(Token::SEMI_COLON)) {
    match(Token::SEMI_COLON);
    StmtPtr next = statement();
    if (!next)
      return nullptr;
    seq->children.push_back(std::move(next));
  }
  return seq;
}

StmtPtr Parser::statement() {
  switch (curToken_.type) {
  case Token::IF:
    return ifStmt();
  case Token::REPEAT:
    return repeatStmt();
  case Token::ID:
    return assignStmt();
  case Token::READ:
    return readStmt();
  case Token::WRITE:
    return writeStmt();
  default:
    if (!check(Token::ERROR))
      syntaxError("unexpected token in statement");
    return nullptr;
  }
}

StmtPtr Parser::ifStmt() {
  const char *loc = curToken_.spelling.data();
  auto node = std::make_unique<tc::ast::If>(loc);
  match(Token::IF);

  ExprPtr cond = exp();
  if (!cond)
    return nullptr;
  node->cond = std::move(cond);

  if (!expect(Token::THEN, "then"))
    return nullptr;

  StmtPtr thenSeq = stmtSequence();
  if (!thenSeq)
    return nullptr;
  node->thenSeq = std::move(thenSeq);

  if (match(Token::ELSE)) {
    StmtPtr elseSeq = stmtSequence();
    if (!elseSeq)
      return nullptr;
    node->elseSeq = std::move(elseSeq);
  }

  if (!expect(Token::END, "end"))
    return nullptr;
  return node;
}

StmtPtr Parser::repeatStmt() {
  const char *loc = curToken_.spelling.data();
  auto node = std::make_unique<tc::ast::Repeat>(loc);
  match(Token::REPEAT);

  StmtPtr body = stmtSequence();
  if (!body)
    return nullptr;
  node->body = std::move(body);

  if (!expect(Token::UNTIL, "until"))
    return nullptr;

  ExprPtr untilCond = exp();
  if (!untilCond)
    return nullptr;
  node->untilCond = std::move(untilCond);
  return node;
}

StmtPtr Parser::assignStmt() {
  const char *loc = curToken_.spelling.data();
  auto node = std::make_unique<tc::ast::Assign>(loc);
  node->name = spellingOf(curToken_);

  if (!match(Token::ID))
    return nullptr;
  if (!expect(Token::ASSIGN, ":="))
    return nullptr;

  ExprPtr value = exp();
  if (!value)
    return nullptr;
  node->value = std::move(value);
  return node;
}

StmtPtr Parser::readStmt() {
  const char *loc = curToken_.spelling.data();
  match(Token::READ);

  auto node = std::make_unique<tc::ast::Read>(loc);
  if (check(Token::ID)) {
    node->name = spellingOf(curToken_);
    match(Token::ID);
  } else {
    syntaxError("expected identifier after read");
    return nullptr;
  }
  return node;
}

StmtPtr Parser::writeStmt() {
  const char *loc = curToken_.spelling.data();
  match(Token::WRITE);

  auto node = std::make_unique<tc::ast::Write>(loc);
  ExprPtr value = exp();
  if (!value)
    return nullptr;
  node->value = std::move(value);
  return node;
}

ExprPtr Parser::exp() {
  ExprPtr lhs = simpleExp();
  if (!lhs)
    return nullptr;

  if (check(Token::EQUAL) || check(Token::LESS_THAN)) {
    Token::TokenType op = curToken_.type;
    const char *loc = curToken_.spelling.data();
    match(op);

    ExprPtr rhs = simpleExp();
    if (!rhs)
      return nullptr;

    auto node = std::make_unique<tc::ast::Op>(loc);
    node->op = op;
    node->lhs = std::move(lhs);
    node->rhs = std::move(rhs);
    return node;
  }
  return lhs;
}

ExprPtr Parser::simpleExp() {
  ExprPtr left = term();
  if (!left)
    return nullptr;

  while (check(Token::PLUS) || check(Token::MINUS)) {
    Token::TokenType op = curToken_.type;
    const char *loc = curToken_.spelling.data();
    match(op);

    ExprPtr right = term();
    if (!right)
      return nullptr;

    auto node = std::make_unique<tc::ast::Op>(loc);
    node->op = op;
    node->lhs = std::move(left);
    node->rhs = std::move(right);
    left = std::move(node);
  }
  return left;
}

ExprPtr Parser::term() {
  ExprPtr left = factor();
  if (!left)
    return nullptr;

  while (check(Token::MULT) || check(Token::DIV)) {
    Token::TokenType op = curToken_.type;
    const char *loc = curToken_.spelling.data();
    match(op);

    ExprPtr right = factor();
    if (!right)
      return nullptr;

    auto node = std::make_unique<tc::ast::Op>(loc);
    node->op = op;
    node->lhs = std::move(left);
    node->rhs = std::move(right);
    left = std::move(node);
  }
  return left;
}

ExprPtr Parser::factor() {
  if (check(Token::NUM)) {
    const char *loc = curToken_.spelling.data();
    auto node = std::make_unique<tc::ast::Const>(loc);
    std::string text = spellingOf(curToken_);
    auto *first = text.data();
    auto *last = first + text.size();
    auto result = std::from_chars(first, last, node->value);
    if (result.ec != std::errc() || result.ptr != last) {
      syntaxError("invalid number", loc);
      return nullptr;
    }
    match(Token::NUM);
    return node;
  }

  if (check(Token::ID)) {
    const char *loc = curToken_.spelling.data();
    auto node = std::make_unique<tc::ast::Id>(loc);
    node->name = spellingOf(curToken_);
    match(Token::ID);
    return node;
  }

  if (check(Token::LEFT_PAREN)) {
    match(Token::LEFT_PAREN);
    ExprPtr inner = exp();
    if (!inner)
      return nullptr;
    if (!expect(Token::RIGHT_PAREN, ")"))
      return nullptr;
    return inner;
  }

  if (!check(Token::ERROR))
    syntaxError("expected number, identifier, or (");
  return nullptr;
}
} // namespace tc
