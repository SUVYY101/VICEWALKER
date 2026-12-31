# Phase 79 — Vehicle material resolution

## Implemented

- The archive index exposes 64-bit names and auxiliary 32-bit JOAAT values separately. Duplicate matches remain lists. Compact place caches cannot supply missing auxiliary values.
- When a full decoded TOC is available through the existing reader, a separate local column cache can be restored after checking the original header. This does not modify archives. Old compact caches alone cannot regenerate auxiliary values.
- Vehicle metadata lookup follows the vehicleinfo Data records and dependency JOAATs to variation resources, then attempts to resolve complete 256-slot tables against common_vehicle definitions. Duplicate definitions remain unresolved.
- The vehicle inspector exposes raw shader constants, texture bindings, shader family hints, independent COLOR0 and COLOR1 alpha histograms, candidate table entries, raw kind, colour, finish and cabin flags where present. Select a part and use Isolate part to inspect its geometry.
- Vehicle preview and thumbnails no longer assign the first paint kit color to every matching shader. World-prop interpretation and showroom lighting are separate.

## Evidence and limits

The source layout is informed by [OpenSix vehicle metadata](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Port/Gta6VehicleMetadata.cs#L582-L649) and [SixNG material names](https://github.com/holdmysocks/SixNG/blob/8c78027fff030427d07b541190fae4183673de1c/crates/sixng-core/src/material.rs#L18-L52). These are research references. Their interpretations have not been independently confirmed for the local resources. No third-party implementation was copied.

Kind 1 and kind 3 are documented by OpenSix as paint and fixed material respectively. The inspector displays the raw kind. A paint-kind record alone does not establish primary versus secondary configuration or prove which vertex channel a particular shader uses. Shader-family hints do not establish per-vertex assignments. No native paint mapping is enabled on this evidence.

## Validation

Windows Release builds and synthetic regression tests passed. The local metadata probe was run for Carbonizzare, Buffalo6, Toros, Akane, Coquette4 and Itali RSX. All six stopped at auxiliary JOAAT lookup because the build lacks the optional archive reader and the installed compact TOCs omit that column.

The full native chain, persisted full-column cache restoration, paint configuration changes and matched visual comparisons remain unverified. No screenshots or claims of native material parity are supplied. The existing reader dependency must be available through an authorized installation before these checks can proceed.

## Next verification

Compare each dependency and duplicate against an independent reader using authorized local data. Confirm variation traversal order, material kind and configuration mapping, and shader-specific channel usage. Then test multiple colors in matched front, rear, side and interior views, checking glass, lights, grilles, exhausts, wheels and trim. Keep native export disabled.

## Reader dependency check

The existing CMake integration expects a separately supplied
`third_party/rpf9crypt/CMakeLists.txt`, a target named `rpf9crypt`,
and `rpf9crypt_copy_runtime`. The bridge uses C++20 reader headers and
the optional Unicorn runtime. This checkout contains no reader source,
license or version pin. Its exact supported version and license therefore
cannot be established from the repository. The project MIT license does
not establish the missing component's license.

The local cache contains 4,373 compact LWT1 TOCs and no full column
tables. The compact format omits auxiliary JOAATs. No local
`rpf9crypt` source directory was found in the workspace, Codex or temp
directories searched. The required-reader CMake option fails clearly when
the component is absent. The normal Release build still works with the
optional reader disabled.

The supplied [forge9 repository](https://github.com/nineforge0/forge9)
documents an independent Rust toolkit under MIT. Its
[format reference](https://github.com/nineforge0/forge9/blob/main/docs/rpf9_format.md#entry-names-and-recovery)
identifies column `b7076b6245d35fb5` as a 32-bit name hash and leaves the
meaning of the 64-bit `73bcb72dce74f11f` column unconfirmed. Its
[NOTICE](https://github.com/nineforge0/forge9/blob/main/NOTICE) describes
external cipher material requirements. This is useful format research,
but it does not supply the C++ target or establish a compatible reader
version. No crypto implementation, keys or archive-writing functionality
was incorporated.

To continue, the owner needs to provide the separately licensed supported
reader or authorized full decoded TOCs and accessible resource data.
Rebuilding an index from compact TOCs cannot recover the omitted column.

The required-reader configuration was tested and failed as expected.
The standard Windows Release build passed all nine regression suites.
World, Clothes and Model Viewer opened and produced smoke-test captures.
All six material probes still stopped at auxiliary JOAAT lookup. Matched
paint comparisons and independent native assignment validation remain
blocked. No game archives or project files were changed.
