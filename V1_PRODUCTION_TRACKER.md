# ViceWalker — Road to v1.0 production tracker

Lead developer: suvyy. Started January 1, 2027.
Branch: milestone/v1-production-readiness (isolated local repository, no remote).
Starting Phase 4 working-tree checkpoint: b13f56e, based on 4db7942.
The original Phase 4 worktree contained uncommitted development. The checkpoint
captures those changes; no changes were made to the original worktree or stable
executable. Existing Phase 4 ZIP SHA-256:
C6C6C3FC896036E93A36F399B3430C32F9A28F07995BE01F0C9E87FBBD4B0D9C.

## Scope and gate policy

Production readiness means dependable **supported application features**.
Native format/shader parity, native game serialization and installation are
ongoing research, not mandatory v1.0 features. Keep game archives read-only;
do not distribute game files or keys. No public push or publication.
A prior test result is historical evidence, not a new candidate test result.
No release number changes until the mandatory gates pass.

| Phase | Status | Evidence / remaining acceptance work |
|---|---|---|
| 0 Baseline | Partial | Isolated source checkpoint; public repository landing page reviewed (MIT, WIP; full live contents unavailable). Initial compiler probe C1902; Release-only embedded debug workaround succeeded. Portable baseline 9/9. Actual baseline BMW viewport capture succeeded; startup and full graphics/performance baseline remain unmeasured. |
| 1 Shared architecture | Pending | Review common loaders, material/GPU lifetime, cameras, selection, dialogs, jobs, settings and errors; migrate only with regression evidence. |
| 2 Graphics | Pending | Color, material/normal correctness, HDR, glass, lights, AO/shadows/reflections, mip/LOD and AA. Need measured distinct presets and matched screenshots. No renderer rewrite in this checkpoint. |
| 3 World/interior | Partial | Portable editor and interior tests passed. Real streaming/weather/lighting, interior artifacts, editing commands, project recovery, collision, Blender validation remain. |
| 4 Vehicles/showroom | Pending | Historical RC3 photo and stress evidence only. Verify assembly, wheels, paint isolation, material/liveries/LOD/rig, camera/turntable, each effect, 1080p through 8K, memory and cancellation. |
| 5 Vehicle Porter | In progress | Phase 4 complex BMW historical result; current BMW native import and round trip passed (195 surfaces); four LODs high 195, medium 166, low 143, verylow 129 passed reference checks. Verify five real authorized vehicles, component pivots, donor measurements, textures, Blender and portable export. Native addon export remains disabled. |
| 6 Character | Pending | Preserve fabric print path, test skin/hair/eyes/accessories, outfit inheritance, animations and dependency diagnostics. Native logos remain research. |
| 7 Animation | Partial | Portable timeline and preview tests pass. Full rig compatibility, root motion, attachments, clip switching, project recovery and long playback unverified here. |
| 8 Media | Pending | BK2/audio decode, seeking, track selection, frame pacing/sync, malformed containers, device failure, full duration tests. |
| 9 Texture/archive | Partial | Portable texture inspector tests pass. Verify format/mip/array/cubemap/deswizzle, export, dependency and corrupt input; keep CPU path. Public-style build reports cached tables only: authorized archive reader unavailable in isolated source. |
| 10 UI | Pending | Menu consistency, docking, palettes, shortcuts, progress/errors, accessibility, DPI and 1080p/1440p/4K testing. |
| 11 Performance | Pending | Measure cold/warm startup, asset load, real per-frame timings, CPU/GPU, RAM/VRAM, decode/upload queues, budgets and cancellations versus matched baseline. |
| 12 Platforms | Partial | New GCC/Clang portable CI matrix configured, not run on Linux here. Ten portable suites passed on Windows (nine baseline suites plus JSON safeguards). Native Linux app and cross-vendor GPU matrix not verified. |
| 13 Safety/recovery | In progress | Vehicle package bounded checksums and reads, path checks, contained regular files, indexed sidecars; new adversarial regression cases. Shared JSON parser depth/Unicode and numeric range safeguards tested; native ZIP pairing fixed. Other importers, recovery, device loss, sanitizers, archive fuzzing remain. |
| 14 Tests | In progress | 9 baseline portable suites passed; 10/10 after JSON and other changes; first full Windows 26/27; rerun using PowerShell 7 passed 28/28. Actual BMW clean-install and project round trips plus 60-second synthetic 2,650-cycle stress passed. Other representative asset/UI tests, fault injection and one-hour cross-workspace soak remain. |
| 15 Visual evidence | Pending | Actual Phase 4 BMW baseline screenshot saved; final clean-extracted ZIP capture and inspected 1920x1080 comparison complete for BMW. Earlier 4K comparison is not a new candidate validation. Capture actual app, same assets/camera/lighting/resolution. |
| 16 Docs | In progress | This tracker and scoped feature matrix; release/guide inventory reviewed. Full README, validation, notices/assets audit remain. |
| 17 Release | In progress | Public release packaging now includes Vehicle Porter native source importer helper and Blender tools, miniz/cgltf notices and layout check. Historical Phase 4 package layout and helper usage checks passed; deliberately missing helper rejected. New Linux portable CI gate pending remote execution. Private alpha ZIP built, checksummed and clean-extracted; actual BMW ZIP imported and rendered. No publication. |
| 18 Acceptance | NOT READY | Do not promote to v1.0. Complete mandatory gates below or narrow scope honestly. |

## Current change details

- Vehicle project reads reject non-regular files, unsafe path components, symlink redirects, resolved paths outside the package, files over 256 MiB (8 MiB for manifests and native index), duplicate index entries, unlisted native files or LODs.
- FNV checksums are integrity checks, not authentication. Package parsing is not a security sandbox; concurrent modification and other import paths still require audit. Existing texture/LOD path behavior is more restrictive; valid files must be contained in the selected project.
- Explicitly test bad paths, oversized inputs and omitted native sidecar entries in addition to normal project round trips. ZIP selects a base YFT with matching high variant while rejecting ambiguous unrelated models. Shared JSON parser rejects excessive nesting, invalid Unicode escapes and out-of-range integer conversions (legacy non-finite decoding remains supported). Symlink test is conditional on host privileges.
- Package checks inspect required runtime/docs/licenses and invoke the helper without game assets. Packaging of native source import is not enabling native resource writing.
- Public CI now proposes Linux portable tests, not a completed native Linux port.

See [validation evidence](docs/V1_VALIDATION.md) for quantitative results and local evidence locations.

## Mandatory gates

- [x] Complete application regression suite on candidate (28/28).
- [x] Clean extracted private alpha checkpoint launches and imports BMW ZIP.
- [ ] All advertised major workspaces exercised with representative authorized assets.
- [ ] No reproducible release-blocking crashes within tested scope.
- [ ] Project save/reopen/recovery verified for supported projects and migration.
- [ ] Extended soak and memory growth investigated, repeated after fixes.
- [ ] Supported import/export operations independently tested.
- [ ] Unsupported/experimental operations correctly labeled or disabled.
- [ ] Matched graphics and UI evidence at specified resolutions (BMW 16:9 sheet completed; other required views/resolutions remain).
- [ ] Known limitations and support scope documented and reviewed.
- [ ] Full license and redistribution review (license files packaged; layout/native helper and raw-resource extension scan passed).
- [ ] Installation and build documentation validated.
- [x] Stable executable preserved and rollback available.

## Resume instructions

Work in this isolated branch, not the original Phase 4 worktree. Retain existing
version and native writing restrictions. Build outputs and initial logs are in
the sibling work directory; the portable baseline and post-change logs are
portable-build.log and portable-after.log. The first compiler failure is in
v1-baseline-build.log in the isolated root. Use the Release configuration
with CMAKE_TRY_COMPILE_CONFIGURATION=Release and embedded MSVC debug format
if C1902 recurs. Update this tracker with actual results; do not count CI
jobs until they run. Stop only on a genuine blocker or execution limit and
record what is still needed.
