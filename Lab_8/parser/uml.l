%option noyywrap
%option nounput
%option noinput

%{
#include "uml.tab.h"
extern char *dup_str(const char *s);
%}

%%

^[ \t]*#[^\n]*              { /* пропускаем #include, #define и т.д. */ }
"//".*                      { /* однострочный комментарий */ }
"/*"([^*]|\*+[^*/])*\*+"/"  { /* многострочный комментарий */ }
\"([^"\\]|\\.)*\"           { return OTHER; }
\'([^'\\]|\\.)*\'           { return OTHER; }

"class"                     { return CLASS; }
"struct"                    { return STRUCT; }
"public"                    { return PUBLIC; }
"private"                   { return PRIVATE; }
"protected"                 { return PROTECTED; }

[a-zA-Z_][a-zA-Z0-9_]*(::[a-zA-Z_][a-zA-Z0-9_]*)* {
    yylval.str = dup_str(yytext);
    return IDENT;
}

[0-9]+(\.[0-9]+)?           {
    yylval.str = dup_str(yytext);
    return NUMBER;
}

"{"                         { return LBRACE; }
"}"                         { return RBRACE; }
"("                         { return LPAREN; }
")"                         { return RPAREN; }
":"                         { return COLON; }
";"                         { return SEMI; }
","                         { return COMMA; }
"="                         { return ASSIGN; }
"*"                         { return STAR; }
"&"                         { return AMP; }
"~"                         { return TILDE; }
"<"                         { return LT; }
">"                         { return GT; }

[ \t\r\n]+                  { /* пробелы и переносы строк */ }
.                           { return OTHER; }

%%