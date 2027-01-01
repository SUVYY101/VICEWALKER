# Vehicle Porter Phase 2 validation

## Verified
- Windows Release built successfully.
- CTest passed 26/26 suites.
- Blender 4.2.3 background base-color baking passed on an original synthetic UV fixture. A fixture without UVs was rejected as expected.
- Actual application comparison captured from the original synthetic sports-car fixture. This is an inspection demonstration, not native compatibility evidence.

## Experimental
- Class suggestions and dimension measurements depend on manually assigned component pivots.
- The showroom comparison uses the existing WorldView renderer with portable project materials. Material appearance requires visual review.
- Blender color baking produces separate PNGs and a manifest. UV overlap, transparency and color fidelity need manual review. It does not automatically replace project textures.

## Blocked or unsupported
- No authorized real custom vehicle corpus was available for acceptance testing. Supply models and permission to use them.
- YFT/YTD decoding, native skeleton and physics validation, donor selection, native metadata and addon packaging are not implemented.
- Native writes remain disabled. GLB output does not establish game compatibility.
- Full high-resolution photography, collision/pivot overlays and matched material comparisons remain incomplete.
- Extended hardware profiling and clean-machine acceptance remain outstanding.
