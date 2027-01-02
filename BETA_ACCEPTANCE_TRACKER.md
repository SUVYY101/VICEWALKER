# Operation Beta acceptance tracker

Starting revision 61dc543f5515fdaf5fe55a67f29ecac35ef33cf1. Local integration branch integration/operation-beta. Public main was 7d441a29f87552064e85e9b336c1efb3a2f967e9 and is an ancestor of the starting revision. No public merge or publication is authorized.

| Gate | Status | Evidence / remaining work |
| --- | --- | --- |
| 1 Regression suites | Pending | Record fresh Windows Release ctest result in VALIDATION.md |
| 2 Supported workflows | Partial | Real asset coverage recorded in LIVE_STABILITY.md |
| 3 Supported crashes | Partial | Interactive coverage and clean install required |
| 4 Security | Partial | Cache writer fixes and residual risks in BETA_SECURITY.md |
| 5 Responsiveness | Partial | Prior freeze fix retained; new measurements pending |
| 6 Project recovery | Partial | Existing tests and secure backup changes require validation |
| 7 Import/export | Partial | BMW and packaged helper checks pending |
| 8 Classification | Documented | SUPPORTED_FEATURES.md |
| 9 Clean install | Pending | Extract private package and launch |
| 10 Live stability | Pending | Instrumented session in progress |
| 11 Project compatibility | Partial | Test existing project and round trip |
| 12 Limitations | Documented | LIMITATIONS.md |
| 13 Rollback | Documented | Stable executable untouched; extract candidate separately |
| 14 Licensing | Partial | Confirm OpenVI permission scope and package notices before public distribution |

A missing mandatory observation is not a passing result. Update this table after testing.