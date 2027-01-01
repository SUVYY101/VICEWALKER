# Vehicle Porter Phase 2 research

Reference: https://github.com/mybugga/OpenSix at
85439f28f8bf7e677918fe8fa12d4ee0f7cb6a26 (GPL-3.0).
This is an independent implementation. No OpenSix code is included or linked.
Its GPL licensing requires a separate compatibility decision before any reuse.

## Findings

- Gta6VehiclePort.cs orchestrates a GTA V source export, donor selection,
  fitting, resource construction and metadata assembly. Donors are chosen from
  class-specific candidates using wheel and driver positions. Boats and aircraft
  have different landmarks. This requires a donor catalog and native data.
- export_vehicle.py uses Blender and Sollumz for YFT geometry, reads companion
  YTD textures and bakes selected materials with Cycles. Glass, decals, paint,
  chrome, lighting and interior surfaces require separate treatment. Baking
  depends on resolved source textures and usable UVs.
- Gta6VehicleResize.cs, Gta6VehicleDoors.cs and Gta6VehicleBoneRecords.cs
  describe resizing, bone pairing and individual hinge axes. Matching names
  alone cannot establish correct pivots or native animation behavior.
- Gta6VehicleMetadata.cs and Gta6VehicleInstallCheck.cs cover metadata,
  dependencies and install checks. Body resources, variations, handling,
  lighting, seats, collision and pack indexes must agree. These are not
  produced by a GLB export.
- Gta6PedImporter.cs, Gta6PedPartFitting.cs and import_gtav_ped.py inspect
  skeletons and transfer or remap influences, with template constraints and
  fallback fitting. This does not establish compatibility with ViceWalker's
  current rigid mesh importer.

## ViceWalker implementation boundaries

The portable importer retains surface geometry and material references.
Configuration profiles provide class-specific expected roles and a suggestion
based on manually mapped roles. Bounds are in source units and wheelbase is
measured from editable pivots along the selected axis. These are inspection
aids and do not select or validate a native donor.

The preview uses the existing WorldView showroom and project material upload
path, with original and edited geometry in one scene. Native skeletons,
YFT/YTD decoding, texture baking, native component animation, and native
serialization remain unavailable. No game archives are written.

## Next engineering steps

1. Obtain an explicitly authorized custom vehicle corpus and verify source
   hierarchy, texture semantics and scale against it.
2. Implement a license-compatible YFT/YTD reader or an independently licensed
   external conversion bridge. Validate it against known source assets.
3. Preserve node transforms, skin weights, bone IDs and LOD relationships.
4. Add a user-owned configuration catalog with measured landmarks, fit scores
   and explicit review of door, hood and trunk hinge axes.
5. Validate a Blender bake pipeline with per-material channels and UV overlap
   checks. Preserve glass and decals separately.
6. Independently validate native resource layout, relocations, metadata and
   game behavior before enabling any native writer.
