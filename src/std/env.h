/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef ENV_STDLIB_H
    #define ENV_STDLIB_H
    #include "default.h"
    #include <cstdlib>
    struct EnvModule
    {
        void _obn_setEnv(const _obn_string& key, const _obn_string& value)
        {
            #ifdef _WIN32
                if (_putenv_s(key.c_str(), value.c_str()) != 0)
                {
                    _obn_throw("Could not set environment variable " + key + " to value " + value + "!");
                }
            #else
                if (setenv(key.c_str(), value.c_str(), 1) == -1)
                {
                    _obn_throw("Could not set environment variable " + key + " to value " + value + "!");
                }
            #endif
        }
        const _obn_string& _obn_getEnv(const _obn_string& key)
        {
            const char* val = std::getenv(key.c_str());
            if (val == nullptr)
            {
                _obn_throw("Could not get the value of environment variable " + key + "! Maybe it doesn't exist?");
            }
            return val;
        }
        void _obn_unsetEnv(const _obn_string& key)
        {
            #ifdef _WIN32
                if (_putenv_s(key.c_str(), "") != 0)
                {
                    _obn_throw("Could not unset environment variable " + key + "!");
                }
            #else
                if (unsetenv(key.c_str()) == -1)
                {
                    _obn_throw("Could not unset the environment variable " + key + "!");
                }
            #endif
        }
    };
    inline constexpr EnvModule _obn_env{};
#endif