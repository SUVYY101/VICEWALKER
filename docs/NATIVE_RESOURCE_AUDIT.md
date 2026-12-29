# Native resource audit

Development by suvyy. Scope is read-only inspection of the checked-in implementation and public references. No game archive was opened for this audit.

## Evidence levels

* Confirmed here means a behavior is exercised by a synthetic test or directly visible in the implementation. It does not establish runtime compatibility.
* Inferred means a reader or public reference assigns a meaning without independent native validation.
* Unknown means the field or structure has no established interpretation.

## Reader inventory

| Area | Entry points | Coverage and limits |
| --- | --- | --- |
| Archive and resource addressing | src/rpf9.h, src/rpf9.cpp | Read-only archive access and system/graphics pointer translation. Existing optional crypt dependency is preserved. No protection bypass was added or used. |
| Structured resources | src/pres.h, src/readers.cpp | PSIN and 0DRP table readers, partial field interpretation. World index uses versions 73 and 74 in src/world_index.cpp. Unknown schemas and fields remain incomplete. |
| Drawables and fragments | src/native_mesh.cpp, src/native_mesh.h | Versions 2, 3 and 4, supported geometry, LOD and shader parameters. Static extraction does not prove full shader or rig compatibility. |
| Bounds and collision | src/native_collision_decode.h, src/native_collision_preview.h, src/readers.cpp | Version 6 bounds and selected embedded bounds in versions 2–4. Supported primitive and mesh paths only. Transforms and material IDs are interpreted by existing code. |
| Texture dictionaries | src/texdict.cpp | Version 5 dispatch in readers.cpp. Metadata, tiled pixel layout and selected DXGI formats. Arrays and cubes are not fully validated. |
| Other inspection | src/readers.cpp | Version dispatch includes 15–18, 67, 69, 70, 72, 77–79, 86, 88, 95, 99–103, 109, 110, 114. These are partial inspection paths, not round-trip support. |

## Field evidence

Texture width at 0x38, height at 0x3A, depth at 0x3C, format at 0x3F and mip count at 0x42 are exercised by a synthetic metadata fixture. Dictionary pointers and counts at 0x20/0x28 and 0x30/0x38 are also exercised. Their native semantics still need independent fixture verification. The name-block offset and type byte at 0x60 are inferred. Flags at 0x10 and the size field at 0x08 remain unknown or inferred.

Bounds kind and extents are checked by existing synthetic tests. Composite transforms and material ID composition are reader assumptions. Unknown material IDs are retained by the collision reader. Pointer interpretation, allocation rules, relocation and complete dependency lists remain unverified for writing.

## Public references and licensing

* [SixNG at 10cc6e2](https://github.com/holdmysocks/SixNG/tree/10cc6e2ec3758e4aa696a745a72b6f85ad8af9ca) documents texture and material interpretations in its Rust source. Its repository declares GPL-3.0. No code was copied or linked.
* [CodeWalker](https://github.com/dexyfex/CodeWalker) is a GTA V workflow reference. GitHub returned no detected license in repository metadata. Do not assume permission to reuse code or compatibility of formats.
* [LeonidaWalker](https://github.com/Atlantic1929/LeonidaWalker) is the foundation. Its MIT notice and the additional notices in NOTICES.md remain applicable. OpenVI-derived components have separate provenance and permission notes.

These observations do not establish a native writer. No native archive was modified or accessed for the audit.

## Verification results

### Verified

Windows Release build succeeded. All five CTest suites passed, including the two new synthetic suites. The existing native texture list reader accepted a constructed one-record dictionary and rejected a truncated record. VWSF serialization passed deterministic, malformed-input and second-reader checks.

### Failed experiment

A constructed name block with its string at offset +8 returned an empty name from the current reader. The test prints this diagnostic without treating the external layout as a verified native specification. This is a synthetic disagreement, not proof of failure on every native file.

### Unknown structures

Texture flags, size semantics, name-block variants, GPU allocation and mip-tail details remain unverified. Native material channel meaning varies by shader. Native container writing, relocations, unknown field preservation and full dependency coverage are unresolved.

### Remaining blockers

Obtain an authorized read-only reference with independently known texture metadata and pixels. Compare name layout, formats, mip and slice output with an independent reader. Establish native container and relocation rules before considering any writer. An authorized runtime test is required before claiming native compatibility. Phase E remains deferred.
