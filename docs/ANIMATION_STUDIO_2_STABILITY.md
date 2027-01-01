# Animation Studio 2.0 bounded stability report

The Release candidate rendered 21,600 frames of a single native clip on one character. The process exited successfully after 141 seconds. Sampling every five seconds produced 27 samples.

| Metric | Observed |
| --- | --- |
| First sampled working set | 241.9 MiB |
| Peak sampled working set | 300.7 MiB |
| Last sampled working set | 219.8 MiB |
| CPU time at last sample | 115.8 seconds |
| Process exit | 0 |

This was a bounded playback run. It did not exercise repeated switching within the same process. GPU allocation lifetime, VRAM, temperatures and device-removal events were not instrumented. A single working-set trace cannot establish leak freedom.

The separate 20-character probe launched each requested configuration independently and recorded matching channel counts. Each used one clip. The 12-frame playback GIF was assembled from actual application captures at fixed framing and successive sample times. It is a cropped preview and contains visible clothing artifacts.
