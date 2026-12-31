import argparse
import os
import sys

import bpy


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", required=True)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    output = os.path.abspath(args.output)
    os.makedirs(output, exist_ok=True)

    obj = bpy.data.objects["AKM"]
    obj.rotation_euler = (0, 0, 0)
    for vertex in obj.data.vertices:
        vertex.co.x = -(vertex.co.x - .18)
        vertex.co.y = -vertex.co.y
        vertex.co.z += .08
    obj.data.update()
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    obj.name = "SM_AKM"

    for source, target in (
        ("Material_BaseColor.png", "T_AKM_BaseColor.png"),
        ("Material_Normal.png", "T_AKM_Normal.png"),
        ("Material_Roughness.png", "T_AKM_Roughness.png"),
        ("Material_Metallic.png", "T_AKM_Metallic.png"),
    ):
        image = bpy.data.images[source]
        if not image.packed_file:
            raise RuntimeError(f"Expected packed source texture: {source}")
        image.scale(2048, 2048)
        image.filepath_raw = os.path.join(output, target)
        image.file_format = "PNG"
        image.save()

    bpy.ops.export_scene.fbx(
        filepath=os.path.join(output, "SM_AKM.fbx"), use_selection=True,
        object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
        add_leaf_bones=False, bake_anim=False
    )
    print("AKM_EXPORTED", tuple(round(v, 3) for v in obj.dimensions))


if __name__ == "__main__":
    main()
