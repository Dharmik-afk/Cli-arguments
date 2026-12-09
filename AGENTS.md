# AGENTS.md — Agent & Contributor Engineering Guidelines

> **Target Audience:** Autonomous AI agents (Antigravity, Claude, Cursor, Copilot, etc.) and human engineers working on the `Cli-argument` codebase.
> **Authoritative Skill Reference:** All work in this repository must comply with [SKILL.md](file:///data/data/com.termux/files/home/projects/Cli-argument/SKILL.md).

---

## 1. Mission & Engineering Principles

`Cli-argument` is a high-performance, ergonomic command-line argument parsing library written in modern C++.

When modifying, extending, or refactoring this repository, agents must adhere to five core tenets:
1. **Caller Ergonomics First**: CLI declaration and argument retrieval must be expressive, readable, and free of unnecessary ceremonial boilerplate.
2. **Strict POSIX & GNU Dash Semantics**: Short flags use a single dash (`-v`), long flags use double dashes (`--verbose`). Reject ambiguous inputs (e.g. `-verbose`).
3. **C++23 Standards & Modules Compliance**: The repository follows strict ISO C++ standards without compiler extensions (`CMAKE_CXX_EXTENSIONS OFF`) and targets C++23 Modules via Clang and Ninja.
4. **BMI Isolation & Fast Builds**: Interface units (`.cppm`) must remain lean. Implementation details belong in `.cpp` units to eliminate Binary Module Interface (`.pcm`) recompilation cascades.
5. **Zero Unverified Assumptions**: Always draft and test API ergonomics in `./temp/` before altering public interfaces. Always verify builds with `cmake --build build`.

---

## 2. Repository Layout & C++23 Modules Architecture

```text
Cli-argument/
├── .gitignore                    # Must contain build/ and temp/
├── CMakeLists.txt                # Root CMake 3.28+ FILE_SET CXX_MODULES target
├── SKILL.md                      # Technical skill guide for C++23 & Modules
├── AGENTS.md                     # Agent engineering instructions (this file)
├── README.md                     # User-facing library documentation
├── temp/                         # Untracked scratchpad for drafting APIs
├── src/
│   ├── cli.cppm                  # Primary module interface: export module cli;
│   ├── cli_types.cppm            # Module partition: export module cli:types;
│   ├── helpers.cppm              # Module partition: export module cli:helpers;
│   ├── args_parser.cppm          # Module partition: export module cli:parser;
│   ├── parsed_args.cppm          # Module partition: export module cli:args;
│   ├── args_parser.cpp           # Implementation unit: module cli;
│   └── parsed_args.cpp           # Implementation unit: module cli;
├── tests/
│   └── unit_test.cpp             # Automated C++23 test suite (import cli;)
└── example/
    └── main.cpp                  # Integration example and CLI harness (import cli;)
```

---

## 3. Flag Conventions: Short (`-`) and Long (`--`) Standards

Agents modifying parsing or formatting logic must strictly adhere to the following flag rules:

### 1. Dash Invariants
- **Short Flags**: Always prefixed with a single dash (`-`), e.g., `-v`, `-o`, `-c`, `-V`. Typically a single character.
- **Long Flags**: Always prefixed with a double dash (`--`), e.g., `--verbose`, `--output`, `--config`.
- **Rejection Rule**: CLI arguments starting with a single dash followed by multiple characters (e.g. `-verbose`) MUST NOT match long flags (`--verbose`) or short flags (`-v`). They must be reported as `unrecognized option` errors.

### 2. Schema Normalization
- Developers defining options may write them with or without leading dashes:
  - `.short_flag = "-v"` or `.short_flag = "v"`
  - `.long_flag = "--verbose"` or `.long_flag = "verbose"`
- Internal matching (`find_option`) normalizes schema entries so both forms match correctly.
- Help menus (`--help`) MUST always format options with canonical POSIX/GNU dashes: `-v, --verbose`.

### 3. Dual-Mode Retrieval
`ParsedArgs` must support both:
- **Option references**: `args.has(opt)` and `args.get(opt)` (recommended, eliminates string errors).
- **String queries**: `args.has("-v")`, `args.has("v")`, `args.has("--verbose")`, and `args.has("verbose")` must all resolve accurately.

---

## 4. Mandatory Workflow: The `./temp` API Drafting Strategy

Modifying an exported interface or header invalidates call sites and triggers rebuilds. **Never design or modify public APIs directly inside production headers or `.cppm` files.**

Follow this 3-step protocol:

### Step 1: Draft & "Verbally Test" in `./temp/`

1. Create a scratch file in `./temp/` (e.g. `./temp/api_draft.cpp` or `./temp/scratch.md`).
2. Write realistic caller-side code first, before implementing any backing logic:
   ```cpp
   // ./temp/api_v2_draft.cpp
   if (auto args = parser.parse_expected(argc, argv)) {
     auto count = args->get_int(count_opt).value_or(1);
   }
   ```
3. **Verbal Testing Rule**: Read the call site aloud. If explaining how the caller accomplishes their goal requires multi-step ceremony (allocating temporary containers, managing manual checks), redesign the interface.

### Step 2: Collapse Multi-Step Ceremonies into Intent-Driven APIs

- **Prohibited (Verbose, ceremonial):**
  ```cpp
  // Bad: Caller must manually configure state machines and validate pieces
  parser.add_option(Option("f", "file"));
  parser.set_option_required("file");
  auto res = parser.parse(argc, argv);
  if (!res.is_valid()) { ... }
  ```
- **Required (Ergonomic, declarative, composite):**
  ```cpp
  // Good: Single aggregate declaration or helper with clear intent
  const Option file_opt = param("-f, --file", "Target file").required();
  ```

### Step 3: Ergonomic Parameter and Return Rules

- **Frictionless Inputs**: Accept vocabulary views (`std::string_view`, `std::span`) or `std::initializer_list` instead of `const std::string&` or `const std::vector<T>&` so callers are not forced to allocate heap containers.
- **Composable Outputs**: Return `std::optional<T>` or `std::expected<T, E>`. Avoid throwing exceptions or returning sentinel values (`-1`, `nullptr`).
- **Sensible Defaults & Presets**: Provide standard presets in `namespace flags` (`flags::verbose()`, `flags::config()`, etc.) for the 90% common cases.

---

## 5. C++23 & C++ Modules Coding Rules (from `SKILL.md`)

When adding or refactoring C++ code, agents must strictly follow these rules:

### 1. File Type Conventions
- `.cppm`: Primary module interfaces (`export module cli;`) and partition interfaces (`export module cli:types;`).
- `.cpp`: Module implementation units (`module cli;`) and executables (`main.cpp`).
- `.hpp`: Legacy headers only; strictly contained within the Global Module Fragment (`module;`).

### 2. Module Interface Unit Structure
Always adhere to the canonical ordering in `.cppm` files:
```cpp
module; // 1. Global Module Fragment (only #includes & macros allowed here)
#include <expected>
#include <string_view>

export module cli; // 2. Module Declaration

// 3. Imports / Re-exports
export import :types; // module partitions (CMake 3.28+); import std; requires CMake 3.30+

// 4. Module Purview (Exported API)
export namespace Cli {
    struct Option { ... };
}
```

### 3. Stop Binary Module Interface (BMI) Recompilation Cascades
Do **not** place private implementation details or heavy headers in `.cppm` files if they are only needed by function bodies:
- If a helper or include is only used in function implementations, move it to the `.cpp` implementation unit (`module cli;`).
- This prevents modifications to internal logic from changing the `.pcm` hash and triggering full rebuilds across downstream consumer files.

### 4. No Anonymous Namespaces in Module Interfaces
- **Forbidden**: `namespace { void helper() {} }` inside `.cppm`.
- Functions in unnamed namespaces have internal linkage. Referencing them from exported inline functions or templates produces Clang `-Wsubobject-linkage` errors and ODR violations.
- **Fix**: Place internal helpers in the module purview *without* `export` (giving them **module linkage**), or put them in `.cpp` implementation units.

### 5. Macros Cannot Cross Module Boundaries
- You cannot `export #define`.
- Replace diagnostic/logging macros with `constexpr` functions using `std::source_location::current()` as a default parameter:
  ```cpp
  export void log_diag(std::string_view msg,
                       std::source_location loc = std::source_location::current());
  ```

### 6. Reachability vs. Visibility
- Returning a type from an exported function makes the type *reachable* to callers even if the struct itself was not marked `export`.
- Always explicitly `export` any struct, enum, or type alias that appears in public signatures.

### 7. Exporting `std::formatter`
- To support `std::print("{}\n", my_type)`, explicitly `export` the template specialization inside `namespace std`:
  ```cpp
  export template <>
  struct std::formatter<Cli::ValidationError> : std::formatter<std::string_view> {
      auto format(const Cli::ValidationError &err, std::format_context &ctx) const {
          // implementation
      }
  };
  ```

### 8. Preferred C++23 Idioms
- **Printing**: Use `<print>` (`std::print`, `std::println`) over `<iostream>`.
- **Error Handling**: Use `std::expected<T, E>` and `std::optional<T>`.
- **Views**: Use `std::string_view`, `std::span`, and `<ranges>`.
- **Object Parameters**: Use C++23 Deducing `this` (`void foo(this auto&& self)`) when chaining builders or deduplicating `const`/`&` overloads.

---

## 6. Toolchain & CMake Requirements

### Mandatory Environment Settings
- **Compiler**: Clang 18+ (`clang++` and `clang-scan-deps` must be installed).
- **Build System**: CMake 3.28+ with Ninja 1.11+ (for dynamic module scanning).
- **Standard Library**: `libc++` preferred.
- **Extensions**: `CMAKE_CXX_EXTENSIONS OFF` is mandatory:
  ```cmake
  set(CMAKE_CXX_STANDARD 23)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  ```

### Build Commands
```bash
# Configure Ninja build with Clang
cmake -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug

# Build library, example, and unit tests
cmake --build build

# Run the unit test suite
./build/unit_tests
ctest --test-dir build --output-on-failure

# Run the example binary
./build/example --help
```

---

## 7. Agent Action Protocol Checklist

Whenever assigned a task in this repository (bug fix, new feature, or module refactoring), follow this sequential checklist:

- [ ] **1. Inspect Call Sites**: Review `example/main.cpp` and `tests/unit_test.cpp` to understand the current behavior.
- [ ] **2. Prototype in `./temp/`**: Draft new signatures or call-site ergonomics in `./temp/` before editing production files.
- [ ] **3. Apply Module & Linkage Rules**:
  - Keep `.cppm` interfaces lean.
  - Implement function bodies in `.cpp` files.
  - Verify no anonymous namespaces exist in `.cppm`.
  - Ensure all signature types are explicitly exported.
- [ ] **4. Build & Run Unit Tests**:
  ```bash
  cmake --build build && ./build/unit_tests && ctest --test-dir build --output-on-failure
  ```
- [ ] **5. Test Real Invocations**: Execute `./build/example` with various combinations:
  - Positional arguments (`./build/example install package_name`)
  - Short and long flags (`-v`, `--output=dir`, `-o dir`)
  - Enforce short/long dash rules (verify `-verbose` is rejected)
  - Nested subcommands (`./build/example repo add <url>`)
  - Missing required arguments (verify error diagnostics)
  - Help text (`--help`, `subcommand --help`)
- [ ] **6. Sync Documentation**: If public APIs or CLI behaviors change, update `README.md` and keep this `AGENTS.md` in sync.
