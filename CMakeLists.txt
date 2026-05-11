cmake_minimum_required(VERSION 3.16)
project(conversion-analyzer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Locate LLVM and Clang via their installed CMake config packages.
# On Ubuntu/Debian these come from llvm-dev and libclang-<ver>-dev.
# On macOS they come from the llvm Homebrew formula.
# On Windows they come from the official LLVM installer or a source build.
find_package(LLVM REQUIRED CONFIG)
find_package(Clang REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")
message(STATUS "Using ClangConfig.cmake in: ${Clang_DIR}")

include_directories(SYSTEM ${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

add_executable(conversion-analyzer
    src/main.cpp
    src/ConversionVisitor.cpp
    src/ContextAnalyzer.cpp
    src/RiskScorer.cpp
    src/FixSuggester.cpp
)

target_compile_features(conversion-analyzer PRIVATE cxx_std_17)

target_include_directories(conversion-analyzer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Match LLVM's RTTI configuration, otherwise linking against the
# Clang libraries fails with undefined references to typeinfo symbols
# on builds where LLVM was compiled with -fno-rtti.
if(DEFINED LLVM_ENABLE_RTTI AND NOT LLVM_ENABLE_RTTI)
    if(MSVC)
        target_compile_options(conversion-analyzer PRIVATE /GR-)
    else()
        target_compile_options(conversion-analyzer PRIVATE -fno-rtti)
    endif()
endif()

target_link_libraries(conversion-analyzer
    PRIVATE
    clangTooling
    clangBasic
    clangASTMatchers
    clangAST
    clangFrontend
    clangSerialization
)
