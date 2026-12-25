#pragma once

#include "Lexer.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#define logging

using LiteralValue = variant<bool, int16_t, int32_t, int64_t,
                                  float, double, string>;

struct Expr {
    enum class Kind { Literal, Size, Accessor, Reference, Call, Multi, Unary };
    const Kind kind;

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

#ifdef logging
inline string tokenToString(const Token& t) {
    return std::visit([](const auto& v) -> string {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, std::monostate>)
            return "";
        else if constexpr (std::is_same_v<T, string>)
            return "\"" + v + "\"";
        else if constexpr (std::is_same_v<T, AsmSize>)
            return "size" + std::to_string(v.sz);
        else
            return std::to_string(v);   // numbers, bools and your plain enums
    }, t.value);
}
#endif
/////////////////////////////////ordered
enum Rule { Block, Stop, Skip, Return, Const, While, If, Loop, Func, Assign, Expression};
//enum class Rule { Block, Stop, Skip, Return, Const, While, If, Loop, Func, Assign, Expr };
struct Stmt {
    Rule rule;
    unsigned line;
    map<string, Token> toks;
    map<string, ExprPtr> exprs;
    vector<unique_ptr<Stmt>> items;         // list entries
    map<string,unique_ptr<Stmt>> stmts;
#ifdef logging
    string to_string() const {
        string out = "(rule" + std::to_string(rule);
        for (const auto& [name, t] : toks)          out += " " + name + "=" + tokenToString(t);
        for (const auto& [name, e] : exprs)out += " " + name + "=" + e->to_string();
        for (const auto& [name, s] : stmts)out += " " + name + "=" + s->to_string();
        for (const auto& s : items) out += " " + s->to_string();
        return out + ")";
    }
#endif
    Stmt(unsigned l): rule(Rule::Block), line(l) {}
    virtual ~Stmt() = default;
};
using StmtPtr = unique_ptr<Stmt>;


//       -------- Parser --------
StmtPtr evalStatement(const std::vector<Token>& tokens, size_t start, size_t end);
vector<StmtPtr> evalStatements(const std::vector<Token>& tokens, size_t start, size_t end);