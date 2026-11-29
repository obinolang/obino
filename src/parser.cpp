/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#include "include/parser.h"
#include "include/error.h"
namespace
{
    bool isAssignmentOperator(std::uint8_t kind)
    {
        switch (kind)
        {
            case TokenKind::tok_eq:
            case TokenKind::tok_plus_eq:
            case TokenKind::tok_minus_eq:
            case TokenKind::tok_star_eq:
            case TokenKind::tok_slash_eq:
            case TokenKind::tok_percent_eq:
            case TokenKind::tok_caret_eq:
            case TokenKind::tok_hash_eq:
                return true;
            default:
                return false;
        }
    }
    bool isAssignableExpression(const Expr* expr)
    {
        return dynamic_cast<const SymbolExpr*>(expr) != nullptr || dynamic_cast<const MemberExpr*>(expr) != nullptr;
    }
}
std::string sourceLineSnippet(const std::string& source, unsigned line)
{
    if (source.empty())
    {
        return "";
    }
    std::size_t lineStart = 0;
    unsigned currentLine = 1;
    for (std::size_t i = 0; i < source.size() && currentLine < line; ++i)
    {
        if (source[i] == '\n')
        {
            ++currentLine;
            lineStart = i + 1;
        }
    }
    if (currentLine != line)
    {
        return "";
    }
    std::size_t lineEnd = source.find('\n', lineStart);
    if (lineEnd == std::string::npos)
    {
        lineEnd = source.size();
    }
    return source.substr(lineStart, lineEnd - lineStart);
}
template<typename NodeType> std::unique_ptr<NodeType> withLocation(std::unique_ptr<NodeType> node, unsigned line, unsigned column, std::string snippet, std::string fileName)
{
    node->line = line;
    node->column = column;
    node->snippet = std::move(snippet);
    node->fileName = std::move(fileName);
    return node;
}
template<typename NodeType> std::unique_ptr<NodeType> withLocation(std::unique_ptr<NodeType> node, const Token& token, const std::string& source, const std::string& fileName)
{
    return withLocation(std::move(node), token.row, token.col, sourceLineSnippet(source, token.row), fileName);
}
Token Parser::peek(unsigned n) const
{
    std::size_t index = this->pos + n;
    if (index < this->tokens.size())
    {
        return this->tokens[index];
    }
    return this->tokens[this->tokens.size() - 1];
}
bool Parser::isFunctionDeclaration() const
{
    unsigned offset = 0;
    if (this->peek(offset).kind == TokenKind::tok_const)
    {
        ++offset;
    }
    const std::uint8_t typeKind = this->peek(offset).kind;
    if (typeKind != TokenKind::tok_ident && typeKind != TokenKind::tok_predefined_type)
    {
        return false;
    }
    ++offset;
    if (this->peek(offset).kind == TokenKind::tok_open_paren)
    {
        unsigned genericDepth = 0;
        do
        {
            const std::uint8_t kind = this->peek(offset).kind;
            if (kind == TokenKind::tok_open_paren)
            {
                ++genericDepth;
            }
            else if (kind == TokenKind::tok_closed_paren)
            {
                --genericDepth;
            }
            ++offset;
        } while (genericDepth > 0 && this->peek(offset - 1).kind != TokenKind::tok_eof);
    }
    return this->peek(offset).kind == TokenKind::tok_ident && this->peek(offset + 1).kind == TokenKind::tok_open_paren;
}
bool Parser::isVariableDeclaration() const
{
    unsigned offset = 0;
    if (this->peek(offset).kind == TokenKind::tok_const)
    {
        ++offset;
    }
    const std::uint8_t typeKind = this->peek(offset).kind;
    if (typeKind != TokenKind::tok_ident && typeKind != TokenKind::tok_predefined_type)
    {
        return false;
    }
    ++offset;
    if (this->peek(offset).kind == TokenKind::tok_open_paren)
    {
        unsigned genericDepth = 0;
        do
        {
            const std::uint8_t kind = this->peek(offset).kind;
            if (kind == TokenKind::tok_open_paren)
            {
                ++genericDepth;
            }
            else if (kind == TokenKind::tok_closed_paren)
            {
                --genericDepth;
            }
            ++offset;
        } while (genericDepth > 0 && this->peek(offset - 1).kind != TokenKind::tok_eof);
    }
    return this->peek(offset).kind == TokenKind::tok_ident && this->peek(offset + 1).kind == TokenKind::tok_eq;
}
Token Parser::currentToken() const
{
    return this->tokens[this->pos];
}
std::uint8_t Parser::currentTokenKind() const
{
    return this->currentToken().kind;
}
Token Parser::advance()
{
    const Token tk = this->currentToken();
    ++(this->pos);
    return tk;
}
Token Parser::expect(std::uint8_t kind)
{
    const Token tk = this->advance();
    if (tk.kind != kind)
    {
        error(1, ErrorType::err_unexpected_token, "Unexpected token: " + tk.value, tk.col, tk.row, this->currentLineSnippet(), this->fileName);
    }
    return tk;
}
std::string Parser::currentLineSnippet() const
{
    const Token current = this->currentToken();
    return sourceLineSnippet(this->source, current.row);
}
bool Parser::hasTokens() const
{
    return this->pos < this->tokens.size() && this->currentTokenKind() != TokenKind::tok_eof;
}
std::unique_ptr<Expr> Parser::parseExpr()
{
    return this->parseOrExpr();
}
std::unique_ptr<Expr> Parser::parseOrExpr()
{
    std::unique_ptr<Expr> left = this->parseAndExpr();
    if (!left)
    {
        return nullptr;
    }
    while (this->currentTokenKind() == TokenKind::tok_or)
    {
        const std::uint8_t op = this->advance().kind;
        std::unique_ptr<Expr> right = this->parseAndExpr();
        if (!right)
        {
            return nullptr;
        }
        const unsigned line = left->line;
        const unsigned column = left->column;
        const std::string snippet = left->snippet;
        left = withLocation(std::make_unique<BinaryExpr>(BinaryExpr{
            std::move(left),
            op,
            std::move(right)
        }), line, column, snippet, this->fileName);
    }
    return left;
}
std::unique_ptr<Expr> Parser::parseAndExpr()
{
    std::unique_ptr<Expr> left = this->parseEqualityExpr();
    if (!left)
    {
        return nullptr;
    }
    while (this->currentTokenKind() == TokenKind::tok_and)
    {
        const std::uint8_t op = this->advance().kind;
        std::unique_ptr<Expr> right = this->parseEqualityExpr();
        if (!right)
        {
            return nullptr;
        }
        const unsigned line = left->line;
        const unsigned column = left->column;
        const std::string snippet = left->snippet;
        left = withLocation(std::make_unique<BinaryExpr>(BinaryExpr{
            std::move(left),
            op,
            std::move(right)
        }), line, column, snippet, this->fileName);
    }
    return left;
}
std::unique_ptr<Expr> Parser::parseEqualityExpr()
{
    std::unique_ptr<Expr> left = this->parseComparativeExpr();
    if (!left)
    {
        return nullptr;
    }
    while (this->currentTokenKind() == TokenKind::tok_eq_eq || this->currentTokenKind() == TokenKind::tok_not_eq)
    {
        const std::uint8_t op = this->advance().kind;
        std::unique_ptr<Expr> right = this->parseComparativeExpr();
        if (!right)
        {
            return nullptr;
        }
        const unsigned line = left->line;
        const unsigned column = left->column;
        const std::string snippet = left->snippet;
        left = withLocation(std::make_unique<BinaryExpr>(BinaryExpr{
            std::move(left),
            op,
            std::move(right)
        }), line, column, snippet, this->fileName);
    }
    return left;
}
std::unique_ptr<Expr> Parser::parseMemberExpr()
{
    const Token tk = this->currentToken();
    std::unique_ptr<Expr> left = this->parseCallExpr();
    if (!left)
    {
        return nullptr;
    }
    if (this->currentTokenKind() != TokenKind::tok_dot)
    {
        return left;
    }
    while (this->currentTokenKind() == TokenKind::tok_dot)
    {
        this->advance();
        std::unique_ptr<Expr> right = this->parseCallExpr();
        if (!right)
        {
            return nullptr;
        }
        left = withLocation(std::make_unique<MemberExpr>(MemberExpr{
            std::move(left),
            std::move(right)
        }), tk, this->source, this->fileName);
    }
    return left;
}
std::unique_ptr<Expr> Parser::parseCallExpr()
{
    const Token tk = this->currentToken();
    if (tk.kind != TokenKind::tok_ident || this->peek(1).kind != TokenKind::tok_open_paren)
    {
        return this->parsePrimaryExpr();
    }
    this->advance();
    const std::string name = tk.value;
    this->expect(TokenKind::tok_open_paren);
    std::vector<std::unique_ptr<Expr>> args = {};
    while (this->currentTokenKind() != TokenKind::tok_closed_paren)
    {
        args.push_back(std::move(this->parseExpr()));
        if (this->currentTokenKind() != TokenKind::tok_closed_paren)
        {
            this->expect(TokenKind::tok_comma);
        }
    }
    this->advance();
    std::vector<std::unique_ptr<TypeStmt>> generics = {};
    if (this->currentTokenKind() == TokenKind::tok_open_paren)
    {
        this->advance();
        while (this->currentTokenKind() != TokenKind::tok_closed_paren)
        {
            if (this->currentTokenKind() == TokenKind::tok_eof)
            {
                error(1, ErrorType::err_unexpected_token, "Incomplete generics on function call!", this->currentToken().col, this->currentToken().row, currentLineSnippet(), this->fileName);
                return withLocation(std::make_unique<CallExpr>(CallExpr{
                    name,
                    std::move(args),
                    std::move(generics)
                }), tk, this->source, this->fileName);
            }
            if (this->currentTokenKind() == TokenKind::tok_newline)
            {
                this->advance();
                continue;
            }
            generics.push_back(this->parseTypeStmt());
            if (this->currentTokenKind() != TokenKind::tok_closed_paren)
            {
                this->expect(TokenKind::tok_comma);
            }
        }
        this->advance();
    }
    return withLocation(std::make_unique<CallExpr>(CallExpr{
        name,
        std::move(args),
        std::move(generics)
    }), tk, this->source, this->fileName);
}
std::unique_ptr<Expr> Parser::parseComparativeExpr()
{
    std::unique_ptr<Expr> left = this->parseAdditiveExpr();
    if (!left)
    {
        return nullptr;
    }
    while (this->currentTokenKind() == TokenKind::tok_lt || this->currentTokenKind() == TokenKind::tok_lt_eq || this->currentTokenKind() == TokenKind::tok_gt || this->currentTokenKind() == TokenKind::tok_gt_eq)
    {
        const std::uint8_t op = this->advance().kind;
        std::unique_ptr<Expr> right = this->parseAdditiveExpr();
        if (!right)
        {
            return nullptr;
        }
        const unsigned line = left->line;
        const unsigned column = left->column;
        const std::string snippet = left->snippet;
        left = withLocation(std::make_unique<BinaryExpr>(BinaryExpr{
            std::move(left),
            op,
            std::move(right)
        }), line, column, snippet, this->fileName);
    }
    return std::move(left);
}
std::unique_ptr<Expr> Parser::parseExponentialExpr()
{
    std::unique_ptr<Expr> left = this->parseMemberExpr();
    if (!left)
    {
        return nullptr;
    }
    if (this->currentTokenKind() == TokenKind::tok_caret || this->currentTokenKind() == TokenKind::tok_hash)
    {
        const std::uint8_t op = this->advance().kind;
        std::unique_ptr<Expr> right = this->parseUnaryExpr();
        if (!right)
        {
            return nullptr;
        }
        const unsigned line = left->line;
        const unsigned column = left->column;
        const std::string snippet = left->snippet;
        left = withLocation(std::make_unique<BinaryExpr>(BinaryExpr{
            std::move(left),
            op,
            std::move(right)
        }), line, column, snippet, this->fileName);
    }
    return left;
}
std::unique_ptr<Expr> Parser::parseUnaryExpr()
{
    const std::uint8_t op = this->currentTokenKind();
    if (op == TokenKind::tok_not || op == TokenKind::tok_minus || op == TokenKind::tok_plus)
    {
        const Token token = this->advance();
        std::unique_ptr<Expr> operand = this->parseUnaryExpr();
        if (!operand)
        {
            return nullptr;
        }
        return withLocation(std::make_unique<UnaryExpr>(UnaryExpr{
            op,
            std::move(operand)
        }), token, this->source, this->fileName);
    }
    return this->parseExponentialExpr();
}
std::unique_ptr<Expr> Parser::parseMultiplicativeExpr()
{
    std::unique_ptr<Expr> left = this->parseUnaryExpr();
    if (!left)
    {
        return nullptr;
    }
    while (this->currentTokenKind() == TokenKind::tok_star || this->currentTokenKind() == TokenKind::tok_slash || this->currentTokenKind() == TokenKind::tok_percent)
    {
        const std::uint8_t op = this->advance().kind;
        std::unique_ptr<Expr> right = this->parseUnaryExpr();
        if (!right)
        {
            return nullptr;
        }
        const unsigned line = left->line;
        const unsigned column = left->column;
        const std::string snippet = left->snippet;
        left = withLocation(std::make_unique<BinaryExpr>(BinaryExpr{
            std::move(left),
            op,
            std::move(right)
        }), line, column, snippet, this->fileName);
    }
    return left;
}
std::unique_ptr<Expr> Parser::parseAdditiveExpr()
{
    std::unique_ptr<Expr> left = this->parseMultiplicativeExpr();
    if (!left)
    {
        return nullptr;
    }
    while (this->currentTokenKind() == TokenKind::tok_plus || this->currentTokenKind() == TokenKind::tok_minus)
    {
        const std::uint8_t op = this->advance().kind;
        std::unique_ptr<Expr> right = this->parseMultiplicativeExpr();
        if (!right)
        {
            return nullptr;
        }
        const unsigned line = left->line;
        const unsigned column = left->column;
        const std::string snippet = left->snippet;
        left = withLocation(std::make_unique<BinaryExpr>(BinaryExpr{
            std::move(left),
            op,
            std::move(right)
        }), line, column, snippet, this->fileName);
    }
    return left;
}
std::unique_ptr<Expr> Parser::parsePrimaryExpr()
{
    const Token token = this->currentToken();
    const std::uint8_t tk = token.kind;
    switch (tk)
    {
        case TokenKind::tok_ident:
            this->advance();
            return withLocation(std::make_unique<SymbolExpr>(SymbolExpr{token.value}), token, this->source, this->fileName);
        case TokenKind::tok_int:
            this->advance();
            return withLocation(std::make_unique<IntegerExpr>(IntegerExpr{std::stoi(token.value)}), token, this->source, this->fileName);
        case TokenKind::tok_float:
            this->advance();
            return withLocation(std::make_unique<FloatExpr>(FloatExpr{std::stod(token.value)}), token, this->source, this->fileName);
        case TokenKind::tok_string:
            this->advance();
            return withLocation(std::make_unique<StringExpr>(StringExpr{token.value.substr(1)}), token, this->source, this->fileName);
        case TokenKind::tok_false:
        case TokenKind::tok_true:
            this->advance();
            return withLocation(std::make_unique<BooleanExpr>(BooleanExpr{token.kind == TokenKind::tok_true}), token, this->source, this->fileName);
        case TokenKind::tok_open_paren:
        {
            this->advance();
            std::unique_ptr<Expr> value = this->parseExpr();
            this->expect(TokenKind::tok_closed_paren);
            return std::move(value);
        }
        default:
        {
            const Token current = this->currentToken();
            const std::string snippet = this->currentLineSnippet();
            error(1, ErrorType::err_unexpected_token, "Unexpected token: " + current.value, current.col, current.row, snippet, this->fileName);
            return nullptr;
        }
    }
}
std::pair<std::unique_ptr<Expr>, std::unique_ptr<BlockStmt>> Parser::parseIfCondition(bool isElse)
{
    this->advance();
    std::unique_ptr<Expr> expr = std::make_unique<BooleanExpr>(BooleanExpr{true});
    if (!isElse)
    {
        expr = this->parseExpr();
    }
    if (this->currentTokenKind() != TokenKind::tok_newline || this->peek(1).kind != TokenKind::tok_indent)
    {
        return std::make_pair(std::move(expr), std::make_unique<BlockStmt>(BlockStmt{{}}));
    }
    this->advance();
    this->advance();
    std::vector<std::unique_ptr<Stmt>> body = {};
    while (this->currentTokenKind() != TokenKind::tok_dedent && this->currentTokenKind() != TokenKind::tok_eof)
    {
        std::unique_ptr<Stmt> statement = this->parseStmt();
        if (!statement)
        {
            break;
        }
        body.push_back(std::move(statement));
    }
    if (this->currentTokenKind() == TokenKind::tok_dedent)
    {
        this->advance();
    }
    return std::make_pair(std::move(expr), std::make_unique<BlockStmt>(BlockStmt{std::move(body)}));
}
std::unique_ptr<IfStmt> Parser::parseIfStmt()
{
    std::vector<std::pair<std::unique_ptr<Expr>, std::unique_ptr<BlockStmt>>> conditions = {};
    const Token tk = this->currentToken();
    bool firstCondition = true;
    while (this->currentTokenKind() == TokenKind::tok_if || this->currentTokenKind() == TokenKind::tok_elseif || this->currentTokenKind() == TokenKind::tok_else)
    {
        const std::uint8_t kind = this->currentTokenKind();
        if (firstCondition && kind != TokenKind::tok_if)
        {
            const Token unexpected = this->currentToken();
            error(1, ErrorType::err_unexpected_token, "Cannot use " + unexpected.value + " without a condition! Try using \"if\" instead.", unexpected.col, unexpected.row, this->currentLineSnippet(), this->fileName);
            return nullptr;
        }
        std::pair<std::unique_ptr<Expr>, std::unique_ptr<BlockStmt>> condition = this->parseIfCondition(kind == TokenKind::tok_else);
        if (!condition.first || !condition.second)
        {
            return nullptr;
        }
        conditions.push_back(std::move(condition));
        firstCondition = false;
        if (kind == TokenKind::tok_else)
        {
            return withLocation(std::make_unique<IfStmt>(std::move(conditions)), tk, this->source, this->fileName);
        }
    }
    return withLocation(std::make_unique<IfStmt>(std::move(conditions)), tk, this->source, this->fileName);
}
std::unique_ptr<TypeStmt> Parser::parseTypeStmt()
{
    const Token tk = this->advance();
    if (tk.kind != TokenKind::tok_predefined_type && tk.kind != TokenKind::tok_ident)
    {
        error(1, ErrorType::err_unexpected_token, "Did not expect token \"" + tk.value + "\" in variable definition!", tk.col, tk.row, currentLineSnippet(), this->fileName);
    }
    std::vector<std::unique_ptr<TypeStmt>> generics = {};
    if (this->currentTokenKind() == TokenKind::tok_open_paren)
    {
        this->advance();
        while (this->currentTokenKind() != TokenKind::tok_closed_paren && this->currentTokenKind() != TokenKind::tok_eof)
        {
            if (this->currentTokenKind() == TokenKind::tok_newline)
            {
                this->advance();
                continue;
            }
            std::unique_ptr<TypeStmt> generic = this->parseTypeStmt();
            generics.push_back(std::move(generic));
            if (this->currentTokenKind() == TokenKind::tok_comma)
            {
                this->advance();
            }
        }
        if (this->currentTokenKind() == TokenKind::tok_closed_paren)
        {
            this->advance();
        }
    }
    return withLocation(std::make_unique<TypeStmt>(TypeStmt{
        tk.value,
        std::move(generics)
    }), tk, this->source, this->fileName);
}
std::unique_ptr<VarDeclarationStmt> Parser::parseVarDeclarationStmt()
{
    const Token start = this->currentToken();
    const bool isConstant = this->currentTokenKind() == TokenKind::tok_const;
    if (isConstant)
    {
        this->advance();
    }
    std::unique_ptr<TypeStmt> type = this->parseTypeStmt();
    const std::string ident = this->expect(TokenKind::tok_ident).value;
    this->expect(TokenKind::tok_eq);
    std::unique_ptr<Expr> expr = this->parseExpr();
    if (this->currentTokenKind() != TokenKind::tok_eof && this->currentTokenKind() != TokenKind::tok_dedent)
    {
        this->expect(TokenKind::tok_newline);
    }
    return withLocation(std::make_unique<VarDeclarationStmt>(VarDeclarationStmt{
        isConstant,
        ident,
        std::move(type),
        std::move(expr)
    }), start, this->source, this->fileName);
}
std::unique_ptr<WhileStmt> Parser::parseWhileStmt()
{
    const Token tk = this->advance();
    std::unique_ptr<Expr> expr = this->parseExpr();
    if (this->currentTokenKind() != TokenKind::tok_newline || this->peek(1).kind != TokenKind::tok_indent)
    {
        return withLocation(std::make_unique<WhileStmt>(std::move(expr), std::make_unique<BlockStmt>(BlockStmt{{}})), tk, this->source, this->fileName);
    }
    std::vector<std::unique_ptr<Stmt>> body = {};
    while (this->currentTokenKind() != TokenKind::tok_dedent && this->currentTokenKind() != TokenKind::tok_eof)
    {
        std::unique_ptr<Stmt> statement = this->parseStmt();
        if (!statement)
        {
            break;
        }
        body.push_back(std::move(statement));
    }
    if (this->currentTokenKind() == TokenKind::tok_dedent)
    {
        this->advance();
    }
    return withLocation(std::make_unique<WhileStmt>(std::move(expr), std::make_unique<BlockStmt>(BlockStmt{std::move(body)})), tk, this->source, this->fileName);
}
std::unique_ptr<ForStmt> Parser::parseForStmt()
{
    const Token tk = this->advance();
    std::unique_ptr<TypeStmt> type = this->parseTypeStmt();
    const std::string ident = this->expect(TokenKind::tok_ident).value;
    this->expect(TokenKind::tok_in);
    std::unique_ptr<Expr> expr = this->parseExpr();
    if (this->currentTokenKind() != TokenKind::tok_newline || this->peek(1).kind != TokenKind::tok_indent)
    {
        return withLocation(std::make_unique<ForStmt>(std::move(type), ident, std::move(expr), std::make_unique<BlockStmt>(BlockStmt{{}})), tk, this->source, this->fileName);
    }
    std::vector<std::unique_ptr<Stmt>> body = {};
    while (this->currentTokenKind() != TokenKind::tok_dedent && this->currentTokenKind() != TokenKind::tok_eof)
    {
        std::unique_ptr<Stmt> statement = this->parseStmt();
        if (!statement)
        {
            break;
        }
        body.push_back(std::move(statement));
    }
    if (this->currentTokenKind() == TokenKind::tok_dedent)
    {
        this->advance();
    }
    return withLocation(std::make_unique<ForStmt>(std::move(type), ident, std::move(expr), std::make_unique<BlockStmt>(BlockStmt{std::move(body)})), tk, this->source, this->fileName);
}
std::unique_ptr<FuncDeclarationStmt> Parser::parseFuncDeclarationStmt()
{
    const Token start = this->currentToken();
    if (this->currentTokenKind() == TokenKind::tok_const)
    {
        error(1, ErrorType::err_unexpected_token, "Functions cannot be made constant!", this->currentToken().col, this->currentToken().row, currentLineSnippet(), this->fileName);
        this->advance();
    }
    std::unique_ptr<TypeStmt> type = this->parseTypeStmt();
    const std::string name = this->expect(TokenKind::tok_ident).value;
    this->expect(TokenKind::tok_open_paren);
    std::vector<std::pair<std::unique_ptr<TypeStmt>, std::string>> args = {};
    while (this->currentTokenKind() != TokenKind::tok_closed_paren)
    {
        std::unique_ptr<TypeStmt> argtype = this->parseTypeStmt();
        const std::string argname = this->expect(TokenKind::tok_ident).value;
        if (this->currentTokenKind() != TokenKind::tok_closed_paren)
        {
            this->expect(TokenKind::tok_comma);
        }
        args.push_back(std::make_pair(std::move(argtype), argname));
    }
    this->advance();
    std::vector<std::string> generics = {};
    if (this->currentTokenKind() == TokenKind::tok_open_paren)
    {
        this->advance();
        while (this->currentTokenKind() != TokenKind::tok_open_paren)
        {
            if (this->currentTokenKind() == TokenKind::tok_eof)
            {
                error(1, ErrorType::err_unexpected_token, "Incomplete function definition generics! Try adding a \")\".", this->currentToken().col, this->currentToken().row, currentLineSnippet(), this->fileName);
                return withLocation(std::make_unique<FuncDeclarationStmt>(FuncDeclarationStmt{
                    name,
                    std::move(type),
                    std::move(generics),
                    std::move(args),
                    withLocation(std::make_unique<BlockStmt>(BlockStmt{
                        {}
                    }), start, this->source, this->fileName)
                }), start, this->source, this->fileName);
            }
            switch (this->currentTokenKind())
            {
                case TokenKind::tok_newline:
                    this->advance();
                    break;
                default:
                {
                    const std::string name = this->expect(TokenKind::tok_ident).value;
                    if (this->peek(1).kind != TokenKind::tok_closed_bracket)
                    {
                        this->expect(TokenKind::tok_comma);
                    }
                    generics.push_back(name);
                }
            }
        }
    }
    if (this->currentTokenKind() != TokenKind::tok_newline)
    {
        return withLocation(std::make_unique<FuncDeclarationStmt>(FuncDeclarationStmt{
            name,
            std::move(type),
            std::move(generics),
            std::move(args),
            withLocation(std::make_unique<BlockStmt>(BlockStmt{
                {}
            }), start, this->source, this->fileName)
        }), start, this->source, this->fileName);
    }
    this->advance();
    if (this->currentTokenKind() != TokenKind::tok_indent)
    {
        return withLocation(std::make_unique<FuncDeclarationStmt>(FuncDeclarationStmt{
            name,
            std::move(type),
            std::move(generics),
            std::move(args),
            withLocation(std::make_unique<BlockStmt>(BlockStmt{
                {}
            }), start, this->source, this->fileName)
        }), start, this->source, this->fileName);
    }
    const Token bodyStart = this->currentToken();
    this->advance();
    std::unique_ptr<BlockStmt> stmt = withLocation(std::make_unique<BlockStmt>(BlockStmt{{}}), bodyStart, this->source, this->fileName);
    while (this->currentTokenKind() != TokenKind::tok_dedent && this->currentTokenKind() != TokenKind::tok_eof)
    {
        std::unique_ptr<Stmt> statement = this->parseStmt();
        if (!statement)
        {
            break;
        }
        stmt->body.push_back(std::move(statement));
    }
    if (this->currentTokenKind() == TokenKind::tok_dedent)
    {
        this->advance();
    }
    return withLocation(std::make_unique<FuncDeclarationStmt>(FuncDeclarationStmt{
        name,
        std::move(type),
        std::move(generics),
        std::move(args),
        std::move(stmt)
    }), start, this->source, this->fileName);
}
std::unique_ptr<ReturnStmt> Parser::parseReturnStmt()
{
    const Token start = this->advance();
    std::unique_ptr<Expr> value;
    if (this->currentTokenKind() != TokenKind::tok_newline && this->currentTokenKind() != TokenKind::tok_dedent && this->currentTokenKind() != TokenKind::tok_eof)
    {
        value = this->parseExpr();
    }
    return withLocation(std::make_unique<ReturnStmt>(ReturnStmt{
        std::move(value)
    }), start, this->source, this->fileName);
}
std::unique_ptr<ImportStmt> Parser::parseImportStmt()
{
    const Token start = this->advance();
    const std::string importPath = this->expect(TokenKind::tok_string).value;
    return withLocation(std::make_unique<ImportStmt>(ImportStmt{
        importPath.empty() ? "" : importPath.substr(1)
    }), start, this->source, this->fileName);
}
std::unique_ptr<VarAssignmentStmt> Parser::parseVarAssignmentStmt(std::unique_ptr<Expr> target)
{
    const unsigned line = target->line;
    const unsigned column = target->column;
    const std::string snippet = target->snippet;
    const std::uint8_t op = this->advance().kind;
    std::unique_ptr<Expr> expr = this->parseExpr();
    return withLocation(std::make_unique<VarAssignmentStmt>(VarAssignmentStmt{
        std::move(target),
        op,
        std::move(expr)
    }), line, column, snippet, this->fileName);
}
std::unique_ptr<NamespaceStmt> Parser::parseNamespaceStmt()
{
    const Token start = this->advance();
    const std::string name = this->expect(TokenKind::tok_ident).value;
    if (this->currentTokenKind() != TokenKind::tok_newline && this->peek(1).kind != TokenKind::tok_indent)
    {
        return withLocation(std::make_unique<NamespaceStmt>(NamespaceStmt{
            name,
            withLocation(std::make_unique<BlockStmt>(BlockStmt{
                {}
            }), this->currentToken(), this->source, this->fileName)
        }), start, this->source, this->fileName);
    }
    this->advance();
    this->advance();
    std::vector<std::unique_ptr<Stmt>> body = {};
    while (this->currentTokenKind() != TokenKind::tok_dedent && this->currentTokenKind() != TokenKind::tok_eof)
    {
        std::unique_ptr<Stmt> statement = this->parseStmt();
        if (!statement)
        {
            break;
        }
        body.push_back(std::move(statement));
    }
    return withLocation(std::make_unique<NamespaceStmt>(NamespaceStmt{
        name,
        withLocation(std::make_unique<BlockStmt>(BlockStmt{
            {}
        }), this->currentToken(), this->source, this->fileName)
    }), start, this->source, this->fileName);
}
std::unique_ptr<ClassTypeStmt> Parser::parseClassTypeStmt(const std::string& name, std::vector<std::string> generics, std::vector<std::unique_ptr<TypeStmt>> bases)
{
    std::unique_ptr<ClassTypeStmt> stmt = std::make_unique<ClassTypeStmt>(ClassTypeStmt{
        name,
        generics,
        std::move(bases),
        {}
    });
    this->expect(TokenKind::tok_newline);
    this->expect(TokenKind::tok_indent);
    while (this->currentTokenKind() != TokenKind::tok_dedent && this->currentTokenKind() != TokenKind::tok_eof)
    {
        if (this->currentTokenKind() == TokenKind::tok_newline)
        {
            this->advance();
            continue;
        }
        const Token current = this->currentToken();
        const bool isPublic = this->currentTokenKind() == TokenKind::tok_public;
        const bool isPrivate = this->currentTokenKind() == TokenKind::tok_private;
        if (!isPublic && !isPrivate && current.kind == TokenKind::tok_ident && current.value == "new" && this->peek(1).kind == TokenKind::tok_open_paren)
        {
            stmt->stmts.push_back(this->parseConstructorStmt());
            continue;
        }
        if (!isPublic && !isPrivate)
        {
            error(1, ErrorType::err_unexpected_token, "All items within a type statement must be marked as private or public!", current.col, current.row, this->currentLineSnippet(), this->fileName);
            while (this->currentTokenKind() != TokenKind::tok_newline && this->currentTokenKind() != TokenKind::tok_dedent && this->currentTokenKind() != TokenKind::tok_eof)
            {
                this->advance();
            }
            continue;
        }
        this->advance();
        std::unique_ptr<Stmt> member;
        if (this->currentToken().kind == TokenKind::tok_ident && this->currentToken().value == "new" && this->peek(1).kind == TokenKind::tok_open_paren)
        {
            member = this->parseConstructorStmt();
        }
        else
        {
            member = this->parseStmt();
        }
        if (!member)
        {
            error(1, ErrorType::err_unexpected_token, "Expected a member declaration after its visibility modifier.", current.col, current.row, this->currentLineSnippet(), this->fileName);
            break;
        }
        if (isPublic)
        {
            stmt->stmts.push_back(withLocation(std::make_unique<PublicStmt>(std::move(member)), current, this->source, this->fileName));
        }
        else
        {
            stmt->stmts.push_back(withLocation(std::make_unique<PrivateStmt>(std::move(member)), current, this->source, this->fileName));
        }
    }
    if (this->currentTokenKind() == TokenKind::tok_dedent)
    {
        this->advance();
    }
    return stmt;
}
std::unique_ptr<ConstructorStmt> Parser::parseConstructorStmt()
{
    const Token start = this->advance();
    this->expect(TokenKind::tok_open_paren);
    std::vector<std::pair<std::unique_ptr<TypeStmt>, std::string>> args;
    while (this->currentTokenKind() != TokenKind::tok_closed_paren && this->currentTokenKind() != TokenKind::tok_eof)
    {
        if (this->currentTokenKind() == TokenKind::tok_newline)
        {
            this->advance();
            continue;
        }
        std::unique_ptr<TypeStmt> type = this->parseTypeStmt();
        const std::string name = this->expect(TokenKind::tok_ident).value;
        args.emplace_back(std::move(type), name);
        if (this->currentTokenKind() == TokenKind::tok_comma)
        {
            this->advance();
        }
        else if (this->currentTokenKind() != TokenKind::tok_closed_paren)
        {
            this->expect(TokenKind::tok_comma);
        }
    }
    this->expect(TokenKind::tok_closed_paren);
    this->expect(TokenKind::tok_newline);
    this->expect(TokenKind::tok_indent);
    std::unique_ptr<BlockStmt> block = std::make_unique<BlockStmt>(BlockStmt{{}});
    while (this->currentTokenKind() != TokenKind::tok_dedent && this->currentTokenKind() != TokenKind::tok_eof)
    {
        if (this->currentTokenKind() == TokenKind::tok_newline)
        {
            this->advance();
            continue;
        }
        std::unique_ptr<Stmt> statement = this->parseStmt();
        if (!statement)
        {
            break;
        }
        block->body.push_back(std::move(statement));
    }
    if (this->currentTokenKind() == TokenKind::tok_dedent)
    {
        this->advance();
    }
    return withLocation(std::make_unique<ConstructorStmt>(std::move(args), std::move(block)), start, this->source, this->fileName);
}
std::unique_ptr<AliasTypeStmt> Parser::parseAliasTypeStmt(const std::string& name, std::vector<std::string> generics)
{
    this->advance();
    std::unique_ptr<TypeStmt> base = this->parseTypeStmt();
    if (this->currentTokenKind() == TokenKind::tok_where)
    {
        this->advance();
        return std::make_unique<AliasTypeStmt>(AliasTypeStmt{name, generics, std::move(base), this->parseExpr()});
    }
    return std::make_unique<AliasTypeStmt>(AliasTypeStmt{name, generics, std::move(base), nullptr});
}
std::unique_ptr<Stmt> Parser::parseTypeDefinitionStmt()
{
    const Token start = this->advance();
    const std::string name = this->expect(TokenKind::tok_ident).value;
    std::vector<std::string> generics = {};
    if (this->currentTokenKind() == TokenKind::tok_open_paren)
    {
        this->advance();
        while (this->currentTokenKind() != TokenKind::tok_closed_paren && this->currentTokenKind() != TokenKind::tok_eof)
        {
            if (this->currentTokenKind() == TokenKind::tok_newline)
            {
                this->advance();
                continue;
            }
            generics.push_back(this->expect(TokenKind::tok_ident).value);
            if (this->currentTokenKind() != TokenKind::tok_closed_paren)
            {
                this->expect(TokenKind::tok_comma);
            }
        }
        this->advance();
    }
    if (this->currentTokenKind() == TokenKind::tok_eq)
    {
        return withLocation(this->parseAliasTypeStmt(name, generics), start, this->source, this->fileName);
    }
    std::vector<std::unique_ptr<TypeStmt>> bases;
    if (this->currentTokenKind() == TokenKind::tok_colon)
    {
        this->advance();
        do
        {
            bases.push_back(this->parseTypeStmt());
            if (this->currentTokenKind() != TokenKind::tok_comma)
            {
                break;
            }
            this->advance();
        } while (this->currentTokenKind() != TokenKind::tok_newline && this->currentTokenKind() != TokenKind::tok_eof);
    }
    if (this->currentTokenKind() == TokenKind::tok_newline && this->peek(1).kind == TokenKind::tok_indent)
    {
        return withLocation(this->parseClassTypeStmt(name, generics, std::move(bases)), start, this->source, this->fileName);
    }
    return withLocation(std::make_unique<ClassTypeStmt>(ClassTypeStmt{
        name,
        generics,
        std::move(bases),
        {}
    }), start, this->source, this->fileName);
}
std::unique_ptr<Stmt> Parser::parseStmt()
{
    switch (this->currentTokenKind())
    {
        case TokenKind::tok_newline:
        case TokenKind::tok_indent:
            this->advance();
            if (this->currentTokenKind() == TokenKind::tok_dedent || this->currentTokenKind() == TokenKind::tok_eof)
            {
                return nullptr;
            }
            return this->parseStmt();
        case TokenKind::tok_const:
        case TokenKind::tok_predefined_type:
            if (this->isFunctionDeclaration())
            {
                return this->parseFuncDeclarationStmt();
            }
            return this->parseVarDeclarationStmt();
        case TokenKind::tok_return:
            return this->parseReturnStmt();
        case TokenKind::tok_import:
            return this->parseImportStmt();
        case TokenKind::tok_if:
        case TokenKind::tok_elseif:
        case TokenKind::tok_else:
            return this->parseIfStmt();
        case TokenKind::tok_while:
            return this->parseWhileStmt();
        case TokenKind::tok_for:
            return this->parseForStmt();
        case TokenKind::tok_type:
            return this->parseTypeDefinitionStmt();
        case TokenKind::tok_break:
        {
            const Token current = this->advance();
            return withLocation(std::make_unique<BreakStmt>(BreakStmt{}), current, this->source, this->fileName);
        }
        case TokenKind::tok_skip:
        {
            const Token current = this->advance();
            return withLocation(std::make_unique<SkipStmt>(SkipStmt{}), current, this->source, this->fileName);
        }
        case TokenKind::tok_ident:
            if (this->isFunctionDeclaration())
            {
                return this->parseFuncDeclarationStmt();
            }
            if (this->isVariableDeclaration())
            {
                return this->parseVarDeclarationStmt();
            }
        default:
        {
            std::unique_ptr<Expr> expr = this->parseExpr();
            if (!expr)
            {
                return nullptr;
            }
            if (isAssignmentOperator(this->currentTokenKind()))
            {
                if (!isAssignableExpression(expr.get()))
                {
                    const Token current = this->currentToken();
                    error(1, ErrorType::err_unexpected_token, "Invalid assignment target.", current.col, current.row, this->currentLineSnippet(), this->fileName);
                    return nullptr;
                }
                return this->parseVarAssignmentStmt(std::move(expr));
            }
            const unsigned line = expr->line;
            const unsigned column = expr->column;
            const std::string snippet = expr->snippet;
            return withLocation(std::make_unique<ExpressionStmt>(ExpressionStmt{
                std::move(expr)
            }), line, column, snippet, this->fileName);
        }
    }
}
BlockStmt Parser::parse()
{
    const Token start = this->currentToken();
    std::vector<std::unique_ptr<Stmt>> body = {};
    while (this->hasTokens())
    {
        std::unique_ptr<Stmt> stmt = this->parseStmt();
        if (!stmt)
        {
            break;
        }
        body.push_back(std::move(stmt));
    }
    BlockStmt block{std::move(body)};
    block.line = start.row;
    block.column = start.col;
    block.snippet = sourceLineSnippet(this->source, start.row);
    block.fileName = this->fileName;
    return block;
}
Parser::Parser(std::vector<Token> tokens, std::string source, std::string fileName)
{
    this->tokens = std::move(tokens);
    this->source = std::move(source);
    this->fileName = std::move(fileName);
    this->pos = 0;
}
Parser::~Parser()
{}