# Merge acceptance report

**Verdict — REQUEST MAJOR CHANGES**

The private Windows candidate builds and passes 30/30 regression suites. It is not ready for the next public alpha. The output migration covers major user-facing paths, but diagnostic writers and multi-file rollback remain incomplete. Some previously available external conversion and cache generation paths are disabled. The packaged UI became unresponsive for 49 sampled seconds during a real BMW import. Full asset-backed acceptance and GPU fault instrumentation remain outstanding.

## Revisions and artifacts

- Public main verified at `7d441a29f87552064e85e9b336c1efb3a2f967e9`.
- Packaged source `366803d1b4f897f9176b36cb64cce685d3619d9b` on `milestone/v1-production-readiness`.
- Local integration branch `review/merge-blocker-resolution` points at public main. A merge-tree simulation completed without conflicts. No merge commit was created.
- Private package `ViceWalker-v1-readiness-dev-win64.zip` has SHA-256 `4ab0b6a8383d3ffffd660b002f957c5f9ee0301f79d0b6c32bf652a182f27b36`.
- The package and extracted executable are in the sibling `vicewalker-private-merge-candidate` directory. No stable executable was replaced. Nothing was pushed or published.

## Build and packaging

Windows x64 Release built successfully. The package script ran all 30 suites successfully, checked the release layout and native helper usage, and included license notices. Fresh ZIP extraction launched the media workspace and exited with code 0. The extracted executable hash matched the build. The earlier 60-minute automated soak was not repeated.

CTest and packaging log was referenced in the original report and is unavailable in this checkout. · [Security validation](SECURITY_OUTPUT_VALIDATION.md)

## Original findings

| Finding | Root cause and correction | Regression and runtime evidence | Remaining risk and status |
|---|---|---|---|
| High — input redirection | Path checks followed by reopening allowed replacement. Existing Windows secure input reads use validated handles and bounded reads. | Existing secure I/O suite and prior junction/ADS probes. | Portable fallback lacks equivalent race guarantees. **Partially resolved**. |
| High — output containment | Path-based writes, predictable temporary names and recursive cleanup permitted redirection. Added pinned Windows directory handles, exclusive staging, handle-based rename and shared output helpers. Migrated project, model, screenshot, media, settings and cache writers. | New safe output suite passed. Independent junction probe rejected the redirected directory and created no outside file. | Test-only diagnostic writers remain, multi-file commits are not transactional, external Blender and archive cache generation are disabled, and disk-full fault injection is incomplete. **Open**. |
| High — shader regression | Shared shader entry point had produced blank preview panes. Earlier separation remains in the candidate. | [BMW preview](../../review-evidence/acceptance-bmw.png) renders both panes using real YFT data. | World and other scene shader parity still unverified. **BMW resolved**. |
| High — ZIP selection | Multi-model archives can contain tuning parts. Existing dictionary-backed selection rejects ambiguity. | Existing ZIP suites passed and prior real ZIP probe remains recorded. | Additional live ZIP import cases remain unverified. **Partially resolved**. |
| High — interactive import responsiveness | The packaged application stopped responding during a real BMW import and later recovered. The precise blocking call remains unprofiled. | [Responsiveness samples](../../review-evidence/acceptance-import-responsiveness.csv) and [process samples](../../review-evidence/acceptance-interactive-samples.csv). | Profile UI-thread work and move expensive processing off the UI thread with cancellation. **Open**. |
| Medium — native limits | Per-file checks do not establish an aggregate memory budget. | Real BMW native round trip passed, with 195, 166, 143 and 129 surfaces across LODs. | Aggregate limits and cancellation under pressure remain open. **Open**. |
| Medium — dependencies | Package gate checks helper layout, tests and notices. | Fresh extraction and launch passed. | External Blender output is disabled, and no clean OS installation or Blender runtime was verified. **Partially resolved**. |
| Medium — live validation | Earlier soak tested automation more than interactive use. | Actual packaged UI and application captures, process samples and BMW import. | Asset-backed coverage, device removal, GPU timing, VRAM allocation counts and crash-event monitoring remain open. **Open**. |

## Workspace acceptance

VERIFIED applies only to the operations listed. Opening a workspace alone does not establish functional acceptance.

| Workspace | Operations tested | Runtime evidence | Regressions | Verdict |
|---|---|---|---|---|
| World | Startup and setup dialog | [World](../../review-evidence/acceptance-candidate-world.png); no matching usable authorized game archive configuration established | World graphics suite passed | UNVERIFIED |
| Interior Editor | No asset-backed editing session | No matched scene capture | Existing suite passed | UNVERIFIED |
| Project Editor | Project serialization covered by automated tests | No full interactive edit/reopen session | Project suites passed | UNVERIFIED |
| Model Viewer | Startup and workspace navigation | [Model](../../review-evidence/acceptance-candidate-model.png) | Model suites passed | UNVERIFIED |
| Vehicles | Startup and navigation | [Vehicles](../../review-evidence/acceptance-candidate-vehicles.png) | Vehicle suites passed | UNVERIFIED |
| Ultra Showroom | BMW rendered in comparison view | [BMW](../../review-evidence/acceptance-bmw.png) | Showroom suites passed | VERIFIED for preview only |
| Vehicle Porter | Native YFT/YTD import and four LOD round trip; packaged UI saved and reopened a BMW project | [BMW](../../review-evidence/acceptance-bmw.png) | Porter suites passed | VERIFIED for BMW conversion and save/reopen; responsiveness FAIL |
| Clothes | Startup and navigation | [Clothes](../../review-evidence/acceptance-candidate-clothes.png) | Existing suite passed | UNVERIFIED |
| Animation Studio | Startup and navigation | [Animation](../../review-evidence/acceptance-candidate-animation.png) | Decoder and timeline suites passed | UNVERIFIED |
| Media Center | Startup and clean packaged launch | [Media](../../review-evidence/acceptance-candidate-media.png) | Media suites passed | UNVERIFIED for real playback |
| Texture Inspector | Startup, default view | [Default comparison](../../review-evidence/acceptance-default-comparison.png) | Texture suites passed | UNVERIFIED for asset export |
| RPF9 Browser | Startup and navigation | [RPF9](../../review-evidence/acceptance-candidate-rpf9.png) | Archive suites passed | UNVERIFIED for live archive access |

The packaged UI saved and reopened the BMW project successfully. [Reopen samples](../../review-evidence/acceptance-reopen-responsiveness.csv) cover five responsive samples after the click and do not establish total reopen latency.

## Visual and stability evidence

[Public and candidate default comparison](../../review-evidence/acceptance-default-comparison.png) uses actual executables, identical default settings and 1920×1080 client captures. The [public](../../review-evidence/acceptance-1080-public.png) and [candidate](../../review-evidence/acceptance-1080-candidate.png) originals are retained. The BMW capture uses the candidate's real imported model and matched comparison cameras. Public main lacks the new Porter workspace, so it cannot provide the same Porter view. Additional 1440p and 4K matched scene captures were not practical within the active display's work area.

[Startup samples](../../review-evidence/acceptance-live-samples.csv) record exit status, peak private memory and handles for short launches. These do not establish long-run stability. GPU device-removal events, frame-time distributions, VRAM allocations and thermal telemetry were not independently measured.

## Status and required fixes

- **VERIFIED** Windows build, 30/30 regression gate, clean extraction and launch, BMW native round trip and preview, basic junction rejection.
- **EXPERIMENTAL** Native model/material interpretation and component mapping. No native GTA VI writing is enabled.
- **DISABLED** External Blender import/bake, streaming MP4 export, unsafe external archive cache regeneration, persistent clothing thumbnail append. Existing matching caches can still be read.
- **UNSUPPORTED** Safe portable output on non-Windows platforms and transactional multi-file rollback.
- **UNVERIFIED** Full asset-backed workspace acceptance, comprehensive concurrent mutation/fault injection, clean-OS dependencies, GPU fault handling and extended interactive stability.

Before approval, profile and fix the interactive import stall, complete the remaining writer audit and fault-injection tests, replace external path-based output with a confined protocol, restore and validate affected workflows, and perform asset-backed acceptance with matching game data. Instrument GPU/device-removal and frame pacing during sustained switching. Re-run the gated package after fixes.

## Recommended integration strategy

Keep the candidate branch isolated. After fixes, refresh public main, repeat the merge-tree check, and use a local integration branch for review. Preserve the stable executable and existing projects. Require explicit owner approval before any merge, push or publication.
