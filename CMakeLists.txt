cmake_minimum_required(VERSION 3.20)
project(LeonidaWalker C CXX)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_library(porter_miniz STATIC
    third_party/miniz/miniz.c third_party/miniz/miniz_tinfl.c
    third_party/miniz/miniz_tdef.c third_party/miniz/miniz_zip.c)
target_include_directories(porter_miniz PRIVATE third_party/miniz)
target_compile_definitions(porter_miniz PRIVATE MINIZ_NO_ZLIB_COMPATIBLE_NAMES)

include(CTest)
find_package(Threads REQUIRED)
if(BUILD_TESTING)
  add_executable(background_jobs_tests tests/background_jobs_tests.cpp)
  target_compile_features(background_jobs_tests PRIVATE cxx_std_17)
  target_link_libraries(background_jobs_tests PRIVATE Threads::Threads)
  add_test(NAME background_jobs_tests COMMAND background_jobs_tests)
endif()
set(BCDEC_REFERENCE_DIR "" CACHE PATH "Optional local bcdec reference checkout for diagnostics")
if(BCDEC_REFERENCE_DIR AND EXISTS "${BCDEC_REFERENCE_DIR}/bcdec.h")
    add_executable(bcdec_comparison tools/bcdec_comparison.cpp src/ttpf.cpp)
    target_include_directories(bcdec_comparison PRIVATE src "${BCDEC_REFERENCE_DIR}")
    target_compile_features(bcdec_comparison PRIVATE cxx_std_17)
    if(WIN32 AND BCPACK_LIB AND EXISTS "${BCPACK_LIB}")
        target_compile_definitions(bcdec_comparison PRIVATE BCDEC_COMPARE_BCPACK)
        target_link_libraries(bcdec_comparison PRIVATE "${BCPACK_LIB}" ws2_32 userenv bcrypt ntdll advapi32 synchronization)
    endif()
endif()
option(VICEWALKER_PORTABLE_TESTS_ONLY "Build platform-independent tests without the Windows renderer" OFF)
if(VICEWALKER_PORTABLE_TESTS_ONLY)
    foreach(test studio_timeline_tests animation_preview_tests world_graphics_tests showroom_brdf_tests preview_shadow_tests texture_inspector_tests json_safety_tests)
        add_executable(${test} tests/${test}.cpp)
        target_include_directories(${test} PRIVATE src)
        target_compile_features(${test} PRIVATE cxx_std_17)
        if(BUILD_TESTING)
            add_test(NAME ${test} COMMAND ${test})
        endif()
    endforeach()
    foreach(test editor_project_tests complex_interior_tests vehicle_porter_tests)
        add_executable(${test} tests/${test}.cpp src/model_asset.cpp)
        target_include_directories(${test} PRIVATE src)
        target_compile_features(${test} PRIVATE cxx_std_17)
        if(BUILD_TESTING)
            add_test(NAME ${test} COMMAND ${test})
        endif()
    endforeach()
    target_link_libraries(vehicle_porter_tests PRIVATE porter_miniz)
    return()
endif()
if(BUILD_TESTING)
    add_executable(json_safety_tests tests/json_safety_tests.cpp)
    target_include_directories(json_safety_tests PRIVATE src)
    target_compile_features(json_safety_tests PRIVATE cxx_std_17)
    add_test(NAME json_safety_tests COMMAND json_safety_tests)
    add_executable(vehicle_porter_tests tests/vehicle_porter_tests.cpp src/model_asset.cpp)
    target_link_libraries(vehicle_porter_tests PRIVATE porter_miniz)
    target_include_directories(vehicle_porter_tests PRIVATE src)
    target_compile_features(vehicle_porter_tests PRIVATE cxx_std_17)
    add_test(NAME vehicle_porter_tests COMMAND vehicle_porter_tests)
    add_executable(safe_output_tests tests/safe_output_tests.cpp)
    target_include_directories(safe_output_tests PRIVATE src)
    target_compile_features(safe_output_tests PRIVATE cxx_std_17)
    add_test(NAME safe_output_tests COMMAND safe_output_tests)
    add_executable(secure_io_tests tests/secure_io_tests.cpp)
    target_include_directories(secure_io_tests PRIVATE src)
    target_compile_features(secure_io_tests PRIVATE cxx_std_17)
    add_test(NAME secure_io_tests COMMAND secure_io_tests)
    add_executable(studio_timeline_tests tests/studio_timeline_tests.cpp)
    target_include_directories(studio_timeline_tests PRIVATE src)
    target_compile_features(studio_timeline_tests PRIVATE cxx_std_17)
    add_test(NAME studio_timeline_tests COMMAND studio_timeline_tests)
    add_executable(animation_preview_tests tests/animation_preview_tests.cpp)
    target_include_directories(animation_preview_tests PRIVATE src)
    target_compile_features(animation_preview_tests PRIVATE cxx_std_17)
    add_test(NAME animation_preview_tests COMMAND animation_preview_tests)
    if(WIN32)
        add_executable(discord_presence_tests tests/discord_presence_tests.cpp src/discord_presence.cpp)
        target_include_directories(discord_presence_tests PRIVATE src)
        target_compile_features(discord_presence_tests PRIVATE cxx_std_17)
        target_link_libraries(discord_presence_tests PRIVATE psapi)
        target_compile_definitions(discord_presence_tests PRIVATE VICEWALKER_PRESENCE_TEST_PIPE _CRT_SECURE_NO_WARNINGS)
        add_test(NAME discord_presence_tests COMMAND discord_presence_tests)
    endif()
    add_executable(world_graphics_tests tests/world_graphics_tests.cpp)
    target_include_directories(world_graphics_tests PRIVATE src)
    target_compile_features(world_graphics_tests PRIVATE cxx_std_17)
    add_test(NAME world_graphics_tests COMMAND world_graphics_tests)
    add_executable(alpha_diagnostics_tests tests/alpha_diagnostics_tests.cpp)
    target_include_directories(alpha_diagnostics_tests PRIVATE src)
    target_compile_features(alpha_diagnostics_tests PRIVATE cxx_std_17)
    add_test(NAME alpha_diagnostics_tests COMMAND alpha_diagnostics_tests)
    add_executable(showroom_brdf_tests tests/showroom_brdf_tests.cpp)
    target_include_directories(showroom_brdf_tests PRIVATE src)
    target_compile_features(showroom_brdf_tests PRIVATE cxx_std_17)
    add_test(NAME showroom_brdf_tests COMMAND showroom_brdf_tests)
    add_executable(clothes_capture_selection_tests tests/clothes_capture_selection_tests.cpp)
    target_include_directories(clothes_capture_selection_tests PRIVATE src)
    target_compile_features(clothes_capture_selection_tests PRIVATE cxx_std_17)
    add_test(NAME clothes_capture_selection_tests COMMAND clothes_capture_selection_tests)
    add_executable(panel_layout_tests tests/panel_layout_tests.cpp)
    target_include_directories(panel_layout_tests PRIVATE src)
    target_compile_features(panel_layout_tests PRIVATE cxx_std_17)
    add_test(NAME panel_layout_tests COMMAND panel_layout_tests)
    add_executable(workspace_command_tests tests/workspace_command_tests.cpp)
    target_include_directories(workspace_command_tests PRIVATE src)
    target_compile_features(workspace_command_tests PRIVATE cxx_std_17)
    add_test(NAME workspace_command_tests COMMAND workspace_command_tests)
    add_executable(texture_inspector_tests tests/texture_inspector_tests.cpp)
    target_include_directories(texture_inspector_tests PRIVATE src)
    target_compile_features(texture_inspector_tests PRIVATE cxx_std_17)
    add_test(NAME texture_inspector_tests COMMAND texture_inspector_tests)
    add_executable(texture_decode_tests tests/texture_decode_tests.cpp src/ttpf.cpp)
    target_include_directories(texture_decode_tests PRIVATE src)
    target_compile_features(texture_decode_tests PRIVATE cxx_std_17)
    add_test(NAME texture_decode_tests COMMAND texture_decode_tests)
    add_executable(rpf9_columns_tests tests/rpf9_columns_tests.cpp)
    target_include_directories(rpf9_columns_tests PRIVATE src)
    add_test(NAME rpf9_columns_tests COMMAND rpf9_columns_tests)
    if(WIN32)
        # Prefer PowerShell 7 where installed; retain Windows PowerShell support.
        find_program(VW_TEST_POWERSHELL NAMES pwsh powershell REQUIRED)
        add_test(NAME decoded_toc_smoke COMMAND "${VW_TEST_POWERSHELL}" -NoProfile -File "${CMAKE_SOURCE_DIR}/tests/decoded_toc_smoke.ps1" -Executable "$<TARGET_FILE:LeonidaWalker>")
    endif()
    add_executable(vehicle_preview_tests tests/vehicle_preview_tests.cpp)
    target_include_directories(vehicle_preview_tests PRIVATE src)
    target_compile_features(vehicle_preview_tests PRIVATE cxx_std_17)
    add_test(NAME vehicle_preview_tests COMMAND vehicle_preview_tests)
    add_executable(preview_hdr_tests tests/preview_hdr_tests.cpp src/preview_hdr.cpp)
    target_include_directories(preview_hdr_tests PRIVATE src)
    target_compile_features(preview_hdr_tests PRIVATE cxx_std_17)
    add_test(NAME preview_hdr_tests COMMAND preview_hdr_tests)
    add_executable(preview_shadow_tests tests/preview_shadow_tests.cpp)
    target_include_directories(preview_shadow_tests PRIVATE src)
    target_compile_features(preview_shadow_tests PRIVATE cxx_std_17)
    add_test(NAME preview_shadow_tests COMMAND preview_shadow_tests)
    add_executable(texture_dictionary_tests tests/texture_dictionary_tests.cpp src/texdict.cpp)
    target_include_directories(texture_dictionary_tests PRIVATE src)
    target_link_libraries(texture_dictionary_tests PRIVATE ole32 windowscodecs)
    add_test(NAME texture_dictionary_tests COMMAND texture_dictionary_tests)
    add_executable(synthetic_resource_tests tests/synthetic_resource_tests.cpp)
    target_include_directories(synthetic_resource_tests PRIVATE src)
    target_compile_features(synthetic_resource_tests PRIVATE cxx_std_17)
    add_test(NAME synthetic_resource_tests COMMAND synthetic_resource_tests)
    add_executable(native_collision_tests tests/native_collision_tests.cpp)
    target_include_directories(native_collision_tests PRIVATE src)
    target_compile_features(native_collision_tests PRIVATE cxx_std_17)
    add_test(NAME native_collision_tests COMMAND native_collision_tests)
    add_executable(editor_project_tests tests/editor_project_tests.cpp src/model_asset.cpp)
    target_include_directories(editor_project_tests PRIVATE src)
    target_compile_features(editor_project_tests PRIVATE cxx_std_17)
    add_test(NAME editor_project_tests COMMAND editor_project_tests)
    add_executable(complex_interior_tests tests/complex_interior_tests.cpp src/model_asset.cpp)
    target_include_directories(complex_interior_tests PRIVATE src)
    target_compile_features(complex_interior_tests PRIVATE cxx_std_17)
    add_test(NAME complex_interior_tests COMMAND complex_interior_tests)
    add_executable(sky_lighting_tests tests/sky_lighting_tests.cpp src/sky.cpp)
    target_include_directories(sky_lighting_tests PRIVATE src)
    target_compile_features(sky_lighting_tests PRIVATE cxx_std_17)
    add_test(NAME sky_lighting_tests COMMAND sky_lighting_tests)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # tek başına çalışan .exe

set(IMGUI ${CMAKE_SOURCE_DIR}/third_party/imgui)

# ray traced shadows: the compute shader (shader model 6.5, inline ray queries) is compiled by dxc from the
# Windows SDK into a header; dxil.dll next to dxc signs it
find_program(DXC_EXE dxc HINTS "$ENV{WindowsSdkVerBinPath}/x64" "$ENV{WindowsSdkBinPath}/$ENV{WindowsSDKVersion}/x64" REQUIRED)
add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/rt_shadow_cs.h
    COMMAND ${DXC_EXE} -nologo -T cs_6_5 -E main -O3 -Vn g_rtShadowCS -Fh ${CMAKE_BINARY_DIR}/rt_shadow_cs.h ${CMAKE_SOURCE_DIR}/src/rt_shadow.hlsl
    DEPENDS ${CMAKE_SOURCE_DIR}/src/rt_shadow.hlsl
    COMMENT "dxc rt_shadow.hlsl")
add_executable(LeonidaWalker WIN32
    src/collision_gpu.cpp src/editor_world.cpp src/model_asset.cpp src/project_textures.cpp
    src/editor_selection.cpp src/preview_hdr.cpp
    src/main.cpp src/discord_presence.cpp
    src/ttpf.cpp
    src/mesh_view.cpp
    src/rpf9_ui.cpp src/atlas.cpp src/world_view.cpp src/sky.cpp src/clouds.cpp src/ao.cpp src/bloom.cpp src/rain.cpp src/lamps.cpp src/rt_shadow.cpp src/d3d12_layer.cpp src/rpf9.cpp src/places.cpp src/native_mesh.cpp src/special.cpp src/world_index.cpp src/timecycle_files.cpp src/pso.cpp src/readers.cpp src/texdict.cpp src/service.cpp src/effects.cpp src/rig.cpp src/clothes.cpp src/clothes_data.cpp src/hair.cpp
    ${CMAKE_BINARY_DIR}/rt_shadow_cs.h
    src/app.rc
    ${IMGUI}/imgui.cpp
    ${IMGUI}/imgui_draw.cpp
    ${IMGUI}/imgui_tables.cpp
    ${IMGUI}/imgui_widgets.cpp
    ${IMGUI}/backends/imgui_impl_win32.cpp
    ${IMGUI}/backends/imgui_impl_dx11.cpp
)
set_target_properties(LeonidaWalker PROPERTIES OUTPUT_NAME ViceWalker)
set_source_files_properties(src/app.rc PROPERTIES OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/vicewalker.ico;${CMAKE_CURRENT_SOURCE_DIR}/docs/images/discord/vicewalker-512.png")
target_include_directories(LeonidaWalker PRIVATE src ${IMGUI} ${IMGUI}/backends ${CMAKE_BINARY_DIR})
target_compile_definitions(LeonidaWalker PRIVATE UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
target_compile_options(LeonidaWalker PRIVATE /utf-8 /W3 /bigobj)

target_link_libraries(LeonidaWalker PRIVATE porter_miniz d3d11 d3d12 dxgi pdh d3dcompiler windowscodecs ole32 shell32 comdlg32)
target_link_options(LeonidaWalker PRIVATE /MANIFEST:NO /MAP)

# Encrypted tables and files (crypt.h). Its own small library: its headers need C++20. Without the folder the bridge does this part.
option(VICEWALKER_REQUIRE_ARCHIVE_READER "Require the separately supplied archive reader" OFF)
if(VICEWALKER_REQUIRE_ARCHIVE_READER AND NOT EXISTS "${CMAKE_SOURCE_DIR}/third_party/rpf9crypt/CMakeLists.txt")
    message(FATAL_ERROR "The separately supplied third_party/rpf9crypt reader is missing. Its source, license and version are not included in this repository.")
endif()
add_library(leonida_crypt STATIC src/crypt.cpp)
target_compile_options(leonida_crypt PRIVATE /utf-8 /W3)
if(EXISTS ${CMAKE_SOURCE_DIR}/third_party/rpf9crypt/CMakeLists.txt)
    message(STATUS "Archive reader: local third_party/rpf9crypt")
    add_subdirectory(third_party/rpf9crypt)
    target_compile_definitions(leonida_crypt PRIVATE LW_CRYPT)
    target_link_libraries(leonida_crypt PRIVATE rpf9crypt)
    target_link_libraries(LeonidaWalker PRIVATE delayimp)
    target_link_options(LeonidaWalker PRIVATE /DELAYLOAD:unicorn.dll)     # the program starts without it too
    rpf9crypt_copy_runtime(LeonidaWalker)
else()
    message(STATUS "Archive reader: unavailable (cached tables only)")
endif()
target_link_libraries(LeonidaWalker PRIVATE leonida_crypt)
# Native animation decoder (MIT-licensed rage9-re). Cargo has no external dependencies.
find_program(VW_CARGO cargo REQUIRED)
set(VW_ANIM_TARGET "${CMAKE_BINARY_DIR}/rage9-cargo")
set(VW_ANIM_LIB "${VW_ANIM_TARGET}/release/vicewalker_anim.lib")
add_custom_command(OUTPUT "${VW_ANIM_LIB}"
  COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${VW_ANIM_TARGET}" "${VW_CARGO}" build --release --locked
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/third_party/rage9_anim"
  DEPENDS third_party/rage9_anim/Cargo.toml third_party/rage9_anim/Cargo.lock
          third_party/rage9_anim/src/lib.rs third_party/rage9_anim/src/anim.rs third_party/rage9_anim/src/rpf9.rs
  VERBATIM)
add_custom_target(vw_anim_build DEPENDS "${VW_ANIM_LIB}")
add_dependencies(LeonidaWalker vw_anim_build)
if(BUILD_TESTING)
  add_test(NAME native_animation_decoder_tests
    COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${VW_ANIM_TARGET}"
            "${VW_CARGO}" test --release --locked --manifest-path "${CMAKE_SOURCE_DIR}/third_party/rage9_anim/Cargo.toml")
endif()
target_link_libraries(LeonidaWalker PRIVATE "${VW_ANIM_LIB}" ws2_32 userenv bcrypt ntdll advapi32 synchronization)
target_sources(LeonidaWalker PRIVATE src/native_animation_ui.cpp src/media_workspace.cpp)
set(VW_MEDIA_TARGET "${CMAKE_BINARY_DIR}/media-cargo")
set(VW_MEDIA_LIB "${VW_MEDIA_TARGET}/release/vicewalker_media.lib")
file(GLOB_RECURSE VW_BINK_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/third_party/bink2_decoder/src/*.rs")
add_custom_command(OUTPUT "${VW_MEDIA_LIB}"
  COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${VW_MEDIA_TARGET}" "${VW_CARGO}" build --release --locked
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/third_party/media_bridge"
  DEPENDS third_party/media_bridge/Cargo.toml third_party/media_bridge/Cargo.lock
          third_party/media_bridge/src/lib.rs third_party/bink2_decoder/Cargo.toml ${VW_BINK_SOURCES}
  VERBATIM)
add_custom_target(vw_media_build DEPENDS "${VW_MEDIA_LIB}")
add_dependencies(LeonidaWalker vw_media_build)
# Isolated read-only GTA V YFT/YTD conversion helper.
set(VW_NATIVE_TARGET "${CMAKE_BINARY_DIR}/vehicle-native-cargo")
set(VW_NATIVE_EXE "${CMAKE_BINARY_DIR}/vicewalker-vehicle-native.exe")
file(GLOB_RECURSE VW_NATIVE_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tools/vehicle-native/src/*.rs")
add_custom_command(OUTPUT "${VW_NATIVE_EXE}"
  COMMAND "${VW_CARGO}" build --release --locked --manifest-path "${CMAKE_SOURCE_DIR}/tools/vehicle-native/Cargo.toml" --target-dir "${VW_NATIVE_TARGET}"
  COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${VW_NATIVE_TARGET}/release/vicewalker-vehicle-native.exe" "${VW_NATIVE_EXE}"
  DEPENDS tools/vehicle-native/Cargo.toml tools/vehicle-native/Cargo.lock ${VW_NATIVE_SOURCES}
  VERBATIM)
add_custom_target(vw_native_build DEPENDS "${VW_NATIVE_EXE}")
add_dependencies(LeonidaWalker vw_native_build)
if(BUILD_TESTING)
  add_test(NAME vehicle_native_tests COMMAND "${VW_CARGO}" test --release --locked
    --manifest-path "${CMAKE_SOURCE_DIR}/tools/vehicle-native/Cargo.toml" --target-dir "${VW_NATIVE_TARGET}")
endif()

target_link_libraries(LeonidaWalker PRIVATE "${VW_MEDIA_LIB}" winmm)
if(BUILD_TESTING)
  add_test(NAME media_decoder_tests COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${VW_MEDIA_TARGET}"
    "${VW_CARGO}" test --release --locked --manifest-path "${CMAKE_SOURCE_DIR}/third_party/media_bridge/Cargo.toml")
  add_executable(media_core_tests tests/media_core_tests.cpp)
  target_include_directories(media_core_tests PRIVATE src)
  target_compile_features(media_core_tests PRIVATE cxx_std_17)
  add_test(NAME media_core_tests COMMAND media_core_tests)
endif()

# İsteğe bağlı BCPack + BC6H çözücüsü: bcpack-rs (MIT OR Apache-2.0), build.bat tarafından derlenir
if(BCPACK_LIB AND EXISTS "${BCPACK_LIB}")
    target_compile_definitions(LeonidaWalker PRIVATE TTPF_HAVE_BCPACK)
    target_link_libraries(LeonidaWalker PRIVATE "${BCPACK_LIB}" ws2_32 userenv bcrypt ntdll advapi32 synchronization)
    message(STATUS "BCPack: ${BCPACK_LIB}")
else()
    message(STATUS "BCPack: yok (cargo bulunamadı)")
endif()

# testing aid: a copy of Microsoft's Direct3D 12 with its checks (d3d12_layer.cpp)
if(DEFINED ENV{DX12_DEBUG_COPY})
    target_compile_definitions(LeonidaWalker PRIVATE DX12_DEBUG_COPY=$ENV{DX12_DEBUG_COPY})
endif()
