# Texture and material research

Development by suvyy.

## Verified locally

The synthetic version 5 dictionary fixture exercises the actual texdict::List reader for one 2D texture, a name stored directly at the pointer, dimensions, DXGI ID, mip count, hash and pixel address. Truncating the record is rejected. This verifies the implementation against a constructed fixture only.

The reader has format-size cases for DXGI 10, 24, 28, 29, 34, 41, 49, 54, 56, 61, 65, 71, 72, 74, 77, 78, 80, 83, 87, 95, 98 and 99. A format-size case does not guarantee a working pixel decoder. BC support depends on the build. Pixel conversion and mip tiling require independent reference images. The default preview reads mip 0 and slice 0. Volume and array behavior is not independently verified.

## Public comparison

[SixNG texture research](https://github.com/holdmysocks/SixNG/blob/10cc6e2ec3758e4aa696a745a72b6f85ad8af9ca/crates/sixng-core/src/texture.rs) describes matching dimension, format and mip offsets. Its name interpretation reads a C string eight bytes into a name block. The current ViceWalker list reader reads from the pointer directly. This discrepancy is unresolved. Do not change the reader globally until authorized samples distinguish these layouts.

[SixNG material research](https://github.com/holdmysocks/SixNG/blob/10cc6e2ec3758e4aa696a745a72b6f85ad8af9ca/crates/sixng-core/src/material.rs) describes shader-specific packed channels, palettes and multilayer variants. Treat those interpretations as external evidence. Shader names alone do not prove channel semantics.

## Current limits

* Native export uses representative per-part tint in some OBJ paths. Per-vertex palette indexing and placement variations are not faithfully preserved in every export.
* Project texture upload distinguishes sRGB from linear. Native color-space handling and normal-map green-channel conversion need reference-image tests across the renderer and DCC export.
* Material blending, terrain masks, roughness and metallic channel assignments remain shader-specific. Unknown metadata should be retained where the current structures permit it.
* Do not infer array, cube or mip-tail layout from dimensions alone. Compare original synthetic patterns and authorized reference output for each format.

## Failed or blocked experiments

The metadata fixture is insufficient to verify the researched name-block convention or native pixel fidelity. No independently labeled native fixture was supplied to this audit. No in-game or DCC pixel comparison was performed. No native palette or material writer was attempted.

## Pixel-level follow-up

Synthetic RGBA8 and BGRA8 tests exercise the current 4x4 untile path and channel conversion. A two-mip fixture checks the current packed-tail interpretation. The mip offsets were derived from the existing implementation, so this is a regression check rather than independent proof of the native layout.

A synthetic 16-texel linear palette differs from the current untile result. SixNG describes one-row palettes as linear. Together with the +8 name-block diagnostic, this identifies two specific hypotheses for authorized reference testing. Neither behavior was changed without native evidence.

Script natives are a separate subject from native asset resources. Script hashes and handler databases do not establish texture, drawable, collision or MLO serialization compatibility. No script handlers or external database code were imported.
