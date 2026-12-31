# Phase 72 — Wheel assembly research

Development by suvyy. Native export stays disabled. Original archives are read-only.

## Status

The preview can fit rigid wheel triangles from a related base drawable when
both resources contain matching wheel bones and the source explicitly weights
all three triangle vertices to that bone. The fit uses the source and target
bind transforms. It preserves separate geometry and diffuse bindings. Unsupported
hierarchies and mixed-weight triangles are skipped.

**Toros and Akane did not fit any wheels through this path.** Both base
resources had four matching wheel bones in the high-detail resource and zero
eligible skinned geometries. Their wheels are separate recipe dependencies.
The preview reports this result in Wheel dependencies. No placeholder wheels
are generated. This is not complete verified wheel assembly.

## Local read-only checks

| Vehicle | Rim resource | Tire resource | Rim LOD0 triangles | Tire LOD0 triangles |
| --- | --- | --- | ---: | ---: |
| Akane | rim_uni_10_alloy_012_hi | tyre_car_001_hi | 8,746 | 2,128 |
| Toros | rim_highend_018_hi | tyre_car_001_hi | 9,604 | 2,128 |

Both recipes resolved four fragment wheel bounds. The resource-local rim
bounding boxes measured approximately 0.5 × 1 × 1 units. The tire measured
0.546 × 1.577 × 1.577. These are source dimensions, not fitted vehicle
dimensions. The resource-local X axis is the narrow axis for these assets.
The inspection now reports each resource's bounds and LOD counts.

Geometry-only source views were compared at 0°, 45° and 90° yaw. They show
distinct rim designs and the shared tire's narrow X axis. These views do not
validate fit, materials or assembled appearance. The local diagnostic sheet
is `work/wheel-angles72.png` in the research workspace.

The existing fragment-bound fields reported Akane radius 0.31 and half-width
0.11 for all four wheels. Toros reported front radius 0.39 and half-width 0.14,
and rear radius 0.40 and half-width 0.16. Their interpretation as final visual
dimensions remains provisional. No fitted wheel dimensions were validated.

Attachment records contain bone hashes, a four-component turn field and
left/turned flags. The current recipe traversal selects the first matching
rim and tire element. It does not establish the active configuration across
all alternatives. The correct interpretation of turn, reflection, scale and
placement for these separate resources remains unverified. Do not infer
vehicle wheel size from the source mesh alone.

## Reference research

[OpenSix](https://github.com/mybugga/OpenSix) at
`b03e44a382e51737d1178d12ba527c9ae780626d` uses the wheel-weighted
geometry of a related far drawable in `Gta6SceneModel.Wheels`. Its vehicle
resize code separately compares physics discs and bone locations. This is
not evidence that every base drawable contains wheel-weighted geometry.
[SixNG](https://github.com/holdmysocks/SixNG) documents shared rim/tire
models, wheel mounts and physics discs, and explicitly notes that wheel
size scaling is not decoded. Both are GPL-3.0 references. No source was copied.

## Remaining work

Resolve active recipe configurations and verify attachment turn semantics,
wheel-size fields, handedness, front/rear variation and brake associations
against multiple authorized samples. Then fit the separate rim and tire
resources, retaining their own material bindings. Validate centers and
dimensions against native physics and compare assembled views from multiple
angles. Current fitted parts use diffuse bindings only. Brake materials,
independent rim/tire placement and full native shader parity remain unverified.

Windows Release builds and all eight CTest suites pass. Synthetic tests cover
hierarchy composition, transform deltas, singular matrices and wheel-name
filtering. Local archive-backed inspection verified the paths and counts above.
No assembled visual comparison or GPU benchmark has been verified.
# Phase 73 — Experimental fit

In Vehicles, enable **Experimental Wheel Fit** above Wheel dependencies.
It is off by default. The preview reads separate rim and tire drawables,
uses matching attachment hashes and wheel bones, and estimates dimensions
from fragment bounds. The resource-local X axis is treated as the width
axis. Both components use the tire-derived radial and width ratios to
preserve their relative proportions. Right-side geometry is reflected with
reversed winding and transformed normals.

This is an estimate. The recipe reader selects the first matching elements
and does not establish the active alternative. The recorded four-component
turn values and left/turned flags are not applied. Bone hierarchy matrices
are composed in model space; their use as visual centers is provisional.
Physics bounds may include nonvisual extents. Independent native rim and
tire scaling, offsets, brake associations and material shader semantics
remain unverified. Diffuse, normal and metallic bindings are carried per
part where readable, and other slot identifiers are retained for inspection.
No native export or archive writes are enabled.

Read-only service checks on Toros, Akane, Dominator and Sanchez produced
8, 8, 8 and 4 fitted parts respectively. These are geometry-part counts,
not counts of wheel assemblies. Synthetic tests cover scaling, reflection,
winding, normals and invalid scales. Windows Release built and eight CTest
suites passed. Front, side, rear and close-up comparisons were generated
locally with `research/wheel_fit_views.py`. They are geometry-only
orthographic diagnostics with component colors, not DX12 screenshots.
Live Windows viewer checks confirmed visible fitted wheels on Akane and Toros.
The experimental tire preview uses a dark solid-colour fallback after a live
check showed pale tires. This is a visual approximation, not a verified native
tire material. Native placement and runtime compatibility remain unverified.

