# Outbound static resource compatibility

Development by suvyy.

## Decision

Native export remains disabled. No verified authorized runtime loading interface was established for an original ViceWalker asset. Stop at the offline project/GLB boundary until that interface and the native serialization contract are independently verified.

## Original static probe

The original unit cube in tests/offline_static_probe/original_cube.obj is a Z-up, 12-triangle mesh with normals, UVs and one material. It contains no game assets. The isolated probe imports it, creates a project entity and archetype, saves and reopens the project, exports its existing GLB interchange and reimports it. The Windows standalone probe passed. The output was cube.lwproj and cube.glb in a newly created temporary directory. No native output was produced.

The probe is not part of the editor or native export UI. It checks triangle counts and project structure, not full material or runtime fidelity. Its source is tests/offline_static_probe/probe.cpp. To reproduce, compile it with src/model_asset.cpp and the src include directory in a Visual Studio x64 developer command prompt using C++17 and exceptions. Run the resulting executable with the absolute OBJ path and a new, nonexistent output directory.

## Conversion interface review

Sources are the pinned [vicerpf reference](https://github.com/0x000NULL/vicerpf/blob/4a14c8a7185edd8e6fe24216bdf048f2ba186d25/docs/REFERENCE.md) and [format notes](https://github.com/0x000NULL/vicerpf/blob/4a14c8a7185edd8e6fe24216bdf048f2ba186d25/docs/FORMAT.md). Capabilities below are documented upstream and have not been executed here.

| Resource | Documented inputs and outputs | Remaining work |
| --- | --- | --- |
| Static drawable | An edited GLB previously produced from a native drawable can update that drawable's existing geometry. The documented fit operation accepts an original OBJ/GLB plus a donor GLB and produces an edited donor-based GLB. | Requires a suitable authorized donor and native template. Topology, materials, vertex attributes and collision are constrained. This is not a verified arbitrary from-scratch drawable writer. The author describes the fit path as untested in game. |
| Texture dictionary | PNG or DDS edits to an existing dictionary texture, with documented format, dimension and mip constraints. | No original standalone dictionary creation path was verified. Native texture kind, layout and metadata remain unresolved. |
| Archetype | PSO/XML conversion and modification of typed resources. | An original type definition needs valid native schema fields, model and collision references, bounds and LOD metadata. The project archetype is not a native schema. |
| Map placement | PSO/XML round trips and map entity edits, with separate resource dependencies and archive metadata requirements. | Original placements need valid IDs, typed references, transforms, extents and dependency metadata. No standalone authorized loading path was verified. |
| Interior | Documented room, portal and entity-set interpretations. | Native field meanings and complete runtime compatibility remain unverified. Deferred. |
| Collision | Documented conversion of an existing GTA V collision resource to a sized GTA VI resource, with optional embedding into a native drawable. | That input is not ViceWalker's original collision mesh. No general original-mesh-to-native collision path was verified. |

The documented mod packaging workflow can produce sized resources or loose files. Packaging is not evidence that an authorized runtime can load them. Upstream runtime reports use external loaders and do not establish an authorized interface available to this project.

## Required boundary

The proposed DCC workflow can use Blender or 3ds Max to produce an original OBJ/GLB, then ViceWalker can store a project asset and export GLB. A native exporter equivalent to a dedicated DCC exporter would also need a documented writer, resource sizing and relocation, valid archetype and placement references, and collision where required. The existing .lwproj and GLB are editor/interchange formats.

The blocker is the absence of a verified authorized runtime ingestion interface for the resulting native resource, together with unverified from-scratch conversion for this cube. No game archives were accessed or modified. No external converter, protection bypass or runtime injection was run. No native resource or game compatibility is claimed.
