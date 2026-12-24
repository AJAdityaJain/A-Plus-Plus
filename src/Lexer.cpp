#include "Lexer.h"

bool is_alphanum_underscore(const char c) {
	return isalnum(c) || c == '_';
}

void tokenize(const vector<string>& lines, vector<Token>& tokens, map<string, unsigned int>& symbols)
{
	string tempString;

	unsigned int idx = 0;
	unsigned int lineIdx = 0;

	char strStart = ' ';

	// 0:normal  1:string  2:literal   3:comment
	int inwhat = 0;

	symbols.insert({ "main", idx++ });
	symbols.insert({ "write", idx++ });
	symbols.insert({ "read", idx++ });
	symbols.insert({ "beep", idx++ });
	symbols.insert({ "len", idx++ });
	symbols.insert({ "size", idx++ });
	symbols.insert({ "copy", idx++ });
	symbols.insert({ "cast", idx++ });


	for (string line : lines) {
		for (size_t i = 0; i < line.size(); i++)
		{
			const char c = line[i];
			tempString += c;

			switch (inwhat)
			{
			case 0:{
					if (c == '\'' || c == '"' || c == '`') {
						inwhat = 1;
						strStart = c;
						break;
					}
					if(c == '#')
					{
						inwhat = 3;
						break;
					}

					bool cont = false;

					TokenType token = NONE;
					MultipleOperatorType tokenmul = NONE_BI_OPERATOR;
					UnaryOperatorType tokenun = NONE_UN_OPERATOR;

					switch (c)
					{
						case '(': token = PARENTHESIS_OPEN;break;
						case ')': token = PARENTHESIS_CLOSE;break;
						case '@': token = ATR;break;
						case '{': token = CURLY_OPEN;break;
						case '}': token = CURLY_CLOSE;break;
						case '[': token = BRACKET_OPEN;break;
						case ']': token = BRACKET_CLOSE;break;
						case ':': token = COLON;break;
						case ',': token = COMMA;break;
						case ';': token = LINE_END; break;
						case '=': token = ASSIGN;break;
						case '!': tokenun = NOT;break;
						case '+': tokenun = POSITIVE; tokenmul = PLUS;break;
						case '-': tokenun = NEGATIVE; tokenmul = MINUS;break;
						case '*': tokenmul = MULTIPLY;break;
						case '/': tokenmul = DIVIDE;break;
						case '%': tokenmul = MODULO;break;
						case '^': tokenmul = EXP; break;
						case '>': tokenmul = GREATER_THAN;break;
						case '<': tokenmul = SMALLER_THAN;break;
						case '&': tokenmul = BITWISE_AND;break;
						case '|': tokenmul = BITWISE_OR;break;
						case '~': tokenun = BITWISE_NOT;break;
						case ' ': case '\r': case '\t': tempString.pop_back();break;
						case '\n': lineIdx++; tempString.pop_back();break;
						case '$': {
							throw runtime_error("unsupported character");
//							if (tokens.back()->getType() == SIZE_T) {auto Sztoken = dynamic_cast<SizeToken*>(tokens.back());Sztoken->value.sub = &Sztoken->value;Sztoken->value.precision = 255;Sztoken->value.sz = 8;}else {token = ATR;}break;
						}
						default: { inwhat = 2; cont = true; }break;
					}

					if(token == LINE_END)tokens.push_back({LINE_END, lineIdx });
					else if(token == ASSIGN)tokens.push_back({ASSIGN,lineIdx, NONE_BI_OPERATOR  });
					else if(token != NONE)tokens.push_back({ token,lineIdx});
					else if(tokenmul != NONE_BI_OPERATOR)
						tokens.push_back( {OPERATOR,lineIdx, tokenmul  });
					else if (tokenun != NONE_UN_OPERATOR)
						tokens.push_back({OPERATOR,lineIdx, tokenun});

					if(i < line.size() -1)
					{
						if (line[i+1] == '=')
						{
							Token replace = {};
							replace.type = NONE;
							if(token == ASSIGN)
								replace = {OPERATOR,lineIdx, COMPARISON};
							else if(tokenmul != NONE_BI_OPERATOR) {
								if ( tokenmul == GREATER_THAN)replace = {OPERATOR,lineIdx,	GREATER_THAN_EQUAL};
								else if ( tokenmul == SMALLER_THAN)replace = {OPERATOR,lineIdx,	SMALLER_THAN_EQUAL};
								else replace = {ASSIGN,lineIdx, tokenmul};
							}
							else if(tokenun != NONE_UN_OPERATOR) {
								if (tokenun == NOT) replace =  {OPERATOR, lineIdx,NOT_EQUAL};
								else throw runtime_error("Illegal character found on line " + std::to_string(lineIdx));
							}
							if(replace.type != NONE)
							{
								tokens.pop_back();
								tokens.push_back(replace);
								i++;
							}
						}
					}

					if (!cont) 	tempString = "";
					break;
				}
			case 1:{
				if(c == '\\')
				{
					if(i < line.size() -1)
					{
						i++;
						if     (line[i] == 'n') tempString.pop_back(),tempString += '\n';
						else if(line[i] == 't') tempString.pop_back(),tempString += '\t';
						else if(line[i] == 'r') tempString.pop_back(),tempString += '\r';
						else if(line[i] == '\\')tempString.pop_back(),tempString += '\\';
						else if(line[i] == '\'')tempString.pop_back(),tempString += '\'';
						else if(line[i] == '"') tempString.pop_back(),tempString += '"';
						else if(line[i] == '`') tempString.pop_back(),tempString += '`';
						else throw runtime_error("Illegal character found on line " + std::to_string(lineIdx));
					}
					break;
				}
				if(c == strStart) {
					inwhat = 0;
					strStart = ' ';
					tokens.push_back({ STRING,lineIdx,
						std::move(tempString.substr(1,tempString.length()-2))
						});
					tempString = "";
				}
				break;
			}
			case 2:{
				if (!is_alphanum_underscore(c) && c != '.') {
					inwhat = 0;
					string sub = tempString.substr(0, tempString.size() - 1);
					i--;

					if (sub == "fn")			tokens.push_back({FUNC,lineIdx });
					else if (sub == "if")		tokens.push_back({ IF,lineIdx  });
					else if (sub == "else")		tokens.push_back({ ELSE,lineIdx  });
					else if (sub == "while")	tokens.push_back({ WHILE,lineIdx  });
					else if (sub == "loop")		tokens.push_back({ LOOP,lineIdx  });
					else if (sub == "with")		tokens.push_back({ WITH,lineIdx  });
					else if (sub == "return")	tokens.push_back({ RETURN,lineIdx  });
					else if (sub == "stop")		tokens.push_back({ STOP,lineIdx  });
					else if (sub == "skip")		tokens.push_back({ SKIP,lineIdx  });
					else if (sub == "do")		tokens.push_back({ CURLY_OPEN,lineIdx });
					else if (sub == "end")		tokens.push_back({ CURLY_CLOSE,lineIdx });
					else if (sub == "and")		tokens.push_back({OPERATOR,lineIdx, AND  });
					else if (sub == "or")		tokens.push_back({OPERATOR,lineIdx, OR  });
					else if (sub == "xor")		tokens.push_back({OPERATOR,lineIdx, XOR });
					else if (sub == "true")		tokens.push_back({BOOL,lineIdx, true  });
					else if (sub == "false")	tokens.push_back({BOOL,lineIdx, false  });
					else if (sub == "void")		tokens.push_back({SIZE_T,lineIdx, VOID_SIZE  });
					else if (sub == "bool")		tokens.push_back({SIZE_T,lineIdx, BOOL_SIZE  });
					else if (sub == "int")		tokens.push_back({SIZE_T,lineIdx, INT_SIZE  });
					else if (sub == "float")	tokens.push_back({SIZE_T,lineIdx, FLOAT_SIZE });
					else if (sub == "double")	tokens.push_back({SIZE_T,lineIdx, DOUBLE_SIZE });
					else if (sub == "short")	tokens.push_back({SIZE_T,lineIdx, SHORT_SIZE });
					else if (sub == "long")		tokens.push_back({SIZE_T,lineIdx, LONG_SIZE });
					else if (sub == "string")	tokens.push_back({SIZE_T,lineIdx, STRPTR_SIZE });
					else {
						switch (auto t = literal_type(sub))
						{
						case ID:
							{
								for (const char subc : sub)
									if (!is_alphanum_underscore(subc))
										throw runtime_error("Illegal character found on line " + std::to_string(lineIdx));

								if (symbols.contains(sub))
									tokens.push_back({t,lineIdx, symbols[sub]  });
								else {
									symbols.insert({ sub, idx });
									tokens.push_back({ t,lineIdx,idx  });
									idx++;
								}
								break;
							}
						case INT:tokens.push_back({t,lineIdx, stoi(sub)  });					break;
						case SHORT:tokens.push_back({t,lineIdx,(stoi(sub))  });				break;
						case LONG:tokens.push_back({ t,lineIdx,stoll(sub)  });					break;
						case FLOAT:tokens.push_back({ t,lineIdx,stof(sub)  });					break;
						case DOUBLE:tokens.push_back({t,lineIdx, stod(sub)  });				break;
						default:throw runtime_error("Illegal character found on line " + std::to_string(lineIdx)); 
						}
					}
					tempString = "";
				}

				break;
			}
			case 3:
				if(c == '\n')
					inwhat = 0;
				break;
			// ReSharper disable once CppDFAUnreachableCode
			default:break;
			}
		}
	}
}


TokenType literal_type(const std::string& str) {
	size_t i = 0;
	if (str[i] == '+' || str[i] == '-') {
		++i;
	}

	bool decimalPointFound = false;
	TokenType type = FLOAT;

	while (i < str.length() && (str[i] >= '0' && str[i] <= '9' || (str[i] == '.' && !decimalPointFound))) {
		if (str[i] == '.') {
			decimalPointFound = true;
		}
		++i;
	}
		if (str[i] == 'd' || str[i] == 'D') type = DOUBLE;
		if (str[i] == 's' || str[i] == 'S') type = SHORT;
		if (str[i] == 'l' || str[i] == 'L') type = LONG;
	if(type != FLOAT)
		++i;

	if (i != str.length())return ID;
	if (type == FLOAT)
	{
		if(decimalPointFound)return FLOAT;
		return INT;
	}
	if(str.length() >1){
		return type;
	}
	return ID;
}