# Resource compatibility matrix

Development by suvyy.

| Resource | Read coverage | Write coverage | Independent native validation |
| --- | --- | --- | --- |
| Texture dictionary v5 | Metadata and selected pixel formats | Disabled | Synthetic metadata only |
| Drawable v2 / fragment v3 / drawable collection v4 | Supported static geometry and partial materials | Disabled | No native round trip |
| Bounds v6 / embedded bounds | Selected shapes and transforms | Disabled | Synthetic collision tests only |
| Structured PSIN / 0DRP, world v73 / archetype v74 | Selected fields and world indexing | Disabled | No native round trip |
| Other inspected versions | Partial structured inspection, see audit | Disabled | Unverified |
| Interior and portal native resources | Partial references and project previews | Disabled | Runtime compatibility unverified |
| LWRS / LWResource | Editor-owned project assets | Editor-owned only | Project tests, no game compatibility |

A reader successfully parsing a file is insufficient to establish game compatibility. Native export stays disabled. No native resource type has passed an independent write/read/runtime test.

## Minimal candidate

Texture dictionary metadata is the smallest useful initial read-only candidate. The synthetic test checks the existing version 5 layout with one original record. A real authorized reference with independently established expected values is still required. The name-block discrepancy described in TEXTURE_MATERIAL_RESEARCH.md blocks a stronger claim. Pixel layout, GPU data placement, allocation and relocation remain separate gates.

## Future MLO gate

Evaluate static drawables, textures, collision, archetypes, placements, rooms, portals, entity sets and dependencies after the minimal native resource has passed independent validation. Require an authorized end-to-end runtime test before claiming native MLO support.
