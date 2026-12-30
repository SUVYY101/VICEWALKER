# Character preview

The current implementation is described in Phase 67 below. Earlier sections record historical experiments. The Clothes preview uses the existing D3D11 rendering interface within the application, while the world renderer uses DirectX 12.

Development by suvyy.

The Clothes viewer uses a separate material shader from the world viewer. Previously it used a fixed wrapped diffuse term and a fixed power highlight. The preview now supports GGX highlights, a wrapped diffuse approximation for identified skin, a low-roughness highlight for the eye category, and optional fabric sheen. The fabric selector is a manual preview override. It does not identify native fabric types.

Normal mapping reconstructs an orthonormal tangent frame from position and UV derivatives, including mirrored UV handedness. Hair continues to use the existing strand renderer and its material tables. Cutout edges can use alpha-to-coverage on the multisampled preview target.

The lighting presets change the directional light and environment approximation. Exposure, field of view, tone mapping and custom light direction are adjustable. The optional ground uses a radial contact approximation based on body bounds. There is no shadow map, screen-space ambient occlusion, full subsurface scattering or physically traced corneal reflection in this preview. Eye shading uses a single surface approximation. No native material fields are inferred from texture channels.

The renderer leaves original assets and outfit data untouched. Compare the same outfit, camera and lighting before and after changes. The supplied screenshots are visual references and do not establish a reproducible camera transform. GPU timings and RX 6750 XT measurements require a live run on the target hardware.

## Local comparison

On the AMD Radeon RX 6750 XT, Lucia outfit 1 was captured at camera
`-1.35,0.06,3.6,0,0,-0.1` with Original lighting in both runs. The legacy
comparison reconstructs the previous lighting and tangent calculation.
The captures and raw CSVs are in the local ViceWalker-character-comparison
folder. No game assets are included in the repository.

Each run collected 120 preview samples after a 30-frame warmup. Results are
single-run measurements and include the application's frame pacing.

| Measurement | Legacy | PBR |
| --- | ---: | ---: |
| Mean frame time | 7.222 ms | 7.262 ms |
| 95th percentile frame time | 10.122 ms | 9.877 ms |
| Mean preview CPU time | 0.197 ms | 0.204 ms |
| Mean preview GPU time | 3.926 ms | 3.979 ms |
| Local GPU memory reported by DXGI | 263 MiB | 263 MiB |

GPU timestamps cover the preview render and resolve. DXGI memory is process
local-segment usage, including other application resources. GPU utilization
percentage and sustained performance across other outfits were not measured.
The preview benchmark is opt-in through `TTPF_CLOTHES_BENCH` set to a CSV path.
Use `TTPF_CLOTHES_LEGACY=1` for the legacy comparison.

## Hair coverage follow-up

Filtered hair coverage reduces subpixel strand dropout using screen-space coverage and multisample selection. Toggle it in preview lighting to compare with legacy sampling. Hair now follows preview lighting and exposure. Skin wrap and eye reflections remain approximations. Hair cards and source geometry can still produce artifacts.

Matching Lucia close-ups were captured with the same camera, outfit and lighting. The comparison isolates hair sampling. These captures do not establish full temporal stability across camera motion.

## Coverage and reflection follow-up

Generated hair strands use geometry and a strand shading model, so they do not sample a hair alpha mip chain. Their filtered coverage now uses a stable per-strand random threshold. Geometry edges can still shimmer during motion. Mesh textures use an 8x anisotropic sampler with mip filtering where mip levels are available. The eye reflection is a procedural softbox and sky approximation. Eyelid shadowing and full subsurface scattering remain unimplemented.

The Windows Release build and five regression suites passed. A live Lucia preview rendered successfully. A temporal camera-motion benchmark has not been completed.

## Lighting experiment

The preview uses a procedural sky and directional light approximation, with roughness-dependent reflections. It does not load HDR environment maps. The filmic option applies a fitted curve. Skin scattering remains a wrapped-light approximation and normal-map detail is retained with variance-based roughness filtering.

Experimental screen-space occlusion reconstructs positions from preview depth. Layered meshes showed visible bands in local captures even after a sampling revision. It is off by default. Reliable contact shadows and physical subsurface scattering remain unverified. The Windows build and five regression suites passed.

## Phase 62 comparison

![Matched lighting comparison](character-previews/phase62-comparison.png)

[Complete rendering history](character-previews/all-rendering-comparisons.png) · [Sampled hair motion](character-previews/hair-motion-comparison.gif)

The preview accepts user-authorized Radiance RGBE .hdr equirectangular images in -Y +X orientation. It prepares a 64 × 32 atlas with six GGX roughness levels and cosine-weighted diffuse irradiance. Loading and convolution run asynchronously. Use Preview lighting to load, rotate, adjust intensity, disable or unload the environment. The local comparison used an original synthetic studio HDR.

The depth-based occlusion experiment includes a depth-aware 5 × 5 bilateral composite. Layered surfaces still produce bands around the neck and clothing. It remains disabled by default. Transparent hair is not a reliable depth occluder. Full subsurface scattering and independent eyelid shadows remain unverified.

Matched camera: -1.35,0.06,1.25,0,0,0.65, Lucia outfit 1. Single runs of 120 samples after warmup on the RX 6750 XT produced mean preview GPU times of 4.236 ms for #61, 4.264 ms for #62 without HDR, 4.321 ms with HDR and 4.386 ms with HDR and experimental AO. Frame pacing was approximately 6.06 ms in all runs. These measurements precede the final hair sampler correction and do not establish sustained performance.

Hair comparison used five matching yaw samples from -1.366 to -1.334 radians in 0.008 increments. Mean grayscale absolute difference in the hair region after best integer translation was 5.659 for legacy coverage and 4.086 for filtered coverage, on an 8-bit scale. Raw differences were 6.435 and 6.092. This includes real motion and shading changes and is not a pure shimmer measurement. The animated comparison contains sampled views, not continuous video.

Local captures, CSVs, synthetic HDR and comparison sheets are in F:\\GAMESS\\ViceWalker-character-comparison. Original game assets were not changed.

## Phase 66 — Character rendering fidelity

![Eight-way character comparison](character-previews/phase66-all-comparison.png)

![Eight-way face comparison](character-previews/phase66-face-comparison.png)

Development by suvyy.

The Clothes preview now renders a fitted 1024² directional depth map for visible mesh parts, with 3×3 PCF in Natural and 5×5 in High Fidelity. Alpha-tested mesh parts participate. Procedural hair strands retain their existing strand lighting and coverage filtering and do not cast into this map. Legacy uses the previous lighting path. Presets are in Preview lighting. Individual controls remain available.

Jewelry categories receive a metallic Fresnel approximation with roughness-aware reflections. This is a preview classification, and some accessories may need the toggle disabled. HDR environments can be loaded in Preview lighting. Without one, the renderer uses its procedural environment. Clothing saturation is reduced slightly in the preview only. Fabric roughness and sheen remain manual choices. Skin scattering is a wrapped-light approximation. Eye and eyelid appearance depends on mesh shadow coverage.

Matched Lucia outfit 1 captures and the comparison sheet are stored locally in F:\GAMESS\ViceWalker-character-comparison\phase66-comparison.png. The synthetic studio HDR was supplied for all runs. Legacy uses its original lighting path and does not sample the HDR. Original game assets were not modified or included in the repository.

### RX 6750 XT measurements

Each row contains 120 samples after warmup. The shadow, metal, skin, sheen and hair rows use High Fidelity with only the named feature disabled. These are single runs and frame pacing and background activity can affect results. VRAM is DXGI process local-segment usage, including other resources.

| Configuration | Samples | Frame ms | CPU ms | GPU ms | VRAM MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| legacy | 120 | 6.819 | 0.248 | 4.861 | 286.8 |
| natural | 120 | 6.061 | 0.293 | 4.065 | 286.8 |
| high | 120 | 6.097 | 0.303 | 4.159 | 286.8 |
| shadow | 120 | 6.089 | 0.239 | 4.109 | 286.8 |
| metal | 120 | 6.212 | 0.303 | 4.250 | 286.8 |
| skin | 120 | 6.495 | 0.309 | 4.426 | 286.8 |
| sheen | 120 | 6.539 | 0.304 | 4.593 | 286.8 |
| hair | 120 | 6.415 | 0.309 | 4.419 | 286.8 |

The complete eight-way sheet is at F:\GAMESS\ViceWalker-character-comparison\phase66-all-comparison.png. Raw CSVs and matching captures are in the local comparison folder. The benchmark measures the complete preview pass. Native shader parity, physically based volumetric skin scattering, transparent hair shadow casting and temporal stability under continuous camera movement remain unverified. Experimental screen-space occlusion remains off by default.


Close-up comparison: F:\GAMESS\ViceWalker-character-comparison\phase66-face-comparison.png

## Phase 67 — Character rendering refinement

The preview shadow pass now uses light-space geometry without the camera-dependent layer depth offset. Receiver-plane depth correction accounts for the sampled texel center, with geometric-normal bias and weighted filtering. An initial lower-bias experiment produced visible striping and was rejected. The final bias reduced the striping in the inspected Lucia close-up. Remaining contact edges and layered geometry still need inspection under other lighting.

Skin scattering no longer adds direct light inside shadowed regions. The preview retains normal-map detail and uses a restrained scattering approximation. Hair shading stabilizes end-on strand normals and broadens subpixel highlights in filtered presets. Global clothing desaturation was removed. Metallic jewelry remains a category-based approximation and depends on the environment. Natural remains the default. Experimental occlusion stays off.

The [matched body](character-previews/phase67-compare-body.png), [face](character-previews/phase67-compare-face.png) and [profile](character-previews/phase67-compare-side.png) sheets compare the Phase 66 executable and the current build. Captures use Lucia, Jason, cs_tal_kb and cs_tal_sr with the same outfit, camera and synthetic studio HDR. They are editor captures of locally available assets. The original archives were not changed.

### RX 6750 XT measurements

Windows, i7-11700F, RX 6750 XT, same viewport and studio HDR. Baseline and Natural use a fixed camera and 120 samples after warmup. Orbit and zoom use deterministic continuous camera paths and 360 samples. GPU time covers the preview pass, while frame time includes application pacing. VRAM is peak process local-segment usage in MiB. FPS is 1000 divided by mean frame milliseconds. The 1% low uses the mean of the slowest 1% of frames. These are single runs and small differences can reflect scheduling and frame pacing.

| Run | Samples | Mean frame ms | P99 ms | FPS | 1% low FPS | Mean GPU ms | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| cs_tal_kb-baseline | 120 | 6.415 | 12.84 | 155.9 | 76.7 | 4.736 | 284.5 |
| cs_tal_kb-natural | 120 | 6.819 | 12.996 | 146.7 | 76.6 | 5.099 | 284.5 |
| cs_tal_kb-orbit | 360 | 6.229 | 12.817 | 160.5 | 75.2 | 4.507 | 284.5 |
| cs_tal_kb-zoom | 360 | 6.06 | 6.638 | 165 | 148.7 | 4.166 | 284.5 |
| cs_tal_sr-baseline | 120 | 6.096 | 10.741 | 164 | 92.6 | 4.134 | 295 |
| cs_tal_sr-natural | 120 | 6.647 | 12.341 | 150.4 | 80.4 | 4.563 | 295 |
| cs_tal_sr-orbit | 360 | 6.542 | 13.087 | 152.9 | 76.3 | 4.669 | 295 |
| cs_tal_sr-zoom | 360 | 6.297 | 13.095 | 158.8 | 75.5 | 4.801 | 295 |
| jason-baseline | 120 | 6.077 | 9.424 | 164.6 | 103 | 4.299 | 282.8 |
| jason-natural | 120 | 6.057 | 8.633 | 165.1 | 110.7 | 4.321 | 282.8 |
| jason-orbit | 360 | 6.077 | 11.267 | 164.5 | 86.8 | 4.411 | 282.8 |
| jason-zoom | 360 | 6.062 | 8.994 | 165 | 101.4 | 4.473 | 282.8 |
| lucia-baseline | 120 | 6.061 | 11.47 | 165 | 63.8 | 4.093 | 286.8 |
| lucia-natural | 120 | 6.061 | 11.028 | 165 | 90.6 | 4.163 | 286.8 |
| lucia-orbit | 360 | 6.078 | 11.457 | 164.5 | 86.5 | 4.207 | 286.8 |
| lucia-zoom | 360 | 6.087 | 11.383 | 164.3 | 86.1 | 4.352 | 286.8 |

Raw captures and CSVs are stored locally in the ViceWalker-character-comparison/phase67 folder. Motion runs exercise rendering during rotation and zoom. They do not quantify pixel-level shimmer. The static comparison is not proof of improvement for every character. The cs_tal_sr glasses remain opaque-looking and some jewelry appears partly occluded by clothing. No native material parity is established.

Windows Release built and all seven CTest suites passed. Native export remains disabled.
