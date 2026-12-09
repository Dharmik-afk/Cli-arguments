---
name: cpp23-clang-modules
description: Guidelines, non-obvious nuances, and ergonomic API design workflows for C++23 projects using Clang, CMake, Ninja, and C++ Modules.
---

# C++23 + Clang + CMake + Ninja (Modules) Skill

Use this guide whenever designing, configuring, writing, or debugging C++23 code that relies on C++ Modules, Clang, CMake, and the Ninja build system.

## 1. Toolchain Requirements
C++ Modules require strict minimum versions to support dynamic dependency scanning:
- **CMake:** `3.28+` (for native `FILE_SET CXX_MODULES` support; `3.30+` for `import std`).
- **Ninja:** `1.11+` (required for `dyndep` C++ module scanning).
- **Clang:** `18+` recommended (`clang++` and **`clang-scan-deps`** must both be installed and in the same `PATH`).
- **Standard Library:** `libc++` is strongly preferred with Clang when using modern C++23 features and modules.

## 2. File & Directory Conventions
- **`.cppm`**: Primary module interface units (`export module foo;`) and module partition interfaces (`export module foo:part;`).
- **`.cpp`**: Module implementation units (`module foo;`) and non-module source files (e.g., `main.cpp`).
- **`.h` / `.hpp`**: Legacy headers only (to be included exclusively in the Global Module Fragment).
- **`./temp/`**: Untracked scratch directory (must be in `.gitignore`) used for iterative API drafting and call-site ergonomic testing before modifying `.cppm` interfaces.

```text
project/
├── .gitignore            # Must include /temp/ and /build/
├── CMakeLists.txt
├── CMakePresets.json
├── temp/                 # Untracked API design & call-site scratchpad
└── src/
    ├── main.cpp
    ├── io.cppm           # Module interface
    └── io_impl.cpp       # Module implementation
```

## 3. Iterative Public API Design Strategy (`./temp` Workflow)
Modifying an `export module` interface invalidates its Binary Module Interface (`.pcm`) and triggers downstream recompilation cascades. Never design or iterate on public APIs directly inside production `.cppm` files.

### Step 1: Draft & "Verbally Test" in `./temp`
Before touching `src/`, create scratch files in `./temp/` (e.g., `./temp/api_draft.cpp` or `./temp/design_notes.md`) to test the API from the **caller's perspective first**:
1. Write out realistic call-site code before writing any implementation.
2. Read the call site aloud ("verbal testing"): if explaining what the caller has to do takes multiple steps of ceremony, redesign the signature.
3. Iterate on function names, parameter types, and return types in `./temp/` until the call site reads like plain intent.

### Step 2: Collapse Multi-Step Ceremonies into Intent-Driven Functions
Eliminate stateful setup/teardown boilerplate (`open` -> `allocate` -> `read` -> `close`) from the public API unless low-level streaming is explicitly required.
- **Avoid (Verbose, stateful, error-prone):**
  ```cpp
  // Caller forced to manage lifecycle, buffers, and multi-step error checks
  io::File f;
  if (auto err = f.open(path); err) { return std::unexpected(err); }
  std::vector<char> buf(f.size());
  if (auto err = f.read(buf); err) { return std::unexpected(err); }
  f.close();
  ```
- **Prefer (Ergonomic, single-expression, C++23 `std::expected`):**
  ```cpp
  // Single call handles RAII open/read/close internally and returns value or error
  auto data = io::read_file(path); // returns std::expected<std::string, io::Error>
  if (!data) {
      std::println(stderr, "Read failed: {}", data.error());
      return;
  }
  ```

### Step 3: Ergonomic Parameter & Return Rules
- **Frictionless Inputs:** Accept vocabulary views (`std::string_view`, `std::span<const std::byte>`, `const std::filesystem::path&`) so callers never have to construct temporary containers just to call your function.
- **Composable Outputs:** Return `std::expected<T, E>` so callers can chain operations cleanly using monadic operations (`.transform()`, `.and_then()`, `.or_else()`).
- **Sensible Defaults:** Provide high-level convenience functions for the 90% use case (e.g., `read_file(path)`), and only expose low-level configurability via an optional options struct with default member initializers (e.g., `read_file(path, {.max_bytes = 4096})`).

## 4. CMake Configuration Rules
Always enforce standard compliance and disable compiler extensions—Clang's module scanner requires `CMAKE_CXX_EXTENSIONS OFF` to function reliably.

```cmake
cmake_minimum_required(VERSION 3.28)
project(modern_cpp23 LANGUAGES CXX)

# Mandatory for Clang C++ Modules
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(core_io)
target_sources(core_io
  PUBLIC
    FILE_SET CXX_MODULES FILES
      src/io.cppm
  PRIVATE
    src/io_impl.cpp
)

add_executable(app src/main.cpp)
target_link_libraries(app PRIVATE core_io)
```

## 5. Writing C++ Modules Correctly

### Structure of a Module File (`.cppm`)
Always follow the strict ordering: **Global Module Fragment -> Module Declaration -> Imports -> Exports**.

```cpp
module; // 1. Global Module Fragment (ONLY #includes and preprocessor macros go here)
#include <expected>
#include <filesystem>
#include <string>

export module io; // 2. Module Declaration

import other_module; // 3. Module Imports

// 4. Module Purview (Your exported API)
export namespace io {
    enum class Error { not_found, permission_denied, read_failure };

    [[nodiscard]] auto read_file(const std::filesystem::path& path)
        -> std::expected<std::string, Error>;
}
```

### Non-Obvious Module & C++23 Nuances
1. **Stop BMI Recompilation Cascades with `.cpp` Implementation Units:** If a dependency is only needed by function *bodies* and not the exported function *signatures*, do not `import` or `#include` it in `.cppm`. Put it in the `module foo;` implementation file (`.cpp`) so changes to that dependency never rebuild downstream `.pcm` files.
2. **Macros Cannot Cross Module Boundaries:** You cannot `export #define`. Replace legacy diagnostic/logging macros (`LOG_ERR("msg")`) with `constexpr` functions using `std::source_location::current()` as a default parameter:
   ```cpp
   export void log_error(std::string_view msg,
                         std::source_location loc = std::source_location::current());
   ```
3. **Reachability vs. Visibility (`export`):** Exporting a function whose return type is `auto` makes the underlying return type *reachable* to callers even if the struct itself wasn't marked `export`. Always explicitly `export` any type that appears in a public signature.
4. **Never Use Anonymous Namespaces in `.cppm` Files:** Functions or types inside an `unnamed namespace` have internal linkage. If an `export` inline function or template references an internal-linkage helper in a `.cppm` file, Clang will reject it (`-Wsubobject-linkage` / ODR violation). Keep module-private helpers in the module purview *without* `export` (this gives them **module linkage**), or move them to a `.cpp` implementation file.
5. **Exporting `std::formatter` Specializations:** To make custom module types work with `std::print("{}" , my_val)`, you must explicitly `export` the specialization inside `namespace std`:
   ```cpp
   export template <>
   struct std::formatter<io::Error> : std::formatter<std::string_view> {
       auto format(io::Error e, std::format_context& ctx) const {
           // format implementation
       }
   };
   ```
6. **Global Module Fragment (`module;`) Bloat:** Including heavy standard headers (`<vector>`, `<filesystem>`, `<format>`) in the Global Module Fragment of dozens of `.cppm` files causes Clang to re-parse and serialize those ASTs into every `.pcm`. Keep `.cppm` includes minimal, or upgrade to CMake `3.30+` with `import std;` when using `libc++`.

## 6. C++23 Idioms & Best Practices
- **Output:** Use `<print>` (`std::print`, `std::println`) instead of `<iostream>`.
- **Error Handling:** Use `std::expected<T, E>` instead of exceptions or raw error codes.
- **Containers & Views:** Use `std::span`, `std::string_view`, and `<ranges>` pipelines (`std::views::filter`, `std::views::transform`, `std::ranges::to<std::vector>()`).
- **OOP / CRTP:** Use **Deducing `this`** (explicit object parameters, e.g., `void foo(this auto&& self)`) instead of CRTP or duplicate `const`/`&`/`&&` overloads.

## 7. Build & Troubleshooting Quick Reference
```bash
# Configure with Ninja and Clang
cmake -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug

# Build & Run
cmake --build build && ./build/app
```

- **`CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS-NOTFOUND`:** Ensure `clang-scan-deps` is installed (`clang-tools` package on Linux) and matches your `clang++` major version.
- **Do not mix PCH and Modules:** Avoid `target_precompile_headers()` on targets using `CXX_MODULES`, as precompiled headers conflict with Clang BMI flags.
- **`clangd` False Positives:** `clangd` requires `.pcm` files to exist on disk to resolve `import` statements. Always run one Ninja build (`cmake --build build`) after adding or changing a module interface so `clangd` picks up the updated BMI.