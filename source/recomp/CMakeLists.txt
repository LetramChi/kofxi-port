cmake_minimum_required(VERSION 3.24)
project(kofxi_recomp LANGUAGES C CXX)
if(WIN32)
  enable_language(RC)
endif()

# KOF XI Atomiswave sobre dream-recomp. dream-recomp es un submódulo fijado a un SHA y NO se edita:
# lo nuestro va en recomp/ (config, dispositivos, parches). Ver docs/plans/plan_dream_recomp.md.
#
#   python3 recomp/scripts/extract_payload.py
#   cmake -S recomp -B build/recomp -DDREAM_DEV_INTERPRETER=ON -DDREAM_WERROR=OFF
#   cmake --build build/recomp --target kofxi_boot --parallel 8

set(DREAM_ROOT_SUB ${CMAKE_CURRENT_SOURCE_DIR}/../engine)
if(NOT EXISTS ${DREAM_ROOT_SUB}/CMakeLists.txt)
  message(FATAL_ERROR "Falta la carpeta engine/ (el motor DreamRecomp con los cambios de KOF XI)")
endif()
enable_testing()
add_subdirectory(${DREAM_ROOT_SUB} dream-recomp)
add_subdirectory(games/kofxi)

# GekkoNet (BSD-2, third_party/GekkoNet): rollback en red (fase 9.1). Se compila aqui y no con su
# CMakeLists, que escribe la salida dentro del arbol fuente.
set(GEKKONET_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/GekkoNet/GekkoLib)
file(GLOB _gekkonet_src ${GEKKONET_DIR}/src/*.cpp)
add_library(gekkonet STATIC ${_gekkonet_src})
target_include_directories(gekkonet PUBLIC ${GEKKONET_DIR}/include)
target_include_directories(gekkonet PRIVATE ${GEKKONET_DIR}/include/private ${GEKKONET_DIR}/thirdparty
                                            ${GEKKONET_DIR}/thirdparty/asio)
target_compile_definitions(gekkonet PUBLIC GEKKONET_STATIC)
set_target_properties(gekkonet PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON)
if(WIN32)
  target_compile_definitions(gekkonet PRIVATE _WIN32_WINNT=0x0A00)
  target_link_libraries(gekkonet PUBLIC ws2_32 mswsock)
endif()

# Dispositivos de Atomiswave que dream-recomp no tiene (cartucho AW + GD-DMA G1). Se enlazan solo
# a kofxi_boot; el gancho kofxi_register_devices() lo declara y llama patches/0002.
# El directorio de las .dec se lee en ejecucion de KOFXI_DECRYPTED_DIR; el valor por defecto
# (<repo>/decrypted) es solo una ruta, no datos del juego.
add_library(kofxi_devices STATIC
  devices/aw_rom.cpp devices/aw_cart.cpp devices/g1_dma.cpp devices/aw_flash.cpp devices/aw_board.cpp devices/aw_pad.cpp
  devices/register_devices.cpp devices/uni_probe.cpp devices/uni_manual.cpp devices/versus.cpp
  devices/live_input.cpp devices/host_sampler.cpp devices/kofxi_cheats.cpp devices/kofxi_restart.cpp devices/kofxi_idle.cpp devices/kofxi_state.cpp devices/kofxi_watch.cpp devices/kofxi_net.cpp devices/kofxi_net_lobby.cpp devices/kofxi_net_saves.cpp devices/kofxi_http.cpp devices/kofxi_udp.cpp devices/kofxi_combo.cpp devices/kofxi_framedata.cpp devices/kofxi_dummy.cpp devices/kofxi_dummy_rec.cpp devices/kofxi_prepare.cpp devices/kofxi_update.cpp devices/kofxi_frameprof.cpp devices/kofxi_spectate.cpp
  devices/kofxi_replay.cpp devices/kofxi_deflate.c devices/kofxi_crypt.cpp devices/kofxi_crash.cpp devices/kofxi_names.cpp devices/kofxi_input_audit.cpp devices/kofxi_sdk.cpp devices/kofxi_sdk_loads.cpp devices/kofxi_portmap.cpp ../third_party/monocypher/monocypher.c
  ../decomp/kofxi/src/uni.c ../decomp/kofxi/src/uni_resource_regs.c
  ../decomp/kofxi/src/uni_a029_0c6338_regs.c ../decomp/kofxi/src/uni_a029_0c6200_regs.c
  ../decomp/kofxi/src/uni_a029_0c62d6_regs.c ../decomp/kofxi/src/uni_a029_0939b0_regs.c
  ../decomp/kofxi/src/uni_a029_0bf808_regs.c ../decomp/kofxi/src/uni_a029_0c4ace_regs.c
  ../decomp/kofxi/src/uni_a029_0c4c32_regs.c
  ../decomp/kofxi/src/uni_a029_0c5588_regs.c ../decomp/kofxi/src/uni_a029_0c56f4_regs.c
  ../decomp/kofxi/src/uni_a029_0c5854_regs.c ../decomp/kofxi/src/uni_a029_0c5b42_regs.c
  ../decomp/kofxi/src/uni_a029_0c5c38_regs.c
  ../decomp/kofxi/src/uni_a029_0c5238_regs.c ../decomp/kofxi/src/uni_a029_0c53e0_regs.c
  ../decomp/kofxi/src/uni_a029_0c4f9c_regs.c ../decomp/kofxi/src/uni_a029_0c59e0_regs.c
  ../decomp/kofxi/src/uni_a029_0c4d9c_regs.c
  ../decomp/kofxi/src/uni_a029_0a2060_regs.c
  ../decomp/kofxi/src/uni_a029_resource_callees_regs.c
  ../decomp/kofxi/src/uni_a029_context_regs.c ../decomp/kofxi/src/uni_a029_082616_regs.c
  ../decomp/kofxi/src/uni_a029_0829ac_regs.c ../decomp/kofxi/src/uni_a029_queue_regs.c
  ../decomp/kofxi/src/uni_a029_coordinator_regs.c ../decomp/kofxi/src/uni_a029_motion_regs.c
  ../decomp/kofxi/src/uni_observed_dispatch_regs.c
  ../decomp/hal/hal_mem.c)
target_include_directories(kofxi_devices PUBLIC devices)
target_include_directories(kofxi_devices PRIVATE ../decomp/kofxi/include ../decomp/hal)
target_link_libraries(kofxi_devices PUBLIC dream::runtime gekkonet)
# Preparacion sin Python (fase 10.5): el descompresor de miniz, que ya viene con libchdr.
target_link_libraries(kofxi_devices PRIVATE miniz)
if(NOT WIN32)
  find_package(CURL REQUIRED)
  target_link_libraries(kofxi_devices PRIVATE CURL::libcurl)
endif()
target_include_directories(kofxi_devices PRIVATE ${DREAM_ROOT_SUB}/third_party/libchdr/deps/miniz-3.1.2)
# Repeticiones (fase 11): copia propia de miniz con compresor y nombres prefijados.
target_include_directories(kofxi_devices PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz_kofxi)
set_source_files_properties(devices/kofxi_deflate.c PROPERTIES COMPILE_OPTIONS "-w")  # codigo de terceros
# Cifrado de la partida en red (0.9.17): Monocypher (BSD-2 / CC0).
target_include_directories(kofxi_devices PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/monocypher)
set_source_files_properties(../third_party/monocypher/monocypher.c PROPERTIES COMPILE_OPTIONS "-w")
if(WIN32)
  # Servidor de partidas por internet (HTTPS con WinHTTP).
  target_link_libraries(kofxi_devices PUBLIC winhttp shell32)
endif()
target_compile_definitions(kofxi_devices PRIVATE
  KOFXI_DEFAULT_DECRYPTED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../decrypted"
  KOFXI_DEFAULT_SAVE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/saves")
dream_target_defaults(kofxi_devices)
add_executable(kofxi_state_hash_tests tests/test_main.cpp tests/test_state_hash_sampling.cpp)
target_include_directories(kofxi_state_hash_tests PRIVATE devices)
target_include_directories(kofxi_state_hash_tests SYSTEM PRIVATE ${DREAM_ROOT_SUB}/third_party/doctest)
target_link_libraries(kofxi_state_hash_tests PRIVATE dream::runtime)
dream_target_defaults(kofxi_state_hash_tests)
add_test(NAME kofxi.state_hash_sampling COMMAND kofxi_state_hash_tests)
# Sonda de bit-exactitud entre sistemas (0.9.14): la aritmetica del CPU del arcade (punto flotante en los modos
# de FPSCR, fmac/fipr/ftrv/fsca, enteros con acarreo) tiene que dar los mismos bits en Linux, macOS y Windows.
# La referencia (tests/determinism_golden.txt) se genera en Linux x86-64; el CI la compara en los tres.
add_executable(kofxi_determinism_probe tests/determinism_probe.cpp)
target_link_libraries(kofxi_determinism_probe PRIVATE dream::runtime)
dream_target_defaults(kofxi_determinism_probe)
add_test(NAME kofxi.determinism COMMAND kofxi_determinism_probe --check ${CMAKE_CURRENT_SOURCE_DIR}/tests/determinism_golden.txt)
# Planificador original de DreamRecomp (sin los cambios del motor), para comparar con el modificado.
add_library(kofxi_scheduler_reference STATIC tools/upstream_reference/runtime/src/sched/scheduler.cpp)
target_include_directories(kofxi_scheduler_reference PRIVATE tools/upstream_reference/runtime/include)
target_compile_definitions(kofxi_scheduler_reference PRIVATE sched=reference_sched)
dream_target_defaults(kofxi_scheduler_reference)
add_executable(kofxi_verify_scheduler_cache tools/verify_scheduler_cache.cpp)
target_link_libraries(kofxi_verify_scheduler_cache PRIVATE dream::runtime kofxi_scheduler_reference)
dream_target_defaults(kofxi_verify_scheduler_cache)
add_executable(kofxi_verify_write32_paths tools/verify_write32_paths.cpp)
target_link_libraries(kofxi_verify_write32_paths PRIVATE dream::runtime)
dream_target_defaults(kofxi_verify_write32_paths)
add_executable(kofxi_measure_nonlocal_cost tools/measure_nonlocal_cost.cpp)
target_link_libraries(kofxi_measure_nonlocal_cost PRIVATE dream::runtime)
dream_target_defaults(kofxi_measure_nonlocal_cost)
add_executable(kofxi_verify_fast_ram_regions tools/verify_fast_ram_regions.cpp)
target_link_libraries(kofxi_verify_fast_ram_regions PRIVATE dream::runtime)
dream_target_defaults(kofxi_verify_fast_ram_regions)
add_executable(kofxi_verify_guest_call_hook tools/verify_guest_call_hook.cpp)
target_link_libraries(kofxi_verify_guest_call_hook PRIVATE dream::runtime)
dream_target_defaults(kofxi_verify_guest_call_hook)
add_executable(kofxi_verify_sq_translation tools/verify_sq_translation.cpp)
target_link_libraries(kofxi_verify_sq_translation PRIVATE dream::runtime)
dream_target_defaults(kofxi_verify_sq_translation)
add_executable(kofxi_verify_sq_observer tools/verify_sq_observer.cpp)
target_link_libraries(kofxi_verify_sq_observer PRIVATE dream::runtime)
dream_target_defaults(kofxi_verify_sq_observer)
add_test(NAME kofxi.sq_observer COMMAND kofxi_verify_sq_observer)
# Verificaciones contra el codigo traducido: solo con los datos del juego (el payload de tu ROM).
if(DREAM_DEV_INTERPRETER AND TARGET kofxi_boot)
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  set(_extra_e_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_extra_e_original.inc)
  add_custom_command(OUTPUT ${_extra_e_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_extra_e_reference}
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp
      scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_extra_e tools/verify_uni_extra_e.cpp ${_extra_e_reference}
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_extra_e PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_extra_e PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_extra_e)
  set(_a029_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_original.inc)
  add_custom_command(OUTPUT ${_a029_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_reference}
      --address 8c079230 --namespace a029_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp
      scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_leaf tools/verify_uni_a029_leaf.cpp ${_a029_reference}
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_a029_leaf PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_leaf PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_a029_leaf PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_a029_leaf)
  set(_resource_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_resource_original.inc)
  add_custom_command(OUTPUT ${_resource_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_resource_reference}
      --address 8c0c3b34 --namespace resource_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_resource_regs tools/verify_uni_resource_regs.cpp ${_resource_reference}
    ../decomp/kofxi/src/uni_resource_regs.c)
  target_include_directories(kofxi_verify_uni_resource_regs PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_resource_regs PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_resource_regs)
  set(_dispatcher_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_0c6338_original.inc)
  add_custom_command(OUTPUT ${_dispatcher_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_dispatcher_reference}
      --address 8c0c6338 --namespace dispatch_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_0c6338_regs tools/verify_uni_a029_0c6338_regs.cpp
    ${_dispatcher_reference} ../decomp/kofxi/src/uni_a029_0c6338_regs.c
    ../decomp/kofxi/src/uni_resource_regs.c)
  target_include_directories(kofxi_verify_uni_a029_0c6338_regs PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_0c6338_regs PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_a029_0c6338_regs)
  set(_c6200_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_0c6200_original.inc)
  add_custom_command(OUTPUT ${_c6200_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_c6200_reference}
      --address 8c0c6200 --namespace c6200_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_0c6200_regs tools/verify_uni_a029_0c6200_regs.cpp
    ${_c6200_reference} ../decomp/kofxi/src/uni_a029_0c6200_regs.c)
  target_include_directories(kofxi_verify_uni_a029_0c6200_regs PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_0c6200_regs PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_a029_0c6200_regs)
  set(_a029_callees_62d6_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_0c62d6_original.inc)
  set(_a029_callees_939b0_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_0939b0_original.inc)
  set(_a029_callees_bf808_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_0bf808_original.inc)
  add_custom_command(OUTPUT ${_a029_callees_62d6_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_callees_62d6_reference}
      --address 8c0c62d6 --namespace c62d6_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_custom_command(OUTPUT ${_a029_callees_939b0_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_callees_939b0_reference}
      --address 8c0939b0 --namespace c939b0_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_custom_command(OUTPUT ${_a029_callees_bf808_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_callees_bf808_reference}
      --address 8c0bf808 --namespace cbf808_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_0c3b34_callees tools/verify_uni_a029_0c3b34_callees.cpp
    ${_a029_callees_62d6_reference} ${_a029_callees_939b0_reference} ${_a029_callees_bf808_reference}
    ../decomp/kofxi/src/uni_a029_0c62d6_regs.c
    ../decomp/kofxi/src/uni_a029_0939b0_regs.c
    ../decomp/kofxi/src/uni_a029_0bf808_regs.c)
  target_include_directories(kofxi_verify_uni_a029_0c3b34_callees PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_0c3b34_callees PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_a029_0c3b34_callees)
  set(_a029_compose_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_compose_original.inc)
  add_custom_command(OUTPUT ${_a029_compose_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_compose_reference}
      --address 8c0c3b34 --address 8c0c4ace --address 8c0c4c32 --address 8c0c4d9c
      --address 8c0c4f9c --address 8c0c5238 --address 8c0c53e0 --address 8c0c5588
      --address 8c0c56f4 --address 8c0c5854 --address 8c0c59e0 --address 8c0c5b42
      --address 8c0c5c38 --namespace compose_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp
      scripts/export_uni_extra_e_reference.py
    VERBATIM)
  set(_a029_compose_callees_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_compose_callees_original.inc)
  add_custom_command(OUTPUT ${_a029_compose_callees_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_compose_callees_reference}
      --address 8c0bf2b8 --address 8c0b16d4 --address 8c0825e4 --address 8c0bca62
      --address 8c0939b0 --address 8c08d170 --address 8c0bf808 --address 8c0b1788
      --address 8c0c62d6 --address 8c0a2060 --namespace compose_callee_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp
      scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_callees_compose tools/verify_uni_a029_callees_compose.cpp
    ${_a029_compose_reference} ${_a029_compose_callees_reference}
    ../decomp/kofxi/src/uni_resource_regs.c
    ../decomp/kofxi/src/uni_a029_resource_callees_regs.c
    ../decomp/kofxi/src/uni_a029_0c62d6_regs.c ../decomp/kofxi/src/uni_a029_0939b0_regs.c
    ../decomp/kofxi/src/uni_a029_0bf808_regs.c ../decomp/kofxi/src/uni_a029_0a2060_regs.c
    ../decomp/kofxi/src/uni_a029_0c4ace_regs.c ../decomp/kofxi/src/uni_a029_0c4c32_regs.c
    ../decomp/kofxi/src/uni_a029_0c4d9c_regs.c ../decomp/kofxi/src/uni_a029_0c4f9c_regs.c
    ../decomp/kofxi/src/uni_a029_0c5238_regs.c ../decomp/kofxi/src/uni_a029_0c53e0_regs.c
    ../decomp/kofxi/src/uni_a029_0c5588_regs.c ../decomp/kofxi/src/uni_a029_0c56f4_regs.c
    ../decomp/kofxi/src/uni_a029_0c5854_regs.c ../decomp/kofxi/src/uni_a029_0c59e0_regs.c
    ../decomp/kofxi/src/uni_a029_0c5b42_regs.c ../decomp/kofxi/src/uni_a029_0c5c38_regs.c
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_a029_callees_compose PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_callees_compose PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_a029_callees_compose)
  set(_a029_ec94_pair_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_ec94_pair_original.inc)
  add_custom_command(OUTPUT ${_a029_ec94_pair_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_ec94_pair_reference}
      --address 8c0c4ace --address 8c0c4c32 --namespace ec94_pair_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_ec94_pair tools/verify_uni_a029_ec94_pair.cpp
    ${_a029_ec94_pair_reference}
    ../decomp/kofxi/src/uni_a029_0c4ace_regs.c
    ../decomp/kofxi/src/uni_a029_0c4c32_regs.c)
  target_include_directories(kofxi_verify_uni_a029_ec94_pair PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_ec94_pair PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_a029_ec94_pair)
  set(_a029_ec94_group_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_ec94_group_original.inc)
  add_custom_command(OUTPUT ${_a029_ec94_group_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_ec94_group_reference}
      --address 8c0c5588 --address 8c0c56f4 --address 8c0c5854 --address 8c0c5b42
      --address 8c0c5c38 --namespace ec94_group_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_ec94_group tools/verify_uni_a029_ec94_group.cpp
    ${_a029_ec94_group_reference}
    ../decomp/kofxi/src/uni_a029_0c5588_regs.c ../decomp/kofxi/src/uni_a029_0c56f4_regs.c
    ../decomp/kofxi/src/uni_a029_0c5854_regs.c ../decomp/kofxi/src/uni_a029_0c5b42_regs.c
    ../decomp/kofxi/src/uni_a029_0c5c38_regs.c)
  target_include_directories(kofxi_verify_uni_a029_ec94_group PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_ec94_group PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_a029_ec94_group)
  set(_a029_ec94_bcde_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_ec94_bcde_original.inc)
  add_custom_command(OUTPUT ${_a029_ec94_bcde_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_ec94_bcde_reference}
      --address 8c0c5238 --address 8c0c53e0 --address 8c0c4f9c --address 8c0c59e0
      --address 8c0c4d9c --namespace ec94_bcde_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_ec94_bcde tools/verify_uni_a029_ec94_bcde.cpp
    ${_a029_ec94_bcde_reference}
    ../decomp/kofxi/src/uni_a029_0c5238_regs.c ../decomp/kofxi/src/uni_a029_0c53e0_regs.c
    ../decomp/kofxi/src/uni_a029_0c4f9c_regs.c ../decomp/kofxi/src/uni_a029_0c59e0_regs.c
    ../decomp/kofxi/src/uni_a029_0c4d9c_regs.c)
  target_include_directories(kofxi_verify_uni_a029_ec94_bcde PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_ec94_bcde PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_a029_ec94_bcde)
  set(_a029_082616_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_082616_original.inc)
  set(_a029_context_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_context_original.inc)
  set(_a029_cell_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_0cf610_original.inc)
  add_custom_command(OUTPUT ${_a029_cell_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_cell_reference}
      --address 8c0cf610 --namespace cell_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_custom_command(OUTPUT ${_a029_context_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_context_reference}
      --address 8c0991be --namespace a029_context_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_custom_command(OUTPUT ${_a029_082616_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_082616_reference}
      --address 8c082616 --address 8c082664 --address 8c0829ac --address 8c0824b8 --address 8c0b1804 --address 8c079230
      --address 8c0844fc --address 8c084142 --address 8c0840fa --address 8c08258c --address 8c076808 --address 8c078f80
      --namespace a029_082616_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp
      scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_082616 tools/verify_uni_a029_082616.cpp
    ${_a029_082616_reference} ${_a029_context_reference} ${_a029_cell_reference}
    ../decomp/kofxi/src/uni_a029_context_regs.c ../decomp/kofxi/src/uni_a029_082616_regs.c
    ../decomp/kofxi/src/uni_a029_0829ac_regs.c ../decomp/kofxi/src/uni_a029_queue_regs.c
    ../decomp/kofxi/src/uni_a029_motion_regs.c ../decomp/kofxi/src/uni_a029_coordinator_regs.c
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_a029_082616 PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_082616 PRIVATE dream::runtime)
  # The composed cell (0x8C0CF610) reads/writes through hal_mem_*; the trace hook
  # routes those accesses into the same ordered trace the emitted reference fills,
  # so the differential compares every access of the composed call too.
  target_compile_definitions(kofxi_verify_uni_a029_082616 PRIVATE HAL_MEM_TRACE)
  set(_a029_motion_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_motion_original.inc)
  add_custom_command(OUTPUT ${_a029_motion_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a029_motion_reference}
      --address 8c0844fc --address 8c084142 --address 8c0840fa --namespace motion_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_motion tools/verify_uni_a029_motion.cpp ${_a029_motion_reference}
    ../decomp/kofxi/src/uni_a029_motion_regs.c ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_a029_motion PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_motion PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_a029_motion)
  dream_target_defaults(kofxi_verify_uni_a029_082616)
  add_executable(kofxi_study_uni_a029_0844fc tools/study_uni_a029_0844fc.cpp)
  target_link_libraries(kofxi_study_uni_a029_0844fc PRIVATE dream::runtime)
  dream_target_defaults(kofxi_study_uni_a029_0844fc)
  add_executable(kofxi_study_uni_a029_event_dispatch tools/study_uni_a029_event_dispatch.cpp)
  target_link_libraries(kofxi_study_uni_a029_event_dispatch PRIVATE dream::runtime)
  dream_target_defaults(kofxi_study_uni_a029_event_dispatch)
  set(_a029_event_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_event_original.inc)
  add_custom_command(OUTPUT ${_a029_event_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_event_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp
      ${CMAKE_CURRENT_SOURCE_DIR}/../docs/research/runtime/a029-event-dispatch-probes-2026-10-25.json
      ${_a029_event_reference}
      --holly-fixtures ${CMAKE_CURRENT_SOURCE_DIR}/../docs/research/runtime/a029-event-dispatch-holly-probes-2026-10-25.json
      --fpu-fixtures ${CMAKE_CURRENT_SOURCE_DIR}/../docs/research/runtime/a029-event-dispatch-fpu-probes-2026-10-25.json
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_event_reference.py
      scripts/export_uni_extra_e_reference.py ../docs/research/runtime/a029-event-dispatch-probes-2026-10-25.json
      ../docs/research/runtime/a029-event-dispatch-holly-probes-2026-10-25.json
      ../docs/research/runtime/a029-event-dispatch-fpu-probes-2026-10-25.json
    VERBATIM)
  add_executable(kofxi_verify_uni_a029_event_dispatch tools/verify_uni_a029_event_dispatch.cpp
    tools/uni_a029_event_ops_probe.c ${_a029_event_reference} ../decomp/kofxi/src/uni_a029_0a2060_regs.c
    ../decomp/kofxi/src/uni_a029_queue_regs.c ../decomp/kofxi/src/uni_a029_082616_regs.c
    ../decomp/kofxi/src/uni_a029_0829ac_regs.c ../decomp/kofxi/src/uni_a029_context_regs.c
    ../decomp/kofxi/src/uni_a029_motion_regs.c ../decomp/kofxi/src/uni_a029_coordinator_regs.c
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_a029_event_dispatch PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/kofxi/src ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_a029_event_dispatch PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_a029_event_dispatch)
  add_executable(kofxi_study_uni_a029_08258c tools/study_uni_a029_08258c.cpp)
  target_link_libraries(kofxi_study_uni_a029_08258c PRIVATE dream::runtime)
  dream_target_defaults(kofxi_study_uni_a029_08258c)
  add_executable(kofxi_study_uni_a029_076808 tools/study_uni_a029_076808.cpp)
  target_link_libraries(kofxi_study_uni_a029_076808 PRIVATE dream::runtime)
  dream_target_defaults(kofxi_study_uni_a029_076808)
  add_executable(kofxi_study_uni_a029_078f80 tools/study_uni_a029_078f80.cpp)
  target_link_libraries(kofxi_study_uni_a029_078f80 PRIVATE dream::runtime)
  dream_target_defaults(kofxi_study_uni_a029_078f80)
  add_executable(kofxi_verify_uni_aux_fpu tools/verify_uni_aux_fpu.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_aux_fpu PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_aux_fpu PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_aux_fpu)
  add_executable(kofxi_verify_uni_late_extras tools/verify_uni_late_extras.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_late_extras PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_late_extras PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_late_extras PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_late_extras)
  add_executable(kofxi_verify_uni_extra_relative tools/verify_uni_extra_relative.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_extra_relative PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_extra_relative PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_extra_relative PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_extra_relative)
  add_executable(kofxi_verify_uni_extra_entry_irq tools/verify_uni_extra_entry_irq.cpp
    ${_extra_e_reference} ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_extra_entry_irq PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_extra_entry_irq PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_extra_entry_irq)
  add_executable(kofxi_verify_uni_extra_scaled_channel16 tools/verify_uni_extra_scaled_channel16.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_extra_scaled_channel16 PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_extra_scaled_channel16 PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_extra_scaled_channel16 PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_extra_scaled_channel16)
  add_executable(kofxi_verify_uni_parent_actor tools/verify_uni_parent_actor.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_parent_actor PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_parent_actor PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_parent_actor PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_parent_actor)
  add_executable(kofxi_verify_uni_transform_dispatch tools/verify_uni_transform_dispatch.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_transform_dispatch PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_transform_dispatch PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_transform_dispatch PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_transform_dispatch)
  add_executable(kofxi_verify_uni_transform_callback tools/verify_uni_transform_callback.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_transform_callback PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_transform_callback PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_transform_callback PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_transform_callback)
  add_executable(kofxi_verify_uni_actor_transform tools/verify_uni_actor_transform.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_actor_transform PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_actor_transform PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_actor_transform PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_actor_transform)
  add_executable(kofxi_verify_uni_actor_configuration_leaves tools/verify_uni_actor_configuration_leaves.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_actor_configuration_leaves PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_actor_configuration_leaves PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_actor_configuration_leaves PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_actor_configuration_leaves)
  add_executable(kofxi_verify_uni_actor_configuration tools/verify_uni_actor_configuration.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_actor_configuration PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_actor_configuration PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_actor_configuration PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_actor_configuration)
  add_executable(kofxi_verify_uni_projectile_slots tools/verify_uni_projectile_slots.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_projectile_slots PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_projectile_slots PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_projectile_slots PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_projectile_slots)
  add_executable(kofxi_verify_uni_task_destruction tools/verify_uni_task_destruction.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_task_destruction PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_task_destruction PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_task_destruction PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_task_destruction)
  add_executable(kofxi_verify_uni_heap_release tools/verify_uni_heap_release.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_heap_release PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_heap_release PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_heap_release PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_heap_release)
  add_executable(kofxi_verify_uni_projectile_allocation tools/verify_uni_projectile_allocation.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_projectile_allocation PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_projectile_allocation PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_projectile_allocation PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_projectile_allocation)
  add_executable(kofxi_verify_uni_effect_update tools/verify_uni_effect_update.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_effect_update PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_effect_update PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_effect_update PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_effect_update)
  # 0.9.25 (S0): kofxi_sdk contra las rutinas de respaldo de la placa en la ROM.
  add_executable(kofxi_verify_sdk_backup tools/verify_sdk_backup.cpp devices/kofxi_sdk.cpp)
  target_link_libraries(kofxi_verify_sdk_backup PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_sdk_backup)
  add_executable(kofxi_verify_sdk_credit tools/verify_sdk_credit.cpp devices/kofxi_sdk.cpp)
  target_link_libraries(kofxi_verify_sdk_credit PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_sdk_credit)
  add_executable(kofxi_verify_uni_opponent_actor tools/verify_uni_opponent_actor.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_opponent_actor PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_opponent_actor PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_opponent_actor PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_opponent_actor)
  add_executable(kofxi_verify_uni_action_table tools/verify_uni_action_table.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_action_table PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_action_table PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_action_table PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_action_table)
  add_executable(kofxi_verify_uni_side_increment tools/verify_uni_side_increment.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_side_increment PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_side_increment PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_side_increment PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_side_increment)
  add_executable(kofxi_verify_uni_parameter_lookup tools/verify_uni_parameter_lookup.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_parameter_lookup PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_parameter_lookup PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_parameter_lookup PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_parameter_lookup)
  add_executable(kofxi_verify_uni_parameter_base tools/verify_uni_parameter_base.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_parameter_base PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_parameter_base PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_parameter_base PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_parameter_base)
  add_executable(kofxi_verify_uni_metadata_base tools/verify_uni_metadata_base.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_metadata_base PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_metadata_base PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_metadata_base PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_metadata_base)
  add_executable(kofxi_verify_uni_action_metadata tools/verify_uni_action_metadata.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_action_metadata PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_action_metadata PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_action_metadata PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_action_metadata)
  add_executable(kofxi_verify_uni_script_table tools/verify_uni_script_table.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_script_table PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_script_table PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_script_table PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_script_table)
  add_executable(kofxi_verify_uni_script_preparation tools/verify_uni_script_preparation.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_script_preparation PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_script_preparation PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_script_preparation PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_script_preparation)
  add_executable(kofxi_verify_uni_projectile_update tools/verify_uni_projectile_update.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_projectile_update PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_projectile_update PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_projectile_update PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_projectile_update)
  add_executable(kofxi_verify_uni_creation_chain tools/verify_uni_creation_chain.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_creation_chain PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_creation_chain PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_creation_chain PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_creation_chain)
  add_executable(kofxi_verify_uni_creation_caller_composition tools/verify_uni_creation_caller_composition.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_creation_caller_composition PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_creation_caller_composition PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_creation_caller_composition PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_creation_caller_composition)
  add_executable(kofxi_verify_uni_creation_helper_composition tools/verify_uni_creation_helper_composition.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_creation_helper_composition PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_creation_helper_composition PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_creation_helper_composition PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_creation_helper_composition)
  add_executable(kofxi_verify_uni_creation_entry_irq tools/verify_uni_creation_entry_irq.cpp)
  target_include_directories(kofxi_verify_uni_creation_entry_irq PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_creation_entry_irq PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_creation_entry_irq PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_creation_entry_irq)
  add_executable(kofxi_verify_uni_actor_context tools/verify_uni_actor_context.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_actor_context PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_actor_context PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_actor_context PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_actor_context)
  add_executable(kofxi_verify_uni_actor_initialization tools/verify_uni_actor_initialization.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_actor_initialization PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_actor_initialization PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_actor_initialization PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_actor_initialization)
  add_executable(kofxi_verify_uni_task_memory tools/verify_uni_task_memory.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_task_memory PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_task_memory PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_task_memory PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_task_memory)
  add_executable(kofxi_verify_uni_heap tools/verify_uni_heap.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_heap PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_heap PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_heap PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_heap)
  add_executable(kofxi_verify_uni_scene_transition tools/verify_uni_scene_transition.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_scene_transition PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_scene_transition PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_scene_transition PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_scene_transition)
  add_executable(kofxi_verify_uni_task_pool tools/verify_uni_task_pool.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_task_pool PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_task_pool PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_task_pool PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_task_pool)
  add_executable(kofxi_verify_uni_task_creation tools/verify_uni_task_creation.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_task_creation PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_task_creation PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_task_creation PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_task_creation)
  add_executable(kofxi_verify_uni_effect_placement tools/verify_uni_effect_placement.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_effect_placement PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_effect_placement PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_effect_placement PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_effect_placement)
  add_executable(kofxi_verify_uni_effect_allocation tools/verify_uni_effect_allocation.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_effect_allocation PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_effect_allocation PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_effect_allocation PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_effect_allocation)
  set(_a377a_reference ${CMAKE_CURRENT_BINARY_DIR}/uni_a029_0a377a_original.inc)
  add_custom_command(OUTPUT ${_a377a_reference}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/export_uni_extra_e_reference.py
      ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp ${_a377a_reference}
      --address 8c0a377a --namespace a377a_original
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/games/kofxi/gen/kofxi.cpp scripts/export_uni_extra_e_reference.py
    VERBATIM)
  add_executable(kofxi_verify_uni_parent_context tools/verify_uni_parent_context.cpp
    ${_a377a_reference} ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_parent_context PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_parent_context PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_parent_context PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_parent_context)
  add_executable(kofxi_verify_uni_parent_actor_context tools/verify_uni_parent_actor_context.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_parent_actor_context PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_parent_actor_context PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_parent_actor_context PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_parent_actor_context)
  add_executable(kofxi_verify_uni_state_globals tools/verify_uni_state_globals.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_state_globals PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_state_globals PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_state_globals PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_state_globals)
  add_executable(kofxi_verify_uni_object_cleanup tools/verify_uni_object_cleanup.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_object_cleanup PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_object_cleanup PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_object_cleanup PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_object_cleanup)
  add_executable(kofxi_verify_uni_creation_bodies tools/verify_uni_creation_bodies.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_creation_bodies PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_creation_bodies PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_creation_bodies PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_creation_bodies)
  add_executable(kofxi_verify_uni_creation_offset tools/verify_uni_creation_offset.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_creation_offset PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_creation_offset PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_creation_offset PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_creation_offset)
  add_executable(kofxi_verify_uni_creation_handoff tools/verify_uni_creation_handoff.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_creation_handoff PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_creation_handoff PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_creation_handoff PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_creation_handoff)
  add_executable(kofxi_verify_uni_resolvers tools/verify_uni_resolvers.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_resolvers PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_resolvers PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_resolvers PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_resolvers)
  add_executable(kofxi_verify_uni_animation tools/verify_uni_animation.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_animation PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_animation PRIVATE dream::runtime)
  target_compile_definitions(kofxi_verify_uni_animation PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_animation)
  add_executable(kofxi_verify_uni_contact_pair tools/verify_uni_contact_pair.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_contact_pair PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_contact_pair PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_contact_pair)
  add_executable(kofxi_verify_uni_combat_scaled_parameter tools/verify_uni_combat_scaled_parameter.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_combat_scaled_parameter PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_combat_scaled_parameter PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_combat_scaled_parameter)
  add_executable(kofxi_verify_uni_combat_receiver_scale tools/verify_uni_combat_receiver_scale.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_combat_receiver_scale PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_combat_receiver_scale PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_combat_receiver_scale)
  add_executable(kofxi_verify_uni_combat_damage_bucket_scale tools/verify_uni_combat_damage_bucket_scale.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_combat_damage_bucket_scale PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_combat_damage_bucket_scale PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_combat_damage_bucket_scale)
  add_executable(kofxi_verify_uni_combat_damage_effect tools/verify_uni_combat_damage_effect.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_combat_damage_effect PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_combat_damage_effect PRIVATE dream::runtime)
  dream_target_defaults(kofxi_verify_uni_combat_damage_effect)
  add_executable(kofxi_verify_uni_action_selector tools/verify_uni_action_selector.cpp
    ../decomp/kofxi/src/uni.c ../decomp/hal/hal_mem.c)
  target_include_directories(kofxi_verify_uni_action_selector PRIVATE ../decomp/kofxi/include ../decomp/hal)
  target_link_libraries(kofxi_verify_uni_action_selector PRIVATE dream::runtime)
  # Traza de escrituras del HAL: es el unico camino por el que las escrituras de los cuerpos C son
  # visibles (el HAL escribe directo en g_hal_mem_ram, no por el objeto de memoria del runtime). El
  # verificador implementa hal_mem_trace_write/read y compara la traza ordenada entre los dos caminos.
  target_compile_definitions(kofxi_verify_uni_action_selector PRIVATE HAL_MEM_TRACE)
  dream_target_defaults(kofxi_verify_uni_action_selector)

  # Data-backed differential tests are opt-in and require explicit local assets.
  # The ROM-only test exercises synthetic resolver state; fixture and animation
  # tests are registered separately so CTest reports their dependencies clearly.
  set(KOFXI_VERIFY_ROM "" CACHE FILEPATH "Decrypted fmem1.dec for UNI resolver tests")
  set(KOFXI_VERIFY_FIXTURE "" CACHE PATH "Captured UNI fixture directory for resolver tests")
  set(KOFXI_VERIFY_ANIMATION_RAM "" CACHE FILEPATH "Full RAM snapshot for UNI animation tests")
  set(KOFXI_VERIFY_PROBE_DIR "" CACHE PATH "Capture directory containing sec10.bin")
  set(KOFXI_VERIFY_ANIMATION_RECORDS "11232;11272;11298;11336;11356;11376;11402;11422"
      CACHE STRING "Captured Ash Sec10 record offsets to compare, separated by semicolons")
  option(KOFXI_VERIFY_RUN_FAULT_TESTS "Run three resolver fault-injection checks" OFF)
  if(KOFXI_VERIFY_ROM)
    if(NOT EXISTS "${KOFXI_VERIFY_ROM}")
      message(FATAL_ERROR "KOFXI_VERIFY_ROM does not exist: ${KOFXI_VERIFY_ROM}")
    endif()
    add_test(NAME kofxi.uni_resolvers.synthetic
      COMMAND kofxi_verify_uni_resolvers "${KOFXI_VERIFY_ROM}")
    add_test(NAME kofxi.uni_extra_e.contract
      COMMAND kofxi_verify_uni_extra_e "${KOFXI_VERIFY_ROM}")
    add_test(NAME kofxi.uni_extra_e.irq
      COMMAND kofxi_verify_uni_extra_entry_irq "${KOFXI_VERIFY_ROM}" --operandfloat)
    add_test(NAME kofxi.uni_a029_leaf.contract
      COMMAND kofxi_verify_uni_a029_leaf "${KOFXI_VERIFY_ROM}")
    add_test(NAME kofxi.uni_a029_leaf.irq
      COMMAND kofxi_verify_uni_extra_entry_irq "${KOFXI_VERIFY_ROM}" --a029-leaf)
    add_test(NAME kofxi.uni_parent_actor.contract
      COMMAND kofxi_verify_uni_parent_actor "${KOFXI_VERIFY_ROM}")
    add_test(NAME kofxi.uni_parent_actor_context.contract
      COMMAND kofxi_verify_uni_parent_actor_context "${KOFXI_VERIFY_ROM}")
    add_test(NAME kofxi.uni_state_globals.contract
      COMMAND kofxi_verify_uni_state_globals "${KOFXI_VERIFY_ROM}")
    add_test(NAME kofxi.uni_object_cleanup.contract
      COMMAND kofxi_verify_uni_object_cleanup "${KOFXI_VERIFY_ROM}")
    set_tests_properties(kofxi.uni_parent_actor.contract PROPERTIES LABELS "uni;synthetic;requires-rom")
    set_tests_properties(kofxi.uni_parent_actor_context.contract PROPERTIES LABELS "uni;synthetic;requires-rom")
    set_tests_properties(kofxi.uni_state_globals.contract PROPERTIES LABELS "uni;synthetic;requires-rom")
    set_tests_properties(kofxi.uni_object_cleanup.contract PROPERTIES LABELS "uni;synthetic;requires-rom")
    set_tests_properties(kofxi.uni_resolvers.synthetic PROPERTIES LABELS "uni;synthetic;requires-rom")
    if(KOFXI_VERIFY_FIXTURE)
      if(NOT EXISTS "${KOFXI_VERIFY_FIXTURE}/fixture.txt")
        message(FATAL_ERROR "KOFXI_VERIFY_FIXTURE must contain fixture.txt")
      endif()
      add_test(NAME kofxi.uni_resolvers.captured
        COMMAND kofxi_verify_uni_resolvers "${KOFXI_VERIFY_ROM}" "${KOFXI_VERIFY_FIXTURE}")
      set_tests_properties(kofxi.uni_resolvers.captured PROPERTIES LABELS "uni;captured;requires-rom;requires-fixture")
      find_package(Python3 REQUIRED COMPONENTS Interpreter)
      add_test(NAME kofxi.uni_resolvers.fixture_rejections
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/kofxi/assert_fixture_rejections.py"
          --verifier "$<TARGET_FILE:kofxi_verify_uni_resolvers>"
          --rom "${KOFXI_VERIFY_ROM}"
          --fixture "${KOFXI_VERIFY_FIXTURE}")
      set_tests_properties(kofxi.uni_resolvers.fixture_rejections PROPERTIES LABELS "uni;validation;requires-rom;requires-fixture")
    endif()
    if(KOFXI_VERIFY_RUN_FAULT_TESTS)
      find_package(Python3 REQUIRED COMPONENTS Interpreter)
      set(_kofxi_fault_args --verifier "$<TARGET_FILE:kofxi_verify_uni_resolvers>"
        --rom "${KOFXI_VERIFY_ROM}")
      if(KOFXI_VERIFY_FIXTURE)
        list(APPEND _kofxi_fault_args --fixture "${KOFXI_VERIFY_FIXTURE}")
      endif()
      add_test(NAME kofxi.uni_resolvers.fault_injection
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/kofxi/assert_verifier_faults.py"
          ${_kofxi_fault_args})
      set_tests_properties(kofxi.uni_resolvers.fault_injection PROPERTIES LABELS "uni;selftest;requires-rom")
    endif()
  endif()
  if(KOFXI_VERIFY_ANIMATION_RAM OR KOFXI_VERIFY_PROBE_DIR)
    if(NOT EXISTS "${KOFXI_VERIFY_ANIMATION_RAM}" OR NOT EXISTS "${KOFXI_VERIFY_PROBE_DIR}/sec10.bin")
      message(FATAL_ERROR "Set both KOFXI_VERIFY_ANIMATION_RAM and KOFXI_VERIFY_PROBE_DIR (with sec10.bin)")
    endif()
    add_test(NAME kofxi.uni_animation.captured
      COMMAND kofxi_verify_uni_animation "${KOFXI_VERIFY_ANIMATION_RAM}"
        "${KOFXI_VERIFY_PROBE_DIR}" ${KOFXI_VERIFY_ANIMATION_RECORDS}
        --lifted-callees --record-modes --matrix)
    set_tests_properties(kofxi.uni_animation.captured PROPERTIES LABELS "uni;captured;requires-ram-snapshot;requires-fixture")
  endif()
endif()
# Version del juego (fase 10.5): portada del menu F2, aviso de version nueva y propiedades del EXE.
set(KOFXI_VERSION "0.9.27.1" CACHE STRING "Version de KOF XI que muestra el juego")
# Version de compatibilidad en red (version + huella de las fuentes); se recalcula en cada compilacion.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_target(kofxi_compat_id
  COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake_compat_id.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/.." "${CMAKE_CURRENT_BINARY_DIR}/compat/kofxi_compat_id.h" "${KOFXI_VERSION}"
  BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/compat/kofxi_compat_id.h" VERBATIM)
add_dependencies(kofxi_devices kofxi_compat_id)
target_include_directories(kofxi_devices PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/compat")
if(TARGET kofxi_boot)
  target_link_libraries(kofxi_boot PRIVATE kofxi_devices)
  target_compile_definitions(kofxi_boot PRIVATE KOFXI_VERSION="${KOFXI_VERSION}")
endif()

# Tests unitarios (sin datos del juego: imagenes sinteticas).
add_executable(kofxi_devices_tests
  tests/test_main.cpp tests/test_aw_cart.cpp tests/test_g1_dma.cpp tests/test_aw_flash.cpp tests/test_aw_board.cpp tests/test_sq_mmu.cpp
  tests/test_manual_overrides.cpp tests/test_returning_rte.cpp tests/test_request_irq.cpp
  tests/test_cheats.cpp tests/test_restart.cpp tests/test_crypt.cpp tests/test_socd.cpp)
target_include_directories(kofxi_devices_tests SYSTEM PRIVATE ${DREAM_ROOT_SUB}/third_party/doctest)
target_compile_definitions(kofxi_devices_tests PRIVATE
  KOFXI_DEFAULT_DECRYPTED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../decrypted")
target_link_libraries(kofxi_devices_tests PRIVATE kofxi_devices)
if(NOT TARGET kofxi_boot)
  # Sin datos del juego (GitHub Actions, una copia sin ROM) no hay codigo traducido: register_devices.cpp
  # nombra unas pocas funciones del juego, que aqui son relleno (las pruebas no las llaman).
  target_sources(kofxi_devices_tests PRIVATE tests/gen_stubs.cpp)
endif()
dream_target_defaults(kofxi_devices_tests)
add_test(NAME kofxi.devices COMMAND kofxi_devices_tests)

# El motor (engine/) ya trae integrados los cambios de KOF XI. Hasta la 9.8 eran 122 parches que
# se aplicaban al compilar sobre copias de DreamRecomp; su historial quedo en docs/historial/parches
# y la version de DreamRecomp de la que parte el motor, en engine/UPSTREAM.md.
# Scheduler gained host cache fields.
target_compile_definitions(dream_runtime PUBLIC DREAM_SCHEDULER_DEADLINE_CACHE=1)

if(TARGET dream::render_vk)
  if(WIN32 OR UNIX OR KOFXI_TEST_WINDOWS_UI)
    add_subdirectory(windows_ui)
  endif()
  add_executable(kofxi_render_capture tools/render_capture.cpp)
  target_link_libraries(kofxi_render_capture PRIVATE dream::render_vk)
  if(WIN32)
    find_package(SDL3 CONFIG REQUIRED)
    foreach(_runtime_target kofxi_render_capture)
      add_custom_command(TARGET ${_runtime_target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
          $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:${_runtime_target}>
        COMMENT "Copying SDL3 runtime beside ${_runtime_target}"
        VERBATIM)
    endforeach()
    # The viewer target is declared in the submodule directory, so its runtime
    # dependency is a separate target rather than a cross-directory POST_BUILD.
    add_custom_target(kofxi_render_view_runtime
      COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:dream_render_view>
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:dream_render_view>
      VERBATIM)
    add_dependencies(dream_render_view kofxi_render_view_runtime)
  endif()
  dream_target_defaults(kofxi_render_capture)
  add_executable(kofxi_texture_cache_tests tests/test_texture_cache.cpp)
  add_executable(kofxi_texture_parallel_tests tests/test_texture_parallel.cpp)  # 0.9.28
  target_link_libraries(kofxi_texture_parallel_tests PRIVATE dream::render_vk)
  dream_target_defaults(kofxi_texture_parallel_tests)
  add_test(NAME kofxi.texture_parallel COMMAND kofxi_texture_parallel_tests)
  set_tests_properties(kofxi.texture_parallel PROPERTIES SKIP_RETURN_CODE 77)
  add_executable(kofxi_texture_capture_bench EXCLUDE_FROM_ALL tests/bench_texture_capture.cpp)
  target_link_libraries(kofxi_texture_capture_bench PRIVATE dream::render_vk)
  dream_target_defaults(kofxi_texture_capture_bench)
  add_executable(kofxi_translucency_tests tests/test_translucency.cpp)
  target_link_libraries(kofxi_translucency_tests PRIVATE dream::render_vk)
  dream_target_defaults(kofxi_translucency_tests)
  add_test(NAME kofxi.translucency COMMAND kofxi_translucency_tests)
  set_tests_properties(kofxi.translucency PROPERTIES SKIP_RETURN_CODE 77)
  add_executable(kofxi_system_menu_tests tests/test_main.cpp tests/test_system_menu.cpp tests/test_controllers_order.cpp)
  # Compara el decodificador con la copia original de DreamRecomp, que ya no viene en el repositorio
  # (motor consolidado en la 9.8): solo se compila si alguien la deja en third_party/dream-recomp.
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/dream-recomp/render/src/texture.cpp)
  add_executable(kofxi_texture_decode_tests tests/test_main.cpp tests/test_texture_decode.cpp tests/texture_reference.cpp)
  target_include_directories(kofxi_texture_decode_tests SYSTEM PRIVATE ${DREAM_ROOT_SUB}/third_party/doctest)
  target_link_libraries(kofxi_texture_decode_tests PRIVATE dream::render)
  dream_target_defaults(kofxi_texture_decode_tests)
  add_test(NAME kofxi.texture_decode COMMAND kofxi_texture_decode_tests)
  endif()
  target_include_directories(kofxi_system_menu_tests SYSTEM PRIVATE ${DREAM_ROOT_SUB}/third_party/doctest)
  target_link_libraries(kofxi_system_menu_tests PRIVATE dream::render)
  dream_target_defaults(kofxi_system_menu_tests)
  add_test(NAME kofxi.system_menu COMMAND kofxi_system_menu_tests)
  target_link_libraries(kofxi_texture_cache_tests PRIVATE dream::render_vk)
  dream_target_defaults(kofxi_texture_cache_tests)
  add_test(NAME kofxi.texture_cache COMMAND kofxi_texture_cache_tests)
  set_tests_properties(kofxi.texture_cache PROPERTIES SKIP_RETURN_CODE 77)
endif()

# Execute emitted synthetic code to guard the continuation PC at an interrupt poll.
add_executable(kofxi_make_resume_fixture tests/make_resume_fixture.cpp)
target_link_libraries(kofxi_make_resume_fixture PRIVATE dream_translator)
set(_resume_fixture ${CMAKE_CURRENT_BINARY_DIR}/resume_fixture.cpp)
add_custom_command(OUTPUT ${_resume_fixture}
  COMMAND kofxi_make_resume_fixture ${_resume_fixture}
  DEPENDS kofxi_make_resume_fixture VERBATIM)
add_executable(kofxi_resume_tests tests/test_main.cpp tests/test_resume_poll.cpp ${_resume_fixture})
target_include_directories(kofxi_resume_tests SYSTEM PRIVATE ${DREAM_ROOT_SUB}/third_party/doctest)
target_link_libraries(kofxi_resume_tests PRIVATE dream::runtime)
dream_target_defaults(kofxi_resume_tests)
add_test(NAME kofxi.resume COMMAND kofxi_resume_tests)

# Sin datos del juego no hay kofxi_boot, pero el bucle del juego (boot_main.cpp) y la interfaz de Windows
# son lo que mas se edita: se compilan igual, sin enlazar, para que GitHub Actions avise si se rompen.
if(NOT TARGET kofxi_boot)
  add_library(kofxi_boot_check OBJECT ${DREAM_ROOT_SUB}/runtime/boot/boot_main.cpp)
  target_link_libraries(kofxi_boot_check PRIVATE dream::runtime dream::translator kofxi_devices)
  target_compile_definitions(kofxi_boot_check PRIVATE KOFXI_VERSION="${KOFXI_VERSION}")
  if(TARGET dream_render_vk)
    target_link_libraries(kofxi_boot_check PRIVATE dream::render_vk)
    target_compile_definitions(kofxi_boot_check PRIVATE DREAM_WITH_RENDERER)
  endif()
  if(TARGET dream_audio)
    target_link_libraries(kofxi_boot_check PRIVATE dream::audio)
    target_compile_definitions(kofxi_boot_check PRIVATE DREAM_WITH_AUDIO)
  endif()
  if(WIN32 AND TARGET dream_render_vk)
    target_sources(kofxi_boot_check PRIVATE windows_ui/portable_win.cpp)
    target_include_directories(kofxi_boot_check PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/windows_ui)
  endif()
  dream_target_defaults(kofxi_boot_check)
endif()

# Preparador de la ROM por consola, para el kit que compila en el PC del jugador.
add_executable(kofxi_preparar tools/kofxi_preparar.cpp)
target_include_directories(kofxi_preparar PRIVATE devices)
target_link_libraries(kofxi_preparar PRIVATE kofxi_devices)
