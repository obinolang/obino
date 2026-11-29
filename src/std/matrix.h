/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_MATRIX_H
    #define STDLIB_MATRIX_H
    #include "default.h"
    #undef min
    #undef max
    #include <initializer_list>
    #include <limits>
    #include <vector>
    struct _obn_MatrixModule
    {
    template<typename T> class _obn_Matrix
    {
        private:
            std::vector<T> values;
            std::size_t rowCount;
            std::size_t columnCount;
            inline std::size_t index(std::size_t row, std::size_t column) const
            {
                if (row >= this->rowCount || column >= this->columnCount)
                {
                    _obn_throw("Matrix index (" + std::to_string(row) + ", " + std::to_string(column) + ") is out of range!");
                }
                return row * this->columnCount + column;
            }
            inline void require_same_shape(const _obn_Matrix<T>& other, const char* operation) const
            {
                if (this->rowCount != other.rowCount || this->columnCount != other.columnCount)
                {
                    _obn_throw(std::string("Cannot ") + operation + " matrices with different dimensions!");
                }
            }
        public:
            inline _obn_Matrix() : values(), rowCount(0), columnCount(0)
            {}
            inline _obn_Matrix(std::size_t rows, std::size_t columns) : _obn_Matrix(rows, columns, T{})
            {}
            inline _obn_Matrix(std::size_t rows, std::size_t columns, const T& initialValue) : values(), rowCount(rows), columnCount(columns)
            {
                if (columns != 0 && rows > std::numeric_limits<std::size_t>::max() / columns)
                {
                    _obn_throw("Matrix dimensions are too large!");
                }
                this->values.assign(rows * columns, initialValue);
            }
            inline _obn_Matrix(std::initializer_list<std::initializer_list<T>> rows) : values(), rowCount(rows.size()), columnCount(rows.size() == 0 ? 0 : rows.begin()->size())
            {
                if (this->columnCount != 0 && this->rowCount > std::numeric_limits<std::size_t>::max() / this->columnCount)
                {
                    _obn_throw("Matrix dimensions are too large!");
                }
                this->values.reserve(this->rowCount * this->columnCount);
                for (const auto& row : rows)
                {
                    if (row.size() != this->columnCount)
                    {
                        _obn_throw("All rows in a matrix must have the same number of columns!");
                    }
                    this->values.insert(this->values.end(), row.begin(), row.end());
                }
            }
            inline explicit _obn_Matrix(const _obn_list<_obn_list<T>>& rows) : values(), rowCount(rows._obn_size), columnCount(rows._obn_size == 0 ? 0 : rows.begin()->_obn_size)
            {
                if (this->columnCount != 0 && this->rowCount > std::numeric_limits<std::size_t>::max() / this->columnCount)
                {
                    _obn_throw("Matrix dimensions are too large!");
                }
                this->values.reserve(this->rowCount * this->columnCount);
                for (const auto& row : rows)
                {
                    if (row._obn_size != this->columnCount)
                    {
                        _obn_throw("All rows in a matrix must have the same number of columns!");
                    }
                    for (const T& value : row)
                    {
                        this->values.emplace_back(value);
                    }
                }
            }
            inline std::size_t _obn_rowCount() const noexcept
            {
                return this->rowCount;
            }
            inline std::size_t _obn_columnCount() const noexcept
            {
                return this->columnCount;
            }
            inline std::size_t _obn_size() const noexcept
            {
                return this->values.size();
            }
            inline bool _obn_empty() const noexcept
            {
                return this->values.empty();
            }
            inline T& _obn_at(std::size_t row, std::size_t column)
            {
                return this->values[this->index(row, column)];
            }
            inline const T& _obn_at(std::size_t row, std::size_t column) const
            {
                return this->values[this->index(row, column)];
            }
            inline T& operator()(std::size_t row, std::size_t column)
            {
                return this->_obn_at(row, column);
            }
            inline const T& operator()(std::size_t row, std::size_t column) const
            {
                return this->_obn_at(row, column);
            }
            inline void _obn_set(std::size_t row, std::size_t column, const T& value)
            {
                this->_obn_at(row, column) = value;
            }
            inline _obn_list<T> _obn_row(std::size_t row) const
            {
                if (row >= this->rowCount)
                {
                    _obn_throw("Matrix row " + std::to_string(row) + " is out of range!");
                }
                _obn_list<T> result;
                for (std::size_t column = 0; column < this->columnCount; ++column)
                {
                    result._obn_append(this->values[row * this->columnCount + column]);
                }
                return result;
            }
            inline _obn_list<T> _obn_column(std::size_t column) const
            {
                if (column >= this->columnCount)
                {
                    _obn_throw("Matrix column " + std::to_string(column) + " is out of range!");
                }
                _obn_list<T> result;
                for (std::size_t row = 0; row < this->rowCount; ++row)
                {
                    result._obn_append(this->values[row * this->columnCount + column]);
                }
                return result;
            }
            inline _obn_Matrix<T> _obn_transpose() const
            {
                _obn_Matrix<T> result(this->columnCount, this->rowCount);
                for (std::size_t row = 0; row < this->rowCount; ++row)
                {
                    for (std::size_t column = 0; column < this->columnCount; ++column)
                    {
                        result.values[column * this->rowCount + row] = this->values[row * this->columnCount + column];
                    }
                }
                return result;
            }
            inline _obn_Matrix<T> operator+(const _obn_Matrix<T>& other) const
            {
                this->require_same_shape(other, "add");
                _obn_Matrix<T> result(this->rowCount, this->columnCount);
                for (std::size_t i = 0; i < this->values.size(); ++i)
                {
                    result.values[i] = this->values[i] + other.values[i];
                }
                return result;
            }
            inline _obn_Matrix<T> operator-(const _obn_Matrix<T>& other) const
            {
                this->require_same_shape(other, "subtract");
                _obn_Matrix<T> result(this->rowCount, this->columnCount);
                for (std::size_t i = 0; i < this->values.size(); ++i)
                {
                    result.values[i] = this->values[i] - other.values[i];
                }
                return result;
            }
            inline _obn_Matrix<T> operator*(const _obn_Matrix<T>& other) const
            {
                if (this->columnCount != other.rowCount)
                {
                    _obn_throw("Cannot multiply matrices whose inner dimensions do not match!");
                }
                _obn_Matrix<T> result(this->rowCount, other.columnCount, T{});
                for (std::size_t row = 0; row < this->rowCount; ++row)
                {
                    for (std::size_t column = 0; column < other.columnCount; ++column)
                    {
                        for (std::size_t inner = 0; inner < this->columnCount; ++inner)
                        {
                            result.values[row * other.columnCount + column] += this->values[row * this->columnCount + inner] * other.values[inner * other.columnCount + column];
                        }
                    }
                }
                return result;
            }
            inline bool operator==(const _obn_Matrix<T>& other) const
            {
                return this->rowCount == other.rowCount && this->columnCount == other.columnCount && this->values == other.values;
            }
            inline bool operator!=(const _obn_Matrix<T>& other) const
            {
                return !(*this == other);
            }
            inline std::string _obn_to_string() const
            {
                std::string result = "[";
                for (std::size_t row = 0; row < this->rowCount; ++row)
                {
                    if (row != 0) result += ", ";
                    result += "[";
                    for (std::size_t column = 0; column < this->columnCount; ++column)
                    {
                        if (column != 0) result += ", ";
                        result += _obn_stringifier<T>::stringify(this->values[row * this->columnCount + column]);
                    }
                    result += "]";
                }
                result += "]";
                return result;
            }
            inline _obn_string _obn_toString() const
            {
                return this->_obn_to_string();
            }
            friend std::ostream& operator<<(std::ostream& stream, const _obn_Matrix<T>& matrix)
            {
                stream << matrix._obn_to_string();
                return stream;
            }
    };
    } inline constexpr _obn_matrix{};
    template<typename T> using _obn_Matrix = _obn_MatrixModule::_obn_Matrix<T>;
#endif
