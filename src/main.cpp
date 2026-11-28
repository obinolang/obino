/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#include "include/codegen.h"
#include "include/error.h"
#include "include/lexer.h"
#include "include/parser.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
namespace
{
    std::string shell_quote(const std::string& value)
    {
        std::string quoted = "\"";
        for (const char character : value)
        {
            if (character == '"')
            {
                quoted += '\\';
            }
            quoted += character;
        }
        return quoted + "\"";
    }
    std::string default_output_path()
    {
        #ifdef _WIN32
            return "a.exe";
        #else
            return "a.out";
        #endif
    }
    std::string compiler_command()
    {
        if (const char* compiler = std::getenv("CXX"))
        {
            return compiler;
        }
        #ifdef _WIN32
            return "clang++";
        #else
            return "c++";
        #endif
    }
    std::string default_cpp_path(const std::string& inputPath)
    {
        std::filesystem::path outputPath(inputPath);
        outputPath.replace_extension(".cpp");
        return outputPath.string();
    }
    std::string standard_include_path(const std::string& executablePath)
    {
        if (const char* stdPath = std::getenv("OBN_STD_PATH"))
        {
            if (*stdPath)
            {
                const std::filesystem::path configuredPath(stdPath);
                if (std::filesystem::is_directory(configuredPath))
                {
                    return configuredPath.lexically_normal().string();
                }
            }
        }
        std::error_code errorCode;
        const std::filesystem::path absoluteExecutable = std::filesystem::absolute(executablePath, errorCode).lexically_normal();
        if (errorCode)
        {
            return "";
        }
        const std::filesystem::path executableDirectory = absoluteExecutable.parent_path();
        const std::array<std::filesystem::path, 3> candidates = {
            executableDirectory / "src" / "std",
            executableDirectory.parent_path() / "src" / "std",
            executableDirectory.parent_path().parent_path() / "src" / "std"
        };
        for (const std::filesystem::path& candidate : candidates)
        {
            if (std::filesystem::is_directory(candidate))
            {
                return candidate.lexically_normal().string();
            }
        }
        return "";
    }
    bool configure_standard_include_path(const std::string& executablePath)
    {
        const std::string includePath = standard_include_path(executablePath);
        if (includePath.empty())
        {
            return true;
        }
        #ifdef _WIN32
            return _putenv_s("OBN_STD_PATH", includePath.c_str()) == 0;
        #else
            return setenv("OBN_STD_PATH", includePath.c_str(), 1) == 0;
        #endif
    }
}
int main(int argc, char** argv)
{
    if (!configure_standard_include_path(argv[0]))
    {
        std::fprintf(stderr, "Could not configure the standard library path.\n");
        return 1;
    }
    if (argc < 2)
    {
        std::fprintf(stderr, "Usage: %s <source-file> [-o <output>] [-n] [-s]\n", argv[0]);
        std::fprintf(stderr, "       %s <source-file> [--output <output>] [--noexe] [--steps]\n", argv[0]);
        return 1;
    }
    std::string outputPath = default_output_path();
    bool noExecutable = false;
    bool showSteps = false;
    bool outputSpecified = false;
    for (int argument = 2; argument < argc; ++argument)
    {
        const std::string option = argv[argument];
        if (option == "-n" || option == "--noexe")
        {
            noExecutable = true;
        }
        else if (option == "-s" || option == "--steps")
        {
            showSteps = true;
        }
        else if (option == "-o" || option == "--output")
        {
            if (argument + 1 >= argc)
            {
                std::fprintf(stderr, "%s requires an output path.\n", option.c_str());
                return 1;
            }
            outputPath = argv[++argument];
            outputSpecified = true;
        }
        else
        {
            std::fprintf(stderr, "Unknown option: %s\n", option.c_str());
            return 1;
        }
    }
    if (noExecutable && !outputSpecified)
    {
        outputPath = default_cpp_path(argv[1]);
    }
    if (showSteps)
    {
        std::fprintf(stderr, "Input: %s\n", argv[1]);
    }
    std::FILE* const inputFile = std::fopen(argv[1], "rb");
    if (!inputFile)
    {
        std::fprintf(stderr, "Could not open file %s!\n", argv[1]);
        return 1;
    }
    std::fseek(inputFile, 0, SEEK_END);
    const long fileSize = std::ftell(inputFile);
    std::rewind(inputFile);
    std::string source;
    if (fileSize > 0)
    {
        source.resize(static_cast<std::size_t>(fileSize));
        const std::size_t bytesRead = std::fread(&source[0], 1, source.size(), inputFile);
        source.resize(bytesRead);
    }
    std::fclose(inputFile);
    reset_errors();
    const auto tokens = tokenise(source, argv[1]);
    if (has_errors())
    {
        print_errors();
        return 1;
    }
    Parser parser(tokens, source, argv[1]);
    BlockStmt program = parser.parse();
    if (has_errors())
    {
        print_errors();
        return 1;
    }
    Core core(argv[1]);
    const std::string generated = generate(core, std::move(program), true);
    if (has_errors())
    {
        print_errors();
        return 1;
    }
    std::string generatedSource = core.get_result() + "\n" + generated;
    static const std::string mainForward = "void _obn_main();";
    static const std::string mainDefinition = "void _obn_main(const _obn_list<_obn_string>&_obn_argv)";
    if (generatedSource.find(mainForward) != std::string::npos)
    {
        generatedSource.replace(generatedSource.find(mainForward), mainForward.size(), mainDefinition + ";");
    }
    if (generatedSource.find("void _obn_main()") != std::string::npos)
    {
        generatedSource.replace(generatedSource.find("void _obn_main()"), std::string("void _obn_main()").size(), mainDefinition);
    }
    generatedSource += "\nint main(int argc,char**argv){static const _obn_list<_obn_string>_obn_argv(argc,argv);_obn_main(_obn_argv);return 0;}";
    if (noExecutable)
    {
        std::FILE* const sourceFile = std::fopen(outputPath.c_str(), "wb");
        if (!sourceFile)
        {
            std::fprintf(stderr, "Could not create generated source file %s.\n", outputPath.c_str());
            return 1;
        }
        const std::size_t bytesWritten = std::fwrite(generatedSource.data(), 1, generatedSource.size(), sourceFile);
        const int closeResult = std::fclose(sourceFile);
        if (bytesWritten != generatedSource.size() || closeResult != 0)
        {
            std::fprintf(stderr, "Could not write generated source file %s.\n", outputPath.c_str());
            return 1;
        }
        std::fwrite(generatedSource.data(), 1, generatedSource.size(), stdout);
        if (showSteps)
        {
            std::fprintf(stderr, "Generated C++: %s\n", outputPath.c_str());
        }
        return 0;
    }
    char temporarySource[L_tmpnam];
    if (!std::tmpnam(temporarySource))
    {
        std::fprintf(stderr, "Could not create temporary generated source path.\n");
        return 1;
    }
    const std::string temporarySourcePath = std::string(temporarySource) + ".cpp";
    std::FILE* const sourceFile = std::fopen(temporarySourcePath.c_str(), "wbx");
    if (!sourceFile)
    {
        std::fprintf(stderr, "Could not create temporary generated source file.\n");
        return 1;
    }
    const std::size_t bytesWritten = std::fwrite(generatedSource.data(), 1, generatedSource.size(), sourceFile);
    const int closeResult = std::fclose(sourceFile);
    if (bytesWritten != generatedSource.size() || closeResult != 0)
    {
        std::fprintf(stderr, "Could not write temporary generated source file.\n");
        std::remove(temporarySourcePath.c_str());
        return 1;
    }
    std::fwrite(generatedSource.data(), 1, generatedSource.size(), stdout);
    if (showSteps)
    {
        std::fprintf(stderr, "Generated temporary C++: %s\n", temporarySourcePath.c_str());
    }
    std::string command = compiler_command() + " -fno-exceptions -std=c++23 -Os -flto -ffunction-sections -fdata-sections -Wno-unknown-pragmas";
    const std::string stdIncludePath = standard_include_path(argv[0]);
    if (!stdIncludePath.empty())
    {
        command += " -idirafter " + shell_quote(stdIncludePath);
    }
    command += " -o " + shell_quote(outputPath) + " " + shell_quote(temporarySourcePath);
    #ifdef _WIN32
        command += " -fuse-ld=lld -Wl,/OPT:REF";
    #else
        command += " -Wl,--gc-sections";
    #endif
    const int result = std::system(command.c_str());
    std::remove(temporarySourcePath.c_str());
    if (result != 0)
    {
        std::fprintf(stderr, "Compilation failed.\n");
        return 1;
    }
    if (showSteps)
    {
        std::fprintf(stderr, "Generated executable: %s\n", outputPath.c_str());
    }
    return 0;
}