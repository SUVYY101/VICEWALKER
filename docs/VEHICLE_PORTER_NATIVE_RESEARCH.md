# Direct YFT / YTD research

OpenSix revision 85439f28f8bf7e677918fe8fa12d4ee0f7cb6a26 is GPL-3.0.
Its Gta6VehiclePort.cs orchestrates source export, class-specific donor analysis,
fitting and native resource assembly. Tools/Blender/export_vehicle.py uses
Blender and Sollumz to import vehicle geometry and bake selected materials.
OpenSix separately decodes companion YTD textures for the Blender pipeline.
The GTA6 Port directory contains resize, door, bone, metadata and install
checks. Donor selection and native serialization depend on native donor data
and format-specific metadata. They are not equivalent to mesh conversion.

References:
https://github.com/mybugga/OpenSix/tree/85439f28f8bf7e677918fe8fa12d4ee0f7cb6a26/src/OpenSix.Core/Formats/Gta6/Port
https://github.com/mybugga/OpenSix/blob/85439f28f8bf7e677918fe8fa12d4ee0f7cb6a26/src/OpenSix.Core/Tools/Blender/export_vehicle.py

## Decision

The Blender/Sollumz route would reuse a mature scene workflow but requires an
external installation and an import backend. The tested local Blender/Sollumz
setup failed on the BMW physics-name decoding path. Its PyMateria dependency
has separate license restrictions, including restrictions on third-party use
and redistribution. Do not bundle it. Review its current terms independently:
https://static.cfx.re/PyMateria-License-Agreement.pdf
Sollumz is GPL-3.0 and OpenSix is GPL-3.0. No OpenSix or Sollumz source is
incorporated. An independently implemented native reader is used instead.

The helper uses VIRUXE/rage-formats, Unlicense, pinned to
b8d555396f1f12603c48eaf571e0503913517f2f. Cargo.lock pins transitive
dependencies. The package license script collects resolved notices.
https://github.com/VIRUXE/rage-formats

## Pipeline

The Rust helper reads the selected RSC7 YFT, looks for companion high-detail
YFT and YTD files, decompresses supported textures to PNG, and writes a
portable per-LOD JSON representation and native metadata. The latter retains
available bone names, parents, transforms, component placement and skin
weights. The existing editor imports the highest available LOD for its
showroom and saves the sidecar alongside the project. Source resources remain
unchanged. Native materials are approximated using known shader names and
available diffuse/normal maps. Full shader graphs, texture baking, collision,
skinned rendering and native donor fitting remain unverified or unsupported.
No native GTA VI serialization is enabled.
