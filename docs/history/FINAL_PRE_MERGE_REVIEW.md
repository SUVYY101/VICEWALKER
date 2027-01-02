# Final pre-merge review

**Verdict — REQUEST MAJOR CHANGES**

The private Windows candidate builds and passes 29/29 suites. The packaged BMW preview renders after separating showroom and world pixel shader entry points. The remaining write-path race protections and live workspace acceptance gaps prevent approval.

## Revisions and integration

- Tested source checkpoint `bca9372c6858aef80224045bcfa6d5a4acff7d46` on `milestone/v1-production-readiness`.
- Public main `7d441a29f87552064e85e9b336c1efb3a2f967e9` was checked against the remote. It is an ancestor of the candidate.
- A separate `review/final-integration` branch was created at main. A merge-tree simulation returned a tree without conflicts. No merge commit was created.
- No push, publication or stable executable replacement was performed.

## Findings

| Severity and original issue | Cause and correction | Coverage and runtime evidence | Disposition |
|---|---|---|---|
| High — redirected input and replacement races | Checking a path before reopening allowed replacement. Windows reads now validate the opened disk handle, reject reparse files, redirected paths and alternate streams, bound allocation, and read the same handle. Applied to Porter text, copying, ZIP input and cgltf reads. | New secure I/O suite covers limits, ADS, optional symlinks and concurrent rename. Independent Windows probe read the normal canary and rejected a junction and ADS. | Improved, incomplete. Symlink creation can be unavailable without privileges. The portable fallback is not race-resistant. |
| High — output containment | ZIP extraction, copy destinations, staging descendants and external helper outputs still use path-based operations. Exclusive staging creation reduces collisions but cannot secure subsequent directory traversal or guarantee atomic multi-file publication. | Existing ZIP and project tests pass. No adversarial directory-replacement proof for writes. | Open. Implement handle-relative or locked-directory output creation, verify final destinations, and test junction swaps and atomic failure recovery before approval. |
| High — shared shader regression | A combined shader entry point produced blank live preview panes despite successful compilation. Separate compiled entry points and explicit draw routing restored the observed preview. | [BMW comparison](../../review-evidence/sprint-bmw-comparison.png) shows the blank intermediate and corrected output. [Clean package capture](../../review-evidence/sprint-clean-bmw.png) shows both panes. | Observed BMW regression corrected. Complete world and character visual parity remains unverified. The precise driver/compiler mechanism was not established. |
| High — ZIP selection | Multi-model packages can contain tuning parts. The earlier checkpoint added a unique dictionary-backed bundle heuristic and rejects ambiguity. | ZIP regression suite passes. Previous real ZIP selection evidence remains in the earlier review. | Heuristic remains limited. Full clean-install ZIP UI acceptance on additional vehicles remains open. |
| Medium — native limits | Per-file bounds and bone-read errors were improved in prior remediation. Aggregate decoded memory and helper process budgets remain incomplete. | Real BMW native round trip passed, with 195 / 166 / 143 / 129 surfaces across LODs. | Open for aggregate limits and cancellation under pressure. |
| Medium — dependencies and packaging | Package gate runs CTest and validates helper layout. BCPack was enabled in this build; direct CMake still permits omission. | Clean extraction and launch passed; helper usage and layout check passed. Blender scripts and license files are packaged. | Require BCPack for release builds and independently validate Blender execution on a clean machine. |
| Medium — validation scope | Earlier hour soak exercised automation. This sprint sampled actual app processes. | Four short launches exited successfully. Samples are in the live CSV. | Interactive extended switching, GPU/device-removal and crash-event instrumentation remain open. |

## Build and validation

Windows x64 Release compiled successfully. CTest passed **29/29** twice, including the packaging gate. See [CTest log](../../review-evidence/sprint-ctest.log). The [native round-trip log](../../review-evidence/sprint-native-roundtrip.log) records the real BMW result. The earlier 60-minute automated soak is documented in POST_REMEDIATION_REVIEW.md and was not repeated.

The packaged application was extracted into a fresh directory and launched against the local BMW YFT. It exited with code zero and displayed the imported model. Original assets were not included in the package. A complete clean OS installation and interactive project save/reopen were not verified in this sprint.

## Feature compatibility

| Workspace | Classification | Evidence |
|---|---|---|
| Vehicle Porter / Ultra Showroom | Improved | Actual BMW renders in both panes after shader separation. Native round trip passed. |
| Default workspace | Unchanged in limited startup comparison | [Comparison sheet](../../review-evidence/sprint-default-comparison.png) uses public, previous and current captures. |
| Media | Unverified | Actual workspace launched and exited. [Capture](../../review-evidence/sprint-live-media.png). Playback not exercised. |
| Animation | Unverified | Actual workspace launched and exited. [Capture](../../review-evidence/sprint-live-animation.png). Character animation not exercised. |
| World, downtown, beach, waterfront, night streets and interiors | Unverified | The isolated build lacks a usable authorized archive reader for full live scene loading. No matched scene parity established. |
| Lucia, Jason, patterned clothing, textured models and texture previews | Unverified | Required asset-backed matched interactive captures were not obtained. |
| Native GTA VI writing | Unsupported | Native export remains disabled. Shader and serialization parity remain experimental. |

Only 1080p screenshots were captured for the final comparison. 1440p and 4K matched captures remain outstanding. The comparison sheets are resized from real application captures. The blank intermediate is retained.

## Live process diagnostics

[Samples](../../review-evidence/sprint-live-samples.csv) are application process readings, approximately two seconds apart. Maximum private memory / working set / handles were BMW 1067 / 956.6 MiB / 409, default 192.3 / 126.0 MiB / 382, Media 191.7 / 125.6 MiB / 382, and Animation 191.6 / 125.4 MiB / 382. These short samples do not establish leak freedom. GPU timing, VRAM, frame-time percentiles, device-removal status and Windows crash events were not captured.

## Private package

`ViceWalker-v1-readiness-dev-win64.zip`

SHA-256 `18ee1059a7f06d2fb047ed1085fa80b6b565a5ff4a32ab1b5a2428a985202bca`

The package is in the local temporary directory `vw-final-sprint-package`. The extracted executable is in `vw-final-sprint-clean/ViceWalker-v1-readiness-dev-win64`. The package identifies the source checkpoint above. This documentation commit follows the packaged source revision.

## Required fixes

Secure output creation and atomic publication across directory replacement, including helper and extraction paths. Add adversarial Windows junction-swap tests and explicit resource budgets. Run matched real-asset world, interior, character, clothing and model captures on an authorized installation. Verify full ZIP UI import and save/reopen from the packaged application, then instrument GPU, device removal, frame pacing and crash events during sustained workspace switching. Preserve read-only archives and disabled native writing.
