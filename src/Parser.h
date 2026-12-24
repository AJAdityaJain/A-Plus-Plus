#pragma once

#include "Lexer.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>


// Same order as LiteralValue below
enum class Type { Bool, Short, Int, Long, Float, Double, String, Unknown };
using LiteralValue = variant<bool, int16_t, int32_t, int64_t,
                                  float, double, string>;

struct Expr {
    enum class Kind { Literal, Size, Accessor, Reference, Call, Multi, Unary };
    const Kind kind;
    Type type = Type::Unknown;   // filled in by the semantic check

    Expr(Kind k) : kind(k) {}
    virtual ~Expr() = default;
};using ExprPtr = unique_ptr<Expr>;


struct LiteralExpr : Expr {
    LiteralValue value;
    LiteralExpr(LiteralValue v) : Expr(Kind::Literal), value(std::move(v)) {}
};
/*
struct VarExpr : Expr {
    string name;
    VarExpr(string n, unsigned l) : Expr(Kind::Var, l), name(std::move(n)) {}
};
*/
struct SizeExpr : Expr {
    AsmSize value;
    SizeExpr(AsmSize v) : Expr(Kind::Size), value(v) {}
};

/*struct ArrayExpr : Expr {
    vector<ExprPtr> values;
    AsmSize elementSize;
    ArrayExpr(vector<ExprPtr> v, AsmSize s, unsigned l)
        : Expr(Kind::Array, l), values(std::move(v)), elementSize(s) {}
};*/

struct AccessorExpr : Expr {
    ExprPtr accessed, index;
    AccessorExpr(ExprPtr a, ExprPtr i)
        : Expr(Kind::Accessor), accessed(std::move(a)), index(std::move(i)) {}
};

struct ReferenceExpr : Expr {
    unsigned value;
    ReferenceExpr(unsigned v) : Expr(Kind::Reference), value(v) {}
};

struct CallExpr : Expr {
    unsigned int name;
    vector<ExprPtr> args;
    CallExpr(unsigned int n, vector<ExprPtr> a)
        : Expr(Kind::Call), name(n), args(std::move(a)) {}
};

struct MultiExpr : Expr {
    MultipleOperatorType op;
    vector<ExprPtr> operands, invOperands;
    MultiExpr(MultipleOperatorType o, vector<ExprPtr> a, vector<ExprPtr> inv)
        : Expr(Kind::Multi), op(o), operands(std::move(a)), invOperands(std::move(inv)) {}
};

struct UnaryExpr : Expr {
    UnaryOperatorType op;
    ExprPtr right;
    UnaryExpr(UnaryOperatorType o, ExprPtr r)
        : Expr(Kind::Unary), op(o), right(std::move(r)) {}
};


/////////////////////////////////
struct Stmt {
    enum class Kind { Block, Expression, Assign, While, If, Interrupt, Func };
    const Kind kind;
    unsigned line;

    Stmt(Kind k, unsigned l) : kind(k), line(l) {}
    virtual ~Stmt() = default;
};
using StmtPtr = unique_ptr<Stmt>;

struct Block : Stmt {
    vector<StmtPtr> body;
    explicit Block(unsigned l) : Stmt(Kind::Block, l) {}
};
using BlockPtr = unique_ptr<Block>;

struct ExprStmt : Stmt {
    ExprPtr expr;
    ExprStmt(ExprPtr e, unsigned l) : Stmt(Kind::Expression, l), expr(std::move(e)) {}
};

struct AssignStmt : Stmt {
    unsigned int name;
    ExprPtr value;
    bool isConst;
    AssignStmt(unsigned int n, ExprPtr v, bool c, unsigned l)
        : Stmt(Kind::Assign, l), name((n)), value(std::move(v)), isConst(c) {}
};
struct WhileStmt : Stmt {
    ExprPtr condition;
    BlockPtr body;
    StmtPtr step;   // may be null

    WhileStmt(ExprPtr c, BlockPtr b, unsigned l, StmtPtr s = nullptr)
            : Stmt(Kind::While, l), condition(std::move(c)),
              body(std::move(b)), step(std::move(s)) {}
};
struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr thenBlock, elseBlock;   // elseBlock may be null
    IfStmt(ExprPtr c, StmtPtr t, StmtPtr e, unsigned l)
        : Stmt(Kind::If, l), condition(std::move(c)),
          thenBlock(std::move(t)), elseBlock(std::move(e)) {}
};

struct InterruptStmt : Stmt {
    TokenType type;
    ExprPtr value;   // may be null
    InterruptStmt(TokenType t, ExprPtr v, unsigned l)
        : Stmt(Kind::Interrupt, l), type(t), value(std::move(v)) {}
};

struct FuncStmt : Stmt {
    unsigned int name;
    int paramCount;
    BlockPtr body;
    AsmSize returns;
    FuncStmt(unsigned int n, BlockPtr b, AsmSize r, int p, unsigned l)
        : Stmt(Kind::Func, l), name(n), body(std::move(b)), returns(r), paramCount(p) {}
};
template <typename... T>
std::vector<ExprPtr> exprs(T&&... items) {
    std::vector<ExprPtr> v;
    v.reserve(sizeof...(items));
    (v.push_back(std::forward<T>(items)), ...);
    return v;
}
//       --------- Parser --------
ExprPtr evalExpr(const std::vector<Token>& tokens, size_t start, size_t end);
StmtPtr evalStatement(const std::vector<Token>& tokens, size_t start, size_t end);
vector<StmtPtr> evalStatements(const std::vector<Token>& tokens, size_t start, size_t end);

inline void checkDepth(TokenType tt, int& depth) {
    if (tt == BRACKET_OPEN || tt == CURLY_OPEN || tt == PARENTHESIS_OPEN) ++depth;
    else if (tt == BRACKET_CLOSE || tt == CURLY_CLOSE || tt == PARENTHESIS_CLOSE) --depth;
}