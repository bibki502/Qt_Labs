%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int yylex(void);
void yyerror(const char *s);

char *dup_str(const char *s) {
    size_t len = strlen(s);
    char *res = (char *)malloc(len + 1);
    if (res) {
        memcpy(res, s, len + 1);
    }
    return res;
}

static char *join_str(char *a, char *b) {
    size_t la = strlen(a);
    size_t lb = strlen(b);
    int need_space = (la > 0 && lb > 0 && a[la - 1] != '~' && b[0] != ',');
    char *res = (char *)malloc(la + lb + (need_space ? 2 : 1));
    strcpy(res, a);
    if (need_space) {
        strcat(res, " ");
    }
    strcat(res, b);
    free(a);
    free(b);
    return res;
}

static char current_access = '-';
static char *bases[32];
static int base_count = 0;
%}

%union {
    char *str;
}

%token CLASS STRUCT PUBLIC PRIVATE PROTECTED
%token <str> IDENT NUMBER
%token LBRACE RBRACE LPAREN RPAREN COLON SEMI COMMA ASSIGN STAR AMP TILDE LT GT OTHER

%type <str> decl_tokens decl_tok param_list param_tok

%%

program:
    /* пусто */
    | program top_item
    ;

top_item:
    class_decl
    | block
    | PUBLIC | PRIVATE | PROTECTED
    | IDENT      { free($1); }
    | NUMBER     { free($1); }
    | LPAREN | RPAREN | COLON | SEMI | COMMA
    | ASSIGN | STAR | AMP | TILDE | LT | GT | OTHER
    ;

class_kw:
    CLASS    { current_access = '-'; base_count = 0; }
    | STRUCT { current_access = '+'; base_count = 0; }
    ;

class_decl:
    class_kw IDENT SEMI
        { free($2); }
    | class_kw IDENT base_opt LBRACE {
        printf("CLASS %s\n", $2);
        for (int i = 0; i < base_count; ++i) {
            printf("BASE %s\n", bases[i]);
            free(bases[i]);
        }
        base_count = 0;
        free($2);
    } member_list RBRACE
    ;

base_opt:
    /* пусто */
    | COLON base_list
    ;

base_list:
    base_spec
    | base_list COMMA base_spec
    ;

base_spec:
    access_opt IDENT {
        if (base_count < 32) {
            bases[base_count++] = $2;
        } else {
            free($2);
        }
    }
    ;

access_opt:
    /* пусто */
    | PUBLIC
    | PRIVATE
    | PROTECTED
    ;

member_list:
    /* пусто */
    | member_list member
    ;

member:
    PUBLIC COLON      { current_access = '+'; }
    | PRIVATE COLON   { current_access = '-'; }
    | PROTECTED COLON { current_access = '#'; }
    | decl_tokens SEMI {
        printf("FIELD %c %s\n", current_access, $1);
        free($1);
    }
    | decl_tokens ASSIGN init_expr SEMI {
        printf("FIELD %c %s\n", current_access, $1);
        free($1);
    }
    | decl_tokens LPAREN param_list RPAREN method_tail {
        printf("METHOD %c %s(%s)\n", current_access, $1, $3);
        free($1);
        free($3);
    }
    | SEMI
    ;

decl_tokens:
    decl_tok                  { $$ = $1; }
    | decl_tokens decl_tok    { $$ = join_str($1, $2); }
    ;

decl_tok:
    IDENT     { $$ = $1; }
    | STAR    { $$ = dup_str("*"); }
    | AMP     { $$ = dup_str("&"); }
    | TILDE   { $$ = dup_str("~"); }
    | LT      { $$ = dup_str("<"); }
    | GT      { $$ = dup_str(">"); }
    ;

param_list:
    /* пусто */                { $$ = dup_str(""); }
    | param_tok                { $$ = $1; }
    | param_list param_tok     { $$ = join_str($1, $2); }
    ;

param_tok:
    IDENT     { $$ = $1; }
    | NUMBER  { $$ = $1; }
    | STAR    { $$ = dup_str("*"); }
    | AMP     { $$ = dup_str("&"); }
    | COMMA   { $$ = dup_str(","); }
    | ASSIGN  { $$ = dup_str("="); }
    | LT      { $$ = dup_str("<"); }
    | GT      { $$ = dup_str(">"); }
    | COLON   { $$ = dup_str(":"); }
    | OTHER   { $$ = dup_str(""); }
    ;

init_expr:
    /* пусто */
    | init_expr init_tok
    ;

init_tok:
    IDENT      { free($1); }
    | NUMBER   { free($1); }
    | block
    | LPAREN | RPAREN | COLON | COMMA
    | ASSIGN | STAR | AMP | TILDE | LT | GT | OTHER
    ;

method_tail:
    method_after SEMI
    | method_after block
    ;

method_after:
    /* пусто */
    | method_after method_after_tok
    ;

method_after_tok:
    IDENT      { free($1); }
    | NUMBER   { free($1); }
    | ASSIGN | COLON | COMMA | LPAREN | RPAREN
    | STAR | AMP | LT | GT | OTHER
    ;

block:
    LBRACE block_items RBRACE
    ;

block_items:
    /* пусто */
    | block_items block_item
    ;

block_item:
    block
    | CLASS | STRUCT | PUBLIC | PRIVATE | PROTECTED
    | IDENT    { free($1); }
    | NUMBER   { free($1); }
    | LPAREN | RPAREN | COLON | SEMI | COMMA
    | ASSIGN | STAR | AMP | TILDE | LT | GT | OTHER
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Parse error: %s\n", s);
}

int main(void) {
    return yyparse();
}