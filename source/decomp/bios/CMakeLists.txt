cmake_minimum_required(VERSION 3.16)

project(atomiswave_bios LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(ATOMISWAVE_BIOS_ROM "" CACHE FILEPATH
    "Raw 128 KiB bios0.ic23 image used by the smoke test")

set(BIOS_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")
set(HAL_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../hal")
set(HAL_STUB_INCLUDE_DIR "${HAL_INCLUDE_DIR}/stub")

function(atomiswave_strict target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    set_target_properties(${target} PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO)
endfunction()

set(BIOS_SOURCES
    src/gfx.c
    src/boot_init.c
    src/boot_memtest.c
    src/boot_hw.c
    src/boot_video.c
    src/boot_cart.c
    src/boot_backup.c
    src/boot_launch.c)

add_library(atomiswave_bios STATIC ${BIOS_SOURCES})
target_include_directories(atomiswave_bios PUBLIC
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
atomiswave_strict(atomiswave_bios)

add_library(atomiswave_hal_stub STATIC ../hal/stub/hal_stub.c)
target_include_directories(atomiswave_hal_stub PUBLIC
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}" "${HAL_STUB_INCLUDE_DIR}")
atomiswave_strict(atomiswave_hal_stub)

enable_testing()

# The midboot test supplies its own leaf/HAL functions. Keep only the lifted
# units under test in OBJECT libraries so the complete BIOS archive cannot
# introduce duplicate symbols. The tail of boot_memtest is cut after the
# same NORETURN edge used by the source-level unit test.
add_library(test_midboot_memtest OBJECT src/boot_memtest.c)
target_compile_definitions(test_midboot_memtest PRIVATE
    boot_hw_init=boot_hw_stop)
target_include_directories(test_midboot_memtest PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
atomiswave_strict(test_midboot_memtest)

add_library(test_midboot_hw OBJECT src/boot_hw.c)
target_include_directories(test_midboot_hw PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
atomiswave_strict(test_midboot_hw)

add_library(test_midboot_video OBJECT src/boot_video.c)
target_include_directories(test_midboot_video PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
atomiswave_strict(test_midboot_video)

add_executable(test_midboot
    tests/test_midboot.c
    $<TARGET_OBJECTS:test_midboot_memtest>
    $<TARGET_OBJECTS:test_midboot_hw>
    $<TARGET_OBJECTS:test_midboot_video>)
target_include_directories(test_midboot PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
atomiswave_strict(test_midboot)
add_test(NAME bios_midboot COMMAND test_midboot)

# Apply each tail substitution only to the object that contains that call;
# applying it to a target that also defines the original function would rename
# the definition and collide with the test's cut function.
add_library(test_finalboot_cart OBJECT src/boot_cart.c)
target_compile_definitions(test_finalboot_cart PRIVATE
    boot_backup_check=boot_backup_stop)
target_include_directories(test_finalboot_cart PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
atomiswave_strict(test_finalboot_cart)

add_library(test_finalboot_backup OBJECT src/boot_backup.c)
target_compile_definitions(test_finalboot_backup PRIVATE
    boot_launch_game=boot_launch_stop)
target_include_directories(test_finalboot_backup PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
atomiswave_strict(test_finalboot_backup)

add_library(test_finalboot_launch OBJECT src/boot_launch.c)
target_include_directories(test_finalboot_launch PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
atomiswave_strict(test_finalboot_launch)

add_executable(test_finalboot
    tests/test_finalboot.c
    $<TARGET_OBJECTS:test_finalboot_cart>
    $<TARGET_OBJECTS:test_finalboot_backup>
    $<TARGET_OBJECTS:test_finalboot_launch>)
target_include_directories(test_finalboot PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
atomiswave_strict(test_finalboot)
add_test(NAME bios_finalboot COMMAND test_finalboot)

add_executable(smoke_boot tests/smoke_boot.c)
target_include_directories(smoke_boot PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}" "${HAL_STUB_INCLUDE_DIR}")
if(ATOMISWAVE_BIOS_ROM)
    target_compile_definitions(smoke_boot PRIVATE
        ATOMISWAVE_BIOS_ROM="${ATOMISWAVE_BIOS_ROM}")
endif()
target_link_libraries(smoke_boot PRIVATE
    atomiswave_hal_stub atomiswave_bios)
atomiswave_strict(smoke_boot)
add_test(NAME bios_smoke_boot COMMAND smoke_boot)
set_tests_properties(bios_smoke_boot PROPERTIES SKIP_RETURN_CODE 77)

# Comparación contra la traza real de flycast (Fase 3). Necesita la BIOS y la
# imagen descifrada del cart (no están en git); sin ellas el test se salta.
set(ATOMISWAVE_CART_IMAGE "" CACHE FILEPATH
    "Imagen descifrada del cart (ax3201p01.fmem1.dec) para trace_boot")
add_executable(trace_boot tests/trace_boot.c)
target_include_directories(trace_boot PRIVATE
    "${BIOS_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}" "${HAL_STUB_INCLUDE_DIR}")
target_link_libraries(trace_boot PRIVATE
    atomiswave_hal_stub atomiswave_bios)
atomiswave_strict(trace_boot)

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND AND ATOMISWAVE_BIOS_ROM AND ATOMISWAVE_CART_IMAGE)
    set(BIOS_TRACE_OUT "${CMAKE_CURRENT_BINARY_DIR}/trace_boot.jsonl")
    add_test(NAME bios_trace_generate
        COMMAND trace_boot "${ATOMISWAVE_BIOS_ROM}" "${ATOMISWAVE_CART_IMAGE}"
                "${BIOS_TRACE_OUT}")
    set_tests_properties(bios_trace_generate PROPERTIES
        SKIP_RETURN_CODE 77 FIXTURES_SETUP bios_trace)
    add_test(NAME bios_trace_vs_flycast
        COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/../../scripts/compare_bios_mmio_trace.py"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/kofxi_boot_mmio_rle.jsonl"
                "${BIOS_TRACE_OUT}")
    set_tests_properties(bios_trace_vs_flycast PROPERTIES
        FIXTURES_REQUIRED bios_trace)

    # Caminos no normales, cada uno contra su captura de flycast
    # (scripts/bios/validate_paths.sh las regenera). Formato de cada entrada:
    # nombre;fixture;opciones de trace_boot;opciones del comparador
    set(BIOS_PATH_SCENARIOS
        "cable1|kofxi_boot_cable1_rle.jsonl|--pdtra 1|"
        "cable2|kofxi_boot_cable2_rle.jsonl|--pdtra 2|"
        "cable3|kofxi_boot_cable3_rle.jsonl|--pdtra 3|"
        "idmatch|kofxi_boot_idmatch_rle.jsonl|--flash-id-match|"
        "ramtest|kofxi_boot_ramtest_rle.jsonl|--coins 0xF,0xF|"
        "error00|kofxi_boot_error00_rle.jsonl|--coins 0xF,0xF --ram-fault 0x0C001000|"
        "error01|kofxi_boot_error01_rle.jsonl|--header-xor 0 --event-limit 3000000|--vsync-edges --prefix")
    foreach(entry IN LISTS BIOS_PATH_SCENARIOS)
        string(REPLACE "|" ";" parts "${entry}")
        list(GET parts 0 name)
        list(GET parts 1 fixture)
        list(GET parts 2 tb_args)
        list(GET parts 3 cmp_args)
        separate_arguments(tb_args)
        separate_arguments(cmp_args)
        set(out "${CMAKE_CURRENT_BINARY_DIR}/trace_${name}.jsonl")
        add_test(NAME bios_path_${name}_generate
            COMMAND trace_boot "${ATOMISWAVE_BIOS_ROM}" "${ATOMISWAVE_CART_IMAGE}" "${out}" ${tb_args})
        set_tests_properties(bios_path_${name}_generate PROPERTIES
            SKIP_RETURN_CODE 77 FIXTURES_SETUP bios_path_${name})
        add_test(NAME bios_path_${name}_vs_flycast
            COMMAND "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/../../scripts/compare_bios_mmio_trace.py"
                    ${cmp_args}
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/${fixture}" "${out}")
        set_tests_properties(bios_path_${name}_vs_flycast PROPERTIES
            FIXTURES_REQUIRED bios_path_${name})
    endforeach()
endif()
