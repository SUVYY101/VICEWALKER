# Texture and Material Inspector

Open TTPF Textures, or use Inspect in the material bindings of Model, Vehicles, or the worn clothing context menu. The inspector shows the originating material and binding when available. Hashes and unknown channel meanings remain visible.

## Preview and export

Select a mip, array slice or cube face, and use fit, wheel zoom and pan to inspect pixels. Channel modes include RGB, alpha, individual channels, and normal visualization. Linear/sRGB controls affect display. BC6H exposure is applied to the preview only. PNG captures the displayed image, including display adjustments. DX10 DDS exports the original reconstructed compressed blocks with the available mip chain, slices and cube faces, independently of preview settings. DDS export is for authorized textures.

## Verification

- Release build and all 12 CTest suites passed.
- Synthetic tests cover DDS headers, half floats, color conversion, signed BC4/BC5 and alpha.
- Independent Rust TTPF parsing compared exported DDS payloads byte for byte on local BC1, BC5, BC6H and BC7 samples, including mip chains, 32- and 48-slice arrays and a six-face cube.
- A BC6H sample changed 18,692 preview pixels between exposure settings while its DDS remained byte-identical.
- Forty rapid requests were checked against a direct decode of the final selection. Navigation was checked through the shared request handoff using real indexed resources for Vehicles, Clothes and Model. Individual mouse clicks in all three workspaces were not independently exercised.
- A live DX12 smoke test switched three 2048-square textures eight times and checked old preview buffers and GPU views were released. Adapter local usage was 137,101,312 bytes at peak and 120,324,096 after release. These are process/driver aggregate readings and may include deferred allocations.

## Limits

The CPU path remains the default. GPU BCPack reconstruction is not integrated as a validated production backend; BC1 and BC6H differences remain under investigation. See [the pipeline audit](TEXTURE_PIPELINE_AUDIT.md). Cube arrays and unverified platform layouts remain unsupported. The normal visualization reconstructs Z for display; it does not establish native shader semantics. Raw format and channel interpretation depend on available metadata. DDS export is synchronous and has a size limit. Original archives remain read-only and native resource writing stays disabled.

## Reproduction

Run the Release CTest suite from the configured build directory. The executable also supports --export-dds, --inspector-smoke, --inspector-hdr-smoke, --inspector-navigation and --inspector-gpu-smoke for targeted local checks. The isolated Rust harness in research/texture_audit supports --verify-dds for independent payload comparison. Use authorized local inputs and keep generated asset exports outside the repository.
