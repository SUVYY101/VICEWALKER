# Changelog

## Vehicle Porter Phase 2 — private candidate

- Add class-specific configuration checks and measured wheelbase inspection.
- Add WorldView comparison preview and experimental Blender base-color baking.
- Document OpenSix research, native compatibility limits and the Ped Porter plan.

## Vehicle Porter — private candidate

- Add a standalone mesh inspection and portable vehicle project workflow.
- Add rigid component mapping, material editing, box collision metadata and GLB export.
- Add optional Blender conversion and a bounded ZIP extraction helper.
- Native vehicle export remains disabled. See the validation and research guides.


## 0.1.4-alpha

- Package Media Center and Animation Studio improvements for Windows x64.
- Refresh the looping front-facing animation preview.

## Media Center 2.0 — private candidate

- Add thumbnail and list libraries, categories, folder browsing, hash search, favorites, recents, queue and metadata filters.
- Buffer video frames, add playback shortcuts, aspect controls, loop regions, channel selection, waveform seeking and spectrum display.
- Add cancellable PNG sequences and optional Windows H.264 video-only export, archive navigation and playback diagnostics.
- Document supported formats and remaining limitations in Media Center 2.0 guide.


## 0.2.0-alpha — private Animation Update candidate

- Add original scene timelines with layered and additive animation, fades, frame stepping and camera keys.
- Save and reopen scene projects with recovery copies.
- Add clip filtering, session favorites and recent clips, root translation control and manual bone hash overrides.
- Improve native quaternion sampling with shortest-arc spherical interpolation.



## Unreleased

- Evaluate animation hierarchies in arbitrary joint order so NPCs with fitted accessories can play clips. Preserve non-decomposable bind transforms per bone.

- Reparent the fitted watch skeleton to the wrist during character animation playback.

- Keep hair attached to the animated head and evaluate body material masks in bind space during character playback.

- Read local anim.rpf clip dictionaries through the MIT-licensed rage9-re decoder. Add searchable resources, clip playback, track curves and rotation-channel visualization. Apply matching skeletal channels to the Clothes character preview, including skinned garments.

- Move Animation into its own top-bar and Workspace entry. The preview provides playback, frame stepping, looping, speed and character camera controls. Select a compatible character and clip to preview matching bone channels.

- Fix Discord Rich Presence artwork with a registered 512×512 ViceWalker image, add an in-app preview and expose presence checkboxes directly in Settings. Verify the activity card in Discord Full Profile → Activity.

- Add opt-in Discord Rich Presence, workspace activity, persistent integration settings and Help community links. Register the ViceWalker application and artwork, and verify a local Discord connection.


## World graphics overhaul — local candidate

- Made World graphics a modeless window so opening it no longer dims the viewport and surrounding panels.

- Added World graphics presets from Performance through Cinematic, persistent settings, render scaling, anisotropic filtering, and adjustable AO, sharpening, contrast, saturation, exposure and white balance.
- Exposed cloud, fog and bloom controls and optional supported ray-traced sun shadows.
- Extended clean asynchronous photo capture to World and Interior views with configurable resolution, sample count and memory checks.
- Windows Release built and 18/18 CTest tests passed. A 1080p four-sample capture passed. Matched loaded-world and interior captures and a downtown benchmark are recorded in the local candidate.
- See [world graphics audit and validation](WORLD_GRAPHICS_OVERHAUL.md) for outstanding work and limitations.

## v0.1.1 hotfix

- Make the name list optional when starting supported previews.
- Add feature status, validation scope and an expanded bug report form.


Development by suvyy.

## 4K turntable capture

- Rendered the Toros turntable at 3840 × 2160 with four-sample accumulation and an adaptive GIF palette.

## Turntable capture

- Added deterministic showroom turntable frame capture and GIF encoding. See [Toros animation](TURNTABLE_CAPTURE.md).

## Showroom RC3 candidate

- Refined preview glass, lens and interior materials, floor reflection filtering and contact shading.
- Added hero framing, persistent showroom defaults and capture allocation high-water diagnostics.
- Added matched RC2/RC3 and effect-toggle captures. See [RC3 validation](SHOWROOM_RC3.md) for results and limitations.

## Showroom refinement candidate

- Added explicit per-surface presentation materials, independent softboxes, planar floor reflections, adjustable depth-aware AO and soft shadows.
- Added stationary photo accumulation, depth of field, surface framing, texture residency diagnostics and asynchronous PNG capture.
- Release passed 16 regression suites and a 100-selection stress run. See [matched comparisons and limitations](SHOWROOM_REFINEMENT.md).

## Showroom production candidate

- Added directional geometry shadows and depth-based ambient occlusion to the presentation path.
- Added surface picking, local showroom presets, camera focal-length controls and Maximum quality as the default.
- Added quality presets with independent shadow and occlusion settings, plus clean high-resolution PNG capture.
- Validated 16 regression suites, six vehicle comparisons and 100 vehicle switches. Captured and checked 4K and 8K output.
- See the [guide](SHOWROOM_PRODUCTION.md), [quality comparison](images/showroom-production/comparisons/quality-comparison.png), [benchmarks](SHOWROOM_BENCHMARK.md) and [limitations](SHOWROOM_LIMITATIONS.md).

## Ultra showroom candidate

- Added showroom BRDF integration, studio environment presets, preview paint finishes, exposure and white balance, render scaling and clean photo output.
- Release build passed 16 regression suites. See [showroom validation and limitations](ULTRA_SHOWROOM.md) and the [matched comparison](images/ultra-showroom-comparison.png).
- Native paint assignment and advanced shadow and reflection effects remain unresolved.

## Texture and Material Inspector

- Added subresource and channel inspection, HDR preview exposure, PNG and DX10 DDS export, and material binding navigation.
- Added asynchronous preview switching and regression checks. See [inspector validation](TEXTURE_INSPECTOR.md).

## Texture pipeline audit

- Added signed BC4/BC5 CPU preview handling and thread-safe fixed Huffman table initialization.
- Added synthetic texture regressions and an isolated CPU/GPU comparison harness.
- Documented measured decoder mismatches and kept GPU BCPack decoding experimental. See [texture pipeline audit](TEXTURE_PIPELINE_AUDIT.md).

## 80. Vehicle material dependency resolution

- Added an offline import for authorized, already decoded TOCs. It checks archive identity and cached row locations before saving the separate column cache.
- Added restart, ambiguity, mismatched-table and stale-cache regression checks.
- Cross-referenced archive and vehicle metadata research. Native paint assignment remains unverified on the local installation.
- See [Phase 80 research](PHASE80_VEHICLE_RESEARCH.md).

## 79. Native vehicle material resolution research

- Added read-only auxiliary JOAAT lookup alongside 64-bit resource names, with ambiguity preserved and a separate decoded-column cache.
- Added a vehicle material inspector for raw shader parameters, texture bindings and independent COLOR0/COLOR1 alpha candidates.
- Removed automatic body-paint assignment from the vehicle preview and thumbnail when the native assignment is unverified. Existing world-prop rendering remains separate.
- Added synthetic column and ambiguous-definition tests. The complete native paint chain remains unverified on local assets.
- See [native material resolution](VEHICLE_MATERIAL_RESOLUTION.md) for the local checks and blockers.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


## 73. Unreleased — Experimental wheel fit

Update by suvyy.

- Added an opt-in Experimental Wheel Fit in Vehicles. It places separate rim and tire meshes at estimated wheel-bone centers using fragment-bound dimensions.
- Retained separate component texture bindings and exposed fit failures in the wheel inspector. The default remains off.
- Live viewer testing revealed pale tires. Added a preview-only dark tire fallback for estimated assemblies.
- Tested Toros, Akane, Dominator and Sanchez with local read-only archives. Windows Release and all eight regression suites passed. See [wheel assembly research](VEHICLE_WHEEL_ASSEMBLY.md) for limitations.
- Live-tested the Windows viewer with Akane and Toros. Native runtime compatibility remains unverified.

## 72. Unreleased — Wheel assembly research

Update by suvyy.

- Added read-only rim and tire resource inspection with local bounds and LOD counts.
- Added a conservative bind-transform fitting path for explicitly wheel-weighted geometry.
- Tested Toros and Akane. Their separate wheel resources resolved, but neither base drawable supplied eligible skinned wheel geometry. Native recipe placement remains unverified.
- Built Windows Release and passed all eight regression suites. See [wheel assembly research](VEHICLE_WHEEL_ASSEMBLY.md).

## 71. Unreleased — Vehicle dependency research

Update by suvyy.

- Added read-only vehicle recipe and fragment wheel-bound inspection.
- Indexed recipes by stored model hash and exposed rim, tyre, attachment and candidate resource paths in the Vehicles inspector.
- Expanded [third-party notices](NOTICES.md) and README credits for the original project and vehicle research references.
- Windows Release built and all eight regression suites passed. Live Akane inspection exposed recipe references and wheel bounds.
- Wheel placement, native glass and light parity, and full multi-vehicle validation remain open. See [vehicle viewer notes](VEHICLE_VIEWER.md).
## 70. Unreleased — Vehicle resource inspection

Update by suvyy.

- Refined vehicle body shader recognition and stored paint configuration selection. Kept reflectors and wheels separate from body paint, and hid the windshield wiper mask in normal previews.
- Matched the Vehicles viewport to Model's full render resolution and multisampling. Removed its reduced-resolution and throttled preview path.
- Live checks showed colored Akane and Toros previews. Toros high and mid decode to 172,705 and 93,579 triangles respectively. Complete wheel assembly and native material parity remain unverified.

1. Added per-drawable and per-LOD geometry counts, unreadable-part reporting, and shader and texture binding inspection.
2. Select the most detailed fully decoded level of the first drawable by triangle count. Added separate previews for same-directory name candidates.
3. Added synthetic LOD selection tests. Full component assembly and live Toros/Dominator validation remain unverified. See [vehicle viewer notes](VEHICLE_VIEWER.md).

## 01. Unreleased — Phase 1 world editor

1. Added a separate world project layer with transform overrides, duplicates, catalog placement, hiding and removal.
2. Added viewport selection, selection bounds, XYZ transform handles and an editable transform inspector.
3. Added project undo and redo and versioned .lwproj files.
4. Project overrides remain in memory while models stream out and back in. Rebinding checks source model and transform signatures when the world reloads.
5. Game archives and the original world index are never written by the editor.
6. Native map export, custom model import, archetypes, collision editing and interior editing remain future work.

## 02. Unreleased — Entity editing improvements

1. Added rotation rings, Ctrl-click multi-selection and group translation, rotation and scaling.
2. Added local and world transform modes, grid snapping and ground snapping against loaded geometry.
3. Added project parent/child relationships and optional linked LOD-family transformations.
4. Added interior and collision reference fields to project entities.
5. Updated selection bounds from model bounds and edited transforms.
6. Extended project persistence to version 2 with hierarchy and association data. Version 1 projects remain readable.
7. Preserved project overrides across streaming and added tests for transform math, hierarchy serialization and cycle rejection.
8. Fixed reopening overrides when multiple catalog entries share a model path.
9. Fixed restoring hidden entities and added a list selection toggle.
10. Added scrolling and clipped rendering for large project lists and cached catalog filtering.
11. Fixed gizmo transforms to apply the final pointer position on release.
12. Tested full-world loading, project reopening, catalog placement, viewport transform handles, group edits, undo and redo, ground snapping and linked LOD edits on the local Windows build.

## 03. Unreleased — Phase 2 collision inspector and editor

1. Added project collision wireframes with overlay and collision-only display, viewport picking, bounds and material ID inspection.
2. Added original boxes, OBJ import, vertex and triangle editing, duplication, hiding and removal.
3. Added read-only import of supported native collision mesh and box geometry from explicit archive paths.
4. Added entity attachment and detachment. Attached collision transforms follow project entity edits across streaming.
5. Added collision undo and redo and version 3 project persistence. Versions 1 and 2 remain readable.
6. Added regression coverage for collision geometry, transforms, picking, persistence and OBJ validation.
7. Verified the Windows build and CTest suite. Manually exercised full-world loading, box creation, OBJ import, display modes, project reopening and attachment.
8. Native material assignments and unsupported primitives are not retained by the existing decoder. Native export remains future work.

## 04. Unreleased — Native world collision display

1. Added automatic indexing and nearby loading of static native bounds from read-only archives.
2. Added filled, shaded collision overlays, native bound picking and copying into projects.
3. Added a configurable viewing range, indexing progress and a reusable bounds index cache.
4. Corrected the composite bound child count offset and added bounds header regression tests.
5. Verified the Windows build, CTest, native overlay, face selection and copying a local bound into the project. Cached projected faces when the camera is stationary.

## 05. Unreleased — Native collision extension

1. Added asynchronous decoding of embedded drawable and fragment collision bounds, with entity and child transforms.
2. Indexed interior placements and added nearby interior collision previews, room filtering and project copying. Interior resources are resolved by physics reference or an unambiguous matching asset or interior name.
3. Preserved raw per-triangle native surface IDs in version 3 projects. Added surface coloring, a legend and ID filtering. Native material names remain unknown where no verified mapping is available.
4. Added distance culling, shared decoded geometry and bounded collision caches. Copied native bounds are replaced by project previews while the project edit exists.
5. Added synthetic tests for nested transforms, primitive bounds, material IDs, malformed data and project persistence. The world index is rebuilt once for the new interior placement data.

## 06. Unreleased — Collision viewport coverage

1. Removed fixed limits on visible static bounds, embedded instances, interior placements and native preview triangles.
2. Added conservative view culling and near-plane clipping for collision surfaces. Increased the default collision range to 10 km.
3. Kept asynchronous decoding and byte-limited caches. The viewport still streams supported geometry within the configured range.
4. Added synthetic view-culling tests. A live aerial overlay test showed low frame rates as geometry accumulated. The current overlay uses CPU projection and ImGui drawing and needs a GPU depth-tested rendering pass to reach the performance target.

## 07. Unreleased — Collision viewport performance

1. Restored the nearest 48 static bounds, 256 entity candidates, 64 interiors and 20,000 native preview triangles as temporary performance limits.
2. Restored the 2 km default range and reduced instance decode batches. Full viewport coverage remains limited pending a GPU depth-tested renderer.

## 08. Unreleased — Individual collision parts

1. Preserve native composite leaf bounds and individual mesh polygons during decoding.
2. Select and move only the clicked collision part. Project overrides hide the matching native part while leaving the rest visible.
3. Added regression checks for part extraction and material preservation.
4. Added Focus collision to frame the selected part up close.
5. Verified in the Windows executable by focusing a native collision, dragging its translation gizmo, and checking undo and redo against the inspector bounds.

## 09. Unreleased — Collision transform gizmos

1. Selecting a native collision creates a nondestructive project override ready for editing.
2. Added viewport translation, rotation and scale gizmos for project collisions, with local coordinates, grid snapping and undo support.
3. Gizmos pivot around the collision bounds center. Original archives remain read-only.

## 10. Unreleased — Collision picking

1. Route left and right viewport clicks through the world viewport hit target for collision selection.
2. Show the copy action for embedded and interior collisions even when static world bounds are hidden.

## 11. Unreleased — DirectX 12 collision rendering

1. Replaced CPU-projected collision faces with a native DirectX 12 pass using the world depth buffer.
2. Added shared GPU vertex and index buffers, instanced draws, material colors, X-ray, wireframe and collision-only modes.
3. Added frustum and distance culling, adaptive upload and GPU memory budgets, and fence-safe resource retirement.
4. Kept project collision picking, transform gizmos, edits, persistence and undo/redo. Original archives remain read-only.
5. Added a fixed-camera benchmark with CSV output for frame times, process CPU usage, GPU engine usage when available, local VRAM usage, collision triangles and draw calls.
6. Built the Windows executable and passed both regression test suites. The native overlay was visually checked on the RX 6750 XT.
7. Replaced fixed nearby collision and interior counts with memory-based decoding budgets.
8. The preliminary aerial benchmark recorded 65.82 FPS disabled and 59.45 FPS enabled. This run preceded removal of the fixed nearby counts. Results are in collision-benchmark-20261229-005003-063.csv. Close-up and dense-interior benchmark results remain unverified.

## 12. Unreleased — World editor panel layout

1. Moved map loading, time, weather and home controls into a full-width top toolbar.
2. Moved entity and collision controls into dedicated side-panel tabs.
3. Moved viewport statistics and navigation help into the Viewport tab to keep the map clear.
4. Made the side panel width adapt to the window size.
5. Switched to the matching inspector tab when selecting an entity or collision.
6. Built the Windows executable and passed both regression suites.

7. Added selected collision names, source paths, transforms and material IDs to Info. Clicking a collision opens Info automatically.

8. Added Open in Model viewer for selected collisions, including original project geometry.

9. Fixed a crash opening collision geometry before the model viewer graphics device was initialized.
10. Verified the collision handoff with a synthetic box in the Windows executable and captured the rendered viewer.

## 13. Unreleased — OBJ material export

1. Added MTL material definitions and OBJ material references.
2. Added diffuse texture PNG export from available atlas textures, with a warning when textures cannot be exported.
3. Added asynchronous texture loading before export.
4. Verified synthetic OBJ, MTL and PNG output, including red and green pixel values, on the Windows renderer.

5. Added Save OBJ to the Model viewer, preserving visible parts and available base textures.
6. Verified the ss_20_build_03a export in Blender 4.2 with 33 UV meshes and all 27 referenced texture files loaded. Layered game shaders use a base-texture approximation in MTL.

7. Baked representative game palette tints into exported paint textures to improve Blender colors.
8. Re-exported ss_20_build_03a and verified Blender loads every material image. Per-vertex variation and layered weathering remain approximated.

9. Confirmed the exported brown paint appears in Blender. For native Z-up orientation, import with Forward -Y and Up Z.

## 14. Unreleased — Project Explorer

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added a World sidebar project tree for entities, parent/child relationships, models, attached and standalone collisions, and interior and collision references.
2. Added a property inspector, resource dependency navigation, viewport selection, undo and redo.
3. Added project validation for references, hierarchy cycles, transforms, collision ownership and geometry.
4. Kept version 3 project persistence unchanged. Archetype records and editable interiors remain future work.
5. Added synthetic regression coverage for the project index and validation.
6. Built the Windows executable and passed both regression suites. Verified the Project tab in a live world viewport.
7. Widened the world sidebar and enabled scrolling for tabs on smaller windows. Live testing covered the empty project view.

## 15. Unreleased — Model assets and interior development

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added project-owned model assets with OBJ, glTF and GLB import and export, Z-up conversion, material slots and project persistence.
2. Added separate GLB collision export and reference-model GLB export.
3. Added project archetypes with bounds, sphere, LOD, flags and resource associations.
4. Added interior projects, room transforms, portal vertices, entity sets, room collision associations and isolation guides.
5. Added a structured project interchange and Blender and 3ds Max bridges. A synthetic Blender 4.2.3 round trip passed. Max remains untested in its host.
6. Added the versioned LWResource model container with CRC validation. Native game resource writing remains unsupported.
7. Added synthetic asset, resource, hierarchy and interior round-trip tests. Project assets have a bounded GPU budget and use synchronous uploads.
8. Documented workflows and limitations in docs/WORLD_DEVELOPMENT.md.
9. Verified the Windows world viewport with a synthetic imported asset and interior guides. Added an audit of the existing native reader layouts.
10. Added a Blender operator for original mesh assets and verified it with a headless round-trip test.

## 16. Unreleased — Project Explorer polish

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Separated resource navigation and asset, archetype and interior editing into Explorer and Editors tabs.
2. Added a resizable property inspector, resource filtering, viewport focus and direct world transform fields.
3. Added a native file browser for model imports and resource links to the appropriate editor.
4. Cached the project tree and validation results until the project changes. Undo and redo invalidate the cache.
5. Preserved the existing transform basis when editing position alone.
6. Added regression coverage for project revision invalidation.
7. Built the Windows executable and passed both regression suites. Live-tested world loading, validation, the file picker, synthetic OBJ import, placement, duplication and undo.
8. Adjusted import and export controls to fit the sidebar after live inspection. Full hardware performance profiling remains pending.

## 17. Unreleased — Interior authoring and DCC integration

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added viewport room-bound handles, portal placement and planar vertex dragging with grid snapping.
2. Added interior duplication, entity set assignment and management, and retained room collision isolation.
3. Extended the Max bridge with a tool panel, mesh and UV extraction, material assignments and original mesh intake.
4. Added material slot editing, texture references, alpha metadata, local texture previews and missing-file notices.
5. Added asset and archetype duplication, asset renaming, validation reports and model drag-and-drop.
6. Added project backups and periodic recovery snapshots outside the game directory.
7. Added a bounded background model decoding queue, one upload per frame and retirement of unused project GPU assets.
8. Added project performance counters and synthetic 5,000-entity regression coverage.
9. Verified the Windows Release build, CTest and original two-room round trips in Blender 4.2.3 and 3ds Max 2024 batch host.
10. Fully asynchronous GPU uploads, native game export and interactive DCC panel validation remain open. Project texture rendering was added in section 19. LWResource is editor-owned.

## 18. Roadmap moved

The current plan is in [ROADMAP.md](ROADMAP.md). Known constraints are in [LIMITATIONS.md](LIMITATIONS.md).

## 19. Unreleased — Project material rendering and embedded images

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added world viewport shading for project diffuse, normal, roughness and metallic textures, including alpha masks and blended materials.
2. Added bounded background image decoding, shared texture resources and a limit of one texture upload per frame.
3. Added glTF and GLB embedded PNG and JPEG image import, project persistence and embedded image export.
4. Fixed imported texture paths and added embedded image previews in the material editor.
5. Added synthetic image URI, buffer-view image and material round-trip regression tests.
6. Built the Windows Release executable and passed both CTest suites. Live-tested file and embedded checker textures in the world viewport.
7. Rechecked the Blender 4.2.3 and 3ds Max 2024 batch round trips. Texture uploads still run on the render thread. Project textures are limited to 2048 pixels per side and a 256 MiB GPU cache. Interactive DCC validation and native game export remain pending.

## 20. Unreleased — DCC panels and texture upload pacing

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Split project texture uploads into chunks of up to 512 KiB per frame after background decoding.
2. Added a Blender sidebar panel for project import, export and selected mesh intake.
3. Enlarged the Max bridge panel and clarified the import and export workflow.
4. Tested the Max panel with an original two-room project and checked the exported geometry, transforms, portals and entity sets.
5. Passed the Blender 4.2.3 round trip, Windows Release build and both CTest suites.
6. Mesh uploads still run on the render thread. Native game export remains unverified and disabled.
7. Added Blender Principled material nodes and texture references for diffuse, normal, roughness and metallic slots. Added a synthetic texture round-trip check.
8. Fixed final pointer movement on short interior handle drags. Live-tested room resizing, portal vertex movement and portal placement in the Windows viewport.
9. Live-tested a 1024-pixel checker texture through incremental uploads. The updated executable is in the project folder.
10. Added 3ds Max diffuse bitmap transfer and verified its reference in the 2024 batch round trip.
11. Added a bounded worker queue for project mesh packing and GPU buffer creation. Publishing and texture references remain on the viewport thread.
12. Added cancellation checks for reused model slots and reserved memory for pending uploads.
13. Added Max Physical Material support for diffuse, normal, roughness and metallic textures, with a passing 2024 round-trip test.
14. Added an opt-in live project upload, save and reopen check.
15. Verified live project mesh upload, save, unload and reopen. Rebuilt the Windows executable.
16. Verified edited Max material values and bitmap paths on export. Added Blender alpha settings and tested material edits.
17. Ran the updated 5,001-entity live stress test at one camera position. It averaged 35.8 FPS with 27.1 ms world CPU time. Saved the sample in docs/phase17-stress-final.csv.

## 21. Unreleased — Advanced resource development

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added project resource search by name, hash and type, dependency links and reverse references.
2. Added resource navigation to supported editors and the Model viewer.
3. Added editable map collections, entity membership and optional bounds and streaming-margin visualization.
4. Added LOD hierarchy inspection, duplicate placement detection and missing reference validation.
5. Added portal normals, room adjacency and containment checks, and room point-light previews for project materials.
6. Added versioned editor resource descriptions, archetype creation from descriptions and preservation of unknown description fields on re-export.
7. Added LWRS v1 validation for alignment, length, checksum and asset bounds. Native export remains disabled.
8. Cached project transforms, bounds and source suppression, with invalidation on edits and model updates.
9. Added synthetic regression tests and documented Windows viewport stress measurements at street and aerial camera positions.
10. The 5,001-entity stress test remains below 60 FPS in the recorded samples. Dense authored interior profiling and native resource serialization remain pending.
11. Optimized interior isolation to skip native world geometry and grass. A synthetic 5,001-entity isolated room measured 127.6 FPS and 6.95 ms world CPU time. This excludes the native world.
12. Clarified the README development status and documented current verification and limitations in the PR overview.

## 22. Unreleased — World workspace and viewport navigation

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Split the World workspace into a searchable project hierarchy, central viewport and contextual property inspector.
2. Added resizable side panels, panel docking and floating, saved workspace layouts and F11 viewport focus mode.
3. Moved transform tools, local coordinates, snapping and ground placement into the compact toolbar. Existing editor tools remain available in the Tools tab.
4. Added LeonidaWalker and CodeWalker-style navigation presets, editable keyboard and mouse bindings including selection, camera speed and sensitivity settings.
5. Added selection focus, orbit and level inspection cameras, Xbox controller navigation with adjustable deadzones, and searchable shortcut help.
6. Saved navigation preferences and workspace layouts outside the game archives. The status bar reports frame rate, frame time, VRAM and loading.
7. Built Windows Release and passed both regression suites. Live-tested world loading, selection, edit and scale shortcuts, preset selection and focus mode. Physical controller verification remains pending.

## 23. Unreleased — Lighting and zoom navigation

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added right-drag sun direction adjustment in the CodeWalker-style preset and Alt + right-drag in the LeonidaWalker preset.
2. Added Z / X camera zoom and remappable lighting and zoom bindings.
3. Added a lighting reset and labeled the day/night control. Sky previews update asynchronously.
4. Windows Release and all three regression suites passed, including synthetic sun-direction and reset checks. Physical right-drag input remains to be verified live.

## 24. Unreleased — Transform gizmo regression fix

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Restored immediate transform gizmo visibility when selecting entities in either navigation preset.
2. Kept keyboard edit mode separate from gizmo visibility and preserved collision and interior tool handling.

3. Unified viewport projection and picking around the actual viewport rectangle, including sidebar offsets.
4. Added constant-screen-size translation arrows and planar handles, with rotation and scale handles retained.
5. Added XYZ position, rotation and scale fields for selected world entities and project resources. Native edits create project overrides.
6. Synchronized project and viewport entity selection and kept drag edits in a single undo operation.
7. Added projection round-trip tests for offset and resized viewports. Windows Release and all three CTest suites passed.
8. Live-tested selection and translation on a native world placement and exercised undo and redo. Separate live checks for imported models, collisions, rotated and scaled drags, and multiple DPI settings remain pending.
## 25. Unreleased — Transform handle presentation

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Reviewed CodeWalker’s position widget sizing, coordinate modes and handle rendering.
2. Added projected six-sided translation cones, L-shaped plane guides and yellow active-handle highlighting.
3. Preserved world and local axis directions and existing transform interaction.
4. Windows Release and all three CTest suites passed. Live comparison against CodeWalker remains unverified.
5. Live-tested the updated build on the waterfront house. Local mode kept the same axes at zero rotation, and dragging red changed X only. Undid the test movement.

## 26. Unreleased — Coordinate frame controls

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added explicit World and Local controls using the selected object's current transform.
2. Updated single-axis translation to intersect a camera-facing plane and constrain movement to the selected axis.
3. Added tests for existing 90-degree rotations and nonuniform scale, including local translation and unchanged world axes.
4. Windows Release and all three CTest suites passed. Live-tested a temporary 90-degree rotation on an existing house. World axes stayed fixed, Local axes turned, and dragging local X changed world Y. Undid both test edits.
## 27. Unreleased — Screen-plane translation

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added a center Move handle for dragging across the camera plane, including directly left and right on screen.
2. Axis and coordinate-plane handles retain their existing constraints.3. Added Shift-drag on the center handle to lock movement to the dominant horizontal or vertical screen direction. Release Shift to move freely again.

## 28. Unreleased — Time and lighting responsiveness

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Moved time and lighting changes to the same asynchronous sky update path after initial setup.
2. Moving the time slider restores the timecycle sun direction after a manual right-drag adjustment.
3. Added regression coverage for lighting reset and rapid time changes.

## 29. Unreleased — Top-bar performance readout

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added a compact FPS, frame time, GPU engine usage and local VRAM readout beside the view selector.
2. Samples once per second and uses muted green, amber and red FPS indicators.
3. Shows FPS alone when the menu has limited space. GPU usage displays N/A when unavailable.

## 30. Unreleased — Camera speed controls

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Changed Z / X to increase or decrease camera speed using the same steps as the mouse wheel.
2. Added a temporary viewport speed bar and delayed preference saving while keys repeat.
3. Orbit wheel zoom remains available when orbiting.

## 31. Unreleased — Sun drag limits

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Clamped the actual sun elevation at the horizon and zenith limits to prevent accumulated drag offsets from blocking reverse movement.
2. Added regression checks for repeated elevation changes and reversing at both limits.

## 32. Unreleased — Sun rotation frame-time benchmark

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added an opt-in fixed-camera rendering benchmark using the viewport sun rotation method.
2. Measured 70.1 FPS idle and 70.9 FPS during continuous sun rotation at 1280 × 800. The 99th-percentile frame time increased from 18.14 ms to 32.20 ms.
3. Saved raw frame samples in docs/sun-drag-benchmark.csv. The test exercises lighting rotation programmatically and does not measure physical mouse input.

## 33. Unreleased — Responsive sun dragging

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Updates sun and moon direction immediately during drag while retaining the last completed atmosphere.
2. Defers full atmosphere generation until 180 ms after the last lighting movement and discards obsolete results.
3. Reuses the fixed-camera sun benchmark to verify frame pacing after the change.

4. Optimized run recorded 21.74 ms at the 99th percentile during sun rotation, compared with 32.20 ms in the earlier run. Idle was 14.40 ms in the optimized run.
5. Average sun-rotation FPS was 58.3 in the optimized run. Run-to-run load differed, so average FPS gains are unverified. Raw samples are in docs/sun-drag-optimized.csv.
6. Added a regression check for immediate direction preview without a full sky rebuild.

## 34. Unreleased — ViceWalker attribution

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Renamed the README presentation to ViceWalker.
2. Credited Atlantic1929 for the original LeonidaWalker project and retained the original license and third-party notices.
3. Documented the existing executable name.

## 35. Unreleased — ViceWalker executable name

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Changed the Windows build output and application title to ViceWalker.
2. Updated build, launch and release scripts and current documentation.
3. Retained the internal CMake target and existing settings files for compatibility.

## 36. Unreleased — ViceWalker application icon

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added original neon city and navigation artwork for the application icon.
2. Embedded a multi-resolution Windows icon and included its source artwork and conversion script.

## 37. Unreleased — ViceWalker branding

1. Replaced the executable icon with a bold full-bleed map and navigation mark for better small-size readability.
2. Added the ViceWalker logo to the GitHub README.


## 38. Unreleased — Logo selection

1. Restored the detailed skyline and map logo for the executable and GitHub README following suvyy's selection.


## 39. Unreleased — Interface themes

1. Added Original, Vice Neon, Modern Graphite and Ocean Teal themes under Theme in the menu bar.
2. Saved the selected theme locally and restored it on startup.


## 40. Unreleased — Theme screenshots

1. Added four interface screenshots and a labeled comparison to the README.


## 41. Unreleased — Theme color refresh

1. Increased contrast and saturation in Vice Neon, Modern Graphite and Ocean Teal. Added orange slider and cyan histogram accents to Vice Neon. Original remains unchanged.
2. Recaptured all four theme screenshots and the README comparison from the updated build.


## 42. Unreleased — Native resource research and validation

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Audited existing readers and compared public SixNG, CodeWalker and LeonidaWalker references and licensing.
2. Added standalone synthetic serialization, independent byte-reader checks and texture metadata regression tests.
3. Documented native compatibility gates, the unresolved texture name-block discrepancy and material limitations.
4. Kept native export disabled and original archives read-only.


## 43. Unreleased — Texture pixel research

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added synthetic RGBA8, BGRA8, untile and packed-mip regression checks.
2. Recorded the linear palette and name-block differences against SixNG research.
3. Kept native export disabled and existing native readers unchanged.

## 44. Unreleased — Vicerpf compatibility research

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Documented texture, PSO, map and interior comparisons against the pinned vicerpf revision.
2. Added an original DX10 DDS fixture to the existing texture regression suite.
3. Recorded licensing and validation boundaries. Native export remains disabled.

## 45. Unreleased — Outbound compatibility research

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Shifted research to outbound native compatibility and documented vicerpf's conversion constraints.
2. Added an isolated original cube probe. Project save/reopen and GLB reimport passed.
3. Recorded the missing authorized runtime ingestion path and kept native export disabled.

## 46. Unreleased — VI Interiors interchange research

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Compared room, portal, placement, entity, collision and validation fields against both pinned vi-interiors repositories.
2. Added an isolated original two-room JSON conversion experiment and regression tests.
3. Verified the fixture with both upstream checkers. Documented unsupported fields and kept native export disabled.

## 47. Unreleased — Interface polish

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Harmonized text, navigation, selection and control colors across the existing themes.
2. Refined workspace panel headers and spacing.
3. Added a compact view menu for narrow windows and reserved status-bar space for performance metrics.
4. Built the Windows Release target and passed all five CTest suites. Captured and reviewed a world workspace preview.

## 48. Unreleased — Workspace interaction polish

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Highlighted panel resize handles and preserved docking, floating and focus controls.
2. Added contextual project-tree menus for entities, collisions, archetypes, models, interiors, rooms and portals.
3. Made resource properties and transform sections collapsible.
4. Added idle session-layout saving and restoration alongside the manual layout slot. Restored floating panels are kept on screen.
5. Built Windows Release and passed all five existing CTest suites.

## 49. Unreleased — Faster world editing access

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Added viewport right-click actions for moving, rotating, scaling, duplicating, hiding, inspecting and focusing objects.
2. Added collapsible panel rails with session-layout persistence and compatibility with existing saved layouts.
3. Grouped hierarchy and associations in the collapsible property inspector.
4. Verified Windows Release build, all five CTest suites and an automated world pick with visible gizmo and selection bounds.

## 50. Unreleased — Workspace input verification

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.


1. Aligned right-click selection and context-menu thresholds with the lighting drag threshold to prevent short navigation drags becoming clicks.
2. Verified a collapsed panel restores after restarting Windows ViceWalker and checked gizmo dragging with the panel collapsed.

## 51. Unreleased — LeonidaWalker 0.3.0 integration audit

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.
 Upstream research and adapted rendering code by Atlantic1929.

1. Compared the 0.3.0 release with ViceWalker on a separate development branch. Preserved the editor architecture and project formats.
2. Added packed normal tangent reconstruction and handedness handling, with synthetic regression coverage.
3. Adapted the upstream cloud marching step adjustment.
4. Documented deferred terrain tessellation, parallax, LOD material, alpha-tested shadow and translucency work in [the integration audit](LEONIDAWALKER_030_AUDIT.md).
5. Built Windows Release, passed all five regression suites, checked live picking and move/undo, and sampled the default aerial view on the RX 6750 XT. Raw counters are in docs/benchmarks. Native export remains disabled.
## 52. Unreleased — Distant structure materials

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.
 Material slot reference by Atlantic1929.

1. Recognized the upstream distant structure bump and specular texture slots and routed them through the existing normal and metallic/roughness paths.
2. Built Windows Release. Far-ground layering, palette masks and visual validation of native LOD scenes remain pending. Tessellation, parallax, transmission and alpha-tested ray shadows remain deferred.

## 53. Unreleased — Material rendering follow-up

Development by suvyy.
## 76. Vehicle showroom and rendering previews

- Added an optional showroom with presentation lighting, local HDR loading,
  ground footprint shadows, camera controls, turntable and clean PNG capture.
- Added asynchronous cached vehicle thumbnails with diffuse sampling where
  available. Archive fingerprinting runs once per service session.
- Retained the technical preview and default-off experimental wheel fitting.
- See [showroom details](VEHICLE_SHOWROOM.md) for verification and limits.
 Rendering references adapted from LeonidaWalker by Atlantic1929.

1. Added supported distant-ground world-space normals, gloss and second-layer blending.
2. Added optional single-layer height-map parallax and thin-surface transmission controls, saved with user settings.
3. Built Windows Release, passed all five regression suites and smoke-tested world loading in the rebuilt executable.
4. Terrain tessellation, alpha-tested ray shadows and complete native material parity remain unfinished. Native export remains disabled.

## 54. Unreleased — Distant material refinement

Update author and ViceWalker integration by suvyy. Original LeonidaWalker renderer and material research by [Atlantic1929](https://github.com/Atlantic1929/LeonidaWalker).

1. Added blue-channel palette masking for supported distant structures and green-channel transmission maps for distant ground.
2. Corrected second-layer distant-ground gloss binding.
3. Terrain tessellation and alpha-tested ray shadows remain unfinished. Native material appearance still needs targeted visual validation.

## 55. Unreleased — Settings menu

Update by suvyy.

1. Added Settings beside Help with direct access to World options and quick material and ray-shadow toggles.

## 56. Unreleased — Object action input

Update by suvyy.

1. Moved the viewport object action menu to double-left-click. Right-click retains its selection and navigation bindings.

## 57. Unreleased — LOD preference persistence

Update by suvyy.

1. Save LOD distance when the slider is released and restore it from settings on startup.

## 58. Unreleased — Character preview lighting

Update by suvyy.

1. Added a GGX highlight path, optional skin wrap, fabric sheen and manual fabric roughness previews.
2. Added lighting presets, exposure, FOV, tone mapping, alpha-edge smoothing and an optional ground/contact preview.
3. Corrected derivative-based tangent handedness for mirrored UVs. Existing strand shading and outfit data remain in use.
4. Added opt-in GPU timestamp benchmarking and compared matching Lucia previews on the RX 6750 XT. Mean preview GPU times were 3.926 ms legacy and 3.979 ms PBR in one 120-sample run.
5. Preview shading remains approximate. Screen-space occlusion and full corneal reflections remain unimplemented.

## 59. Unreleased — Hair coverage and character preview

Update by suvyy.

1. Added filtered subpixel hair coverage and a toggle for comparison with legacy sampling.
2. Matched strand lighting, exposure and tone mapping to the character preview.
3. Refined the skin wrap and eye reflection approximations. Hair remains dependent on source geometry and textures.
4. Compared matching local captures and ran the Windows build and five regression suites.

## 60. Unreleased — Character highlight and hair stability

Update by suvyy.

1. Attached filtered strand coverage dithering to strand IDs to reduce screen-space swimming during camera movement.
2. Replaced the eye preview's point-like reflection with a soft rectangular light and an environment reflection approximation.
3. Built the Windows Release executable and passed all five regression suites. Verified the character preview renders locally.
4. Full eyelid occlusion, physical skin subsurface scattering and motion-based shimmer measurements remain outstanding.

## 61. Unreleased — Character lighting experiments

Update by suvyy.

1. Added a darker directional sky approximation, roughness-aware environment highlights and normal variance filtering.
2. Added a filmic tone curve for mesh and strand previews.
3. Added experimental depth-based screen-space occlusion. Captures showed bands on layered meshes, so it is disabled by default.
4. Built the Windows Release and passed all five regression suites. Captured the clean default preview locally.

## 62. Unreleased — Advanced character rendering research

Update by suvyy.

1. Added optional Radiance HDR loading, asynchronous diffuse and GGX prefiltering, environment rotation and intensity for meshes and strands.
2. Added a depth-aware bilateral composite to experimental screen-space occlusion. Layered meshes still show bands, so it remains disabled by default.
3. Refined approximate skin backlighting and retained normal-map variance filtering. Eye reflections remain approximate and eyelid shadowing is not independently validated.
4. Compared matched Lucia captures and five sampled camera positions with legacy and filtered hair. Added synthetic HDR regression tests.
5. Built Windows Release and passed six regression suites. Recorded single-run GPU timings on the RX 6750 XT.
6. Added [rendering comparisons](CHARACTER_PREVIEW.md) and the animated hair comparison to the repository.

## 63. Unreleased — Character switching fix

Update by suvyy.

1. Fixed stale character and outfit state when loading or switching characters asynchronously.
2. Verified `cs_tal_sr` renders in the Windows Release preview and all six regression suites pass.

## 64. Unreleased — Character discovery

Update by suvyy.

1. Recovered missing character kit names using matching model-name hashes.
2. Made unresolved kit hashes searchable and removed character-prefix exclusions.
3. Verified `cs_tal_kb` and `cs_tal_sr` appear in the loaded character list.

## 65. Unreleased — Character picker filtering

Update by suvyy.

1. Hide unresolved character hashes by default.
2. Add a Show unresolved hashes checkbox for research and hash searches.

## 66. Unreleased — Character rendering fidelity

Update by suvyy.

1. Added a fitted directional shadow map with filtered sampling for visible character meshes.
2. Added a conservative jewelry metalness approximation and roughness-aware environment reflections.
3. Added Legacy, Natural and High Fidelity presets, with independent shadow and metal controls.
4. Added a mild preview-only clothing saturation adjustment and fabric-specific sheen strengths.
5. Captured matched Lucia previews and measured individual feature toggles on the RX 6750 XT. See [character preview research](CHARACTER_PREVIEW.md).
6. Added synthetic shadow projection tests. Experimental occlusion stays off by default.
7. Added [eight-way full-body and close-up comparisons](CHARACTER_PREVIEW.md#phase-66--character-rendering-fidelity).

## 67. Unreleased — Character rendering refinement

Update by suvyy.

1. Corrected light-space shadow depth and receiver sampling. Rejected an initial bias experiment that caused striping.
2. Refined skin scattering in shadow, removed global clothing desaturation and stabilized filtered hair highlights.
3. Released shadow resources on preview shutdown.
4. Captured matched Phase 66 and 67 previews for Lucia, Jason, cs_tal_kb and cs_tal_sr. Updated the README Clothes gallery.
5. Measured fixed-camera, orbit and zoom performance on the RX 6750 XT. Windows Release and all seven regression suites passed.
6. Kept Natural as the default and experimental occlusion and native export disabled. See [rendering notes](CHARACTER_PREVIEW.md) for measurements and limitations.

## 68. Unreleased — Accessory material investigation

Update by suvyy.

1. Audited eyewear and watch shader bindings against the original viewer and documented confirmed observations and unknowns.
2. Added opt-in eyewear transmission and packed accessory map previews, plus material inspection modes.
3. Captured matched body, face and watch comparisons. The transmission and packed-channel interpretations remain experimental.
4. Built Windows Release and passed all seven regression suites. See [accessory research](ACCESSORY_MATERIAL_RESEARCH.md).

## 69. Unreleased — Vehicle browser and basic preview

Update by suvyy.

1. Added a Vehicles workspace with searchable paint-kit-backed model discovery and asynchronous cached geometry thumbnails.
2. Reused the model preview for orbit, pan, zoom, LOD, wireframe, paint-kit previews and authorized OBJ/GLB export. Added axis views and bone inspection.
3. Built Windows Release and passed all eight regression suites, including synthetic thumbnail tests.
4. Native vehicle coverage and live appearance remain unverified. Advanced customization and native export remain disabled. See [vehicle viewer notes](VEHICLE_VIEWER.md).
5. Expanded discovery to selected vehicle directories, excluding general furniture directories. Added optional unresolved hashes and other vehicle assets filters.
6. Added a geometry-only fallback for hashed vehicle previews. Live-tested the first hash with camera controls and All/None part visibility. Native materials remain unavailable in that fallback.
7. Corrected vehicle discovery to include base drawables in vehicle directories, including Buffalo and Buffalo6. Separated Cars, Other vehicles and Vehicle parts using directory and naming conventions. Live-tested the Buffalo drawable.


### World geometry distance

World quality presets now apply geometry distance. Cinematic uses 4.0x, Ultra 2.0x, High 1.5x, Balanced 1.0x and Performance 0.75x. Manual changes remain available and are saved.

## Media workspace candidate

- Add a standalone Media workspace with video playback, audio waveform previews, seeking, frame stepping, speed, looping, volume, track selection and frame capture.
- Add a read-only RPF9 Open in Media Player action and limited unencrypted AWC PCM stream browsing.
- Integrate a pinned Apache-2.0 Bink 2 decoder through the Rust bridge. See [Media formats and validation](MEDIA_FORMAT_RESEARCH.md) for limits.
- Keep this candidate private pending validation with authorized real media.

## Phase 4 private candidate

Added matched source and converted showroom views, editable component motion, skeleton overlays, fit measurements and high-resolution captures. Windows Release passed 27/27 suites.
