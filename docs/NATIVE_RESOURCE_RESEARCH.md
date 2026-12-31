# Native resource research

Research snapshot, 2026-12-30. Scope is read-only source inspection and limited local diagnostics. No renderer, archive writer, shader, or native-export changes are part of this audit. See [compatibility matrix](NATIVE_RESEARCH_MATRIX.md) for pinned revisions and licensing.

## Evidence classes

* **Independently verified** means checked locally by a reproducible hash calculation or direct observation described below. Source inspection independently establishes what a program does, not what the game does.
* **Documented but unverified** means a repository describes or implements an interpretation without an independent game/runtime comparison here.
* **Experimental approximation** means a preview choice without established native equivalence.
* **Unsupported** means no verified interpretation or test in this audit.

## Vehicle material path

The strongest candidate is the variation table, not a mesh-name rule. [OpenSix MaterialTable](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Port/Gta6VehicleMetadata.cs#L581-L656) describes following a vehicleinfo dependency list through the archive's JOAAT column to a variation resource. It reads 256 material names and separately reads cabin flags. Common vehicle records classify a material using the kind field. This is documented but unverified for ViceWalker rendering and for PS5.

| Field | Interpretation | Evidence |
| --- | --- | --- |
| `E59AA857`, `42A27F04` | Model-info type and dependency member | Documented but unverified |
| `F14244FD`, `2EFFF0AE`, `4F9F7603` | Variation type, list and material-name hash | Documented but unverified |
| `7AB682E7` | Cabin flag per material ID | Documented but unverified |
| `F1379639`, `ADB52EC3` | Common material type and kind. OpenSix treats kind 1 as paint and 3 as fixed | Documented but unverified |
| `5BDC13E3` | Colour member hash. Low byte is red in the OpenSix interpretation | Hash independently verified for `colour`; byte order documented but unverified |
| `C8313558` | Finish member, usual value 232 in OpenSix | Documented but unverified |
| vertex semantic 24 / COLOR0 alpha | Candidate material ID for vehicle body draws | Documented but unverified; do not apply to arbitrary shaders |
| `19DF25D7`, `2C8D7182` | Distinct vehicle/tint palette bindings in SixNG | Documented but unverified; resolve the actual binding and dimensions |
| vertex semantic 25 / COLOR1 alpha | Tint ramp row in ViceViewerVI | Documented but unverified; not interchangeable with COLOR0 material ID |

An independent lowercase JOAAT calculation returned `5BDC13E3` for `colour`, `4AA38282` for `standard_vehicle_2lyr`, `FA9CC069` for `standard_vehicle_glass`, `2C8D7182` for `tintpalettetex`, `5FBD8E4D` for `rims` and `85BE39BE` for `tyres`. This verifies spelling/hash pairs only. It does not verify parameter behavior or material assignment.

The local read-only diagnostic opened Carbonizzare vehicleinfo, found three dependency values and enumerated 1,523 common colour records. The cached place index omitted the auxiliary JOAAT column, so the diagnostic did **not** resolve the variation table. No complete per-vertex paint assignment, shader output, or runtime comparison was independently verified. The experimental diagnostic code was removed after testing. No game archive was changed.

## Shader and texture interpretation

[SixNG shader census](https://github.com/holdmysocks/SixNG/blob/8c78027fff030427d07b541190fae4183673de1c/crates/sixng-core/src/material.rs#L20-L52) distinguishes body, wheel, tyre, reflector, glass and emissive families. These are shader roles, not proof that every part using a body-capable shader receives the primary paint. [SixNG palette sampling](https://github.com/holdmysocks/SixNG/blob/8c78027fff030427d07b541190fae4183673de1c/crates/sixng-core/src/export.rs#L1812-L1886) describes a separate palette path using a blue vertex channel. [ViceViewerVI bindings](https://github.com/rpfexplorer/ViceViewerVI/blob/d9454a4472e512f72ababbf3cd71d34a9bc03aef/src/Core/Model.cs#L166-L228) distinguish colour maps, linear data and tint palettes. These paths must be identified by shader and texture layout first.

The existing [ViceWalker material implementation](../src/native_mesh.cpp) uses vertex channels and shader families to select preview paths. Its preview finish and fallback values are approximations. A shader name alone cannot establish primary/secondary paint, glass opacity, light emission, or trim identity. Keep raw bindings and unknown parameters intact. No verified general mapping from primary/secondary/tertiary vehicle colour indices to every material was established here. Headlight reflector and lens layers must be resolved separately. Glass transmission, blend order, emissive state, packed roughness/metallic channel meaning and clearcoat defaults remain unsupported as exact native behavior.

## Wheels and dependencies

[OpenSix wheel metadata](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Port/Gta6VehicleMetadata.cs#L273-L312) describes rim and tyre slots and distinguishes them from ordinary bone-attached mods. [PercyStar vehicle data](https://github.com/rpatty-dev/PercyStar/blob/27e8eac9857a58a4e27cda4b103b4425a2976bf2/src/vehicle_data.rs#L1-L35) follows PSIN parent records with nearest-definition precedence. Neither establishes a complete visual wheel transform for every vehicle. Active recipe selection, left/turned flags, independent rim and tyre scaling and front/rear differences require per-model validation. Existing physics-bound fitting remains experimental.

## PSIN and unresolved references

[HolyRoses PSIN parser](https://github.com/HolyRoses/gta6-explorer/blob/bbe8d5b0e1ada51b22ede2f40f6fee2048052f70/gta6x/psin.py#L216-L376) and [reference binding](https://github.com/HolyRoses/gta6-explorer/blob/bbe8d5b0e1ada51b22ede2f40f6fee2048052f70/gta6x/psin_references.py#L13-L65) expose structural references. [6to5m PSIN validation](https://github.com/DesignWithTommy/6to5m/blob/5d62e745bb4413d7f21923b23c713b6651728868/src/model/psin.rs#L1-L42) checks section framing. A resolved structure or JOAAT is not a verified semantic name. Preserve unknown hashes, types and raw values. Unresolved in this investigation include the full `4F9F7603` mapping for the selected local model, exact paint slot selection, packed shader defaults, wheel attachment transforms, and light-state bindings.

## Platform scope

Local observation used the Xbox Series 1.0.2.1 archive set. PercyStar and SixNG describe Xbox-focused decoding. ViceViewerVI describes a PS5 workflow. No PS5 fixture was available for independent comparison, and a matching PSIN hash is insufficient to infer identical layout, texture tiling, shader binaries or defaults. Do not transfer Xbox offsets or shader constants to PS5 without checking platform-specific resources.

## Prioritized roadmap

1. Build a read-only, isolated archive-column and dependency probe. Verify index mapping against a second reader, including cached index behavior, and retain unresolved references.
2. Compare material IDs, variation entries, common records and actual shader bindings for Carbonizzare and several other vehicles. Record per-part evidence and unknowns before changing rendering.
3. Validate primary/secondary assignment across multiple paint configurations and compare matched views. Confirm grille, glass, trim, lights and interior stay independent.
4. Probe active wheel recipes and attachment transforms on cars and motorcycles. Keep approximate fitting explicitly labeled until dimensions and axes are verified.
5. Extend the same evidence model to clothing, model and world materials. Validate each consumer separately and keep native export disabled.

No third-party implementation was incorporated. See the matrix for license restrictions. No native compatibility or runtime parity is claimed.
