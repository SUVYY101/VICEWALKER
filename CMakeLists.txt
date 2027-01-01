cmake_minimum_required(VERSION 3.20)
project(LeonidaWalker CXX)

include(CTest)
if(BUILD_TESTING)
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
    add_test(NAME decoded_toc_smoke COMMAND powershell -NoProfile -File "${CMAKE_SOURCE_DIR}/tests/decoded_toc_smoke.ps1" -Executable "$<TARGET_FILE:LeonidaWalker>")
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
target_compile_options(LeonidaWalker PRIVATE /utf-8 /W3)
target_link_libraries(LeonidaWalker PRIVATE d3d11 d3d12 dxgi pdh d3dcompiler windowscodecs ole32 shell32 comdlg32)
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
