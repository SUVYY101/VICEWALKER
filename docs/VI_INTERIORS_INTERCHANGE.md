# VI Interiors interchange research

Development by suvyy.

## Scope and sources

The isolated experiment in tests/vi_interchange converts a hand-authored
ViceWalker-format interior excerpt to the vi-interiors JSON shape. It does not
change the editor, read game files, generate native resources or load anything
into a runtime.

References checked

- [PhialsBasement/vi-interiors](https://github.com/PhialsBasement/vi-interiors), revision 172e2ae126670cec74400e5b0dcbadc0d6a357fd
- [CrumbleCode/vi-interiors-win](https://github.com/CrumbleCode/vi-interiors-win), revision 7eaad375d243bc296d587bdfa31e6595cbdc67ec
- Each repository's README, CONTRIBUTING, check_interiors.py and build_room_pack.py format description.
- ViceWalker src/project_interior.h, src/editor_project.h, src/project_archetype.h and src/editor_collision.h.

The upstream contract is described in documentation and enforced by
check_interiors.py. No standalone formal JSON Schema was identified in the
reviewed documentation. Validation here means invoking that Python checker,
which is not a complete geometry or runtime validator.

## Field mapping

| ViceWalker | vi-interiors | Result |
|---|---|---|
| Room local matrix and half extents | rooms low/high | Exact for the experiment's translated, axis-aligned boxes. Arbitrarily rotated boxes cannot be represented as one axis-aligned box without changing shape. Multiple boxes and floors need additional authoring data. |
| Portal vertices and front/back IDs | openings low/high, side, room, to | Exact for rectangular vertical axis-aligned openings on a shared room boundary. Map IDs to array indices. Arbitrary quads, horizontal portals and independent normals have no direct representation. |
| Interior world matrix and room local matrix | origin, heading, unturned coordinates | Experiment supports translation only, with heading zero. The reference stores most coordinates as if heading were zero and applies heading in degrees about origin. A general adapter needs explicit rotation and scale conventions. |
| World placement | outside and origin/heading | Outside is a separate world position and heading in radians, supplied by the experiment's placement sidecar. It cannot be inferred reliably from room bounds. Stock-building cutout, hidden props and doorways require separate data. |
| Item matrix and archetype model | items position, rotation, model | Experiment supports translation-only items with explicit archetype model names and identity quaternion. Reference quaternions are xyzw. General rotation, scale, stretch and model name resolution require further work. Room membership is spatial in the reference. |
| Entity sets | No direct definition found | Set names and per-item activation cannot be preserved. The adapter rejects set-assigned items. |
| Collision geometry and associations | No direct project mesh field | Reference builds collision from models and separate build logic. Arbitrary project meshes and association IDs do not map; the adapter reports interior collision loss. |
| Room lighting, IDs and names | No direct fields in the examined layout | Lighting is reported as unmapped. IDs become indices, and room names are lost. |
| Validation | check_interiors.py | Checks required keys, bounds, model-name syntax, unit quaternions, door placement and other constraints. It does not prove a model exists or that an interior works in-game. |

The reference also requires name, author, description, outside, origin, heading,
rooms, openings and items. The checker requires at least one outer door item
and an opening for it. These are supplied in placement.json for this fixture.
Its synthetic model names satisfy syntax only and are not known game models.
The contribution rules require actual game model names for upstream submissions.

## Experiment

two_rooms.json is an original project-shaped excerpt, not a complete .lwproj.
placement.json contains manually supplied exterior metadata. convert.py
produces expected.json with two rooms, one internal opening, an external door
and a placed object. The adapter is deliberately restricted and is not exposed
in the application. Hidden/removed items are omitted. Parent hierarchies,
assigned entity sets, unsupported transforms and unsupported portal shapes
are rejected. Interior collision and lighting loss is reported. Do not use this
as a lossless general exporter.

Run from the repository root with Python 3.10 or later

    python -B tests/vi_interchange/test_interchange.py

To check against a separately obtained checkout, set VI_INTERIORS_CHECKER to
the absolute path of its check_interiors.py before running the test. Without
it, the upstream validation test is skipped. To generate a new file

    python -B tests/vi_interchange/convert.py tests/vi_interchange/two_rooms.json tests/vi_interchange/placement.json NEW_OUTPUT.json

Output creation is exclusive. The CLI currently targets the fixture ID
two_rooms. Tests passed with both pinned checkers using Python 3.12.10,
including a malformed quaternion rejection. No game or pack builder was run.

## Licensing and limits

The upstream repository declares GPL-3.0-or-later and the Windows fork carries
GPLv3. No implementation code or game assets were copied into ViceWalker.
The optional test imports a separately obtained checker at test time.
Review license obligations before distributing any integrated derivative.

This establishes limited offline JSON interchange only. It does not establish
native resource generation, compatibility with a particular game build, or
runtime acceptance. The references describe a loader that changes a signature
check in memory. That path was not used or integrated. Original archives remain
untouched. A supported authorized loading path and independent runtime tests
remain separate requirements.
