/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_ASYNC_H
    #define STDLIB_ASYNC_H
    #include "default.h"
    #include <chrono>
    #include <future>
    #include <functional>
    #include <utility>
    struct AsyncModule
    {
        template<typename T> class _obn_Async
        {
            private:
                std::future<T> result;
            public:
                explicit _obn_Async(std::future<T>&& value) : result(std::move(value))
                {}
                bool _obn_isComplete()
                {
                    return this->result.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
                }
                void _obn_wait()
                {
                    this->result.wait();
                }
                template<typename Rep, typename Period> bool _obn_waitFor(const std::chrono::duration<Rep, Period>& timeout)
                {
                    return this->result.wait_for(timeout) == std::future_status::ready;
                }
                decltype(auto) _obn_get()
                {
                    return this->result.get();
                }
                _obn_string _obn_toString() const
                {
                    return this->result.wait_for(std::chrono::seconds(0)) == std::future_status::ready
                        ? _obn_string("complete")
                        : _obn_string("pending");
                }
        };
        template<typename Callable, typename... Args> static auto _obn_async(Callable&& call, Args&&... args)
        {
            using Result = std::invoke_result_t<Callable, Args...>;
            return _obn_Async<Result>(std::async(std::launch::async, std::forward<Callable>(call), std::forward<Args>(args)...));
        }
    } inline constexpr _obn_async{};
    template<typename T> using _obn_Async = _obn_AsyncModule::_obn_Async<T>;
#endif