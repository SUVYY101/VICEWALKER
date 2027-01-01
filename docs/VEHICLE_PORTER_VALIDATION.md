# Vehicle Porter validation

## Implemented and verified

- Windows x64 Release build succeeded. All 26 CTest suites passed, including
  Vehicle Porter tests for OBJ/GLB round trips, transforms, package integrity,
  texture dependencies, ZIP extraction, traversal rejection and cancellation.
- Python ZIP helper tests passed. Blender 4.2.3 converted original synthetic
  FBX and BLEND fixtures to GLB. Experimental decimation produced two separate
  GLBs. The Blender GLB was opened in the application and visually inspected.
- The actual application screenshots in `docs/images/vehicle-porter` show
  overview, material edits, wireframe, component pivots, collision overlay
  and Blender round trip. All use original synthetic geometry.
- A 180-second CPU stress run completed 3,865 imports, saves and reopens across
  synthetic sports, sedan, SUV, pickup and motorcycle fixtures. Sampled
  private memory peaked at 5.1 MiB and ended at 4.7 MiB. This was a core
  processing test, without the graphics application running inside the test.

## Hardware and preview measurement

The machine reported an Intel i7-11700F and AMD Radeon RX 6750 XT. A short
1600 × 900 application preview run sampled approximately 194.6 MiB peak
private memory, 125.1 MiB working set and 117 MiB dedicated GPU memory.
These process measurements include the rest of ViceWalker. Sampling was
coarse and another capture briefly ran concurrently. They are not a
production vehicle throughput or VRAM budget benchmark.

## Experimental

Rigid component transforms, a box collision proxy and center-of-mass
metadata are portable project features. Decimation is an optional Blender
helper. The preview is a depth-tested CPU raster with a Direct3D texture
upload. Transparency sorting and material lighting are approximate.

## Partial or unsupported

- Native YFT/YTD import and GTA VI serialization remain unavailable.
- Full skeletons, skin weights, native hierarchy, physics, native collision
  integration, material baking and integrated LOD management remain incomplete.
- Ultra Showroom texture/HDR parity, 4K/8K photography, interior cameras and
  turntables are not implemented in the Porter preview.
- No authorized production vehicle corpus was supplied. Screenshots and
  stress results cover synthetic fixtures. Thermal monitoring, device-removal
  testing and extended GPU stress remain outstanding.
- Cancellation is checked between stages and ZIP entries. The existing
  OBJ/glTF parser cannot be interrupted mid-parse.
- The project format uses FNV-1a checks for accidental corruption. The
  downloadable candidate archive has a separate SHA-256 checksum.

## Reproduction

Install Visual Studio 2022 C++ tools, Windows SDK with DXC, CMake and Rust
Cargo. Run `build.bat` from the source root with a short writable
`BUILD_DIR` if needed. Run `ctest --test-dir <build-directory> -C Release
--output-on-failure`. The optional Blender bridge requires Blender and
Python 3.9+ for the command-line wrapper. In-app FBX/BLEND import requires
only the selected Blender executable and the packaged bridge script.

The package script is `tools/package-vehicle-porter.ps1`. It requires the
same Rust dependency cache used for the build to collect license notices.
It creates a new private directory, ZIP and SHA-256 file.
