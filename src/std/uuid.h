/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_UUID_H
    #define STDLIB_UUID_H
    #include "default.h"
    #include <cstdint>
    #include <random>
    struct UUIDModule
    {
        struct Xoshiro256ss
        {
            std::uint64_t s[4];
            static inline std::uint64_t rotl(const std::uint64_t x, std::int32_t k) noexcept
            {
                return (x << k) | (x >> ((64 - k) & 63));
            }
            std::uint64_t next() noexcept
            {
                const std::uint64_t result = this->rotl(s[1] * 5, 7) * 9;
                const std::uint64_t t = s[1] << 17;
                s[2] ^= s[0];
                s[3] ^= s[1];
                s[1] ^= s[2];
                s[0] ^= s[3];
                s[2] ^= t;
                s[3] = this->rotl(s[3], 45);
                return result;
            }
            _obn_string _obn_toString() const
            {
                _obn_string result = "[";
                for (std::size_t i = 0; i < 4; ++i)
                {
                    if (i != 0)
                    {
                        result += ", ";
                    }
                    result += std::to_string(this->s[i]);
                }
                result += "]";
                return result;
            }
        };
        static Xoshiro256ss createSeededRNG()
        {
            std::random_device rd;
            std::uint64_t seed = (static_cast<std::uint64_t>(rd()) << 32) | rd();
            Xoshiro256ss rng{};
            for (std::uint8_t i = 0; i < 4; ++i)
            {
                seed += 0x9E3779B97F4A7C15ULL;
                std::uint64_t z = seed;
                z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
                z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
                rng.s[i] = z ^ (z >> 31);
            }
            return rng;
        }
        static constexpr char hexPairs[513] =
            "000102030405060708090a0b0c0d0e0f"
            "101112131415161718191a1b1c1d1e1f"
            "202122232425262728292a2b2c2d2e2f"
            "303132333435363738393a3b3c3d3e3f"
            "404142434445464748494a4b4c4d4e4f"
            "505152535455565758595a5b5c5d5e5f"
            "606162636465666768696a6b6c6d6e6f"
            "707172737475767778797a7b7c7d7e7f"
            "808182838485868788898a8b8c8d8e8f"
            "909192939495969798999a9b9c9d9e9f"
            "a0a1a2a3a4a5a6a7a8a9aaabacadaeaf"
            "b0b1b2b3b4b5b6b7b8b9babbbcbdbebf"
            "c0c1c2c3c4c5c6c7c8c9cacbcccdcecf"
            "d0d1d2d3d4d5d6d7d8d9dadbdcdddedf"
            "e0e1e2e3e4e5e6e7e8e9eaebecedeeef"
            "f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff";
        static inline void writeHex(char* dest, std::uint64_t val, std::uint32_t numBytes) noexcept
        {
            for (std::uint32_t i = numBytes; i-- > 0;)
            {
                std::uint8_t byte = (val >> (i * 8)) & 0xFF;
                const char* pair = &hexPairs[byte * 2];
                *dest++ = pair[0];
                *dest++ = pair[1];
            }
        }
        _obn_string _obn_generate() const
        {
            _obn_string uuid(36, '\0');
            char* data = uuid.data();
            thread_local Xoshiro256ss rng = createSeededRNG();
            std::uint64_t r1 = rng.next();
            std::uint64_t r2 = rng.next();
            r1 = (r1 & 0xFFFFFFFFFFFF0FFFULL) | 0x0000000000004000ULL;
            r2 = (r2 & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL;
            writeHex(data, r1 >> 32, 4);
            data[8] = '-';
            writeHex(data + 9, r1 >> 16, 2);
            data[13] = '-';
            writeHex(data + 14, r1, 2);
            data[18] = '-';
            writeHex(data + 19, r2 >> 48, 2);
            data[23] = '-';
            writeHex(data + 24, r2, 6);
            return uuid;
        }
    };
    inline constexpr UUIDModule _obn_uuid{};
#endif