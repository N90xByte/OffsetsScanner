cmake_minimum_required(VERSION 3.20)
project(OffScanner CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(OffScanner SHARED
    src/dllmain.cpp
    src/scanner.cpp
    src/memory.cpp
    src/output.cpp
    src/pointer_scan.cpp
    src/pattern.cpp
    src/veh_trap.cpp
    src/calibration.cpp
    src/hot_tracker.cpp
    src/ce_engine.cpp
)

target_compile_definitions(OffScanner PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _CRT_SECURE_NO_WARNINGS
    UNICODE
    _UNICODE
)

target_compile_options(OffScanner PRIVATE
    /W4 /WX
    /permissive-
    /guard:cf
    /GS
)

target_link_libraries(OffScanner PRIVATE
    psapi
    dbghelp
    shell32
    user32
    ntdll
)

set_target_properties(OffScanner PROPERTIES
    PREFIX ""
    OUTPUT_NAME "OffScanner"
)

add_custom_command(TARGET OffScanner POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:OffScanner>
        $<TARGET_FILE_DIR:OffScanner>/OffScanner.asi
)