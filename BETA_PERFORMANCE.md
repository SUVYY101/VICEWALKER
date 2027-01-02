# Beta performance

## Measurements

The same 180-frame, 1920×1080 launch/capture/exit command was run once on each build while the live world session was open. Results were 2.513 s for public main (7d441a2), 2.327 s for the previous private package and 2.176 s for this candidate. These are warm, single-run timings under load and do not establish a performance improvement. Cold startup was not measured.

An authorized BMW import was timed before the final diagnostic-output and Jobs-focus changes. The native helper took 128.215 s, geometry reading 57 ms, JSON conversion 3.302 s, and project construction 11.5 ms. The preview rendered both panes. The 8,192-sample UI work ring had median 0.63 ms, p95 0.96 ms, p99 2.48 ms and maximum 270.53 ms. The ring does not cover the entire import. The run overlapped another application and is not a controlled throughput comparison. The 100 ms target remains exceeded in sampled work.

Peak sampled private bytes were 1,099,833,344 for the application and 937,140,224 for its helper, separately. No sampled Windows unresponsive state occurred. Peak sampled application dedicated GPU memory was 493,924,352 bytes and maximum sampled engine utilization was 30%. Engine utilization is not total GPU utilization.

Raw local traces are retained with the private test artifacts. Live-session resource measurements are recorded separately in LIVE_STABILITY.md. Thermal telemetry and cross-vendor GPU measurements were unavailable.
