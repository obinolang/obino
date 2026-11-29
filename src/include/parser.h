/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef PARSER_H
    #define PARSER_H
    #include "lexer.h"
    #include <cstdio>
    #include <memory>
    #include <string>
    #include <utility>
    #include <vector>
    struct AstNode
    {
        unsigned line = 0;
        unsigned column = 0;
        std::string snippet;
        std::string fileName;
        virtual ~AstNode() = default;
    };
    struct Stmt : AstNode
    {
        virtual ~Stmt() = default;
    };
    struct Expr : AstNode
    {
        virtual ~Expr() = default;
    };
    struct IntegerExpr : Expr
    {
        int value;
        IntegerExpr(int value) : value(value)
        {}
    };
    struct FloatExpr : Expr
    {
        double value;
        FloatExpr(double value) : value(value)
        {}
    };
    struct StringExpr : Expr
    {
        std::string value;
        StringExpr(std::string value) : value(std::move(value))
        {}
    };
    struct SymbolExpr : Expr
    {
        std::string value;
        SymbolExpr(std::string value) : value(std::move(value))
        {}
    };
    struct BooleanExpr : Expr
    {
        bool value;
        BooleanExpr(bool value) : value(value)
        {}
    };
    struct BinaryExpr : Expr
    {
        std::unique_ptr<Expr> left;
        std::uint8_t op;
        std::unique_ptr<Expr> right;
        BinaryExpr(std::unique_ptr<Expr> left, std::uint8_t op, std::unique_ptr<Expr> right) : left(std::move(left)), op(std::move(op)), right(std::move(right))
        {}
    };
    struct TypeStmt : Stmt
    {
        std::string name;
        std::vector<std::unique_ptr<TypeStmt>> generics;
        TypeStmt(std::string name, std::vector<std::unique_ptr<TypeStmt>> generics) : name(name), generics(std::move(generics))
        {}
    };
    struct CallExpr : Expr
    {
        std::string name;
        std::vector<std::unique_ptr<Expr>> args;
        std::vector<std::unique_ptr<TypeStmt>> generics;
        CallExpr(std::string name, std::vector<std::unique_ptr<Expr>> args, std::vector<std::unique_ptr<TypeStmt>> generics) : name(name), args(std::move(args)), generics(std::move(generics))
        {}
    };
    struct MemberExpr : Expr
    {
        std::unique_ptr<Expr> parent;
        std::unique_ptr<Expr> child;
        MemberExpr(std::unique_ptr<Expr> parent, std::unique_ptr<Expr> child) : parent(std::move(parent)), child(std::move(child))
        {}
    };
    struct UnaryExpr : Expr
    {
        std::uint8_t op;
        std::unique_ptr<Expr> expr;
        UnaryExpr(std::uint8_t op, std::unique_ptr<Expr> expr) : op(op), expr(std::move(expr))
        {}
    };
    struct BlockStmt : Stmt
    {
        std::vector<std::unique_ptr<Stmt>> body;
        BlockStmt(std::vector<std::unique_ptr<Stmt>> body) : body(std::move(body))
        {}
    };
    struct ExpressionStmt : Stmt
    {
        std::unique_ptr<Expr> expression;
        ExpressionStmt(std::unique_ptr<Expr> expression) : expression(std::move(expression))
        {}
    };
    struct VarDeclarationStmt : Stmt
    {
        bool constant;
        std::string identifier;
        std::unique_ptr<TypeStmt> type;
        std::unique_ptr<Expr> value;
        VarDeclarationStmt(bool constant, std::string identifier, std::unique_ptr<TypeStmt> type, std::unique_ptr<Expr> value) : constant(constant), identifier(identifier), type(std::move(type)), value(std::move(value))
        {}
    };
    struct VarAssignmentStmt : Stmt
    {
        std::unique_ptr<Expr> target;
        std::uint8_t op;
        std::unique_ptr<Expr> value;
        VarAssignmentStmt(std::unique_ptr<Expr> target, std::uint8_t op, std::unique_ptr<Expr> value) : target(std::move(target)), op(op), value(std::move(value))
        {}
    };
    struct FuncDeclarationStmt : Stmt
    {
        std::string identifier;
        std::unique_ptr<TypeStmt> type;
        std::vector<std::string> generics;
        std::vector<std::pair<std::unique_ptr<TypeStmt>, std::string>> args;
        std::unique_ptr<BlockStmt> block;
        FuncDeclarationStmt(std::string identifier, std::unique_ptr<TypeStmt> type, std::vector<std::string> generics, std::vector<std::pair<std::unique_ptr<TypeStmt>, std::string>> args, std::unique_ptr<BlockStmt> block) : identifier(identifier), type(std::move(type)), generics(generics), args(std::move(args)), block(std::move(block))
        {}
    };
    struct ReturnStmt : Stmt
    {
        std::unique_ptr<Expr> value;
        ReturnStmt(std::unique_ptr<Expr> value) : value(std::move(value))
        {}
    };
    struct ImportStmt : Stmt
    {
        std::string from;
        ImportStmt(std::string from) : from(from)
        {}
    };
    struct IfStmt : Stmt
    {
        std::vector<std::pair<std::unique_ptr<Expr>, std::unique_ptr<BlockStmt>>> conditions;
        IfStmt(std::vector<std::pair<std::unique_ptr<Expr>, std::unique_ptr<BlockStmt>>> conditions) : conditions(std::move(conditions))
        {}
    };
    struct WhileStmt : Stmt
    {
        std::unique_ptr<Expr> expr;
        std::unique_ptr<BlockStmt> body;
        WhileStmt(std::unique_ptr<Expr> expr, std::unique_ptr<BlockStmt> body) : expr(std::move(expr)), body(std::move(body))
        {}
    };
    struct ForStmt : Stmt
    {
        std::unique_ptr<TypeStmt> type;
        std::string ident;
        std::unique_ptr<Expr> iterable;
        std::unique_ptr<BlockStmt> block;
        ForStmt(std::unique_ptr<TypeStmt> type, std::string ident, std::unique_ptr<Expr> iterable, std::unique_ptr<BlockStmt> block) : type(std::move(type)), ident(ident), iterable(std::move(iterable)), block(std::move(block))
        {}
    };
    struct NamespaceStmt : Stmt
    {
        std::string name;
        std::unique_ptr<BlockStmt> block;
        NamespaceStmt(std::string name, std::unique_ptr<BlockStmt> block) : name(name), block(std::move(block))
        {}
    };
    struct CanBeInClassTypeStmt : Stmt
    {
        virtual ~CanBeInClassTypeStmt() = default;
    };
    struct ConstructorStmt : CanBeInClassTypeStmt
    {
        std::vector<std::pair<std::unique_ptr<TypeStmt>, std::string>> args;
        std::unique_ptr<BlockStmt> block;
        ConstructorStmt(std::vector<std::pair<std::unique_ptr<TypeStmt>, std::string>> args, std::unique_ptr<BlockStmt> block) : args(std::move(args)), block(std::move(block))
        {}
    };
    struct PublicStmt : CanBeInClassTypeStmt
    {
        std::unique_ptr<Stmt> stmt;
        PublicStmt(std::unique_ptr<Stmt> stmt) : stmt(std::move(stmt))
        {}
    };
    struct PrivateStmt : CanBeInClassTypeStmt
    {
        std::unique_ptr<Stmt> stmt;
        PrivateStmt(std::unique_ptr<Stmt> stmt) : stmt(std::move(stmt))
        {}
    };
    struct ClassTypeStmt : Stmt
    {
        std::string name;
        std::vector<std::string> generics;
        std::vector<std::unique_ptr<TypeStmt>> bases;
        std::vector<std::unique_ptr<CanBeInClassTypeStmt>> stmts;
        ClassTypeStmt(std::string name, std::vector<std::string> generics, std::vector<std::unique_ptr<TypeStmt>> bases, std::vector<std::unique_ptr<CanBeInClassTypeStmt>> stmts) : name(name), generics(generics), bases(std::move(bases)), stmts(std::move(stmts))
        {}
    };
    struct AliasTypeStmt : Stmt
    {
        std::string name;
        std::vector<std::string> generics;
        std::unique_ptr<TypeStmt> baseType;
        std::unique_ptr<Expr> whereClause;
        AliasTypeStmt(std::string name, std::vector<std::string> generics, std::unique_ptr<TypeStmt> baseType, std::unique_ptr<Expr> whereClause) : name(name), generics(generics), baseType(std::move(baseType)), whereClause(std::move(whereClause))
        {}
    };
    struct BreakStmt : Stmt
    {
        BreakStmt()
        {}
    };
    struct SkipStmt : Stmt
    {
        SkipStmt()
        {}
    };
    class Parser
    {
        private:
            std::vector<Token> tokens;
            std::string source;
            std::string fileName;
            unsigned pos;
            Token currentToken() const;
            std::uint8_t currentTokenKind() const;
            Token advance();
            Token expect(std::uint8_t kind);
            bool hasTokens() const;
            std::string currentLineSnippet() const;
            std::unique_ptr<Stmt> parseStmt();
            std::unique_ptr<TypeStmt> parseTypeStmt();
            std::unique_ptr<VarDeclarationStmt> parseVarDeclarationStmt();
            std::unique_ptr<VarAssignmentStmt> parseVarAssignmentStmt(std::unique_ptr<Expr> target);
            std::unique_ptr<FuncDeclarationStmt> parseFuncDeclarationStmt();
            std::unique_ptr<IfStmt> parseIfStmt();
            std::unique_ptr<ReturnStmt> parseReturnStmt();
            std::unique_ptr<ImportStmt> parseImportStmt();
            std::unique_ptr<ForStmt> parseForStmt();
            std::unique_ptr<WhileStmt> parseWhileStmt();
            std::unique_ptr<NamespaceStmt> parseNamespaceStmt();
            std::unique_ptr<Stmt> parseTypeDefinitionStmt();
            std::unique_ptr<ClassTypeStmt> parseClassTypeStmt(const std::string& name, std::vector<std::string> generics, std::vector<std::unique_ptr<TypeStmt>> bases);
            std::unique_ptr<AliasTypeStmt> parseAliasTypeStmt(const std::string& name, std::vector<std::string> generics);
            std::unique_ptr<ConstructorStmt> parseConstructorStmt();
            std::unique_ptr<Expr> parseExpr();
            std::unique_ptr<Expr> parseOrExpr();
            std::unique_ptr<Expr> parseAndExpr();
            std::unique_ptr<Expr> parseEqualityExpr();
            std::unique_ptr<Expr> parseMemberExpr();
            std::unique_ptr<Expr> parseCallExpr();
            std::unique_ptr<Expr> parseComparativeExpr();
            std::unique_ptr<Expr> parseAdditiveExpr();
            std::unique_ptr<Expr> parseMultiplicativeExpr();
            std::unique_ptr<Expr> parseExponentialExpr();
            std::unique_ptr<Expr> parseUnaryExpr();
            std::unique_ptr<Expr> parsePrimaryExpr();
            std::pair<std::unique_ptr<Expr>, std::unique_ptr<BlockStmt>> parseIfCondition(bool isElse = false);
            bool isFunctionDeclaration() const;
            bool isVariableDeclaration() const;
            Token peek(unsigned n) const;
        public:
            Parser(std::vector<Token> tokens, std::string source = "", std::string fileName = "");
            ~Parser();
            BlockStmt parse();
    };
#endif