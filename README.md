# Cli-arguments

[![C++ Standard](https://img.shields.io/badge/C%2B%2B-23%20Modules-blue.svg)](https://en.cppreference.com/w/cpp/23)
[![Build System](https://img.shields.io/badge/CMake-3.28%2B-orange.svg)](https://cmake.org)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](https://github.com/Dharmik-afk/Cli-arguments#license)

A high-performance, ergonomic, and declarative Command-Line Interface (CLI) argument parsing library built natively for **ISO C++23 and C++23 Modules** (`import cli;`).

Designed with clean caller ergonomics, type safety, and zero external dependencies, **Cli-arguments** lets you build expressive CLI applications ranging from simple single-binary utilities to complex multi-level subcommand tools (like `git`, `docker`, or `cargo`).

---

## Features

- **Native C++23 Modules (`import cli;`)**: Fully modularized with clean partition boundaries (`cli:types`, `cli:args`, `cli:parser`, `cli:helpers`), CMake `FILE_SET CXX_MODULES`, and zero Binary Module Interface (BMI) recompilation cascades.
- **Strict POSIX & GNU Dash Conventions**: Short flags use a single dash (`-v`), long flags use double dashes (`--verbose`). Strictly rejects ambiguous inputs like `-verbose`.
- **Deducing `this` Fluent Builders**: `OptionBuilder` and `CommandBuilder` leverage C++23 explicit object parameters (`this auto&& self`) for seamless method chaining across lvalues and rvalues.
- **Modern I/O (`<print>`), `std::expected`, & `std::formatter`**: Works natively with `std::println`, `std::print`, and monadic `std::expected` pipelines (`parse_expected`, `expect_int`, `expect_double`, `expect_bool`). Exports `std::formatter` specializations for `Cli::ParseError`, `Cli::ValidationError`, and `Cli::ParseStatus`.
- **Flexible Invocation Syntax**:
  - Traditional `parser.parse(argc, argv)`
  - View-based `parser.parse(std::span<const std::string_view>)`
  - Inline `parser.parse({"app", "-v", "--output", "dist"})`
- **Lightweight Helper Functions & Presets**: Rapidly declare flags with `flag("-v, --verbose")`, `param("-o, --output")`, or standard presets in `namespace flags` (`flags::verbose()`, `flags::config()`, `flags::output()`, `flags::port()`, etc.).
- **Type-Safe Queries via Option References**: Look up parsed values using option references (`args.has(verbose_opt)`, `args.get(output_opt)`) to eliminate error-prone string literal duplication.
- **Declarative Option & Command Modeling**: Define options, flags, and commands using clean aggregate initializers or fluent builders (`cmd()`, `OptionBuilder`).
- **Flexible Value Syntax**: Accepts both separated values (`-o dir`, `--output dir`) and inline assignments (`--output=dir`, `-o=dir`).
- **Nested Subcommand Routing**: Build arbitrary hierarchies of subcommands (e.g. `repo add <url>`, `repo list`) with default subcommand fallback.
- **Category-Based Help Generation**: Automatically groups subcommands and options by logical category (e.g. `Package`, `Repository`) in generated `--help` menus.
- **Type-Safe Value Conversion**: Parse options on demand into `std::optional<T>` or `std::expected<T, ValidationError>`:
  - `get(opt)` / `get_string(flag)` -> `std::optional<std::string_view>` (`expect_string` -> `std::expected<std::string_view, ValidationError>`)
  - `get_bool(opt)` -> `std::optional<bool>` (`expect_bool`, parses `true`/`false`, `1`/`0`, `yes`/`no`, `on`/`off`)
  - `get_int(opt)` -> `std::optional<int>` (`expect_int`, fast zero-allocation `std::from_chars` parsing with `InvalidType` vs `OutOfRange` diagnostics)
  - `get_double(opt)` -> `std::optional<double>` (`expect_double`, zero-allocation `std::from_chars` parsing)
- **Positional Argument Schemas**: Enforce minimum positional argument counts (`required_positionals`) and retrieve them by schema name (`get_positional_named("name")`) or index.
- **Fallbacks & Environment Variables**: Automatically query environment variables (`env_var`) or default fallback values (`default_value`) when flags are omitted.
- **Handler Dispatch**: Attach callback handlers (`std::function<void(const ParsedArgs&)>`) directly to commands and trigger them with `parser.dispatch(args)`.
- **Informative Error Messages**: Built-in `handleError()` generates clear, actionable error diagnostics and hints for missing options, unknown commands, and invalid arguments.

---

## Project Structure

```text
Cli-arguments/
├── CMakeLists.txt              # CMake 3.28+ with FILE_SET CXX_MODULES
├── SKILL.md                    # C++23, Clang, CMake, & Modules technical skill
├── AGENTS.md                   # AI agent & contributor engineering guide
├── README.md                   # Project documentation
├── temp/                       # Untracked API scratchpad
├── src/
│   ├── cli.cppm                # Primary module interface (export module cli;)
│   ├── cli_types.cppm          # Module partition: export module cli:types;
│   ├── helpers.cppm            # Module partition: export module cli:helpers;
│   ├── args_parser.cppm        # Module partition: export module cli:parser;
│   ├── parsed_args.cppm        # Module partition: export module cli:args;
│   ├── args_parser.cpp         # Implementation unit: module cli;
│   └── parsed_args.cpp         # Implementation unit: module cli;
├── tests/
│   └── unit_test.cpp           # Automated C++23 test suite
└── example/
    └── main.cpp                # Comprehensive runnable demonstration (import cli;)
```

---

## Flag Conventions: Short (`-`) and Long (`--`)

`Cli-arguments` enforces standard Unix/POSIX and GNU command-line flag conventions:

1. **Short Flags (Single Dash `-`)**:
   - Single-character switches or parameters: `-v`, `-o`, `-c`, `-V`.
   - On the command line, short flags must begin with a single `-`.
2. **Long Flags (Double Dash `--`)**:
   - Descriptive multi-character words: `--verbose`, `--output`, `--config`, `--version`.
   - On the command line, long flags must begin with `--`.
   - Passing a single dash with a multi-character word (e.g. `-verbose`) is rejected with an `unrecognized option` error to avoid confusing it with short flags.
3. **Automatic Normalization in Code**:
   - When declaring options in code, you can supply flags with or without dashes:
     ```cpp
     // Both are identical and fully supported:
     const Option opt1{.short_flag = "-v", .long_flag = "--verbose"};
     const Option opt2{.short_flag = "v",  .long_flag = "verbose"};
     ```
   - In `--help` menus, options are always rendered with canonical dashes: `-v, --verbose`.
4. **Flexible Querying**:
   - When checking parsed arguments, you can query via the `Option` instance or by name with/without dashes:
     ```cpp
     args.has(verbose_opt);   // Recommended: Type-safe, zero string typing
     args.has("--verbose");   // Works
     args.has("verbose");     // Works
     args.has("-v");          // Works
     args.has("v");           // Works
     ```

---

## Helpers & Presets

To eliminate boilerplate, the module provides concise factory functions and standard flag presets:

### 1. `flag()` — Boolean Switches

```cpp
// Combined short & long flag spec:
auto verbose = flag("-v, --verbose", "Enable verbose output");

// Long-only switch:
auto debug = flag("--debug", "Enable debug diagnostics");
```

### 2. `param()` — Parameters Requiring Values

```cpp
// Value-taking option with value name hint:
auto output = param("-o, --output", "Output directory", "dir")
                  .default_to("dist")
                  .env("MYPKG_OUTPUT");
```

### 3. Fluent Modifiers on `OptionBuilder` (C++23 Deducing `this`)

Any option created with `flag()` or `param()` supports chained modifiers:
- `.default_to(value)`: Sets the default fallback value.
- `.env(env_var_name)`: Sets an environment variable fallback.
- `.named(value_name)`: Sets the value label displayed in `--help`.
- `.required(bool)`: Marks the option as required.
- `.alias(alias_flag)`: Adds an alternate flag alias.

### 4. Standard Flag Presets (`namespace flags`)

Common 90% CLI flags are pre-packaged ready for use:

```cpp
using namespace Cli::flags;

auto v   = verbose();            // -v, --verbose
auto q   = quiet();              // -q, --quiet
auto ver = version("1.0.0");     // -V, --version
auto dbg = debug();              // --debug
auto dry = dry_run();            // -n, --dry-run
auto f   = force();              // -f, --force
auto y   = yes();                // -y, --yes
auto cfg = config("app.yaml");   // -c, --config <file> [default: app.yaml]
auto out = output("dist");       // -o, --output <path> [default: dist]
auto p   = port("8080");         // -p, --port <port>   [default: 8080]
auto j   = jobs("4");            // -j, --jobs <count>  [default: 4]
```

### 5. `cmd()` — Command Builder

Accepts both `{...}` initializer lists and `std::span` views (`std::array`, `std::vector`) for `.positionals(...)`, `.options(...)`, and `.subcommands(...)`:

```cpp
auto install_cmd = cmd("install", "Install package")
                       .category("Package")
                       .positional("package")
                       .required_positionals(1)
                       .options({version_opt, output_opt})
                       .handler(&handle_install);
```

---

## Quick Start Example

Here is a complete, runnable example using C++23 Modules (from [example/main.cpp](https://github.com/Dharmik-afk/Cli-arguments/blob/main/example/main.cpp)):

```cpp
#include <print>
#include <string_view>

import cli;

using namespace Cli;

int main(int argc, char **argv) {
    // 1. Declare options using standard presets & helpers
    const Option verbose = flags::verbose();

    const Option output = flags::output("dist")
                              .env("MYPKG_OUTPUT")
                              .named("dir");

    const Option version = param("-V, --version", "Package version", "ver")
                               .default_to("latest")
                               .alias("--release")
                               .env("MYPKG_VERSION");

    // 2. Define commands with positionals and handlers
    const Command install{
        .name = "install",
        .description = "Install a package",
        .category = "Package",
        .positional_names = {"package"},
        .required_positionals = 1,
        .handler = [&](const ParsedArgs &args) {
            auto package = args.get_positional_named("package").value_or("<missing>");
            auto ver     = args.get(version).value_or("<none>");
            auto out_dir = args.get(output).value_or("<none>");

            std::println("Installing {} (version {}) into {}", package, ver, out_dir);
            if (args.has(verbose)) {
                std::println("Verbose mode: ON");
            }
        },
        .options = {version, output}
    };

    // 3. Define root command
    const Command root{
        .description = "My modern package manager",
        .options = {verbose},
        .subcommands = {install}
    };

    // 4. Parse & dispatch
    ArgsParser parser(root);
    auto args = parser.parse_expected(argc, argv);
    if (!args) {
        std::print("{}", args.error());
        return args.error().is_help() ? 0 : 1;
    }

    if (!parser.dispatch(*args)) {
        std::println("No handler attached for this command");
    }

    return 0;
}
```

---

## Command-Line Usage Examples

### Help Output (`--help`)

```bash
$ ./example --help
Usage: ./example [global options] <command> [options]

Global Options:
  --help                             Display this help menu
  -v, --verbose                      Enable verbose output

Commands:
Package:
  install                            Install a package
  remove                             Remove a package
  search                             Search packages

Repository:
  repo                               Repository management
```

### Subcommand Help (`install --help`)

```bash
$ ./example install --help
Usage: ./example install [options] <package>

Global Options:
  --help                             Display this help menu
  -v, --verbose                      Enable verbose output

Command Options:
  -V, --version, --release <ver>     Package version [env: MYPKG_VERSION] [default: latest]
  -o, --output <dir>                 Output file or directory path [env: MYPKG_OUTPUT] [default: dist]
```

### Executing Commands

```bash
# Basic positional argument with defaults
$ ./example install boost
program: ./example
dispatching install
install command
package: boost
version: latest
output : dist

# Overriding flags and using verbose mode
$ ./example install boost -v -o /usr/local --release 1.83.0
program: ./example
dispatching install
install command
package: boost
version: 1.83.0
output : /usr/local
verbose: on

# Nested subcommands
$ ./example repo add https://repo.example.com
program: ./example
dispatching repo add
repo add
url: https://repo.example.com
```

### Error Reporting

```bash
# Rejecting malformed long flag with single dash
$ ./example install boost -verbose
error: unrecognized option '-verbose'
Try './example --help' for more information.

# Missing required positional argument
$ ./example install
error: missing required 'package'
Try './example --help' for more information.

# Missing option value
$ ./example install boost --output
error: option '--output' requires an argument
Try './example --help' for more information.

# Unknown subcommand
$ ./example update
error: unknown command 'update'
Try './example --help' for more information.
```

---

## API Reference

### `Cli::ArgsParser`
- `parse_expected(int argc, char **argv) const -> std::expected<ParsedArgs, ParseError>`
- `parse_expected(std::span<const std::string_view> args) const -> std::expected<ParsedArgs, ParseError>`
- `parse_expected(std::initializer_list<std::string_view> args) const -> std::expected<ParsedArgs, ParseError>`
- `parse(int argc, char **argv) const -> std::optional<ParsedArgs>`
- `parse(std::span<const std::string_view> args) const -> std::optional<ParsedArgs>`
- `parse(std::initializer_list<std::string_view> args) const -> std::optional<ParsedArgs>`
- `dispatch(const ParsedArgs &args) const -> bool`
- `get_status() const -> ParseStatus`
- `get_context() const -> std::string_view`

### `Cli::ParsedArgs`
- `has(const Option &opt) -> bool`: Checks flag presence using option reference.
- `has(std::string_view flag) -> bool`: Checks presence by flag name (`"-v"` or `"v"`).
- `get(const Option &opt) -> std::optional<std::string_view>`: Returns raw string value.
- `get(std::string_view flag) -> std::optional<std::string_view>`: Returns raw string value.
- `get_bool(const Option &opt) -> std::optional<bool>`: Returns boolean value for switches or truthy strings.
- `get_int(const Option &opt) -> std::optional<int>`: Parses integer value within `int` limits.
- `get_double(const Option &opt) -> std::optional<double>`: Parses floating-point value.
- `expect_string / expect_bool / expect_int / expect_double(...) -> std::expected<T, ValidationError>`: Typed parsing with detailed `ValidationError` diagnostics (`Generic`, `InvalidType`, `OutOfRange`).
- `get_positional(size_t index) -> std::optional<std::string_view>`: Retrieves positional by 0-based index.
- `get_positional_named(name) -> std::optional<std::string_view>`: Retrieves positional by schema name.
- `is(command)` / `is({path...}) -> bool`: Checks active command hierarchy.
- `program_name() -> std::string_view`: Returns `argv[0]`.
- `command_path() -> const std::vector<std::string_view>&`: Full path of active subcommands.

---

## Building & Installation

### Requirements

- **C++ Compiler**: Clang 18+ (tested with Clang 21). `clang-scan-deps` must be installed.
- **Build System**: CMake 3.28+ and Ninja 1.11+ (required for dynamic C++ module scanning).

### Build with CMake & Ninja

```bash
# 1. Configure the build directory
cmake -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release

# 2. Build library, example, and tests
cmake --build build

# 3. Run the example
./build/example --help

# 4. Run the test suite
./build/unit_tests
ctest --test-dir build --output-on-failure
```

---

## Contributing & Agent Guidelines

Contributors and AI assistants must follow the engineering protocols detailed in:
- [AGENTS.md](https://github.com/Dharmik-afk/Cli-arguments/blob/main/AGENTS.md) — Operational instructions, workflow rules, and coding standards.
- [SKILL.md](https://github.com/Dharmik-afk/Cli-arguments/blob/main/SKILL.md) — Comprehensive technical reference for C++23, Clang, CMake, and C++ Modules.

---

## License

This project is open-source software licensed under the MIT License.
