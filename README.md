# Obino

<p align="center">
  <img src="https://static.wikitide.net/obinowiki/b/bb/Obino.png" alt="Obino logo" width="200"/>
</p>

Obino is a compiled, high-level, general-purpose programming language. The core compiler is written in C++ and transpiles source code directly into optimized C++, which then automatically invokes a host C++ compiler to compile itself into a native executable.

---

## Getting Started

### Prerequisites
To build and run Obino, ensure you have the following installed:
* A modern **C++ compiler** supporting C++20 or later (`GCC`, `Clang`, or `MSVC`)
* *(only when manually building)* **CMake** (v3.15+)
* *(Windows only)* **Visual Studio Build Tools** with the "Desktop development with C++" workload active

### Building the Compiler Manually
Run the bootstrap build script from the project root:

```sh
python build.py
```
*This will automatically generate a release-optimised build and place the executable inside the `dist/` directory.*

### Creating Release Packages
Build and publish packages for every supported OS and architecture with:

```sh
python package.py --version 0.0.0-α
```

Add a custom introduction to the release notes with `--desc`:

```sh
python package.py --version 0.0.0-α --desc "A short custom release description."
```

To publish the same version again, add `--overwrite` to replace the existing
release assets and update its title and notes:

```sh
python package.py --version 0.0.0-α --overwrite
```

This dispatches the GitHub Actions matrix, waits for completion, verifies
checksums, downloads ZIP or `.tar.gz` packages into `dist/`, and publishes a
GitHub release tagged with the version (for example, `v0.0.0-α`). Each release
asset is a ZIP bundle containing the platform archive and its `.sha256`
checksum. It requires the GitHub CLI (`gh`), an authenticated GitHub session
(`gh auth login`), a pushed current branch, and the workflow on the repository's
default branch.
The matrix builds Windows, Linux, and macOS for x86_64 and ARM64, plus a
universal macOS package. Pushing a `v*` version tag also publishes the packages
as a GitHub release.

To build only for the current host:

```sh
python package.py --local --version 0.0.0-α
```

Each archive includes the compiler and standard library in a layout that lets
the compiler locate the bundled library when invoked from its packaged `bin/`
directory.

---

### Installing Without Building

To install Obino without manual building, you can use [the Obino release page](https://github.com/obinolang/obino/releases) to install a ZIP archive of the executable and the standard library. Installation information is listed in the text of the release.

## Usage

Compile an Obino source file (`.obn`) into a native executable using the following syntax:

```sh
# Compiles to the default target (a.exe or a.out)
obino examples/test.obn

# Compiles to a custom output name using short or long flags
obino examples/test.obn -o hello.exe
obino examples/test.obn --output hello.exe

# Emits generated C++ to examples/test.cpp without compiling an executable
obino examples/test.obn --noexe

# Reports the input and generated files while compiling
obino examples/test.obn --steps

# Combine flags; -o selects the C++ file when --noexe is enabled
obino examples/test.obn -n -s -o generated.cpp
```

`-n` / `--noexe` saves the generated C++ next to the source file with a `.cpp`
extension and skips native compilation. `-o` / `--output` can select a different
C++ output path in this mode. `-s` / `--steps` reports the input, generated C++,
and (when compiled) executable paths to standard error. The compiler does not
create a separate object file.

### Compiler Configurations
By default, Obino invokes `clang++` on Windows and `c++` on Unix-like platforms to compile its transpiled C++ output. You can explicitly override this fallback behaviour by setting the `CXX` environment variable:

```sh
# Example: Force Obino to use g++ for code generation
export CXX=g++
dist/Release/obino examples/test.obn
```

| Platform | Default Compiler | Default Output Binary |
| :--- | :--- | :--- |
| **Windows** | `clang++` | `a.exe` |
| **Linux / macOS** | `c++` | `a.out` |

## Version History

*   **`1.0.0`** (Released: TBR)
    *   Initial production release of the Obino language core.
    *   Features a transpilation pipeline that outputs C++ source files which handle their own automated compilation.
    *   Authored and architected exclusively by **Obdotgit**.

---

## License
This project is licensed under the terms found in the [LICENSE](LICENSE) file.
