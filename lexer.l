%option noyywrap

%{
#include <cstdlib>
#include <string>

#include "parser.tab.h"

int line_no = 1;
int column_no = 1;
int token_line = 1;
int token_column = 1;

std::string current_token_text;

static int paren_depth = 0;
static int bracket_depth = 0;
static bool can_insert_sep = false;

static int emit_token(int token) {
    token_line = line_no;
    token_column = column_no;
    current_token_text = yytext;
    column_no += yyleng;

    switch (token) {
        case ID:
        case NUMBER:
        case STRING:
        case BOOL:
        case BREAK:
        case CONTINUE:
        case RETURN:
            can_insert_sep = true;
            break;
        default:
            can_insert_sep = false;
            break;
    }

    return token;
}

static int emit_char(int ch) {
    token_line = line_no;
    token_column = column_no;
    current_token_text = yytext;
    column_no += yyleng;
    can_insert_sep = (ch == ')' || ch == ']' || ch == '}');
    return ch;
}
%}

%%

"module"              { return emit_token(MODULE); }
"import"              { return emit_token(IMPORT); }
"fn"                  { return emit_token(FN); }
"mut"                 { return emit_token(MUT); }
"if"                  { return emit_token(IF); }
"else"                { return emit_token(ELSE); }
"for"                 { return emit_token(FOR); }
"return"              { return emit_token(RETURN); }
"break"               { return emit_token(BREAK); }
"continue"            { return emit_token(CONTINUE); }
"struct"              { return emit_token(STRUCT); }

"true"|"false"        {
                          yylval.str = strdup(yytext);
                          return emit_token(BOOL);
                      }

":="                  { return emit_token(DECL_ASSIGN); }
"[]"                  { return emit_token(ARRAY_PREFIX); }
"=="                  { return emit_token(EQ); }
"!="                  { return emit_token(NE); }
"<="                  { return emit_token(LE); }
">="                  { return emit_token(GE); }
"&&"                  { return emit_token(AND); }
"||"                  { return emit_token(OR); }

[0-9]+"."[0-9]+       {
                          yylval.str = strdup(yytext);
                          return emit_token(NUMBER);
                      }
[0-9]+                {
                          yylval.str = strdup(yytext);
                          return emit_token(NUMBER);
                      }

\"([^\\\n"]|\\.)*\"   {
                          yylval.str = strdup(yytext);
                          return emit_token(STRING);
                      }
\'([^\\\n']|\\.)*\'   {
                          yylval.str = strdup(yytext);
                          return emit_token(STRING);
                      }

[a-zA-Z_][a-zA-Z0-9_]* {
                          yylval.str = strdup(yytext);
                          return emit_token(ID);
                      }

"//"[^\n]*            { column_no += yyleng; }
"/*"([^*]|\*+[^*/])*\*+"/" {
                          for (int i = 0; i < yyleng; ++i) {
                              if (yytext[i] == '\n') {
                                  line_no++;
                                  column_no = 1;
                              } else {
                                  column_no++;
                              }
                          }
                      }

[ \t\r]+              { column_no += yyleng; }
\n+                   {
                          int count = yyleng;
                          if (paren_depth == 0 && bracket_depth == 0 && can_insert_sep) {
                              token_line = line_no;
                              token_column = column_no;
                              current_token_text = "\\n";
                              line_no += count;
                              column_no = 1;
                              can_insert_sep = false;
                              return SEP;
                          }
                          line_no += count;
                          column_no = 1;
                      }

"("                   { paren_depth++; return emit_char('('); }
")"                   { if (paren_depth > 0) paren_depth--; return emit_char(')'); }
"["                   { bracket_depth++; return emit_char('['); }
"]"                   { if (bracket_depth > 0) bracket_depth--; return emit_char(']'); }
"{"                   { return emit_char('{'); }
"}"                   { return emit_char('}'); }
";"                   {
                          token_line = line_no;
                          token_column = column_no;
                          current_token_text = yytext;
                          column_no += yyleng;
                          can_insert_sep = false;
                          return SEP;
                      }

[.,:+\-*/%<>!=]       { return emit_char(yytext[0]); }

.                     {
                          token_line = line_no;
                          token_column = column_no;
                          current_token_text = yytext;
                          column_no += yyleng;
                          return yytext[0];
                      }

%%
