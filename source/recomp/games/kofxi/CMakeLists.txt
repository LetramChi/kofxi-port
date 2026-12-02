# KOF XI Atomiswave (spike). Raw EPR payload, no IP.BIN/GDI. See kofxi.toml.
dream_add_game(kofxi TITLE "KOF XI (Atomiswave)")

# Translate once, then split the generated functions into compile-sized units. This keeps the
# runtime optimization level while letting the build compile independent groups in parallel.
# MSVC needs the same split: one 5700-function unit overflows the object-file section limit
# (fatal error C1128) and cannot be compiled as a single translation unit.
if(TARGET kofxi_boot)
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  set(_kofxi_gen ${CMAKE_CURRENT_BINARY_DIR}/gen)
  set(_kofxi_part_count 16)
  set(_kofxi_parts)
  foreach(_part RANGE 0 15)
    if(_part LESS 10)
      set(_part_name "0${_part}")
    else()
      set(_part_name "${_part}")
    endif()
    list(APPEND _kofxi_parts ${_kofxi_gen}/kofxi_part_${_part_name}.cpp)
  endforeach()
  # The idle-skip hooks (devices/kofxi_idle.cpp) go into the translated unit before it is split.
  add_custom_command(
    OUTPUT ${_kofxi_parts}
    COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_SOURCE_DIR}/scripts/apply_idle_hooks.py
      ${_kofxi_gen}/kofxi.cpp ${_kofxi_gen}/kofxi_hooked.cpp
    COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_SOURCE_DIR}/scripts/split_generated_unit.py
      ${_kofxi_gen}/kofxi_hooked.cpp ${_kofxi_gen}/kofxi_part --parts ${_kofxi_part_count}
    DEPENDS ${_kofxi_gen}/kofxi.cpp
      ${CMAKE_SOURCE_DIR}/scripts/apply_idle_hooks.py
      ${CMAKE_SOURCE_DIR}/scripts/split_generated_unit.py
    COMMENT "Splitting generated KOF XI code into ${_kofxi_part_count} compile units"
    VERBATIM)
  get_target_property(_kofxi_sources kofxi_boot SOURCES)
  list(REMOVE_ITEM _kofxi_sources ${_kofxi_gen}/kofxi.cpp)
  list(APPEND _kofxi_sources ${_kofxi_parts})
  set_property(TARGET kofxi_boot PROPERTY SOURCES ${_kofxi_sources})
  # -O3 is GNU/Clang only; MSVC's Release configuration already uses /O2.
  if(NOT MSVC)
    set_source_files_properties(${_kofxi_parts} PROPERTIES COMPILE_OPTIONS "-O3")
  endif()
endif()

# Windows reserva 1 MB de pila al hilo principal donde Linux da 8 MB. El arranque del juego
# necesita mas y el proceso muere con STATUS_STACK_OVERFLOW (0xC00000FD) antes del primer frame.
# Se reservan 16 MB: es direccion virtual reservada, no memoria comprometida.
if(MSVC AND TARGET kofxi_boot)
  target_link_options(kofxi_boot PRIVATE /STACK:16777216)
  target_link_options(kofxi_boot PRIVATE "/MAP:${CMAKE_CURRENT_BINARY_DIR}/kofxi_boot.map")
endif()

if(WIN32 AND DREAM_RENDERER AND TARGET dream_render_vk AND TARGET kofxi_boot)
  find_package(SDL3 CONFIG REQUIRED)
  add_custom_command(TARGET kofxi_boot POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:kofxi_boot>
    COMMENT "Copying SDL3 runtime beside kofxi_boot"
    VERBATIM)
endif()
