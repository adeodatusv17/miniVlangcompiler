#ifndef VLANG_FRONTEND_HPP
#define VLANG_FRONTEND_HPP

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace vlang {

struct SourceLocation {
    int line = 1;
    int column = 1;
};

struct Node {
    explicit Node(SourceLocation location = {}) : loc(location) {}
    virtual ~Node() = default;
    SourceLocation loc;
};

struct Expr : Node {
    using Node::Node;
    ~Expr() override = default;
};

struct LiteralExpr : Expr {
    LiteralExpr(std::string text, std::string kind, SourceLocation location);
    std::string value;
    std::string literal_type;
};

struct IdentExpr : Expr {
    IdentExpr(std::string ident, SourceLocation location);
    std::string name;
};

struct UnaryExpr : Expr {
    UnaryExpr(std::string op_name, Expr* operand_expr, SourceLocation location);
    ~UnaryExpr() override;
    std::string op;
    Expr* operand;
};

struct BinaryExpr : Expr {
    BinaryExpr(std::string op_name, Expr* lhs, Expr* rhs, SourceLocation location);
    ~BinaryExpr() override;
    std::string op;
    Expr* left;
    Expr* right;
};

struct CallExpr : Expr {
    CallExpr(Expr* callee_expr, std::vector<Expr*>* arguments, SourceLocation location);
    ~CallExpr() override;
    Expr* callee;
    std::vector<Expr*> args;
};

struct ArrayLiteralExpr : Expr {
    ArrayLiteralExpr(std::vector<Expr*>* elements, SourceLocation location);
    ~ArrayLiteralExpr() override;
    std::vector<Expr*> elements;
};

struct IndexExpr : Expr {
    IndexExpr(Expr* base_expr, Expr* index_expr, SourceLocation location);
    ~IndexExpr() override;
    Expr* base;
    Expr* index;
};

struct MemberExpr : Expr {
    MemberExpr(Expr* base_expr, std::string member_name, SourceLocation location);
    ~MemberExpr() override;
    Expr* base;
    std::string member;
};

struct StructFieldInit {
    SourceLocation loc;
    std::string name;
    Expr* value = nullptr;
};

struct StructLiteralExpr : Expr {
    StructLiteralExpr(std::string struct_name,
                      std::vector<StructFieldInit>* field_initializers,
                      SourceLocation location);
    ~StructLiteralExpr() override;
    std::string type_name;
    std::vector<StructFieldInit> fields;
};

struct Stmt : Node {
    using Node::Node;
    ~Stmt() override = default;
};

struct BlockStmt : Stmt {
    BlockStmt(std::vector<Stmt*>* statements, SourceLocation location);
    ~BlockStmt() override;
    std::vector<Stmt*> statements;
};

struct VarDeclStmt : Stmt {
    VarDeclStmt(bool mutable_flag,
                std::string ident,
                std::string declared,
                Expr* initializer,
                SourceLocation location);
    ~VarDeclStmt() override;
    bool is_mut;
    std::string name;
    std::string explicit_type;
    Expr* init;
};

struct AssignStmt : Stmt {
    AssignStmt(Expr* target_expr, Expr* value_expr, SourceLocation location);
    ~AssignStmt() override;
    Expr* target;
    Expr* value;
};

struct ExprStmt : Stmt {
    ExprStmt(Expr* expr_value, SourceLocation location);
    ~ExprStmt() override;
    Expr* expr;
};

struct ReturnStmt : Stmt {
    ReturnStmt(Expr* value_expr, SourceLocation location);
    ~ReturnStmt() override;
    Expr* value;
};

struct IfStmt : Stmt {
    IfStmt(Expr* cond, BlockStmt* then_stmt, Stmt* else_stmt, SourceLocation location);
    ~IfStmt() override;
    Expr* condition;
    BlockStmt* then_branch;
    Stmt* else_branch;
};

struct ForClause {
    Stmt* init = nullptr;
    Expr* condition = nullptr;
    Stmt* update = nullptr;
};

struct ForStmt : Stmt {
    ForStmt(Stmt* init_stmt,
            Expr* cond,
            Stmt* update_stmt,
            BlockStmt* body_stmt,
            SourceLocation location);
    ~ForStmt() override;
    Stmt* init;
    Expr* condition;
    Stmt* update;
    BlockStmt* body;
};

struct BreakStmt : Stmt {
    explicit BreakStmt(SourceLocation location);
};

struct ContinueStmt : Stmt {
    explicit ContinueStmt(SourceLocation location);
};

struct Parameter {
    SourceLocation loc;
    bool is_mut = false;
    std::string name;
    std::string type_name;
};

struct StructField {
    SourceLocation loc;
    std::string name;
    std::string type_name;
};

struct TopLevel : Node {
    using Node::Node;
    ~TopLevel() override = default;
};

struct ModuleDecl : TopLevel {
    ModuleDecl(std::string module_name, SourceLocation location);
    std::string name;
};

struct ImportDecl : TopLevel {
    ImportDecl(std::string import_name, SourceLocation location);
    std::string path;
};

struct FunctionDecl : TopLevel {
    FunctionDecl(std::string fn_name,
                 Parameter* receiver_param,
                 std::vector<Parameter>* parameter_list,
                 std::string ret_type,
                 BlockStmt* fn_body,
                 SourceLocation location);
    ~FunctionDecl() override;
    std::string name;
    bool has_receiver = false;
    Parameter receiver;
    std::vector<Parameter> params;
    std::string return_type;
    BlockStmt* body;
};

struct StructDecl : TopLevel {
    StructDecl(std::string struct_name,
               std::vector<StructField>* field_list,
               SourceLocation location);
    std::string name;
    std::vector<StructField> fields;
};

struct StmtTopLevel : TopLevel {
    StmtTopLevel(Stmt* statement, SourceLocation location);
    ~StmtTopLevel() override;
    Stmt* stmt;
};

struct Program : Node {
    explicit Program(std::vector<TopLevel*>* item_list);
    ~Program() override;
    std::vector<TopLevel*> items;
};

struct SymbolInfo {
    std::string type_name;
    bool is_mut = false;
};

struct FunctionInfo {
    SourceLocation loc;
    std::string name;
    bool has_receiver = false;
    Parameter receiver;
    std::vector<Parameter> params;
    std::string return_type;
    bool is_builtin = false;
    bool variadic = false;
};

struct StructInfo {
    SourceLocation loc;
    std::string name;
    std::unordered_map<std::string, StructField> fields;
};

class SemanticAnalyzer {
public:
    SemanticAnalyzer();

    bool analyze(const Program* program);
    const std::vector<std::string>& errors() const;

private:
    struct Scope {
        std::unordered_map<std::string, SymbolInfo> symbols;
    };

    std::unordered_map<std::string, FunctionInfo> functions_;
    std::unordered_map<std::string, StructInfo> structs_;
    std::vector<Scope> scopes_;
    std::vector<std::string> errors_;
    std::string current_return_type_;
    int loop_depth_ = 0;

    void register_builtins();
    void register_functions(const Program* program);
    void register_structs(const Program* program);
    void analyze_toplevel(const TopLevel* item);
    void analyze_function(const FunctionDecl* fn);
    void analyze_stmt(const Stmt* stmt);
    void analyze_loop_helper_stmt(const Stmt* stmt);
    void analyze_block(const BlockStmt* block, bool create_scope);
    std::string analyze_expr(const Expr* expr);
    std::string analyze_assign_target(const Expr* expr, bool* assignable, bool* mutable_target);
    std::string method_key(const std::string& type_name, const std::string& method_name) const;

    void push_scope();
    void pop_scope();
    bool declare_symbol(const std::string& name,
                        const SymbolInfo& symbol,
                        const SourceLocation& loc);
    const SymbolInfo* lookup_symbol(const std::string& name) const;

    void add_error(const SourceLocation& loc, const std::string& message);
    bool type_compatible(const std::string& expected, const std::string& actual) const;
    bool is_numeric_type(const std::string& type_name) const;
    bool is_array_type(const std::string& type_name) const;
    std::string array_element_type(const std::string& type_name) const;
    bool is_known_type(const std::string& type_name) const;
    std::string normalize_type(const std::string& type_name) const;
    bool block_contains_return(const BlockStmt* block) const;
    bool stmt_contains_return(const Stmt* stmt) const;
};

std::string format_location(const SourceLocation& loc);

}  // namespace vlang

#endif
