add_llvm_library(pallas_rv_core STATIC
    irspec/SpecMetadata.cpp
    instrumentation/Instrumentation.cpp
    instrumentation/AnnotationSites.cpp
    instrumentation/ContractCheck.cpp
    instrumentation/Expression.cpp
    instrumentation/Predicate.cpp
    instrumentation/RuntimeCalls.cpp
    passes/RuntimeVerificationPass.cpp
    LINK_COMPONENTS Core Passes Support TransformUtils
)

set_target_properties(pallas_rv_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_features(pallas_rv_core PUBLIC cxx_std_17)

target_include_directories(pallas_rv_core
    PUBLIC "${PROJECT_SOURCE_DIR}/include"
)
target_include_directories(pallas_rv_core SYSTEM
    PUBLIC ${LLVM_INCLUDE_DIRS}
)

separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND "${LLVM_DEFINITIONS}")
target_compile_definitions(pallas_rv_core PUBLIC ${LLVM_DEFINITIONS_LIST})
