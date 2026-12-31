import argparse
import math
import os
import sys

import bpy
from mathutils import Vector


def material(name, color, roughness):
    result = bpy.data.materials.new(name)
    result.diffuse_color = (*color, 1)
    result.use_nodes = True
    shader = result.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = roughness
    noise = result.node_tree.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 110
    noise.inputs["Detail"].default_value = 3
    ramp = result.node_tree.nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = .2
    ramp.color_ramp.elements[0].color = (.55, .55, .55, 1)
    ramp.color_ramp.elements[1].position = .8
    mix = result.node_tree.nodes.new("ShaderNodeMixRGB")
    mix.blend_type = "MULTIPLY"
    mix.inputs[0].default_value = .45
    mix.inputs[1].default_value = (*color, 1)
    result.node_tree.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
    result.node_tree.links.new(ramp.outputs["Color"], mix.inputs[2])
    result.node_tree.links.new(mix.outputs["Color"], shader.inputs["Base Color"])
    return result


def finish(obj, name, mat, bevel=0):
    obj.name = name
    obj.data.materials.append(mat)
    if bevel:
        modifier = obj.modifiers.new("Rounded edges", "BEVEL")
        modifier.width = bevel
        modifier.segments = 3
        bpy.context.view_layer.objects.active = obj
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    for face in obj.data.polygons:
        face.use_smooth = False
    return obj


def cube(name, location, size, mat, bevel=0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=location)
    obj = bpy.context.object
    obj.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(obj, name, mat, bevel)


def cylinder(name, location, radius, depth, mat):
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=24, radius=radius, depth=depth, location=location,
        rotation=(0, math.pi / 2, 0)
    )
    obj = bpy.context.object
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(obj, name, mat, .006)


def make_bin():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    body = material("M_WheelieBin_Body", (.055, .105, .055), .77)
    lid = material("M_WheelieBin_Lid", (.035, .068, .034), .7)
    rubber = material("M_WheelieBin_Rubber", (.025, .025, .023), .9)
    metal = material("M_WheelieBin_Metal", (.16, .17, .15), .63)

    vertices = []
    for z, half_width, half_depth in ((.16, .235, .255), (.98, .305, .335)):
        vertices.extend((x * half_width, y * half_depth, z)
                        for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1)))
    faces = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4),
             (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    mesh = bpy.data.meshes.new("WheelieBinBody")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new("Body", mesh)
    bpy.context.collection.objects.link(obj)
    finish(obj, "Body", body, .018)
    cube("Rim", (0, 0, .978), (.67, .73, .045), body, .012)
    cube("Lid", (0, -.006, 1.025), (.69, .75, .052), lid, .018)
    cube("Lid grip", (0, -.36, 1.041), (.22, .04, .035), lid, .01)
    for x in (-.185, 0, .185):
        cube("Lid ridge", (x, 0, 1.055), (.025, .55, .013), body, .005)
    for x in (-.18, .18):
        cube("Front rib", (x, -.309, .67), (.028, .028, .48), body, .007)
        cube("Hinge", (x, .35, 1.015), (.09, .055, .055), lid, .01)
    cube("Rear handle", (0, .365, .84), (.42, .035, .04), lid, .012)
    cylinder("Axle", (0, .255, .115), .023, .69, metal)
    for x in (-.31, .31):
        cylinder("Wheel", (x, .255, .115), .105, .065, rubber)
        cylinder("Wheel hub", (x * 1.11, .255, .115), .03, .012, metal)

    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = bpy.data.objects["Body"]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = "SM_WheelieBin"
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return obj


def bake_texture(obj, path):
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(island_margin=.008)
    bpy.ops.object.mode_set(mode="OBJECT")
    image = bpy.data.images.new("T_WheelieBin_BaseColor", 1024, 1024)
    for mat in obj.data.materials:
        texture = mat.node_tree.nodes.new("ShaderNodeTexImage")
        texture.image = image
        mat.node_tree.nodes.active = texture
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 4
    scene.render.bake.use_pass_direct = False
    scene.render.bake.use_pass_indirect = False
    scene.render.bake.use_pass_color = True
    bpy.ops.object.bake(type="DIFFUSE")
    image.filepath_raw = path
    image.file_format = "PNG"
    image.save()
    image.pack()


def render_preview(obj, path):
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 32
    scene.render.resolution_x = 640
    scene.render.resolution_y = 640
    scene.render.resolution_percentage = 100
    scene.world.color = (.18, .18, .18)
    bpy.ops.object.light_add(type="AREA", location=(2, -3, 4))
    bpy.context.object.data.energy = 500
    bpy.context.object.data.shape = "DISK"
    bpy.context.object.data.size = 4
    bpy.ops.object.camera_add(location=(2.3, -3.2, 1.9))
    camera = bpy.context.object
    camera.rotation_euler = (Vector((0, 0, .55)) - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 1.8
    scene.camera = camera
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--blend", required=True)
    parser.add_argument("--fbx", required=True)
    parser.add_argument("--texture", required=True)
    parser.add_argument("--preview")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    for path in (args.blend, args.fbx, args.texture, args.preview):
        if path:
            os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    obj = make_bin()
    bake_texture(obj, os.path.abspath(args.texture))
    bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(args.blend))
    bpy.ops.export_scene.fbx(
        filepath=os.path.abspath(args.fbx), use_selection=True,
        object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
        add_leaf_bones=False, bake_anim=False
    )
    if args.preview:
        render_preview(obj, os.path.abspath(args.preview))
    print("WHEELIE_BIN_EXPORTED", tuple(round(v, 3) for v in obj.dimensions))


if __name__ == "__main__":
    main()
