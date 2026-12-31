# OpenSix MLO compatibility research

Development by suvyy. Research only. ViceWalker native export remains disabled.

## Verdict

OpenSix has a useful static **prop** conversion path. It is not a demonstrated
MLO compiler. A flattened interior can be treated as a single static prop,
subject to the converter's dependencies, but that loses the room, portal,
placement and entity-set semantics needed for an interior. Do not expose it
as an MLO export backend.

Research snapshot [OpenSix b03e44a](https://github.com/mybugga/OpenSix/tree/b03e44a382e51737d1178d12ba527c9ae780626d).
Findings below describe code at that revision. They do not establish game
compatibility or cover later revisions.

## Capability audit

| Area | What the code writes | Dependency or limitation |
| --- | --- | --- |
| Static drawable | [Object model](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Port/Gta6ObjectModel.cs) constructs a GTA VI drawable resource, geometry, bounds and embedded textures. | [Model-file importer](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Port/Gta6ObjectModelFile.cs) invokes Blender for formats including BLEND, FBX, GLB and OBJ. It reduces visible geometry to one drawable and one LOD. No MLO hierarchy is carried through that interface. 3ds Max files require the Blender import route; no direct Max bridge was tested. |
| Materials and textures | [Texture writer](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Gta6TextureWriter.cs) writes 2D texture blocks and swizzled pixels. The prop writer builds an embedded dictionary. | [Shader donors](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Port/Gta6ObjectDonors.cs) load shader records, parameter blocks and layouts from stock props. Not a general native shader compiler. Standalone arbitrary dictionary compilation was not established by this prop path. Arrays, cube maps and volumes are rejected by the texture block writer. |
| Collision | [Object collision](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Port/Gta6ObjectCollision.cs) writes composite bounds from supplied collision or mesh triangles; the drawable links the bound at 0xC8. | This is embedded prop collision. A separate world collision resource and room-specific collision registrations are not produced by the tested path. Without supplied collision the prop writer derives it from the coarsest geometry. |
| Archetype | [Prop archetype](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Gta6PropArchetype.cs) appends a base archetype to a ZTYP, updating names and bounds. | Requires a stock CMapTypes template and matching donor record. It does not create a CMloArchetypeDef from an empty document. |
| Map placement | Metadata parsing recognizes ZMAP/CMapData. | No general placement writer was established in the object-port path. Registering a prop archetype is distinct from placing an entity in a world map. |
| Rooms and portals | No MLO authoring writer identified in the audited prop path. | Room bounds, portal vertices, front/back associations and room-local transforms have no demonstrated output mapping. A flattened mesh is insufficient. |
| Entity sets and dependencies | Prop porting registers drawable/archetype dependencies through its addon workflow. | No demonstrated MLO entity-set or interior entity registration. Resource dependency registration for a prop does not establish interior dependency support. |

[Object port orchestration](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/src/OpenSix.Core/Formats/Gta6/Port/Gta6ObjectPort.cs)
loads donors, builds resources, rereads drawables and extends metadata.
Its installation workflow is outside this experiment. The public CLI's
`--dry-run` and `--pack-only` options should be checked against the pinned
implementation before use. This experiment never invokes installation.

## Original two-room experiment

The original [probe](../research/opensix-mlo/TwoRoomProbe.cs) creates two
adjacent 4 × 6 × 3 m rooms in Z-up coordinates. A partition at X=0 leaves a
2 × 2 m doorway open. A synthetic 16 × 16 color texture and indexed
geometry feed the model-file intermediate builder. The same triangles feed
the native collision builder.

Verified locally with .NET SDK 10.0.405 on Windows

- The intermediate drawable preserved the triangle count and one embedded texture.
- The collision resource serialized and was read back by OpenSix. Polygon
  count and X bounds matched. This does not test collision behavior in game.
- The new probe passed 1/1. The upstream targeted
  `Gta6ObjectPortTests` and `Gta6ObjectModelFileTests` passed 22, skipped 10,
  failed 0. Skipped tests require external game files or Blender.
- The complete native drawable, archetype, map placement and MLO were not
  produced. The drawable builder requires stock shader donors, and the
  archetype writer requires a stock template. No Blender executable was
  found on PATH, so the actual Blender/FBX import path was not verified.
- No independent parser or runtime validation was performed. The collision
  readback uses the same project's reader, so shared mistakes remain possible.

To reproduce, check out the pinned OpenSix revision separately, install .NET 10,
copy the probe into its `tests/OpenSix.Core.Tests` directory as
`ViceWalkerTwoRoomProbe.cs`, and run

```powershell
dotnet test tests/OpenSix.Core.Tests/OpenSix.Core.Tests.csproj --filter "FullyQualifiedName~ViceWalkerTwoRoomProbe"
dotnet test tests/OpenSix.Core.Tests/OpenSix.Core.Tests.csproj --filter "FullyQualifiedName~Gta6ObjectPortTests|FullyQualifiedName~Gta6ObjectModelFileTests"
```

The probe calls internal APIs and is specific to this revision. Its constant
normals and simple texture are test data, not a shading validation. No
original game archive was opened or modified by the probe.

## Integration boundary

ViceWalker can describe rooms, portals, local transforms and entity sets in
its own project data. Preserve that data separately. A future adapter would
need a verified mapping for every field, stable IDs, coordinate conversion,
collision associations and dependency registration. Reject unsupported
fields explicitly. A successful static mesh conversion cannot validate those
semantics. Do not generate speculative native MLO records.

## Licensing

OpenSix includes GPL-3.0 licensing and third-party notices. Review the pinned
[LICENSE](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/LICENSE)
and [notices](https://github.com/mybugga/OpenSix/blob/b03e44a382e51737d1178d12ba527c9ae780626d/THIRD-PARTY-NOTICES.md)
before distribution. GPL-covered code incorporated into a combined
derivative work can impose GPL licensing and corresponding-source
obligations on distribution. Preserve notices, provide the license and
corresponding source as required, and review dependencies separately.
A separately invoked executable with a documented file interface is a
preferable research boundary, but does not automatically settle whether a
combined work is covered. Obtain legal review before shipping. See the
[GNU GPL FAQ](https://www.gnu.org/licenses/gpl-faq.html).

No OpenSix implementation code has been incorporated into ViceWalker.
The probe is original test code and requires a separate OpenSix checkout.
Keep archives read-only and avoid redistributing game assets.

## Remaining gates

1. Verify a standalone static drawable using authorized donors in isolation,
   with independent resource inspection and an authorized loading interface.
2. Establish a documented native MLO writer for rooms, portals, placements,
   entity sets and collision associations.
3. Validate the complete two-room project independently and in an authorized
   runtime before considering a native export switch.
