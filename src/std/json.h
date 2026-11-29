/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_JSON_H
    #define STDLIB_JSON_H
    #include "default.h"
    #include <memory>
    #include <optional>
    #include <unordered_map>
    #include <variant>
    struct JsonModule
    {
        struct _obn_JsonValue
        {
            using Array = _obn_list<_obn_JsonValue>;
            using Object = _obn_dict<_obn_string, _obn_JsonValue>;
            _obn_oneof<std::monostate, _obn_string, bool, double, Array, Object> _obn_value;
            _obn_string _obn_toString() const
            {
                return this->_obn_value._obn_toString();
            }
        };
        class _obn_JsonParser
        {
            public: inline _obn_JsonValue _obn_parse();
            private:
                _obn_string source = "";
                std::size_t current = 0;
                inline char currentChar()
                {
                    return this->source[this->current];
                }
                inline void whitespace()
                {
                    while (std::isspace(this->currentChar()))
                    {}
                }
                inline bool isAtEnd()
                {
                    return this->current >= this->source.size();
                }
                inline char advance()
                {
                    if (this->isAtEnd()) return '\0';
                    return this->source[this->current++];
                }
                inline void consume(char c, const _obn_string& errorMessage)
                {
                    if (this->currentChar() != c)
                    {
                        _obn_throw(errorMessage);
                    }
                    this->advance();
                }
                inline bool tryConsume(char c)
                {
                    if (this->currentChar() != c) return false;
                    this->advance();
                    return true;
                }
                inline const _obn_string& handleString()
                {
                    this->consume('"', "Expected an opening quotation mark in JSON!");
                    std::size_t start = this->current;
                    while (this->currentChar() != '"')
                    {
                        this->advance();
                        if (this->isAtEnd() || this->currentChar() == '\n')
                        {
                            break;
                        }
                    }
                    this->consume('"', "Expected a closing quotation mark in JSON!");
                    return source.substr(start, this->current - start);
                }
                inline _obn_JsonValue::Array handleArray()
                {
                    _obn_JsonValue::Array output = {};
                    this->consume('[', "Expected an opening bracket in JSON!");
                    while (true)
                    {
                        this->whitespace();
                        output._obn_append(this->_obn_parse());
                        this->whitespace();
                        if (this->isAtEnd() || !this->tryConsume(','))
                        {
                            break;
                        }
                    }
                    this->consume(']', "Expected a closing bracket in JSON!");
                    return output;
                }
                inline _obn_JsonValue::Object handleObject()
                {
                    _obn_JsonValue::Object output = {};
                    this->consume('{', "Expected an opening brace in JSON!");
                    while (true)
                    {
                        this->whitespace();
                        _obn_string key = this->handleString();
                        this->whitespace();
                        this->consume(':', "Expected a colon separating the key and value in JSON!");
                        this->whitespace();
                        output._obn_append(_obn_pair<_obn_string, _obn_JsonValue>(key, this->_obn_parse()));
                        this->whitespace();
                        if (this->isAtEnd() || !this->tryConsume(','))
                        {
                            break;
                        }
                    }
                    this->consume('}', "Expected a closing brace in JSON!");
                    return output;
                }
                inline double handleNumber()
                {
                    std::size_t start = this->current;
                    while (std::isdigit(this->currentChar()) && !this->isAtEnd())
                    {
                        this->advance();
                    }
                    if (this->tryConsume('.'))
                    {
                        while (std::isdigit(this->currentChar()) && !this->isAtEnd())
                        {
                            this->advance();
                        }
                    }
                    return std::stod(this->source.substr(start, this->currentChar() - start));
                }
                inline std::optional<_obn_JsonValue> tryHandleKeyword()
                {
                    if (this->source.compare(this->current, 4, "true") == 0)
                    {
                        this->current += 4;
                        return _obn_JsonValue{true};
                    }
                    if (this->source.compare(this->current, 5, "false") == 0)
                    {
                        this->current += 5;
                        return _obn_JsonValue{false};
                    }
                    if (this->source.compare(this->current, 4, "null") == 0)
                    {
                        this->current += 4;
                        return _obn_JsonValue{std::monostate{}};
                    }
                    return std::nullopt;
                }
            public:
                _obn_JsonParser(const _obn_string& src) : source(src)
                {}
                ~_obn_JsonParser()
                {}
                inline _obn_string _obn_toString() const
                {
                    return this->source;
                }
                inline _obn_JsonValue _obn_parse()
                {
                    this->whitespace();
                    char c = this->currentChar();
                    switch (c)
                    {
                        case '{':
                            return _obn_JsonValue{this->handleObject()};
                        case '[':
                            return _obn_JsonValue{this->handleArray()};
                        case '"':
                            return _obn_JsonValue{this->handleString()};
                        default:
                            if (std::isdigit(c))
                            {
                                return _obn_JsonValue{this->handleNumber()};
                            }
                            if (auto kw = this->tryHandleKeyword(); kw.has_value())
                            {
                                return *std::move(kw);
                            }
                            _obn_throw("Unexpected character " + std::to_string(c) + " found in JSON source!");
                    }
                }
        };
        inline _obn_JsonValue _obn_parse(const _obn_string& source)
        {
            return _obn_JsonParser(source)._obn_parse();
        }
    };
    inline constexpr JsonModule _obn_json{};
    using _obn_JsonParser = JsonModule::_obn_JsonParser;
#endif