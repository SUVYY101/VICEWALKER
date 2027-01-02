# Direct YFT/YTD milestone

Native RSC7 import and project round trip verified on one complex local vehicle. Three-vehicle acceptance and independent material/pivot comparison remain open. See VEHICLE_PORTER_NATIVE_VALIDATION.md and VEHICLE_PORTER_NATIVE_RESEARCH.md. Private package built; no public release.

# Vehicle Porter progress

## Phase 2 checkpoint
- Portable import and project editing remain available.
- Class profiles, measured source dimensions and manually mapped wheelbase added.
- WorldView comparison preview integrated with asynchronous asset upload.
- Experimental Blender base-color bake writes separate PNGs and a manifest.
- Research and licensing findings in VEHICLE_PORTER_PHASE2_RESEARCH.md.
- Ped roadmap in PED_PORTER_PLAN.md.

## Remaining
Acquire authorized custom vehicles, establish source hierarchy and material ground truth, implement independently licensed YFT/YTD reading, verify skeleton and pivots, then validate native resource serialization and metadata before enabling writes. Extend baking to normals and other channels and add UV overlap checks. Add a user-owned donor configuration catalog. Complete hardware and clean-install acceptance.

## Phase 4 private candidate

Release build and all 27 CTest suites passed. A complex BMW G80 passed
native import and portable save/reopen. Three repeated round trips took
16.37 s, 14.72 s and 14.86 s. The clean package launched and Vehicle Porter
opened. See VEHICLE_PORTER_PHASE4_VALIDATION.md and
VEHICLE_PORTER_PHASE4_BENCHMARK.md for acceptance gaps.

The five-class acceptance set, independent hinge and material ground truth,
and validated native serialization remain outstanding. Native export stays
disabled. Checkpoint: private candidate packaged, no public release or push.