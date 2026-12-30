# Phase 68 — Accessory material investigation

## Verified observations

The original LeonidaWalker and the Phase 67 ViceWalker both select the cloth path when texture slot `8adb8480` exists. The original also skips `ped_standard_alpha` on wrists, with a comment identifying watch face glass. This behavior was inherited. Phase 67's preview shader additionally shades cloth as diffuse material, ignores the eyewear mask alpha for this path, and has no separate translucent pass.

The locally inspected `specssquare_fr1_001_regular_ws00` has a `ped_standard_muv` part (`d5ed50f4`) and a `ped_standard_muv_alpha` part (`1c43a65b`). Both bind `bumptex` (`1e77bf4c`), `739e3d0d`, `8adb8480` and `speculartex` (`c6f46e79`). The alpha part also binds `2f4646cf`. The decoded mask contains intermediate alpha values. These observations establish bindings, not the native meaning of each channel.

The inspected `watchsmart_mr1_000_regular_ws00` contains a `ped_standard` part (`7574b09b`) with `bumptex`, `739e3d0d`, `speculartex`, `diffusetex` and `cdb6a6b5`. No `emissivetex` binding was observed on that part. This does not prove that all watches lack emissive displays or that a display should be lit.

## Preview changes and assumptions

Preview lighting now offers **Experimental eyewear transmission** and **Experimental packed accessory maps**. Both default off. The former targets glasses with the observed alpha shader and mask binding, uses mask alpha as provisional coverage and a dielectric Fresnel reflection, and draws those parts after opaque geometry with depth testing and no depth writes. Parts are sorted by their centers. Intersecting transparent triangles can still sort incorrectly. The mask's native opacity meaning and the additional texture's role remain unverified. Opaque frames remain on the opaque path.

The latter interprets red as metalness and green as roughness for accessory specular maps. This follows the documented world-standard interpretation, which is not independently established for every ped shader. No emissive display is synthesized. The existing watch-glass skip remains in place.

The preview decodes colour textures in the shader and uses linear UNORM sampling for packed maps. Tint tables use an sRGB view. The preview tone maps and encodes to sRGB before writing to its UNORM render target, so transparent blending is not physically linear and highlights can lose detail. No global exposure, saturation or transparency correction was applied. Native environment probes, material constants and full shader behavior are unavailable here.

## Matched captures

The [face](character-previews/phase68-face.png) and [body](character-previews/phase68-body.png) sheets compare the Phase 67 executable with Phase 68 with both experimental options enabled. The [watch](character-previews/phase68-watch.png) sheet uses Jason wearing the identified watch. Each pair uses the same outfit, camera, resolution and synthetic studio HDR environment. Captures are editor previews of locally available assets. They do not establish native rendering parity. The watch display remains dark in this sample.

The material inspection selector displays reconstructed albedo, normal, roughness, metallic and opacity values. These are preview values, including any active approximations. It does not expose an independently verified native shader graph.
