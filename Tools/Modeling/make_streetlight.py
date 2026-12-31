import argparse
import math
import os
import sys

import bpy
from mathutils import Vector


def material(name, color, metallic=0, roughness=.6):
    result = bpy.data.materials.new(name)
    result.diffuse_color = (*color, 1)
    result.use_nodes = True
    shader = result.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    return result


def cone(name, location, radius1, radius2, depth, mat):
    bpy.ops.mesh.primitive_cone_add(
        vertices=24, radius1=radius1, radius2=radius2, depth=depth, location=location)
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(mat)
    return obj


def ellipsoid(name, center, size, mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=12, location=center)
    obj = bpy.context.object
    obj.name = name
    obj.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(mat)
    return obj


def tube(name, start, end, radius, mat):
    start, end = Vector(start), Vector(end)
    direction = end - start
    obj = cone(name, (start + end) / 2, radius, radius, direction.length, mat)
    obj.rotation_euler = direction.to_track_quat("Z", "Y").to_euler()
    return obj


def make_streetlight():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    metal = material("Galvanized steel", (.24, .26, .27), .7, .45)
    dark = material("Fixture housing", (.09, .10, .105), .35, .55)
    lens = material("Diffuser", (.72, .72, .65), 0, .35)

    cone("Foot", (0, 0, .06), .19, .16, .12, metal)
    cone("Base sleeve", (0, 0, .25), .14, .12, .38, metal)
    cone("Pole", (0, 0, 2.45), .105, .062, 4.5, metal)
    points = [(0, 0, 4.7), (0, .12, 4.93), (0, .35, 5.08),
              (0, .64, 5.17), (0, .96, 5.2), (0, 1.30, 5.2)]
    for index, (a, b) in enumerate(zip(points, points[1:])):
        tube(f"Arm {index}", a, b, .065, metal)
        if index:
            ellipsoid(f"Arm joint {index}", a, (.065, .065, .065), metal)
    ellipsoid("Lamp housing", (0, 1.53, 5.18), (.23, .42, .105), dark)
    ellipsoid("Lamp diffuser", (0, 1.56, 5.105), (.19, .34, .035), lens)

    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = bpy.context.selected_objects[0]
    bpy.ops.object.convert(target="MESH")
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = "SM_Streetlight"
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return obj


def export(obj, output):
    os.makedirs(output, exist_ok=True)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(island_margin=.004)
    bpy.ops.object.mode_set(mode="OBJECT")
    image = bpy.data.images.new("T_Streetlight_BaseColor", 1024, 1024)
    for mat in obj.data.materials:
        node = mat.node_tree.nodes.new("ShaderNodeTexImage")
        node.image = image
        mat.node_tree.nodes.active = node
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 4
    scene.render.bake.use_pass_direct = False
    scene.render.bake.use_pass_indirect = False
    scene.render.bake.use_pass_color = True
    bpy.ops.object.bake(type="DIFFUSE")
    image.filepath_raw = os.path.join(output, "T_Streetlight_BaseColor.png")
    image.file_format = "PNG"
    image.save()
    image.pack()
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(output, "SM_Streetlight.blend"))
    for mat in obj.data.materials:
        nodes = mat.node_tree.nodes
        mat.node_tree.links.new(nodes.active.outputs["Color"], nodes.get("Principled BSDF").inputs["Base Color"])
    bpy.ops.export_scene.fbx(filepath=os.path.join(output, "SM_Streetlight.fbx"),
                             use_selection=True, object_types={"MESH"},
                             axis_forward="-Y", axis_up="Z",
                             add_leaf_bones=False, bake_anim=False)
    bpy.ops.object.light_add(type="AREA", location=(4, -4, 7))
    bpy.context.object.data.energy = 500
    bpy.context.object.data.size = 5
    bpy.ops.object.camera_add(location=(8, -9, 5.5))
    camera = bpy.context.object
    camera.rotation_euler = (Vector((0, .6, 2.7)) - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 7
    scene.camera = camera
    scene.world.color = (.3, .3, .3)
    scene.cycles.samples = 16
    scene.render.resolution_x = 768
    scene.render.resolution_y = 768
    scene.render.filepath = os.path.join(output, "preview.png")
    bpy.ops.render.render(write_still=True)
    print("STREETLIGHT_EXPORTED", tuple(round(v, 3) for v in obj.dimensions))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", required=True)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    export(make_streetlight(), os.path.abspath(args.output))
