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
* **CMake** (v3.15+)
* *(Windows Only)* **Visual Studio Build Tools** with the "Desktop development with C++" workload active

### Building the Compiler
Run the bootstrap build script from the project root:

```sh
python build.py
```
*This will automatically generate a release-optimised build and place the executable inside the `dist/` directory.*

---

## Usage

Compile an Obino source file (`.obn`) into a native executable using the following syntax:

```sh
# Compiles to the default target (a.exe or a.out)
dist/Release/obino examples/test.obn

# Compiles to a custom output name using short or long flags
dist/Release/obino examples/test.obn -o hello.exe
dist/Release/obino examples/test.obn --output hello.exe

# Emits generated C++ to examples/test.cpp without compiling an executable
dist/Release/obino examples/test.obn --noexe

# Reports the input and generated files while compiling
dist/Release/obino examples/test.obn --steps

# Combine flags; -o selects the C++ file when --noexe is enabled
dist/Release/obino examples/test.obn -n -s -o generated.cpp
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

### Classes

Define a class with `type`. Each member must declare its visibility. Fields use
the same type-and-initializer syntax as local variables, and methods can access
fields directly:

```obino
type Counter
    public int value = 0

    public int get()
        return value

void main()
    Counter counter = Counter()
    int current = counter.get()
```

Classes can be referenced before their definitions, including in function
signatures. Generic classes use type parameters, for example `type Box(T)`.
Define an optional `new(...)` block inside a class to initialize instances;
it takes typed parameters, has no return type, and is public by default:

```obino
type Counter
    public int value = 0

    new(int initial)
        value = initial
```

Use a colon after the type name to inherit from one or more classes. Inside a
derived class method, qualify a base implementation to disambiguate it:

```obino
type Combined: Left, Right
    public int score()
        return Left.score() + Right.score()
```

### Calculator Example

Run `calculator.obn` with the Obino compiler to evaluate arithmetic expressions
with decimals, parentheses, unary signs, and `+`, `-`, `*`, `/`, and `^`:

```sh
dist/Release/obino calculator.obn -o calculator
./calculator
```

For example, entering `1 + 8.3 / (1 ^ 9)` prints `9.3`.

### File Maker

`filemaker.obn` interactively creates a new file from a path and the lines you
enter. Finish the content with a single `.` on its own line. It refuses to
overwrite an existing file.

```sh
dist/Release/obino filemaker.obn -o filemaker
./filemaker
```

### Folder Operations

Import `@file` to use the `Folder` class or the folder helpers:

```obino
import "@file"

void main()
    Folder assets = Folder("assets")
    assets.create()
    assets.list()
```

`Folder` provides `exists()`, `create()`, `delete()`, `rename(path)`,
`copy(path)`, and `list()`. Creation also creates missing parent directories;
deletion and copying operate recursively. Copying fails if the destination
already exists, rename does not replace an existing destination, and `list()`
returns open `File` references for regular files in the folder (directories are
not included). The returned list owns those file objects, so the references
remain valid for the lifetime of the list. `file.currentFolder()` returns the
absolute path of the process's current working folder.

The equivalent helpers are `folderExists(path)`, `createFolder(path)`,
`deleteFolder(path)`, `renameFolder(source, destination)`,
`copyFolder(source, destination)`, and `listFolder(path)`.

### Operator Precedence

Operators are evaluated from higher precedence to lower precedence in this order:

1. Member access and function calls
2. Unary `!`, `+`, and `-`
3. Exponentiation `^` and root `#` (right-associative)
4. Multiplication `*`, division `/`, and remainder `%`
5. Addition `+` and subtraction `-`
6. Comparisons `<`, `<=`, `>`, and `>=`
7. Equality `==` and inequality `!=`
8. Logical AND `&`
9. Logical OR `|`

### HTTP Server Example

The `examples/http_server.obn` program starts a local server on `127.0.0.1:18080`:

* `GET /health` returns `OK`
* `GET /hello` returns `Hello from Obino`
* `POST /echo` returns the request body

Compile and run the server with:

```sh
dist/Release/obino examples/http_server.obn -o http_server
./http_server
```

To compile the example and test its GET, POST, and unsupported-method behavior automatically, run:

```sh
python tests/test_http_server.py
```

The test runner requires Python 3 and a built Obino compiler. It uses port `18080`, so that port must be available.

### Co-op Space Mission

The `examples/mission_server.obn` and `examples/mission_client.obn` programs make a small shared, turn-based space-rescue game using Obino HTTP. Start the server, then run one or more clients in separate terminals. Clients share the same ship resources and mission progress.

```sh
dist/Release/obino examples/mission_server.obn -o mission_server
dist/Release/obino examples/mission_client.obn -o mission_client
./mission_server
./mission_client
```

The mission server listens on `127.0.0.1:18081`. Clients can scan for a signal, mine crystals, evade solar debris, repair the ship, and launch. To run the scripted server/client integration test, use `python tests/test_mission_http.py`; it compiles both programs and uses port `18081`.

---

## Version History

*   **`1.0.0`** (Released: TBR)
    *   Initial production release of the Obino language core.
    *   Features a transpilation pipeline that outputs C++ source files which handle their own automated compilation.
    *   Authored and architected exclusively by **Obdotgit**.

---

## License
This project is licensed under the terms found in the [LICENSE](LICENSE) file.