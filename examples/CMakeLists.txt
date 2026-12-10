set(SPECTRAL_SOURCE_DIR "${PROJECT_SOURCE_DIR}/../spectral"
    CACHE PATH "Spectral repo"
)
set(SPECTRAL_BUILD_DIR "${SPECTRAL_SOURCE_DIR}/.build"
    CACHE PATH "Spectral build directory"
)

if(NOT EXISTS "${SPECTRAL_SOURCE_DIR}/CMakeLists.txt")
    message(STATUS "Demo disabled: set SPECTRAL_SOURCE_DIR to a Spectral repo")
    return()
endif()

set(DEMO_CLANG "\"${PALLAS_RV_CLANG}\"")
if(APPLE)
    execute_process(
        COMMAND xcrun --show-sdk-path
        OUTPUT_VARIABLE DEMO_SDK
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY
    )
    string(APPEND DEMO_CLANG " -isysroot \"${DEMO_SDK}\"")
endif()

add_custom_target(pallas_rv_demo_spectral
    COMMAND "${CMAKE_COMMAND}"
        -S "${SPECTRAL_SOURCE_DIR}"
        -B "${SPECTRAL_BUILD_DIR}"
        "-DLLVM_DIR=${LLVM_DIR}"
    COMMAND "${CMAKE_COMMAND}" --build "${SPECTRAL_BUILD_DIR}"
        --target pallasSpec2ir
    USES_TERMINAL
    VERBATIM
)

add_custom_target(demo
    COMMAND "${CMAKE_COMMAND}" -E env "SPECTRAL_CLANG=${DEMO_CLANG}"
        "${SPECTRAL_BUILD_DIR}/bin/pallasSpec2ir"
        "${CMAKE_CURRENT_SOURCE_DIR}/demo.c"
        -lib "${SPECTRAL_SOURCE_DIR}/res/spec_libs/c"
        -wDir "${CMAKE_CURRENT_BINARY_DIR}" -o demo.ll
    COMMAND "${PALLAS_RV_OPT}"
        -load-pass-plugin "$<TARGET_FILE:PallasRuntimeVerification>"
        -passes=pallas-rv -verify-each -S demo.ll -o traced.ll
    COMMAND "${PALLAS_RV_CLANG}" traced.ll
        "$<TARGET_FILE:pallas_rv_runtime>" -o pallas-rv-demo
    COMMAND "${CMAKE_CURRENT_BINARY_DIR}/pallas-rv-demo"
    DEPENDS PallasRuntimeVerification pallas_rv_runtime pallas_rv_demo_spectral
    BYPRODUCTS demo.ll traced.ll pallas-rv-demo
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    USES_TERMINAL
    VERBATIM
)
