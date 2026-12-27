%{
#include <string>
#include <cstdio>

#include "config.h"
#include "compiler/lexer.hh"

#undef YY_DECL
#define YY_DECL int hoihoi::Lexer::yylex(hoihoi::Parser::semantic_type* yylval)
%}

%option c++
%option yyclass="hoihoi::Lexer"
%option noyywrap
%option nodefault
%option never-interactive

%%

[ \t\r\n]+    ;

"("     { return hoihoi::Parser::token::LPAREN; }
")"     { return hoihoi::Parser::token::RPAREN; }
"{"     { return hoihoi::Parser::token::LBRACE; }
"}"     { return hoihoi::Parser::token::RBRACE; }

"+="    { return hoihoi::Parser::token::ASSIGN_PLUS; }
"-="    { return hoihoi::Parser::token::ASSIGN_MINUS; }
"*="    { return hoihoi::Parser::token::ASSIGN_STAR; }
"/="    { return hoihoi::Parser::token::ASSIGN_SLASH; }
"="     { return hoihoi::Parser::token::ASSIGN; }

"+"     { return hoihoi::Parser::token::PLUS; }
"-"     { return hoihoi::Parser::token::MINUS; }
"*"     { return hoihoi::Parser::token::STAR; }
"/"     { return hoihoi::Parser::token::SLASH; }

"not"|"NOT"             { return hoihoi::Parser::token::NOT; }

"=="|"equals"|"EQUALS"  { return hoihoi::Parser::token::EQ; }
"!="                    { return hoihoi::Parser::token::NE; }

";"     { return hoihoi::Parser::token::SEMICOLON; }
","     { return hoihoi::Parser::token::COMMA; }

"end"|"END"       { return hoihoi::Parser::token::END; }
"if"|"IF"         { return hoihoi::Parser::token::IF; }
"else"|"ELSE"     { return hoihoi::Parser::token::ELSE; }
"begin"|"BEGIN"   { return hoihoi::Parser::token::TBEGIN; }
"then"|"THEN"     { return hoihoi::Parser::token::THEN; }
"while"|"WHILE"   { return hoihoi::Parser::token::WHILE; }

"pop"|"POP"       { return hoihoi::Parser::token::POP; }
"push"|"PUSH"     { return hoihoi::Parser::token::PUSH; }

\"([^\"\\]|\\.)*\" {
    yylval->emplace<std::string>(yytext + 1, yyleng - 2);
    return hoihoi::Parser::token::STRING;
}

\'([^\'\\]|\\.)*\' {
    yylval->emplace<std::string>(yytext + 1, yyleng - 2);
    return hoihoi::Parser::token::STRING;
}

[-+]?[0-9]+[iI] {
    yylval->emplace<hoihoi::int_t>(
        static_cast<hoihoi::int_t>(
            std::stoll(std::string(yytext, yyleng - 1))
        )
    );
    return hoihoi::Parser::token::INTEGER;
}

[-+]?[0-9]+(\.[0-9]+([eE][-+]?[0-9]+)?|[eE][-+]?[0-9]+)? {
    yylval->emplace<hoihoi::num_t>(
        std::stod(std::string(yytext, yyleng))
    );
    return hoihoi::Parser::token::NUMBER;
}

[a-zA-Z_][a-zA-Z_0-9]* {
    yylval->emplace<std::string>(yytext);
    return hoihoi::Parser::token::IDENTIFIER;
}

. {
    std::fprintf(stderr, "Unexpected character: %s\n", yytext);
    return hoihoi::Parser::token::YYerror;
}

%%
