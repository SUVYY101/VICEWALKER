"""Bake portable GLB material colors in a separate, new directory using Blender."""
import bpy
import json
import pathlib
import sys

source, destination = map(pathlib.Path, sys.argv[sys.argv.index("--") + 1:])
if destination.exists():
    raise ValueError("Output directory already exists")
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(source))
objects = [o for o in bpy.context.scene.objects if o.type == "MESH"]
if not objects or any(not o.data.uv_layers for o in objects):
    raise ValueError("All meshes need UV coordinates")
destination.mkdir()
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 8
records = []
for index, obj in enumerate(objects):
    if not obj.data.materials:
        raise ValueError("Mesh has no material: " + obj.name)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    # One image per mesh. UV islands across its material slots must not overlap.
    image = bpy.data.images.new("Porter color", width=1024, height=1024, alpha=True)
    image.colorspace_settings.name = "sRGB"
    changes = []
    try:
        obj.data = obj.data.copy()
        for slot in obj.material_slots:
            if slot.material:
                slot.material = slot.material.copy()
        for material in obj.data.materials:
            if not material or not material.use_nodes:
                raise ValueError("Node material required")
            nodes, links = material.node_tree.nodes, material.node_tree.links
            shader = next((n for n in nodes if n.type == "BSDF_PRINCIPLED"), None)
            output = next((n for n in nodes if n.type == "OUTPUT_MATERIAL" and n.is_active_output), None)
            if not shader or not output:
                raise ValueError("Principled material required: " + material.name)
            target = nodes.new("ShaderNodeTexImage")
            target.image = image
            emission = nodes.new("ShaderNodeEmission")
            color = shader.inputs["Base Color"]
            if color.is_linked:
                links.new(color.links[0].from_socket, emission.inputs["Color"])
            else:
                emission.inputs["Color"].default_value = color.default_value
            surface = output.inputs["Surface"]
            original = surface.links[0].from_socket if surface.is_linked else None
            changes.append((nodes, target, emission, surface, original))
            links.new(emission.outputs[0], surface)
            nodes.active = target
        bpy.ops.object.bake(type="EMIT", margin=8)
        filename = f"color-{index:04d}.png"
        image.filepath_raw = str(destination / filename)
        image.file_format = "PNG"
        image.save()
        records.append({"mesh": obj.name, "color": filename})
    finally:
        for nodes, target, emission, surface, original in changes:
            if original:
                nodes.id_data.links.new(original, surface)
            nodes.remove(target)
            nodes.remove(emission)
        bpy.data.images.remove(image)
(destination / "manifest.json").write_text(json.dumps({
    "version": 1, "color_space": "sRGB",
    "limitations": "Base color only; UV overlap and alpha require manual review.",
    "meshes": records
}, indent=2), encoding="utf-8")
