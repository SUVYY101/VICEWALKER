# Operation Beta performance comparison

## Matched launch check

One warm 180-frame 1920x1080 launch and capture per build, with the interactive world session running.

| Build | Elapsed |
| --- | --- |
| Public main 7d441a2 | 2.513 s |
| Previous private candidate | 2.327 s |
| Operation Beta candidate | 2.176 s |

These single runs include process launch and capture overhead. They do not establish a speedup or cold startup performance.

## Complex import

One authorized BMW import took 128.215 s in the native helper, 57 ms reading geometry, 3.302 s converting JSON and 11.5 ms constructing the project. The preview had four LODs. The bounded 8,192-sample UI work ring recorded median 0.63 ms, p95 0.96 ms, p99 2.48 ms and maximum 270.53 ms. It does not cover the entire import. The 100 ms target was exceeded.

Peak sampled application private bytes were 1,099,833,344 and helper private bytes were 937,140,224, separately. Peak sampled application dedicated GPU bytes were 493,924,352 and maximum sampled engine utilization was 30%. No sampled Windows unresponsive state occurred during this import. These values were measured on an earlier build of the same branch before capture error handling and Jobs focus changes.

## Limitations

Cold startup, full frame-time percentiles across all workflows, synchronized GPU timings, thermals and other GPU vendors were not measured. The previous 49-second freeze did not recur in the observed import. Resource use during the interactive session is recorded in LIVE_STABILITY.md. Raw traces are retained privately.
