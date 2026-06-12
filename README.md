# Implicit Conversion Hazard Analyzer

A Clang LibTooling-based static analyzer that finds implicit type
conversions in C and C++ source code and scores them by the **risk of the
context** in which they appear. Only conversions whose score crosses the
PRD-defined threshold are reported.

The full design lives in [`prd.txt`](prd.txt). This README only covers
how to build and run the tool.

## Layout

```
.
├── CMakeLists.txt
├── prd.txt
├── README.md
├── src/
│   ├── main.cpp
│   ├── ConversionVisitor.{h,cpp}    # AST walker, stage 1
│   ├── ContextAnalyzer.{h,cpp}      # parent-chain walk, stage 2
│   ├── RiskScorer.{h,cpp}           # scoring matrix,    stage 3
│   └── FixSuggester.{h,cpp}         # report + advice,   stage 4
└── test/
    ├── test_comparison_sign.c       # sign change in comparison      (MEDIUM)
    ├── test_loop_float_bound.cpp    # float→int in a loop bound      (HIGH)
    ├── test_array_sign.c            # sign change in array subscript (CRITICAL)
    ├── test_api_narrowing.c         # narrowing at an API boundary   (MEDIUM)
    ├── test_enum_switch.cpp         # enum→int in a switch           (MEDIUM)
    └── test_mixed.cpp               # several of the above at once
```

## Demo Video
['Watch the demo here'](https://drive.google.com/file/d/1NwGKuhF9lwgG3TX-YuyT2A98aZQqSmgG/view?usp=sharing)
## Dependencies

* CMake 3.16 or later.
* LLVM and Clang **14 or later** with their CMake config packages
  installed. On Debian/Ubuntu:

  ```bash
  sudo apt install llvm-dev libclang-dev clang
  ```

  On macOS:

  ```bash
  brew install llvm
  export LLVM_DIR="$(brew --prefix llvm)/lib/cmake/llvm"
  export Clang_DIR="$(brew --prefix llvm)/lib/cmake/clang"
  ```

  On Windows, install the official LLVM binary release or build LLVM
  from source so that `LLVMConfig.cmake` and `ClangConfig.cmake` are
  available, then point `-DLLVM_DIR=...` and `-DClang_DIR=...` at them.

## Build

```bash
cmake -S . -B build
cmake --build build --parallel
```

The resulting executable is `build/conversion-analyzer` (or
`build\Debug\conversion-analyzer.exe` on Windows MSVC builds).

## Run

The tool follows the standard LibTooling convention: tool arguments
first, then `--`, then compiler arguments.

```bash
./build/conversion-analyzer test/test_array_sign.c --
./build/conversion-analyzer test/test_loop_float_bound.cpp -- -std=c++17
./build/conversion-analyzer test/test_mixed.cpp -- -std=c++17
```

Each high-risk conversion is reported as a six-line block (risk label
with score, file:line:column, source→destination type, context label,
issue description, fix suggestion) separated by blank lines. The final
line is a summary in the form:

```
Summary: N implicit conversion(s) found, K high-risk.
```

where `N` is every implicit conversion in the four PRD categories
(narrowing, sign change, float→int, enum→int) and `K` is the number of
those that scored 5 or above.
