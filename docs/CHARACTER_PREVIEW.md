# Character preview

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
