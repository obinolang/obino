/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_TIME_H
    #define STDLIB_TIME_H
    #include "default.h"
    #include <chrono>
    #include <compare>
    #include <cstdint>
    #include <ctime>
    #include <thread>
    struct _obn_TimeModule
    {
        inline static void _obn_sleep(std::uint32_t ms)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
        class _obn_Time
        {
        private:
            struct std::timespec ts;
            inline void get_tm_data(struct std::tm& res, std::int32_t offset) const
            {
                std::time_t sec = (std::time_t)(this->_obn_seconds + offset);
                #ifdef _WIN32
                    gmtime_s(&res, &sec);
                #else
                    std::gmtime_r(&sec, &res);
                #endif
            }
        public:
            std::int64_t _obn_seconds;
            std::int32_t _obn_nanoseconds;
            std::int32_t _obn_offset;
            explicit _obn_Time()
            {
                if (std::timespec_get(&ts, TIME_UTC))
                {
                    const std::time_t raw_sec = ts.tv_sec;
                    this->_obn_seconds = (std::int64_t)raw_sec;
                    this->_obn_nanoseconds = (std::int32_t)ts.tv_nsec;
                    struct std::tm local;
                    struct std::tm utc;
                    #ifdef _WIN32
                        const bool converted = localtime_s(&local, &raw_sec) == 0 && gmtime_s(&utc, &raw_sec) == 0;
                    #else
                        const bool converted = localtime_r(&raw_sec, &local) != nullptr && gmtime_r(&raw_sec, &utc) != nullptr;
                    #endif
                    if (converted)
                    {
                        this->_obn_offset = (std::int32_t)std::difftime(std::mktime(&local), std::mktime(&utc));
                    }
                    else
                    {
                        _obn_throw("Could not get UTC offset when creating Time object!");
                    }
                }
                else
                {
                    _obn_throw("Could not get time when creating Time object!");
                }
            }
            ~_obn_Time()
            {}
            _obn_Time& operator=(const _obn_Time& other) = default;
            std::strong_ordering operator<=>(const _obn_Time& other) const
            {
                if (this->_obn_seconds < other._obn_seconds) return std::strong_ordering::less;
                if (this->_obn_seconds > other._obn_seconds) return std::strong_ordering::greater;
                return this->_obn_nanoseconds <=> other._obn_nanoseconds;
            }
            bool operator==(const _obn_Time& other) const
            {
                return this->_obn_seconds == other._obn_seconds && this->_obn_nanoseconds == other._obn_nanoseconds;
            }
            std::uint32_t _obn_year()
            {
                struct std::tm res;
                this->get_tm_data(res, this->_obn_offset);
                return res.tm_year + 1900;
            }
            std::uint32_t _obn_year(std::int32_t offset)
            {
                struct std::tm res;
                this->get_tm_data(res, offset);
                return res.tm_year + 1900;
            }
            std::uint8_t _obn_month()
            {
                struct std::tm res;
                this->get_tm_data(res, this->_obn_offset);
                return res.tm_mon + 1;
            }
            std::uint8_t _obn_month(std::int32_t offset)
            {
                struct std::tm res;
                this->get_tm_data(res, offset);
                return res.tm_mon + 1;
            }
            std::uint8_t _obn_dayOfMonth()
            {
                struct std::tm res;
                this->get_tm_data(res, this->_obn_offset);
                return res.tm_mday + 1;
            }
            std::uint8_t _obn_dayOfMonth(std::int32_t offset)
            {
                struct std::tm res;
                this->get_tm_data(res, offset);
                return res.tm_mday + 1;
            }
            std::uint8_t _obn_dayOfWeek()
            {
                struct std::tm res;
                this->get_tm_data(res, this->_obn_offset);
                return res.tm_wday == 0 ? 7 : res.tm_wday;
            }
            std::uint8_t _obn_dayOfWeek(std::int32_t offset)
            {
                struct std::tm res;
                this->get_tm_data(res, offset);
                return res.tm_wday == 0 ? 7 : res.tm_wday;
            }
            std::uint8_t _obn_dayOfYear()
            {
                struct std::tm res;
                this->get_tm_data(res, this->_obn_offset);
                return res.tm_yday;
            }
            std::uint8_t _obn_dayOfYear(std::int32_t offset)
            {
                struct std::tm res;
                this->get_tm_data(res, offset);
                return res.tm_yday;
            }
            std::uint8_t _obn_hour()
            {
                struct std::tm res;
                this->get_tm_data(res, this->_obn_offset);
                return res.tm_hour;
            }
            std::uint8_t _obn_hour(std::int32_t offset)
            {
                struct std::tm res;
                this->get_tm_data(res, offset);
                return res.tm_hour;
            }
            std::uint8_t _obn_minute()
            {
                struct std::tm res;
                this->get_tm_data(res, this->_obn_offset);
                return res.tm_min;
            }
            std::uint8_t _obn_minute(std::int32_t offset)
            {
                struct std::tm res;
                this->get_tm_data(res, offset);
                return res.tm_min;
            }
            std::uint8_t _obn_second()
            {
                struct std::tm res;
                this->get_tm_data(res, this->_obn_offset);
                return res.tm_sec;
            }
            std::uint8_t _obn_second(std::int32_t offset)
            {
                struct std::tm res;
                this->get_tm_data(res, offset);
                return res.tm_sec;
            }
            _obn_string _obn_toString() const
            {
                struct std::tm res;
                this->get_tm_data(res, this->_obn_offset);
                const auto two_digits = [](std::uint32_t value)
                {
                    const std::string text = std::to_string(value);
                    return text.size() == 1 ? "0" + text : text;
                };
                std::string result = std::to_string(res.tm_year + 1900);
                result += "-";
                result += two_digits(res.tm_mon + 1);
                result += "-";
                result += two_digits(res.tm_mday);
                result += "T";
                result += two_digits(res.tm_hour);
                result += ":";
                result += two_digits(res.tm_min);
                result += ":";
                result += two_digits(res.tm_sec);
                return result;
            }
        };
    } inline constexpr _obn_time{};
    using _obn_Time = _obn_TimeModule::_obn_Time;
#endif