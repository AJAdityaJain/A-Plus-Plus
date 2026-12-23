//
// Created by Aditya Jain on 13/2/24.
//

#pragma once

#include "Parser.h"


inline const char* getOperator(const UnaryOperatorType type)
{
    switch (type)
    {
    case NOT:return "!";
    case BITWISE_NOT:return "~";
    case POSITIVE: return "+";
    case NEGATIVE: return "-";
    default:return "?";
    }
}

inline const char* getOperator(const MultipleOperatorType type)
{
    switch (type)
    {
    case OR: return "or";
    case AND: return "and";
    case BITWISE_OR: return "|";
    case XOR: return "xor";
    case BITWISE_AND: return "&";
    case COMPARISON: return "==";
    case NOT_EQUAL: return "!=";
    case GREATER_THAN: return ">";
    case SMALLER_THAN: return "<";
    case GREATER_THAN_EQUAL: return ">=";
    case SMALLER_THAN_EQUAL: return "<=";
    case MINUS: return "-";
    case PLUS: return "+";
    case DIVIDE: return "/";
    case MULTIPLY: return "*";
    case MODULO: return "%";
    default: return " ? ";
    }
}

inline void printToken(Token token)
{

    switch (token.type)
    {
    case BOOL:cout << "{ BOOL : " << get<bool>(token.value) << "b }" << endl;          break;
    case INT:cout << "{ INT : " << get<int>(token.value) << " }" << endl;           break;
    case SHORT:cout << "{ SHORT : " << get<short>(token.value) << ":shrt }" << endl;break;
    case LONG:cout << "{ LONG : " << get<long>(token.value) << ":long }" << endl;   break;
    case FLOAT:cout << "{ FLOAT : " << get<float>(token.value) << ":f }" << endl;   break;
    case DOUBLE:cout << "{ DOUBLE : " << get<double>(token.value) << ":d }" << endl;break;
    case STRING:cout << "{ STRING : `" << get<string>(token.value) << "` }" << endl;break;
    case ID:cout << "{ ID : v" << get<unsigned int>(token.value) << " }" << endl;     break;
    case FUNC:cout << "{ FUNC }" << endl;                                                           break;
    case IF:cout << "{ IF }" << endl;                                                               break;
    case ELSE:cout << "{ ELSE }" << endl;                                                           break;
    case WHILE:cout << "{ WHILE }" << endl;                                                         break;
    case RETURN:cout << "{ RETURN }" << endl;                                                       break;
    case STOP:cout << "{ STOP }" << endl;                                                           break;
    case SKIP:cout << "{ SKIP }" << endl;                                                           break;
    case BRACKET_OPEN:cout << "{ [ }" << endl;                                                      break;
    case BRACKET_CLOSE:cout << "{ ] }" << endl;                                                     break;
    case PARENTHESIS_OPEN:cout << "{ ( }" << endl;                                                  break;
    case PARENTHESIS_CLOSE:cout << "{ ) }" << endl;                                                 break;
    case CURLY_OPEN:cout << "{ { }" << endl;                                                        break;
    case CURLY_CLOSE:cout << "{ } }" << endl;                                                       break;
    case LINE_END:cout << "{ ; }" << endl;                                                          break;
    case COMMA:cout << "{ , }" << endl;                                                             break;
    case COLON:cout << "{ : }" << endl;                                                             break;
    case ASSIGN:cout << "{ " << getOperator(get<MultipleOperatorType>(token.value)) << "= }" << endl;break;
    case OPERATOR:cout << "{ " << getOperator(get<MultipleOperatorType>(token.value)) << " }" << endl;break;
    case ATR:cout << "@"<<endl;break;
    case SIZE_T:cout << get<AsmSize>(token.value).sz << endl;                                    break;
    default:cout << token.type << endl;                                                             break;
    }

}

inline void printTokens(const vector<Token>& tokens)
{
    for (const auto& t: tokens)
        printToken(t);
}