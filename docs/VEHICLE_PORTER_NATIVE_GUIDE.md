# Direct YFT / YTD import

Open Tools > Vehicle Porter Studio and choose Import model. Select the authorized
vehicle .yft, keeping its matching .ytd and optional _hi.yft alongside it.
A YTD is a texture dictionary, so select the YFT rather than the YTD.
The reader runs automatically in a separate process. The source stays read-only.
After import, inspect the textured preview and source warnings, then save to a
new ViceWalker project directory. Keep the entire directory together when moving
it. Open project restores the saved project and native data sidecar.

The importer reads GTA V RSC7 resources. GTA VI resources, protected or
unsupported resources, native export, and full shader/physics parity are not
supported. Static showroom rendering does not evaluate skinning. Check glass,
lights, decals, paint, wheels and hinge positions manually. The sidecar retains
available LOD geometry, component transforms, skeleton and skin data for future
processing. Missing textures and unsupported formats may produce warnings.
Use Capture PNG in the preview for a 16:9 image.
