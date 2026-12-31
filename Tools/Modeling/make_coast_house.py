import argparse
import math
import os
import sys

import bpy
from mathutils import Vector


def solid(name, color, roughness=.8):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = roughness
    return mat


def textured(name, path):
    mat = solid(name, (1, 1, 1))
    nodes = mat.node_tree.nodes
    uv = nodes.new("ShaderNodeUVMap")
    uv.uv_map = "SurfaceUV"
    image = nodes.new("ShaderNodeTexImage")
    image.image = bpy.data.images.load(os.path.abspath(path), check_existing=True)
    image.image.pack()
    mat.node_tree.links.new(uv.outputs["UV"], image.inputs["Vector"])
    mat.node_tree.links.new(image.outputs["Color"], nodes.get("Principled BSDF").inputs["Base Color"])
    return mat


def cube(name, center, size, mat, rotation=None):
    bpy.ops.mesh.primitive_cube_add(size=1, location=center)
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = size
    if rotation:
        obj.rotation_euler = rotation
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    obj.data.materials.append(mat)
    return obj


def gable(name, x, mat):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(
        [(x, -3, 2.85), (x, 3, 2.85), (x, 0, 4.05),
         (x + .12, -3, 2.85), (x + .12, 3, 2.85), (x + .12, 0, 4.05)],
        [], [(0, 2, 1), (3, 4, 5), (0, 1, 4, 3),
             (1, 2, 5, 4), (2, 0, 3, 5)])
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat)


def wall_y(y, openings, outside, inside):
    # Each opening is (left, right, bottom, top), in metres.
    xs = sorted({-3.5, 3.5, *(v for opening in openings for v in opening[:2])})
    zs = sorted({.15, 2.85, *(v for opening in openings for v in opening[2:])})
    for left, right in zip(xs, xs[1:]):
        for bottom, top in zip(zs, zs[1:]):
            midx, midz = (left + right) / 2, (bottom + top) / 2
            if any(a < midx < b and c < midz < d for a, b, c, d in openings):
                continue
            cube("Wall", (midx, y, midz), (right-left, .16, top-bottom), outside)
            inward = .085 if y < 0 else -.085
            cube("Interior wall", (midx, y + inward, midz),
                 (right-left, .01, top-bottom), inside)


def window_frame(x, y, bottom, top, trim):
    for xx in (x - .62, x + .62):
        cube("Window side", (xx, y, (bottom + top)/2), (.075, .23, top-bottom+.15), trim)
    for zz in (bottom, top, (bottom + top)/2):
        cube("Window rail", (x, y, zz), (1.3, .23, .065), trim)
    cube("Window mullion", (x, y, (bottom + top)/2), (.045, .23, top-bottom), trim)


def make_house(siding_path, roof_path):
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    siding = textured("Siding", siding_path)
    roof = textured("Shingles", roof_path)
    interior = solid("Interior plaster", (.58, .56, .49))
    trim = solid("Painted trim", (.75, .75, .68))
    floor = solid("Floor", (.23, .17, .12))
    foundation = solid("Concrete", (.3, .3, .28))
    appliance = solid("Appliance enamel", (.66, .67, .64), .35)
    countertop = solid("Countertop", (.27, .25, .22), .45)
    cabinet = solid("Cabinet wood", (.31, .23, .16))
    hardware = solid("Hardware", (.15, .16, .15), .3)
    cube("Foundation", (0, 0, .05), (7.12, 6.12, .2), foundation)
    cube("Floor", (0, 0, .16), (6.95, 5.95, .04), floor)
    front = [(-.6, .6, .15, 2.35), (-2.85, -1.65, 1.05, 2.15),
             (1.65, 2.85, 1.05, 2.15)]
    back = [(-2.2, -1, 1.05, 2.15), (1, 2.2, 1.05, 2.15)]
    wall_y(-3, front, siding, interior)
    wall_y(3, back, siding, interior)
    for x in (-3.5, 3.5):
        cube("End wall", (x, 0, 1.5), (.16, 5.84, 2.7), siding)
        cube("Interior end", (x + (.085 if x < 0 else -.085), 0, 1.5),
             (.01, 5.84, 2.7), interior)
    for y, openings in ((-3, front[1:]), (3, back)):
        for left, right, bottom, top in openings:
            window_frame((left + right)/2, y, bottom, top, trim)
    for x in (-.64, .64):
        cube("Door jamb", (x, -3, 1.25), (.08, .23, 2.2), trim)
    cube("Door head", (0, -3, 2.35), (1.36, .23, .09), trim)
    cube("Threshold", (0, -3.09, .18), (1.28, .38, .08), trim)
    cube("Open front door", (.65, -3.54, 1.26), (.055, 1.05, 2.1), trim)
    cube("Door handle", (.71, -3.94, 1.18), (.07, .11, .04), hardware)
    cube("Ceiling", (0, 0, 2.83), (6.85, 5.85, .08), interior)
    gable("Left gable", -3.56, siding)
    gable("Right gable", 3.44, siding)
    angle = math.atan2(1.2, 3)
    slope = math.hypot(3.35, 3.35 * 1.2 / 3)
    for sign in (-1, 1):
        cube("Roof", (0, sign * 1.675, 3.38), (7.65, slope, .13),
             roof, (sign * -angle, 0, 0))
    for x in (-3.52, 3.52):
        for y in (-3.02, 3.02):
            cube("Corner trim", (x, y, 1.5), (.14, .14, 2.7), trim)
    cube("Refrigerator", (-3.02, 2.45, 1.09), (.65, .65, 1.83), appliance)
    cube("Refrigerator freezer seam", (-2.683, 2.45, 1.56), (.008, .62, .014), hardware)
    for z, height in ((.95, .38), (1.78, .22)):
        cube("Refrigerator handle", (-2.66, 2.22, z), (.045, .045, height), hardware)
    cube("Kitchen cabinets", (-3.03, .55, .58), (.66, 2.45, .8), cabinet)
    cube("Kitchen countertop", (-3, .55, 1), (.76, 2.55, .065), countertop)
    for y in (-.27, .55, 1.37):
        cube("Cabinet door", (-2.685, y, .58), (.025, .75, .68), cabinet)
        cube("Cabinet handle", (-2.66, y + .24, .75), (.035, .12, .025), hardware)
    cube("Table top", (1.9, .4, .94), (1.4, .85, .075), cabinet)
    for x in (1.3, 2.5):
        for y in (.1, .7):
            cube("Table leg", (x, y, .55), (.08, .08, .72), cabinet)
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = bpy.context.selected_objects[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = "SM_CoastHouse"
    uv = obj.data.uv_layers.new(name="SurfaceUV")
    for face in obj.data.polygons:
        normal = face.normal
        axis = max(range(3), key=lambda i: abs(normal[i]))
        for index in face.loop_indices:
            co = obj.data.vertices[obj.data.loops[index].vertex_index].co
            uv.data[index].uv = ((co.y, co.z) if axis == 0 else
                                 (co.x, co.z) if axis == 1 else (co.x, co.y))
    return obj


def export(obj, output):
    os.makedirs(output, exist_ok=True)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    obj.data.uv_layers.new(name="BakeUV")
    obj.data.uv_layers.active = obj.data.uv_layers["BakeUV"]
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(island_margin=.003)
    bpy.ops.object.mode_set(mode="OBJECT")
    image = bpy.data.images.new("T_CoastHouse_BaseColor", 2048, 2048)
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
    image.filepath_raw = os.path.join(output, "T_CoastHouse_BaseColor.png")
    image.file_format = "PNG"
    image.save()
    image.pack()
    obj.data.uv_layers.active = obj.data.uv_layers["BakeUV"]
    obj.data.uv_layers["BakeUV"].active_render = True
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(output, "SM_CoastHouse.blend"))
    for layer in list(obj.data.uv_layers):
        if layer.name != "BakeUV":
            obj.data.uv_layers.remove(layer)
    for mat in obj.data.materials:
        nodes = mat.node_tree.nodes
        mat.node_tree.links.new(nodes.active.outputs["Color"], nodes.get("Principled BSDF").inputs["Base Color"])
    bpy.ops.export_scene.fbx(filepath=os.path.join(output, "SM_CoastHouse.fbx"),
                             use_selection=True, object_types={"MESH"},
                             axis_forward="-Y", axis_up="Z",
                             add_leaf_bones=False, bake_anim=False)
    bpy.ops.object.light_add(type="AREA", location=(0, -8, 12))
    bpy.context.object.data.energy = 3500
    bpy.context.object.data.size = 10
    bpy.ops.object.camera_add(location=(11, -14, 8))
    camera = bpy.context.object
    camera.rotation_euler = (Vector((0, 0, 1.8)) - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 13
    scene.camera = camera
    scene.world.color = (.25, .25, .25)
    scene.cycles.samples = 24
    scene.render.resolution_x = 1024
    scene.render.resolution_y = 768
    scene.render.filepath = os.path.join(output, "preview.png")
    bpy.ops.render.render(write_still=True)
    print("COAST_HOUSE_EXPORTED", tuple(round(v, 3) for v in obj.dimensions))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--siding", required=True)
    parser.add_argument("--roof", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    export(make_house(args.siding, args.roof), os.path.abspath(args.output))


if __name__ == "__main__":
    main()
