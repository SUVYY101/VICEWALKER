# Operation Beta acceptance tracker

Starting revision 61dc543f5515fdaf5fe55a67f29ecac35ef33cf1. Integration branch integration/operation-beta. Public main 7d441a29f87552064e85e9b336c1efb3a2f967e9 was an ancestor of the starting revision. No public merge, push or publication is authorized.

| Mandatory gate | Result | Evidence and remaining work |
| --- | --- | --- |
| 1 Regression suites | Pass | Windows Release 31/31, VALIDATION.md |
| 2 Supported workflows | Partial | Live cached world, project, BMW, character, animation and BK2 exercised. Fresh encrypted archive access unavailable |
| 3 Supported crashes | Partial | DX12 capture failure now returns an error. Broader asset coverage remains incomplete |
| 4 Security | Partial | Staged cache publication tested. Remaining output fault injection and helper confinement in BETA_SECURITY.md |
| 5 Responsiveness | Partial | Import completed while UI remained responsive by Windows sampling. Sampled UI work exceeded 100 ms |
| 6 Project recovery | Partial | Portable project save/reopen and failed cache build tested; interrupted multi-file recovery needs coverage |
| 7 Import and export | Partial | Authorized BMW import and project reopen verified. Additional complex vehicles and full export acceptance remain open |
| 8 Classification | Pass | SUPPORTED_FEATURES.md and LIMITATIONS.md |
| 9 Clean installation | Partial | Earlier private package extracted and launched; repeat for final package |
| 10 Live stability | Partial | Instrumented interactive session in LIVE_STABILITY.md |
| 11 Project compatibility | Partial | Current portable round trips tested; broader historical project corpus unavailable |
| 12 Limitations | Pass | LIMITATIONS.md |
| 13 Rollback | Pass | Stable executable preserved; candidate installed separately |
| 14 Distribution | Partial | Review upstream permission scope and missing optional reader before public distribution |

The beta designation is withheld. Missing observations are not passing results. See the final assessment in FINAL_MERGE_READINESS.md.
