# Unit Tests CMakeLists.txt
# Uses Unity framework for host-side unit testing

cmake_minimum_required(VERSION 3.16)

# === Coverage Option ===
option(COVERAGE "Enable code coverage" OFF)
if(COVERAGE)
    message(STATUS "Code coverage enabled")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fprofile-arcs -ftest-coverage")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage")
endif()

# Find source files
set(UNITY_DIR ${CMAKE_CURRENT_SOURCE_DIR}/unity)
set(UNITY_SRCS
    ${UNITY_DIR}/unity.c
)

# Unity library
add_library(unity STATIC ${UNITY_SRCS})
target_include_directories(unity PUBLIC ${UNITY_DIR})

# Include project headers
set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(LXA_SRC_DIR ${PROJECT_ROOT}/src/lxa)
set(ROM_SRC_DIR ${PROJECT_ROOT}/src/rom)
set(INCLUDE_DIR ${PROJECT_ROOT}/src/include)

# Windows hosts: the POSIX subset of src/lxa/win32
set(LXA_UNIT_LIBS)
if(WIN32)
    set(LXA_UNIT_LIBS lxa_win32)
endif()

# === Stub library for unit tests ===
# Provides stub implementations to avoid pulling in full emulator
add_library(test_stubs STATIC
    stubs.c
)
target_include_directories(test_stubs PUBLIC
    ${LXA_SRC_DIR}
    ${INCLUDE_DIR}
)

# === VFS Unit Tests ===
# Tests the host-side VFS layer (path resolution, case-insensitivity, etc.)
add_executable(test_vfs
    test_vfs.c
    ${LXA_SRC_DIR}/vfs.c
    ${LXA_SRC_DIR}/lxa_override.c
    ${LXA_SRC_DIR}/config.c
)
target_include_directories(test_vfs PRIVATE
    ${UNITY_DIR}
    ${LXA_SRC_DIR}
    ${INCLUDE_DIR}
)
target_link_libraries(test_vfs unity test_stubs ${LXA_UNIT_LIBS})
target_compile_definitions(test_vfs PRIVATE 
    UNIT_TESTING=1
    _GNU_SOURCE
)

# Register the test
add_test(NAME unit_vfs COMMAND test_vfs)

# === Config Unit Tests ===
add_executable(test_config
    test_config.c
    ${LXA_SRC_DIR}/config.c
    ${LXA_SRC_DIR}/vfs.c
    ${LXA_SRC_DIR}/lxa_override.c
)
target_include_directories(test_config PRIVATE
    ${UNITY_DIR}
    ${LXA_SRC_DIR}
    ${INCLUDE_DIR}
)
target_link_libraries(test_config unity test_stubs ${LXA_UNIT_LIBS})
target_compile_definitions(test_config PRIVATE 
    UNIT_TESTING=1
    _GNU_SOURCE
)

add_test(NAME unit_config COMMAND test_config)

# === Memory Access Unit Tests ===
# Tests memory read/write operations, byte ordering, and region boundaries
add_executable(test_memory
    test_memory.c
)
target_include_directories(test_memory PRIVATE
    ${UNITY_DIR}
    ${LXA_SRC_DIR}
    ${INCLUDE_DIR}
)
target_link_libraries(test_memory unity)
target_compile_definitions(test_memory PRIVATE 
    UNIT_TESTING=1
    _GNU_SOURCE
)

add_test(NAME unit_memory COMMAND test_memory)

# === Rootless Layout Unit Tests ===
add_executable(test_rootless_layout
    test_rootless_layout.c
    ${LXA_SRC_DIR}/rootless_layout.c
)
target_include_directories(test_rootless_layout PRIVATE
    ${UNITY_DIR}
    ${LXA_SRC_DIR}
    ${INCLUDE_DIR}
)
target_link_libraries(test_rootless_layout unity)
target_compile_definitions(test_rootless_layout PRIVATE
    UNIT_TESTING=1
    _GNU_SOURCE
)

add_test(NAME unit_rootless_layout COMMAND test_rootless_layout)

# === Logging Utility Unit Tests ===
add_executable(test_util
    test_util.c
    ${LXA_SRC_DIR}/util.c
)
target_include_directories(test_util PRIVATE
    ${UNITY_DIR}
    ${LXA_SRC_DIR}
    ${INCLUDE_DIR}
)
target_link_libraries(test_util unity pthread ${LXA_UNIT_LIBS})
target_compile_definitions(test_util PRIVATE
    UNIT_TESTING=1
    _GNU_SOURCE
)

add_test(NAME unit_util COMMAND test_util)

# === SDL Key Mapping Unit Tests ===
# Only the SDL headers are needed: the tables are plain switch statements.
set(LXA_UNIT_TARGETS test_vfs test_config test_memory test_rootless_layout test_util)
if(LXA_SDL2_INCLUDE_DIRS)
    add_executable(test_sdl_keys
        test_sdl_keys.c
        ${LXA_SRC_DIR}/sdl_keys.c
    )
    target_include_directories(test_sdl_keys PRIVATE
        ${UNITY_DIR}
        ${LXA_SRC_DIR}
        ${LXA_SDL2_INCLUDE_DIRS}
    )
    target_link_libraries(test_sdl_keys unity)
    target_compile_definitions(test_sdl_keys PRIVATE UNIT_TESTING=1 SDL2_FOUND SDL_MAIN_HANDLED)
    add_test(NAME unit_sdl_keys COMMAND test_sdl_keys)
    list(APPEND LXA_UNIT_TARGETS test_sdl_keys)
endif()

# === Custom target to run all unit tests ===
add_custom_target(test-unit
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    DEPENDS ${LXA_UNIT_TARGETS}
    COMMENT "Running unit tests..."
)

# === Coverage targets ===
if(COVERAGE)
    find_program(LCOV lcov)
    find_program(GENHTML genhtml)
    
    if(LCOV AND GENHTML)
        add_custom_target(coverage
            COMMENT "Generating coverage report..."
            COMMAND ${LCOV} --capture --directory . --output-file coverage.info
            COMMAND ${LCOV} --remove coverage.info '/usr/*' '*/unity/*' --output-file coverage.info
            COMMAND ${GENHTML} coverage.info --output-directory coverage_report
            COMMAND echo "Coverage report generated in coverage_report/index.html"
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        )
        
        add_custom_target(coverage-clean
            COMMENT "Cleaning coverage data..."
            COMMAND find . -name "*.gcda" -delete
            COMMAND find . -name "*.gcno" -delete
            COMMAND rm -rf coverage.info coverage_report
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        )
    else()
        message(WARNING "lcov or genhtml not found - coverage reporting disabled")
    endif()
endif()

# Enable testing
enable_testing()
