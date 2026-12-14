# This presentation profile is shipped on Windows. Linux QA can exercise the same code.
target_compile_definitions(dream_render PUBLIC KOFXI_WINDOWS_UI=1)
target_include_directories(dream_render_vk PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_sources(dream_render_vk PRIVATE player_display.cpp portable_profile.cpp lodepng/lodepng.cpp)
target_compile_definitions(dream_render_vk PRIVATE LODEPNG_NO_COMPILE_ENCODER LODEPNG_NO_COMPILE_DISK)

target_link_libraries(dream_render_vk PRIVATE dream::toml)
if(WIN32)
  # config/kofxi.toml de fabrica dentro del EXE: si falta, se vuelve a crear (fase 10.5).
  set(_toml "${CMAKE_CURRENT_SOURCE_DIR}/../../packaging/windows/config/kofxi.toml")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_toml}")
  file(READ "${_toml}" KOFXI_DEFAULT_TOML)
  file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/kofxi_default_toml.h"
       CONTENT "#pragma once\n// Generado desde packaging/windows/config/kofxi.toml\nstatic const char kKofxiDefaultToml[] = R\"KOFXITOML(@KOFXI_DEFAULT_TOML@)KOFXITOML\";\n"
       @ONLY)
endif()
if(UNIX AND TARGET kofxi_boot)
  target_sources(kofxi_boot PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/portable_win.cpp")
endif()
if(WIN32 AND TARGET kofxi_boot)
  target_sources(kofxi_boot PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/portable_win.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/version.rc")
  target_link_libraries(kofxi_boot PRIVATE comdlg32)  # elegir kofxi.zip la primera vez (fase 10.5)
  # 9.13: en Windows el programa se llama KOFXI.exe, como en el port PS2 (el target sigue siendo kofxi_boot).
  set_target_properties(kofxi_boot PROPERTIES OUTPUT_NAME "KOFXI")
  set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/version.rc" APPEND PROPERTY OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/kofxi.ico")
  target_include_directories(kofxi_boot PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
  if(MSVC)
    target_link_options(kofxi_boot PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
  else()
    target_link_options(kofxi_boot PRIVATE -Wl,--subsystem,windows -Wl,--entry,mainCRTStartup)
  endif()
endif()

set(overlay_header "${CMAKE_CURRENT_BINARY_DIR}/kofxi_overlay_frag.h")
add_custom_command(OUTPUT "${overlay_header}"
    COMMAND "${DREAM_GLSLC}" --target-env=vulkan1.1 -O -mfmt=c -o "${overlay_header}.inc" "${CMAKE_CURRENT_SOURCE_DIR}/overlay.frag"
    COMMAND "${CMAKE_COMMAND}" "-DIN=${overlay_header}.inc" "-DOUT=${overlay_header}" "-DSYM=kofxi_overlay_frag"
            -P "${DREAM_ROOT_SUB}/render/cmake/wrap_spirv.cmake"
    DEPENDS overlay.frag "${DREAM_ROOT_SUB}/render/cmake/wrap_spirv.cmake"
    VERBATIM)
add_custom_target(kofxi_desktop_overlay DEPENDS "${overlay_header}")
add_dependencies(dream_render_vk kofxi_desktop_overlay)
target_include_directories(dream_render_vk PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

add_executable(kofxi_portable_profile_tests EXCLUDE_FROM_ALL ../tests/test_portable_profile.cpp)
target_link_libraries(kofxi_portable_profile_tests PRIVATE dream_render_vk)
