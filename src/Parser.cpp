#include "Parser.h"


static ExprPtr evalBinary(const std::vector<Token>& tokens, size_t& pos, size_t end, int min_prec);

inline static void checkDepth(TokenType tt, int& depth) {
    if (tt == BRACKET_OPEN || tt == CURLY_OPEN || tt == PARENTHESIS_OPEN) ++depth;
    else if (tt == BRACKET_CLOSE || tt == CURLY_CLOSE || tt == PARENTHESIS_CLOSE) --depth;
}
inline static MultipleOperatorType groupOf(MultipleOperatorType op) {
    if (op == MINUS) return PLUS;
    if (op == DIVIDE) return MULTIPLY;
    return op;
}
inline static bool is(const std::vector<Token>& tokens, size_t pos, size_t end, TokenType type) {
    return pos < end && tokens[pos].type == type;
}
inline static bool hasOtherThan(const std::vector<Token>& tokens, size_t pos, size_t end, TokenType type) {
    return pos < end && tokens[pos].type != type;
}inline static void expect(const std::vector<Token>& tokens, size_t& pos, size_t end, TokenType type) {
    if (!is(tokens, pos, end, type))
        throw runtime_error("Unexpected or missing token on line " + to_string(tokens[pos < end ? pos : end - 1].line));
    ++pos;
}

struct Part {
    enum Kind { WORD, TAKE, EXPR, STMT, LIST, OPT, BODY } kind;
    string name{};
    TokenType type = LINE_END;
    vector<Part> sub{};
};

Part word(TokenType t)            { return {Part::WORD, "", t}; }
Part take(string n, TokenType t)  { return {Part::TAKE, n, t}; }
Part expr(string n)               { return {Part::EXPR, n}; }
Part stmt(string n, TokenType stop = LINE_END) { return {Part::STMT, n, stop}; }
Part many(TokenType closer, vector<Part> s)    { return {Part::LIST, "", closer, s}; }
Part opt(vector<Part> s)          { return {Part::OPT, "", LINE_END, s}; }
Part body() { return {Part::BODY}; }

bool match(const vector<Part>& parts, const vector<Token>& tokens, size_t& pos, size_t end, Stmt& f)
{
    for (const Part& p : parts) {
        switch (p.kind) {
            case Part::WORD:
            case Part::TAKE:
                if (!is(tokens, pos, end, p.type)) return false;
                if (p.kind == Part::TAKE) f.toks.emplace(p.name, tokens[pos]);
                ++pos;
                break;
            case Part::EXPR:
                if (pos >= end) return false;
                f.exprs[p.name] = evalBinary(tokens, pos, end, 0);
                break;
            case Part::STMT: {
                size_t stop = pos;
                int depth = 0;
                for (; stop < end; ++stop) {
                    if (depth == 0 && p.type != LINE_END && tokens[stop].type == p.type) break;
                    checkDepth(tokens[stop].type, depth);
                }
                f.stmts[p.name] = evalStatement(tokens, pos, stop);
                pos = stop;
                break;
            }
            case Part::LIST:
                while (hasOtherThan(tokens, pos, end, p.type)) {
                    auto item = make_unique<Stmt>(tokens[pos].line);
                    if (!match(p.sub, tokens, pos, end, *item)) return false;
                    f.items.push_back(std::move(item));
                    if (!is(tokens, pos, end, COMMA)) break;
                    ++pos;
                }
                break;
            case Part::OPT: {
                const Part& first = p.sub[0];
                if (first.kind == Part::EXPR ? pos < end : is(tokens, pos, end, first.type))
                    if (!match(p.sub, tokens, pos, end, f)) return false;
                break;
            }
            case Part::BODY: {
                size_t stop = pos;
                int depth = 0;
                for (; stop < end; ++stop) {
                    checkDepth(tokens[stop].type, depth);
                    if (depth < 0) break;   // found closing '}'
                }
                f.items = evalStatements(tokens, pos, stop);
                pos = stop;
                break;
            }
        }
    }
    return true;
}

static const map<Rule,vector<Part>> rules = {
        {Stop,   {word(STOP)}},
        {Skip,   {word(SKIP)}},
        {Return, {word(RETURN), opt({expr("value")})}},
        {Const,  {word(ATR), take("name", ID), take("op", ASSIGN), expr("value")}},
        {While,  {word(WHILE), expr("cond"), stmt("body")}},
        {If,     {word(IF), expr("cond"), opt({word(COLON)}), stmt("then", ELSE),
                                                                                             opt({word(ELSE), stmt("else")})}},
        {Loop,   {word(LOOP), expr("from"), word(COLON), opt({take("inclusive", ASSIGN)}), expr("to"),
                                                                                                                      opt({word(COLON), expr("step")}), word(WITH), take("iter", ID), stmt("body")}},
        {Func,   {word(FUNC), take("name", ID), word(PARENTHESIS_OPEN),
                                                                     many(PARENTHESIS_CLOSE, {take("type", SIZE_T), take("name", ID)}),
                                                                                             word(PARENTHESIS_CLOSE), opt({word(COLON), take("returns", SIZE_T)}),
                                                                                                                                                        stmt("body")}},
        {Assign, {expr("target"), take("op", ASSIGN), expr("value")}},
        {Expression,   {expr("value")}},
        {Block, {word(CURLY_OPEN), body(), word(CURLY_CLOSE)}}
};
static ExprPtr evalPrimary(const std::vector<Token>& tokens, size_t& pos, size_t end) {
    if (pos >= end) throw runtime_error("Illegal expression found");
    const Token& t0 = tokens[pos++];
    const unsigned int l = t0.line;

    switch (t0.type) {
        case SHORT: return make_unique<LiteralExpr>(get<short>(t0.value));
        case INT: return make_unique<LiteralExpr>(get<int>(t0.value));
        case FLOAT: return make_unique<LiteralExpr>(get<float>(t0.value));
        case DOUBLE: return make_unique<LiteralExpr>(get<double>(t0.value));
        case BOOL: return make_unique<LiteralExpr>(get<bool>(t0.value));
        case STRING: return make_unique<LiteralExpr>(get<string>(t0.value));
        case SIZE_T: return make_unique<SizeExpr>(get<AsmSize>(t0.value));
        case ID: {
            const unsigned int id = get<unsigned int>(t0.value);
            if (!is(tokens, pos, end, PARENTHESIS_OPEN)) return make_unique<ReferenceExpr>(id);
            ++pos;
            auto args = vector<ExprPtr>();
            while (!is(tokens, pos, end, PARENTHESIS_CLOSE)) {
                args.push_back(evalBinary(tokens, pos, end, 0));
                if (!is(tokens, pos, end, COMMA)) break;
                ++pos;
            }
            expect(tokens, pos, end, PARENTHESIS_CLOSE);
            return make_unique<CallExpr>(id, std::move(args));
        }
        case PARENTHESIS_OPEN: {
            ExprPtr inner = evalBinary(tokens, pos, end, 0);
            expect(tokens, pos, end, PARENTHESIS_CLOSE);
            return inner;
        }
        default: throw runtime_error("Illegal expression found on line " + to_string(l));
    }
}
static ExprPtr evalUnary(const std::vector<Token>& tokens, size_t& pos, size_t end) {
    if (is(tokens, pos, end, OPERATOR)) {
        UnaryOperatorType uop = get<UnaryOperatorType>(tokens[pos++].value);
        ExprPtr right = evalUnary(tokens, pos, end);
        if (uop == POSITIVE) return right;
        return make_unique<UnaryExpr>(uop, std::move(right));
    }

    ExprPtr result = evalPrimary(tokens, pos, end);
    while (is(tokens, pos, end, BRACKET_OPEN)) {
        ++pos;
        ExprPtr index = evalBinary(tokens, pos, end, 0);
        expect(tokens, pos, end, BRACKET_CLOSE);
        result = make_unique<AccessorExpr>(std::move(result), std::move(index));
    }
    return result;
}
static ExprPtr evalBinary(const std::vector<Token>& tokens, size_t& pos, size_t end, int min_prec) {
    ExprPtr left = evalUnary(tokens, pos, end);

    while (is(tokens, pos, end, OPERATOR)) {
        const MultipleOperatorType op = groupOf(get<MultipleOperatorType>(tokens[pos].value));
        if (op < min_prec) break;

        vector<ExprPtr> operands;
        vector<ExprPtr> _operands;
        operands.push_back(std::move(left));

        while (is(tokens, pos, end, OPERATOR)) {
            const MultipleOperatorType mop = get<MultipleOperatorType>(tokens[pos].value);
            if (groupOf(mop) != op) break;
            ++pos;
            ExprPtr right = evalBinary(tokens, pos, end, op + 1);
            (mop == op ? operands : _operands).push_back(std::move(right));
        }
        left = make_unique<MultiExpr>(op, std::move(operands), std::move(_operands));
    }
    return left;
}


StmtPtr evalStatement(const vector<Token>& tokens, size_t start, size_t end) {
    if (start >= end) throw runtime_error("Illegal statement found");
    const Token& t0 = tokens[start];

    for (const auto& rule : rules) {
        auto node = make_unique<Stmt>(t0.line);
        size_t pos = start;
        if (!match(rule.second, tokens, pos, end, *node) || pos != end) continue;

        node->rule = rule.first;
        return node;
    }

    throw runtime_error("Unknown statement on line " + to_string(t0.line));
}

vector<StmtPtr> evalStatements(const std::vector<Token>& tokens, size_t start, size_t end){// NOLINT(*-no-recursion)
    auto statements = vector<StmtPtr>();

    auto subStack = vector<Token>();

    int depth = 0;
    bool shouldParse = false;

    for (size_t i = start; i < end; i++) {
        const Token& token = tokens[i];
        const TokenType ti = token.type;

        checkDepth(ti, depth);

        if (ti == LINE_END && depth == 0)
        {
            shouldParse = true;
        }
        else
        {
            subStack.push_back(token);
            if (ti == CURLY_CLOSE && depth == 0){
                shouldParse = true;
            }
        }
        if (shouldParse && !subStack.empty()) {
            size_t next = i + 1;
            while (next < end && tokens[next].type == LINE_END) next++;
            if (subStack.back().type == ELSE ||
                (subStack[0].type == IF && next < end && tokens[next].type == ELSE))
                shouldParse = false;
        }
        if (shouldParse) {
            shouldParse = false;
            if (!subStack.empty()) {
                statements.push_back(evalStatement(subStack,0,subStack.size()));
            }
            subStack.clear();
        }
    }

    if (!subStack.empty()) statements.push_back(evalStatement(subStack,0,subStack.size()));

    return statements;
}