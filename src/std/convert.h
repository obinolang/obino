/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_CONVERT_H
    #define STDLIB_CONVERT_H
    #include "default.h"
    #include <cstdint>
    #include <cstdlib>
    #include <string>
    #include <string_view>
    #include <type_traits>
    inline void validateNum(const std::string& str, bool natural = false, bool floatingPoint = false)
    {
        if (str.length() == 0) return;
        std::size_t index = 0;
        bool hasPassedDot = false;
        for (const char& character : str)
        {
            if (character == '-')
            {
                if (index != 0 || natural || str.length() == 1) break;
            }
            else if (character == '+')
            {
                if (index != 0 || str.length() == 1) break;
            }
            else if (floatingPoint && character == '.')
            {
                if (hasPassedDot) break;
                hasPassedDot = true;
            }
            else if (!(character >= '0' && character <= '9')) break;
            ++index;
        }
        if (index == str.length()) return;
        _obn_throw(str + " is not a valid number!");
    }
    struct ConvertModule
    {
        template<typename Arg> inline static std::int32_t _obn_toInt(const Arg& arg)
        {
            if constexpr (std::is_convertible_v<Arg, std::string_view>)
            {
                validateNum(arg);
                if (arg == "") return 0;
                return static_cast<std::int32_t>(std::stoi(std::string(arg)));
            }
            else if constexpr (std::is_convertible_v<Arg, const char*>)
            {
                validateNum(arg);
                if (arg == "") return 0;
                return std::atoi(arg);
            }
            else
            {
                return static_cast<std::int32_t>(arg);
            }
        }
        template<typename Arg> inline static double _obn_toFloat(const Arg& arg)
        {
            if constexpr (std::is_convertible_v<Arg, std::string_view>)
            {
                validateNum(arg, false, true);
                if (arg == "") return 0;
                return std::stod(std::string(arg));
            }
            else if constexpr (std::is_convertible_v<Arg, const char*>)
            {
                validateNum(arg, false, true);
                if (arg == "") return 0;
                return std::atof(arg);
            }
            else
            {
                return static_cast<double>(arg);
            }
        }
    } inline constexpr _obn_convert{};
#endif