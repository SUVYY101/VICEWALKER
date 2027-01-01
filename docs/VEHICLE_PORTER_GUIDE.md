# Vehicle Porter guide

1. Open **Tools > Vehicle Porter Studio**.
2. Import an authorized OBJ, glTF, GLB, FBX, BLEND or ZIP, or select a
   project folder. Keep external textures and buffers under the source
   directory. ZIP and folder imports require exactly one supported model.
   The import runs in the background.
3. Orbit by dragging either preview and zoom with the wheel. Both views share
   the camera. Wireframe shows the imported triangles.
4. Assign roles in Components. A role suggestion is made only for an exact
   recognized name. Translations and rotations affect the converted preview.
   Visibility controls the preview only. Material edits apply to the selected
   surface. Undo and redo cover component and material controls.
5. Collision contains an experimental box and center of mass overlay. This
   metadata has no validated native physics meaning.
6. Validate and save to a new project directory. Open that directory later
   using Open project. Saving bakes rigid transforms into the new geometry.
   The original input remains untouched.

For FBX/BLEND, select the installed Blender executable with **Blender path**
before importing. The bridge runs in the background with automatic script
execution disabled. Skinned output remains unsupported by the mesh importer.

ZIPs are extracted into a private temporary directory with size, path,
encryption and special-file checks. Use Browse extracted files to inspect a
multi-model archive and import a specific file. Temporary files are removed
when ViceWalker exits. Save the project before closing.

The optional command-line bridge requires Python 3.9+. From the installation
directory run

    python tools/vehicle_porter_bridge.py input.fbx --blender "C:\Program Files\Blender Foundation\Blender 4.3\blender.exe" --output converted.glb

Add `--lod` to generate separate experimental 50% and 25% decimated
GLBs. Review their geometry and UVs before use. This option supports
unskinned meshes and does not create native LOD bindings.

Import the resulting GLB. For ZIP packages use

    python tools/vehicle_porter_bridge.py input.zip --extract-to new-folder

The destination must be new. Inspect extracted files and import a supported
model. No encrypted archives are opened. Blender conversion disables
automatic script execution. Keep original files and review material results.

Native YFT/YTD and GTA VI export are unavailable. Surface-based assignments
cannot separate geometry already merged in the source. Skinning, LOD
generation, material baking and native collision serialization are not
supported by this path.

## Phase 2 inspection and baking

Open Tools > Vehicle Porter Studio and import an authorized model. Use Configuration
to select a vehicle class and longitudinal axis. Map component roles in Components
before reviewing the measured wheelbase. These measurements depend on the pivots
you assign. Toggle comparison or wireframe in the preview.

Select Blender path before opening Export > Bake colors to new folder. The bake
runs in a separate Blender process and writes PNGs and a manifest to a new
directory. Every mesh needs UV coordinates and a Principled material. Review UV
overlap and transparency manually. Baked colors are not automatically applied
to the project. Cancellation may leave partial output. Original assets remain
unchanged. Native export remains disabled.