# Vehicle Porter research

## Upstream audit

[OpenSix](https://github.com/mybugga/OpenSix), revision
`85439f28f8bf7e677918fe8fa12d4ee0f7cb6a26`, is GPL-3.0.
The inspected C# WPF vehicle tool uses a staged conversion workflow.
Its Blender exporter extracts mesh/material/bone data from source assets,
then the conversion stages map data to target vehicle structures and package
an OpenSix vehicle project. The relevant upstream files are
`VehiclePortWindow.xaml.cs`, `Gta6VehiclePort.cs`,
`Gta6VehicleSource.cs`, `Gta6VehicleStages.cs`,
`export_vehicle.py` and `BlenderRunner.cs`.

The interface, staging and validation concepts informed this independent
implementation. No upstream source was copied or linked. GPL source cannot
simply be incorporated into ViceWalker's existing license. A future integration
would require an appropriate licensing decision and attribution review.

## ViceWalker boundaries

The existing editor imports uncompressed OBJ and glTF/GLB meshes, material
parameters and texture references. It converts glTF Y-up coordinates to
Z-up, applies node transforms and validates indices. It rejects skinning,
morphs and compressed primitives. It does not retain full scene hierarchy,
animation or native vehicle skeletons. The Porter retains surface names where
available and uses explicit editable component assignments. OBJ grouping and
glTF node names are preserved per surface.

The existing native viewer and collision editor are separate from this
portable path. Their read-only archive support does not establish a GTA VI
vehicle serializer. Native YFT/YTD decoding and export, native material
bindings, relocation and physics validation remain research work.

## Independent pipeline

Import a local supported mesh, inspect surfaces and dependencies, assign
components, edit material parameters and preview rigid transforms. Save a
new versioned directory containing geometry, copied authorized textures,
component and collision metadata, and integrity checks. Source files are
never rewritten. The optional Blender bridge exports a separate GLB from
FBX/BLEND, with Blender installed by the user. The current mesh importer
rejects skinned output. ZIP import uses miniz, pinned to
`347653fb1b4dec254f71cebe3b6ca40fdaeab458` under MIT. The license and
revision are retained in `third_party/miniz` and the candidate notices.
Extraction validates paths, entry types, encryption and size before writing.

The preview uses a cached, depth-tested CPU raster uploaded to the existing
Direct3D interface. It does not
implement Ultra Showroom lighting, texture sampling or native materials.
