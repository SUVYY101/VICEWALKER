# Responsiveness tracker

- Profiled the baseline against the authorized BMW and recorded original process and stage evidence.
- Added bounded jobs, cancellation, progress, dependency propagation and Tools > Jobs.
- Moved Porter geometry preparation, project opening and LOD work off the UI thread. Texture registration is batched.
- Moved Porter showroom initialization to bounded jobs after profiling exposed synchronous shader initialization.
- Built Windows Release and passed 31/31 regression suites.
- The final import still produced a 246 ms UI work frame. Broader workflow migration, precise GPU synchronization measurements and live asset-backed acceptance remain open.
- See PERFORMANCE_COMPARISON.md and FINAL_MERGE_READINESS.md.
