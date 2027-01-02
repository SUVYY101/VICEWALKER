# Vehicle Porter Phase 4 benchmark

The development target is an i7-11700F, RX 6750 XT 12 GB and 32 GB RAM.
Measurements below are local observations and do not establish performance
on other systems. See the validation report for acceptance limits.

The BMW native import was previously measured at approximately 5.9 seconds.
The native portable save/reopen test took approximately 15.3 seconds.
The application displayed the complex BMW in the matched comparison view.
These measurements include different stages and cannot be added as a
single end-to-end benchmark.

Three sequential native round trips completed in 16.37 s, 14.72 s and 14.86 s. CPU time was 12.80 s, 12.42 s and 12.58 s respectively. Peak working set was not reliably collected because the child had already exited. The regression suite and repeated round-trip measurements are recorded
in VEHICLE_PORTER_PROGRESS.md. GPU frame-time percentiles, VRAM residency,
thermal readings, Blender baking on the complex BMW and long-duration
interactive switching remain unmeasured. No performance claim is made for
8K captures or untested vehicle classes.
