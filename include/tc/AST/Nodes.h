#ifndef TC_AST_NODES_H
#define TC_AST_NODES_H

#include <memory>
#include <string>
#include <vector>

#include "tc/Lexer/Lexer.h"

namespace tc::ast {
class Node {
public:
  explicit Node(const char *loc = nullptr) : loc(loc) {}
  virtual ~Node() = default;

  const char *loc = nullptr;
};

class Stmt : public Node {
public:
  using Node::Node;
};

class Expr : public Node {
public:
  using Node::Node;
};

using StmtPtr = std::unique_ptr<Stmt>;
using ExprPtr = std::unique_ptr<Expr>;

class StmtSeq final : public Stmt {
public:
  using Stmt::Stmt;

  std::vector<StmtPtr> children;
};

class If final : public Stmt {
public:
  using Stmt::Stmt;

  ExprPtr cond;
  StmtPtr thenSeq;
  StmtPtr elseSeq;
};

class Repeat final : public Stmt {
public:
  using Stmt::Stmt;

  StmtPtr body;
  ExprPtr untilCond;
};

class Assign final : public Stmt {
public:
  using Stmt::Stmt;

  std::string name;
  ExprPtr value;
};

class Read final : public Stmt {
public:
  using Stmt::Stmt;

  std::string name;
};

class Write final : public Stmt {
public:
  using Stmt::Stmt;

  ExprPtr value;
};

class Op final : public Expr {
public:
  using Expr::Expr;

  tc::Token::TokenType op = tc::Token::PLUS;
  ExprPtr lhs;
  ExprPtr rhs;
};

class Const final : public Expr {
public:
  using Expr::Expr;

  int value = 0;
};

class Id final : public Expr {
public:
  using Expr::Expr;

  std::string name;
};
} // namespace tc::ast

#endif
