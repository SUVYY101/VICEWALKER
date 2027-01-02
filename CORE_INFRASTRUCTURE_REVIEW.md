# Core infrastructure review

## Findings

The original import already ran its native reader and JSON conversion asynchronously. The instrumented run measured the parent thread separately from worker activity. The original preview also copied and converted geometry on the UI thread and initialized separate world renderers for comparison.

The shared job pool limits workers, queued tasks and estimated reservations. Dependencies propagate failure. Cancellation is cooperative. Native helper cancellation terminates the helper process. Jobs exposes actual completed stages rather than estimated percentages. The importer, LOD loading and preview preparation use the pool.

Preview source geometry is held by shared ownership. Editable metadata is copied before dispatch. Device/context ownership stays with the existing renderer. Texture registration is split over frames; individual API and driver calls cannot be preempted.

Other existing asynchronous systems remain in place. World streaming, media decoding and capture have their own lifetime rules and have not been comprehensively migrated or independently stress-validated. Shader compilation and GPU resource creation remain possible UI stalls. The trace distinguishes render work and Present wall time but does not measure GPU execution or driver synchronization directly.

## Ownership and shutdown

Jobs return results through futures and are polled without waiting during normal UI operation. Shutdown cancels and joins the pool. The renderer retains its existing mesh upload worker and drains it on shutdown. Cancellation does not interrupt every library call. Static memory reservations do not cover every allocation.
