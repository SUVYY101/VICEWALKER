# Phase 80 — Vehicle material dependency research

## Result

The compact LWT1 cache contains the 64-bit name hash and location, but cannot recover the auxiliary 32-bit JOAAT by itself. A full, already decoded TOC can supply that column. The optional offline import checks the archive header, row names and locations against the existing cache and stores a separate sidecar. It does not decrypt an archive or establish that an auxiliary hash is semantically correct. A matching header and rows are necessary checks, not independent proof of provenance.

No native paint mapping is independently verified. In particular, COLOR0 and COLOR1 must be inspected separately. The available local compact cache cannot establish the complete vehicleinfo → variation → material definition → shader → color chain. Paint remains unresolved where this chain cannot be established. No new shader approximations or per-vehicle overrides were added.

## Research matrix

References below are pinned to the inspected revisions. Source inspection is documented evidence, not a runtime compatibility test.

| Repository / revision | Source and finding | License / status |
| --- | --- | --- |
| [Research index](https://github.com/Ahmet-Dedeler/awesome-gta6-reverse-engineering/tree/dcad7cc030e7d390ada18b6e27b0b6fd977065c6) | `README.md` links research projects. An index does not independently validate their claims. | License requires separate review; no code incorporated |
| [rpf9](https://github.com/zeozeozeo/rpf9/tree/c34d9c4f632d5dae4e9bcb0313e989cedc5e0ad) | `src/entry.rs` and [API docs](https://docs.rs/rpf9/latest/rpf9/) describe entry decoding. Public parse is not a decoded-column-only API. Rust dependency, version 0.3.0 at inspection. | Unlicense; documented, unverified on local archives |
| [forge9](https://github.com/nineforge0/forge9/tree/4381033b41de3bcddb2ef2c267ceaa14a5ccf5e6) | [docs/rpf9_format.md](https://github.com/nineforge0/forge9/blob/4381033b41de3bcddb2ef2c267ceaa14a5ccf5e6/docs/rpf9_format.md) documents column identifiers, record layouts and alignment. Its reader has additional external requirements. | MIT; documented, unverified locally |
| [flordia-dc](https://github.com/shatter9652/flordia-dc/tree/25a836fc65a42ce195de7f4c55447bafedf7f83b) | `linux-rpf9-ro/README.md` describes a Linux read-only filesystem. It is not a Windows C++ replacement and requires external decoded key tables. | License not established; no code incorporated |
| [XSXEmu](https://github.com/daeken/XSXEmu/tree/681b72e4c1e85fbb752fda8ba5aad8b1a9cc4153) | Emulator research is not an archive metadata API. Proprietary and decompiled implementations excluded. | MIT project metadata; unsupported as backend |
| [OpenSix](https://github.com/mybugga/OpenSix/tree/b03e44a382e51737d1178d12ba527c9ae780626d) | [Gta6VehicleMetadata.cs](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Port/Gta6VehicleMetadata.cs#L582-L649), vehicle dependency and material table parsing around lines 582–649. Kind 1 and 3 are interpreted as paint and fixed in this implementation. | GPL-3.0; documented interpretation only, no code copied |
| [SixNG](https://github.com/holdmysocks/SixNG/tree/8c78027fff030427d07b541190fae4183673de1c) | `crates/sixng-core/src/material.rs` provides shader-family classification hints. These do not prove per-vertex paint selection. | GPL-3.0; documented, unverified |
| [ViceViewerVI](https://github.com/rpfexplorer/ViceViewerVI/tree/d9454a4472e512f72ababbf3cd71d34a9bc03aef) | `src/Core/VehicleInfo.cs` provides vehicle metadata handling for its target platform. Cross-platform parity remains unverified. | MIT; documented, unverified |
| [gta6-explorer](https://github.com/HolyRoses/gta6-explorer/tree/bbe8d5b0e1ada51b22ede2f40f6fee2048052f70) | `gta6x/psin_references.py` provides PSIN reference research. References alone do not establish paint masks. | MIT; documented, unverified |
| [PercyStar](https://github.com/rpatty-dev/PercyStar/tree/27e8eac9857a58a4e27cda4b103b4425a2976bf2) | `src/vehicle_data.rs` describes vehicle data and PSIN inheritance. Parent precedence requires validation against the target build. | Custom non-commercial attribution and share-alike license v1.2, including naming requirements; no code copied |

GPL projects are research references only. Integrating their code would require a separate licensing review and compliance with applicable GPL obligations. Do not redistribute game data or proprietary implementations.

### Platform boundaries

OpenSix and SixNG describe Xbox Series inputs. ViceViewerVI documents PS5 versions 01.002.001, 01.002.002 and 01.003.000. PercyStar describes Xbox Series X data. These are developer-reported targets. No Xbox/PS5 equivalence was independently tested here. The local probe used the Xbox 1.0.2.1 installation. SixNG's map tint findings apply to the shader families it names and do not establish vehicle paint semantics.

## Archive records

ViceWalker treats the following as its 64-bit name column identifier. Forge9 leaves its semantic meaning unconfirmed. The identifier is `73BCB72DCE74F11F` and the auxiliary identifier is `B7076B6245D35FB5`. Both namespaces can contain collisions. Never replace a 64-bit name with a 32-bit JOAAT or silently choose an ambiguous match.

The references describe 24-byte wide and 20-byte compact record encodings. The existing local reader also recognizes a distinct 16-byte column form. Their names and strides are not interchangeable. Local fixture tests establish parser behavior only. Neither record equivalence nor Xbox/PS5 byte-for-byte compatibility has been independently established on accessible full tables.

The optional rpf9crypt dependency is absent. Its source, version and license are not bundled, so it cannot be safely substituted with a repository requiring cipher material. This phase does not implement decryption or protection bypass. An authorized provider can supply already decoded metadata for offline comparison.

## Material evidence

- COLOR0: retain the raw attribute separately. OpenSix provides a candidate material-ID interpretation for a particular layout. Universal semantics are unverified.
- COLOR1: retain the raw attribute separately. Tint indexing is a candidate interpretation that depends on shader and layout. It is not interchangeable with COLOR0.
- Material kind and color configuration: candidate table entries require the referenced common material definitions and shader bindings. No global fallback to body paint is justified.
- Clearcoat, metallic, glass, lights and packed channel meanings remain shader-specific and unverified. Keep the previous native preview behavior for unresolved entries.

## Validation boundaries

Synthetic tests validate column bounds, missing values and collisions. Offline import validation checks identity and locations against the cache. These checks cannot validate proprietary shader semantics. Local compact caches lack the auxiliary column, so Carbonizzare, Buffalo6, Toros, Akane, Coquette4 and Itali RSX cannot yet be verified across paint configurations. Matched before/after material screenshots remain outstanding.

The Windows Release build passed all 10 CTest checks, including the nine existing suites and the new synthetic import/restart test. The six local material probes all returned `auxiliary JOAAT index: built without third_party/rpf9crypt` with zero resolved tables. The smoke test also rejected a stale archive header and mismatched row data. No native paint corrections were verified.

## Next steps

1. Obtain an authorized decoded TOC for the exact archive version, with provenance, and import it into a separate cache.
2. Restart and compare both hash namespaces, including ambiguous references.
3. Verify vehicleinfo, variation, common material and shader bindings against independent authorized evidence.
4. Validate multiple colors on the six vehicles with matched camera and lighting. Record unresolved assignments before claiming native accuracy.

Native export remains disabled. Original archives remain read-only.

## Offline import and test

Use only an authorized, already decoded full TOC matching the archive and its existing cache. The source is read only. Import creates a local sidecar, not a game archive.

```text
ViceWalker.exe --import-decoded-toc GAME_DIR ARCHIVE_STEM BASE_HEX DECODED_TOC REPORT
ViceWalker.exe --check-decoded-toc GAME_DIR ARCHIVE_STEM BASE_HEX REPORT
```

Set RPF9_TOC_DIR to the cache directory if using a separate cache. BASE_HEX is the table offset in the archive. The check command starts a new process and reports counts and ambiguous hashes. The import rejects header, name and location mismatches. Keep the provenance of the source TOC with the research records.

The synthetic smoke test exercises import, restart, duplicate JOAATs and rejection without using game assets. It does not establish native paint accuracy.
