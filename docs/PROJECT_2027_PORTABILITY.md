# Project 2027 portability plan

## Verified boundary

The portable-only CMake configuration builds ten test executables without the Windows application. All ten passed with MSVC at the v1-readiness checkpoint. A GCC and Clang portable CI matrix has been configured but has not yet run on Linux. WSL reports that the Linux subsystem is not installed on the validation machine. A Linux compiler and runtime test remain outstanding.

Configure with `-DVICEWALKER_PORTABLE_TESTS_ONLY=ON`, build, then run CTest. This mode does not build ViceWalker or validate a graphics backend.

## Migration order

1. Run the portable tests under GCC and Clang on a Linux host. Record compiler versions, sanitizer results and any filesystem or floating-point differences.
2. Extract resource parsing and project serialization into library targets. Keep file access read-only and preserve existing format fixtures. Separate Win32 shell dialogs, image codecs and process diagnostics behind platform adapters.
3. Define renderer interfaces for buffers, textures, samplers, pipelines, command submission and synchronization. Keep the Direct3D implementation working during extraction. Use explicit ownership and deferred destruction for in-flight resources.
4. Add a Vulkan backend for a single textured triangle, then indexed meshes and depth. Compile shaders to SPIR-V and validate descriptor layouts against shader reflection.
5. Implement texture uploads and mip residency with staging buffers, transfer barriers and bounded eviction. Test BC formats, array layers, cube faces and HDR range against the CPU reference.
6. Add world rendering, shadow maps and postprocessing. Match cameras and settings against Windows captures and inspect motion and image differences.
7. Integrate the Dear ImGui platform and Vulkan renderer backends, then validate input, resizing, DPI and shutdown. Test Discord IPC and local filesystem adapters on Linux.
8. Run the full regression suite and extended GPU soak on at least one Linux system. Publish compatibility results only after a successful native build and runtime test.

## Current boundaries

The production renderer uses Direct3D and DXGI, and the application relies on Windows imaging and shell APIs. The separately supplied archive reader is absent from this checkout. Native resource writing remains disabled. No Vulkan backend or Linux executable is currently provided.

Project and complex interior tests now reserve temporary directories through std::filesystem and build without the Win32 process ID API. This was validated on Windows only.
