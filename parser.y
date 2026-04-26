%{
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "frontend.hpp"

int yylex();
void yyerror(const char* s);

extern int token_line;
extern int token_column;
extern std::string current_token_text;

vlang::Program* g_program = nullptr;

static vlang::SourceLocation make_loc() {
    return vlang::SourceLocation{token_line, token_column};
}

static char* dup_string(const std::string& value) {
    char* out = static_cast<char*>(std::malloc(value.size() + 1));
    std::memcpy(out, value.c_str(), value.size() + 1);
    return out;
}
%}

%code requires {
#include <vector>
#include "frontend.hpp"
}

%union {
    char* str;
    vlang::Expr* expr;
    vlang::Stmt* stmt;
    vlang::BlockStmt* block;
    vlang::TopLevel* top;
    vlang::Program* program;
    vlang::ForClause* for_clause;
    vlang::Parameter* param;
    vlang::StructField* struct_field;
    vlang::StructFieldInit* struct_field_init;
    std::vector<vlang::Expr*>* exprs;
    std::vector<vlang::Stmt*>* stmts;
    std::vector<vlang::TopLevel*>* tops;
    std::vector<vlang::Parameter>* params;
    std::vector<vlang::StructField>* struct_fields;
    std::vector<vlang::StructFieldInit>* struct_field_inits;
}

%token <str> ID NUMBER STRING BOOL
%token MUT IF ELSE FOR RETURN FN MODULE IMPORT BREAK CONTINUE STRUCT
%token EQ NE LE GE AND OR DECL_ASSIGN SEP ARRAY_PREFIX

%type <expr> expr primary postfix array_literal struct_literal
%type <stmt> stmt decl assign return_stmt if_stmt for_stmt expr_stmt break_stmt continue_stmt else_clause
%type <stmt> simple_stmt simple_stmt_opt
%type <block> block
%type <top> top_item module_decl import_decl function_decl struct_decl
%type <program> program
%type <exprs> arg_list_opt arg_list array_elements_opt array_elements
%type <stmts> stmt_list block_contents_opt
%type <tops> top_items maybe_top_items
%type <params> param_list_opt param_list
%type <param> param
%type <for_clause> for_clause
%type <struct_fields> struct_field_list struct_field_list_opt
%type <struct_field> struct_field
%type <struct_field_inits> struct_field_init_list struct_field_init_list_opt
%type <struct_field_init> struct_field_init
%type <str> type_spec return_type_opt

%left OR
%left AND
%left EQ NE
%left '<' '>' LE GE
%left '+' '-'
%left '*' '/' '%'
%right '!' UMINUS UPLUS

%%

program
    : separators_opt maybe_top_items
      {
          $$ = new vlang::Program($2);
          g_program = $$;
      }
    ;

maybe_top_items
    : /* empty */
      { $$ = new std::vector<vlang::TopLevel*>(); }
    | top_items separators_opt
      { $$ = $1; }
    ;

top_items
    : top_item
      {
          $$ = new std::vector<vlang::TopLevel*>();
          $$->push_back($1);
      }
    | top_items separator_run top_item
      {
          $$ = $1;
          $$->push_back($3);
      }
    ;

top_item
    : module_decl { $$ = $1; }
    | import_decl { $$ = $1; }
    | struct_decl { $$ = $1; }
    | function_decl { $$ = $1; }
    | stmt
      { $$ = new vlang::StmtTopLevel($1, $1->loc); }
    ;

module_decl
    : MODULE ID
      {
          $$ = new vlang::ModuleDecl($2, make_loc());
          std::free($2);
      }
    ;

import_decl
    : IMPORT ID
      {
          $$ = new vlang::ImportDecl($2, make_loc());
          std::free($2);
      }
    ;

struct_decl
    : STRUCT ID '{' separators_opt struct_field_list_opt '}'
      {
          $$ = new vlang::StructDecl($2, $5, make_loc());
          std::free($2);
      }
    ;

struct_field_list_opt
    : /* empty */
      { $$ = new std::vector<vlang::StructField>(); }
    | struct_field_list separators_opt
      { $$ = $1; }
    ;

struct_field_list
    : struct_field
      {
          $$ = new std::vector<vlang::StructField>();
          $$->push_back(*$1);
          delete $1;
      }
    | struct_field_list separator_run struct_field
      {
          $$ = $1;
          $$->push_back(*$3);
          delete $3;
      }
    ;

struct_field
    : ID type_spec
      {
          $$ = new vlang::StructField();
          $$->loc = make_loc();
          $$->name = $1;
          $$->type_name = $2;
          std::free($1);
          std::free($2);
      }
    ;

function_decl
    : FN ID '(' param_list_opt ')' return_type_opt block
      {
          $$ = new vlang::FunctionDecl($2, nullptr, $4, $6 ? $6 : "", $7, make_loc());
          std::free($2);
          if ($6 != nullptr) {
              std::free($6);
          }
      }
    | FN '(' param ')' ID '(' param_list_opt ')' return_type_opt block
      {
          $$ = new vlang::FunctionDecl($5, $3, $7, $9 ? $9 : "", $10, make_loc());
          std::free($5);
          if ($9 != nullptr) {
              std::free($9);
          }
      }
    ;

param_list_opt
    : /* empty */
      { $$ = new std::vector<vlang::Parameter>(); }
    | param_list
      { $$ = $1; }
    ;

param_list
    : param
      {
          $$ = new std::vector<vlang::Parameter>();
          $$->push_back(*$1);
          delete $1;
      }
    | param_list ',' param
      {
          $$ = $1;
          $$->push_back(*$3);
          delete $3;
      }
    ;

param
    : ID type_spec
      {
          $$ = new vlang::Parameter();
          $$->loc = make_loc();
          $$->name = $1;
          $$->type_name = $2;
          std::free($1);
          std::free($2);
      }
    | MUT ID type_spec
      {
          $$ = new vlang::Parameter();
          $$->loc = make_loc();
          $$->is_mut = true;
          $$->name = $2;
          $$->type_name = $3;
          std::free($2);
          std::free($3);
      }
    ;

return_type_opt
    : /* empty */
      { $$ = nullptr; }
    | type_spec
      { $$ = $1; }
    ;

type_spec
    : ID
      { $$ = $1; }
    | ARRAY_PREFIX type_spec
      {
          std::string composed = "[]";
          composed += $2;
          $$ = dup_string(composed);
          std::free($2);
      }
    ;

block
    : '{' separators_opt block_contents_opt '}'
      { $$ = new vlang::BlockStmt($3, make_loc()); }
    ;

block_contents_opt
    : /* empty */
      { $$ = new std::vector<vlang::Stmt*>(); }
    | stmt_list separators_opt
      { $$ = $1; }
    ;

stmt_list
    : stmt
      {
          $$ = new std::vector<vlang::Stmt*>();
          $$->push_back($1);
      }
    | stmt_list separator_run stmt
      {
          $$ = $1;
          $$->push_back($3);
      }
    ;

stmt
    : decl { $$ = $1; }
    | assign { $$ = $1; }
    | return_stmt { $$ = $1; }
    | if_stmt { $$ = $1; }
    | for_stmt { $$ = $1; }
    | expr_stmt { $$ = $1; }
    | break_stmt { $$ = $1; }
    | continue_stmt { $$ = $1; }
    | block { $$ = $1; }
    ;

simple_stmt
    : decl { $$ = $1; }
    | assign { $$ = $1; }
    | expr_stmt { $$ = $1; }
    ;

simple_stmt_opt
    : /* empty */
      { $$ = nullptr; }
    | simple_stmt
      { $$ = $1; }
    ;

decl
    : MUT ID DECL_ASSIGN expr
      {
          $$ = new vlang::VarDeclStmt(true, $2, "", $4, make_loc());
          std::free($2);
      }
    | ID DECL_ASSIGN expr
      {
          $$ = new vlang::VarDeclStmt(false, $1, "", $3, make_loc());
          std::free($1);
      }
    | MUT ID type_spec '=' expr
      {
          $$ = new vlang::VarDeclStmt(true, $2, $3, $5, make_loc());
          std::free($2);
          std::free($3);
      }
    | ID type_spec '=' expr
      {
          $$ = new vlang::VarDeclStmt(false, $1, $2, $4, make_loc());
          std::free($1);
          std::free($2);
      }
    ;

assign
    : postfix '=' expr
      { $$ = new vlang::AssignStmt($1, $3, make_loc()); }
    ;

return_stmt
    : RETURN
      { $$ = new vlang::ReturnStmt(nullptr, make_loc()); }
    | RETURN expr
      { $$ = new vlang::ReturnStmt($2, make_loc()); }
    ;

if_stmt
    : IF '(' expr ')' block
      { $$ = new vlang::IfStmt($3, $5, nullptr, make_loc()); }
    | IF '(' expr ')' block ELSE else_clause
      { $$ = new vlang::IfStmt($3, $5, $7, make_loc()); }
    ;

else_clause
    : if_stmt { $$ = $1; }
    | block { $$ = $1; }
    ;

for_stmt
    : FOR block
      { $$ = new vlang::ForStmt(nullptr, nullptr, nullptr, $2, make_loc()); }
    | FOR '(' expr ')' block
      { $$ = new vlang::ForStmt(nullptr, $3, nullptr, $5, make_loc()); }
    | FOR for_clause block
      {
          $$ = new vlang::ForStmt($2->init, $2->condition, $2->update, $3, make_loc());
          delete $2;
      }
    ;

for_clause
    : simple_stmt_opt SEP expr SEP simple_stmt_opt
      {
          $$ = new vlang::ForClause();
          $$->init = $1;
          $$->condition = $3;
          $$->update = $5;
      }
    | simple_stmt_opt SEP SEP simple_stmt_opt
      {
          $$ = new vlang::ForClause();
          $$->init = $1;
          $$->condition = nullptr;
          $$->update = $4;
      }
    ;

break_stmt
    : BREAK
      { $$ = new vlang::BreakStmt(make_loc()); }
    ;

continue_stmt
    : CONTINUE
      { $$ = new vlang::ContinueStmt(make_loc()); }
    ;

expr_stmt
    : expr
      { $$ = new vlang::ExprStmt($1, $1->loc); }
    ;

arg_list_opt
    : /* empty */
      { $$ = new std::vector<vlang::Expr*>(); }
    | arg_list
      { $$ = $1; }
    ;

arg_list
    : expr
      {
          $$ = new std::vector<vlang::Expr*>();
          $$->push_back($1);
      }
    | arg_list ',' expr
      {
          $$ = $1;
          $$->push_back($3);
      }
    ;

array_elements_opt
    : /* empty */
      { $$ = new std::vector<vlang::Expr*>(); }
    | array_elements
      { $$ = $1; }
    ;

array_elements
    : expr
      {
          $$ = new std::vector<vlang::Expr*>();
          $$->push_back($1);
      }
    | array_elements ',' expr
      {
          $$ = $1;
          $$->push_back($3);
      }
    ;

struct_field_init_list_opt
    : /* empty */
      { $$ = new std::vector<vlang::StructFieldInit>(); }
    | struct_field_init_list
      { $$ = $1; }
    ;

struct_field_init_list
    : struct_field_init
      {
          $$ = new std::vector<vlang::StructFieldInit>();
          $$->push_back(*$1);
          delete $1;
      }
    | struct_field_init_list ',' struct_field_init
      {
          $$ = $1;
          $$->push_back(*$3);
          delete $3;
      }
    ;

struct_field_init
    : ID ':' expr
      {
          $$ = new vlang::StructFieldInit();
          $$->loc = make_loc();
          $$->name = $1;
          $$->value = $3;
          std::free($1);
      }
    ;

expr
    : expr '+' expr
      { $$ = new vlang::BinaryExpr("+", $1, $3, $1->loc); }
    | expr '-' expr
      { $$ = new vlang::BinaryExpr("-", $1, $3, $1->loc); }
    | expr '*' expr
      { $$ = new vlang::BinaryExpr("*", $1, $3, $1->loc); }
    | expr '/' expr
      { $$ = new vlang::BinaryExpr("/", $1, $3, $1->loc); }
    | expr '%' expr
      { $$ = new vlang::BinaryExpr("%", $1, $3, $1->loc); }
    | expr EQ expr
      { $$ = new vlang::BinaryExpr("==", $1, $3, $1->loc); }
    | expr NE expr
      { $$ = new vlang::BinaryExpr("!=", $1, $3, $1->loc); }
    | expr '<' expr
      { $$ = new vlang::BinaryExpr("<", $1, $3, $1->loc); }
    | expr '>' expr
      { $$ = new vlang::BinaryExpr(">", $1, $3, $1->loc); }
    | expr LE expr
      { $$ = new vlang::BinaryExpr("<=", $1, $3, $1->loc); }
    | expr GE expr
      { $$ = new vlang::BinaryExpr(">=", $1, $3, $1->loc); }
    | expr AND expr
      { $$ = new vlang::BinaryExpr("&&", $1, $3, $1->loc); }
    | expr OR expr
      { $$ = new vlang::BinaryExpr("||", $1, $3, $1->loc); }
    | '!' expr
      { $$ = new vlang::UnaryExpr("!", $2, $2->loc); }
    | '-' expr %prec UMINUS
      { $$ = new vlang::UnaryExpr("-", $2, $2->loc); }
    | '+' expr %prec UPLUS
      { $$ = new vlang::UnaryExpr("+", $2, $2->loc); }
    | postfix
      { $$ = $1; }
    ;

postfix
    : primary
      { $$ = $1; }
    | postfix '(' arg_list_opt ')'
      { $$ = new vlang::CallExpr($1, $3, $1->loc); }
    | postfix '[' expr ']'
      { $$ = new vlang::IndexExpr($1, $3, $1->loc); }
    | postfix '.' ID
      {
          $$ = new vlang::MemberExpr($1, $3, $1->loc);
          std::free($3);
      }
    ;

array_literal
    : '[' array_elements_opt ']'
      { $$ = new vlang::ArrayLiteralExpr($2, make_loc()); }
    ;

primary
    : ID
      {
          $$ = new vlang::IdentExpr($1, make_loc());
          std::free($1);
      }
    | NUMBER
      {
          std::string kind = std::string($1).find('.') != std::string::npos ? "f64" : "int";
          $$ = new vlang::LiteralExpr($1, kind, make_loc());
          std::free($1);
      }
    | STRING
      {
          $$ = new vlang::LiteralExpr($1, "string", make_loc());
          std::free($1);
      }
    | BOOL
      {
          $$ = new vlang::LiteralExpr($1, "bool", make_loc());
          std::free($1);
      }
    | '(' expr ')'
      { $$ = $2; }
    | array_literal
      { $$ = $1; }
    | struct_literal
      { $$ = $1; }
    ;

struct_literal
    : ID '{' struct_field_init_list_opt '}'
      {
          $$ = new vlang::StructLiteralExpr($1, $3, make_loc());
          std::free($1);
      }
    ;

separators_opt
    : /* empty */
    | separator_run
    ;

separator_run
    : SEP
    | separator_run SEP
    ;

%%

void yyerror(const char* s) {
    std::cerr << "parse error at line " << token_line << ", col " << token_column;
    if (!current_token_text.empty()) {
        std::cerr << " near '" << current_token_text << "'";
    }
    std::cerr << ": " << s << '\n';
}

int main() {
    if (yyparse() != 0 || g_program == nullptr) {
        delete g_program;
        g_program = nullptr;
        return 1;
    }

    vlang::SemanticAnalyzer analyzer;
    bool ok = analyzer.analyze(g_program);
    if (!ok) {
        for (const std::string& error : analyzer.errors()) {
            std::cerr << error << '\n';
        }
        delete g_program;
        g_program = nullptr;
        return 1;
    }

    std::cout << "Parse and semantic analysis succeeded.\n";
    delete g_program;
    g_program = nullptr;
    return 0;
}
