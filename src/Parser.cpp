#include "Parser.h"

ExprPtr evalExpr(const std::vector<Token> &tokens, size_t start, size_t end) {
	const size_t size = tokens.size()-start -end;

	if (size == 0)throw runtime_error("Illegal expression found");
	const Token& t0 = tokens[start + 0];

	if (size == 1) {
		const unsigned int l = t0.line;
		switch (t0.type) {
			case ID: return make_unique<ReferenceExpr>(get<unsigned int>(t0.value));
			case SHORT: return make_unique<LiteralExpr>(get<short>(t0.value));
			case INT: return make_unique<LiteralExpr>(get<int>(t0.value));
			case FLOAT: return make_unique<LiteralExpr>(get<float>(t0.value));
			case DOUBLE:return make_unique<LiteralExpr>(get<double>(t0.value));
			case BOOL:return make_unique<LiteralExpr>(get<bool>(t0.value));
			case STRING:return make_unique<LiteralExpr>(get<string>(t0.value));
			case SIZE_T:return make_unique<SizeExpr>(get<AsmSize>(t0.value));
			default: throw runtime_error("Illegal expression found on line " + to_string(l));
		}
	}
	const Token& t1 = tokens[start+1];
	const Token& t_1 = tokens[start + size-1];

    ///Binary Operation
    if (size >= 3) {
        size_t i = start;
        int depth = 0;
        vector<int> tokenIdx;
        tokenIdx.push_back(start-1);
        auto op = static_cast<MultipleOperatorType>(32);
        auto _op = NONE_BI_OPERATOR;

        for (size_t ti = start; ti < start + size; ti ++){
            const Token& t = tokens[ti];
            checkDepth(t.type,depth);
            if (t.type ==  OPERATOR) {
                if (i != start && depth == 0 && tokens[i-1].type != OPERATOR) {
                    MultipleOperatorType tt = get<MultipleOperatorType>(t.value);
                    if (tt == MINUS) tt = PLUS;
                    if (tt == DIVIDE) tt = MULTIPLY;
                    if ( tt < op) op = tt;
                }
            }
            i++;
        }
        if(op != static_cast<MultipleOperatorType>(32)){

            if (op == PLUS) _op = MINUS;
            if (op == MULTIPLY) _op = DIVIDE;
            i = start;
            for (size_t ti = start; ti < start + size; ti ++){
                const Token& t = tokens[ti];
                checkDepth(t.type, depth);
                if (i != start && depth == 0) {
                    if (t.type == OPERATOR && tokens[i-1].type != OPERATOR)
                    {
                        MultipleOperatorType mop = get<MultipleOperatorType>(t.value);
                        if (mop == op) {
                            tokenIdx.push_back(i);
                        }
                        else if (mop == _op) {
                            tokenIdx.push_back(-static_cast<int>(i));
                        }
                    }
                }
                i++;
            }

            tokenIdx.push_back(i);

            vector<ExprPtr> operands;
            vector<ExprPtr> _operands;


            for (size_t j = 0; j + 1 < tokenIdx.size(); j++)
            {
                if (j == 0 || tokenIdx[j] > 0) {
                    operands.push_back(evalExpr(tokens,(tokenIdx[j] + 1), tokens.size() - abs(tokenIdx[j + 1])));
                }
                else {
                    _operands.push_back(evalExpr(tokens,(abs(tokenIdx[j]) + 1), tokens.size() - abs(tokenIdx[j + 1])));
                }
            }

            return make_unique<MultiExpr>(op, std::move(operands), std::move(_operands));
        }
    }

    //# Unary Operation
    if (t0.type == OPERATOR) {
        UnaryOperatorType uop = get<UnaryOperatorType>(t0.value);
        if (uop == POSITIVE) {
            return evalExpr(tokens,start+1,end);
        }
        return make_unique<UnaryExpr>(uop, (evalExpr(tokens,start+1,end)));
    }

    //# <id>([<expr>]);
	if (t0.type == ID && t1.type == PARENTHESIS_OPEN && t_1.type == PARENTHESIS_CLOSE) {
		auto args = vector<ExprPtr>();

        if (size > 3) {
            int depth = 0;
            size_t p = start + 2;
            size_t i = start + 2;
            for (; i < start + size -1; i++) {
                const Token& t = tokens[i];
                checkDepth(t.type,depth);
                if (depth == 0 && t.type == COMMA) {
                    args.push_back(evalExpr(tokens, p, tokens.size() - i));
                    p = i + 1;
                }
            }
            args.push_back(evalExpr(tokens, p, tokens.size() - i));
        }
        return make_unique<CallExpr>(get<unsigned int>(t0.value), std::move(args));
    }


    //# <expr>[<expr>]
    if (t_1.type == BRACKET_CLOSE) {
        int depth = 0;
        for (size_t i = start + size - 1; i > start; i--)
        {
            const TokenType t = tokens[i].type;
            checkDepth(t, depth);
            if (depth == 0) {
                return make_unique<AccessorExpr>(evalExpr(tokens,start, tokens.size() - i), evalExpr(tokens, i+1, end+1));
            }
        }
    }

    //# (<expr>)
    if (size >= 3 && t0.type == PARENTHESIS_OPEN && t_1.type == PARENTHESIS_CLOSE) {
        int depth = 0;
        for (size_t i = start+1; i < start + size - 1; i++) {
            checkDepth(tokens[i].type,depth);
            if(depth < 0) {
            }
        }
        if (depth == 0)
            return evalExpr(tokens, start +1, end +1);

        aThrowError(MISMATCHED_BRACKET, t0.line);
        throw runtime_error("Mismatched bracket/brace/parenthesis on line " + to_string(t0.line));
    }

    throw runtime_error("Mismatched bracket/brace/parenthesis on line " + to_string(t0.line));
}

StmtPtr evalStatement(const std::vector<Token> &tokens, size_t start, size_t end) {// NOLINT(*-no-recursion)

	const size_t size = tokens.size()-start -end;
	if (size == 0)throw runtime_error("Illegal statement found");
	const Token& t0 = tokens[start + 0];

	if (size == 1) {
		const unsigned int l = t0.line;
		switch (t0.type) {
		case RETURN:return make_unique<InterruptStmt>(RETURN, nullptr, l);
		case STOP:return make_unique<InterruptStmt>(STOP, nullptr, l);
		case SKIP:return make_unique<InterruptStmt>(SKIP, nullptr, l);
		default: return make_unique<ExprStmt>(evalExpr(tokens,start+0,end+0), l);
		}

	}

	const Token& t1 = tokens[start+1];
	const Token& t_1 = tokens[start + size-1];

	//# return <expr>;
	if(t0.type == RETURN){
		return make_unique<InterruptStmt>(RETURN, evalExpr(tokens,start+1,end+0), t1.line);
	}

	//# {[<stmt>]};
	if ( t0.type == CURLY_OPEN && t_1.type == CURLY_CLOSE) {
		std::vector<StmtPtr> stmts = evalStatements(tokens,start +1,end +1);
		auto block = std::make_unique<Block>(t0.line);
		block->body = std::move(stmts);
		return block;
	}

	//# fn <id> ([<type <id>]) \: <type>\ <stmt>;
	if (t0.type == FUNC && t1.type == ID) {

        auto body = make_unique<Block>(t0.line);

        AsmSize paramSize{};
		AsmSize returns{};
		int params = 0;
		int depth = 0;
        size_t i = start + 2;
        for (; i < start + size; i++) {
			const Token& t = tokens[i];
            if(depth == 0) {
                if(i != start + 2) {
                    if (t.type == COLON) {
                        returns = get<AsmSize>(tokens[i + 1].value);
                        i += 2;
                    }
                    break;
                }
            }
            else if (depth > 0)
			{
				if(t.type == SIZE_T){
                    paramSize = get<AsmSize>(t.value);
				}
				if(t.type == ID){
                    if(paramSize.sz == 0) throw runtime_error("Expected type before parameter name on line " + to_string(t.line));
                    body->body.push_back(make_unique<AssignStmt>(get<unsigned int>(t.value),make_unique<SizeExpr>(paramSize),false, t.line));
					params++;
				}
			}
            else {
                throw runtime_error("Mismatched bracket/brace/parenthesis on line " + to_string(t1.line));
            }
            checkDepth(t.type,depth);
        }
        body->body.push_back(evalStatement(tokens, i, end));
        return make_unique<FuncStmt>(get<unsigned int>(t1.value), std::move(body),returns, params,t0.line);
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
        MultipleOperatorType op = get<MultipleOperatorType>(t1.value);
        MultipleOperatorType _op = NONE_BI_OPERATOR;
        if(op == DIVIDE){
            op = MULTIPLY;
            _op = DIVIDE;
        }
        if(op == MINUS){
            op = PLUS;
            _op = MINUS;
        }

        if(_op != NONE_BI_OPERATOR){
            auto _operand = vector<ExprPtr>();
            _operand.push_back(evalExpr(tokens,start + 2,end));
            auto operand = vector<ExprPtr>();
            operand.push_back(make_unique<ReferenceExpr>(get<unsigned int>(t0.value)));

            return make_unique<AssignStmt>(
                get<unsigned int>(t0.value),
                make_unique<MultiExpr>(
                    op,
                    std::move(operand),
                    std::move(_operand)
                ),
                false,
                t0.line
            );
        }
        else if(op != NONE_BI_OPERATOR){
            auto operand = vector<ExprPtr>();
            operand.push_back(make_unique<ReferenceExpr>(get<unsigned int >(t0.value)));
            operand.push_back(evalExpr(tokens,start + 2,end));
            return make_unique<AssignStmt>(
                get<unsigned int>(t0.value),
                make_unique<MultiExpr>(
                    op,
                    std::move(operand),
                    vector<ExprPtr>()
                ),
                false,
                t0.line
            );
        }
        else{
            return make_unique<AssignStmt>(
                get<unsigned int>(t0.value),
                evalExpr(tokens,start + 2,end),
                false,
                t0.line
            );
        }
    }

    //# @<id> = <expr>;
    if (size >= 4 && t0.type == ATR && t1.type == ID && tokens[start+2].type == ASSIGN) {
        return make_unique<AssignStmt>(get<unsigned int>(t1.value),evalExpr(tokens,start + 3,end),true,t0.line);
    }

    //# loop <expr>:/=/<expr>/:<expr>/ with <id> <stmt>;
    if( t0.type == LOOP)
    {
        std::size_t colon1 = 0, colon2 = 0, with = 0;   // 0 = not found

        int depth = 0;
        for (std::size_t i = start + 1; i < start + size; ++i) {

            TokenType t = tokens[i].type;
            checkDepth(t, depth);
            if (depth != 0) continue;
            if (t == WITH) {
                with = i;
                break;
            }
            if (t == COLON) {
                if (!colon1) colon1 = i;
                else if (!colon2) colon2 = i;
                else throw std::runtime_error("too many ':' in loop");
            }


        }


        if (!colon1 || !with || with + 2 >= start + size || tokens[with + 1].type != ID)
            throw std::runtime_error("expected: loop a:[=]b[:step] with name statement, line " +
                                     std::to_string(t0.line));

        bool inclusive = tokens[colon1 + 1].type == ASSIGN;
        std::size_t toStart = colon1 + (inclusive ? 2 : 1);
        std::size_t toEnd = colon2 ? colon2 : with;

        ExprPtr from = evalExpr(tokens, start + 1, tokens.size() - colon1);
        ExprPtr to = evalExpr(tokens, toStart, tokens.size() - toEnd);
        ExprPtr step;
        if (colon2) step = evalExpr(tokens, colon2 + 1, tokens.size() - with);

        unsigned int iter = get<unsigned int>(tokens[with + 1].value);
        BlockPtr loopBlock = make_unique<Block>(t0.line);

        loopBlock->body.push_back(make_unique<AssignStmt>(
                iter, std::move(from), false, t0.line
        ));

        StmtPtr body = evalStatement(tokens, with + 2, end);
        BlockPtr bodyBlock;
        if (body->kind == Stmt::Kind::Block) {
            bodyBlock.reset(dynamic_cast<Block*>(body.release()));
        } else {
            bodyBlock = std::make_unique<Block>(body->line);
            bodyBlock->body.push_back(std::move(body));
        }

        if (!step) step = std::make_unique<LiteralExpr>(1);

        StmtPtr increment = std::make_unique<AssignStmt>(
                iter,
                std::make_unique<MultiExpr>(
                        PLUS,
                        exprs(std::make_unique<ReferenceExpr>(iter), std::move(step)),
                        std::vector<ExprPtr>{}),
                false, t0.line);

        loopBlock->body.push_back(std::make_unique<WhileStmt>(
                std::make_unique<MultiExpr>(
                        inclusive ? SMALLER_THAN_EQUAL : SMALLER_THAN,
                        exprs(std::make_unique<ReferenceExpr>(iter), std::move(to)),
                        std::vector<ExprPtr>{}),
                std::move(bodyBlock), t0.line, std::move(increment)));

        return loopBlock;
    }


    //# while <expr> {[<stmt>]};
    if (t0.type == WHILE) {
        ExprPtr con;
        BlockPtr while_b;
        for (size_t i = 1+start; i < start + size; i++)
        {
            if(tokens[i].type == CURLY_OPEN)
            {
                con = evalExpr(tokens,start + 1, tokens.size() - i);
                while_b.reset(dynamic_cast<Block*>(evalStatement(tokens, i, end).release() ));
                break;
            }
        }

        if(con != nullptr && while_b != nullptr)
            return make_unique<WhileStmt>(std::move(con), std::move(while_b), t0.line);

        throw runtime_error("expected: while <expr> {<stmt>}, line " + std::to_string(t0.line));
    }

    //# if <expr> : <stmt> /else <stmt>/;
    //# if <expr> {[<stmt>]} /else <stmt>/;
    if (t0.type == IF) {
        ExprPtr condition;
        StmtPtr if_b;
        StmtPtr else_b;

        size_t condition_end = -1;
        size_t if_start = -1;
        size_t else_start = -1;
        int depth = 0;
        for (size_t i = start+1; i < start + size; i++)
        {
            const Token& ti = tokens[i];
            if(if_start == -1 && depth == 0 ){
                if(tokens[i].type == CURLY_OPEN){
                    if_start = i;
                    condition_end = i;
                }
                else if(tokens[i].type == COLON){
                    if_start = i + 1;
                    condition_end = i;
                }
            }
			else if(ti.type == ELSE && depth == 0)
			{
                else_start = i + 1;
				break;
			}
            checkDepth(ti.type,depth);
		}
        if (if_start == -1) throw runtime_error("expected: if <expr> : <stmt> /else <stmt>/, line " + std::to_string(t0.line));
        condition = evalExpr(tokens,start+1, tokens.size() - condition_end);
        if(else_start == -1)
            if_b = evalStatement(tokens, if_start, end);
        else
        {
            if_b = evalStatement(tokens, if_start, tokens.size() - (else_start - 1));
            else_b = evalStatement(tokens, else_start, end);
        }
        if(condition != nullptr)
			return make_unique<IfStmt>(std::move(condition), std::move(if_b), std::move(else_b), t0.line);

        throw runtime_error("expected: if <expr> : <stmt> /else <stmt>/, line " + std::to_string(t0.line));
	}



    return make_unique<ExprStmt>(evalExpr(tokens,start,end), t0.line);
}

vector<StmtPtr> evalStatements(const std::vector<Token>& tokens, size_t start, size_t end){// NOLINT(*-no-recursion)
    auto statements = vector<StmtPtr>();
    auto subStack = vector<Token>();

    int depth = 0;
    bool shouldParse = false;
    const size_t stop = tokens.size() - end;

    for (size_t i = start; i < stop; i++) {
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
            while (next < stop && tokens[next].type == LINE_END) next++;
            if (subStack.back().type == ELSE ||
                (subStack[0].type == IF && next < stop && tokens[next].type == ELSE))
                shouldParse = false;
        }
        if (shouldParse) {
            shouldParse = false;
            if (!subStack.empty()) {
                statements.push_back(evalStatement(subStack,0,0));
            }
            subStack.clear();
        }
    }

    if (!subStack.empty()) statements.push_back(evalStatement(subStack,0,0));

    return statements;
}