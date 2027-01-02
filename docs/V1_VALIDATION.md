# v1 development checkpoint — validation evidence

This report records the final Windows build and limited runtime acceptance. All new
work is in the isolated milestone branch; the original Phase 4 worktree and
stable executable remain untouched. Native serialization remains disabled.
The public-style CMake build reports the archive reader unavailable (cached
tables only). This restricts representative world/clothes/archive tests.

## Reproducible results

| Check | Result |
|---|---|
| Baseline portable MSVC Release | 9/9 |
| Hardened package and ZIP portable MSVC Release | 9/9 |
| JSON safety and full portable suite | 10/10 |
| First full Windows build | Compiled; 26/27 CTest passed; one test blocked at Windows PowerShell authorization |
| Decoded TOC synthetic smoke, direct PowerShell 7 | Passed, also passed as a separate PowerShell 7 process |
| Final Windows CTest | 28/28 passed after CMake selected PowerShell 7; 12.62 s |
| Release package layout with historical Phase 4 binaries | Required files/notice collection and native helper usage passed; omitting helper correctly failed |
| Linux GCC/Clang CI | Configured, not run |
| Real local BMW G80 custom model | 195-surface import with new native helper; 5.59 s wall time |
| Real BMW package save/reopen and four LODs | Passed; 195 / 166 / 143 / 129 surfaces, reference checks passed |
| Three additional separate-process real BMW round trips | All passed; 22.77, 23.03, 28.10 s wall; max sampled private bytes 940.87, 982.11, 970.47 MiB; max sampled working set 892.61, 931.94, 921.11 MiB |
| Real baseline screenshot | Existing Phase 4 binary, actual BMW direct import, DX11, 2560x1369 window screenshot; both viewport panels 16:9 |
| Final matched screenshot and real ZIP UI path | Clean extracted package imported the real BMW ZIP; 195 surfaces, same camera and lighting, completed and exited 0. Screenshot saved; 16:9 comparison sheet inspected. |
| One-minute synthetic project stress | 2,650 import/save/reopen cycles in one process, 59 one-second samples, exit 0. Private bytes sampled 0.78–1.21 MiB, working set 4.27–4.47 MiB, handles 49–51. Lightweight synthetic fixtures, not real-asset/UI soak. |

The three round-trip processes included lower LOD loading and are not directly
comparable with Phase 4 timings that omitted it. Memory sampling was 0.5 s;
processes restarted each cycle, so no conclusion about long-session leaks or
GPU VRAM is justified. No claim of source shader fidelity, native hinge
accuracy or additional vehicle-class compatibility is made.

## Evidence locations

Local evidence is outside Git in the sibling work folder to avoid shipping
test resource data, local path information or large screenshots in a release.
Build and test logs: portable-build.log, portable-after.log,
portable-after-zip.log, portable-json-final.log, full-build.log,
full-final-build.log, full-powershell7-final.log, decoded-toc-manual.log, decoded-toc-pwsh.log.
Actual importer log: bmw-native-import.log; round-trip logs:
bmw-native-roundtrip.log, bmw-native-lod-roundtrip.log.
v1-evidence contains baseline-bmw.png, native-roundtrip-memory.csv,
native-roundtrip-summary.csv and per-run native round-trip stdout/stderr.
Original user-provided car has not been edited or included in a candidate. The final clean-extraction screenshot is checkpoint-bmw-zip.png; bmw-before-after-16x9.png is a 1920x1080 sheet made from the two actual screenshots with proportional crops. synthetic-stress-memory.csv and synthetic-stress.txt record the limited synthetic stress test. The baseline DX11 screenshot reported 21 FPS / 46.9 ms, and the checkpoint 21 FPS / 47.1 ms; these are instantaneous overlay readings, not a controlled GPU performance benchmark. GPU timing/VRAM unavailable in those captures. Baseline capture process was 109.64 s (direct YFT), final process 83.50 s (ZIP); different execution circumstances preclude a speedup claim.

## Limitations and next acceptance work

- Real world/interior/clothing and archive browsing require a supported
  authorized reader and configured local authorized asset library.
- More custom vehicle classes and independent source appearance/hinge evidence
  are needed. The local BMW does not establish universal compatibility.
- No Linux GUI build, multiple GPU-vendor tests, extended cross-workspace soak,
  full GPU diagnostics or 1080p/1440p/4K UI matrix has been completed.
- Native resource writing and game addon export remain unsupported.
- A stable application's supported scope may eventually reach 1.0 without
  native game serialization, but the current checkpoint is not yet ready.

## Private package disposition

The gated private Windows development ZIP is ViceWalker-v1-readiness-dev-win64.zip
(61,013,077 bytes). It was built from local source revision
902a8482485165445f08062ef6a6b01d31aa5d10 and retains the alpha app version.
SHA-256:

a7ae448b3ffdc2dad13f2c3a6d540b968d0f777ce281b4fc88ff88a6dcb6e5d5

Package-time CTest passed 28/28. Clean extraction layout and helper usage
passed, then the real ZIP import rendered the BMW and exited 0. The package
contains 191 files; extension scan found zero RPF, YFT, YTD, BK2, TTPF or key
files. This basic scan is not a complete secret or licensing audit.
The package includes the tracker as it existed at packaging time, before
clean-extraction and stress validation. This later source report adds that
evidence without changing the tested binary. Nothing was published or pushed.

**Verdict: NOT READY for v1.0.** The packaged private alpha checkpoint is
usable for limited further testing. Native research is not itself a release
blocker; the outstanding supported-workspace and long-soak acceptance is.