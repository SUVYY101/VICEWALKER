# Performance comparison

## Measured runs

| Build | Launch to capture and exit | Authorized BMW |
|---|---:|---|
| Public main, 7d441a2 | 2.497 s | Not available. Vehicle Porter is absent on public main. |
| Previous private package | 2.465 s | 132.445 s to capture and exit |
| Corrected candidate | 2.371 s | Preview installed at about 128.7 s; last process sample at 129.9 s |

Startup is a warm, single-run launch-to-capture-and-exit measurement with 180 frames requested. It includes capture encoding and shutdown. The previous package README identifies fa26295 while the earlier acceptance report identifies 366803d. The measured artifact was the existing private ZIP extraction. The discrepancy has not been reconciled.

The initial candidate run overlapped a source build and is not comparable for throughput. Its trace showed 296.9 ms and 75.0 ms UI renderer initialization calls and a 642.5 ms maximum UI work frame. The corrected candidate moves showroom initialization to jobs and serializes shader creation within each job. A second real BMW run verified both preview panes. It recorded 125.016 s in the native helper, 3.176 s in JSON conversion, approximately 118 ms per mesh packing operation and 99.1 / 89.7 ms in background renderer initialization. Stages overlap.

The final frame ring contains 8192 samples. UI work median / p95 / p99 / maximum was 0.484 / 0.721 / 1.759 / 246.015 ms. Present wall time was 5.574 / 5.650 / 5.713 / 18.124 ms. The maximum occurred on preview installation and remains above the 100 ms target. The trace does not isolate driver synchronization or GPU execution. The frame ring does not cover the entire import.

Process sampling recorded no Windows nonresponding samples in the corrected run. Peak private bytes were 1,083,498,496 for the application and 936,972,288 for its helper, measured separately. Average CPU consumption was about 0.16 and 0.99 logical cores respectively. Sampled dedicated GPU memory peaked at 131,641,344 bytes and shared at 29,741,056 bytes for the application. The maximum sampled GPU engine utilization was 10%; this is not total GPU utilization.

[Raw evidence](review-evidence/responsiveness/) includes stages, process samples, GPU samples and actual screenshots. Runs are not controlled cold/warm trials. Repeatable timing, cancellation latency and workspace switching benchmarks remain open.
