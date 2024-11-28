# Unlike the standard way MicroPython user C modules are done, this doesn't add sources to the usermod
# target, because for ESP32 that doesn't link and somehow results in duplicate symbols for pretty much
# all functions added, see https://github.com/micropython/micropython/issues/16284.

list(APPEND MICROPY_SOURCE_LIB
    ${CMAKE_CURRENT_LIST_DIR}/tests/cmodule.c
    ${CMAKE_CURRENT_LIST_DIR}/tests/module.cpp
)

target_compile_definitions(usermod INTERFACE -DUPYWRAP_FULLTYPECHECK=0)
