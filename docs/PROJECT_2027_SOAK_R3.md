# Project 2027 r3 world soak

The latest Release completed 3,600 seconds of instrumented world orbit and weather/quality cycling after initial loading. The watchdog exited with code 0 after 3,690.5 seconds including startup and shutdown.

| Metric | Result |
| --- | --- |
| World samples | 718 |
| Watchdog samples | 366 |
| Private memory peak | 9.70 GiB |
| Private memory last sample | 9.38 GiB |
| Local GPU memory peak | 6.56 GiB |
| Handles peak | 456 |
| World CPU time average | 36.53 ms |
| World CPU time last sample | 83.18 ms |
| Failed assets | One throughout |
| Thermal readings | Unavailable |

No watchdog threshold fired. This test covers the world workspace and does not establish stability of all workspaces or capture operations. Native archive access was unavailable. No GPU timing comparison was collected. The final Release also passed 21/21 CTest suites. Raw logs remain in the private artifacts directory.
