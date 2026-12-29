# Vicerpf compatibility research

Development by suvyy. Research only. Native export remains disabled.

## Scope and provenance

Reviewed [vicerpf](https://github.com/0x000NULL/vicerpf/tree/4a14c8a7185edd8e6fe24216bdf048f2ba186d25) at commit 4a14c8a7185edd8e6fe24216bdf048f2ba186d25, targeting Xbox Series 1.0.2.1 in its format document. Sources are the pinned [REFERENCE](https://github.com/0x000NULL/vicerpf/blob/4a14c8a7185edd8e6fe24216bdf048f2ba186d25/docs/REFERENCE.md), [FORMAT](https://github.com/0x000NULL/vicerpf/blob/4a14c8a7185edd8e6fe24216bdf048f2ba186d25/docs/FORMAT.md) and [TEST-LOG](https://github.com/0x000NULL/vicerpf/blob/4a14c8a7185edd8e6fe24216bdf048f2ba186d25/docs/TEST-LOG.md). Statements about native samples and runtime behavior below are the upstream author's reports. They were not reproduced here.

No game archive was opened, modified or redistributed. No protection bypass, runtime injection or external implementation was used.

## Texture dictionaries

The documented type-5 dictionary has hash and pointer arrays at 0x20 and 0x30, with counts at 0x28 and 0x38. Width, height, depth, DXGI format and mip count at 0x38, 0x3A, 0x3C, 0x3F and 0x42 match the fields read by src/texdict.cpp.

Important differences remain:

* Vicerpf describes a dictionary name record with its string at +8, and a model texture reference with a hash at +8. ViceWalker currently reads the name pointer directly. A synthetic name block returns an empty name in the current reader.
* Vicerpf identifies texture kind at 0x3E with values 1, 2 and 3. ViceWalker uses a separate byte at 0x60 to classify kinds. The documented header examples also show 0x60 often begins with 0x41, but its meaning is unknown. This is not proof that 0x60 reliably identifies kind.
* Vicerpf documents element count, element size and tile mode at 0x08, 0x0C and 0x40. The current list reader does not retain them. Do not replace the fields or interpret unknown bits without independently labeled samples.

Vicerpf describes PNG conversion for selected BC and uncompressed formats and DDS for full mip chains and formats without a PNG form. Its DDS import documentation limits supported layouts and describes exclusions for some volumes. A successful conversion exit can include skipped textures. ViceWalker has a different tiled reader and a default mip-0 preview. Matching DXGI numbers alone does not establish equivalent tiling, slice ordering, color space or mip tails.

### Evidence and limits

Existing synthetic tests exercise the actual ViceWalker reader with known RGBA8/BGRA8 pixels and a constructed two-mip layout. The mip placement comes from the existing implementation. A linear 16-pixel palette differs from the current tiled output. These checks identify hypotheses, not native truth. No vicerpf conversion was executed on the fixture, and no native pixel comparison was performed.

## Map metadata

Vicerpf documents PSIN and 0DRP PSO schema walking and XML conversion. Map and archetype records can share names while differing in resource type. Its documentation describes map extents, placement references and separate interior blocks. It reports XML byte round trips for many PSO resources and some map edits in its own runtime tests.

ViceWalker already reads selected PSIN/0DRP structures in src/pres.h and indexes world v73 and archetype v74 in src/world_index.cpp. Project Item, MapCollection and Archetype in src/editor_project.h and src/project_archetype.h contain editor transforms, references, bounds, LOD and flags. They are not a lossless PSO representation. Native schema identity, exact hash widths, unknown fields, streaming extents and original reference encoding need explicit preservation and validation. XML is not directly interchangeable with .lwproj.

## Interior research

Vicerpf describes interior definitions in type files, room bounds and lighting references, portal corner and room indices, per-room or portal entity membership, and entity-set membership including a portal-index convention. The author explicitly describes the interior field meanings as inferred from comparison and unproven in game.

ViceWalker has room transforms and half extents, editor light values, portal vertices and front/back IDs, entity associations and named sets. The project schema does not fully represent native room flags, floor IDs, timecycle references, portal flags, portal-attached entities, set membership indices or unknown fields. Names of sets alone cannot preserve native membership. Native collision association and placement rules remain unverified. No native MLO round trip was tested.

## Licensing and interoperability

The pinned repository contains an MIT license with Ethan Aldrich's notice. Any future reuse must retain the applicable notices and audit each dependency's separate license and provenance. Existing OpenVI and other third-party notices remain in NOTICES.md. No vicerpf code was incorporated.

An optional offline conversion adapter could be evaluated in isolation using documented DDS or XML interchange. It should exchange only original or authorized files, preserve source metadata and report losses. Its availability, supported versions and actual conversion fidelity would need testing before integration. The C++ renderer and project format remain unchanged.

## Validation and confidence

The upstream test log reports offline round trips and selected runtime observations for particular builds and assets. Those reports are not independent verification of all resource types or of ViceWalker's output. Some runtime checks depend on external tooling outside this project's scope. No such tooling was used here.

The five local regression suites cover synthetic texture metadata and pixels, editor-owned serialization, collisions, project persistence and lighting. The existing texture test now also reads an original 4x4 RGBA8 DX10 DDS fixture and rejects its truncated payload. This validates the local DDS reader against a constructed file, not a vicerpf conversion. No native writer, native runtime test or actual vicerpf-to-ViceWalker conversion has been validated.

## Decision

Keep native export disabled. Resolve the name and kind disagreements using authorized, independently labeled read-only samples. Compare pixel output and mip/slice ordering with an independent offline decoder on original fixtures. For maps, compare typed field values and preserve unknown data before considering an adapter. Defer native interior support until independently verified.

## Local verification

Windows Release build succeeded and all five CTest suites passed. The synthetic DDS check is offline. The name-block and linear-palette diagnostics still differ from the current native reader. No runtime or cross-tool conversion was executed.
