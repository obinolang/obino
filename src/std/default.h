/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_DEFAULT_H
    #define STDLIB_DEFAULT_H
    #include <algorithm>
    #include <cstdint>
    #include <cstdlib>
    #include <cstdio>
    #include <cstddef>
    #include <execution>
    #include <functional>
    #include <iterator>
    #include <memory>
    #include <optional>
    #include <ostream>
    #include <string>
    #include <string_view>
    #include <type_traits>
    #include <utility>
    #include <variant>
    #include <vector>
    #ifdef _WIN32
        #include <windows.h>
        #define _CRT_SECURE_NO_WARNINGS
    #endif
    inline void _obn_throw(const std::string& message, bool exit = true)
    {
        std::fprintf(stderr, "\033[1;31m\033[1merror[OBN-999]\033[0m: %s\n", message.c_str());
        if (exit) std::exit(EXIT_FAILURE);
    }
    struct _obn_string;
    template<typename T> struct _obn_stringifier;
    template<typename T> class _obn_list
    {
        private:
            std::vector<T> values;
            inline void sync_capacity()
            {
                this->_obn_size = this->values.size();
                this->_obn_capacity = this->values.capacity();
            }
        public:
            std::size_t _obn_size;
            std::size_t _obn_capacity;
            inline _obn_list() : values(), _obn_size(0), _obn_capacity(0)
            {}
            template<typename... Args, typename = std::enable_if_t<(sizeof...(Args) > 0) && (std::is_convertible_v<Args, T> && ...)>> inline explicit _obn_list(Args&&... args) : values(), _obn_size(0), _obn_capacity(0)
            {
                (this->values.emplace_back(std::forward<Args>(args)), ...);
                this->sync_capacity();
            }
            template<typename U, std::size_t N, typename = std::enable_if_t<std::is_convertible_v<const U&, T>>> inline explicit _obn_list(const U (&items)[N]) : values(), _obn_size(0), _obn_capacity(0)
            {
                for (const U& item : items)
                {
                    this->values.emplace_back(item);
                }
                this->sync_capacity();
            }
            template<typename U = T, typename = std::enable_if_t<std::is_constructible_v<U, const char*>>> inline _obn_list(int argc, char* const argv[]) : values(), _obn_size(0), _obn_capacity(0)
            {
                for (int index = 0; index < argc; ++index)
                {
                    this->values.emplace_back(argv[index]);
                }
                this->sync_capacity();
            }
            _obn_list(const _obn_list&) = delete;
            _obn_list& operator=(const _obn_list&) = delete;
            inline _obn_list(_obn_list&& other) noexcept : values(std::move(other.values)), _obn_size(other._obn_size), _obn_capacity(other._obn_capacity)
            {
                other._obn_size = 0;
                other._obn_capacity = 0;
            }
            inline _obn_list& operator=(_obn_list&& other) noexcept
            {
                if (this != &other)
                {
                    this->values = std::move(other.values);
                    this->sync_capacity();
                    other._obn_size = 0;
                    other._obn_capacity = 0;
                }
                return *this;
            }
            inline void _obn_append(T item)
            {
                this->values.emplace_back(std::move(item));
                this->sync_capacity();
            }
            inline void _obn_reserve(std::size_t capacity)
            {
                this->values.reserve(capacity);
                this->sync_capacity();
            }
            inline T _obn_pop(void)
            {
                if (this->values.empty())
                {
                    _obn_throw("Cannot pop from an empty list!");
                }
                T item = std::move(this->values.back());
                this->values.pop_back();
                this->sync_capacity();
                return item;
            }
            inline T& _obn_at(std::size_t index)
            {
                if (index >= this->values.size())
                {
                    _obn_throw("Item of index " + std::to_string(index) + " does not exist!");
                }
                return this->values[index];
            }
            inline const T& _obn_at(std::size_t index) const
            {
                if (index >= this->values.size())
                {
                    _obn_throw("Item of index " + std::to_string(index) + " does not exist!");
                }
                return this->values[index];
            }
            inline _obn_list<T> _obn_after(std::size_t index) const
            {
                if (index >= this->values.size())
                {
                    _obn_throw("Item of index " + std::to_string(index) + " does not exist!");
                }
                _obn_list<T> result;
                result._obn_reserve(this->values.size() - index - 1);
                for (std::size_t i = index + 1; i < this->values.size(); ++i)
                {
                    result._obn_append(this->values[i]);
                }
                return result;
            }
            inline _obn_list<T> _obn_before(std::size_t index) const
            {
                if (index >= this->values.size())
                {
                    _obn_throw("Item of index " + std::to_string(index) + " does not exist!");
                }
                _obn_list<T> result;
                result._obn_reserve(index);
                for (std::size_t i = 0; i < index; ++i)
                {
                    result._obn_append(this->values[i]);
                }
                return result;
            }
            inline std::size_t _obn_indexOf(const T& item) const
            {
                for (std::size_t i = 0; i < this->values.size(); ++i)
                {
                    if (this->values[i] == item)
                    {
                        return i;
                    }
                }
                _obn_throw("Item was not found in list!");
            }
            using iterator = typename std::vector<T>::iterator;
            using const_iterator = typename std::vector<T>::const_iterator;
            inline iterator begin() noexcept
            {
                return this->values.begin();
            }
            inline const_iterator begin() const noexcept
            {
                return this->values.begin();
            }
            inline const_iterator cbegin() const noexcept
            {
                return this->values.cbegin();
            }
            inline iterator end() noexcept
            {
                return this->values.end();
            }
            inline const_iterator end() const noexcept
            {
                return this->values.end();
            }
            inline const_iterator cend() const noexcept
            {
                return this->values.cend();
            }
            _obn_string _obn_toString() const;
            _obn_string _obn_join() const;
            _obn_string _obn_join(_obn_string with) const;
            inline T _obn_last() const
            {
                return this->_obn_at(this->_obn_size - 1);
            }
            inline T _obn_fromLast(std::size_t index) const
            {
                if (index >= this->_obn_size)
                {
                    _obn_throw("Item of index " + std::to_string(this->_obn_size - index) + " does not exist!");
                }
                return this->_obn_at(this->_obn_size - index);
            }
            inline void _obn_swap(std::size_t index1, std::size_t index2)
            {
                const T temp = this->_obn_at(index2);
                this->_obn_at(index2) = this->_obn_at(index1);
                this->_obn_at(index1) = temp;
            }
            template<typename U = T, std::enable_if_t<std::is_arithmetic_v<U> && std::is_same_v<U, T>, int> = 0> inline double _obn_sum()
            {
                struct CompensatedSum
                {
                    double sum = 0.0;
                    double err = 0.0;
                    void add(double x) noexcept
                    {
                        double t = this->sum + x;
                        if (std::abs(this->sum) >= std::abs(x))
                        {
                            this->err += (this->sum - t) + x;
                        }
                        else
                        {
                            this->err += (x - t) + this->sum;
                        }
                        this->sum = t;
                    }
                    double result() const noexcept
                    {
                        return this->sum + this->err;
                    }
                };
                const std::size_t n = this->_obn_size;
                if (n == 0) return 0;
                constexpr std::size_t BLOCK_SIZE = 4096;
                const std::size_t numBlocks = (n + BLOCK_SIZE - 1) / BLOCK_SIZE;
                std::vector<CompensatedSum> blockResults(numBlocks);
                std::for_each(blockResults.begin(), blockResults.end(), [&](CompensatedSum& blockRes)
                    {
                        std::size_t blockIdx = &blockRes - blockResults.data();
                        std::size_t start = blockIdx * BLOCK_SIZE;
                        std::size_t end = (start + BLOCK_SIZE < n) ? start + BLOCK_SIZE : n;
                        CompensatedSum lane0, lane1, lane2, lane3;
                        std::size_t i = start;
                        for (; i + 4 <= end; i += 4)
                        {
                            lane0.add(this->values[i]);
                            lane1.add(this->values[i + 1]);
                            lane2.add(this->values[i + 2]);
                            lane3.add(this->values[i + 3]);
                        }
                        for (; i < end; ++i)
                        {
                            lane0.add(this->values[i]);
                        }
                        blockRes.add(lane0.sum);
                        blockRes.add(lane0.err);
                        blockRes.add(lane1.sum);
                        blockRes.add(lane1.err);
                        blockRes.add(lane2.sum);
                        blockRes.add(lane2.err);
                        blockRes.add(lane3.sum);
                        blockRes.add(lane3.err);
                    }
                );
                CompensatedSum total;
                for (const CompensatedSum& b : blockResults)
                {
                    total.add(b.sum);
                    total.add(b.err);
                }
                return total.result();
            }
            template<typename U = T, std::enable_if_t<std::is_arithmetic_v<U> && std::is_same_v<U, T>, int> = 0> inline double _obn_mean()
            {
                return this->_obn_sum() / this->_obn_size;
            }
            inline operator const _obn_string&() const
            {
                return this->_obn_toString();
            }
            friend std::ostream& operator<<(std::ostream& os, const _obn_list<T>& list)
            {
                os << list._obn_toString();
                return os;
            }
    };
    template<typename T> class _obn_list<T&>
    {
        private:
            std::vector<std::reference_wrapper<T>> values;
            std::vector<std::shared_ptr<T>> owned_values;
            inline void sync_capacity()
            {
                this->_obn_size = this->values.size();
                this->_obn_capacity = this->values.capacity();
            }
        public:
            class Iterator
            {
                private:
                    typename std::vector<std::reference_wrapper<T>>::const_iterator iterator;
                public:
                    explicit Iterator(typename std::vector<std::reference_wrapper<T>>::const_iterator value) : iterator(value)
                    {}
                    T& operator*() const
                    {
                        return this->iterator->get();
                    }
                    T* operator->() const
                    {
                        return &this->iterator->get();
                    }
                    Iterator& operator++()
                    {
                        ++this->iterator;
                        return *this;
                    }
                    Iterator operator++(int)
                    {
                        Iterator previous = *this;
                        ++(*this);
                        return previous;
                    }
                    friend bool operator==(const Iterator& first, const Iterator& second)
                    {
                        return first.iterator == second.iterator;
                    }
                    friend bool operator!=(const Iterator& first, const Iterator& second)
                    {
                        return !(first == second);
                    }
            };
            using iterator = Iterator;
            using const_iterator = Iterator;
            std::size_t _obn_size;
            std::size_t _obn_capacity;
            inline _obn_list() : values(), owned_values(), _obn_size(0), _obn_capacity(0)
            {}
            _obn_list(const _obn_list&) = delete;
            _obn_list& operator=(const _obn_list&) = delete;
            inline _obn_list(_obn_list&& other) noexcept : values(std::move(other.values)), owned_values(std::move(other.owned_values)), _obn_size(other._obn_size), _obn_capacity(other._obn_capacity)
            {
                other._obn_size = 0;
                other._obn_capacity = 0;
            }
            inline _obn_list& operator=(_obn_list&& other) noexcept
            {
                if (this != &other)
                {
                    this->values = std::move(other.values);
                    this->owned_values = std::move(other.owned_values);
                    this->sync_capacity();
                    other._obn_size = 0;
                    other._obn_capacity = 0;
                }
                return *this;
            }
            inline void _obn_append(T& item)
            {
                this->values.emplace_back(item);
                this->sync_capacity();
            }
            inline void _obn_appendOwned(std::unique_ptr<T> item)
            {
                if (!item) _obn_throw("Cannot append an empty owned reference to a list!");
                T& value = *item;
                this->owned_values.emplace_back(std::move(item));
                this->values.emplace_back(value);
                this->sync_capacity();
            }
            inline void _obn_reserve(std::size_t capacity)
            {
                this->values.reserve(capacity);
                this->sync_capacity();
            }
            inline T& _obn_at(std::size_t index) const
            {
                if (index >= this->values.size())
                {
                    _obn_throw("Item of index " + std::to_string(index) + " does not exist!");
                }
                return this->values[index].get();
            }
            inline T& _obn_pop(void)
            {
                if (this->values.empty())
                {
                    _obn_throw("Cannot pop from an empty list!");
                }
                T& item = this->values.back().get();
                this->values.pop_back();
                this->sync_capacity();
                return item;
            }
            inline _obn_list<T&> _obn_after(std::size_t index) const
            {
                if (index >= this->values.size())
                {
                    _obn_throw("Item of index " + std::to_string(index) + " does not exist!");
                }
                _obn_list<T&> result;
                result.owned_values = this->owned_values;
                result._obn_reserve(this->values.size() - index - 1);
                for (std::size_t i = index + 1; i < this->values.size(); ++i)
                {
                    result._obn_append(this->values[i].get());
                }
                return result;
            }
            inline _obn_list<T&> _obn_before(std::size_t index) const
            {
                if (index >= this->values.size())
                {
                    _obn_throw("Item of index " + std::to_string(index) + " does not exist!");
                }
                _obn_list<T&> result;
                result.owned_values = this->owned_values;
                result._obn_reserve(index);
                for (std::size_t i = 0; i < index; ++i)
                {
                    result._obn_append(this->values[i].get());
                }
                return result;
            }
            inline std::size_t _obn_indexOf(const T& item) const
            {
                for (std::size_t i = 0; i < this->values.size(); ++i)
                {
                    if (this->values[i].get() == item)
                    {
                        return i;
                    }
                }
                _obn_throw("Item was not found in list!");
            }
            inline iterator begin() noexcept
            {
                return iterator(this->values.begin());
            }
            inline const_iterator begin() const noexcept
            {
                return const_iterator(this->values.cbegin());
            }
            inline const_iterator cbegin() const noexcept
            {
                return this->begin();
            }
            inline iterator end() noexcept
            {
                return iterator(this->values.end());
            }
            inline const_iterator end() const noexcept
            {
                return const_iterator(this->values.cend());
            }
            inline const_iterator cend() const noexcept
            {
                return this->end();
            }
            _obn_string _obn_toString() const;
            _obn_string _obn_join() const;
            _obn_string _obn_join(_obn_string with) const;
            inline T& _obn_last() const
            {
                return this->_obn_at(this->_obn_size - 1);
            }
            inline T& _obn_fromLast(std::size_t index) const
            {
                if (index >= this->_obn_size)
                {
                    _obn_throw("Item of index " + std::to_string(this->_obn_size - index) + " does not exist!");
                }
                return this->_obn_at(this->_obn_size - index);
            }
            friend std::ostream& operator<<(std::ostream& os, const _obn_list<T&>& list)
            {
                os << list._obn_toString();
                return os;
            }
    };
    template<typename... Args, typename = std::enable_if_t<(sizeof...(Args) > 0) && ((sizeof...(Args) > 1) || ((!std::is_array_v<std::remove_reference_t<Args>>) && ...))>> _obn_list(Args&&...) -> _obn_list<std::common_type_t<std::decay_t<Args>...>>;
    template<typename T, std::size_t N> _obn_list(T (&)[N]) -> _obn_list<std::remove_cv_t<T>>;
    _obn_list(int, char* const[]) -> _obn_list<std::string>;
    struct _obn_string : public std::string
    {
        using std::string::string;
        _obn_string(char value) : std::string(1, value)
        {}
        _obn_string(const std::string& value) : std::string(value)
        {}
        _obn_string(std::string&& value) noexcept : std::string(std::move(value))
        {}
        inline _obn_string _obn_toString() const
        {
            return _obn_string(*this);
        }
        struct CharProxy
        {
            char value;
            operator char() const
            {
                return value;
            }
            operator _obn_string() const
            {
                return _obn_string(1, value);
            }
            _obn_string _obn_toString() const
            {
                return _obn_string(1, value);
            }
        };
        inline CharProxy _obn_at(std::size_t pos) const
        {
            if (pos >= this->length())
            {
                return CharProxy{ '\0' };
            }
            return CharProxy{ this->at(pos) };
        }
        inline std::size_t _obn_length() const
        {
            return this->length();
        }
        inline bool _obn_contains(const _obn_string& search)
        {
            return this->find(search) != this->npos;
        }
        inline _obn_list<_obn_string> _obn_split(const _obn_string& by = " ")
        {
            _obn_list<_obn_string> tokens;
            std::size_t token_count = 1;
            if (!by.empty())
            {
                std::size_t position = 0;
                while ((position = this->find(by, position)) != std::string::npos)
                {
                    ++token_count;
                    position += by.size();
                }
            }
            tokens._obn_reserve(token_count);
            std::size_t start = 0;
            std::size_t end = this->find(by);
            while (!by.empty() && end != std::string::npos)
            {
                tokens._obn_append(_obn_string(this->data() + start, end - start));
                start = end + by.size();
                end = this->find(by, start);
            }
            tokens._obn_append(_obn_string(this->data() + start, this->size() - start));
            return tokens;
        }
        #ifdef _WIN32
            operator std::wstring() const
            {
                if (this->empty()) return L"";
                int size_needed = MultiByteToWideChar(CP_UTF8, 0, this->data(), static_cast<int>(this->size()), nullptr, 0);
                std::wstring result(size_needed, 0);
                MultiByteToWideChar(CP_UTF8, 0, this->data(), static_cast<int>(this->size()), &result[0], size_needed);
                return result;
            }
        #endif
    };
    template<typename T> inline _obn_string _obn_list<T>::_obn_join() const
    {
        return this->_obn_join(_obn_string(" "));
    }
    template<typename T> inline _obn_string _obn_list<T>::_obn_join(_obn_string with) const
    {
        if constexpr (std::is_base_of_v<std::string, std::remove_cv_t<T>>)
        {
            _obn_string result;
            for (std::size_t i = 0; i < this->values.size(); ++i)
            {
                if (i > 0) result += with;
                result += this->values[i];
            }
            return result;
        }
        else
        {
            _obn_throw("Cannot join a list whose elements are not strings!");
            std::abort();
        }
    }
    template<typename T> inline _obn_string _obn_list<T&>::_obn_join() const
    {
        return this->_obn_join(_obn_string(" "));
    }
    template<typename T> inline _obn_string _obn_list<T&>::_obn_join(_obn_string with) const
    {
        if constexpr (std::is_base_of_v<std::string, std::remove_cv_t<T>>)
        {
            _obn_string result;
            for (std::size_t i = 0; i < this->values.size(); ++i)
            {
                if (i > 0) result += with;
                result += this->values[i].get();
            }
            return result;
        }
        else
        {
            _obn_throw("Cannot join a list whose elements are not strings!");
            std::abort();
        }
    }
    template<typename T> inline _obn_string _obn_toString(T value)
    {
        _obn_string result;
        result.assign(std::to_string(value));
        return result;
    }
    template<typename T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0> inline _obn_string operator+(const _obn_string& lhs, T rhs)
    {
        return _obn_string(static_cast<const std::string&>(lhs) + std::to_string(rhs));
    }
    template<typename T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0> inline _obn_string operator+(T lhs, const _obn_string& rhs)
    {
        return _obn_string(std::to_string(lhs) + static_cast<const std::string&>(rhs));
    }
    [[noreturn]] inline void _obn_exit(std::int32_t code = EXIT_SUCCESS)
    {
        std::exit(code);
    }
    template<typename T> struct _obn_stringifier
    {
        static _obn_string stringify(const T& value)
        {
            if constexpr (std::is_same_v<T, bool>)
            {
                return value ? "true" : "false";
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                return value;
            }
            else if constexpr (requires { value._obn_toString(); })
            {
                return value._obn_toString();
            }
            else if constexpr (requires { value._obn_to_string(); })
            {
                return value._obn_to_string();
            }
            else if constexpr (requires { value.to_string(); })
            {
                return value.to_string();
            }
            else if constexpr (std::is_convertible_v<T, std::string>)
            {
                return _obn_string(value);
            }
            else
            {
                return std::to_string(value);
            }
        }
    };
    template<typename T> struct _obn_stringifier<T&>
    {
        static _obn_string stringify(const T& value)
        {
            return _obn_stringifier<T>::stringify(value);
        }
    };
    template<typename T> inline _obn_string _obn_list<T>::_obn_toString() const
    {
        if (this->values.empty())
        {
            return _obn_string("[]");
        }
        _obn_string result = "[";
        for (std::size_t i = 0; i < this->values.size(); ++i)
        {
            result += _obn_stringifier<T>::stringify(this->values[i]);
            if (i < this->values.size() - 1)
            {
                result += ", ";
            }
        }
        result += "]";
        return result;
    }
    template<typename T> inline _obn_string _obn_list<T&>::_obn_toString() const
    {
        if (this->values.empty())
        {
            return _obn_string("[]");
        }
        _obn_string result = "[";
        for (std::size_t i = 0; i < this->values.size(); ++i)
        {
            result += _obn_stringifier<T&>::stringify(this->values[i].get());
            if (i < this->values.size() - 1)
            {
                result += ", ";
            }
        }
        result += "]";
        return result;
    }
    inline _obn_list<std::int32_t> _obn_range(std::int32_t value)
    {
        if (value < 0) return _obn_list<std::int32_t>();
        _obn_list<std::int32_t> list(0);
        while (list._obn_size <= static_cast<std::size_t>(value))
        {
            list._obn_append(static_cast<std::int32_t>(list._obn_size));
        }
        return list;
    }
    template<typename K, typename V> struct _obn_pair
    {
        public:
            K _obn_first;
            V _obn_second;
            inline explicit _obn_pair(K first, V second)
            {
                this->_obn_first = first;
                this->_obn_second = second;
            }
            inline _obn_string _obn_toString() const
            {
                _obn_string result = "(";
                result += _obn_stringifier<K>::stringify(this->_obn_first);
                result += ", ";
                result += _obn_stringifier<V>::stringify(this->_obn_second);
                result += ")";
                return result;
            }
    };
    template<typename K, typename V> using _obn_dict = _obn_list<_obn_pair<K, V>>;
    template<typename T> constexpr decltype(auto) deref(T&& value) noexcept
    {
        if constexpr (std::is_pointer_v<std::remove_reference_t<T>>)
        {
            return *std::forward<T>(value);
        }
        return std::forward<T>(value);
    }
    template<typename R, typename... Args> using _obn_func = std::function<R(Args...)>;
    struct
    {
        std::uint8_t _obn_windows = 0;
        std::uint8_t _obn_linux = 1;
        std::uint8_t _obn_ios = 2;
        std::uint8_t _obn_macos = 3;
        std::uint8_t _obn_other = 4;
    } inline constexpr _obn_os{};
    #if defined(_WIN32)
        constexpr std::uint8_t _obn_system = _obn_os._obn_windows;
    #elif defined(__linux__)
        constexpr std::uint8_t _obn_system = _obn_os._obn_linux;
    #elif defined(TARGET_OS_IPHONE)
        constexpr std::uint8_t _obn_system = _obn_os._obn_ios;
    #elif defined(TARGET_OS_OSX)
        constexpr std::uint8_t _obn_system = _obn_os._obn_macos;
    #else
        constexpr std::uint8_t _obn_system = _obn_os._obn_other;
    #endif
    const _obn_string _obn_nullchar = "\0";
    template<typename... Types> class _obn_oneof
    {
        private:
            using variant_type = std::variant<Types...>;
            variant_type variant;
        public:
            template<typename T, typename = std::enable_if_t<std::is_convertible_v<T&&, variant_type>>> inline _obn_oneof(T&& value) : variant(std::forward<T>(value))
            {}
            template<typename T, typename = std::enable_if_t<(std::is_same_v<T, Types> || ...)>> inline operator T() const&
            {
                return std::get<T>(this->variant);
            }
            template<typename T, typename = std::enable_if_t<(std::is_same_v<T, Types> || ...)>> inline operator T() &&
            {
                return std::get<T>(std::move(this->variant));
            }
            inline _obn_string _obn_toString() const
            {
                return std::visit([](const auto& value) -> _obn_string
                {
                    using Value = std::decay_t<decltype(value)>;
                    if constexpr (std::is_same_v<Value, std::monostate>)
                    {
                        return "null";
                    }
                    else
                    {
                        return _obn_stringifier<Value>::stringify(value);
                    }
                }, this->variant);
            }
    };
    typedef std::nullopt_t _obn_NullT;
    const std::nullopt_t _obn_null = std::nullopt;
    template<typename T> class _obn_Nullable
    {
        private:
            std::optional<T> opt;
        public:
            inline _obn_Nullable() = default;
            inline _obn_Nullable(const _obn_Nullable&) = default;
            inline _obn_Nullable(_obn_Nullable&&) = default;
            inline _obn_Nullable& operator=(const _obn_Nullable&) = default;
            inline _obn_Nullable& operator=(_obn_Nullable&&) = default;
            inline ~_obn_Nullable() = default;
            template<typename U, typename = std::enable_if_t<std::is_convertible_v<U&&, T> && !std::is_same_v<std::decay_t<U>, _obn_Nullable>>> inline _obn_Nullable(U&& value) : opt(std::forward<U>(value))
            {}
            inline _obn_Nullable(std::nullopt_t) noexcept : opt(std::nullopt)
            {}
            inline operator T() const&
            {
                return this->opt.value();
            }
            inline operator T() &&
            {
                return std::move(this->opt).value();
            }
            template<typename U> requires std::is_convertible_v<const T&, U> operator U() const& noexcept(std::is_nothrow_convertible_v<const T&, U>) 
            {
                return this->opt.value();
            }
            template<typename U> requires std::is_convertible_v<T&&, U> operator U() && noexcept(std::is_nothrow_convertible_v<T&&, U>)
            {
                return std::move(this->opt).value();
            }
            inline _obn_string _obn_toString() const
            {
                if (!this->opt.has_value())
                {
                    return "null";
                }
                return _obn_stringifier<T>::stringify(this->opt.value());
            }
    };
    template<typename T, auto... Predicates> class WhereClause
    {
        private:
            T value;
            static constexpr bool check(T& v)
            {
                return (Predicates(v) && ...);
            }
        public:
            constexpr WhereClause(T val) : value(std::move(val))
            {
                if (!check(this->value))
                {
                    _obn_throw("Where clause constraint violated!");
                }
            }
            template<typename U> requires (!std::same_as<std::remove_cvref_t<U>, WhereClause>) && std::convertible_to<U, T> constexpr WhereClause(U&& val) : value(std::forward<U>(val))
            {
                if (!check(this->value))
                {
                    _obn_throw("Where clause constraint violated!");
                }
            }
            operator T() const noexcept { return this->value; }
            operator T&() noexcept { return this->value; }
            operator const T&() const noexcept { return this->value; }
            operator _obn_string() const noexcept { return std::to_string(this->value); }
            _obn_string _obn_toString() const noexcept { return std::to_string(this->value); }
            template<typename U> requires std::is_convertible_v<const T&, U> operator U() const noexcept(std::is_nothrow_convertible_v<const T&, U>) { return this->value; }
            template<typename U> requires std::is_convertible_v<T&&, U> operator U() && noexcept(std::is_nothrow_convertible_v<T&&, U>) { return std::move(this->value); }
    };
    // TODO: _obn_BigInt implementation
    /*
    class _obn_BigInt
    {
        private:
            _obn_string val;
            bool positive;
            bool is_valid_number(const std::string& num)
            {
                for (const char digit : num)
                {
                    if (digit < '0' || digit > '9') return false;
                }
                return true;
            }
            void strip_leading_zeroes()
            {
                std::size_t i;
                for (i = 0; i < this->val.size(); ++i)
                {
                    if (this->val[i] != '0') break;
                }
                if (i == this->val.size()) this->val = "0";
                else this->val = this->val.substr(i);
            }
        public:
            _obn_BigInt()
            {
                this->val = "0";
                this->positive = true;
            }
            _obn_BigInt(const _obn_BigInt& num)
            {
                this->val = num.val;
                this->positive = num.positive;
            }
            _obn_BigInt(const std::int64_t& num)
            {
                this->val = std::to_string(num);
                if (num < 0)
                {
                    this->positive = false;
                    this->val.erase(0, 1);
                }
                else this->positive = true;
            }
            _obn_BigInt(const std::uint64_t& num)
            {
                this->positive = true;
                this->val = std::to_string(num);
            }
            _obn_BigInt(const _obn_string& num)
            {
                if (num[0] == '+' or num[0] == '-')
                {
                    std::string magnitude = num.substr(1);
                    if (this->is_valid_number(magnitude))
                    {
                        this->val = magnitude;
                        this->positive = num[0];
                    }
                    else
                    {
                        _obn_throw("String \"" + num + "\" is not a valid integer and therefore could not be converted to BigInt!");
                    }
                }
                else
                {
                    if (this->is_valid_number(num))
                    {
                        this->val = num;
                        this->positive = '+';
                    }
                    else
                    {
                        _obn_throw("String \"" + num + "\" is not a valid integer and therefore could not be converted to BigInt!");
                    }
                }
                this->strip_leading_zeroes();
            }
            _obn_BigInt& operator=(const _obn_BigInt&)
            {}
    };
    */
#endif