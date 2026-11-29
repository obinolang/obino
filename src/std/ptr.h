/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_LOWLEVEL_H
    #define STDLIB_LOWLEVEL_H
    #include "default.h"
    #include <utility>
    template<typename T> class _obn_Ptr
    {
        private:
            T* internal = nullptr;
        public:
            explicit _obn_Ptr(T* to = nullptr) noexcept : internal(to)
            {}
            ~_obn_Ptr()
            {
                delete this->internal;
            }
            _obn_Ptr(const _obn_Ptr&) = delete;
            _obn_Ptr& operator=(const _obn_Ptr&) = delete;
            _obn_Ptr(_obn_Ptr&& other) noexcept : internal(std::exchange(other.internal, nullptr))
            {}
            _obn_Ptr& operator=(_obn_Ptr&& other) noexcept
            {
                if (this != &other)
                {
                    delete this->internal;
                    this->internal = std::exchange(other.internal, nullptr);
                }
                return *this;
            }
            operator T*() const noexcept
            {
                return this->internal;
            }
            operator T&() const noexcept
            {
                return *this->internal;
            }
            _obn_string _obn_toString() const
            {
                if (this->internal == nullptr)
                {
                    return "null";
                }
                return _obn_stringifier<T>::stringify(*this->internal);
            }
            const _obn_Ptr& operator*()
            {
                return *this->internal
            }
    };
    struct PtrModule
    {
        template<typename T> inline _obn_Ptr<T> _obn_address(const T& value)
        {
            return &value;
        }
    };
    inline constexpr PtrModule _obn_ptr{};
#endif