/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_MATH_H
    #define STDLIB_MATH_H
    #undef min
    #undef max
    #include <cmath>
    #include <cstdint>
    #include <numeric>
    struct _obn_MathModule
    {
    inline static constexpr double _obn_euler = 2.718281828459045;
    inline static constexpr double _obn_pi = 3.141592653589793;
    inline static constexpr double _obn_root2 = 1.414213562373095;
    inline static constexpr double _obn_root3 = 1.732050807568877;
    inline static constexpr double _obn_root5 = 2.236067977499790;
    inline static constexpr double _obn_goldenRatio = 1.618033988749895;
    inline static constexpr double _obn_silverRatio = 2.414213562373095;
    inline static constexpr double _obn_bronzeRatio = 3.302775637731995;
    inline static constexpr double _obn_supergoldenRatio = 1.465571231876768;
    inline static constexpr double _obn_aperysConstant = 1.202056903159594;
    inline static constexpr float _obn_NAN = NAN;
    static constexpr double _obn_abs(double n)
    {
        return std::abs(n);
    }
    static constexpr double _obn_sin(double n)
    {
        return std::sin(n);
    }
    static constexpr double _obn_cos(double n)
    {
        return std::cos(n);
    }
    static constexpr double _obn_tan(double n)
    {
        return std::tan(n);
    }
    static constexpr double _obn_min(double n, double m)
    {
        return std::min(n, m);
    }
    static constexpr double _obn_max(double n, double m)
    {
        return std::max(n, m);
    }
    static constexpr double _obn_sqrt(double n)
    {
        if (n == 2) return _obn_root2;
        if (n == 3) return _obn_root3;
        if (n == 5) return _obn_root5;
        return std::sqrt(n);
    }
    static constexpr double _obn_cbrt(double n)
    {
        return std::cbrt(n);
    }
    static constexpr double _obn_root(double n, double m)
    {
        if (n == 2) return _obn_sqrt(m);
        if (n == 3) return std::cbrt(m);
        return std::pow(m, 1.0 / n);
    }
    static constexpr double _obn_hypot(double x, double y)
    {
        return std::hypot(x, y);
    }
    static constexpr double _obn_fmod(double n, double m)
    {
        return std::fmod(n, m);
    }
    static constexpr double _obn_remainder(double n, double m)
    {
        return std::remainder(n, m);
    }
    static constexpr double _obn_copysign(double n, double sign)
    {
        return std::copysign(n, sign);
    }
    static constexpr double _obn_floor(double n)
    {
        return std::floor(n);
    }
    static constexpr double _obn_ceil(double n)
    {
        return std::ceil(n);
    }
    static constexpr double _obn_round(double n, unsigned to = 1)
    {
        return std::round(n / to) * to;
    }
    static constexpr double _obn_trunc(double n)
    {
        return std::trunc(n);
    }
    static constexpr double _obn_exp(double n)
    {
        return std::exp(n);
    }
    static constexpr double _obn_exp2(double n)
    {
        return std::exp2(n);
    }
    static constexpr double _obn_expm1(double n)
    {
        return std::expm1(n);
    }
    static constexpr double _obn_ln(double n)
    {
        return std::log(n);
    }
    static constexpr double _obn_log(double base, double n)
    {
        return std::log(n) / std::log(base);
    }
    static constexpr double _obn_log10(double n)
    {
        return std::log10(n);
    }
    static constexpr double _obn_log2(double n)
    {
        return std::log2(n);
    }
    static constexpr double _obn_log1p(double n)
    {
        return std::log1p(n);
    }
    static constexpr double _obn_erf(double n)
    {
        return std::erf(n);
    }
    static constexpr double _obn_erfc(double n)
    {
        return std::erfc(n);
    }
    static constexpr bool _obn_isFinite(double n)
    {
        return std::isfinite(n);
    }
    static constexpr bool _obn_isInfinite(double n)
    {
        return std::isinf(n);
    }
    static constexpr bool _obn_isNAN(double n)
    {
        return std::isnan(n);
    }
    static constexpr bool _obn_signBit(double n)
    {
        return std::signbit(n);
    }
    static constexpr double _obn_asin(double n)
    {
        return std::asin(n);
    }
    static constexpr double _obn_acos(double n)
    {
        return std::acos(n);
    }
    static constexpr double _obn_atan(double n)
    {
        return std::atan(n);
    }
    static constexpr double _obn_atan2(double y, double x)
    {
        return std::atan2(y, x);
    }
    static constexpr std::int32_t _obn_gcd(std::int32_t n, std::int32_t m)
    {
        return std::gcd(n, m);
    }
    static constexpr std::int32_t _obn_lcm(std::int32_t n, std::int32_t m)
    {
        return std::lcm(n, m);
    }
    static constexpr double _obn_sinh(double n)
    {
        return std::sinh(n);
    }
    static constexpr double _obn_cosh(double n)
    {
        return std::cosh(n);
    }
    static constexpr double _obn_tanh(double n)
    {
        return std::tanh(n);
    }
    static constexpr double _obn_asinh(double n)
    {
        return std::asinh(n);
    }
    static constexpr double _obn_acosh(double n)
    {
        return std::acosh(n);
    }
    static constexpr double _obn_atanh(double n)
    {
        return std::atanh(n);
    }
    static constexpr double _obn_factorial(double n)
    {
        return std::tgamma(n + 1);
    }
    static constexpr std::int32_t _obn_successor(std::int32_t n)
    {
        return n + 1;
    }
    static constexpr bool _obn_isInteger(double n)
    {
        return n == std::floor(n);
    }
    inline static double zeta_positive(double s)
    {
        if (s > 15.0)
        {
            return 1.0 + std::pow(2, -s) + std::pow(3, -s);
        }
        double x = s - 1.0;
        static constexpr double P[] = {
            1.0000000000000000e+00,
            5.7721566490153286e-01,
            -1.5746937402867823e-02,
            -4.5029302526557678e-03,
            4.1039871146747530e-04,
            -1.9213568856611214e-05
        };
        static constexpr double Q[] = {
            1.0000000000000000e+00,
            0.0000000000000000e+00,
            6.4536762391054322e-01,
            -8.2917711451001429e-02,
            4.1038590130637482e-03,
            -8.0838902891100346e-05
        };
        double num = P[5];
        num = num * x + P[4];
        num = num * x + P[3];
        num = num * x + P[2];
        num = num * x + P[1];
        num = num * x + P[0];
        double den = Q[5];
        den = den * x + Q[4];
        den = den * x + Q[3];
        den = den * x + Q[2];
        den = den * x + Q[1];
        den = den * x + Q[0];
        return num / (x * den);
    }
    static constexpr double _obn_riemannZeta(double n)
    {
        if (n == 1) return std::numeric_limits<double>::infinity();
        if (n == 0) return -0.5;
        if (n < 0)
        {
            double half_n = n / 2;
            if (_obn_isInteger(half_n)) return 0;
            double pos_n = 1 - n;
            return std::pow(2, n) * std::pow(_obn_pi, n - 1) * std::sin(_obn_pi * half_n) * std::tgamma(pos_n) * zeta_positive(pos_n);
        }
        if (n < 1) return (1 + -std::pow(2, -n) + std::pow(3, -n)) / (1 - std::pow(2, 1 - n));
        return zeta_positive(n);
    }
    } inline constexpr _obn_math{};
#endif