#include "frontend.hpp"

#include <sstream>
#include <utility>

namespace vlang {

namespace {

template <typename T>
void delete_all(std::vector<T*>& items) {
    for (T* item : items) {
        delete item;
    }
}

std::string join_signature(const std::vector<Parameter>& params) {
    std::ostringstream out;
    for (std::size_t i = 0; i < params.size(); ++i) {
        if (i != 0) {
            out << ", ";
        }
        out << params[i].type_name;
    }
    return out.str();
}

}  // namespace

LiteralExpr::LiteralExpr(std::string text, std::string kind, SourceLocation location)
    : Expr(location), value(std::move(text)), literal_type(std::move(kind)) {}

IdentExpr::IdentExpr(std::string ident, SourceLocation location)
    : Expr(location), name(std::move(ident)) {}

UnaryExpr::UnaryExpr(std::string op_name, Expr* operand_expr, SourceLocation location)
    : Expr(location), op(std::move(op_name)), operand(operand_expr) {}

UnaryExpr::~UnaryExpr() {
    delete operand;
}

BinaryExpr::BinaryExpr(std::string op_name, Expr* lhs, Expr* rhs, SourceLocation location)
    : Expr(location), op(std::move(op_name)), left(lhs), right(rhs) {}

BinaryExpr::~BinaryExpr() {
    delete left;
    delete right;
}

CallExpr::CallExpr(Expr* callee_expr, std::vector<Expr*>* arguments, SourceLocation location)
    : Expr(location), callee(callee_expr) {
    if (arguments != nullptr) {
        args.swap(*arguments);
        delete arguments;
    }
}

CallExpr::~CallExpr() {
    delete callee;
    delete_all(args);
}

ArrayLiteralExpr::ArrayLiteralExpr(std::vector<Expr*>* values, SourceLocation location) : Expr(location) {
    if (values != nullptr) {
        elements.swap(*values);
        delete values;
    }
}

ArrayLiteralExpr::~ArrayLiteralExpr() {
    delete_all(elements);
}

IndexExpr::IndexExpr(Expr* base_expr, Expr* index_expr, SourceLocation location)
    : Expr(location), base(base_expr), index(index_expr) {}

IndexExpr::~IndexExpr() {
    delete base;
    delete index;
}

MemberExpr::MemberExpr(Expr* base_expr, std::string member_name, SourceLocation location)
    : Expr(location), base(base_expr), member(std::move(member_name)) {}

MemberExpr::~MemberExpr() {
    delete base;
}

StructLiteralExpr::StructLiteralExpr(std::string struct_name,
                                     std::vector<StructFieldInit>* field_initializers,
                                     SourceLocation location)
    : Expr(location), type_name(std::move(struct_name)) {
    if (field_initializers != nullptr) {
        fields.swap(*field_initializers);
        delete field_initializers;
    }
}

StructLiteralExpr::~StructLiteralExpr() {
    for (StructFieldInit& field : fields) {
        delete field.value;
        field.value = nullptr;
    }
}

BlockStmt::BlockStmt(std::vector<Stmt*>* statements, SourceLocation location) : Stmt(location) {
    if (statements != nullptr) {
        this->statements.swap(*statements);
        delete statements;
    }
}

BlockStmt::~BlockStmt() {
    delete_all(statements);
}

VarDeclStmt::VarDeclStmt(bool mutable_flag,
                         std::string ident,
                         std::string declared,
                         Expr* initializer,
                         SourceLocation location)
    : Stmt(location),
      is_mut(mutable_flag),
      name(std::move(ident)),
      explicit_type(std::move(declared)),
      init(initializer) {}

VarDeclStmt::~VarDeclStmt() {
    delete init;
}

AssignStmt::AssignStmt(Expr* target_expr, Expr* value_expr, SourceLocation location)
    : Stmt(location), target(target_expr), value(value_expr) {}

AssignStmt::~AssignStmt() {
    delete target;
    delete value;
}

ExprStmt::ExprStmt(Expr* expr_value, SourceLocation location) : Stmt(location), expr(expr_value) {}

ExprStmt::~ExprStmt() {
    delete expr;
}

ReturnStmt::ReturnStmt(Expr* value_expr, SourceLocation location) : Stmt(location), value(value_expr) {}

ReturnStmt::~ReturnStmt() {
    delete value;
}

IfStmt::IfStmt(Expr* cond, BlockStmt* then_stmt, Stmt* else_stmt, SourceLocation location)
    : Stmt(location), condition(cond), then_branch(then_stmt), else_branch(else_stmt) {}

IfStmt::~IfStmt() {
    delete condition;
    delete then_branch;
    delete else_branch;
}

ForStmt::ForStmt(Stmt* init_stmt,
                 Expr* cond,
                 Stmt* update_stmt,
                 BlockStmt* body_stmt,
                 SourceLocation location)
    : Stmt(location), init(init_stmt), condition(cond), update(update_stmt), body(body_stmt) {}

ForStmt::~ForStmt() {
    delete init;
    delete condition;
    delete update;
    delete body;
}

BreakStmt::BreakStmt(SourceLocation location) : Stmt(location) {}

ContinueStmt::ContinueStmt(SourceLocation location) : Stmt(location) {}

ModuleDecl::ModuleDecl(std::string module_name, SourceLocation location)
    : TopLevel(location), name(std::move(module_name)) {}

ImportDecl::ImportDecl(std::string import_name, SourceLocation location)
    : TopLevel(location), path(std::move(import_name)) {}

FunctionDecl::FunctionDecl(std::string fn_name,
                           Parameter* receiver_param,
                           std::vector<Parameter>* parameter_list,
                           std::string ret_type,
                           BlockStmt* fn_body,
                           SourceLocation location)
    : TopLevel(location),
      name(std::move(fn_name)),
      return_type(std::move(ret_type)),
      body(fn_body) {
    if (receiver_param != nullptr) {
        has_receiver = true;
        receiver = *receiver_param;
        delete receiver_param;
    }
    if (parameter_list != nullptr) {
        params.swap(*parameter_list);
        delete parameter_list;
    }
}

FunctionDecl::~FunctionDecl() {
    delete body;
}

StructDecl::StructDecl(std::string struct_name,
                       std::vector<StructField>* field_list,
                       SourceLocation location)
    : TopLevel(location), name(std::move(struct_name)) {
    if (field_list != nullptr) {
        fields.swap(*field_list);
        delete field_list;
    }
}

StmtTopLevel::StmtTopLevel(Stmt* statement, SourceLocation location)
    : TopLevel(location), stmt(statement) {}

StmtTopLevel::~StmtTopLevel() {
    delete stmt;
}

Program::Program(std::vector<TopLevel*>* item_list) {
    if (item_list != nullptr) {
        items.swap(*item_list);
        delete item_list;
    }
}

Program::~Program() {
    delete_all(items);
}

SemanticAnalyzer::SemanticAnalyzer() : current_return_type_("void") {
    register_builtins();
}

bool SemanticAnalyzer::analyze(const Program* program) {
    functions_.erase("print");
    functions_.erase("println");
    functions_.erase("len");
    structs_.clear();
    errors_.clear();
    current_return_type_ = "void";
    loop_depth_ = 0;
    scopes_.clear();
    register_builtins();
    register_structs(program);
    register_functions(program);

    push_scope();
    for (const TopLevel* item : program->items) {
        analyze_toplevel(item);
    }
    pop_scope();
    return errors_.empty();
}

const std::vector<std::string>& SemanticAnalyzer::errors() const {
    return errors_;
}

void SemanticAnalyzer::register_builtins() {
    FunctionInfo print_fn;
    print_fn.name = "print";
    print_fn.return_type = "void";
    print_fn.is_builtin = true;
    print_fn.variadic = true;
    functions_["print"] = print_fn;

    FunctionInfo println_fn;
    println_fn.name = "println";
    println_fn.return_type = "void";
    println_fn.is_builtin = true;
    println_fn.variadic = true;
    functions_["println"] = println_fn;

    FunctionInfo len_fn;
    len_fn.name = "len";
    len_fn.return_type = "int";
    len_fn.is_builtin = true;
    len_fn.variadic = false;
    len_fn.params.push_back(Parameter{{}, false, "value", "unknown"});
    functions_["len"] = len_fn;
}

void SemanticAnalyzer::register_structs(const Program* program) {
    for (const TopLevel* item : program->items) {
        const auto* decl = dynamic_cast<const StructDecl*>(item);
        if (decl == nullptr) {
            continue;
        }

        StructInfo info;
        info.loc = decl->loc;
        info.name = decl->name;

        auto [it, inserted] = structs_.emplace(decl->name, info);
        if (!inserted) {
            add_error(decl->loc, "struct '" + decl->name + "' is already declared");
        }
    }

    for (const TopLevel* item : program->items) {
        const auto* decl = dynamic_cast<const StructDecl*>(item);
        if (decl == nullptr) {
            continue;
        }

        auto struct_it = structs_.find(decl->name);
        if (struct_it == structs_.end()) {
            continue;
        }
        StructInfo& info = struct_it->second;

        bool duplicate_field = false;
        for (const StructField& field : decl->fields) {
            if (info.fields.find(field.name) != info.fields.end()) {
                add_error(field.loc,
                          "struct '" + decl->name + "' has duplicate field '" + field.name + "'");
                duplicate_field = true;
                continue;
            }
            if (!is_known_type(field.type_name)) {
                add_error(field.loc,
                          "struct field '" + field.name + "' uses unknown type '" + field.type_name + "'");
            }
            info.fields[field.name] = field;
        }
        if (duplicate_field) {
            // Keep the struct registered so later checks can continue.
        }
    }
}

void SemanticAnalyzer::register_functions(const Program* program) {
    for (const TopLevel* item : program->items) {
        const auto* fn = dynamic_cast<const FunctionDecl*>(item);
        if (fn == nullptr) {
            continue;
        }

        FunctionInfo info;
        info.loc = fn->loc;
        info.name = fn->name;
        info.has_receiver = fn->has_receiver;
        info.receiver = fn->receiver;
        info.params = fn->params;
        info.return_type = normalize_type(fn->return_type.empty() ? "void" : fn->return_type);

        if (fn->has_receiver && !is_known_type(fn->receiver.type_name)) {
            add_error(fn->receiver.loc,
                      "method receiver '" + fn->receiver.name + "' uses unknown type '" +
                          fn->receiver.type_name + "'");
        }
        for (const Parameter& param : fn->params) {
            if (!is_known_type(param.type_name)) {
                add_error(param.loc,
                          "parameter '" + param.name + "' uses unknown type '" + param.type_name + "'");
            }
        }
        if (info.return_type != "void" && !is_known_type(info.return_type)) {
            add_error(fn->loc,
                      "function '" + fn->name + "' uses unknown return type '" + info.return_type + "'");
        }

        std::string key = fn->has_receiver
                              ? method_key(fn->receiver.type_name, fn->name)
                              : fn->name;
        auto [it, inserted] = functions_.emplace(key, info);
        if (!inserted && !it->second.is_builtin) {
            add_error(fn->loc,
                      std::string(fn->has_receiver ? "method '" : "function '") + fn->name +
                          "' is already declared");
        } else if (!inserted && it->second.is_builtin) {
            add_error(fn->loc, "function '" + fn->name + "' conflicts with a builtin function");
        }
    }
}

void SemanticAnalyzer::analyze_toplevel(const TopLevel* item) {
    if (dynamic_cast<const ModuleDecl*>(item) != nullptr) {
        return;
    }
    if (dynamic_cast<const ImportDecl*>(item) != nullptr) {
        return;
    }
    if (dynamic_cast<const StructDecl*>(item) != nullptr) {
        return;
    }
    if (const auto* fn = dynamic_cast<const FunctionDecl*>(item)) {
        analyze_function(fn);
        return;
    }
    if (const auto* stmt = dynamic_cast<const StmtTopLevel*>(item)) {
        analyze_stmt(stmt->stmt);
    }
}

void SemanticAnalyzer::analyze_function(const FunctionDecl* fn) {
    push_scope();
    std::string previous_return_type = current_return_type_;
    int previous_loop_depth = loop_depth_;
    current_return_type_ = normalize_type(fn->return_type.empty() ? "void" : fn->return_type);
    loop_depth_ = 0;

    if (fn->has_receiver) {
        SymbolInfo receiver_info{normalize_type(fn->receiver.type_name), fn->receiver.is_mut};
        declare_symbol(fn->receiver.name, receiver_info, fn->receiver.loc);
    }

    for (const Parameter& param : fn->params) {
        SymbolInfo info{normalize_type(param.type_name), param.is_mut};
        declare_symbol(param.name, info, param.loc);
    }

    analyze_block(fn->body, false);

    if (current_return_type_ != "void" && !block_contains_return(fn->body)) {
        add_error(fn->loc,
                  "function '" + fn->name + "' declares return type '" + current_return_type_ +
                      "' but has no return statement");
    }

    current_return_type_ = previous_return_type;
    loop_depth_ = previous_loop_depth;
    pop_scope();
}

void SemanticAnalyzer::analyze_stmt(const Stmt* stmt) {
    if (stmt == nullptr) {
        return;
    }

    if (const auto* block = dynamic_cast<const BlockStmt*>(stmt)) {
        analyze_block(block, true);
        return;
    }

    if (const auto* decl = dynamic_cast<const VarDeclStmt*>(stmt)) {
        std::string init_type = "unknown";
        if (decl->init != nullptr) {
            init_type = analyze_expr(decl->init);
        }

        std::string declared_type = decl->explicit_type.empty()
                                        ? init_type
                                        : normalize_type(decl->explicit_type);

        if (declared_type == "unknown") {
            add_error(decl->loc,
                      "cannot infer type for variable '" + decl->name + "' from an unknown expression");
            declared_type = "unknown";
        }
        if (!decl->explicit_type.empty() && !is_known_type(declared_type)) {
            add_error(decl->loc,
                      "variable '" + decl->name + "' uses unknown declared type '" + declared_type + "'");
        }

        if (!decl->explicit_type.empty() && decl->init != nullptr &&
            !type_compatible(declared_type, init_type)) {
            add_error(decl->loc,
                      "cannot assign value of type '" + init_type + "' to variable '" + decl->name +
                          "' of type '" + declared_type + "'");
        }

        declare_symbol(decl->name, SymbolInfo{declared_type, decl->is_mut}, decl->loc);
        return;
    }

    if (const auto* assign = dynamic_cast<const AssignStmt*>(stmt)) {
        bool assignable = false;
        bool mutable_target = false;
        std::string target_type = analyze_assign_target(assign->target, &assignable, &mutable_target);
        std::string value_type = analyze_expr(assign->value);

        if (!assignable) {
            add_error(assign->loc, "left side of assignment is not assignable");
            return;
        }

        if (!mutable_target) {
            add_error(assign->loc, "assignment target is immutable; root variable must be declared with 'mut'");
        }

        if (!type_compatible(target_type, value_type)) {
            add_error(assign->loc,
                      "cannot assign value of type '" + value_type + "' to assignment target of type '" +
                          target_type + "'");
        }
        return;
    }

    if (const auto* expr_stmt = dynamic_cast<const ExprStmt*>(stmt)) {
        analyze_expr(expr_stmt->expr);
        return;
    }

    if (const auto* ret = dynamic_cast<const ReturnStmt*>(stmt)) {
        std::string value_type = ret->value != nullptr ? analyze_expr(ret->value) : "void";
        if (current_return_type_ == "void") {
            if (ret->value != nullptr) {
                add_error(ret->loc, "void context cannot return a value");
            }
        } else if (ret->value == nullptr) {
            add_error(ret->loc,
                      "return statement must provide a value of type '" + current_return_type_ + "'");
        } else if (!type_compatible(current_return_type_, value_type)) {
            add_error(ret->loc,
                      "return type mismatch: expected '" + current_return_type_ + "' but got '" +
                          value_type + "'");
        }
        return;
    }

    if (const auto* if_stmt = dynamic_cast<const IfStmt*>(stmt)) {
        std::string cond_type = analyze_expr(if_stmt->condition);
        if (cond_type != "bool" && cond_type != "unknown") {
            add_error(if_stmt->condition->loc, "if condition must be of type 'bool'");
        }
        analyze_block(if_stmt->then_branch, true);
        if (if_stmt->else_branch != nullptr) {
            analyze_stmt(if_stmt->else_branch);
        }
        return;
    }

    if (const auto* for_stmt = dynamic_cast<const ForStmt*>(stmt)) {
        push_scope();
        if (for_stmt->init != nullptr) {
            analyze_loop_helper_stmt(for_stmt->init);
        }
        if (for_stmt->condition != nullptr) {
            std::string cond_type = analyze_expr(for_stmt->condition);
            if (cond_type != "bool" && cond_type != "unknown") {
                add_error(for_stmt->condition->loc, "for condition must be of type 'bool'");
            }
        }
        loop_depth_++;
        analyze_block(for_stmt->body, false);
        if (for_stmt->update != nullptr) {
            analyze_loop_helper_stmt(for_stmt->update);
        }
        loop_depth_--;
        pop_scope();
        return;
    }

    if (dynamic_cast<const BreakStmt*>(stmt) != nullptr) {
        if (loop_depth_ == 0) {
            add_error(stmt->loc, "'break' can only be used inside a loop");
        }
        return;
    }

    if (dynamic_cast<const ContinueStmt*>(stmt) != nullptr) {
        if (loop_depth_ == 0) {
            add_error(stmt->loc, "'continue' can only be used inside a loop");
        }
    }
}

void SemanticAnalyzer::analyze_loop_helper_stmt(const Stmt* stmt) {
    if (stmt == nullptr) {
        return;
    }
    if (dynamic_cast<const ReturnStmt*>(stmt) != nullptr ||
        dynamic_cast<const IfStmt*>(stmt) != nullptr ||
        dynamic_cast<const ForStmt*>(stmt) != nullptr ||
        dynamic_cast<const BreakStmt*>(stmt) != nullptr ||
        dynamic_cast<const ContinueStmt*>(stmt) != nullptr ||
        dynamic_cast<const BlockStmt*>(stmt) != nullptr) {
        add_error(stmt->loc, "invalid statement in for-loop header");
        return;
    }
    analyze_stmt(stmt);
}

void SemanticAnalyzer::analyze_block(const BlockStmt* block, bool create_scope) {
    if (block == nullptr) {
        return;
    }
    if (create_scope) {
        push_scope();
    }
    for (const Stmt* stmt : block->statements) {
        analyze_stmt(stmt);
    }
    if (create_scope) {
        pop_scope();
    }
}

std::string SemanticAnalyzer::analyze_expr(const Expr* expr) {
    if (expr == nullptr) {
        return "void";
    }

    if (const auto* literal = dynamic_cast<const LiteralExpr*>(expr)) {
        return normalize_type(literal->literal_type);
    }

    if (const auto* array_literal = dynamic_cast<const ArrayLiteralExpr*>(expr)) {
        if (array_literal->elements.empty()) {
            return "[]unknown";
        }

        std::string element_type = analyze_expr(array_literal->elements.front());
        for (std::size_t i = 1; i < array_literal->elements.size(); ++i) {
            std::string current_type = analyze_expr(array_literal->elements[i]);
            if (!type_compatible(element_type, current_type) &&
                !type_compatible(current_type, element_type)) {
                add_error(array_literal->elements[i]->loc,
                          "array literal elements must have compatible types; expected '" +
                              element_type + "' but got '" + current_type + "'");
                element_type = "unknown";
            } else if (element_type == "int" && current_type == "f64") {
                element_type = "f64";
            }
        }
        return "[]" + normalize_type(element_type);
    }

    if (const auto* ident = dynamic_cast<const IdentExpr*>(expr)) {
        const SymbolInfo* symbol = lookup_symbol(ident->name);
        if (symbol == nullptr) {
            add_error(ident->loc, "use of undeclared identifier '" + ident->name + "'");
            return "unknown";
        }
        return symbol->type_name;
    }

    if (const auto* unary = dynamic_cast<const UnaryExpr*>(expr)) {
        std::string operand_type = analyze_expr(unary->operand);
        if (unary->op == "!") {
            if (operand_type != "bool" && operand_type != "unknown") {
                add_error(unary->loc, "operator '!' expects a bool operand");
            }
            return "bool";
        }
        if (unary->op == "-" || unary->op == "+") {
            if (!is_numeric_type(operand_type) && operand_type != "unknown") {
                add_error(unary->loc,
                          "operator '" + unary->op + "' expects a numeric operand");
            }
            return operand_type;
        }
        return "unknown";
    }

    if (const auto* binary = dynamic_cast<const BinaryExpr*>(expr)) {
        std::string left_type = analyze_expr(binary->left);
        std::string right_type = analyze_expr(binary->right);

        if (binary->op == "+" || binary->op == "-" || binary->op == "*" || binary->op == "/" ||
            binary->op == "%") {
            if (binary->op == "+" &&
                (left_type == "string" || right_type == "string") &&
                left_type == right_type) {
                return "string";
            }

            if (!is_numeric_type(left_type) || !is_numeric_type(right_type)) {
                if (left_type != "unknown" && right_type != "unknown") {
                    add_error(binary->loc,
                              "operator '" + binary->op + "' expects numeric operands");
                }
                return "unknown";
            }
            return (left_type == "f64" || right_type == "f64") ? "f64" : "int";
        }

        if (binary->op == "&&" || binary->op == "||") {
            if ((left_type != "bool" && left_type != "unknown") ||
                (right_type != "bool" && right_type != "unknown")) {
                add_error(binary->loc,
                          "logical operator '" + binary->op + "' expects bool operands");
            }
            return "bool";
        }

        if (binary->op == "==" || binary->op == "!=") {
            if (!type_compatible(left_type, right_type) && !type_compatible(right_type, left_type) &&
                left_type != "unknown" && right_type != "unknown") {
                add_error(binary->loc,
                          "cannot compare values of type '" + left_type + "' and '" + right_type + "'");
            }
            return "bool";
        }

        if (binary->op == "<" || binary->op == ">" || binary->op == "<=" || binary->op == ">=") {
            bool numeric_compare = is_numeric_type(left_type) && is_numeric_type(right_type);
            bool same_string = left_type == "string" && right_type == "string";
            if (!numeric_compare && !same_string && left_type != "unknown" && right_type != "unknown") {
                add_error(binary->loc,
                          "comparison operator '" + binary->op + "' received incompatible operands");
            }
            return "bool";
        }
    }

    if (const auto* call = dynamic_cast<const CallExpr*>(expr)) {
        const FunctionInfo* info = nullptr;
        std::string display_name;
        std::string receiver_type = "unknown";

        if (const auto* callee_ident = dynamic_cast<const IdentExpr*>(call->callee)) {
            auto fn_it = functions_.find(callee_ident->name);
            if (fn_it == functions_.end()) {
                add_error(call->loc, "call to undeclared function '" + callee_ident->name + "'");
                for (const Expr* arg : call->args) {
                    analyze_expr(arg);
                }
                return "unknown";
            }
            info = &fn_it->second;
            display_name = callee_ident->name;
        } else if (const auto* member_callee = dynamic_cast<const MemberExpr*>(call->callee)) {
            receiver_type = normalize_type(analyze_expr(member_callee->base));
            auto fn_it = functions_.find(method_key(receiver_type, member_callee->member));
            if (fn_it == functions_.end()) {
                add_error(call->loc,
                          "call to undeclared method '" + member_callee->member + "' for type '" +
                              receiver_type + "'");
                for (const Expr* arg : call->args) {
                    analyze_expr(arg);
                }
                return "unknown";
            }
            info = &fn_it->second;
            display_name = receiver_type + "." + member_callee->member;
        } else {
            add_error(call->loc, "function call target must be an identifier or member access");
            for (const Expr* arg : call->args) {
                analyze_expr(arg);
            }
            return "unknown";
        }

        const FunctionInfo& resolved = *info;
        if (resolved.name == "len" && call->args.size() == 1) {
            std::string arg_type = analyze_expr(call->args[0]);
            if (!is_array_type(arg_type) && arg_type != "string" && arg_type != "unknown") {
                add_error(call->args[0]->loc,
                          "builtin function 'len' expects an array or string argument");
            }
            return "int";
        }
        if (!resolved.variadic && resolved.params.size() != call->args.size()) {
            std::ostringstream out;
            out << "function '" << display_name << "' expects " << resolved.params.size()
                << " argument(s) but got " << call->args.size();
            add_error(call->loc, out.str());
        }
        if (resolved.variadic && call->args.empty()) {
            add_error(call->loc,
                      "builtin function '" + resolved.name + "' expects at least one argument");
        }

        for (std::size_t i = 0; i < call->args.size(); ++i) {
            std::string arg_type = analyze_expr(call->args[i]);
            if (!resolved.variadic && i < resolved.params.size() &&
                !type_compatible(normalize_type(resolved.params[i].type_name), arg_type)) {
                add_error(call->args[i]->loc,
                          "argument " + std::to_string(i + 1) + " of function '" + display_name +
                              "' expects type '" + normalize_type(resolved.params[i].type_name) +
                              "' but got '" + arg_type + "'");
            }
        }
        return resolved.return_type;
    }

    if (const auto* index = dynamic_cast<const IndexExpr*>(expr)) {
        std::string base_type = analyze_expr(index->base);
        std::string index_type = analyze_expr(index->index);
        if (index_type != "int" && index_type != "unknown") {
            add_error(index->index->loc, "array index must be of type 'int'");
        }
        if (!is_array_type(base_type)) {
            add_error(index->loc, "indexed expression requires an array value");
            return "unknown";
        }
        return array_element_type(base_type);
    }

    if (const auto* member = dynamic_cast<const MemberExpr*>(expr)) {
        std::string base_type = normalize_type(analyze_expr(member->base));
        auto struct_it = structs_.find(base_type);
        if (struct_it == structs_.end()) {
            add_error(member->loc,
                      "member access requires a struct value, but found type '" + base_type + "'");
            return "unknown";
        }
        auto field_it = struct_it->second.fields.find(member->member);
        if (field_it == struct_it->second.fields.end()) {
            add_error(member->loc,
                      "struct '" + base_type + "' has no field named '" + member->member + "'");
            return "unknown";
        }
        return normalize_type(field_it->second.type_name);
    }

    if (const auto* struct_literal = dynamic_cast<const StructLiteralExpr*>(expr)) {
        auto struct_it = structs_.find(normalize_type(struct_literal->type_name));
        if (struct_it == structs_.end()) {
            add_error(struct_literal->loc,
                      "unknown struct type '" + struct_literal->type_name + "' in literal");
            for (const StructFieldInit& field : struct_literal->fields) {
                analyze_expr(field.value);
            }
            return "unknown";
        }

        std::unordered_map<std::string, bool> seen;
        for (const StructFieldInit& field : struct_literal->fields) {
            if (seen[field.name]) {
                add_error(field.loc,
                          "duplicate field initializer '" + field.name + "' in struct literal");
            }
            seen[field.name] = true;

            auto field_it = struct_it->second.fields.find(field.name);
            std::string value_type = analyze_expr(field.value);
            if (field_it == struct_it->second.fields.end()) {
                add_error(field.loc,
                          "struct '" + struct_it->second.name + "' has no field named '" + field.name + "'");
                continue;
            }
            if (!type_compatible(field_it->second.type_name, value_type)) {
                add_error(field.loc,
                          "field '" + field.name + "' expects type '" +
                              normalize_type(field_it->second.type_name) + "' but got '" + value_type + "'");
            }
        }

        for (const auto& [field_name, field_info] : struct_it->second.fields) {
            if (!seen[field_name]) {
                add_error(struct_literal->loc,
                          "struct literal for '" + struct_it->second.name +
                              "' is missing field '" + field_name + "'");
            }
        }
        return struct_it->second.name;
    }

    return "unknown";
}

std::string SemanticAnalyzer::analyze_assign_target(const Expr* expr,
                                                    bool* assignable,
                                                    bool* mutable_target) {
    *assignable = false;
    *mutable_target = false;

    if (const auto* ident = dynamic_cast<const IdentExpr*>(expr)) {
        const SymbolInfo* symbol = lookup_symbol(ident->name);
        if (symbol == nullptr) {
            add_error(ident->loc, "assignment to undeclared variable '" + ident->name + "'");
            return "unknown";
        }
        *assignable = true;
        *mutable_target = symbol->is_mut;
        return symbol->type_name;
    }

    if (const auto* member = dynamic_cast<const MemberExpr*>(expr)) {
        bool base_assignable = false;
        bool base_mutable = false;
        std::string base_type = analyze_assign_target(member->base, &base_assignable, &base_mutable);
        auto struct_it = structs_.find(normalize_type(base_type));
        if (struct_it == structs_.end()) {
            add_error(member->loc,
                      "member assignment requires a struct value, but found type '" + base_type + "'");
            return "unknown";
        }
        auto field_it = struct_it->second.fields.find(member->member);
        if (field_it == struct_it->second.fields.end()) {
            add_error(member->loc,
                      "struct '" + struct_it->second.name + "' has no field named '" + member->member + "'");
            return "unknown";
        }
        *assignable = base_assignable;
        *mutable_target = base_mutable;
        return normalize_type(field_it->second.type_name);
    }

    if (const auto* index = dynamic_cast<const IndexExpr*>(expr)) {
        bool base_assignable = false;
        bool base_mutable = false;
        std::string base_type = analyze_assign_target(index->base, &base_assignable, &base_mutable);
        std::string index_type = analyze_expr(index->index);
        if (index_type != "int" && index_type != "unknown") {
            add_error(index->index->loc, "array index must be of type 'int'");
        }
        if (!is_array_type(base_type)) {
            add_error(index->loc, "indexed assignment requires an array value");
            return "unknown";
        }
        *assignable = base_assignable;
        *mutable_target = base_mutable;
        return array_element_type(base_type);
    }

    analyze_expr(expr);
    return "unknown";
}

void SemanticAnalyzer::push_scope() {
    scopes_.push_back({});
}

void SemanticAnalyzer::pop_scope() {
    if (!scopes_.empty()) {
        scopes_.pop_back();
    }
}

bool SemanticAnalyzer::declare_symbol(const std::string& name,
                                      const SymbolInfo& symbol,
                                      const SourceLocation& loc) {
    if (scopes_.empty()) {
        push_scope();
    }

    auto& current = scopes_.back().symbols;
    if (current.find(name) != current.end()) {
        add_error(loc, "redeclaration of identifier '" + name + "'");
        return false;
    }

    current[name] = symbol;
    return true;
}

const SymbolInfo* SemanticAnalyzer::lookup_symbol(const std::string& name) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto symbol_it = it->symbols.find(name);
        if (symbol_it != it->symbols.end()) {
            return &symbol_it->second;
        }
    }
    return nullptr;
}

void SemanticAnalyzer::add_error(const SourceLocation& loc, const std::string& message) {
    errors_.push_back(format_location(loc) + ": " + message);
}

bool SemanticAnalyzer::type_compatible(const std::string& expected, const std::string& actual) const {
    std::string lhs = normalize_type(expected);
    std::string rhs = normalize_type(actual);

    if (lhs == "unknown" || rhs == "unknown") {
        return true;
    }
    if (lhs == rhs) {
        return true;
    }
    return lhs == "f64" && rhs == "int";
}

bool SemanticAnalyzer::is_numeric_type(const std::string& type_name) const {
    std::string normalized = normalize_type(type_name);
    return normalized == "int" || normalized == "f64";
}

bool SemanticAnalyzer::is_array_type(const std::string& type_name) const {
    return normalize_type(type_name).rfind("[]", 0) == 0;
}

std::string SemanticAnalyzer::array_element_type(const std::string& type_name) const {
    std::string normalized = normalize_type(type_name);
    if (normalized.rfind("[]", 0) == 0) {
        return normalized.substr(2);
    }
    return "unknown";
}

bool SemanticAnalyzer::is_known_type(const std::string& type_name) const {
    std::string normalized = normalize_type(type_name);
    if (normalized == "int" || normalized == "f64" || normalized == "bool" ||
        normalized == "string" || normalized == "void" || normalized == "unknown") {
        return true;
    }
    if (is_array_type(normalized)) {
        return is_known_type(array_element_type(normalized));
    }
    return structs_.find(normalized) != structs_.end();
}

std::string SemanticAnalyzer::normalize_type(const std::string& type_name) const {
    if (type_name.rfind("[]", 0) == 0) {
        return "[]" + normalize_type(type_name.substr(2));
    }
    if (type_name == "int" || type_name == "i32" || type_name == "i64") {
        return "int";
    }
    if (type_name == "f32" || type_name == "f64" || type_name == "float") {
        return "f64";
    }
    if (type_name == "bool" || type_name == "string" || type_name == "void" ||
        type_name == "unknown") {
        return type_name;
    }
    return type_name.empty() ? "void" : type_name;
}

std::string SemanticAnalyzer::method_key(const std::string& type_name, const std::string& method_name) const {
    return normalize_type(type_name) + "." + method_name;
}

bool SemanticAnalyzer::block_contains_return(const BlockStmt* block) const {
    if (block == nullptr) {
        return false;
    }
    for (const Stmt* stmt : block->statements) {
        if (stmt_contains_return(stmt)) {
            return true;
        }
    }
    return false;
}

bool SemanticAnalyzer::stmt_contains_return(const Stmt* stmt) const {
    if (stmt == nullptr) {
        return false;
    }
    if (dynamic_cast<const ReturnStmt*>(stmt) != nullptr) {
        return true;
    }
    if (const auto* block = dynamic_cast<const BlockStmt*>(stmt)) {
        return block_contains_return(block);
    }
    if (const auto* if_stmt = dynamic_cast<const IfStmt*>(stmt)) {
        return stmt_contains_return(if_stmt->then_branch) ||
               stmt_contains_return(if_stmt->else_branch);
    }
    if (const auto* for_stmt = dynamic_cast<const ForStmt*>(stmt)) {
        return stmt_contains_return(for_stmt->body);
    }
    return false;
}

std::string format_location(const SourceLocation& loc) {
    std::ostringstream out;
    out << "line " << loc.line << ", col " << loc.column;
    return out.str();
}

}  // namespace vlang
