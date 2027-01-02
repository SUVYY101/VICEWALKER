# ViceWalker independent pre-merge review

## Executive summary

**Verdict — REQUEST MAJOR CHANGES.** Do not merge this checkpoint yet. The Windows build and all 28 registered CTest tests pass, and a complex local BMW imports and round-trips. Those results do not cover the reproduced package-path escape, the real ZIP selection failure, or a shared rendering-path regression identified by source review. The checkpoint itself describes substantial workflows as experimental.

Reviewed public main `7d441a29f87552064e85e9b336c1efb3a2f967e9` and local `milestone/v1-production-readiness` at `b4fd4f8963c4ca3ab8c1577fe6d21ac18824f224`. Remote main was rechecked at the end of review. No merge, push, publication, stable executable replacement, or source fix was performed.

## Findings

### High — imported texture paths can escape the model directory through a Windows junction

`src/model_asset.cpp` checks texture paths lexically and joins them to the model directory. It does not resolve and enforce the directory boundary. `src/vehicle_porter.h` validates the resulting file and copies it into the saved package. A controlled local glTF referencing a harmless canary through a directory junction imported and saved successfully, including the canary's contents under the package's textures directory. Absolute paths and explicit parent segments were rejected in a separate probe. This is a local import/save disclosure risk if the resulting package is shared. No real private file was used.

Require canonical containment for every external dependency at import and again when opening/copying it. Reject reparse-point escapes and address time-of-check/time-of-use races. Validate that copied resources are supported image data and add junction, symlink, traversal and replacement regression tests. The package reader has stronger containment checks than the model importer.

### High — shared project shader loses existing world/editor lighting behavior

The inherited change to `src/world_view.cpp` replaces `projectps` for all project materials. It removes the prior grading, cloud, haze/brightness and local-light contributions and writes zero to the auxiliary render targets. Existing project rendering still binds `projectPs_` at the project draw sites and uploads the project light buffer. The new showroom branch does not isolate the changed default path. This is a source-confirmed behavioral regression for project materials; a matched in-world visual comparison was not completed because the local world load did not finish during the review window.

Restore the baseline project shading and auxiliary outputs for non-showroom draws. Put showroom behavior behind an explicit mode or separate shader, and add a matched world/interior render regression with local lights, fog and post-processing.

### High — supported ZIP import rejects a realistic single-vehicle package with tuning parts

The local BMW archive extracted successfully, but contained 85 model candidates including the base, high-detail companion and tuning parts. The actual `extractVehicleZip` / `selectImportModel` functions rejected it with “Expected one vehicle model (a matching base/_hi YFT pair is allowed). Select a specific file.” The same selection logic is used for folder import. Selecting the extracted base YFT directly works. The tracker describes a clean-extracted ZIP acceptance; that is not evidence that the ZIP import button handles this archive.

Identify the base vehicle using a manifest or explicit user selection, distinguish tuning components from independent vehicles, and retain ambiguity handling for genuine multi-vehicle packs. Add this package shape as a regression fixture.

### Medium — resource limits and diagnostic coverage are uneven

The native helper caps the initial YFT and companion size but reads neighboring YTDs with `fs::read` without a comparable size limit (`tools/vehicle-native/src/main.rs`). It also replaces a failed bone read with an empty list. A malformed or oversized input can consume substantial memory or silently lose rig information. The helper process isolates ordinary crashes but does not impose a memory budget. Add per-file and aggregate decode budgets, explicit bone-read diagnostics and malformed/oversized tests. No exhaustion test was run.

### Medium — direct CMake builds can silently omit BCPack support

A fresh configuration without `BCPACK_LIB` built and passed the tests while reporting BCPack unavailable. The normal build script supplies it. Reconfiguring with a separately built BCPack library also succeeded. This is inherited behavior from public main, so it is not a newly introduced regression. Make supported release configurations fail clearly when the decoder is missing and expose the reduced capability in diagnostics.

### Medium — acceptance coverage remains incomplete

Only one complex local custom vehicle was independently checked. The BMW produced four LODs and 122 bone records, with four unresolved texture warnings. The packaged native helper succeeded, and a separate probe using the production project serialization functions saved and reopened 195 parts and four LODs. The rendered comparison shows both sides, but does not independently establish source-material fidelity, all pivot transforms, or native game compatibility. No second or third complex authorized vehicle was established for this review.

World, vehicle, clothes and archive loading require an available game configuration and archive reader. The clean-profile world smoke test did not reach capture within 35 seconds. The public-baseline world attempt was also still loading when stopped. No full real-world, wardrobe, animation playback or media decode acceptance is claimed. The clean package opened Media and Animation empty-state views; texture default views were captured on both revisions.

## Build and regression results

- Built public main and the development branch from source with Visual Studio 2022 Release and CMake. Both builds succeeded.
- Independently ran branch CTest with BCPack enabled. **28/28 passed** in 11.84 seconds on the packaging rerun. This includes native vehicle, animation, media, editor, graphics and texture suites. Passing tests are not proof of end-to-end feature parity.
- Built a private checkpoint with `tools/package-v1-checkpoint.ps1`, which reran the tests and passed its layout/helper checks. Extracted it into a new temporary directory and exercised its executable and helper. The packaged ZIP SHA-256 was `AFA9E4B879D9FD8AB2A91F472AAD5D01A89540AE7FE215FC0C44139EACB28B77`.
- The build reported the separately supplied archive reader unavailable, using cached tables only. This also applies to the public-style source build. It limits live archive acceptance testing here.
- The packaged licences directory included the pinned rage-formats Unlicense, Bink Apache 2.0, miniz MIT and Rust dependency notices. The packaging script completed. This is a notice inventory check, not a legal opinion.
- Windows CI runs CTest before artifact upload and draft creation. The workflow also checks portable tests and a startup capture. Remote CI execution was not independently triggered.

## Feature compatibility matrix

| Area | Independent result | Status |
|---|---|---|
| Texture | Default view on both builds; decode tests pass | Partial |
| World / interiors | Editor and graphics tests pass; shared shader regression in source; live scene load incomplete | Blocked for approval |
| Vehicles / Showroom | Existing preview tests pass; Porter rendered the real BMW | Partial |
| Vehicle Porter YFT/YTD | Direct BMW import, four LODs, project round trip pass; unresolved textures remain | Experimental |
| Vehicle Porter ZIP / folder | Real ZIP selection fails after extraction; folder uses same selection rule | Failing for tuning packs |
| Clothes | Registered selection tests pass; real outfit playback not verified | Partial |
| Animation | Decoder and timeline tests pass; empty-state UI opens; live rig playback not verified | Partial |
| Media | Decoder and core tests pass; packaged empty-state UI opens; long playback not verified | Partial |
| Native authoring | UI explicitly disables native export; no native serialization compatibility established | Unsupported |
| Linux | Portable CI configured; Windows GUI not validated on Linux | Experimental |

## Merge analysis

Public main is the merge base. The branch was zero commits behind and eight ahead at review time. The full three-dot diff spans 71 files, including inherited Phase 4 changes, with 13,473 insertions and 102 deletions. No tracked files were deleted. A fast-forward is possible if main remains unchanged. That does not establish behavioral compatibility. The shared shader is the most consequential inherited change; no other missing public files were found in the tracked-file comparison.

## Visual evidence

These are actual application backbuffer captures, 1920 × 1080, collected locally. They are private review evidence and should be checked for redistribution rights before any publication.

- [Public main default texture workspace](../../review-evidence/public-main-default.png)
- [Candidate default texture workspace](../../review-evidence/candidate-default.png)
- [Packaged candidate Media workspace](../../review-evidence/candidate-media.png)
- [Packaged candidate Animation workspace](../../review-evidence/candidate-animation.png)
- [Candidate BMW source and converted preview](../../review-evidence/candidate-porter-loaded.png)

The default views are a matched startup comparison. The BMW image compares two candidate views using the same scene settings. It does not compare against the source application's renderer. No matched world lighting screenshot was obtained.

## Required fixes and merge strategy

1. Fix external dependency containment and add adversarial tests before accepting shared packages.
2. Restore baseline project rendering outside the showroom and verify matched world/interior captures.
3. Fix ZIP/folder base-model selection and retest the real tuning package.
4. Bound native resource reads and surface missing rig data. Test malformed inputs and cancellation.
5. Complete real-asset workspace checks, material/pivot comparisons, clean-install tests and CI on the corrected revision. Keep unverified native writing disabled.
6. Refresh public main and review the entire new diff. Prefer a reviewed pull request with required Windows and portable gates. Fast-forward only if the ancestry still permits it. Preserve the stable executable until acceptance passes.

## Remaining experimental functionality

Native GTA VI writing and addon compatibility remain unsupported. Vehicle material and rig fidelity, physics, Blender round trips, broad vehicle classes, real workspace playback, device-loss recovery and extended soak testing remain unverified. The tracker explicitly marks these areas incomplete. No claim of full production readiness is warranted.
