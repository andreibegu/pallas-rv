configure_file(lit.site.cfg.py.in lit.site.cfg.py.configured @ONLY)
file(GENERATE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lit.site.cfg.py"
    INPUT "${CMAKE_CURRENT_BINARY_DIR}/lit.site.cfg.py.configured"
)

set(LIT_VENV_PATH "${CMAKE_CURRENT_BINARY_DIR}/litEnv")

add_custom_target(makeLitVenv
    COMMAND python3 -m venv "${LIT_VENV_PATH}"
    COMMAND "${LIT_VENV_PATH}/bin/python" -m pip install lit==18.1.8
    VERBATIM
)

add_custom_target(check
    COMMAND lit -v "${CMAKE_CURRENT_BINARY_DIR}"
    DEPENDS PallasRuntimeVerification pallas_rv_runtime
    USES_TERMINAL
    VERBATIM
)

add_custom_target(checkV
    COMMAND "${LIT_VENV_PATH}/bin/lit" -v "${CMAKE_CURRENT_BINARY_DIR}"
    DEPENDS PallasRuntimeVerification pallas_rv_runtime
    USES_TERMINAL
    VERBATIM
)
