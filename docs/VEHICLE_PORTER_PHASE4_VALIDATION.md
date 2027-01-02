# Vehicle Porter Phase 4 validation

## VERIFIED

- Windows Release build and the complete CTest suite are recorded in the
  benchmark and progress documents.
- One complex local BMW G80 import has 195 surfaces, 339,203 vertices,
  385,318 triangles and 122 reported bones. Its high, medium, low and
  very-low LOD data were read. Portable project save/reopen and texture
  reference validation passed.
- Actual application comparison captures were made at 1920x1080 and
  3840x2160. Separate source and converted images use matched camera and
  lighting. They compare two views of the same imported data and do not
  independently establish source-game fidelity.
- Regression tests cover transforms, hierarchy cycles, hinge isolation,
  project round trips, reference ranking, malformed input, ZIP traversal
  and missing dependencies.

## EXPERIMENTAL

Rigid hinge, wheel and scale previews use editable pivots. Native bone
origins are composed from parent-local transforms. Confirm axis conventions,
ownership and hinge direction against independent source evidence. The
showroom material path uses approximated source parameters and studio
lighting. Glass and interior visibility require further inspection.

## PARTIALLY IMPLEMENTED

Class suggestions use mapped roles. Reference ranking requires user-supplied
saved projects and matching class and axis. Wheel measurements depend on
assigned pivots. Skin weights and native metadata are preserved where
available in the sidecar, but the preview does not evaluate a skinned rig.
Lower LODs can be inspected separately. Blender baking currently produces
separate base-color output, with manual review and reassignment.

## BLOCKED

Only one complex local vehicle was identified. The requested five-class
acceptance test needs four additional authorized projects and independent
source views or measurements. Phase 3 matched rendering baselines,
verified hinge axes, native collision ground truth and a validated GTA VI
serializer were unavailable. Full GPU profiling, thermal telemetry and
extended interactive stress validation remain outstanding. Additional
captures of each moving component and interior are needed after mapping
has been checked against source data.

## UNSUPPORTED

Native GTA VI export, native donor installation, native collision writing,
automatic skin deformation, verified physics and complete source shader
reconstruction remain disabled or unsupported. Original archives are read-only.

## Final checks

Windows Release CTest passed 27/27. A clean extracted package launched and the Vehicle Porter workspace opened. Three additional complex BMW round trips passed. Independent source comparison and four additional vehicles remain outstanding.
