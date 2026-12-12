# ShaderPrecompiler

This is an library / app that converts c-like language with [this macros and attributes](#shader-api) to glsl/gles shader, and minimizate it.

# Quick start

If you want use this project as app, download app from latest release. And Run it with [following arguments](#argument-api). E.g. `ShaderPrecompiler.exe -if water.c -of water.frag -ol GLSL -st FRAGMENT`

Or if you want to use this project as library, download the code from latest release or from latest tag. Or [using cmake](#Download-using-Cmake)

You can find examples in [ docs/examples ](docs/examples)

# Argument api
**You can get by `-h` argument**
```
Usage: ShaderPrecompiler [--help] [--version] [--no_fail] [--include_dir VAR]... [--no_minificate] --out_language VAR --shader_type VAR [--checker_type VAR] [[--input_file VAR]|[--code VAR]|[--std_cin]] [[--output_file VAR]|[--std_cout]]

Optional arguments:
  -h, --help                shows help message and exits
  -v, --version             prints version information and exits
  -nf, --no_fail
  -I, --include_dir         Add include search directory [may be repeated]
  -nomini, --no_minificate  Disable minificating shader
  -ol, --out_language       what shader language to use to output the result. One of GLSL, GLES [required]
  -st, --shader_type        what shader type. One of VERTEX, FRAGMENT [required]
  -ct, --checker_type       what checker are used: internal, SemanticVistor or external (from glslang). One of SEMANTIC, GLSLANG [nargs=0..1] [default: "GLSLANG"]
  -if, --input_file         Input by reading file
  -c, --code                Input by input arg
  -stdin, --std_cin         Input by std::cin
  -of, --output_file        Output by writing file
  -stdout, --std_cout       Output by std::cout
```
# Shader api
- `[[__minimazer_skip]]` to skip the minimization of this variable/function
- `[[__glsl_in]]` getting data into the shader
- `[[__glsl_out]]` transmitting data from the shader
- `[[__glsl_uniform]]` global variables
- `[[__glsl_layout_in(0)]]` getting data into the shader by location
- `void main()` main function
- `__LINE__` macro of current line number
- `__RANDOM_INT__` macro of random int, that calcs in precompiler
- `__RANDOM_FLOAT__` macro of random float, that calcs in precompiler

# Download using Cmake
```cmake
cmake_minimum_required (VERSION 3.21)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

PROJECT(myproject)

# fetch latest argparse
include(FetchContent)
FetchContent_Declare(
    ShaderPrecompiler
    GIT_REPOSITORY https://github.com/MaserPlay/ShaderPrecompiler.git
    GIT_TAG v0.2
)
FetchContent_MakeAvailable(ShaderPrecompiler)

add_executable(myproject main.cpp)
target_link_libraries(myproject ShaderPrecompiler::Core)
```
There are many cmake targets: 
- `ShaderPrecompiler::Core` Core lib
- `ShaderPrecompiler::Validator` Validator (glslang https://github.com/KhronosGroup/glslang) addon. This lib compilates if `INCLUDE_VALIDATOR` option is ON.

# Style Guide
- All header files should have `#pragma once` guards to prevent multiple inclusion.
- With few exceptions, place code in a namespace reflect module structure (e.g. `precompiler`, ... ).
- Use c++23 features
## Function using
- Raw `new` / `delete` usage is discouraged. Prefer smart pointers.
- You must use `constexpr`, not `#define`
## Includes
- Include headers in the following order: Related header, C system headers, C++ standard library headers, other libraries' headers, your project's headers.
- Do not use . or .. in paths in `#include`.
- Separate each non-empty group with one blank line.
## Naming style
- All classes must have `PascalCase` naming style
- All function names must be in `camelCase` and should preferably be verb-based (e.g. `createResource`, `loadTexture` ).
- All variables must have `camelCase` naming style
- All namespaces must have `snake_case` naming style
- Constants (constexpr variables) must have `UPPER_SNAKE_CASE` naming style
- Values in `enum class` must have `UPPER_SNAKE_CASE` naming style
## File locations and names
- Every header file does must have `.hpp` extension
- Every source file does must have `.cpp` extension