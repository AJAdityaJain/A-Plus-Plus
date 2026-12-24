#pragma once

#include "Lexer.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#define logging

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

#ifdef logging
    virtual string to_string() = 0;
#endif
};using ExprPtr = unique_ptr<Expr>;


struct LiteralExpr : Expr {
    LiteralValue value;
    LiteralExpr(LiteralValue v) : Expr(Kind::Literal), value(std::move(v)) {}
#ifdef logging
    string to_string() override {
        string result = "LiteralExpr(";
        switch (value.index()) {
            case 0: result += std::to_string(get<bool>(value)); break;
            case 1: result += std::to_string(get<int16_t>(value)); break;
            case 2: result += std::to_string(get<int32_t>(value)); break;
            case 3: result += std::to_string(get<int64_t>(value)); break;
            case 4: result += std::to_string(get<float>(value)); break;
            case 5: result += std::to_string(get<double>(value)); break;
            case 6: result += "\"" + get<string>(value) + "\""; break;
            default: result += "Unknown";
        }
        result += ")";
        return result;
    }
#endif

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

#ifdef logging
    string to_string() override {
        return "type(sz=" + std::to_string(value.sz) + ", precision=" + std::to_string(value.precision) + ")";
    }
#endif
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

#ifdef logging
    string to_string() override {
        return "" + accessed->to_string() + "[" + index->to_string() + "]";
    }
#endif
};

struct ReferenceExpr : Expr {
    unsigned value;
    ReferenceExpr(unsigned v) : Expr(Kind::Reference), value(v) {}

#ifdef logging
    string to_string() override {
        return "(ref_v" + std::to_string(value) + ")";
    }
#endif
};

struct CallExpr : Expr {
    unsigned int name;
    vector<ExprPtr> args;
    CallExpr(unsigned int n, vector<ExprPtr> a)
        : Expr(Kind::Call), name(n), args(std::move(a)) {}
#ifdef logging
    string to_string() override {
        string result = "ref_v" + std::to_string(name) + "(";
        for(ExprPtr& arg : args){
            result += arg->to_string()+ ",";
        }
        result += ")";
        return result;
    }

#endif
};

struct MultiExpr : Expr {
    MultipleOperatorType op;
    vector<ExprPtr> operands, invOperands;
    MultiExpr(MultipleOperatorType o, vector<ExprPtr> a, vector<ExprPtr> inv)
        : Expr(Kind::Multi), op(o), operands(std::move(a)), invOperands(std::move(inv)) {}
#ifdef logging
    string to_string() override {
        string result = std::to_string(op) + ">>";
        for(ExprPtr& arg : operands){
            result += arg->to_string()+ ",";
        }
        result += "!";
        for(ExprPtr& arg : invOperands){
            result += arg->to_string()+ ",";
        }
        return result;
    }
#endif
};

struct UnaryExpr : Expr {
    UnaryOperatorType op;
    ExprPtr right;
    UnaryExpr(UnaryOperatorType o, ExprPtr r)
        : Expr(Kind::Unary), op(o), right(std::move(r)) {}

#ifdef logging
    string to_string() override {
        return std::to_string(op) + right->to_string();
    }

#endif
};


/////////////////////////////////
struct Stmt {
    enum class Kind { Block, Expression, Assign, While, If, Interrupt, Func };
    const Kind kind;
    unsigned line;

    Stmt(Kind k, unsigned l) : kind(k), line(l) {}
#ifdef logging
    virtual string to_string() = 0;
#endif
    virtual ~Stmt() = default;
};
using StmtPtr = unique_ptr<Stmt>;

struct Block : Stmt {
    vector<StmtPtr> body;
    explicit Block(unsigned l) : Stmt(Kind::Block, l) {}
#ifdef logging
    string to_string() override {
        string result = "{\n";
        for (const auto& stmt : body) {
            result += stmt->to_string() + "\n";
        }
        result += "}";
        return result;
    }
};
#endif
using BlockPtr = unique_ptr<Block>;

struct ExprStmt : Stmt {
    ExprPtr expr;
    ExprStmt(ExprPtr e, unsigned l) : Stmt(Kind::Expression, l), expr(std::move(e)) {}
#ifdef  logging
    string to_string() override{
        return expr->to_string();
    }
#endif
};

struct AssignStmt : Stmt {
    unsigned int name;
    ExprPtr value;
    bool isConst;
    AssignStmt(unsigned int n, ExprPtr v, bool c, unsigned l)
        : Stmt(Kind::Assign, l), name((n)), value(std::move(v)), isConst(c) {}

#ifdef logging
    string to_string() override{
        return "ref_v" + std::to_string(name) + "=" + value->to_string();
    }
#endif
};
struct WhileStmt : Stmt {
    ExprPtr condition;
    BlockPtr body;
    StmtPtr step;   // may be null

    WhileStmt(ExprPtr c, BlockPtr b, unsigned l, StmtPtr s = nullptr)
            : Stmt(Kind::While, l), condition(std::move(c)),
              body(std::move(b)), step(std::move(s)) {}
#ifdef logging
    string to_string() override{
        return "while " + condition->to_string() +"\n"+ body->to_string()+"\n" + (step?step->to_string():"");
    }
#endif
};
struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr thenBlock, elseBlock;   // elseBlock may be null
    IfStmt(ExprPtr c, StmtPtr t, StmtPtr e, unsigned l)
        : Stmt(Kind::If, l), condition(std::move(c)),
          thenBlock(std::move(t)), elseBlock(std::move(e)) {}
#ifdef logging
    string to_string() override{
        return "if " + condition->to_string() + "\n" + thenBlock->to_string() + (elseBlock? "else \n" + elseBlock->to_string():"");
    }
#endif
};

struct InterruptStmt : Stmt {
    TokenType type;
    ExprPtr value;   // may be null
    InterruptStmt(TokenType t, ExprPtr v, unsigned l)
        : Stmt(Kind::Interrupt, l), type(t), value(std::move(v)) {}

#ifdef logging
    string to_string() override{
        return std::to_string(type) + (value?value->to_string():"");
    }

#endif
};

struct FuncStmt : Stmt {
    unsigned int name;
    int paramCount;
    BlockPtr body;
    AsmSize returns;
    FuncStmt(unsigned int n, BlockPtr b, AsmSize r, int p, unsigned l)
        : Stmt(Kind::Func, l), name(n), body(std::move(b)), returns(r), paramCount(p) {}

#ifdef logging
    string to_string() override{
        return "ref_v"+std::to_string(name) + " r" + std::to_string(returns.sz) + "\n"+ body->to_string();
    }
#endif
};
template <typename... T>
std::vector<ExprPtr> exprs(T&&... items) {
    std::vector<ExprPtr> v;
    v.reserve(sizeof...(items));
    (v.push_back(std::forward<T>(items)), ...);
    return v;
}
//       -------- Parser --------

ExprPtr evalExpr(const std::vector<Token>& tokens, size_t start, size_t end);
StmtPtr evalStatement(const std::vector<Token>& tokens, size_t start, size_t end);
vector<StmtPtr> evalStatements(const std::vector<Token>& tokens, size_t start, size_t end);

inline void checkDepth(TokenType tt, int& depth) {
    if (tt == BRACKET_OPEN || tt == CURLY_OPEN || tt == PARENTHESIS_OPEN) ++depth;
    else if (tt == BRACKET_CLOSE || tt == CURLY_CLOSE || tt == PARENTHESIS_CLOSE) --depth;
}