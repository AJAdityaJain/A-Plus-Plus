//
// Created by Aditya on 23/12/26.
//

#pragma once
#include "Lexer.h"

#include <algorithm>
#include <sstream>
#include <unordered_map>

struct Symbol {
    unsigned offset;
    AsmSize size;
    int share;
    bool isConst = false;
    bool isHeaped = false;
};

struct LoopLabels { std::string stop, skip; };

// State for the function being generated
struct FuncContext {
    std::vector<std::unordered_map<std::string, Symbol>> scopes;
    std::vector<LoopLabels> loops;   // push on entering a loop, pop on leaving
    std::string returnLabel;
    std::stringstream body;
};

// Data labels for float, double and string literals
using DataLabels = std::unordered_map<const LiteralExpr*, unsigned>;

struct Register {
    const char* name;
    AsmSize size;
    bool isPreserved = true;
};

struct Pointer {
    std::string text;
    AsmSize size;

    Pointer(const std::string& address, AsmSize s) : size(s) {
        const char* prefix = "";
        switch (s.sz) {
            case 1:  prefix = "byte ";  break;
            case 2:  prefix = "word ";  break;
            case 4:  prefix = "dword "; break;
            case 8:  prefix = "qword "; break;
            case 16: prefix = s.precision == 1 ? "dword " : "qword "; break;
        }
        text = prefix + address;
    }
};

// A finished operand, ready to be written into the assembly
struct Operand {
    std::string text;
    AsmSize size{};
    CompilationTokenType type = COMPILETIME_NONE;

    Operand() = default;
    Operand(std::string t, AsmSize s, CompilationTokenType ty = COMPILETIME_NONE)
        : text(std::move(t)), size(s), type(ty) {}
    explicit Operand(const Pointer& p) : text(p.text), size(p.size), type(COMPILETIME_PTR) {}
    explicit Operand(const Register& r) : text(r.name), size(r.size), type(COMPILETIME_REGISTER) {}
};
