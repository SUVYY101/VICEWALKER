# LeonidaWalker 0.3.0 integration audit

Development by suvyy. Upstream by Atlantic1929.

## Scope and approach

Compared upstream tag v0.3.0 (ad74224919cebc2064a7717c1709e9c650ca1cb4)
with ViceWalker at f83348b and its existing uncommitted workspace fixes.
The development branch is dev/lead-v030-integration. No upstream merge or
source-tree replacement was performed. Upstream's MIT notice is retained in
LICENSE and NOTICES.md. OpenVI-derived readers retain their separate attribution.

The upstream release splits src into core, formats, materials, world, render,
shaders, ui and characters. Its world/UI and renderer changes overlap heavily
with ViceWalker's editor. Moving files wholesale would remove project editing,
collision rendering, interior tools, DCC bridges and workspace integration.
The existing layout and project formats are retained.

## Findings

| Area | Status in this branch |
|---|---|
| Normal and tangent decoding | Ported the upstream packed 0x29 tangent reconstruction and mirrored handedness into the existing native mesh reader. Separate tangent streams remain preferred. Synthetic tests cover wide and narrow encodings and handedness. |
| Materials | Existing reader already carries many layer, palette, normal and gloss parameters. The tangent fix enables normal maps on additional supported meshes. Full upstream material parity is unverified. |
| Terrain tessellation | Deferred. Upstream uses hull/domain shaders, patch topology and four height maps. ViceWalker's render bindings do not yet implement this pass. |
| Parallax occlusion | Deferred. Upstream's March/DeepOne/DeepTwo/DeepGround require validated height, UV and per-material constants and additional shader bindings. |
| LOD materials | Existing LOD selection and material pipeline retained. Upstream world-space far-ground normals, second-layer weights and separate far-building tangents require targeted validation. |
| Alpha-tested ray shadows | Deferred. Current acceleration structures force opaque triangles. Upstream requires alpha-mask textures, per-triangle metadata, non-opaque instances and fence-safe lifetime management. |
| Translucency and clouds | Ported upstream's adaptive cloud marching steps to reduce missing distant layers through thin veils. Material-dependent transmission is deferred pending verified parameter mapping. |
| Source restructuring | Reviewed and intentionally not adopted. Existing editor, DCC, workspace and persistence paths remain in place. |

## Validation and limits

Windows Release build and all five CTest suites passed. Live viewport picking,
selection bounds and a move-gizmo drag were exercised in the integrated build.
The normal reconstruction tests use synthetic packed words. Visual correctness
across the full set of native materials remains unverified.

The local RX 6750 XT was sampled at the default loaded aerial camera, sunny,
with the same window layout. Windows process and GPU counters were sampled
12 times per build, excluding the first sample from averages. Baseline was
ViceWalker f83348b; the integrated build includes the existing workspace fixes.

| Metric | Before | After |
|---|---:|---:|
| CPU, percent of total logical processors | 14.16 | 14.37 |
| Maximum GPU engine utilization, percent | 89.13 | 86.10 |
| Dedicated GPU memory, MiB | 1770.20 | 1799.70 |
| Process working set, MiB | 2487.46 | 2428.40 |
| HUD snapshot FPS / frame time | 82 / 12.2 ms | 85 / 11.8 ms |

Raw counter samples are in `docs/benchmarks/`. HUD values are snapshots,
not frame-time distributions. Cloud animation and streaming can vary. This
single scene does not establish a performance improvement. Street-level,
dense interiors, GPU timestamps and sustained percentiles remain unverified.
The final build also passed a live entity pick, move-gizmo drag and undo.
Upstream's published RTX 4070 Laptop measurements do not establish RX performance.

Native export remains disabled. Game archives remain read-only.

## Follow-up on LOD materials

The reader now recognizes the upstream `structure_lod_wetness` bump and
specular slots. These feed the existing tangent-normal and metallic/roughness
paths when the required streams and textures are available. Far-ground
world-space normals, second-layer gloss and the far-building blue palette mask
remain unimplemented. Visual fidelity on native LOD scenes still needs testing.
Terrain tessellation, parallax, transmission and alpha-tested ray shadows
remain deferred. Existing RT shadows already have an on/off setting.

## Material follow-up, entry 53

The current branch adds distant-ground world-space normal and gloss sampling,
including the second layer where its textures and vertex colors are available.
Single-layer PXM height marching is optional and defaults off. Thin-surface
transmission is separately configurable. These paths are adaptations of the
upstream shader, with native material coverage and visual parity still unverified.
Far-ground transmission maps and distant-building blue-channel palette masks
were added in entry 54. Second-layer gloss now binds to the distant-ground
shader. These paths still need native scene comparisons.

Terrain tessellation still requires hull/domain shader support and patch topology
in the DirectX 12 compatibility layer. Alpha-tested ray shadows still require
per-triangle UV and alpha texture metadata, non-opaque acceleration structures
and candidate-hit alpha testing. Current shadows treat triangles as opaque.
Neither feature is enabled or represented by a nonfunctional setting.

Windows Release built and all five CTest suites passed. Automated tests do not
validate native shader appearance. The rebuilt executable loaded and rendered
the world in a live smoke test. Individual material variants were not visually
validated. No new comparative performance claim is made.
