# Jaxe clothing research

## Scope and provenance

Inspected public Jaxe main at commit
`8d4199947e09fcd1dbc4774f83466129e13ae43d`. The repository is GPL-3.0.
No Jaxe code or shader files were incorporated. Its replacement-shader README
describes HLSL written by hand or from translations of title programs. Treat
those files and any game-derived material separately from the project license.

## Findings

Jaxe is a runtime graphics and compatibility layer. The source search for
`tattoo`, `tintablepattern`, `tintmaskmap` and `ped_standard_muv` did not
find a standalone character overlay compositor or clothing material decoder.
This does not establish how a historical build fixed the reported issue.

- [Replacement shader README](https://github.com/JaxeMaster/Jaxe/blob/8d4199947e09fcd1dbc4774f83466129e13ae43d/shaders/replace/README.md#replacement-shaders)
  describes replacing translated programs by hash. It does not identify a
  Lucia jacket compositor.
- [Shader cache documentation](https://github.com/JaxeMaster/Jaxe/blob/8d4199947e09fcd1dbc4774f83466129e13ae43d/docs/shader-cache-and-frame-analysis.md)
  describes runtime shader reuse and frame analysis.
- [Descriptor handling](https://github.com/JaxeMaster/Jaxe/blob/8d4199947e09fcd1dbc4774f83466129e13ae43d/crates/jaxe-gpu/src/descriptor.rs#L846-L875)
  normalizes descriptor descriptions, including array views. It does not
  establish a clothing-specific array slice or binding.
- [Render target handling](https://github.com/JaxeMaster/Jaxe/blob/8d4199947e09fcd1dbc4774f83466129e13ae43d/crates/jaxe-gpu/src/barriers.rs#L4846-L4865)
  distinguishes array render targets. [Frame labels](https://github.com/JaxeMaster/Jaxe/blob/8d4199947e09fcd1dbc4774f83466129e13ae43d/crates/jaxe-game/src/hooks.rs#L1780)
  include G-buffer decals, without establishing a character decal pass.
- [Shader hash mapping](https://github.com/JaxeMaster/Jaxe/blob/8d4199947e09fcd1dbc4774f83466129e13ae43d/crates/jaxe-shader/src/emit/by_hash.rs#L1278-L1284)
  names head ray-tracing resolve programs. These are not evidence of
  clothing graphics compositing.

## ViceWalker comparison and local evidence

In `src/clothes.cpp`, `Face` and `Cloth` sample fabric layers in the
pixel shader. `Bind` supplies separate SRVs and `src/clothes_data.cpp`
resolves garment presets. There is no separate character decal render target
in this path. Jaxe's public source does not establish that such a target is
required for this jacket.

The local Lucia test used `jacketracer_fr1_003_slim_o_hl_long`, shader
`39ddb9ca`, preset `14ba1704`. Its resolved bindings included material ID,
normal and both specular textures. The preset had three mask textures in
slot 7 and no full-colour print texture. Another kit referenced colour hash
`d2288f458ac8c7e2`, absent from the local atlas index at the time of the
test. These observations do not identify the reference screenshot's exact
kit or prove that the missing hash contains its logos.

The existing local experiment compares vertex sub-material IDs and the
primary specular colour blend with the documented SixNG material description.
The rendered jacket remained black in the test capture. Native colour,
decal placement and exact reference-kit matching remain unverified.

## Next validation

Identify the reference's exact kit and state, resolve its texture dependencies
and inspect its per-slot masks and UVs. Compare matching authorized captures
before enabling a new decal pass or assuming an array slice. Keep game archives
read-only and native export disabled.
