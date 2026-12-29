# Serialization validation

Development by suvyy.

## Scope

The standalone synthetic_resource_tests target uses src/synthetic_resource_validation.h. VWSF is a synthetic ViceWalker test format. It is neither a native game resource nor an extension to LWRS or LWResource. The framework is not connected to the editor export UI and never writes an archive.

## VWSF version 1

All integers are little-endian. The 48-byte header contains magic, version, header size, total length, record count, record offset, relocation table offset, relocation count and string section offset. Remaining header bytes are zero. Records contain a nonzero ID, optional dependency ID and a 64-bit file-relative string pointer. The relocation table lists the file offsets of pointer fields. Sections and total length are aligned to 16 bytes. Strings are NUL terminated. Records are sorted by ID. Limits are 4096 records and 1024 bytes per name.

## Checks

The serializer rejects duplicate IDs, missing references and invalid names. The parser checks bounds, section layout, relocation entries, pointers, length and canonical encoding. Tests cover deterministic ordering, round trips, empty input, every truncated prefix, corrupted fields and duplicate or missing references. A separate test reader decodes bytes independently of the production parser and checks alignment, IDs and references.

The independent reader is a second implementation of this synthetic specification. It is not an independently maintained native parser. No native compatibility follows from these tests.

## Native export gate

Require a documented native container and pointer model, original test assets, independent parsing and an authorized runtime test before enabling native export. Preserve unknown fields and validate relocation, alignment and dependencies on the actual target version. Keep experimental code outside the stable editor.
