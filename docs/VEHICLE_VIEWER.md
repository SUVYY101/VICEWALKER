# Vehicle viewer

Phase 69 adds a Vehicles workspace using the shared DirectX 12 model preview and the existing vehicle paint-kit lookup. Archives remain read-only. Native export remains disabled.

## Parsing audit and scope

The browser separates Cars, Other vehicles and Vehicle parts. Cars are drawn from the vehicles_cars_* directories, including buffalo and buffalo6. Base names without underscores are treated as vehicle drawables. Other names and static vehicle assets go into Vehicle parts. This naming heuristic can misclassify variants. A vehicle drawable may still require separate wheels, extras or other components for a fully assembled appearance. Enable “Show unresolved hashes” to include unresolved entries in the parts list.

Hashed vehicle entries use a geometry-only preview to avoid the full material loading path that stalled on the tested first hash. The preview does not show native materials. The exact cause of the stall remains unverified.

The viewer reuses model decoding, orbit/pan/zoom, LOD and wireframe controls, the ground grid, and existing authorized OBJ/GLB export. Thumbnail generation runs through the background service and uses a geometry-only rasterizer with a disk cache. Thumbnails do not represent native materials or paint. The browser exposes existing paint-kit previews and available bone names, hashes and parents.

## Limitations

Vehicle forward axes and cabin viewpoints are not verified. Axis camera buttons are labeled by coordinate direction. Native collision associations, interior materials, wheel compatibility, liveries, extras, glass tint, light states, and moving doors, hood and trunk have not been independently validated in this workspace. These controls are withheld until their source metadata is verified. Contact shadows and HDR vehicle-specific shading are not implemented here. Existing model shading is an approximation. No experimental vehicle shader is enabled.

## Validation

Synthetic thumbnail tests cover empty and invalid geometry and a rendered triangle. The Windows Release build and regression test results are recorded in the Phase 69 changelog. Live verification against authorized vehicle archives remains necessary to establish coverage and appearance.

## Phase 70 resource inspection

The selected drawable is inspected in the background. The inspector reports decoded triangle and vertex counts, unreadable parts, shader IDs and texture binding IDs per drawable and LOD. The initial preview selects the fully decoded level with the most triangles in drawable zero. Triangle count is a detail heuristic and does not establish that a drawable is a complete vehicle.

Same-directory `_hi`, `_mid` and `_batchlod` names are checked as candidate resources and can be previewed separately. A name match does not prove a dependency or attachment transform. Candidate discovery does not yet search all archives for associated components.

Wheel, tire, glass, light, interior and collision attachment relationships remain unverified. No placeholder geometry is generated. Thumbnails remain geometry-only. Native texture IDs are reported, but availability and vehicle-specific shader interpretation require an archive-backed visual test.

The initial command-line probe used the wrong table cache. Live testing and a repeat probe using the desktop cache verified Toros base at 2,620 triangles, mid at 93,579 and high at 172,705. Each decoded without unreadable parts. The CLI now prefers the desktop cache when present. Dominator and complete wheel assembly remain unverified.

The [OpenVI reference](https://github.com/TheoBIET/OpenVI) uses the [SixNG](https://github.com/holdmysocks/SixNG) vehicle catalog and assembly exporter for configurations and wheel fitting. Both reference repositories use GPL-3.0. Their implementation was inspected for workflow guidance and was not copied. ViceWalker currently selects a higher-detail same-directory candidate by decoded triangle count and falls back to the base vehicle's paint kit for high/mid variants. This naming relationship remains a heuristic.

## Paint and texture investigation

The [openRAGE](https://github.com/Two-Play/openRAGE) paint code separates shader roles and palette colors, while [ViceViewerVI](https://github.com/rpfexplorer/ViceViewerVI) identifies `4aa38282` as body paint and uses vehicle metadata for its color. OpenVI delegates vehicle assembly and texture resolution to SixNG. These workflows were reviewed without copying their code.

ViceWalker already indexes TTPF stores in `data/ttdb` and pack directories. The body shader `4aa38282` and related body variants now use the paint path. Reflectors and wheels are excluded from body paint. Stored configuration colors are available through the preview selector when a matching record exists. Finish parameters for the fallback remain approximations. The wiper sweep mask is hidden by default.

Live checks showed color on Akane and Toros. Toros high decoded to 172,705 triangles and Toros mid to 93,579. Both still lack verified wheel assembly. Glass, liveries and material-specific texture binding require further validation. The model viewer and vehicle viewer share the same rendering path.

The Vehicles viewport now uses the same full-resolution, multisampled draw path as Model. This can increase GPU cost compared with the former reduced-resolution preview. The live Toros preview showed body color after the change.

## Phase 71 research and inspection

Vehicle dependency inspection reads matching recipe records by their stored
model hash and reports rim/tyre references, attachment bones and supported
fragment wheel bounds. It does not yet place wheel geometry. The reference
projects and licenses are listed in [NOTICES.md](../NOTICES.md).

Only fragment version 3 is inspected for wheel bounds. A missing recipe,
unresolved record or unsupported fragment layout is reported as unavailable.
The model-hash index is built lazily on the background vehicle inspection
worker. The initial scan can take time. Wheel dimensions and attachment
records are research data until verified against multiple local vehicles.

Native wheel fitting, component pivots, transparent glass ordering and
vehicle-specific light states remain unverified. Existing body paint and
material rendering remain approximations. No placeholder wheels are generated.
No native export or archive writes are enabled.

Validation: Windows Release built and all eight CTest suites passed. Live Akane inspection confirmed a recipe and four fragment bounds. Candidate wheel resource paths are reported when resolvable; wheel fitting is not yet enabled.
