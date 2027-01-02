# Development roadmap

## Vehicle Porter Phase 2

- Implemented — portable configuration analysis, showroom comparison and experimental color baking.
- Next — authorized vehicle acceptance, source skeleton preservation, native import research and donor fitting.
- Plan Ped Porter separately. Native writing remains disabled.

## World graphics follow-up

- Completed locally — World graphics controls, presets, persistence, spatial supersampling, adjustable post-processing and AO, and World/Interior photo capture. Release CTest passed 18/18.
- Next — Implement stable cascaded raster shadows, foliage casting and local contact shadows. Validate against matched loaded scenes.
- Investigate world reflection probes and SSR, water classification and shoreline transitions, interior lighting and exposure transitions.
- Implement temporal AA with motion and disocclusion handling and optional world depth of field.
- Improve texture residency and LOD scheduling with verified native data. Preserve the CPU decoder and native material interpretation.
- Validate 4K/8K captures, remaining locations and individual effect toggles. Benchmark matched presets, streaming and GPU timings across supported hardware.

See [world graphics audit](WORLD_GRAPHICS_OVERHAUL.md) and [limitations](LIMITATIONS.md). The candidate remains local pending review.
Development by suvyy.

## Showroom and workspace follow-up

- Completed a deterministic 48-frame turntable capture and [Toros GIF](TURNTABLE_CAPTURE.md). The Windows Release passed 16 regression suites.
- Validate native paint-kit assignments, glass and lens bindings independently across vehicles.
- Verify active wheel recipes, attachment transforms and front/rear scales before promoting experimental fitting.
- Resolve missing positioned clothing graphics using verified outfit metadata and matched captures.
- Continue texture residency, capture memory and device-loss validation.


## Phase 80 — Vehicle dependency validation

- Obtain authorized full TOCs matching the local archive version and validate their provenance.
- Verify variation and common material mappings independently, then test paint configurations across the six vehicles.
- Capture matched views before enabling native paint assignments. See [research](PHASE80_VEHICLE_RESEARCH.md).

## Phase 79 — Vehicle material validation

- Obtain an authorized full TOC and verify both hash namespaces and cached restoration against an independent reader.
- Verify each variation table and its common material definitions, then establish shader-specific vertex and paint configuration mappings.
- Validate multiple colors and matched views on the six requested vehicles before enabling native paint assignment.

## Phase 73 — Experimental wheel fit

- Completed an optional, default-off physics-bound fit for resolved rim and tire resources.
- Live-tested the experimental preview on Akane and Toros. Verify active recipe alternatives, attachment transforms and independent native scale fields before enabling verified assembly.

## Completed

1. ✅ World editor — Selection, transforms, project persistence and undo/redo.
2. ✅ Collision editor — Native previews, picking, editing and project persistence.
3. ✅ DX12 collision pass — Instanced rendering, culling and adaptive budgets.
4. ✅ OBJ material export — MTL and available diffuse textures.
5. ✅ Custom model importer — Nondestructive project assets with validation.
6. ✅ Archetype editor — Project bounds, LOD and resource associations.
7. ✅ Interior editor — Rooms, portals, entity sets and collision associations.
8. ✅ DCC interchange — Blender and 3ds Max project round trips and tool panels.
9. ✅ Project Explorer — Resource navigation, property inspection and validation.
10. ✅ Project materials — Texture references, previews and viewport shading.
11. ✅ Advanced resource tools — Project dependency graphs, map collections, portal normals and containment checks.
12. ✅ Character preview fidelity — Filtered mesh shadows, jewelry reflection approximation and three preview presets.

## Remaining

Phase 73 wheel follow-up — Verify active recipe selection, native wheel
scale and attachment transforms. Validate Toros and Akane from multiple
angles against physics bounds, then extend validation to motorcycles and
vehicles with different front and rear wheel sizes.

1. ⬜ Extend read-only native resource indexing and verify additional fields against authorized fixtures.
2. ⬜ Improve full-world performance and profile more camera positions and authored interiors.
3. ⬜ Validate native resource serialization, relocation and alignment independently before enabling export.
4. ⬜ Expand DCC and interior regression coverage with complex original assets.
5. ⬜ Validate character material classification and shadow quality across more outfits and lighting environments.

See [LIMITATIONS.md](LIMITATIONS.md) for current constraints and [CHANGELOG.md](CHANGELOG.md) for completed work.

## Native research gates

1. ✅ Audit existing readers and document evidence levels.
2. ✅ Add synthetic metadata and serialization checks.
3. ⬜ Resolve the texture name-block discrepancy with authorized reference fixtures.
4. ⬜ Independently validate one native resource type before enabling export.
5. ⬜ Evaluate native MLO compatibility only after the minimal resource gate passes.

## Vehicle viewer
- ✅ Add metadata-backed browser and shared basic model preview.
- ⬜ Verify native component, material and collision associations before enabling advanced customization.
- ✅ Inspect per-LOD geometry and material bindings and preview named resource candidates.
- ⬜ Validate complete Toros and Dominator assemblies against authorized local archives.
- ⬜ Validate textured thumbnails and capture matched viewport comparisons.

## Phase 71 vehicle fidelity

In progress. Recipe and fragment-bound inspection is available. Verified wheel
placement, component motion, glass/light semantics and matched visual
validation remain open. See [vehicle viewer notes](VEHICLE_VIEWER.md).

- Done: live Akane recipe and fragment-bound inspection; Release build and eight regression suites passed.
- Next: validate wheel resource resolution and placement across vehicle classes before enabling assembly.

## Phase 76 — Vehicle showroom

Optional showroom lighting, local HDR environments, camera controls and clean
captures are available. Matched Windows previews for Buffalo6, Coquette4,
Itali RSX, Toros and Akane are recorded in the
[showroom report](VEHICLE_SHOWROOM.md). Continue research on native
material parameters and wheel attachments before claiming native parity.

## Vehicle Porter

- Private candidate — portable mesh projects, rigid component edits and collision box metadata.
- Next — native format research, skinning and hierarchy, texture-aware Showroom integration, baking and LOD tooling.

## Phase 4 follow-up

Validate four additional authorized vehicle classes, independently check materials and pivots, and research native serialization before enabling any game export.
