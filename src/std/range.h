/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_RANGE_H
    #define STDLIB_RANGE_H
    #include "default.h"
    #include <cmath>
    #include <concepts>
    #include <cstdint>
    struct _obn_RangeModule
    {
    template<typename T = std::int32_t, bool canEqualLeft = true, bool canEqualRight = true>
        requires (std::integral<T> || std::same_as<T, double>)
    class _obn_Range
    {
        private:
            inline static bool is_nan(T value) noexcept
            {
                if constexpr (std::same_as<T, double>)
                {
                    return std::isnan(value);
                }
                return false;
            }
        public:
            struct Iterator
            {
                using iterator_category = std::forward_iterator_tag;
                using value_type = T;
                using difference_type = std::ptrdiff_t;
                using pointer = const T*;
                using reference = const T&;
                private:
                    T current;
                    T upper;
                    bool done;
                public:
                    Iterator() : current{}, upper{}, done(true)
                    {}
                    Iterator(T currentValue, T upperValue) : current(currentValue), upper(upperValue), done(false)
                    {}
                    Iterator& operator++()
                    {
                        if (!this->done)
                        {
                            if (this->current >= this->upper)
                            {
                                this->done = true;
                            }
                            else
                            {
                                const T next = this->current + T{1};
                                if (next <= this->current || next > this->upper)
                                {
                                    this->done = true;
                                }
                                else
                                {
                                    this->current = next;
                                }
                            }
                        }
                        return *this;
                    }
                    Iterator operator++(int)
                    {
                        Iterator previous = *this;
                        ++(*this);
                        return previous;
                    }
                    reference operator*() const
                    {
                        return this->current;
                    }
                    pointer operator->() const
                    {
                        return &this->current;
                    }
                    friend bool operator==(const Iterator& first, const Iterator& second)
                    {
                        return first.done == second.done && (first.done || (first.current == second.current && first.upper == second.upper));
                    }
                    friend bool operator!=(const Iterator& first, const Iterator& second)
                    {
                        return !(first == second);
                    }
            };
            using iterator = Iterator;
            using const_iterator = Iterator;
            T _obn_lower;
            T _obn_upper;
            _obn_Range(T lower, T upper) : _obn_lower(lower), _obn_upper(upper)
            {
                if (is_nan(lower) || is_nan(upper))
                {
                    _obn_throw("Range bounds cannot be NaN!");
                }
                if (this->_obn_upper < this->_obn_lower)
                {
                    _obn_throw("Cannot set the upper bound (" + std::to_string(upper) + ") beneath the lower bound (" + std::to_string(lower) + ") of a range!");
                }
            }
            _obn_Range(const _obn_Range&) = default;
            _obn_Range(_obn_Range&&) = default;
            _obn_Range& operator=(const _obn_Range&) = default;
            _obn_Range& operator=(_obn_Range&&) = default;
            ~_obn_Range() = default;
            inline void _obn_setUpper(T value)
            {
                if (is_nan(value))
                {
                    _obn_throw("Range bounds cannot be NaN!");
                }
                if (value < this->_obn_lower)
                {
                    _obn_throw("Cannot set the upper bound (" + std::to_string(value) + ") beneath the lower bound (" + std::to_string(this->_obn_lower) + ") of a range!");
                }
                this->_obn_upper = value;
            }
            inline void _obn_setLower(T value)
            {
                if (is_nan(value))
                {
                    _obn_throw("Range bounds cannot be NaN!");
                }
                if (value > this->_obn_upper)
                {
                    _obn_throw("Cannot set the lower bound (" + std::to_string(value) + ") above the upper bound (" + std::to_string(this->_obn_upper) + ") of a range!");
                }
                this->_obn_lower = value;
            }
            inline bool _obn_contains(double value) const
            {
                if constexpr (canEqualLeft)
                {
                    if constexpr (canEqualRight) return value >= this->_obn_lower && value <= this->_obn_upper;
                    else return value >= this->_obn_lower && value < this->_obn_upper;
                }
                else
                {
                    if constexpr (canEqualRight) return value > this->_obn_lower && value <= this->_obn_upper;
                    else return value > this->_obn_lower && value < this->_obn_upper;
                }
            }
            inline iterator begin() noexcept
            {
                return iterator(this->_obn_lower, this->_obn_upper);
            }
            inline const_iterator begin() const noexcept
            {
                return const_iterator(this->_obn_lower, this->_obn_upper);
            }
            inline const_iterator cbegin() const noexcept
            {
                return this->begin();
            }
            inline iterator end() noexcept
            {
                return iterator();
            }
            inline const_iterator end() const noexcept
            {
                return const_iterator();
            }
            inline const_iterator cend() const noexcept
            {
                return this->end();
            }
            inline bool operator==(const _obn_Range<T>& other) const
            {
                return this->_obn_lower == other._obn_lower && this->_obn_upper == other._obn_upper;
            }
            inline bool operator!=(const _obn_Range<T>& other) const
            {
                return !(*this == other);
            }
            inline std::string _obn_to_string() const
            {
                return "[" + std::to_string(this->_obn_lower) + ", " + std::to_string(this->_obn_upper) + "]";
            }
            inline _obn_string _obn_toString() const
            {
                return this->_obn_to_string();
            }
            friend std::ostream& operator<<(std::ostream& stream, const _obn_Range<T>& range)
            {
                stream << range._obn_to_string();
                return stream;
            }
    };
    inline static _obn_Range<double, true, false> _obn_errorInterval(double number, double nearest)
    {
        return _obn_Range<double, true, false>(number - nearest / 2, number + nearest / 2);
    }
    } inline constexpr _obn_ranges{};
    template<typename T = std::int32_t, bool canEqualLeft = true, bool canEqualRight = true>
        requires (std::integral<T> || std::same_as<T, double>)
    using _obn_Range = _obn_RangeModule::_obn_Range<T, canEqualLeft, canEqualRight>;
#endif