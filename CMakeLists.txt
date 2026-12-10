cmake_minimum_required(VERSION 3.20)
project(PallasRuntimeVerification LANGUAGES C CXX)

find_package(LLVM 17 REQUIRED CONFIG)
list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")
include(AddLLVM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_program(PALLAS_RV_OPT
    NAMES opt-17 opt
    HINTS "${LLVM_TOOLS_BINARY_DIR}"
    REQUIRED
)
find_program(PALLAS_RV_CLANG
    NAMES clang-17 clang
    HINTS "${LLVM_TOOLS_BINARY_DIR}"
    REQUIRED
)

add_subdirectory(lib)
add_subdirectory(plugins)
add_subdirectory(runtime)
add_subdirectory(test)
add_subdirectory(examples)
