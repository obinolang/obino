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
#include <unordered_map>
namespace
{
    std::string evaluate_import_stmt(Core& core, std::unique_ptr<ImportStmt> stmt);
    std::unique_ptr<TypeStmt> copy_type_stmt(const TypeStmt& stmt)
    {
        std::vector<std::unique_ptr<TypeStmt>> generics;
        generics.reserve(stmt.generics.size());
        for (const auto& generic : stmt.generics)
        {
            generics.push_back(copy_type_stmt(*generic));
        }
        return std::make_unique<TypeStmt>(stmt.name, std::move(generics));
    }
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
        stringifiedArgs += evaluate_type_stmt(core, std::move(arg.first)) + " _obn_" + arg.second;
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
        result = "_obn_string";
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
            temp += "class _obn_" + generic;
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
std::string evaluate_var_decl_stmt(Core& core, std::unique_ptr<VarDeclarationStmt> stmt);
namespace
{
    std::string class_template_parameters(const std::vector<std::string>& generics)
    {
        if (generics.empty())
        {
            return "";
        }
        std::string result = "template<";
        for (std::size_t index = 0; index < generics.size(); ++index)
        {
            if (index != 0)
            {
                result += ',';
            }
            result += "class _obn_" + generics[index];
        }
        return result + ">";
    }
    std::string alias_template_parameters(const std::vector<std::string>& generics)
    {
        if (generics.empty())
        {
            return "";
        }
        std::string result = "template<";
        for (std::size_t index = 0; index < generics.size(); ++index)
        {
            if (index != 0)
            {
                result += ',';
            }
            result += "typename _obn_" + generics[index];
        }
        return result + ">";
    }
    std::string evaluate_alias_type_stmt(Core& core, std::unique_ptr<AliasTypeStmt> stmt)
    {
        const std::string baseType = evaluate_type_stmt(core, copy_type_stmt(*stmt->baseType));
        std::string result = alias_template_parameters(stmt->generics) + "using _obn_" + stmt->name + "=";
        if (stmt->whereClause)
        {
            const std::string predicateName = "_obn_where_" + stmt->name;
            result = alias_template_parameters(stmt->generics) + "inline constexpr auto " + predicateName + "=[](" + baseType + "&_obn_this){return " + evaluate_expr(core, std::move(stmt->whereClause)) + ";};" + result;
            result += "WhereClause<" + baseType + "," + predicateName;
            if (!stmt->generics.empty())
            {
                result += "<";
                for (std::size_t index = 0; index < stmt->generics.size(); ++index)
                {
                    if (index != 0)
                    {
                        result += ',';
                    }
                    result += "_obn_" + stmt->generics[index];
                }
                result += ">";
            }
            result += ">";
        }
        else
        {
            result += baseType;
        }
        return result + ";";
    }
    void collect_alias_dependencies(const TypeStmt& type, const std::unordered_map<std::string, std::size_t>& aliasIndices, const std::unordered_set<std::string>& genericNames, std::vector<std::size_t>& dependencies)
    {
        if (genericNames.find(type.name) == genericNames.end())
        {
            const auto alias = aliasIndices.find(type.name);
            if (alias != aliasIndices.end())
            {
                dependencies.push_back(alias->second);
            }
        }
        for (const auto& generic : type.generics)
        {
            collect_alias_dependencies(*generic, aliasIndices, genericNames, dependencies);
        }
    }
    std::string evaluate_class_func_decl_stmt(Core& core, std::unique_ptr<FuncDeclarationStmt> stmt, const ClassTypeStmt& classStmt, std::string& methodDefinitions)
    {
        std::string content;
        for (auto& statement : stmt->block->body)
        {
            content += evaluate_stmt(core, std::move(statement));
        }
        const std::string type = evaluate_type_stmt(core, std::move(stmt->type));
        const std::string args = decl_func_args(core, std::move(stmt->args));
        const std::string methodName = "_obn_" + stmt->identifier;
        const std::string declaration = class_template_parameters(stmt->generics) + type + " " + methodName + "(" + args + ");";
        methodDefinitions += class_template_parameters(classStmt.generics);
        methodDefinitions += class_template_parameters(stmt->generics);
        methodDefinitions += type + " _obn_" + classStmt.name;
        if (!classStmt.generics.empty())
        {
            methodDefinitions += "<";
            for (std::size_t index = 0; index < classStmt.generics.size(); ++index)
            {
                if (index != 0)
                {
                    methodDefinitions += ',';
                }
                methodDefinitions += "_obn_" + classStmt.generics[index];
            }
            methodDefinitions += ">";
        }
        methodDefinitions += "::" + methodName + "(" + args + "){" + content + "}";
        return declaration;
    }
    std::string evaluate_class_constructor_stmt(Core& core, std::unique_ptr<ConstructorStmt> stmt, const ClassTypeStmt& classStmt, std::string& methodDefinitions)
    {
        std::string content;
        for (auto& statement : stmt->block->body)
        {
            content += evaluate_stmt(core, std::move(statement));
        }
        const std::string className = "_obn_" + classStmt.name;
        const std::string args = decl_func_args(core, std::move(stmt->args));
        std::string result = className + "(" + args + ");";
        methodDefinitions += class_template_parameters(classStmt.generics);
        methodDefinitions += className;
        if (!classStmt.generics.empty())
        {
            methodDefinitions += "<";
            for (std::size_t index = 0; index < classStmt.generics.size(); ++index)
            {
                if (index != 0)
                {
                    methodDefinitions += ',';
                }
                methodDefinitions += "_obn_" + classStmt.generics[index];
            }
            methodDefinitions += ">";
        }
        methodDefinitions += "::" + className + "(" + args + "){" + content + "}";
        return result;
    }
    std::string evaluate_class_member_stmt(Core& core, std::unique_ptr<Stmt> member, const ClassTypeStmt& classStmt, std::string& methodDefinitions)
    {
        if (auto var = dynamic_cast<VarDeclarationStmt*>(member.get()))
        {
            member.release();
            return evaluate_var_decl_stmt(core, std::unique_ptr<VarDeclarationStmt>(var)) + ";";
        }
        if (auto func = dynamic_cast<FuncDeclarationStmt*>(member.get()))
        {
            member.release();
            return evaluate_class_func_decl_stmt(core, std::unique_ptr<FuncDeclarationStmt>(func), classStmt, methodDefinitions);
        }
        if (auto constructor = dynamic_cast<ConstructorStmt*>(member.get()))
        {
            member.release();
            return evaluate_class_constructor_stmt(core, std::unique_ptr<ConstructorStmt>(constructor), classStmt, methodDefinitions);
        }
        error(1, ErrorType::err_unexpected_token, "Only variable declarations, function declarations, and constructors are supported in types.", member->column, member->line, member->snippet, member->fileName);
        return "";
    }
    std::string class_forward_declaration(const ClassTypeStmt& stmt)
    {
        return class_template_parameters(stmt.generics) + "class _obn_" + stmt.name + ";";
    }
    std::string evaluate_class_type_stmt(Core& core, std::unique_ptr<ClassTypeStmt> stmt, std::string& methodDefinitions)
    {
        const std::unordered_set<std::string> previousInheritedClasses = core.inherited_classes;
        const std::unordered_set<std::string> previousClassFields = core.class_fields;
        core.inherited_classes.clear();
        core.class_fields.clear();
        for (const auto& wrappedMember : stmt->stmts)
        {
            const Stmt* member = nullptr;
            if (const auto* publicMember = dynamic_cast<const PublicStmt*>(wrappedMember.get()))
            {
                member = publicMember->stmt.get();
            }
            else if (const auto* privateMember = dynamic_cast<const PrivateStmt*>(wrappedMember.get()))
            {
                member = privateMember->stmt.get();
            }
            if (const auto* field = dynamic_cast<const VarDeclarationStmt*>(member))
            {
                core.class_fields.insert(field->identifier);
            }
        }
        for (const auto& base : stmt->bases)
        {
            core.inherited_classes.insert(base->name);
        }
        std::string result = class_template_parameters(stmt->generics) + "class _obn_" + stmt->name;
        if (!stmt->bases.empty())
        {
            result += ':';
            for (std::size_t index = 0; index < stmt->bases.size(); ++index)
            {
                if (index != 0)
                {
                    result += ',';
                }
                result += "public " + evaluate_type_stmt(core, std::move(stmt->bases[index]));
            }
        }
        result += "{";
        for (auto& wrappedMember : stmt->stmts)
        {
            if (auto constructor = dynamic_cast<ConstructorStmt*>(wrappedMember.get()))
            {
                wrappedMember.release();
                result += "public:";
                result += evaluate_class_constructor_stmt(core, std::unique_ptr<ConstructorStmt>(constructor), *stmt, methodDefinitions);
                continue;
            }
            std::unique_ptr<Stmt> member;
            if (auto publicMember = dynamic_cast<PublicStmt*>(wrappedMember.get()))
            {
                result += "public:";
                member = std::move(publicMember->stmt);
            }
            else if (auto privateMember = dynamic_cast<PrivateStmt*>(wrappedMember.get()))
            {
                if (dynamic_cast<VarDeclarationStmt*>(privateMember->stmt.get()))
                {
                    result += "protected:";
                }
                else
                {
                    result += "private:";
                }
                member = std::move(privateMember->stmt);
            }
            if (member)
            {
                result += evaluate_class_member_stmt(core, std::move(member), *stmt, methodDefinitions);
            }
        }
        core.inherited_classes = previousInheritedClasses;
        core.class_fields = previousClassFields;
        return result + "};";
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
    if (const auto* symbol = dynamic_cast<const SymbolExpr*>(stmt->value.get()); symbol && core.class_fields.find(symbol->value) != core.class_fields.end())
    {
        return decl_ret("std::move(" + evaluate_expr(core, std::move(stmt->value)) + ")");
    }
    return decl_ret(evaluate_expr(core, std::move(stmt->value)));
}
std::string evaluate_namespace_stmt(Core& core, std::unique_ptr<NamespaceStmt> namespaceStmt)
{
    return "struct{" + evaluate_stmt(core, std::move(namespaceStmt->block)) + "}inline constexpr _obn_" + namespaceStmt->name + "{};";
}
std::string generate(Core& core, BlockStmt block, bool first = true)
{
    std::string res;
    std::string classDefinitions;
    std::string classMethodDefinitions;
    std::unordered_map<std::string, std::size_t> classIndices;
    std::vector<ClassTypeStmt*> classes;
    std::unordered_map<std::string, std::size_t> aliasIndices;
    std::vector<AliasTypeStmt*> aliases;
    res.reserve(block.body.size() * 16);
    if (first)
    {
        res += evaluate_import_stmt(core, std::make_unique<ImportStmt>(ImportStmt{"@default"}));
    }
    for (std::size_t index = 0; index < block.body.size(); ++index)
    {
        if (auto classStmt = dynamic_cast<ClassTypeStmt*>(block.body[index].get()))
        {
            classes.push_back(classStmt);
            classIndices.emplace(classStmt->name, index);
            core.forward_declarations += class_forward_declaration(*classStmt);
        }
        else if (auto aliasStmt = dynamic_cast<AliasTypeStmt*>(block.body[index].get()))
        {
            aliases.push_back(aliasStmt);
            aliasIndices.emplace(aliasStmt->name, index);
        }
    }
    std::vector<std::size_t> orderedAliases;
    std::vector<unsigned char> aliasVisitStates(block.body.size(), 0);
    const auto visitAlias = [&](const auto& visitAliasRef, std::size_t index) -> void
    {
        if (aliasVisitStates[index] == 2 || aliasVisitStates[index] == 1)
        {
            return;
        }
        aliasVisitStates[index] = 1;
        const auto* aliasStmt = dynamic_cast<const AliasTypeStmt*>(block.body[index].get());
        std::unordered_set<std::string> genericNames(aliasStmt->generics.begin(), aliasStmt->generics.end());
        std::vector<std::size_t> dependencies;
        collect_alias_dependencies(*aliasStmt->baseType, aliasIndices, genericNames, dependencies);
        for (const std::size_t dependency : dependencies)
        {
            if (aliasVisitStates[dependency] != 1)
            {
                visitAliasRef(visitAliasRef, dependency);
            }
        }
        aliasVisitStates[index] = 2;
        orderedAliases.push_back(index);
    };
    for (const AliasTypeStmt* aliasStmt : aliases)
    {
        const auto aliasIndex = aliasIndices.find(aliasStmt->name);
        if (aliasIndex != aliasIndices.end())
        {
            visitAlias(visitAlias, aliasIndex->second);
        }
    }
    for (const std::size_t index : orderedAliases)
    {
        auto* aliasStmt = dynamic_cast<AliasTypeStmt*>(block.body[index].get());
        block.body[index].release();
        core.forward_declarations += evaluate_alias_type_stmt(core, std::unique_ptr<AliasTypeStmt>(aliasStmt));
    }
    for (const auto& statement : block.body)
    {
        if (const auto* variable = dynamic_cast<const VarDeclarationStmt*>(statement.get()))
        {
            const std::string type = evaluate_type_stmt(core, copy_type_stmt(*variable->type));
            core.forward_declarations += "extern " + std::string(variable->constant ? "const " : "") + type + " _obn_" + variable->identifier + ";";
        }
    }
    std::vector<std::size_t> orderedClasses;
    std::vector<unsigned char> visitStates(block.body.size(), 0);
    const auto visitClass = [&](const auto& visitClassRef, std::size_t index) -> void
    {
        if (visitStates[index] == 2)
        {
            return;
        }
        if (visitStates[index] == 1)
        {
            return;
        }
        visitStates[index] = 1;
        const auto* classStmt = dynamic_cast<ClassTypeStmt*>(block.body[index].get());
        for (const auto& base : classStmt->bases)
        {
            const auto baseClass = classIndices.find(base->name);
            if (baseClass == classIndices.end())
            {
                continue;
            }
            if (visitStates[baseClass->second] == 1)
            {
                error(1, ErrorType::err_unexpected_token, "Class inheritance cannot contain a cycle.", base->column, base->line, base->snippet, base->fileName);
                continue;
            }
            visitClassRef(visitClassRef, baseClass->second);
        }
        visitStates[index] = 2;
        orderedClasses.push_back(index);
    };
    for (const ClassTypeStmt* classStmt : classes)
    {
        const auto classIndex = classIndices.find(classStmt->name);
        if (classIndex != classIndices.end())
        {
            visitClass(visitClass, classIndex->second);
        }
    }
    for (const std::size_t index : orderedClasses)
    {
        auto* classStmt = dynamic_cast<ClassTypeStmt*>(block.body[index].get());
        block.body[index].release();
        classDefinitions += evaluate_class_type_stmt(core, std::unique_ptr<ClassTypeStmt>(classStmt), classMethodDefinitions);
    }
    for (auto& ptr : block.body)
    {
        if (!ptr || dynamic_cast<ClassTypeStmt*>(ptr.get()))
        {
            continue;
        }
        res += evaluate_stmt(core, std::move(ptr));
    }
    return classDefinitions + classMethodDefinitions + res;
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
    else if (auto nmsp = dynamic_cast<NamespaceStmt*>(stmt.get()))
    {
        stmt.release();
        return evaluate_namespace_stmt(core, std::unique_ptr<NamespaceStmt>(nmsp));
    }
    else if (auto type = dynamic_cast<ClassTypeStmt*>(stmt.get()))
    {
        stmt.release();
        std::string methodDefinitions;
        const std::string classDefinition = evaluate_class_type_stmt(core, std::unique_ptr<ClassTypeStmt>(type), methodDefinitions);
        return classDefinition + methodDefinitions;
    }
    else if (dynamic_cast<AliasTypeStmt*>(stmt.get()))
    {
        return "";
    }
    else if (auto brk = dynamic_cast<BreakStmt*>(stmt.get()))
    {
        stmt.release();
        return "break;";
    }
    else if (auto skip = dynamic_cast<SkipStmt*>(stmt.get()))
    {
        stmt.release();
        return "continue;";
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
    if (auto expr2 = dynamic_cast<UnaryExpr*>(expr.get()))
    {
        const std::uint8_t op = expr2->op;
        expr.release();
        const std::string operand = evaluate_expr(core, std::move(expr2->expr));
        switch (op)
        {
            case TokenKind::tok_not:
                return "(!" + operand + ")";
            case TokenKind::tok_minus:
                return "(-" + operand + ")";
            default:
                return "(+" + operand + ")";
        }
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
        std::string result = "\"";
        for (char character : expr2->value)
        {
            switch (character)
            {
                case '\\':
                    result += "\\\\";
                    break;
                case '"':
                    result += "\\\"";
                    break;
                case '\n':
                    result += "\\n";
                    break;
                case '\t':
                    result += "\\t";
                    break;
                default:
                    result += character;
                    break;
            }
        }
        result += "\"";
        expr.release();
        return "_obn_string(" + result + ')';
    }
    if (auto expr2 = dynamic_cast<BooleanExpr*>(expr.get()))
    {
        const bool value = expr2->value;
        expr.release();
        if (value) return "1";
        return "0";
    }
    if (auto expr2 = dynamic_cast<MemberExpr*>(expr.get()))
    {
        if (auto baseClass = dynamic_cast<SymbolExpr*>(expr2->parent.get()))
        {
            if (core.inherited_classes.find(baseClass->value) != core.inherited_classes.end())
            {
                if (auto method = dynamic_cast<CallExpr*>(expr2->child.get()))
                {
                    const std::string baseName = "_obn_" + baseClass->value;
                    return baseName + "::" + evaluate_call_expr(core, method);
                }
            }
        }
        expr.release();
        return "deref(" + evaluate_expr(core, std::move(expr2->parent)) + ")." + evaluate_expr(core, std::move(expr2->child));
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
        case TokenKind::tok_not_eq:
            return "(" + evaluate_expr(core, std::move(expr->left)) + "!=" + evaluate_expr(core, std::move(expr->right)) + ")";
        case TokenKind::tok_and:
            return "(" + evaluate_expr(core, std::move(expr->left)) + "&&" + evaluate_expr(core, std::move(expr->right)) + ")";
        case TokenKind::tok_or:
            return "(" + evaluate_expr(core, std::move(expr->left)) + "||" + evaluate_expr(core, std::move(expr->right)) + ")";
        default:
            return "UNIMPLEMENTED";
    }
}
std::string evaluate_var_assignment_stmt(Core& core, std::unique_ptr<VarAssignmentStmt> stmt)
{
    std::string result = evaluate_expr(core, std::move(stmt->target));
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
    return "\n#pragma omp simd\nfor(const " + evaluate_type_stmt(core, std::move(stmt->type)) + "&_obn_" + stmt->ident + ":" + evaluate_expr(core, std::move(stmt->iterable)) + "){" + evaluate_stmt(core, std::move(stmt->block)) + '}';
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
        return "_obn_" + expr->name + temp + '(' + args + ')';
    }
    return "_obn_" + expr->name + '(' + args + ')';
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
        const std::string fileExtension = requestedPath.extension().string();
        if (fileExtension == ".h" || fileExtension == ".hpp" || fileExtension == ".hh" || fileExtension == ".hp")
        {
            core.imports += "#include\"" + importedFile + "\"\n";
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