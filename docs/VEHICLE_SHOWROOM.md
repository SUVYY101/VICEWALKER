# Vehicle showroom

Vehicles retains the technical preview by default. Enable Showroom mode in the
right panel for presentation lighting. Native preview keeps the existing
material interpretation. Studio, Outdoor and High Fidelity use synthetic
environment lighting. An optional local Radiance HDR environment is baked in
the background into diffuse and roughness-dependent reflection levels.
Intensity and rotation affect presentation lighting only.

Ground and contact shadow are optional. The shadow is an analytic footprint
approximation, not a native shadow map. Turntable rotates the camera around
the target. Camera presets use viewer axes; vehicle forward direction is not
verified. Save clean PNG reads the resolved viewport without UI overlays.

Vehicle thumbnails are generated in a background worker and cached using the
archive stamp and camera yaw. Available diffuse atlas thumbnails are sampled
with UVs. Missing material bindings use a neutral fallback. Thumbnails do not
represent full native PBR lighting or guaranteed wheel assembly.

The existing vehicle material path supplies paint and material bindings. Native
paint parameter interpretation, lens transmission, light emission, interior
materials and exact wheel transforms remain incomplete. Showroom lighting is
an approximation and does not establish native shader parity. Experimental
Wheel Fit remains opt-in. Original archives remain read-only and native export
remains disabled.

GPU preview timing is asynchronous and covers the preview render, not the
whole application. Desktop frame-rate counters are not a controlled benchmark.

## Validation

![Matched native and studio previews](images/phase76/comparison.png)

The five pairs were captured in the Windows Release viewer on an AMD Radeon
RX 6750 XT and Intel i7-11700F. Each pair uses the same vehicle, estimated
wheel fit, camera and viewport dimensions. Native here means the existing
material lighting preview, with the showroom floor enabled.

[Capture measurements](images/phase76/results.csv) contain rolling GPU preview
timestamp averages and approximate 99th percentiles sampled over 120 UI
frames after settling. Timestamp values may repeat between asynchronous query
results. Local VRAM is the application-wide DXGI allocation reading at capture,
not a per-vehicle allocation. These measurements exclude UI composition and
are not a controlled comparison against Phase 73.

For repeatable captures, place a `vehicle-capture-plan.txt` beside the executable
with exact catalog names, one per line, then open Vehicles. The opt-in developer
runner writes PNGs and a results CSV to `vehicle-captures` beside the executable.
Remove the plan when finished. No archive is modified.

The initial live run exposed an invalid constant-buffer slot and an inverted
camera-height sign. Both were corrected before the captures above. The first
thumbnail implementation also repeatedly traversed the game folder for each
cache key; the fingerprint is now computed once per service session.
