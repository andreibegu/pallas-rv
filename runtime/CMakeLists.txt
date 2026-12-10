add_library(pallas_rv_runtime STATIC src/runtime.c)

target_include_directories(pallas_rv_runtime
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
