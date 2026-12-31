# TTPF and BCPack pipeline audit

## Result

Keep the existing CPU BCPack path as the default. The tested GPU implementation
does not match the current CPU output for every block. The comparison is between
implementations, and does not establish which differing output is native-correct.
No native export or archive writing was enabled.

## Architecture

`src/ttpf.cpp` reads RDS5/ETPF, handles stored and zlib chunks, invokes the
optional Rust BCPack bridge, computes Gfx10 mip layouts and detiles blocks.
`src/texdict.cpp` reads embedded texture data. `src/atlas.cpp` queues background
decoding, limits decoded-ahead memory, caches chunks and evicts GPU resources.
Where supported it uploads BC blocks directly for hardware texture sampling.
BCPack entropy decoding and GPU BCn texture sampling are separate operations.
The existing rendering and archive interfaces remain in place.

This audit makes fixed Huffman table initialization thread-safe and routes
signed BC4/BC5 through a signed CPU preview path instead of interpreting the
blocks as UNORM. The 8-bit preview is quantized and is not a reference for exact
floating-point GPU sampling. Synthetic regression tests cover these cases.

## Source comparison

| Project and inspected revision | Findings and limits | License |
| --- | --- | --- |
| [ttpf-viewer](https://github.com/paryzius/ttpf-viewer/tree/1da9dd83e45ef097ee46d92e122e75848e8aae5e) | `src/archive.rs`, `src/archive/xbox.rs`, `src/tile.rs`, `src/layout.rs`, `src/bcn.rs`, `src/bc6h.rs` provide independent layout and format references. Platform-specific layouts must be checked independently. | MIT |
| [bcpack-rs](https://github.com/Ahmet-Dedeler/bcpack-rs/tree/95da8ca0e27cba836b1d87df919f654d7476692a) | `src/lib.rs`, `src/format.rs`, `src/ttpf.rs`, `src/texture.rs`, `src/bc6h.rs` cover BCn reconstruction, layout and HDR. ViceWalker vendors a CPU version and uses its C ABI bridge. BC6H RGBA8 preview is tone mapped. | MIT OR Apache-2.0; retain third-party notices |
| [fast-bcpack](https://github.com/SergeAx/fast-bcpack/tree/39ae923c94978eda64f82e39b795451314700a25) | `src/lib.rs` and lane decoders use runtime SIMD selection and scalar fallback. Its table interface needs explicit compatibility checks before replacing the vendored decoder. | MIT OR Apache-2.0; retain upstream notices |
| [bcpack-gpu-hlsl](https://github.com/POMXARK/bcpack-gpu-hlsl/tree/bd5cd1ccc3ff65549a29f6a35b789ab3c94dd88e) | Shader reference for DX12 compute, including BCn and BC6H reconstruction. Shader model and driver requirements matter. | MIT OR Apache-2.0 |
| [bcpack-gpu-sdk](https://github.com/POMXARK/bcpack-gpu-sdk/tree/f571147f7f90977562c957bdf98c7cee4bccdb3e) | `src/gpu_decoder.rs`, `src/ffi.rs`, `shaders/bcpack_bcn_rans.hlsl`, `shaders/bcpack_bcn_rebuild.hlsl`, `shaders/bcpack_bc6h_rebuild.hlsl` implement compute and readback/texture paths. SDK pins a different CPU revision. Device, queue, descriptors and synchronization require integration work. | MIT OR Apache-2.0; review dependencies and notices |

The vendored Rust build requires Cargo and the MSVC toolchain. The experimental
SDK harness also uses the Windows Rust bindings and the DX12 SDK environment.
No third-party GPU implementation was incorporated into the production renderer.
Retain upstream license files and attribution for any future integration.

## Format findings

| Area | Status |
| --- | --- |
| BC1, BC3, BC4, BC5, BC7 | CPU block reconstruction exists. BC3/4/5/7 matched GPU on eight synthetic streams per format; BC1 differed on all eight against the current CPU. |
| BC6H | CPU bridge preserves compressed blocks for GPU use and offers a tone-mapped preview. The tested GPU output differed from current CPU on all eight streams. The SDK's pinned CPU rejected BC6H block rebuild, so independent correctness remains unresolved. |
| BC2 | Standard BC2 pixel decoding exists. BCPack has no separate BC2 mode in the vendored mode list. |
| Gfx10 layout | Existing CPU detiling handles mip layouts, packed tails and array/cube subresources. Different platform layouts are not assumed identical. The GPU comparison did not independently validate all layouts against native assets. |
| Color | sRGB is selected by texture usage in the atlas/shader path. Preserve linear normal/packed data. Per-shader channel semantics and typeless formats remain partially inferred. |
| HDR and normals | BC6H float data must remain in a float or native BC representation for HDR. CPU preview loses range. Normal Z reconstruction is optional and appropriate only for verified two-channel normals. Packed material channels require shader-specific evidence. |
| Async and cache | Existing CPU worker and GPU atlas caches remain active. GPU compute is isolated from production pending bit-exact validation and measured end-to-end benefit. |

## Measurements

Machine reported Intel i7-11700F and AMD Radeon RX 6750 XT. Times are
measurements from this machine, not guaranteed loading performance. The synthetic
comparison uses eight 4,096-block streams per mode. Times below are sums in ms.
GPU wall includes submission and readback, kernel time comes from SDK timing.

| Mode | CPU | GPU wall | GPU kernel | Mismatched streams |
| --- | ---: | ---: | ---: | ---: |
| BC1 | 19.845 | 49.476 | 5.637 | 8/8 |
| BC3 | 48.143 | 107.690 | 21.646 | 0/8 |
| BC4 | 16.643 | 58.214 | 14.108 | 0/8 |
| BC5 | 30.564 | 102.065 | 18.546 | 0/8 |
| BC6H | 51.975 | 172.613 | 63.085 | 8/8 |
| BC7 | 50.981 | 347.450 | 236.150 | 0/8 |

DXGI process-local memory snapshots reached approximately 324 MB during the
synthetic run. This includes SDK allocations and is not ViceWalker's VRAM usage.
Process CPU time over each complete format loop ranged from 34% to 97% of one
core, including synthetic encoding, reference decoding and GPU waits. It is
not isolated decoder utilization.

On the locally authorized Xbox graphics TTPF, a bounded sample matched for
BC3 1/1, BC5 3/3 and BC7 3/3 chunks. BC1 differed in 1/3 chunks by six bytes.
No BC4 or BC6H chunks were sampled from that file. These are chunk comparisons,
not a full texture or platform conformance test. No game assets were copied into
the repository.

The isolated fast-bcpack synthetic benchmark used 65,536 blocks and best-of
short repeated runs. Whole-decoder MB/s for SIMD versus forced scalar were
BC1 107.7/37.6, BC3 102.2/33.3, BC4 111.1/38.1, BC5 100.8/34.8,
BC6H 63.3/24.2 and BC7 59.2/24.2. These are upstream synthetic inputs,
not measurements of the production application or evidence of bit-exactness
against the vendored decoder.

The upstream SDK's eight tests passed locally, including its own batch and
texture tests. Its benchmark used different workloads for CPU and GPU, and
some BC6H comparisons use GPU output as the reference. The direct comparison
above is the relevant compatibility check.

## Reproduction and blockers

Run `research/texture_audit/run.ps1 -SdkPath <pinned-sdk-checkout>` on Windows
with Cargo and the DX12 prerequisites. Add `-LocalTtpf <authorized-file>` to
sample an existing file read-only. The harness exits nonzero on mismatches.
It does not write decoded textures. The SDK revision is checked by the script.

Before integrating GPU decoding, resolve BC1 and BC6H differences using an
independent reference, expand sample coverage, and validate complete detiled
subresources including mip tails, arrays and cube faces. Measure cold and warm
application loads, CPU utilization, GPU time and process VRAM with identical
workloads. No production end-to-end loading benchmark or PS5 conformance was
established here. A batch GPU path may be useful, but these measurements do
not establish a production speedup.

Windows Release built with the existing CPU bridge. All 11 CTest suites passed.
The synthetic CPU/GPU comparison intentionally reports failure for mismatches.
