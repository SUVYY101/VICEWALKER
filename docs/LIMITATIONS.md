# Known limitations

## World graphics candidate

- New controls reuse existing lighting and shading infrastructure. Native shader semantics and weather parity remain unverified.
- Cascaded raster shadows, local contact-hardening shadows, world reflection probes and SSR remain outstanding. Ray-traced sun shadows require supported hardware.
- Temporal AA with disocclusion, world depth of field, water-body differentiation, shoreline foam and underwater rendering remain outstanding. Supersampling increases rendering cost.
- Texture residency and LOD scheduling are unchanged. Anisotropic filtering does not load missing mips.
- A 1080p four-sample world capture passed. Full 4K/8K world capture, per-effect comparisons and all requested locations remain unvalidated. High-resolution capture may be refused by the memory budget check.
- The 300-frame downtown Cinematic run measured 76.59 FPS average and 54.10 FPS 1% low on an i7-11700F / RX 6750 XT. Results vary by scene and settings; no matched performance improvement is established.
- Original archives remain read-only and native export is disabled. See [world graphics audit](WORLD_GRAPHICS_OVERHAUL.md).
Development by suvyy.

## Current showroom and turntable limits

- The [Toros GIF](TURNTABLE_CAPTURE.md) uses explicit blue preview paint and experimental wheel fitting. GIF quantization reduces color precision.
- Native paint, trim, lens and glass mappings remain unverified. Preview assignments can affect unrelated surfaces.
- Showroom reflections, shadows and ambient occlusion are approximations. Large captures have memory and texture-residency limits.
- The turntable GIF is generated from a captured frame sequence using a separate script. The application’s turntable rotates the camera live.
- Original archives remain read-only and native export is disabled. See also [capture details](TURNTABLE_CAPTURE.md).


## Texture Inspector

GPU BCPack reconstruction remains unvalidated for production. Cube arrays and unverified layouts are unsupported. Native channel meanings remain dependent on metadata. See [validation and limits](TEXTURE_INSPECTOR.md).

## Phase 80 — Native vehicle dependencies

The installed compact cache lacks auxiliary JOAATs. Offline import requires a matching authorized decoded TOC. Synthetic cache restoration passes, but all six local vehicle probes still stop at the missing auxiliary index. Native paint, tint and finish mappings and matched visual comparisons remain unverified. See [Phase 80 research](PHASE80_VEHICLE_RESEARCH.md).

## Phase 79 — Native vehicle material assignments

The local compact TOC cache omits auxiliary JOAAT values. The optional archive reader was absent from the tested build, so the six-vehicle dependency chain could not be independently validated. Vehicle previews retain source texture interpretation without the former automatic body-paint fallback. Primary and secondary paint selection, fixed material behavior and matching visual comparisons remain unverified. See [the research report](VEHICLE_MATERIAL_RESOLUTION.md).

## Phase 73 — Experimental wheel fit

The optional fit estimates placement from bone centers and physics bounds.
It selects the first matching recipe references, which may differ from the
active configuration. Native turn flags, offsets, scaling, brake assembly
and full wheel material interpretation remain unverified. The diagnostic
images are geometry-only renders, not native runtime screenshots.
Estimated tires use a dark preview colour fallback. Native tire shading remains unverified.
Live viewer checks confirmed visible fitted wheels on Akane and Toros.
Exact native orientation, brake alignment and front/rear scale differences
still require independent validation. Native export remains disabled.

## Phase 72 — Wheel assembly

Toros and Akane rim and tire resources resolve, but their separate native
placements and scales remain unverified. The new rigid-weight fitting path
produced zero wheel parts for these two vehicles. Brake material separation
and active configuration selection remain open. See
[wheel research](VEHICLE_WHEEL_ASSEMBLY.md).

## Phase 70 — Vehicle assembly

Body paint now appears on tested Akane and Toros previews. Wheel assembly, glass, liveries, native paint finish parameters and complete texture bindings remain incomplete or unverified. The texture atlas index covers supported local TTPF stores. See [vehicle viewer notes](VEHICLE_VIEWER.md).

Vehicle inspection reports decoded geometry and bindings. Complete assembly requires verified component references and transforms. Wheels, interiors, lights and collision associations remain unverified. The local archive probe returned no indexed rows, so matched screenshots and Toros/Dominator measurements are pending an archive-capable build. Thumbnails remain geometry-only.

1. **Native export** — Original archives remain read-only. LWResource and LWRS are editor-owned formats. Native game serialization and compatibility are unverified and export is disabled.
2. **Resource graph** — Indexes project resources and references. It does not yet scan all native archives or resolve every native dependency and unknown field.
3. **Map collections** — Streaming margins are visualization settings. They do not change native streaming behavior.
4. **Interior previews** — Room lights affect nearby project materials. They do not reproduce the full native lighting system. Containment and visibility checks are geometric warnings.
5. **Performance** — The full-world 5,001-entity samples measured about 28–30 FPS. The isolated synthetic room reached about 128 FPS with native world geometry and grass excluded. Complex authored interiors need further profiling.
6. **Models and materials** — Static triangle meshes and supported material slots are available. Character animation preview supports matching skeletal channels in the Animation workspace. General model animation, morph targets and complete shader graphs remain unsupported.
7. **Resource descriptions** — Other descriptions can be imported for inspection and re-export. Archetype descriptions can create project archetypes. Descriptions do not contain model geometry.
8. **Uploads** — Project uploads are paced and bounded. Some publishing and texture work remains on the viewport thread.

9. **Native research** — Synthetic texture metadata and VWSF serialization tests do not prove native compatibility. The texture name-block interpretation differs from SixNG's documented layout. No independent native fixture or runtime test has resolved it. See [the compatibility matrix](RESOURCE_COMPATIBILITY_MATRIX.md).

10. **Character fidelity** — Mesh shadow maps exclude procedural hair strands. Skin scattering and eye reflections remain approximations. Jewelry metalness is a category-based preview override, and accurate HDR reflections require a supplied environment. Layered-mesh occlusion remains experimental and off by default. Native shader parity is unverified.
11. **Character backend** — The existing Clothes preview uses D3D11 interfaces alongside the DirectX 12 world renderer. A dedicated DX12 character pass remains unimplemented.
12. **Accessory materials** — Experimental eyewear transmission and packed-map interpretation are off by default. Native channel meanings, watch display states and reflection probes remain unverified. Transparent parts use object sorting and sRGB-space blending. See [the material investigation](ACCESSORY_MATERIAL_RESEARCH.md).

## Resolved or reduced limitations

1. ✅ **Character switching** — Asynchronous loads now clear stale outfits and retain the selected character.
2. ✅ **Character discovery** — Matching model hashes recover names such as `cs_tal_kb`. Unresolved hashes are hidden by default and can be shown explicitly.
3. ✅ **Character mesh shadows** — Filtered directional self-shadowing is available in Natural and High Fidelity. Procedural strands remain excluded.
4. ✅ **Jewelry reflections** — A roughness-aware metallic preview is available for jewelry categories. Native material classification remains unverified.
5. ✅ **Clothing appearance** — Global desaturation was removed in Phase 67. Fabric sheen remains a manual preview setting.
6. ✅ **Character comparison** — Three presets, matched comparison images, GPU timings and VRAM measurements are available. Seven regression suites passed in Phase 66.
7. ✅ **Shadow refinement** — Phase 67 corrected light-space depth and sampled-texel bias. Contact edges and layered meshes can still show artifacts.
8. **Motion validation** — Orbit and zoom benchmarks exercise continuous movement. Pixel-level temporal shimmer remains unquantified. Single-run timings vary with frame pacing.

See [ROADMAP.md](ROADMAP.md) for planned work and [CHANGELOG.md](CHANGELOG.md) for history.

## Phase 69 — Vehicles
The browser currently covers models matched to existing paint kits. Native component semantics, vehicle-specific shaders, contact shadows and advanced customization remain unverified. See [vehicle viewer](VEHICLE_VIEWER.md).

## Vehicle assembly research

Phase 71 exposes read-only recipe references and supported fragment bounds.
Complete wheel fitting, verified movable components, native glass/light
interpretation and matched screenshots across the requested vehicle classes
remain unverified. Hardware frame-time and VRAM comparisons are outstanding.
See [vehicle viewer notes](VEHICLE_VIEWER.md).

The Phase 71 live Akane check verified recipe references and four fragment bounds. Candidate resource paths require further validation. No wheel fitting or verified moving components are enabled. The eight passing regression suites do not establish native material parity.

## Phase 76 — Vehicle showroom

Native vehicle paint parameters, glass transmission, lens emission and
interior shader interpretation remain partially verified. Studio reflections
and footprint shadows are presentation approximations. Wheel fitting remains
experimental and off by default. Thumbnail materials use available diffuse
textures and a representative paint colour where a supported kit exists.
Native export remains disabled. See [validation](VEHICLE_SHOWROOM.md).

## Vehicle Porter candidate

Native YFT/YTD import and GTA VI export are unavailable. Skinning, complete hierarchy, LOD generation, native physics and Ultra Showroom parity are unverified or unsupported. See VEHICLE_PORTER_RESEARCH.md.

## Vehicle Porter Phase 4

Component motion and material interpretation are experimental. Skinned deformation and native GTA VI export remain unsupported. One complex vehicle was tested. See VEHICLE_PORTER_PHASE4_VALIDATION.md for acceptance gaps.
