cmake_minimum_required(VERSION 3.24)

project(TraceNest
    VERSION 1.0.0
    DESCRIPTION "Windows file usage monitor"
    LANGUAGES CXX
)

option(TRACENEST_STATIC_RUNTIME "Link the MSVC runtime statically for easier redistribution." ON)

add_executable(TraceNest WIN32
    src/main.cpp
    src/core/StatisticsStore.cpp
    src/etw/EtwMonitor.cpp
    src/platform/ProcessInfo.cpp
    src/ui/MainWindow.cpp
)

target_include_directories(TraceNest
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(TraceNest PRIVATE cxx_std_20)

target_compile_definitions(TraceNest
    PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
)

target_compile_definitions(TraceNest PRIVATE TRACENEST_VERSION=L"1.0")
target_compile_definitions(TraceNest PRIVATE $<$<CONFIG:Debug>:TRACENEST_DEVELOPMENT_MODE=1>)

target_link_libraries(TraceNest
    PRIVATE
        advapi32
        user32
        gdi32
        tdh
)

if(MSVC)
    target_compile_options(TraceNest PRIVATE /W4 /permissive- /utf-8)
    target_link_options(TraceNest PRIVATE
        "$<$<CONFIG:Debug>:/MANIFESTUAC:level='asInvoker' uiAccess='false'>"
        "$<$<CONFIG:Release>:/MANIFESTUAC:level='requireAdministrator' uiAccess='false'>"
    )

    if(TRACENEST_STATIC_RUNTIME)
        set_property(TARGET TraceNest PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
        )
    endif()
endif()

install(TARGETS TraceNest
    RUNTIME DESTINATION .
)
