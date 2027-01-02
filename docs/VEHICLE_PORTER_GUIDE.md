# Vehicle Porter Studio — Phase 4 guide

Open **Tools > Vehicle Porter Studio**. Import your authorized YFT with its
companion YTD and optional high-detail YFT in the source folder. OBJ, glTF,
GLB, and Blender-assisted FBX/BLEND imports are also available. For FBX/BLEND,
set the installed Blender executable first. ZIP extraction checks paths and
size and does not open encrypted entries.

## Inspect and fit

- The full-size workspace has resizable panels. The center compares the
  imported source and edited geometry at matched 16:9 framing. Orbit and zoom
  in the right viewport. Turn comparison off for a larger single view.
- Select the source LOD above the panels. Lower source LODs are inspection
  previews. Edits apply to the primary imported LOD.
- In Configuration select the class and longitudinal axis. Map component roles
  and inspect dimensions and wheel measurements. Choose a folder of your own
  saved projects to rank same-class, same-axis references. Review missing
  measurements before applying a fit. Fit scaling is reversible and changes
  the portable project geometry.
- In Components select a surface and enable group editing to edit surfaces
  with the same source component name. Inspect the pivot overlay. Use the
  hinge controls or All mapped hinges for experimental movement. Confirm
  axis and direction per hinge. Wheel spin and steering are rigid previews.
  Undo/redo restores project edits.
- Toggle Bones, Pivots, Collision and Wireframe in the viewport toolbar.
  Bone dots represent imported hierarchy origins. They do not demonstrate
  verified native animation. Collision is a box proxy.
- Expand Showroom lighting for exposure, light intensity, environment
  rotation, floor, reflections, shadows and ambient occlusion. Imported
  materials are approximations. Inspect the Materials and Textures tabs for
  missing references and adjust individual surfaces without changing sources.
- Capture PNG supports 1080p, 1440p, 4K and budget-gated 8K. Comparison saves
  a second file with the -source suffix. Choose a new filename for each pair.
  A capture can fail if the GPU budget is insufficient.
- Save to a new portable project directory and reopen with Open project.
  Version 2 retains the original geometry and editable transforms. Keep package files within the project directory; linked files, unindexed native sidecars and individual files over 256 MiB are rejected. Manifest and native index limits are 8 MiB. Export
  GLB for rigid interchange. Native game export remains disabled.

## Blender

The optional Blender bridge supports conversion and separate base-color
baking. Choose Blender path and use Export > Bake colors to new folder.
Review UV overlap and transparency. Baked images are not automatically
assigned to the project. The command-line bridge can also generate
experimental unskinned decimated LODs. See tools/vehicle_porter_bridge.py
--help. Original sources are preserved.

See VEHICLE_PORTER_NATIVE_GUIDE.md for native import dependencies and
VEHICLE_PORTER_PHASE4_VALIDATION.md for verified scope.
