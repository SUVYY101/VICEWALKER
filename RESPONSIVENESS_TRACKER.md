# Responsiveness tracker

## Checkpoints

- Baseline: `2481e96`, with timing instrumentation applied for the reproduction.
- Recorded a real authorized BMW import. See [stage timings](review-evidence/responsiveness/instrumented-baseline-stages.csv) and [process samples](review-evidence/responsiveness/instrumented-baseline-process.csv).
- Added bounded background scheduling, cancellation, dependencies, job history and a Jobs window under Tools.
- Moved vehicle preview geometry conversion and bounds preparation to workers. Source geometry remains shared and immutable during preparation.
- Project texture registration now advances in bounded batches on the render thread.
- Remaining work includes broader workflow migration, measured resource budgets and complete live acceptance. See the final readiness report.

Job memory reservations are estimates, not a process-wide allocation limit. UI work involving graphics initialization and driver calls can still exceed the target.
