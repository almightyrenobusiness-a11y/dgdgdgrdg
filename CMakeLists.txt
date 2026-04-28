cmake_minimum_required(VERSION 3.16)
project(InfernoZ LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Release)

if(NOT WIN32)
    message(FATAL_ERROR "InfernoZ is Windows-only.")
endif()

# ---- Per-build polymorphism: random output name + random device name ----
# Polymorph.py writes Polymorph.cmake before each build with values like:
#   set(POLY_OUTPUT_NAME "audiosrv_helper")
#   set(POLY_DEVICE_NAME "\\\\.\\inx_4f2a")
#   set(POLY_IOCTL_BASE "0x800")
if(EXISTS "${CMAKE_SOURCE_DIR}/Polymorph.cmake")
    include("${CMAKE_SOURCE_DIR}/Polymorph.cmake")
else()
    set(POLY_OUTPUT_NAME "audiosrv_helper")
endif()

# ---- ImGui ----
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/third_party/imgui")
if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
    message(FATAL_ERROR "ImGui missing. build.bat auto-clones it; run that instead.")
endif()
set(IMGUI_SRC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)

# ---- Cheat sources ----
set(INX_SRC
    main.cpp Memory.cpp DynApi.cpp Syscalls.cpp HWID.cpp
    Overlay.cpp ESP.cpp Aimbot.cpp Humanizer.cpp Visibility.cpp
    Spectator.cpp Recoil.cpp Misc.cpp Menu.cpp SigScan.cpp
)

add_executable(InfernoZ WIN32 ${INX_SRC} ${IMGUI_SRC})

target_include_directories(InfernoZ PRIVATE
    ${CMAKE_SOURCE_DIR} ${IMGUI_DIR} ${IMGUI_DIR}/backends
)

target_link_libraries(InfernoZ PRIVATE
    d3d11 dwmapi bcrypt ntdll user32 gdi32 shell32 advapi32 psapi
)

if(MSVC)
    # Aggressive optimization + stealth flags
    target_compile_options(InfernoZ PRIVATE
        /W3 /permissive- /utf-8
        /GL          # Whole-program optimization
        /GS-         # Disable buffer security cookie (smaller, less recognizable signature)
        /Gs9999999   # Disable stack probes
        /Gy          # Function-level linking (each func separate, helps MERGE)
        /GR-         # No RTTI
    )
    target_link_options(InfernoZ PRIVATE
        /LTCG                  # Link-time code gen (paired with /GL)
        /OPT:REF /OPT:ICF      # Strip unused code, fold identical funcs
        /MERGE:.rdata=.text    # Merge readonly data into code section
        /MERGE:.pdata=.text    # Merge exception data into code section
        /SECTION:.text,RWE     # Make .text writable (helps with self-modify)
        /DEBUG:NONE            # No PDB → no symbol leak
        /NOCOFFGRPINFO         # Strip COMDAT info
        /EMITPOGOPHASEINFO:NO
    )
    target_compile_definitions(InfernoZ PRIVATE
        UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
        _CRT_SECURE_NO_WARNINGS
        $<$<BOOL:${POLY_DEVICE_NAME}>:INFERNO_DEVICE_NAME="${POLY_DEVICE_NAME}">
        $<$<BOOL:${POLY_IOCTL_BASE}>:INFERNO_IOCTL_BASE=${POLY_IOCTL_BASE}>
    )
endif()

set_target_properties(InfernoZ PROPERTIES
    OUTPUT_NAME "${POLY_OUTPUT_NAME}"
)

# ---- Standalone offset dumper ----
add_executable(Dumper Dumper/dumper_main.cpp Dumper/PatternScan.cpp)
target_include_directories(Dumper PRIVATE ${CMAKE_SOURCE_DIR} Dumper)
target_link_libraries(Dumper PRIVATE psapi)
if(MSVC)
    target_compile_definitions(Dumper PRIVATE
        UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
    target_link_options(Dumper PRIVATE /DEBUG:NONE)
endif()
