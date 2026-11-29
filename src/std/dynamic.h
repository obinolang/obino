/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_DYNAMIC_H
    #define STDLIB_DYNAMIC_H
    #include "default.h"
    #include <type_traits>
    #include <typeinfo>
    struct DynamicModule
    {
        class _obn_Dynamic
        {
            private:
                void* ptr = nullptr;
                const std::type_info* type = &typeid(void);
                void (*deleter)(void*) = nullptr;
                void* (*cloner)(const void*) = nullptr;
                bool (*equalizer)(const void*, const void*) = nullptr;
                void reset() noexcept
                {
                    if (this->deleter && this->ptr)
                    {
                        this->deleter(this->ptr);
                    }
                    this->ptr = nullptr;
                    this->type = &typeid(void);
                    this->deleter = nullptr;
                    this->cloner = nullptr;
                    this->equalizer = nullptr;
                }
                template<typename T>
                static bool numeric_value(const std::type_info& storedType, const void* storedPtr, long double& value) noexcept
                {
                    if (storedType == typeid(T) && storedPtr)
                    {
                        value = static_cast<long double>(*static_cast<const T*>(storedPtr));
                        return true;
                    }
                    return false;
                }
                static bool get_numeric_value(const std::type_info& storedType, const void* storedPtr, long double& value) noexcept
                {
                    if (storedType == typeid(bool))
                    {
                        return false;
                    }
                    return numeric_value<signed char>(storedType, storedPtr, value)
                        || numeric_value<unsigned char>(storedType, storedPtr, value)
                        || numeric_value<char>(storedType, storedPtr, value)
                        || numeric_value<short>(storedType, storedPtr, value)
                        || numeric_value<unsigned short>(storedType, storedPtr, value)
                        || numeric_value<int>(storedType, storedPtr, value)
                        || numeric_value<unsigned int>(storedType, storedPtr, value)
                        || numeric_value<long>(storedType, storedPtr, value)
                        || numeric_value<unsigned long>(storedType, storedPtr, value)
                        || numeric_value<long long>(storedType, storedPtr, value)
                        || numeric_value<unsigned long long>(storedType, storedPtr, value)
                        || numeric_value<std::int32_t>(storedType, storedPtr, value)
                        || numeric_value<std::uint32_t>(storedType, storedPtr, value)
                        || numeric_value<float>(storedType, storedPtr, value)
                        || numeric_value<double>(storedType, storedPtr, value)
                        || numeric_value<long double>(storedType, storedPtr, value);
                }
                static bool get_numeric_pair(const _obn_Dynamic& lhs, const _obn_Dynamic& rhs, long double& lhsValue, long double& rhsValue) noexcept
                {
                    return get_numeric_value(*lhs.type, lhs.ptr, lhsValue)
                        && get_numeric_value(*rhs.type, rhs.ptr, rhsValue);
                }
            public:
                template<typename T, typename = std::enable_if_t<!std::is_same_v<std::decay_t<T>, _obn_Dynamic>>> _obn_Dynamic(const T& value)
                {
                    using DecayedT = std::decay_t<T>;
                    this->ptr = new DecayedT(value);
                    this->type = &typeid(DecayedT);
                    this->deleter = [](void* p) -> void
                    {
                        delete static_cast<DecayedT*>(p);
                    };
                    this->cloner = [](const void* p) -> void*
                    {
                        return new DecayedT(*static_cast<const DecayedT*>(p));
                    };
                    if constexpr (requires(const DecayedT& lhs, const DecayedT& rhs) { lhs == rhs; })
                    {
                        this->equalizer = [](const void* lhs, const void* rhs) -> bool
                        {
                            return *static_cast<const DecayedT*>(lhs) == *static_cast<const DecayedT*>(rhs);
                        };
                    }
                }
                _obn_Dynamic(const _obn_Dynamic& other)
                {
                    if (other.ptr && other.cloner)
                    {
                        this->ptr = other.cloner(other.ptr);
                        this->type = other.type;
                        this->deleter = other.deleter;
                        this->cloner = other.cloner;
                        this->equalizer = other.equalizer;
                    }
                }
                _obn_Dynamic& operator=(const _obn_Dynamic& other)
                {
                    if (this != &other)
                    {
                        this->reset();
                        if (other.ptr && other.cloner)
                        {
                            this->ptr = other.cloner(other.ptr);
                            this->type = other.type;
                            this->deleter = other.deleter;
                            this->cloner = other.cloner;
                            this->equalizer = other.equalizer;
                        }
                    }
                    return *this;
                }
                _obn_Dynamic(_obn_Dynamic&& other) noexcept : ptr(other.ptr), type(other.type), deleter(other.deleter), cloner(other.cloner), equalizer(other.equalizer)
                {
                    other.ptr = nullptr;
                    other.type = &typeid(void);
                    other.deleter = nullptr;
                    other.cloner = nullptr;
                    other.equalizer = nullptr;
                }
                _obn_Dynamic& operator=(_obn_Dynamic&& other) noexcept
                {
                    if (this != &other)
                    {
                        this->reset();
                        this->ptr = other.ptr;
                        this->type = other.type;
                        this->deleter = other.deleter;
                        this->cloner = other.cloner;
                        this->equalizer = other.equalizer;
                        other.ptr = nullptr;
                        other.type = &typeid(void);
                        other.deleter = nullptr;
                        other.cloner = nullptr;
                        other.equalizer = nullptr;
                    }
                    return *this;
                }
                bool operator==(const _obn_Dynamic& other) const
                {
                    if (!this->ptr || !other.ptr)
                    {
                        return !this->ptr && !other.ptr;
                    }
                    long double lhs = 0;
                    long double rhs = 0;
                    if (get_numeric_pair(*this, other, lhs, rhs))
                    {
                        return lhs == rhs;
                    }
                    return *this->type == *other.type
                        && this->equalizer
                        && this->equalizer(this->ptr, other.ptr);
                }
                bool operator!=(const _obn_Dynamic& other) const
                {
                    return !(*this == other);
                }
                bool operator<(const _obn_Dynamic& other) const
                {
                    long double lhs = 0;
                    long double rhs = 0;
                    if (get_numeric_pair(*this, other, lhs, rhs))
                    {
                        return lhs < rhs;
                    }
                    return false;
                }
                bool operator<= (const _obn_Dynamic& other) const
                {
                    long double lhs = 0;
                    long double rhs = 0;
                    if (get_numeric_pair(*this, other, lhs, rhs))
                    {
                        return lhs <= rhs;
                    }
                    return false;
                }
                bool operator>(const _obn_Dynamic& other) const
                {
                    long double lhs = 0;
                    long double rhs = 0;
                    if (get_numeric_pair(*this, other, lhs, rhs))
                    {
                        return lhs > rhs;
                    }
                    return false;
                }
                bool operator>= (const _obn_Dynamic& other) const
                {
                    long double lhs = 0;
                    long double rhs = 0;
                    if (get_numeric_pair(*this, other, lhs, rhs))
                    {
                        return lhs >= rhs;
                    }
                    return false;
                }
                ~_obn_Dynamic()
                {
                    this->reset();
                }
                template<typename T> const T& get() const
                {
                    using DecayedT = std::decay_t<T>;
                    if (!this->ptr || *this->type != typeid(DecayedT))
                    {
                        _obn_throw("Could not grab the value of a dynamic variable!");
                    }
                    return *static_cast<const DecayedT*>(this->ptr);
                }
                template<typename T, typename = std::enable_if_t<!std::is_same_v<std::decay_t<T>, _obn_Dynamic>>> operator T() const
                {
                    return this->get<T>();
                }
                bool _obn_hasValue() const noexcept
                {
                    return this->ptr != nullptr;
                }
                _obn_string _obn_toString() const
                {
                    if (!this->ptr)
                    {
                        return "null";
                    }
                    if (*this->type == typeid(bool)) return this->get<bool>() ? "true" : "false";
                    if (*this->type == typeid(char)) return _obn_string(1, this->get<char>());
                    if (*this->type == typeid(signed char)) return std::to_string(this->get<signed char>());
                    if (*this->type == typeid(unsigned char)) return std::to_string(this->get<unsigned char>());
                    if (*this->type == typeid(short)) return std::to_string(this->get<short>());
                    if (*this->type == typeid(unsigned short)) return std::to_string(this->get<unsigned short>());
                    if (*this->type == typeid(int)) return std::to_string(this->get<int>());
                    if (*this->type == typeid(unsigned int)) return std::to_string(this->get<unsigned int>());
                    if (*this->type == typeid(long)) return std::to_string(this->get<long>());
                    if (*this->type == typeid(unsigned long)) return std::to_string(this->get<unsigned long>());
                    if (*this->type == typeid(long long)) return std::to_string(this->get<long long>());
                    if (*this->type == typeid(unsigned long long)) return std::to_string(this->get<unsigned long long>());
                    if (*this->type == typeid(std::int32_t)) return std::to_string(this->get<std::int32_t>());
                    if (*this->type == typeid(std::uint32_t)) return std::to_string(this->get<std::uint32_t>());
                    if (*this->type == typeid(float)) return std::to_string(this->get<float>());
                    if (*this->type == typeid(double)) return std::to_string(this->get<double>());
                    if (*this->type == typeid(long double)) return std::to_string(static_cast<double>(this->get<long double>()));
                    if (*this->type == typeid(std::string)) return this->get<std::string>();
                    if (*this->type == typeid(_obn_string)) return this->get<_obn_string>();
                    _obn_string result = "dynamic(";
                    result += this->type->name();
                    result += ")";
                    return result;
                }
        };
    };
    inline constexpr DynamicModule _obn_dynamic{};
    using _obn_Dynamic = DynamicModule::_obn_Dynamic;
#endif