# Post-remediation review

**Verdict — REQUEST MAJOR CHANGES**

Candidate source commit `705736c510f18aceac9e05c3fea327b2905b6e8d`.
Public main `7d441a29f87552064e85e9b336c1efb3a2f967e9` was unchanged at recheck.
No public merge, push, publication or stable executable replacement occurred.

## Findings and remediation

| Original finding | Change and evidence | Remaining limitation |
|---|---|---|
| High — texture path escape | Model import resolves paths and checks the canonical directory boundary. The original junction canary now rejects with “Texture resolves outside model directory”. | Path validation and later copy remain separate operations. Handle-based containment and replacement-race tests are still required. Full symlink and malformed-path matrix is incomplete. |
| High — shared shader regression | Restored the baseline project shader for non-studio draws and retained the showroom shader for studio draws. Windows Release build and startup capture succeeded. | Matched live world/interior lighting and clothing captures were not completed. Startup does not prove visual parity. |
| High — ZIP selection | Select a unique dictionary-backed tuned bundle using matching component names. The same BMW ZIP now selects m3g80.yft in the extraction/selection probe. Added nested tuning and replacement fixture. | This is a heuristic. Multiple plausible tuned bundles remain ambiguous. Full UI ZIP-to-showroom acceptance was not independently repeated on the final build. |
| Medium — native limits | Added YTD size cap and surfaced bone-read errors. | Aggregate decoded memory and process budgets remain open. |
| Medium — optional BCPack | Release build used BCPack. | Direct CMake still permits omission. |
| Medium — coverage | 28/28 tests pass on final package build. Real BMW helper and serialization round trip passed earlier. | Full live workspace acceptance and additional vehicles remain outstanding. |

## Validation

Windows Release built successfully. Packaging reran **28/28** tests and passed layout/helper checks. The final ZIP SHA-256 is `7E88FE6D5A8F1B46F4AA65F73AB5814CD89A5EEC68761BD35B570DAAFD4831C4`.

The 60-minute automated soak ran 256 complete CTest iterations with zero failures and 26 real BMW project round trips at ten-iteration intervals. The round trip covered 195 high, 166 medium, 143 low and 129 very-low surfaces. [Samples](../../review-evidence/soak-samples.csv) and [summary](../../review-evidence/soak-summary.txt) record the run. Private bytes and working set in the CSV refer to the PowerShell harness, not the application. The final ZIP-selection heuristic and test were added after the soak; the full suite and real ZIP selection were rerun afterward.

This was an automated regression and serialization soak. GPU/VRAM, frame times, device removal, Windows crash events and continuous interactive workspace switching were not instrumented. No hour-long full-application stability claim is made.

[Startup capture](../../review-evidence/remediated-startup.png) is from the packaged candidate. Earlier [baseline](../../review-evidence/public-main-default.png) and [BMW preview](../../review-evidence/candidate-porter-loaded.png) captures remain available. Matched 1440p/4K world and workspace captures remain outstanding.

## Integration

A separate local review worktree at public main was used for a merge-tree simulation. It produced a tree without conflicts. No merge commit was made. Main is an ancestor of the candidate. Recheck ancestry and run CI before any approved merge.

## Required before approval

Complete race-resistant file access, path regression coverage and matched in-world visual checks. Validate the ZIP heuristic against additional real packages and run clean-install interactive playback, switching, resizing and graphics tests with GPU and crash instrumentation. Verify Blender separately. Retain disabled native export until independently validated.
