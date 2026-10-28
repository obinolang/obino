#ifndef STDLIB_DEFAULT_H
    #define STDLIB_DEFAULT_H
    #include <cstdint>
    #include <cstdlib>
    #include <cstdio>
    #include <cstddef>
    #include <ostream>
    #include <string>
    #include <type_traits>
    #include <utility>
    #include <vector>
    [[noreturn]] inline void _obn_exit(std::int32_t code = EXIT_SUCCESS)
    {
        std::exit(code);
    }
    [[noreturn]] inline void _obn_throw(const std::string& message)
    {
        std::fprintf(stderr, "\033[1;31m\033[1merror[OBN-999]\033[0m: %s\n", message.c_str());
        std::exit(EXIT_FAILURE);
    }
    template<typename T>
    struct _obn_stringifier
    {
        static std::string stringify(const T& value)
        {
            if constexpr (std::is_same_v<T, std::string>)
            {
                return value;
            }
            else if constexpr (std::is_convertible_v<T, std::string>)
            {
                return std::string(value);
            }
            else
            {
                return std::to_string(value);
            }
        }
    };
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
            template<typename... Args, typename = std::enable_if_t<(std::is_convertible_v<Args, T> && ...)>> inline explicit _obn_list(Args&&... args) : values(), _obn_size(0), _obn_capacity(0)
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
            inline T _obn_at(std::size_t index) const
            {
                if (index >= this->values.size())
                {
                    _obn_throw("Item of index " + std::to_string(index) + " does not exist!");
                }
                return this->values[index];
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
            inline std::string _obn_to_string() const
            {
                if (this->values.empty())
                {
                    return "[]";
                }
                std::string result = "[";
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
            friend std::ostream& operator<<(std::ostream& os, const _obn_list<T>& list)
            {
                os << list._obn_to_string();
                return os;
            }
    };
    inline _obn_list<std::int32_t> _obn_range(std::int32_t first, std::int32_t second)
    {
        if (first > second) return _obn_list<std::int32_t>();
        _obn_list<std::int32_t> list(first);
        while (first < second)
        {
            list._obn_append(++first);
        }
        return list;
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
#endif