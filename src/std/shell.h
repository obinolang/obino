/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_SHELL_H
    #define STDLIB_SHELL_H
    #include "default.h"
    #include <array>
    #include <cstdio>
    #include <memory>
    struct _obn_ShellModule
    {
        #ifdef _WIN32
            static std::FILE* openPipe(const char* command)
            {
                return _popen(command, "r");
            }
            static int closePipe(std::FILE* pipe)
            {
                return _pclose(pipe);
            }
        #else
            static std::FILE* openPipe(const char* command)
            {
                return popen(command, "r");
            }
            static int closePipe(std::FILE* pipe)
            {
                return pclose(pipe);
            }
        #endif
        inline static _obn_string _obn_shell(const _obn_string& command)
        {
            std::array<char, 128> buffer;
            _obn_string result;
            std::unique_ptr<std::FILE, decltype(&closePipe)> pipe(openPipe(command.c_str()), closePipe);
            if (!pipe)
            {
                _obn_throw("Could not open a shell instance to run command \"" + command + "\"!");
            }
            while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr)
            {
                result += buffer.data();
            }
            return result;
        }
    } inline constexpr _obn_shell{};
#endif