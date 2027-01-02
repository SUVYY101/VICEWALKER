# Core infrastructure review

The bounded pool limits workers, queued tasks, history and estimated reservations. Jobs expose stage names and actual completed units. Cancellation is cooperative; the native helper can be terminated. The UI polls futures without waiting during normal operation. Shutdown drains work.

Porter preview preparation shares immutable source geometry and copies editable metadata. Showroom initialization creates device resources on a job without submitting immediate-context commands. Initialization uses serial shader creation to avoid spawning nested compiler threads. Device and context references are retained until initialization completes. The renderer owns final drawing and resource retirement.

Project texture registration advances in bounded batches. Individual driver calls remain non-preemptible. Reservations do not account for every allocation, and the existing renderer has additional independent asynchronous work. Other workspaces have not been fully migrated. The final measured UI maximum exceeds 100 ms.

[Performance evidence](PERFORMANCE_COMPARISON.md) records the observed limits. Validate both graphics backends and device-loss behavior before approval.

Project saves now run as background jobs. Cancellation is sealed before output begins so a committed save cannot be reported as cancelled. Interactive cancellation latency and multi-file fault injection remain open.
