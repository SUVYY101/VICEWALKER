# Known limitations

Development by suvyy.

1. **Native export** — Original archives remain read-only. LWResource and LWRS are editor-owned formats. Native game serialization and compatibility are unverified and export is disabled.
2. **Resource graph** — Indexes project resources and references. It does not yet scan all native archives or resolve every native dependency and unknown field.
3. **Map collections** — Streaming margins are visualization settings. They do not change native streaming behavior.
4. **Interior previews** — Room lights affect nearby project materials. They do not reproduce the full native lighting system. Containment and visibility checks are geometric warnings.
5. **Performance** — The full-world 5,001-entity samples measured about 28–30 FPS. The isolated synthetic room reached about 128 FPS with native world geometry and grass excluded. Complex authored interiors need further profiling.
6. **Models and materials** — Static triangle meshes and supported material slots are available. Animation, skinning, morph targets and complete shader graphs remain unsupported.
7. **Resource descriptions** — Other descriptions can be imported for inspection and re-export. Archetype descriptions can create project archetypes. Descriptions do not contain model geometry.
8. **Uploads** — Project uploads are paced and bounded. Some publishing and texture work remains on the viewport thread.

9. **Native research** — Synthetic texture metadata and VWSF serialization tests do not prove native compatibility. The texture name-block interpretation differs from SixNG's documented layout. No independent native fixture or runtime test has resolved it. See [the compatibility matrix](docs/RESOURCE_COMPATIBILITY_MATRIX.md).

10. **Character fidelity** — Mesh shadow maps exclude procedural hair strands. Skin scattering and eye reflections remain approximations. Jewelry metalness is a category-based preview override, and accurate HDR reflections require a supplied environment. Layered-mesh occlusion remains experimental and off by default. Native shader parity is unverified.
11. **Character backend** — The existing Clothes preview uses D3D11 interfaces alongside the DirectX 12 world renderer. A dedicated DX12 character pass remains unimplemented.
12. **Accessory materials** — Experimental eyewear transmission and packed-map interpretation are off by default. Native channel meanings, watch display states and reflection probes remain unverified. Transparent parts use object sorting and sRGB-space blending. See [the material investigation](docs/ACCESSORY_MATERIAL_RESEARCH.md).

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
