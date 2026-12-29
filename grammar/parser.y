
%skeleton "lalr1.cc"
%require "3.8"

%define api.namespace {hoihoi}
%define api.parser.class {Parser}
%define api.value.type variant
%define parse.error detailed

%code requires {
    #include "compiler/ast.hh"
    namespace hoihoi { class Lexer; }
}

%code {
    #include "compiler/lexer.hh"
    #include <cstdio>

    static int yylex(hoihoi::Parser::semantic_type* yylval, hoihoi::Lexer& lexer) {
        const int token = lexer.yylex(yylval);

        lexer.previous_line = lexer.token_line;
        if (token != 0) lexer.token_line = lexer.lineno(); // 0 = end of file

        return token;
    }
}

%lex-param   { hoihoi::Lexer& lexer }
%parse-param { hoihoi::Lexer& lexer }
%parse-param {
    std::vector<std::unique_ptr<hoihoi::ASTNode>>& ast
}

%token <hoihoi::int_t> INTEGER "integer"
%token <hoihoi::num_t> NUMBER "number"
%token <hoihoi::ternary_t> LOW "Low";
%token <hoihoi::ternary_t> NEUTRAL "Neutral";
%token <hoihoi::ternary_t> HIGH "High";
%token <std::string> IDENTIFIER "identifier" STRING "string"

%token SEMICOLON "';'"
%token END "'end'"
%token WHILE "'while'"
%token IF "'if'"
%token ELSE "'else'"
%token THEN "'then'"
%token TBEGIN "'begin'"
%token FUN "'fun'"
%token IS "'is'"
%token GLOBAL "'global'"
%token LPAREN "'('"
%token RPAREN "')'"
%token LBRACE "'{'"
%token RBRACE "'}'"
%token COMMA "','"
%token POP "'pop'"
%token PUSH "'push'"
%token NOT "'not'"
%token RETURN "'return'"
%token EQ "'=='"
%token NE "'!='"
%token PLUS "'+'"
%token MINUS "'-'"
%token STAR "'*'"
%token SLASH "'/'"
%token ASSIGN "'='"
%token ASSIGN_PLUS "'+='"
%token ASSIGN_MINUS "'-='"
%token ASSIGN_STAR "'*='"
%token ASSIGN_SLASH "'/='"

%nterm <std::vector<std::unique_ptr<hoihoi::ASTNode>>> program statements
%nterm <std::vector<std::unique_ptr<hoihoi::ASTNode>>> args
%nterm <std::vector<std::string>> args_def
%nterm <std::unordered_map<std::string, std::unique_ptr<hoihoi::ASTNode>>> kwargs
%nterm <std::unique_ptr<hoihoi::ASTNode>> stmt expr cluster call

%left NOT EQ NE IS
%left PLUS MINUS
%left STAR SLASH
%left POP PUSH

%precedence UMINUS

%start program

%%

program:
    statements
    {
        ast = std::move($1);
    }
;

statements:
    %empty
    {
        $$ = std::vector<std::unique_ptr<ASTNode>>{};
    }
    | statements stmt
    {
        $$ = std::move($1);
        $$.push_back(std::move($2));
    }
;

stmt:
    IDENTIFIER ASSIGN expr SEMICOLON
    {
        $$ = std::make_unique<hoihoi::ASTAssign>(
            std::move($1), std::move($3)
        );
    }
    | IDENTIFIER ASSIGN_PLUS expr SEMICOLON
    {
        $$ = std::make_unique<hoihoi::ASTAssign>(
            $1,
            std::make_unique<hoihoi::ASTBinarop>(
                hoihoi::Binarop::ADD,
                std::make_unique<hoihoi::ASTVar>($1),
                std::move($3)
            )
        );
    }
    | IDENTIFIER ASSIGN_MINUS expr SEMICOLON
    {
        $$ = std::make_unique<hoihoi::ASTAssign>(
            $1,
            std::make_unique<hoihoi::ASTBinarop>(
                hoihoi::Binarop::SUB,
                std::make_unique<hoihoi::ASTVar>($1),
                std::move($3)
            )
        );
    }
    | IDENTIFIER ASSIGN_STAR expr SEMICOLON
    {
        $$ = std::make_unique<hoihoi::ASTAssign>(
            $1,
            std::make_unique<hoihoi::ASTBinarop>(
                hoihoi::Binarop::MUL,
                std::make_unique<hoihoi::ASTVar>($1),
                std::move($3)
            )
        );
    }
    | IDENTIFIER ASSIGN_SLASH expr SEMICOLON
    {
        $$ = std::make_unique<hoihoi::ASTAssign>(
            $1,
            std::make_unique<hoihoi::ASTBinarop>(
                hoihoi::Binarop::DIV,
                std::make_unique<hoihoi::ASTVar>($1),
                std::move($3)
            )
        );
    }
    | call SEMICOLON
    {
        $$ = std::move($1);
    }
    | IF expr THEN statements END
    {
        $$ = std::make_unique<hoihoi::ASTIf>(
            std::move($2), std::move($4)
        );
    }
    | IF expr THEN statements ELSE statements END
    {
        $$ = std::make_unique<hoihoi::ASTIf>(
            std::move($2), std::move($4), std::move($6)
        );
    }
    | WHILE expr TBEGIN statements END
    {
        $$ = std::make_unique<hoihoi::ASTWhile>(
            std::move($2), std::move($4)
        );
    }
    | FUN IDENTIFIER LPAREN RPAREN TBEGIN statements END
    {
        $$ = std::make_unique<hoihoi::ASTDef>(
            std::move($2), std::move($6)
        );
    }
    | FUN IDENTIFIER LPAREN args_def RPAREN TBEGIN statements END
    {
        $$ = std::make_unique<hoihoi::ASTDef>(
            std::move($2), std::move($4), std::move($7)
        );
    }
    | GLOBAL args_def SEMICOLON { $$ = std::make_unique<hoihoi::ASTGlobal>(std::move($2)); }
    | RETURN SEMICOLON { $$ = std::make_unique<hoihoi::ASTReturn>(); }
    | RETURN expr SEMICOLON { $$ = std::make_unique<hoihoi::ASTReturn>(std::move($2)); }
    ;
;

expr:
    expr EQ expr
    {
        $$ = std::make_unique<hoihoi::ASTBinarop>(
            hoihoi::Binarop::EQ,
            std::move($1), std::move($3)
        );
    }
    |
    expr NE expr
    {
        $$ = std::make_unique<hoihoi::ASTBinarop>(
            hoihoi::Binarop::NE,
            std::move($1), std::move($3)
        );
    }
    |
    expr PLUS expr
    {
        $$ = std::make_unique<hoihoi::ASTBinarop>(
            hoihoi::Binarop::ADD,
            std::move($1), std::move($3)
        );
    }
    | expr MINUS expr
    {
        $$ = std::make_unique<hoihoi::ASTBinarop>(
            hoihoi::Binarop::SUB,
            std::move($1), std::move($3)
        );
    }
    | expr STAR expr
    {
        $$ = std::make_unique<hoihoi::ASTBinarop>(
            hoihoi::Binarop::MUL,
            std::move($1), std::move($3)
        );
    }
    | expr SLASH expr
    {
        $$ = std::make_unique<hoihoi::ASTBinarop>(
            hoihoi::Binarop::DIV,
            std::move($1), std::move($3)
        );
    }
    | expr IS expr {
        $$ = std::make_unique<hoihoi::ASTBinarop>(
            hoihoi::Binarop::IS,
            std::move($1), std::move($3)
        );
    }
    | NOT expr  { $$ = std::make_unique<hoihoi::ASTUnarop>(hoihoi::Unarop::NOT, std::move($2)); }
    | POP expr  { $$ = std::make_unique<hoihoi::ASTUnarop>(hoihoi::Unarop::POP, std::move($2)); }
    | expr PUSH expr
    {
        $$ = std::make_unique<hoihoi::ASTBinarop>(
            hoihoi::Binarop::PUSH,
            std::move($1), std::move($3)
        );
    }
    | call { $$ = std::move($1); }
    | cluster { $$ = std::move($1); }
    | LPAREN expr RPAREN
    {
        $$ = std::move($2);
    }
    | LOW { $$ = std::make_unique<hoihoi::ASTTerminal>($1); }
    | NEUTRAL { $$ = std::make_unique<hoihoi::ASTTerminal>($1); }
    | HIGH { $$ = std::make_unique<hoihoi::ASTTerminal>($1); }
    | IDENTIFIER
    {
        $$ = std::make_unique<hoihoi::ASTVar>(
            std::move($1)
        );
    }
    | INTEGER
    {
        $$ = std::make_unique<hoihoi::ASTTerminal>($1);
    }
    | NUMBER
    {
        $$ = std::make_unique<hoihoi::ASTTerminal>($1);
    }
    | STRING
    {
        $$ = std::make_unique<hoihoi::ASTTerminal>(
            std::move($1)
        );
    }
;

cluster:
    LBRACE RBRACE       { $$ = std::make_unique<hoihoi::ASTCluster>(); }
    | LBRACE args RBRACE { $$ = std::make_unique<hoihoi::ASTCluster>(std::move($2)); }
    | MINUS LBRACE args RBRACE %prec UMINUS { $$ = std::make_unique<hoihoi::ASTCluster>(std::move($3), true); }
    ;

call:
    IDENTIFIER LPAREN RPAREN
    {
        $$ = std::make_unique<hoihoi::ASTCall>(
            std::move($1),
            std::vector<std::unique_ptr<hoihoi::ASTNode>>{}
        );
    }
    | IDENTIFIER LPAREN args RPAREN
    {
        $$ = std::make_unique<hoihoi::ASTCall>(
            std::move($1), std::move($3)
        );
    }
    | IDENTIFIER LPAREN kwargs RPAREN
    {
        $$ = std::make_unique<hoihoi::ASTCall>(
            std::move($1), std::move($3)
        );
    }
    | IDENTIFIER LPAREN args COMMA kwargs RPAREN
    {
        $$ = std::make_unique<hoihoi::ASTCall>(
            std::move($1), std::move($3), std::move($5)
        );
    }
;

args_def:
    IDENTIFIER
    {
        $$ = std::vector<std::string>{};
        $$.push_back(std::move($1));
    }
    | args_def COMMA IDENTIFIER
    {
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
    ;

args:
    expr
    {
        $$ = std::vector<std::unique_ptr<ASTNode>>{};
        $$.push_back(std::move($1));
    }
    | args COMMA expr
    {
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
;

kwargs:
    IDENTIFIER ASSIGN expr
    {
        $$ = std::unordered_map<std::string, std::unique_ptr<ASTNode>>{};
        $$.insert_or_assign(
            std::move($1), std::move($3)
        );
    }
    | kwargs COMMA IDENTIFIER ASSIGN expr
    {
        $$ = std::move($1);
        $$.insert_or_assign(
            std::move($3), std::move($5)
        );
    }
;

%%

void hoihoi::Parser::error(const std::string& msg) {
    std::fprintf(stderr, "Syntax error at line %d: %s", lexer.token_line,
                 msg.compare(0, 14, "syntax error, ") == 0 ? msg.c_str() + 14 : msg.c_str());

    // A missing ';' or 'end' is only noticed on the next token
    if (lexer.previous_line < lexer.token_line)
        std::fprintf(stderr, " (check the end of line %d)", lexer.previous_line);

    std::fprintf(stderr, "\n");
}
