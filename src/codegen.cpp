/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#include "include/codegen.h"
#include "include/error.h"
#include "include/lexer.h"
namespace
{
    std::string evaluate_import_stmt(Core& core, std::unique_ptr<ImportStmt> stmt);
    std::filesystem::path normalizedFilePath(const std::filesystem::path& path)
    {
        std::error_code errorCode;
        const std::filesystem::path absolutePath = std::filesystem::absolute(path, errorCode);
        if (errorCode)
        {
            return path.lexically_normal();
        }
        const std::filesystem::path canonicalPath = std::filesystem::weakly_canonical(absolutePath, errorCode);
        return (errorCode ? absolutePath : canonicalPath).lexically_normal();
    }
}
std::string Core::get_result() const
{
    std::string includes;
    includes.reserve(dependencies.size() * 16);
    for (const std::string& dependency : this->dependencies)
    {
        includes += "#include<" + dependency + ">\n";
    }
    return includes + this->imports + this->forward_declarations;
}
void req(Core &core, const std::string &dependency)
{
    auto dependencyCheck = core.dependencies.find(dependency);
    if (dependencyCheck == core.dependencies.end())
    {
        core.dependencies.insert(dependency);
    }
}
std::string decl_func_args(Core& core, std::vector<std::pair<std::unique_ptr<TypeStmt>, std::string>> args)
{
    std::string stringifiedArgs;
    const std::size_t argCount = args.size();
    std::size_t loops = 0;
    for (auto& arg : args)
    {
        ++loops;
        stringifiedArgs += evaluate_type_stmt(core, std::move(arg.first)) + " " + arg.second;
        if (loops != argCount)
        {
            stringifiedArgs += ",";
        }
    }
    return stringifiedArgs;
}
std::string decl_func(Core& core, const std::string& return_type, const std::string& name, std::vector<std::pair<std::unique_ptr<TypeStmt>, std::string>> args, const std::string& content)
{
    return return_type + " " + name + "(" + decl_func_args(core, std::move(args)) + "){" + content + "}";
}
std::string decl_ret(const std::string& value)
{
    return "return " + value + ";";
}
std::string decl_add(const std::string& lhs, const std::string& rhs)
{
    return "(" + lhs + "+" + rhs + ")";
}
std::string decl_sub(const std::string& lhs, const std::string& rhs)
{
    return "(" + lhs + "-" + rhs + ")";
}
std::string decl_mult(const std::string& lhs, const std::string& rhs)
{
    return "(" + lhs + "*" + rhs + ")";
}
std::string decl_div(const std::string& lhs, const std::string& rhs)
{
    return "(" + lhs + "/" + rhs + ")";
}
std::string decl_mod(const std::string& lhs, const std::string& rhs)
{
    return "(" + lhs + "%" + rhs + ")";
}
std::string decl_pow(Core& core, const std::string& lhs, const std::string& rhs)
{
    req(core, "cmath");
    return "(std::pow(" + lhs + "," + rhs + "))";
}
std::string decl_root(Core& core, const std::string& lhs, const std::string& rhs)
{
    req(core, "cmath");
    return "(std::pow(" + lhs + ",1.0/" + rhs + "))";
}
std::string decl_var(Core& core, const bool constant, const std::string& name, const std::string& type, const std::string& value)
{
    return (constant ? "const " : "") + type + " " + name + "=" + value;
}
std::string evaluate_type_stmt(Core& core, std::unique_ptr<TypeStmt> stmt)
{
    std::string result = "";
    if (stmt->name == "string")
    {
        req(core, "string");
        result = "std::string";
    }
    else if (stmt->name == "float")
    {
        result = "double";
    }
    else if (stmt->name == "natural")
    {
        req(core, "cstdint");
        result = "std::uint32_t";
    }
    else if (stmt->name == "int")
    {
        req(core, "cstdint");
        result = "std::int32_t";
    }
    else if (stmt->name == "boolean")
    {
        result = "bool";
    }
    else if (stmt->name == "void")
    {
        result = stmt->name;
    }
    else
    {
        result = "_obn_" + stmt->name;
    }
    if (stmt->generics.size() > 0)
    {
        result += '<';
        unsigned i = 0;
        for (auto& generic : stmt->generics)
        {
            result += evaluate_type_stmt(core, std::move(generic));
            ++i;
            if (i != stmt->generics.size())
            {
                result += ',';
            }
        }
        result += '>';
    }
    return result;
}
std::string evaluate_func_decl_stmt(Core& core, std::unique_ptr<FuncDeclarationStmt> stmt)
{
    std::string content = "";
    for (auto& statement : std::move(stmt->block)->body)
    {
        content += evaluate_stmt(core, std::move(statement));
    }
    const std::string type = evaluate_type_stmt(core, std::move(stmt->type));
    const std::string args = decl_func_args(core, std::move(stmt->args));
    if (stmt->generics.size() > 0)
    {
        std::string temp = "template<";
        unsigned i = 0;
        for (auto& generic : stmt->generics)
        {
            temp += "class " + generic;
            ++i;
            if (i < stmt->generics.size())
            {
                temp += ',';
            }
        }
        temp += '>';
        core.forward_declarations += temp + type + " _obn_" + stmt->identifier + "(" + args + ");";
        return temp + type + " _obn_" + stmt->identifier + "(" + args + "){" + content + "}";
    }
    else
    {
        core.forward_declarations += type + " _obn_" + stmt->identifier + "(" + args + ");";
        return type + " _obn_" + stmt->identifier + "(" + args + "){" + content + "}";
    }
}
std::string evaluate_var_decl_stmt(Core& core, std::unique_ptr<VarDeclarationStmt> stmt)
{
    return decl_var(core, stmt->constant, "_obn_" + stmt->identifier, evaluate_type_stmt(core, std::move(stmt->type)), evaluate_expr(core, std::move(stmt->value)));
}
std::string evaluate_return_stmt(Core& core, std::unique_ptr<ReturnStmt> stmt)
{
    if (!stmt->value)
    {
        return "return;";
    }
    return decl_ret(evaluate_expr(core, std::move(stmt->value)));
}
std::string generate(Core& core, BlockStmt block, bool first = true)
{
    std::string res;
    req(core, "string");
    res.reserve(block.body.size() * 16);
    if (first)
    {
        res += evaluate_import_stmt(core, std::make_unique<ImportStmt>(ImportStmt{"@default"}));
    }
    for (auto& ptr : block.body)
    {
        res += evaluate_stmt(core, std::move(ptr));
    }
    return res;
}
std::string evaluate_stmt(Core& core, std::unique_ptr<Stmt> stmt)
{
    if (auto expr = dynamic_cast<ExpressionStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_expr(core, std::move(expr->expression)) + ";";
    }
    else if (auto func = dynamic_cast<FuncDeclarationStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_func_decl_stmt(core, std::unique_ptr<FuncDeclarationStmt>(func));
    }
    else if (auto ret = dynamic_cast<ReturnStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_return_stmt(core, std::unique_ptr<ReturnStmt>(ret));
    }
    else if (auto var = dynamic_cast<VarDeclarationStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_var_decl_stmt(core, std::unique_ptr<VarDeclarationStmt>(var)) + ";";
    }
    else if (auto import = dynamic_cast<ImportStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_import_stmt(core, std::unique_ptr<ImportStmt>(import));
    }
    else if (auto block = dynamic_cast<BlockStmt*>(stmt.get()))
    {
        stmt.release();
        std::string body = "";
        for (auto& statement : block->body)
        {
            body += evaluate_stmt(core, std::move(statement));
        }
        return body;
    }
    else if (auto ifelse = dynamic_cast<IfStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_if_stmt(core, std::unique_ptr<IfStmt>(ifelse));
    }
    else if (auto assign = dynamic_cast<VarAssignmentStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_var_assignment_stmt(core, std::unique_ptr<VarAssignmentStmt>(assign));
    }
    else if (auto whileloop = dynamic_cast<WhileStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_while_stmt(core, std::unique_ptr<WhileStmt>(whileloop));
    }
    else if (auto forloop = dynamic_cast<ForStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_for_stmt(core, std::unique_ptr<ForStmt>(forloop));
    }
    stmt.release();
    return "UNIMPLEMENTED";
}
std::string evaluate_expr(Core& core, std::unique_ptr<Expr> expr)
{
    if (auto expr2 = dynamic_cast<BinaryExpr*>(expr.get()))
    {
        expr.release();
        return evaluate_binary_expr(core, expr2);
    }
    if (auto expr2 = dynamic_cast<CallExpr*>(expr.get()))
    {
        expr.release();
        return evaluate_call_expr(core, expr2);
    }
    if (auto expr2 = dynamic_cast<IntegerExpr*>(expr.get()))
    {
        const int value = expr2->value;
        expr.release();
        return std::to_string(value);
    }
    if (auto expr2 = dynamic_cast<FloatExpr*>(expr.get()))
    {
        const double value = expr2->value;
        expr.release();
        return std::to_string(value);
    }
    if (auto expr2 = dynamic_cast<SymbolExpr*>(expr.get()))
    {
        expr.release();
        const std::string value = "_obn_" + expr2->value;
        return value;
    }
    if (auto expr2 = dynamic_cast<StringExpr*>(expr.get()))
    {
        std::string escaped = expr2->value;
        std::string result = "\"";
        for (char character : escaped)
        {
            if (character == '\\' || character == '"')
            {
                result += '\\';
            }
            result += character;
        }
        result += "\"";
        expr.release();
        return result;
    }
    if (auto expr2 = dynamic_cast<BooleanExpr*>(expr.get()))
    {
        const bool value = expr2->value;
        expr.release();
        return value ? "1" : "0";
    }
    expr.release();
    return "UNIMPLEMENTED";
}
std::string evaluate_binary_expr(Core& core, BinaryExpr* expr)
{
    switch (expr->op)
    {
        case TokenKind::tok_plus:
            return decl_add(evaluate_expr(core, std::move(expr->left)), evaluate_expr(core, std::move(expr->right)));
        case TokenKind::tok_minus:
            return decl_sub(evaluate_expr(core, std::move(expr->left)), evaluate_expr(core, std::move(expr->right)));
        case TokenKind::tok_star:
            return decl_mult(evaluate_expr(core, std::move(expr->left)), evaluate_expr(core, std::move(expr->right)));
        case TokenKind::tok_slash:
            return decl_div(evaluate_expr(core, std::move(expr->left)), evaluate_expr(core, std::move(expr->right)));
        case TokenKind::tok_percent:
            return decl_mod(evaluate_expr(core, std::move(expr->left)), evaluate_expr(core, std::move(expr->right)));
        case TokenKind::tok_caret:
            return decl_pow(core, evaluate_expr(core, std::move(expr->left)), evaluate_expr(core, std::move(expr->right)));
        case TokenKind::tok_hash:
            return decl_root(core, evaluate_expr(core, std::move(expr->left)), evaluate_expr(core, std::move(expr->right)));
        case TokenKind::tok_gt:
            return "(" + evaluate_expr(core, std::move(expr->left)) + ">" + evaluate_expr(core, std::move(expr->right)) + ")";
        case TokenKind::tok_gt_eq:
            return "(" + evaluate_expr(core, std::move(expr->left)) + ">=" + evaluate_expr(core, std::move(expr->right)) + ")";
        case TokenKind::tok_lt:
            return "(" + evaluate_expr(core, std::move(expr->left)) + "<" + evaluate_expr(core, std::move(expr->right)) + ")";
        case TokenKind::tok_lt_eq:
            return "(" + evaluate_expr(core, std::move(expr->left)) + "<=" + evaluate_expr(core, std::move(expr->right)) + ")";
        case TokenKind::tok_eq_eq:
            return "(" + evaluate_expr(core, std::move(expr->left)) + "==" + evaluate_expr(core, std::move(expr->right)) + ")";
        default: // TokenKind::tok_not_eq
            return "(" + evaluate_expr(core, std::move(expr->left)) + "!=" + evaluate_expr(core, std::move(expr->right)) + ")";
    }
}
std::string evaluate_var_assignment_stmt(Core& core, std::unique_ptr<VarAssignmentStmt> stmt)
{
    std::string result = "_obn_" + stmt->identifier;
    switch (stmt->op)
    {
        case TokenKind::tok_eq:
            result += "=";
            break;
        case TokenKind::tok_plus_eq:
            result += "+=";
            break;
        case TokenKind::tok_minus_eq:
            result += "-=";
            break;
        case TokenKind::tok_star_eq:
            result += "*=";
            break;
        case TokenKind::tok_slash_eq:
            result += "/=";
            break;
        case TokenKind::tok_percent_eq:
            result += "%=";
            break;
        case TokenKind::tok_caret_eq:
            result += "^=";
            break;
        default: // TokenKind::tok_hash_eq
            result += "#=";
            break;
    }
    result += evaluate_expr(core, std::move(stmt->value));
    return result + ";";
}
std::string evaluate_if_stmt(Core& core, std::unique_ptr<IfStmt> stmt)
{
    unsigned i = 0;
    std::string result = "";
    for (auto& condition : stmt->conditions)
    {
        ++i;
        if (i == 1)
        {
            result += "if(" + evaluate_expr(core, std::move(condition.first)) + "){" + evaluate_stmt(core, std::move(condition.second)) + "}";
        }
        else
        {
            result += "else if(" + evaluate_expr(core, std::move(condition.first)) + "){" + evaluate_stmt(core, std::move(condition.second)) + "}";
        }
    }
    return result;
}
std::string evaluate_while_stmt(Core& core, std::unique_ptr<WhileStmt> stmt)
{
    return "while(" + evaluate_expr(core, std::move(stmt->expr)) + "){" + evaluate_stmt(core, std::move(stmt->body)) + "}";
}
std::string evaluate_for_stmt(Core& core, std::unique_ptr<ForStmt> stmt)
{
    return "for(const " + evaluate_type_stmt(core, std::move(stmt->type)) + "&_obn_" + stmt->ident + ":" + evaluate_expr(core, std::move(stmt->iterable)) + "){" + evaluate_stmt(core, std::move(stmt->block)) + '}';
}
std::string evaluate_call_expr(Core &core, CallExpr *expr)
{
    std::string args = "";
    const std::size_t argCount = expr->args.size();
    std::size_t loops = 0;
    for (auto& arg : expr->args)
    {
        ++loops;
        args += evaluate_expr(core, std::move(arg));
        if (loops != argCount)
        {
            args += ",";
        }
    }
    if (expr->generics.size() > 0)
    {
        std::string temp = "<";
        unsigned i = 0;
        for (auto& generic : expr->generics)
        {
            temp += evaluate_type_stmt(core, std::move(generic));
            ++i;
            if (i < expr->generics.size())
            {
                temp += ',';
            }
        }
        temp += '>';
        return "(_obn_" + expr->name + temp + '(' + args + "))";
    }
    return "(_obn_" + expr->name + '(' + args + "))";
}
std::string decl_block(std::vector<std::string> block)
{
    std::string res;
    for (const std::string str : block)
    {
        res += str;
    }
    return res;
}
namespace
{
    std::string evaluate_import_stmt(Core& core, std::unique_ptr<ImportStmt> stmt)
    {
        if (stmt->from.empty())
        {
            error(1, ErrorType::err_invalid_import, "Import path cannot be empty!", stmt->column, stmt->line, stmt->snippet, stmt->fileName);
            return "";
        }
        if (stmt->from[0] == '@')
        {
            const char* stdPath = std::getenv("OBN_STD_PATH");
            const std::filesystem::path headerName = stmt->from.substr(1) + ".h";
            std::filesystem::path filePath = (std::filesystem::path(stdPath ? stdPath : "") / headerName).lexically_normal();
            std::FILE* file = std::fopen(filePath.string().c_str(), "r");
            if (file == NULL)
            {
                std::filesystem::path sourceDirectory = normalizedFilePath(core.file).parent_path();
                while (!sourceDirectory.empty())
                {
                    const std::filesystem::path fallbackPath = sourceDirectory / "src" / "std" / headerName;
                    file = std::fopen(fallbackPath.string().c_str(), "r");
                    if (file != NULL)
                    {
                        filePath = fallbackPath;
                        break;
                    }
                    const std::filesystem::path parent = sourceDirectory.parent_path();
                    if (parent == sourceDirectory)
                    {
                        break;
                    }
                    sourceDirectory = parent;
                }
            }
            if (file == NULL)
            {
                error(1, ErrorType::err_invalid_import, "Tried to import " + stmt->from + "; file does not exist!", stmt->column, stmt->line, stmt->snippet, core.file);
                return "";
            }
            std::fclose(file);
            core.imports += "#include\"" + filePath.string() + "\"\n";
            return "";
        }
        std::filesystem::path requestedPath(stmt->from);
        if (requestedPath.extension().empty())
        {
            requestedPath += ".obn";
        }
        const std::filesystem::path importerPath(stmt->fileName);
        const std::filesystem::path importedPath = normalizedFilePath(requestedPath.is_absolute() ? requestedPath : importerPath.parent_path() / requestedPath);
        const std::string importedFile = importedPath.string();
        const std::string importedKey = importedPath.string();
        std::unique_ptr<std::FILE, decltype(&std::fclose)> importedSourceFile(std::fopen(importedFile.c_str(), "rb"), &std::fclose);
        if (!importedSourceFile)
        {
            error(1, ErrorType::err_invalid_import, "Tried to import " + stmt->from + "; file does not exist!", stmt->column, stmt->line, stmt->snippet, stmt->fileName);
            return "";
        }
        std::string importedSource;
        std::array<char, 8192> buffer;
        std::size_t bytesRead = 0;
        while ((bytesRead = std::fread(buffer.data(), 1, buffer.size(), importedSourceFile.get())) > 0)
        {
            importedSource.append(buffer.data(), bytesRead);
        }
        if (std::ferror(importedSourceFile.get()))
        {
            error(1, ErrorType::err_invalid_import, "Could not read imported file " + stmt->from + ".", stmt->column, stmt->line, stmt->snippet, stmt->fileName);
            return "";
        }
        const std::vector<Token> tokens = tokenise(importedSource, importedFile);
        if (has_errors())
        {
            return "";
        }
        Parser parser(tokens, importedSource, importedFile);
        BlockStmt block = parser.parse();
        if (has_errors())
        {
            return "";
        }
        return generate(core, std::move(block), false);
    }
}