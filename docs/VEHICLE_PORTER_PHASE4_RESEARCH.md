# Vehicle Porter Phase 4 research

## Sources and licensing

OpenSix was inspected at revision 85439f28f8bf7e677918fe8fa12d4ee0f7cb6a26
(GPL-3.0). The pinned [port directory](https://github.com/mybugga/OpenSix/tree/85439f28f8bf7e677918fe8fa12d4ee0f7cb6a26/src/OpenSix.Core/Formats/Gta6/Port)
and [Blender exporter](https://github.com/mybugga/OpenSix/blob/85439f28f8bf7e677918fe8fa12d4ee0f7cb6a26/src/OpenSix.Core/Tools/Blender/export_vehicle.py)
are the research references. No OpenSix or Sollumz code is incorporated.
Their GPL licensing and PyMateria's separate terms preclude treating their
pipeline as a freely redistributable dependency. See the native research guide
for the independent reader and its pinned dependency and notices.

## Pipeline comparison

OpenSix's Gta6VehicleSource and Gta6PortSource identify source resources.
Gta6VehiclePort and Gta6VehicleStages orchestrate source conversion,
class-specific donor selection and fitting. The Blender exporter uses
Sollumz for geometry and material work, resolves YTD textures and bakes
selected channels. Native YFT data carries fragment/drawable geometry and
hierarchy. Gta6VehicleResize, Gta6VehicleDoors and Gta6VehicleBoneRecords
handle dimensions, hinges and bone records. Wheel and seat landmarks guide
donor choice. Gta6VehicleCollision, Gta6VehicleMetadata, Gta6VehicleHandling,
Gta6VehicleLayouts and Gta6VehicleInstallCheck address distinct native
resources and consistency checks. Gta6ModelPack and Gta6AddonInstaller
cover packaging and installation. These stages require a compatible donor
catalog and native resource serializers.

ViceWalker independently reads supported YFT/YTD through the pinned
rage-formats helper. It preserves available LOD and bone metadata in the
project sidecar, resolves supported textures and uses the existing WorldView
renderer. Phase 4 ranks user-provided portable projects using measured
dimensions and available wheel landmarks. Class profiles guide manual review.
It supports reversible scaling and rigid component preview around editable
pivots. It has no verified native GTA VI donor catalog or automatic native
metadata generation.

## Native serialization boundary

Drawable/fragment ownership, texture dictionaries, bone bind transforms,
shader bindings, collision bounds, per-LOD references, resource page
relocations and alignment must be validated together with vehicle layouts,
handling and variation metadata. A portable GLB or JSON round trip cannot
establish those contracts. The reader's successful decoding does not provide
an independently validated writer. Native writing remains disabled.

The next step is to compare independently generated original test resources
against a known-good reader and authorized runtime, including references,
relocations, bounds and behavior. No protected archive is modified.
