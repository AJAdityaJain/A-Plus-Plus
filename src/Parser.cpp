#include "Parser.h"


static ExprPtr evalBinary(const std::vector<Token>& tokens, size_t& pos, size_t end, int min_prec);

inline static MultipleOperatorType groupOf(MultipleOperatorType op) {
    if (op == MINUS) return PLUS;
    if (op == DIVIDE) return MULTIPLY;
    return op;
}
inline static bool is(const std::vector<Token>& tokens, size_t pos, size_t end, TokenType type) {
    return pos < end && tokens[pos].type == type;
}
inline static void expect(const std::vector<Token>& tokens, size_t& pos, size_t end, TokenType type) {
    if (!is(tokens, pos, end, type))
        throw runtime_error("Unexpected or missing token on line " + to_string(tokens[pos < end ? pos : end - 1].line));
    ++pos;
}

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



ExprPtr evalExpr(const std::vector<Token>& tokens, size_t start, size_t end) {
    size_t pos = start;
    ExprPtr result = evalBinary(tokens, pos, end, 0);
    if (pos != end) throw runtime_error("Illegal expression found on line " + to_string(tokens[pos].line));
    return result;
}
StmtPtr evalStatement(const std::vector<Token>& tokens, size_t start, size_t end) {// NOLINT(*-no-recursion)
    if (start >= end) throw runtime_error("Illegal statement found");
    const Token& t0 = tokens[start];
    const size_t size = end - start;
    size_t pos = start + 1;

    if (size == 1) {
        const unsigned int l = t0.line;
        switch (t0.type) {
            case RETURN: return make_unique<InterruptStmt>(RETURN, nullptr, l);
            case STOP: return make_unique<InterruptStmt>(STOP, nullptr, l);
            case SKIP: return make_unique<InterruptStmt>(SKIP, nullptr, l);
            default: return make_unique<ExprStmt>(evalExpr(tokens, start, end), l);
        }
    }
    const Token& t1 = tokens[start + 1];

    //# return <expr>;
    if (t0.type == RETURN)
        return make_unique<InterruptStmt>(RETURN, evalExpr(tokens, pos, end), t1.line);

    //# {[<stmt>]};
    if (t0.type == CURLY_OPEN && tokens[end - 1].type == CURLY_CLOSE) {
        auto block = make_unique<Block>(t0.line);
        block->body = evalStatements(tokens, pos, end - 1);
        return block;
    }

    //# fn <id> ([<type <id>]) \: <type>\ <stmt>;
    if (t0.type == FUNC && t1.type == ID) {
        ++pos;
        expect(tokens, pos, end, PARENTHESIS_OPEN);
        auto body = make_unique<Block>(t0.line);
        AsmSize paramSize{};
        AsmSize returns{};
        int params = 0;

        for (; pos < end && tokens[pos].type != PARENTHESIS_CLOSE; pos++) {
            const Token& t = tokens[pos];
            if (t.type == SIZE_T) paramSize = get<AsmSize>(t.value);
            if (t.type == ID) {
                if (paramSize.sz == 0) throw runtime_error("Expected type before parameter name on line " + to_string(t.line));
                body->body.push_back(make_unique<AssignStmt>(get<unsigned int>(t.value), make_unique<SizeExpr>(paramSize), false, t.line));
                params++;
            }
        }
        expect(tokens, pos, end, PARENTHESIS_CLOSE);
        if (is(tokens, pos, end, COLON)) {
            ++pos;
            if (pos >= end) throw runtime_error("Missing return type on line " + to_string(t0.line));
            returns = get<AsmSize>(tokens[pos++].value);
        }
        body->body.push_back(evalStatement(tokens, pos, end));
        return make_unique<FuncStmt>(get<unsigned int>(t1.value), std::move(body), returns, params, t0.line);
    }

    /*   Array [[<expr>]]
	if(st0 == SIZE_T && st1 == BRACKET_OPEN && stb == BRACKET_CLOSE){
		auto values = vector<Value*>();
		if (stack.size() > 3) {
			int tstart = 2;
			int depth = 0;
			for(int i = 2; i < stack.size() - 1; i++){
				const TokenType toktype = stack[i]->getType();
				checkDepth(toktype,depth);
				if(depth == 0 && toktype == COMMA){
					values.push_back(dynamic_cast<Value*>(
						parseStatement(vector(stack.begin() + tstart, stack.begin() + i),line))
						);
					tstart = i + 1;
				}
			}
			values.push_back(dynamic_cast<Value*>(
				parseStatement(vector(stack.begin() + tstart, stack.end() - 1),line))
				);
		}
		return new Array(values, dynamic_cast<SizeToken*>(stack[0])->value);
	}
*/

    //# <id> = <expr>;
    if (size >= 3 && t0.type == ID && t1.type == ASSIGN) {
        const unsigned int id = get<unsigned int>(t0.value);
        const MultipleOperatorType mop = get<MultipleOperatorType>(t1.value);
        ExprPtr value = evalExpr(tokens, start + 2, end);

        if (mop != NONE_BI_OPERATOR) {
            const MultipleOperatorType op = groupOf(mop);
            vector<ExprPtr> operands;
            vector<ExprPtr> _operands;
            operands.push_back(make_unique<ReferenceExpr>(id));
            (mop == op ? operands : _operands).push_back(std::move(value));
            value = make_unique<MultiExpr>(op, std::move(operands), std::move(_operands));
        }
        return make_unique<AssignStmt>(id, std::move(value), false, t0.line);
    }

    //# @<id> = <expr>;
    if (size >= 4 && t0.type == ATR && t1.type == ID && tokens[start + 2].type == ASSIGN)
        return make_unique<AssignStmt>(get<unsigned int>(t1.value), evalExpr(tokens, start + 3, end), true, t0.line);

    //# loop <expr>:/=/<expr>/:<expr>/ with <id> <stmt>;
    if (t0.type == LOOP) {
        ExprPtr from = evalBinary(tokens, pos, end, 0);
        expect(tokens, pos, end, COLON);
        const bool inclusive = is(tokens, pos, end, ASSIGN);
        if (inclusive) ++pos;
        ExprPtr to = evalBinary(tokens, pos, end, 0);
        ExprPtr step;
        if (is(tokens, pos, end, COLON)) {
            ++pos;
            step = evalBinary(tokens, pos, end, 0);
        }
        expect(tokens, pos, end, WITH);
        expect(tokens, pos, end, ID);
        const unsigned int iter = get<unsigned int>(tokens[pos - 1].value);

        BlockPtr loopBlock = make_unique<Block>(t0.line);
        loopBlock->body.push_back(make_unique<AssignStmt>(iter, std::move(from), false, t0.line));

        StmtPtr body = evalStatement(tokens, pos, end);
        BlockPtr bodyBlock;
        if (body->kind == Stmt::Kind::Block) {
            bodyBlock.reset(dynamic_cast<Block*>(body.release()));
        } else {
            bodyBlock = make_unique<Block>(body->line);
            bodyBlock->body.push_back(std::move(body));
        }

        if (!step) step = make_unique<LiteralExpr>(1);

        StmtPtr increment = make_unique<AssignStmt>(
                iter,
                make_unique<MultiExpr>(PLUS, exprs(make_unique<ReferenceExpr>(iter), std::move(step)), vector<ExprPtr>{}),
                false, t0.line);

        loopBlock->body.push_back(make_unique<WhileStmt>(
                make_unique<MultiExpr>(
                        inclusive ? SMALLER_THAN_EQUAL : SMALLER_THAN,
                        exprs(make_unique<ReferenceExpr>(iter), std::move(to)),
                        vector<ExprPtr>{}),
                std::move(bodyBlock), t0.line, std::move(increment)));
        return loopBlock;
    }

    //# while <expr> {[<stmt>]};
    if (t0.type == WHILE) {
        ExprPtr con = evalBinary(tokens, pos, end, 0);
        if (is(tokens, pos, end, CURLY_OPEN)) {
            StmtPtr body = evalStatement(tokens, pos, end);
            if (body->kind == Stmt::Kind::Block)
                return make_unique<WhileStmt>(std::move(con), BlockPtr(static_cast<Block*>(body.release())), t0.line);
        }
        throw runtime_error("expected: while <expr> {<stmt>}, line " + to_string(t0.line));
    }

    //# if <expr> : <stmt> /else <stmt>/;
    //# if <expr> {[<stmt>]} /else <stmt>/;
    if (t0.type == IF) {
        ExprPtr condition = evalBinary(tokens, pos, end, 0);
        if (is(tokens, pos, end, COLON)) ++pos;
        else if (!is(tokens, pos, end, CURLY_OPEN))
            throw runtime_error("expected: if <expr> : <stmt> /else <stmt>/, line " + to_string(t0.line));

        size_t else_pos = pos;
        int depth = 0;
        for (; else_pos < end; else_pos++) {
            if (depth == 0 && tokens[else_pos].type == ELSE) break;
            checkDepth(tokens[else_pos].type, depth);
        }

        StmtPtr if_b = evalStatement(tokens, pos, else_pos);
        StmtPtr else_b;
        if (else_pos < end) else_b = evalStatement(tokens, else_pos + 1, end);
        return make_unique<IfStmt>(std::move(condition), std::move(if_b), std::move(else_b), t0.line);
    }

    return make_unique<ExprStmt>(evalExpr(tokens, start, end), t0.line);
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