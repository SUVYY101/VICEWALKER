# Direct YFT / YTD validation

- Windows Release build succeeded in a separate build directory.
- CTest passed 27/27, including vehicle_native_tests.
- A local complex BMW M3 G80 FiveM project was read from its base and
  high-detail YFT and companion YTD. The high LOD produced 195 surfaces,
  339,203 vertices and 385,318 triangles. The native metadata contained
  122 bones. The helper also produced medium, low and very-low LOD data.
- The imported high LOD was saved and reopened in a native project round-trip
  test. The actual application preview was visually inspected and a 16:9
  converted screenshot captured privately. Window and material appearance
  remain approximate.
- Three distinct authorized complex vehicles were not available in the local
  search. The three-vehicle acceptance criterion remains open. Source-versus-
  output comparison against an independent renderer, exact pivot behavior,
  shader fidelity, skinning and collision accuracy remain unverified.
- No native game export was enabled. No source archive was modified.
- The private screenshot is kept outside the distributable to avoid
  redistributing third-party vehicle artwork. Obtain permission before sharing.
