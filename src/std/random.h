/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_RANDOM_H
    #define STDLIB_RANDOM_H
    #include "default.h"
    #include <cstdint>
    #include <random>
    std::random_device rd;
    std::mt19937 gen(rd());
    struct RandomModule
    {
        inline std::int32_t _obn_randomInt(std::int32_t lower = 1, std::int32_t upper = 100)
        {
            if (lower > upper)
            {
                _obn_throw("The lower value of ");
            }
            std::uniform_int_distribution<> distrib(lower, upper);
            return distrib(gen);
        }
        inline std::uint32_t _obn_randomNatural(std::uint32_t lower = 1, std::uint32_t upper = 100)
        {
            std::uniform_int_distribution<> distrib(lower, upper);
            return distrib(gen);
        }
        inline double _obn_randomFloat(double lower = 1, double upper = 100)
        {
            std::uniform_real_distribution<> distrib(lower, upper);
            return distrib(gen);
        }
        template<typename T> inline T _obn_randomElement(_obn_list<T> list)
        {
            if (list._obn_size == 0)
            {
                _obn_throw("Cannot get a random element from an empty list!");
            }
            std::uniform_int_distribution<> distrib(0, list._obn_size - 1);
            return list._obn_at(distrib(gen));
        }
    };
    inline constexpr RandomModule _obn_random{};
#endif