# Performance comparison

| Build | Workload | Evidence | Result |
|---|---|---|---|
| Previous private candidate | Authorized BMW import | [Prior acceptance report](MERGE_ACCEPTANCE_REPORT.md) | Approximately 49 seconds of sampled unresponsiveness |
| Instrumented baseline | Authorized BMW import | [Stage timings](review-evidence/responsiveness/instrumented-baseline-stages.csv) | Native helper wall time 125.4 s, JSON conversion 3.24 s, preview install 45.3 ms; no equivalent 49 s UI stall established by stage scopes |
| Public main | Comparable workload | Not measured in this session | Unknown |
| Corrected candidate | Comparable workload | Pending validation | Unknown |

The helper wall time includes waiting for the child, not child CPU time. The trace does not attribute time spent inside the native reader. Runs are not controlled cold/warm benchmarks. Stage scopes overlap and must not be summed. Process responsiveness samples are coarse and do not establish frame latency.
