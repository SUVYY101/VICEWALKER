"""Executed by Blender in background mode. No source project is saved."""
import bpy
import pathlib
import sys

args = sys.argv[sys.argv.index("--") + 1:]
source, output = map(pathlib.Path, args[:2])
if source.suffix.lower() == ".fbx":
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.fbx(filepath=str(source))
elif source.suffix.lower() != ".blend":
    raise ValueError("Unsupported input")
if not any(o.type == "MESH" for o in bpy.context.scene.objects):
    raise ValueError("No mesh objects in scene")
bpy.ops.export_scene.gltf(filepath=str(output), export_format="GLB",
                          export_animations=False, export_skins=True,
                          export_image_format="AUTO")

if "--lod" in args[2:]:
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if any(o.find_armature() for o in meshes):
        raise ValueError("Experimental LOD generation does not support skinned meshes")
    for level, ratio in ((1, 0.5), (2, 0.25)):
        dest = output.with_name(output.stem + "-lod" + str(level) + ".glb")
        if dest.exists():
            raise ValueError("LOD output already exists")
        bpy.ops.object.select_all(action="DESELECT")
        copies = []
        for original in meshes:
            duplicate = original.copy()
            duplicate.data = original.data.copy()
            bpy.context.collection.objects.link(duplicate)
            duplicate.parent = None
            duplicate.matrix_world = original.matrix_world.copy()
            modifier = duplicate.modifiers.new("Porter decimation", "DECIMATE")
            modifier.ratio = ratio
            duplicate.select_set(True)
            copies.append(duplicate)
        bpy.ops.export_scene.gltf(filepath=str(dest), export_format="GLB",
                                  use_selection=True, export_apply=True,
                                  export_animations=False, export_skins=False,
                                  export_image_format="AUTO")
        for duplicate in copies:
            mesh = duplicate.data
            bpy.data.objects.remove(duplicate, do_unlink=True)
            if mesh.users == 0:
                bpy.data.meshes.remove(mesh)
