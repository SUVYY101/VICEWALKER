# v1 development checkpoint — validation evidence

This report records the final Windows build and pending runtime acceptance. All new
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
| Final matched screenshot and real ZIP UI path | Pending |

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
Original user-provided car has not been edited or included in a candidate.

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
