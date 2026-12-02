cmake_minimum_required(VERSION 3.16)

project(kofxi LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(KOFXI_CART_IMAGE "" CACHE FILEPATH
    "Imagen descifrada del cart (ax3201p01.fmem1.dec) para las pruebas de arranque")

set(KOFXI_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")
set(HAL_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../hal")

function(kofxi_strict target)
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

set(KOFXI_SOURCES
    ../hal/hal_mem.c
    src/cart_io.c
    src/dbgmenu.c
    src/dispatch.c
    src/dispatch_table.c
    src/gfx.c
    src/libc.c
    src/main_loop.c
    src/registry.c
    src/startup.c
    src/timer.c)
list(APPEND KOFXI_SOURCES src/uni.c)

# Biblioteca del port: build normal, sin instrumentación. Los accesores de
# hal_mem.h son `static inline`, así que aquí compilan a base[addr & mask].
add_library(kofxi STATIC ${KOFXI_SOURCES})
target_include_directories(kofxi PUBLIC
    "${KOFXI_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
kofxi_strict(kofxi)

enable_testing()

# Los mismos fuentes con la instrumentación activada.
#
# Tiene que ser una compilación aparte, no un link contra `kofxi`: como los
# accesores de hal_mem.h son `static inline`, el hook de traza se expande (o
# no) en la unidad de traducción que hace el acceso. Si los tests enlazaran la
# biblioteca normal, las lecturas y escrituras de startup.c y libc.c no
# pasarían por hal_mem_trace_* y las comprobaciones de volumen y de orden de
# fases quedarían mudas: pasarían siempre, midiendo cero.
#
#   HAL_MEM_TRACE   → hook con el que la stub cuenta accesos y el orden de fases
#   HAL_MEM_CHECKED → aborta si el juego sale de la SDRAM del guest
add_library(kofxi_traced OBJECT ${KOFXI_SOURCES})
target_include_directories(kofxi_traced PUBLIC
    "${KOFXI_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}")
target_compile_definitions(kofxi_traced PUBLIC
    HAL_MEM_TRACE HAL_MEM_CHECKED)
kofxi_strict(kofxi_traced)

add_executable(test_startup
    tests/test_startup.c
    tests/kofxi_stub.c
    $<TARGET_OBJECTS:kofxi_traced>)
target_include_directories(test_startup PRIVATE
    "${KOFXI_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(test_startup PRIVATE
    HAL_MEM_TRACE HAL_MEM_CHECKED)
if(KOFXI_CART_IMAGE)
    target_compile_definitions(test_startup PRIVATE
        KOFXI_CART_IMAGE="${KOFXI_CART_IMAGE}")
endif()
kofxi_strict(test_startup)
add_test(NAME kofxi_startup COMMAND test_startup)
set_tests_properties(kofxi_startup PROPERTIES SKIP_RETURN_CODE 77)

# cart_io no necesita imagen ni emulador: comprueba el protocolo de DMA.
add_executable(test_cart_io tests/test_cart_io.c tests/kofxi_stub.c
    $<TARGET_OBJECTS:kofxi_traced>)
target_include_directories(test_cart_io PRIVATE
    "${KOFXI_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(test_cart_io PRIVATE HAL_MEM_TRACE HAL_MEM_CHECKED)
kofxi_strict(test_cart_io)
add_test(NAME kofxi_cart_io COMMAND test_cart_io)

# gfx: el despachador por fase de frame y los dos callbacks de IRQ triviales.
# No necesita imagen ni emulador: planta la tabla de fases en la SDRAM
# modelada y comprueba el mecanismo de despacho.
add_executable(test_gfx tests/test_gfx.c tests/kofxi_stub.c
    $<TARGET_OBJECTS:kofxi_traced>)
target_include_directories(test_gfx PRIVATE
    "${KOFXI_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(test_gfx PRIVATE HAL_MEM_TRACE HAL_MEM_CHECKED)
kofxi_strict(test_gfx)
add_test(NAME kofxi_gfx COMMAND test_gfx)

# registry: registry_register_handler contra la stub. Sin imagen ni emulador:
# construye las listas en la SDRAM modelada y comprueba máscaras de Holly,
# tabla de VBR y sección crítica.
add_executable(test_registry tests/test_registry.c tests/kofxi_stub.c
    $<TARGET_OBJECTS:kofxi_traced>)
target_include_directories(test_registry PRIVATE
    "${KOFXI_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests")
target_compile_definitions(test_registry PRIVATE HAL_MEM_TRACE HAL_MEM_CHECKED)
kofxi_strict(test_registry)
add_test(NAME kofxi_registry COMMAND test_registry)

# main_loop: levantamiento portable de los gates y callbacks del scheduler UNI
# que ya tienen evidencia combinada de ASM y runtime desde el slot 6.
add_executable(test_main_loop tests/test_main_loop.c src/main_loop.c)
target_include_directories(test_main_loop PRIVATE
    "${KOFXI_INCLUDE_DIR}")
kofxi_strict(test_main_loop)
add_test(NAME kofxi_main_loop COMMAND test_main_loop)

# src/dispatch_table.c está generado y commiteado (el port debe compilar sin
# Python ni Ghidra). Este test falla si quedó desfasado de los headers.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME kofxi_dispatch_table_al_dia
        COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/../../scripts/kofxi/gen_dispatch.py"
                --check)

    # Barrido de marcadores de escritura de código (ocbp/ocbwb/ocbi/icbi).
    # Falla si aparece un hit que no esté en las tablas del script, o sea si
    # alguien encuentra un caso de código automodificable que no está
    # documentado. Necesita la imagen descifrada; sin ella sale 1 y no se
    # registra el test.
    if(KOFXI_CART_IMAGE)
        add_test(NAME kofxi_sin_codigo_automodificable
            COMMAND "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/../../scripts/kofxi/scan_code_write_markers.py"
                    --image "${KOFXI_CART_IMAGE}")
    endif()
endif()

# --- Backend real de la HAL (eje B del informe de distancia a la meta) ---
#
# hal_host no depende de SDL a proposito: modela registros y estado del SH-4
# en C99 puro, asi que su test corre headless y en CI. La capa SDL2 va encima
# y solo aporta ventana, reloj e input.

set(HAL_HOST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../hal/host")

add_library(hal_host STATIC
    "${HAL_HOST_DIR}/hal_host.c"
    ../hal/hal_mem.c)
target_include_directories(hal_host PUBLIC "${HAL_INCLUDE_DIR}" "${HAL_HOST_DIR}")
kofxi_strict(hal_host)

add_executable(test_hal_host "${HAL_HOST_DIR}/test_hal_host.c")
target_link_libraries(test_hal_host PRIVATE hal_host)
kofxi_strict(test_hal_host)
add_test(NAME hal_host_backend COMMAND test_hal_host)

# La capa SDL2 solo se construye si SDL2 esta disponible: no queremos que la
# falta de un display rompa el build de los tests.
find_package(SDL2 QUIET)
if(SDL2_FOUND)
    add_library(hal_sdl2 STATIC "${CMAKE_CURRENT_SOURCE_DIR}/../hal/sdl2/hal_sdl2.c")
    target_include_directories(hal_sdl2 PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../hal/sdl2")
    target_link_libraries(hal_sdl2 PUBLIC hal_host)
    if(TARGET SDL2::SDL2)
        target_link_libraries(hal_sdl2 PUBLIC SDL2::SDL2)
    else()
        target_include_directories(hal_sdl2 PUBLIC ${SDL2_INCLUDE_DIRS})
        target_link_libraries(hal_sdl2 PUBLIC ${SDL2_LIBRARIES})
    endif()
    kofxi_strict(hal_sdl2)
    message(STATUS "SDL2 encontrado: se construye hal_sdl2")
else()
    message(STATUS "SDL2 no encontrado: se omite hal_sdl2 (hal_host si se construye)")
endif()

# Test de integración: código del juego levantado corriendo contra el backend
# REAL de la HAL (hal_host), no contra la stub de tests. Es la primera vez que
# las dos mitades del port se tocan.
#
# hal_host.c se compila dentro del ejecutable en vez de enlazar la biblioteca
# hal_host, porque esa biblioteca ya incluye hal_mem.c y `kofxi` también: al
# enlazar las dos habría símbolos duplicados.
add_executable(test_integration_host
    tests/test_integration_host.c
    "${HAL_HOST_DIR}/hal_host.c")
target_include_directories(test_integration_host PRIVATE
    "${KOFXI_INCLUDE_DIR}" "${HAL_INCLUDE_DIR}" "${HAL_HOST_DIR}")
target_link_libraries(test_integration_host PRIVATE kofxi)
kofxi_strict(test_integration_host)
add_test(NAME kofxi_integracion_hal COMMAND test_integration_host)
