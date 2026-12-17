cmake_minimum_required(VERSION 3.21)
project(ww_portmaster VERSION 0.2.3 LANGUAGES C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
option(WW_HOST_TOOLS_ONLY "Build disc checker/parser tests without the ARM runtime, SDL or GLES" OFF)
option(WW_BUILD_TESTS "Build synthetic no-game-data tests" ON)
option(WW_STATIC_CXX "Link the compiler C++/GCC runtimes statically (not libc or GPU/SDL)" ON)
option(WW_SANITIZERS "ASan/UBSan for host-tool tests" OFF)
set(WW_SYSTEM_ZSTD ON CACHE BOOL "Use the build sysroot's static zstd decoder")
set(STARLET_TESTS OFF CACHE BOOL "" FORCE)
set(STARLET_REPLAY OFF CACHE BOOL "" FORCE)
set(STARLET_DSP_REPLAY OFF CACHE BOOL "" FORCE)
set(GC_RECOMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/gekko" CACHE PATH "Vendored Gekko")
set(GC_STARLET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/starlet" CACHE PATH "Vendored Starlet")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-ffp-contract=off>)
endif()
if(WW_SANITIZERS)
    if(NOT WW_HOST_TOOLS_ONLY)
        message(FATAL_ERROR "WW_SANITIZERS is for WW_HOST_TOOLS_ONLY builds")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

if(WW_HOST_TOOLS_ONLY)
    set(STARLET_GLES OFF CACHE BOOL "" FORCE)
    set(STARLET_HOST OFF CACHE BOOL "" FORCE)
    add_subdirectory("${GC_STARLET_DIR}" starlet EXCLUDE_FROM_ALL)
else()
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$" OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "The game target needs 64-bit AArch64 Linux. Use docker/Dockerfile or WW_HOST_TOOLS_ONLY=ON on x86.")
    endif()
    set(GC_TESTS OFF CACHE BOOL "" FORCE)
    set(GC_BUILD_RECOMPILER OFF CACHE BOOL "" FORCE)
    set(GC_BACKEND ON CACHE BOOL "" FORCE)
    set(GC_FRONTEND ON CACHE BOOL "" FORCE)
    set(STARLET_GLES ON CACHE BOOL "" FORCE)
    set(STARLET_HOST ON CACHE BOOL "" FORCE)
    # No overlay submodule in r1; native controls and the PortMaster exit chord remain.
    set(SPO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/overlay-disabled-r1" CACHE PATH "" FORCE)
    add_subdirectory("${GC_RECOMP_DIR}" gekko EXCLUDE_FROM_ALL)
    # Regenerate the cache identity even when a developer edits code and only runs --build.
    file(GLOB_RECURSE WW_ID_INPUTS CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*"
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/gekko/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/vendor/gekko/*.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/gekko/*.h" "${CMAKE_CURRENT_SOURCE_DIR}/vendor/gekko/*.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/gekko/*.S" "${CMAKE_CURRENT_SOURCE_DIR}/vendor/gekko/*.cmake"
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/starlet/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/vendor/starlet/*.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/starlet/*.h" "${CMAKE_CURRENT_SOURCE_DIR}/vendor/starlet/*.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/vendor/starlet/*.cmake")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${WW_ID_INPUTS}
        "${CMAKE_CURRENT_SOURCE_DIR}/dependencies.json" "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_id.py")
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_id.py" "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE WW_SOURCE_HASH OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    string(SHA256 WW_BUILD_HASH "${WW_SOURCE_HASH};${CMAKE_CXX_COMPILER_ID};${CMAKE_CXX_COMPILER_VERSION};${CMAKE_BUILD_TYPE};${CMAKE_CXX_FLAGS};${WW_STATIC_CXX}")
    string(SUBSTRING "${WW_BUILD_HASH}" 0 24 WW_BUILD_ID)
    configure_file(src/ww_build.hpp.in generated/ww_build.hpp @ONLY)
    file(WRITE "${CMAKE_BINARY_DIR}/BUILD-ID.txt" "${WW_BUILD_ID}\n")
    add_executable(ww-port src/main.cpp src/probe.cpp src/controller_mapping.cpp src/controller_sdl.cpp)
    target_include_directories(ww-port PRIVATE "${CMAKE_BINARY_DIR}/generated" "${SDL2_INCLUDE_DIR}" "${STARLET_GLES_INCLUDE_DIR}")
    target_link_libraries(ww-port PRIVATE gcrt_frontend ww_common)
    set_target_properties(ww-port PROPERTIES ENABLE_EXPORTS ON)
endif()

add_library(ww_common STATIC src/disc_validation.cpp)
target_include_directories(ww_common PUBLIC src)
target_link_libraries(ww_common PUBLIC starlet_disc)
add_library(ww_module_scan STATIC "${GC_RECOMP_DIR}/recompiler/module_entries.cpp")
target_include_directories(ww_module_scan PUBLIC "${GC_RECOMP_DIR}/recompiler")
target_link_libraries(ww_module_scan PUBLIC starlet_disc)
add_executable(ww-disc-check src/disc_check.cpp)
target_link_libraries(ww-disc-check PRIVATE ww_common ww_module_scan)
if(WW_BUILD_TESTS)
    enable_testing()
    add_executable(ww-face-button-tests tests/face_buttons_tests.cpp "${GC_STARLET_DIR}/src/host/pad.cpp")
    target_include_directories(ww-face-button-tests PRIVATE src "${GC_RECOMP_DIR}/frontend/include" "${GC_STARLET_DIR}/include")
    add_test(NAME gamecube_face_buttons COMMAND ww-face-button-tests)
    # Link the production CPU clock/SPR path, not a reimplementation. Unused CPU
    # hardware paths are removed; the test controls the two clock_gettime sources.
    add_executable(ww-clock-tests tests/clock_tests.cpp "${GC_RECOMP_DIR}/runtime/src/cpu.cpp")
    target_include_directories(ww-clock-tests PRIVATE "${GC_RECOMP_DIR}/runtime/include" "${GC_STARLET_DIR}/include")
    target_compile_options(ww-clock-tests PRIVATE -ffunction-sections -fdata-sections)
    target_link_options(ww-clock-tests PRIVATE -Wl,--gc-sections -Wl,--wrap=clock_gettime)
    add_test(NAME gamecube_host_calendar COMMAND ww-clock-tests)
    add_executable(ww-controller-tests tests/controller_tests.cpp src/controller_mapping.cpp)
    target_include_directories(ww-controller-tests PRIVATE src)
    add_test(NAME controller_mapping_policy COMMAND ww-controller-tests)
    add_executable(ww-module-tests tests/module_tests.cpp)
    target_link_libraries(ww-module-tests PRIVATE ww_module_scan ww_common)
    target_include_directories(ww-module-tests PRIVATE "${GC_RECOMP_DIR}/runtime/include")
    add_test(NAME ww_module_archive_tests COMMAND ww-module-tests)
    add_executable(ww-upstream-discovery-tests "${GC_RECOMP_DIR}/tests/discover_run.cpp"
        "${GC_RECOMP_DIR}/recompiler/discover.cpp" "${GC_RECOMP_DIR}/recompiler/image.cpp" "${GC_RECOMP_DIR}/recompiler/ppc.cpp")
    target_link_libraries(ww-upstream-discovery-tests PRIVATE ww_module_scan)
    add_test(NAME upstream_function_discovery COMMAND ww-upstream-discovery-tests)
    # The translator can emit AArch64 on x86 without executing its output.
    if(WW_HOST_TOOLS_ONLY)
        add_library(ww_gcbe_translator STATIC
            "${GC_RECOMP_DIR}/recompiler/a64_backend.cpp" "${GC_RECOMP_DIR}/recompiler/a64_sched.cpp"
            "${GC_RECOMP_DIR}/recompiler/a64_translate.cpp" "${GC_RECOMP_DIR}/recompiler/discover.cpp"
            "${GC_RECOMP_DIR}/recompiler/program.cpp" "${GC_RECOMP_DIR}/recompiler/image.cpp"
            "${GC_RECOMP_DIR}/recompiler/ppc.cpp")
        target_include_directories(ww_gcbe_translator PUBLIC "${GC_RECOMP_DIR}/recompiler"
            "${GC_RECOMP_DIR}/backend/include" "${GC_RECOMP_DIR}/runtime/include" "${GC_STARLET_DIR}/include")
        add_executable(ww-gcbe "${GC_RECOMP_DIR}/recompiler/gcbe_main.cpp")
        target_link_libraries(ww-gcbe PRIVATE ww_gcbe_translator ww_module_scan)
        set(WW_TEST_TRANSLATOR ww-gcbe)
    else()
        set(WW_TEST_TRANSLATOR gcbe)
    endif()
    add_executable(ww-ppc-gen "${GC_RECOMP_DIR}/tests/ppc_gen.cpp")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/synthetic")
    add_test(NAME generate_synthetic_ppc COMMAND ww-ppc-gen
        "${CMAKE_BINARY_DIR}/synthetic/tests.dol" "${CMAKE_BINARY_DIR}/synthetic/tests.symbols")
    set_tests_properties(generate_synthetic_ppc PROPERTIES FIXTURES_SETUP synthetic_ppc)
    add_test(NAME emit_synthetic_aarch64 COMMAND ${WW_TEST_TRANSLATOR}
        --dol "${CMAKE_BINARY_DIR}/synthetic/tests.dol" --symbols "${CMAKE_BINARY_DIR}/synthetic/tests.symbols"
        --exact --out "${CMAKE_BINARY_DIR}/synthetic/tests.gcbe")
    set_tests_properties(emit_synthetic_aarch64 PROPERTIES FIXTURES_REQUIRED synthetic_ppc
        PASS_REGULAR_EXPRESSION "invalid 0")

endif()
if(WW_STATIC_CXX AND NOT WW_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    foreach(t ww-face-button-tests ww-clock-tests ww-port ww-disc-check ww-controller-tests ww-module-tests ww-upstream-discovery-tests ww-gcbe ww-ppc-gen gcbe gc-headless-gcbe)
        if(TARGET ${t})
            target_link_options(${t} PRIVATE -static-libstdc++ -static-libgcc -Wl,--build-id=sha1)
        endif()
    endforeach()
endif()
