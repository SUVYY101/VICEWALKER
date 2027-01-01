# Project 2027 world soak

A Windows Release candidate ran the instrumented world test for 3,600 seconds after initial loading. The watchdog recorded process exit code 0 after 3,620.3 seconds including startup and shutdown. The test orbited the camera and cycled weather and quality every 30 seconds. It used a 1280 × 800 viewport and local cached world data.

| Metric | Result |
| --- | --- |
| World samples | 717 |
| Watchdog samples | 359 |
| Private memory | 2.58 GiB initially, 9.32 GiB at last sample, 9.63 GiB peak |
| Private memory after warmup | 9.29 GiB at 300 seconds, 9.32 GiB near completion |
| Local GPU memory | 0.59 GiB initially, 6.44 GiB last, 6.56 GiB peak |
| Handles | 395 initially, 448 last, 453 peak |
| World CPU time | 42.73 ms average, 101.98 ms last sample |
| Failed assets | One reported throughout |
| Thermal readings | Unavailable; no compatible sensor provider detected |

No watchdog memory or heartbeat limit fired. Memory stabilized near 9.3 GiB after warmup, but this run does not prove the absence of leaks. CPU frame time varied substantially with the scene and settings. No GPU timestamp comparison or thermal validation was available. This test did not cover an hour of Showroom, capture, resizing or workspace switching.

The stress executable preceded the final animation preview UI endpoint change. The world code was unchanged for the final build. The final build passed 21/21 CTest suites. Raw logs remain local. Run tools/run-world-soak.ps1 with a new output directory to repeat the test and tools/summarize-world-soak.ps1 to summarize it.
