cmake_minimum_required (VERSION 3.21)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project (ShaderPrecompiler VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_TESTS "Build tests" OFF)
option(BUILD_APP "Build APP" ON)
option(INCLUDE_VALIDATOR "Include validator" ON)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin/${CMAKE_BUILD_TYPE})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib/${CMAKE_BUILD_TYPE})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/arc/${CMAKE_BUILD_TYPE})

include(FetchContent)

FetchContent_Declare(
	argparse
	GIT_REPOSITORY	https://github.com/p-ranav/argparse.git
	GIT_TAG 	3eda91b2e1ce7d569f84ba295507c4cd8fd96910 #tag/3.2
)
FetchContent_MakeAvailable(argparse)

FetchContent_Declare(
	fmt
	GIT_REPOSITORY	https://github.com/fmtlib/fmt.git
	GIT_TAG 	407c905e45ad75fc29bf0f9bb7c5c2fd3475976f #tag/12.1.0
)
FetchContent_MakeAvailable(fmt)

FetchContent_Declare(
	magic_enum
	GIT_REPOSITORY	https://github.com/Neargye/magic_enum.git
	GIT_TAG 	8b69251a96d755dc9364fdf31c0f4056efdad365 #tag/v0.10.0
)
FetchContent_MakeAvailable(magic_enum)

if(INCLUDE_VALIDATOR)
	set(ENABLE_SPIRV OFF)
	set(ENABLE_OPT OFF)
	FetchContent_Declare(
		glsllang
		GIT_REPOSITORY	https://github.com/KhronosGroup/glslang.git
		GIT_TAG 	d1af4663be4afac702c852479b233a93272165b9 #tag/16.7.0
	)
	FetchContent_MakeAvailable(glsllang)
endif(INCLUDE_VALIDATOR)

add_library(${PROJECT_NAME}Core STATIC
     
    "src/precompiler.cpp"
 "src/utils/string_utils.cpp" "src/lexer.cpp" "src/ast.cpp" "src/minimazer.cpp" "src/messages.cpp" "src/diagnostic_reporters.cpp" "src/semantic.cpp" "src/glsl.cpp" "src/gles.cpp" )

add_library(${PROJECT_NAME}::Core ALIAS ${PROJECT_NAME}Core)

if(INCLUDE_VALIDATOR)
	add_library(${PROJECT_NAME}Validator STATIC "src/validator.cpp")
	add_library(${PROJECT_NAME}::Validator ALIAS ${PROJECT_NAME}Validator)
endif(INCLUDE_VALIDATOR)

target_include_directories(${PROJECT_NAME}Core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/ShaderPrecompiler>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)

if (BUILD_APP)
	add_executable(${PROJECT_NAME} "src/main.cpp")
endif(BUILD_APP)

target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/ShaderPrecompiler>
)
if (INCLUDE_VALIDATOR)
	target_include_directories(${PROJECT_NAME}Validator PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/ShaderPrecompiler>
	)
endif(INCLUDE_VALIDATOR)

target_compile_definitions(${PROJECT_NAME} PUBLIC
    APPVERSION="${PROJECT_VERSION}"
    APPNAME="${PROJECT_NAME}"
    APPAUTHOR="MaserPlay"
    SHADER_PRECOMPILER_WITH_VALIDATOR=$<BOOL:${INCLUDE_VALIDATOR}>
)
target_link_libraries(${PROJECT_NAME}Core PUBLIC fmt::fmt magic_enum::magic_enum)
if (BUILD_APP)
	target_link_libraries(${PROJECT_NAME} PUBLIC argparse ${PROJECT_NAME}::Core)
	if (INCLUDE_VALIDATOR)
		target_link_libraries(${PROJECT_NAME} PUBLIC ${PROJECT_NAME}::Validator)
	endif(INCLUDE_VALIDATOR)
endif(BUILD_APP)

if (INCLUDE_VALIDATOR)
	target_link_libraries(${PROJECT_NAME}Validator PUBLIC ${PROJECT_NAME}::Core glslang::glslang glslang::glslang-default-resource-limits)
endif(INCLUDE_VALIDATOR)

if (BUILD_TESTS)
    add_subdirectory(tests)
endif()