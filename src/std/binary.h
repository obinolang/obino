/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_BINARY_H
    #define STDLIB_BINARY_H
    #include "default.h"
    #include <charconv>
    #include <climits>
    #include <cstdint>
    #include <format>
    #include <string_view>
    struct BinaryModule
    {
        typedef std::uint8_t _obn_Byte;
        static constexpr std::uint32_t _obn_binaryAnd(std::uint32_t a, std::uint32_t b)
        {
            return a & b;
        }
        static constexpr std::uint32_t _obn_binaryOr(std::uint32_t a, std::uint32_t b)
        {
            return a | b;
        }
        static constexpr std::uint32_t _obn_binaryXor(std::uint32_t a, std::uint32_t b)
        {
            return a ^ b;
        }
        static constexpr std::uint32_t _obn_binaryNot(std::uint32_t a)
        {
            return ~a;
        }
        static constexpr std::uint32_t _obn_binaryLeftShift(std::uint32_t a, std::uint32_t amount)
        {
            return a << amount;
        }
        static constexpr std::uint32_t _obn_binaryRightShift(std::uint32_t a, std::uint32_t amount)
        {
            return a >> amount;
        }
        static constexpr std::uint32_t _obn_toggleBit(std::uint32_t a, std::uint32_t position)
        {
            return a ^ (1 << position);
        }
        static constexpr std::uint32_t _obn_setBit(std::uint32_t a, std::uint32_t position)
        {
            return a | (1 << position);
        }
        static constexpr std::uint32_t _obn_clearBit(std::uint32_t a, std::uint32_t position)
        {
            return a & ~(1 << position);
        }
        static constexpr bool _obn_testBit(std::uint32_t a, std::uint32_t position)
        {
            return (a & (1 << position)) != 0;
        }
        static constexpr std::uint32_t _obn_countSetBits(std::uint32_t a)
        {
            std::uint32_t count = 0;
            while (a)
            {
                count += (a & 1);
                a >>= 1;
            }
            return count;
        }
        static constexpr std::uint32_t _obn_countLeadingZeros(std::uint32_t a)
        {
            if (a == 0) return sizeof(std::int32_t) * CHAR_BIT;
            std::uint32_t count = 0;
            while ((a & UINT32_MAX) == 0)
            {
                count++;
                a <<= 1;
            }
            return count;
        }
        const std::int32_t _obn_maxIntValue = INT32_MAX;
        const std::int32_t _obn_minIntValue = INT32_MIN;
        const std::uint32_t _obn_maxNaturalValue = UINT32_MAX;
        const std::uint32_t _obn_minNaturalValue = 0;
        inline static _obn_string _obn_binaryStringToDataString(const _obn_string& binaryString)
        {
            if (binaryString.size() % 8 != 0)
            {
                _obn_throw("Binary string length must be divisible by 8 to convert it to data!");
            }
            std::string data;
            data.reserve(binaryString.size() / 8);
            for (std::size_t i = 0; i < binaryString.size(); i += 8)
            {
                std::uint8_t byte = 0;
                for (std::size_t bit = 0; bit < 8; ++bit)
                {
                    const char value = binaryString[i + bit];
                    if (value != '0' && value != '1')
                    {
                        _obn_throw("Binary string must contain only '0' and '1' characters!");
                    }
                    byte = static_cast<std::uint8_t>((byte << 1) | (value - '0'));
                }
                data.push_back(static_cast<char>(byte));
            }
            return _obn_string(std::move(data));
        }
        inline static _obn_string _obn_dataStringToBinaryString(const _obn_string& dataString)
        {
            std::string binaryString;
            for (const char value : dataString)
            {
                const std::uint8_t byte = static_cast<std::uint8_t>(static_cast<unsigned char>(value));
                for (int bit = 7; bit >= 0; --bit)
                {
                    binaryString.push_back((byte & (1u << bit)) != 0 ? '1' : '0');
                }
            }
            return _obn_string(std::move(binaryString));
        }
        inline static std::uint32_t _obn_binaryStringToNatural(const _obn_string& string)
        {
            std::uint32_t result;
            const std::string_view view = string;
            auto [ptr, ec] = std::from_chars(view.data(), view.data() + view.size(), result, 2);
            if (ec != std::errc())
            {
                _obn_throw("Could not convert binary string " + string + " to a natural!");
            }
            return result;
        }
        inline static _obn_string _obn_naturalToBinaryString(std::uint32_t natural)
        {
            return std::format("{:b}", natural);
        }
    } inline constexpr _obn_binary{};
    using _obn_Byte = BinaryModule::_obn_Byte;
#endif