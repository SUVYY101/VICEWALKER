# World graphics overhaul — local candidate

## Scope and baseline

The stable executable remains untouched. This candidate extends the existing
world renderer and keeps native asset data read-only. No changes have been
published.

The baseline was captured from the main executable with the downtown camera
at (-1100, -1130, 960), yaw 46, pitch -31. Additional camera coordinates come
from tools/shots/cameras.txt. Captures use the locally configured game files.

## Pipeline audit

| Area | Existing implementation | Candidate changes |
| --- | --- | --- |
| Materials | world_view.cpp contains native material decoding, GGX lighting, normal maps, layered surfaces and Fresnel shading | Native bindings unchanged |
| Lighting | sky.cpp and timecycle_files.cpp supply sun, sky, exposure and weather data; lamps.cpp handles local lights | Optional exposure and white-balance adjustments |
| Shadows | rt_shadow.cpp provides optional DXR sun shadows; other shadow approximations remain in the world shader | Presets select RT only when supported |
| Atmosphere | sky.cpp and clouds.cpp implement atmospheric and volumetric cloud passes | Cloud and fog controls exposed |
| Water | world_view.cpp contains water composition, refraction and animated surface shading | Existing implementation retained |
| Occlusion | ao.cpp uses depth and normals to gather sky visibility | Adjustable radius and 2/4/8-line quality |
| Post processing | bloom.cpp performs HDR bloom, grading and tone mapping | Optional sharpening, contrast and saturation; tone mapping retained when bloom is disabled |
| Streaming | atlas.cpp, world_index.cpp and native_mesh.cpp handle streaming and resource interpretation | Existing decoder and resource paths retained |
| Capture | WorldView already supports GPU readback and asynchronous PNG encoding for model previews | World/interior clean PNG capture using real output dimensions and sample accumulation |

## Controls

Open Settings > World graphics. Quality presets change render scale,
anisotropy, AO, clouds, bloom and optional ray-traced shadows. Individual
controls override the preset. The settings are saved in rpf9_settings.ini.
World/interior photo capture supports 1080p, 1440p, 4K, 8K and custom sizes,
with 1/4/8/16 samples and a GPU budget check. Open World first. Captures
hold the camera while accumulating. High-resolution captures can be refused
when the GPU budget is insufficient.

## Validation

Windows Release and CTest results are recorded in the accompanying local
handoff. The world_graphics_tests suite checks preset bounds and photo
dimensions. The opt-in TTPF_WORLD_PHOTO_TEST integration test captures a
1920 x 1080 four-sample world photo and writes a result file.

The local evidence folder is named ViceWalker-world-overhaul under the
user's temporary directory. It contains matched before/after viewport
captures and GPU timing logs where available. Screenshots include locally
loaded game content and should remain local unless explicitly authorized.

## Remaining work

- New cascaded raster shadows, contact-hardening local shadows and improved
  interior light transport remain unimplemented.
- Dedicated world reflection probes, SSR, new water-body classification,
  shoreline foam, underwater rendering and new cloud integration are not
  independently implemented in this candidate.
- Temporal AA with motion/disocclusion history and world depth of field
  remain unimplemented. Render scale provides spatial supersampling only.
- Native texture residency and LOD scheduling are unchanged. The new
  anisotropy control changes sampler filtering, not residency.
- Interior exposure transitions and native shader/packed-channel semantics
  require further validation. No native rendering parity is claimed.
- Full 4K/8K world capture, all requested locations, per-effect visual
  comparisons, 1% lows and long-duration hardware benchmarks remain to be
  validated. Existing coordinates cover downtown, marina, wetlands and two
  interior views. Other requested locations need verified camera coordinates.
- The build uses the available cached-table archive path. The optional
  rpf9crypt reader is absent from this build environment.
## Local validation results

- Windows Release build succeeded. CTest passed 18/18.
- Loaded downtown benchmark, Cinematic preset, 300 frames after warmup:
  76.59 FPS average, 54.10 FPS 1% low, 13.057 ms mean frame,
  12.353 ms world CPU time, 417.3 draws/frame, 3296.7 MiB private RAM,
  1259.7 MiB local GPU usage. i7-11700F / RX 6750 XT.
- Actual 1920x1080 four-sample world photo capture passed.
- Matched downtown, marina, wetlands, hall and kitchen viewport captures
  were collected. Per-effect comparisons and complete location coverage
  remain outstanding. These are local assets and should remain private.
- GPU timestamp logs are available for inspection. The benchmark is a
  single candidate run and does not establish a performance improvement.

## Cinematic gallery comparison

Actual candidate captures and the reference comparison sheet are in
[images/cinematic-world](images/cinematic-world). The four GIFs and MP4s use
18 real frames captured in the running Windows candidate at the Cinematic
preset. They are 960×540 camera studies. The 4K downtown still is a separate
3840×2160 four-sample capture.

The [comparison sheet](images/cinematic-world/reference-comparison.jpg) places
the previous gallery on the left and the new candidate on the right. The
mini golf landmark, marina and kitchen match the reference subject closely.
The harbour shows the same ship and skyline with different framing. The
skyline, beach, cloud layer, wetlands sun and downtown street viewpoints
remain approximate. Original camera paths and weather settings were unavailable.
The day and night candidate street images share a camera position.
The comparison uses one representative still per animated reference.

These are local captures. Review the media and game-content permissions before
publishing. The existing reference files remain available under film and img.