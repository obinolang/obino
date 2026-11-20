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
    #include <cstdint>
    #include <string>
    #include <string_view>
    #include <type_traits>
    #include <cstdlib>
    struct ConvertModule
    {
        template<typename Arg> inline static std::int32_t _obn_toInt(const Arg& arg)
        {
            if constexpr (std::is_convertible_v<Arg, std::string_view>)
            {
                return static_cast<std::int32_t>(std::stoi(std::string(arg)));
            }
            else if constexpr (std::is_convertible_v<Arg, const char*>)
            {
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
                return std::stod(std::string(arg));
            }
            else if constexpr (std::is_convertible_v<Arg, const char*>)
            {
                return std::atof(arg);
            }
            else
            {
                return static_cast<double>(arg);
            }
        }
    } inline constexpr _obn_convert{};
#endif