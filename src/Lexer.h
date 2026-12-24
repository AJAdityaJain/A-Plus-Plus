// ReSharper disable CppUnusedIncludeDirective
#pragma once

#include <string>
#include <utility>
#include <vector>
#include <map>
#include <variant>

#include <iostream>
using namespace std;

struct AsmSize {
	uint8_t sz;
	uint8_t precision;
};

constexpr AsmSize VOID_SIZE = { 0 ,0 };
constexpr AsmSize BOOL_SIZE = { 1,0 };
constexpr AsmSize SHORT_SIZE = { 2,0 };
constexpr AsmSize INT_SIZE = { 4,0 };
constexpr AsmSize FLOAT_SIZE = { 4,1 };
constexpr AsmSize STRPTR_SIZE = { 8,255 };
constexpr AsmSize LONG_SIZE = { 8,0 };
constexpr AsmSize DOUBLE_SIZE = { 8,2 };

enum UnaryOperatorType {
	NONE_UN_OPERATOR = 32,
	NOT,
	BITWISE_NOT,
	POSITIVE,
	NEGATIVE,
};

enum MultipleOperatorType {
	NONE_BI_OPERATOR,

	OR,
	AND,
	BITWISE_OR,
	XOR,
	BITWISE_AND,

	COMPARISON,
	NOT_EQUAL,

	GREATER_THAN,
	SMALLER_THAN,
	GREATER_THAN_EQUAL,
	SMALLER_THAN_EQUAL,

	MINUS,
	PLUS,

	DIVIDE,
	MULTIPLY,
	MODULO,
	EXP,
};

enum TokenType {
	NONE,
	//Needs to be first for bitwise
	ASSIGN,
	OPERATOR,

	SIZE_T,
	BOOL,
	SHORT,
	INT,
	FLOAT,
	DOUBLE,
	LONG,
	STRING,

	ID,

	FUNC,
	IF,
	ELSE,
	WHILE,
	LOOP,
	WITH,
	RETURN,
	STOP,
	SKIP,

	BRACKET_OPEN,
	BRACKET_CLOSE,
	PARENTHESIS_OPEN,
	PARENTHESIS_CLOSE,
	CURLY_OPEN,
	CURLY_CLOSE,
	ATR,

	LINE_END,
	COMMA,
	COLON,


};


struct Token {
	TokenType type;
	unsigned int line = 0;
	variant<std::monostate,        // no extra data
		std::string,           // STRING
		MultipleOperatorType,  // ASSIGN, binary OPERATOR
		UnaryOperatorType,      // unary OPERATOR
		bool, int, AsmSize, float, short, double, long long, unsigned int
	> value;
};

void tokenize(const std::vector<std::string>& lines,
			  std::vector<Token>& tokens,
			  std::map<std::string, unsigned int>& symbols);
static TokenType literal_type(const std::string& str);