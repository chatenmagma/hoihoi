#pragma once
 
#include "parser.tab.hh"
 
#if !defined(yyFlexLexerOnce)
#include <FlexLexer.h>
#endif
 
#include <istream>
 
namespace hoihoi {
 
    class Lexer : public yyFlexLexer {
    public:
        explicit Lexer(std::istream* in)
            : yyFlexLexer(in) {}
 
        using yyFlexLexer::yylex;
        int yylex(Parser::semantic_type* yylval);
    };
 
}
 