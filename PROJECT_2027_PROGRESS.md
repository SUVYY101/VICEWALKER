# Project 2027 progress

Private development worktree on `project-2027`. No publication or stable executable replacement.

## Baseline

Source revision `2508ce8`. Stable executable SHA-256 `D294E097CA98BACCCEAC4014C20D9AFDB728428AAC2EC97441C698C6BEB7A44C`. Original working directory remains untouched. Five existing local research documents were copied into the worktree.

## Phase status

| Phase | Status | Evidence and next action |
| --- | --- | --- |
| 0 Baseline | Verified complete | Isolated worktree, source and stable hash recorded. |
| 1 Integration | Partially verified | Windows Release built, 21/21 CTest passed. Separate archive reader source absent. |
| 2 World graphics | Implemented, awaiting validation | Bounded depth-rejected screen-space water refraction compiles with FXC. World smoke rendered; matched visual validation and full shadow/TAA work remain. |
| 3 Showroom RC4 | In progress | Fixed explicit glass routing for hidden and inactive LOD surfaces. Visibility regression covered; visual glass validation remains. |
| 4 Vehicle native research | Blocked | Requires independently verified native bindings and the separately supplied reader. |
| 5 Clothing | Not started | Existing preview retained. |
| 6 Texture | In progress | DDS export preflights mip and array layouts and size limits. Synthetic tests pass; native export still needs the reader. See [DDS validation](docs/PROJECT_2027_DDS_EXPORT.md). |
| 7 Editor | In progress | Multi-selection duplication now uses one undo step and remaps selected parents. Project-level regression tests pass. Interactive validation remains. |
| 8 Animation | Fixture verified | Original two-actor skeletal fixture, skin matrices, transport and camera controls under Tools. No native animation decoding. |
| 9 Portability | Partially verified | Seven portable-only tests pass on Windows, including project and interior round trips. WSL is unavailable. See [the migration plan](docs/PROJECT_2027_PORTABILITY.md). |
| 10 Discord | Not started | Existing integration retained; live credentials and artwork verification remain. |
| 11 UI | Not started | Existing UI retained. |
| 12 Private README | Implemented, awaiting validation | See `docs/PROJECT_2027_README_PREVIEW.md`. Public README unchanged. |
| 13 Performance | Partially measured | World soak CPU timings and memory are recorded in [the soak report](docs/PROJECT_2027_SOAK.md). No GPU timing comparison. |
| 14 Stress | World soak completed | Latest executable completed 3,600 seconds with watchdog, orbit and weather/quality changes. See [r3 results](docs/PROJECT_2027_SOAK_R3.md). Other workspaces remain untested for an hour. |
| 15 Visual comparisons | Partially verified | Two 4K matched stable/candidate world pairs captured and inspected locally. Full scene matrix remains outstanding. |
| 16 Private candidate | Partially verified | Private r3 package extracted and started successfully. All 39 manifest hashes matched. Reader dependency remains absent. |

## Validation

The initial baseline passed 19/19 CTest suites. The final modified Release passed 21/21. The water pixel shader compiled with FXC for `ps_4_1`. A local world smoke capture rendered from cached data. This does not establish native archive decoding.

Native resource writing remains disabled. Game files and private caches must stay local.
