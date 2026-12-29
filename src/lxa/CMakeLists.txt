# CMakeLists.txt for lxa host emulator (x86_64-linux)
# This builds the host process that runs on Linux

# Find required packages
find_package(Threads REQUIRED)
find_package(PNG REQUIRED)

# Find SDL2 for graphics support
find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(SDL2 sdl2)
endif()

# Windows: the SDL2 MinGW development package (-DSDL2_DIR=.../lib/cmake/SDL2)
if(NOT SDL2_FOUND)   # Windows, macOS without pkg-config
    find_package(SDL2 CONFIG)
    if(SDL2_FOUND)
        set(SDL2_LINK_LIBRARIES SDL2::SDL2)
    endif()
endif()

if(NOT SDL2_FOUND)
    message(WARNING "SDL2 not found. Graphics support will be disabled.")
    message(STATUS "Install SDL2: sudo apt install libsdl2-dev")
else()
    message(STATUS "Found SDL2: ${SDL2_VERSION}")
endif()

# Windows hosts: POSIX subset, force-included into the C sources
set(LXA_WIN32_LIBS)
if(WIN32)
    if(NOT MINGW)
        message(FATAL_ERROR "The Windows host build needs MinGW-w64 GCC")
    endif()
    add_library(lxa_win32 STATIC win32/lxa_win32.c)
    target_include_directories(lxa_win32 BEFORE PUBLIC
        $<$<COMPILE_LANGUAGE:C>:${CMAKE_CURRENT_SOURCE_DIR}/win32>)
    target_compile_options(lxa_win32 PUBLIC
        "$<$<COMPILE_LANGUAGE:C>:SHELL:-include lxa_win32.h>")
    target_compile_definitions(lxa_win32 PUBLIC
        _FILE_OFFSET_BITS=64 __USE_MINGW_ANSI_STDIO=1 SDL_MAIN_HANDLED)
    target_link_libraries(lxa_win32 PUBLIC winmm)
    # Linux gives the main thread 8 MB; the path buffers here need them
    target_link_options(lxa_win32 INTERFACE -Wl,--stack,8388608)
    set_target_properties(lxa_win32 PROPERTIES POSITION_INDEPENDENT_CODE ON)
    set(LXA_WIN32_LIBS lxa_win32)
endif()

# Find readline library manually (Windows uses its own minimal readline())
if(NOT WIN32)
find_library(READLINE_LIBRARY readline
    PATHS /usr/lib /usr/local/lib /usr/lib64
)
find_path(READLINE_INCLUDE_DIR readline/readline.h
    PATHS /usr/include /usr/local/include
)

if(NOT READLINE_LIBRARY)
    message(FATAL_ERROR "readline library not found. Please install readline development package.")
endif()
else()
    set(READLINE_LIBRARY)
    set(READLINE_INCLUDE_DIR)
endif()

# Core source files (shared between library and executable)
set(LXA_CORE_SOURCES
    lxa.c
    lxa_custom.c
    lxa_audio.c
    lxa_cia.c
    lxa_dos_host.c
    amiga_ieee.c
    lxa_dispatch.c
    lxa_events.c
    m68kcpu.c
    m68kdasm.c
    m68kops.c
    softfloat.c
    util.c
    vfs.c
    config.c
    display.c
    rootless_layout.c
    sdl_keys.c
    lxa_copper.c
    lxa_profile.c
    lxa_vclock.c
    lxa_coverage.c
    lxa_relay.c
    lxa_override.c
    lxa_unimpl.c
    lxa_missing.c
    lxa_rtg.c
    lxa_gfxhost.c
)

# Common compile options
set(LXA_COMPILE_OPTIONS
    -Wall
    -Werror
    -g
    -O2
    -Wno-format-truncation
    -Wno-format-overflow
    -Wno-return-type
)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    list(APPEND LXA_COMPILE_OPTIONS -Wno-stringop-truncation)
endif()

# Phase 202: host code coverage (gcov).  `cmake -DLXA_COVERAGE=ON` then
# `make coverage` (see tools/coverage_report.py).
option(LXA_COVERAGE "Instrument host code with gcov" OFF)
set(LXA_COVERAGE_LINK_OPTIONS)
if(LXA_COVERAGE)
    message(STATUS "LXA_COVERAGE enabled: host code built with --coverage")
    list(APPEND LXA_COMPILE_OPTIONS --coverage -O0)
    set(LXA_COVERAGE_LINK_OPTIONS --coverage)
endif()

# Phase 126: Optional profiling build
option(PROFILE_BUILD "Enable per-ROM-function profiling instrumentation" OFF)
if(PROFILE_BUILD)
    message(STATUS "PROFILE_BUILD enabled: adding profiling flags")
    list(APPEND LXA_COMPILE_OPTIONS -fno-omit-frame-pointer)
    list(APPEND LXA_COMPILE_DEFINITIONS PROFILE_BUILD)
endif()

# Common compile definitions
set(LXA_COMPILE_DEFINITIONS
    LXA_VERSION=\"${PROJECT_VERSION}\"
    LXA_DATA_DIR=\"${LXA_DATA_DIR}\"
    LXA_DEFAULT_PREFIX=\"${LXA_DEFAULT_PREFIX}\"
)

if(SDL2_FOUND)
    list(APPEND LXA_COMPILE_DEFINITIONS SDL2_FOUND)
    # for tests/drivers (hostwindow_gtest)
    set(LXA_SDL2_INCLUDE_DIRS "${SDL2_INCLUDE_DIRS}" CACHE INTERNAL "SDL2 headers used by liblxa")
endif()

set(LXA_SDL_LINK_LIBS)
if(SDL2_FOUND)
    # SDL2_LINK_LIBRARIES carries the -L<dir> from pkg-config; plain
    # SDL2_LIBRARIES would let the linker pick a wrong-arch copy from
    # /usr/local/lib on Apple Silicon.
    if(SDL2_LINK_LIBRARIES)
        list(APPEND LXA_SDL_LINK_LIBS ${SDL2_LINK_LIBRARIES})
    else()
        list(APPEND LXA_SDL_LINK_LIBS ${SDL2_LIBRARIES})
    endif()
endif()

find_library(SDL2_MIXER_LIBRARY SDL2_mixer)
if(SDL2_MIXER_LIBRARY)
    list(APPEND LXA_SDL_LINK_LIBS ${SDL2_MIXER_LIBRARY})
endif()

# === liblxa static library ===
# This is used by test drivers to control the emulator programmatically
add_library(liblxa STATIC
    ${LXA_CORE_SOURCES}
    lxa_api.c
    lxa_rdd.c
)

target_include_directories(liblxa PUBLIC
    ${CMAKE_SOURCE_DIR}/src/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(READLINE_INCLUDE_DIR)
    target_include_directories(liblxa PRIVATE ${READLINE_INCLUDE_DIR})
endif()

if(SDL2_FOUND)
    target_include_directories(liblxa PRIVATE ${SDL2_INCLUDE_DIRS})
endif()

target_compile_options(liblxa PRIVATE ${LXA_COMPILE_OPTIONS})
target_compile_definitions(liblxa PRIVATE ${LXA_COMPILE_DEFINITIONS} LXA_LIBRARY_BUILD)

target_link_libraries(liblxa PUBLIC
    ${LXA_WIN32_LIBS}
    Threads::Threads
    PNG::PNG
    ${READLINE_LIBRARY}
    m
)
if(LXA_COVERAGE_LINK_OPTIONS)
    target_link_options(liblxa PUBLIC ${LXA_COVERAGE_LINK_OPTIONS})
endif()

if(LXA_SDL_LINK_LIBS)
    target_link_libraries(liblxa PUBLIC ${LXA_SDL_LINK_LIBS})
endif()

set_target_properties(liblxa PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${HOST_BINARY_DIR}/lib
    OUTPUT_NAME lxa
)

# === liblxa.so (Phase 212) ===
# Shared build of liblxa for the Python bindings (tools/rdd/pylxa.py).
add_library(liblxa_shared SHARED
    ${LXA_CORE_SOURCES}
    lxa_api.c
    lxa_rdd.c
)
target_include_directories(liblxa_shared PUBLIC
    ${CMAKE_SOURCE_DIR}/src/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)
if(READLINE_INCLUDE_DIR)
    target_include_directories(liblxa_shared PRIVATE ${READLINE_INCLUDE_DIR})
endif()
if(SDL2_FOUND)
    target_include_directories(liblxa_shared PRIVATE ${SDL2_INCLUDE_DIRS})
endif()
target_compile_options(liblxa_shared PRIVATE ${LXA_COMPILE_OPTIONS})
target_compile_definitions(liblxa_shared PRIVATE ${LXA_COMPILE_DEFINITIONS} LXA_LIBRARY_BUILD)
target_link_libraries(liblxa_shared PUBLIC ${LXA_WIN32_LIBS} Threads::Threads PNG::PNG ${READLINE_LIBRARY} m)
if(LXA_SDL_LINK_LIBS)
    target_link_libraries(liblxa_shared PUBLIC ${LXA_SDL_LINK_LIBS})
endif()
if(LXA_COVERAGE_LINK_OPTIONS)
    target_link_options(liblxa_shared PUBLIC ${LXA_COVERAGE_LINK_OPTIONS})
endif()
set_target_properties(liblxa_shared PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${HOST_BINARY_DIR}/lib
    RUNTIME_OUTPUT_DIRECTORY ${HOST_BINARY_DIR}/lib   # liblxa.dll on Windows
    OUTPUT_NAME lxa
    POSITION_INDEPENDENT_CODE ON
)

# === lxa executable ===
add_executable(lxa ${LXA_CORE_SOURCES})

target_include_directories(lxa PRIVATE
    ${CMAKE_SOURCE_DIR}/src/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(READLINE_INCLUDE_DIR)
    target_include_directories(lxa PRIVATE ${READLINE_INCLUDE_DIR})
endif()

if(SDL2_FOUND)
    target_include_directories(lxa PRIVATE ${SDL2_INCLUDE_DIRS})
endif()

target_compile_options(lxa PRIVATE ${LXA_COMPILE_OPTIONS})
target_compile_definitions(lxa PRIVATE ${LXA_COMPILE_DEFINITIONS})

target_link_libraries(lxa PRIVATE
    ${LXA_WIN32_LIBS}
    Threads::Threads
    PNG::PNG
    ${READLINE_LIBRARY}
    m
)

if(LXA_SDL_LINK_LIBS)
    target_link_libraries(lxa PRIVATE ${LXA_SDL_LINK_LIBS})
endif()
if(LXA_COVERAGE_LINK_OPTIONS)
    target_link_options(lxa PRIVATE ${LXA_COVERAGE_LINK_OPTIONS})
endif()

set_target_properties(lxa PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${HOST_BINARY_DIR}/bin
)

# === lxa-image: list and extract Amiga disk images (Phase 262) ===
add_executable(lxa-image lxa_image_tool.c lxa_image.c)
target_compile_options(lxa-image PRIVATE ${LXA_COMPILE_OPTIONS})
target_link_libraries(lxa-image PRIVATE ${LXA_WIN32_LIBS})
set_target_properties(lxa-image PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${HOST_BINARY_DIR}/bin
)

# Installation
install(TARGETS lxa lxa-image
    RUNTIME DESTINATION bin
)

install(TARGETS liblxa
    ARCHIVE DESTINATION lib
)

install(FILES lxa_api.h
    DESTINATION include
)
