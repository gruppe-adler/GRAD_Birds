"""render_gm_previews.py (v2 — Polished Wildlife Studio Cards)
Renders cohesive, high-contrast 512x384 (4:3) Game Master preview cards for all
13 GRAD Birds flock modules using the real in-game 3D bird models and real
photogrammetry v3 nests in Blender 5.3 Cycles.

Fixes applied from v1 visual audit:
  - Fixed World sky gradient using TextureCoord.Generated (horizon=0.5) -> real
    Afghan cerulean-blue alpine sky fading to warm golden Bamiyan horizon mist
  - Fixed DDS V-flip on vanilla Rock Pigeon PBR maps (Mapping Scale Y=-1, Loc Y=1)
  - Perched Eagle and BeardedVulture proudly ON TOP of their massive eyrie rims
  - Grounded Crow, Magpie, and Chough feet cleanly on branch/rim with zero floating
  - Raised & warm-lit Swallow under its timber eave so blue-rust plumage & mud cup glow
  - Shaped cliff/ground ledges to drop cleanly toward horizon so alpine sky frames every bird
"""
import bpy
import bmesh
import math
import os
import struct
import sys
import zlib
import numpy as np
from mathutils import Vector, Euler, Matrix

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
OUT_TIF_DIR = os.path.join(ROOT, "UI", "Textures", "EditorPreviews", "Birds")
OUT_PNG_DIR = os.path.join(HERE, "_work", "gm_previews")
PIGEON_DDS_DIR = r"C:\Users\nomisum\.gemini\antigravity\brain\c8074f21-3577-492f-8343-8211a040a088\scratch\pigeon_ref"
os.makedirs(OUT_TIF_DIR, exist_ok=True)
os.makedirs(OUT_PNG_DIR, exist_ok=True)

MAT_SPECS = {
    "GZ_NestMat_Bark": (
        "Assets/Props/Bamiyan/Textures/Bamiyan_PoplarBark_BCR.tif",
        "Assets/Props/Bamiyan/Textures/Bamiyan_PoplarBark_NMO.tif",
        (0.76, 0.72, 0.66, 1.0), 0.95,
    ),
    "GZ_NestMat_BarkPale": (
        "Prefabs/Vegetation/Tree/GZ_Poplar/GZ_Poplar_Bark_VarB_BCR.tif",
        "Prefabs/Vegetation/Tree/GZ_Poplar/GZ_Poplar_Bark_VarB_NMO.tif",
        (0.84, 0.81, 0.75, 1.0), 0.95,
    ),
    "GZ_NestMat_TwigsDense": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_TwigsDense_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_TwigsDense_NMO.tif",
        (0.95, 0.93, 0.90, 1.0), 1.10,
    ),
    "GZ_NestMat_Twigs": (
        "Prefabs/Structures/ClayCompounds/Data/ClayLayer_Stems_BCR.tif",
        "Prefabs/Structures/ClayCompounds/Data/ClayLayer_Stems_NMO.tif",
        (0.78, 0.73, 0.65, 1.0), 0.90,
    ),
    "GZ_NestMat_GrassWoven": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_GrassWoven_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_GrassWoven_NMO.tif",
        (0.96, 0.94, 0.88, 1.0), 1.05,
    ),
    "GZ_NestMat_Grass": (
        "Prefabs/Structures/ClayCompounds/Data/ClayLayer_Rush_BCR.tif",
        "Prefabs/Structures/ClayCompounds/Data/ClayLayer_Rush_NMO.tif",
        (0.90, 0.84, 0.69, 1.0), 0.85,
    ),
    "GZ_NestMat_Wool": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_WoolFleece_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_WoolFleece_NMO.tif",
        (0.98, 0.96, 0.92, 1.0), 1.00,
    ),
    "GZ_NestMat_Scrape": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_RockyScrape_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_RockyScrape_NMO.tif",
        (0.96, 0.94, 0.90, 1.0), 1.05,
    ),
    "GZ_NestMat_Mud": (
        "Prefabs/Structures/DirtWall_01/_Layers/DirtWallLayer_Mud_BCR.tif",
        "Prefabs/Structures/DirtWall_01/_Layers/DirtWallLayer_Mud_NMO.tif",
        (0.84, 0.78, 0.68, 1.0), 1.00,
    ),
    "GZ_NestMat_Whitewash": (
        "Prefabs/Rocks/Cliffs/_Layers/CliffLayer_SandCream_BCR.tif",
        "Prefabs/Rocks/Cliffs/_Layers/CliffLayer_Sand_NMO.tif",
        (0.96, 0.95, 0.91, 1.0), 0.85,
    ),
    "GZ_NestMat_Bone": (
        "Assets/Animals/Birds/Bone/GZ_Bone_Sheep_BCR.tif",
        "Assets/Animals/Birds/Bone/GZ_Bone_Sheep_NMO.tif",
        (0.94, 0.91, 0.84, 1.0), 0.90,
    ),
    "GZ_NestMat_CavityDark": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_TwigsDense_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_TwigsDense_NMO.tif",
        (0.11, 0.09, 0.075, 1.0), 0.90,
    ),
    "GZ_SwallowNest_A": (
        "Assets/Animals/Birds/Nests/GZ_SwallowNest_A_BCR.tif",
        "Assets/Animals/Birds/Nests/GZ_SwallowNest_A_NMO.tif",
        (1.0, 1.0, 1.0, 1.0), 1.00,
    ),
}

# Note on coordinate system:
#   Camera looks from +Y (slightly -X) back toward origin (-Y).
#   Therefore, in the rendered image:
#     +X is LEFT on screen, -X is RIGHT on screen!
#     +Z is UP on screen!
#   Bird _Sit models face +Y (toward camera) when rot_z = 0;
#   rot_z = -55 turns the bird to face 3/4 LEFT on screen (looking toward +X / camera!).
SPECIES_CFG = [
    dict(
        name="Pigeon", habitat="ledge", bird_model="PigeonFly", scale=1.05,
        nest="GZ_Nest_Pigeon.fbx", nest_pos=(0.11, -0.02, 0.0), nest_rot=(0, 0, 20),
        bird_pos=(-0.08, 0.03, 0.09), bird_rot=(10, -14, -52),
        seat_mode="free",
        sky=((0.06, 0.22, 0.50), (0.48, 0.58, 0.68)), cam_yaw=-18, cam_pitch=9, zoom=1.10,
    ),
    dict(
        name="Dove", habitat="ledge", bird_model="Dove", scale=0.84,
        nest="GZ_Nest_Dove.fbx", nest_pos=(0.10, -0.02, 0.0), nest_rot=(0, 0, 35),
        bird_pos=(-0.07, 0.01, 0.0), bird_rot=(0, 0, -52),
        seat_mode="ground",
        sky=((0.06, 0.20, 0.46), (0.50, 0.58, 0.66)), cam_yaw=-18, cam_pitch=10, zoom=1.08,
    ),
    dict(
        name="Sparrow", habitat="wall", bird_model="Sparrow", scale=0.52,
        nest="GZ_Nest_Sparrow.fbx", nest_pos=(0.085, 0.0, 0.075), nest_rot=(0, 0, 0),
        bird_pos=(-0.065, 0.085, 0.0), bird_rot=(0, 0, -45),
        seat_mode="ground",
        sky=((0.08, 0.25, 0.52), (0.64, 0.62, 0.56)), cam_yaw=-18, cam_pitch=10, zoom=1.10,
    ),
    dict(
        name="Swallow", habitat="wall_eave", bird_model="Swallow", scale=0.64,
        nest="GZ_SwallowNest_A.fbx", nest_pos=(0.075, 0.0, 0.195), nest_rot=(0, 0, 0),
        bird_pos=(-0.055, 0.082, 0.062), bird_rot=(0, 0, -42),
        seat_mode="ground",
        sky=((0.10, 0.30, 0.60), (0.76, 0.68, 0.54)), cam_yaw=-18, cam_pitch=7, zoom=1.10,
        extra_fill=True,
    ),
    dict(
        name="Crow", habitat="tree", bird_model="Crow", scale=1.22,
        nest="GZ_Nest_Crow.fbx", nest_pos=(0.15, -0.03, 0.0), nest_rot=(0, 0, 15),
        bird_pos=(-0.18, 0.04, 0.032), bird_rot=(0, 0, -34),
        seat_mode="branch",
        sky=((0.12, 0.34, 0.64), (0.78, 0.72, 0.58)), cam_yaw=-16, cam_pitch=9, zoom=1.12,
    ),
    dict(
        name="Magpie", habitat="tree", bird_model="Magpie", scale=1.15,
        nest="GZ_Nest_Magpie.fbx", nest_pos=(0.21, -0.05, -0.01), nest_rot=(0, 0, -18),
        bird_pos=(-0.26, 0.08, 0.028), bird_rot=(0, 0, -28),
        seat_mode="branch",
        sky=((0.10, 0.30, 0.58), (0.72, 0.66, 0.54)), cam_yaw=-16, cam_pitch=9, zoom=1.08,
    ),
    dict(
        name="Roller", habitat="wall", bird_model="Roller", scale=1.02,
        nest="GZ_Nest_Roller.fbx", nest_pos=(0.115, 0.0, 0.12), nest_rot=(0, 0, 0),
        bird_pos=(-0.095, 0.105, 0.0), bird_rot=(0, 0, -45),
        seat_mode="ground",
        sky=((0.07, 0.22, 0.44), (0.58, 0.52, 0.44)), cam_yaw=-18, cam_pitch=11, zoom=1.10,
    ),
    dict(
        name="Kestrel", habitat="cliff", bird_model="KestrelMale", scale=1.10,
        nest="GZ_Nest_Kestrel.fbx", nest_pos=(0.12, -0.02, 0.0), nest_rot=(0, 0, 25),
        bird_pos=(-0.09, 0.02, 0.0), bird_rot=(0, 0, -48),
        seat_mode="ground",
        sky=((0.06, 0.24, 0.52), (0.58, 0.62, 0.68)), cam_yaw=-18, cam_pitch=8, zoom=1.08,
    ),
    dict(
        name="Chough", habitat="cliff", bird_model="Chough", scale=1.12,
        nest="GZ_Nest_Chough.fbx", nest_pos=(0.14, -0.03, 0.0), nest_rot=(0, 0, -15),
        bird_pos=(-0.15, 0.03, 0.0), bird_rot=(0, 0, -44),
        seat_mode="ground",
        sky=((0.14, 0.36, 0.66), (0.82, 0.74, 0.58)), cam_yaw=-18, cam_pitch=8, zoom=1.08,
    ),
    dict(
        name="Chukar", habitat="ground", bird_model="Chukar", scale=1.06,
        nest="GZ_Nest_Chukar.fbx", nest_pos=(0.16, -0.02, 0.0), nest_rot=(0, 0, 125),
        bird_pos=(-0.11, 0.03, 0.0), bird_rot=(0, 0, -46),
        seat_mode="ground",
        sky=((0.07, 0.24, 0.50), (0.64, 0.60, 0.50)), cam_yaw=-18, cam_pitch=9, zoom=1.10,
    ),
    dict(
        name="Vulture", habitat="cliff", bird_model="Vulture", scale=1.68,
        nest="GZ_Nest_Vulture.fbx", nest_pos=(0.24, -0.07, 0.0), nest_rot=(0, 0, 10),
        bird_pos=(-0.24, 0.05, 0.0), bird_rot=(0, 0, -48),
        seat_mode="ground",
        sky=((0.05, 0.20, 0.48), (0.50, 0.58, 0.66)), cam_yaw=-18, cam_pitch=8, zoom=1.10,
    ),
    dict(
        name="Eagle", habitat="cliff", bird_model="Eagle", scale=1.72,
        nest="GZ_Nest_Eagle.fbx", nest_pos=(0.08, -0.04, 0.0), nest_rot=(0, 0, 20),
        bird_pos=(-0.12, 0.08, 0.0), bird_rot=(0, 0, -40),
        seat_mode="on_nest_rim",
        sky=((0.12, 0.34, 0.64), (0.80, 0.70, 0.52)), cam_yaw=-18, cam_pitch=7, zoom=1.06,
    ),
    dict(
        name="BeardedVulture", habitat="cliff", bird_model="BeardedVulture", scale=1.74,
        nest="GZ_Nest_BeardedVulture.fbx", nest_pos=(0.12, -0.05, 0.0), nest_rot=(0, 0, -15),
        bird_pos=(-0.18, 0.10, 0.0), bird_rot=(0, 0, -44),
        seat_mode="on_nest_rim",
        sky=((0.08, 0.26, 0.54), (0.70, 0.62, 0.52)), cam_yaw=-18, cam_pitch=8, zoom=1.12,
    ),
]


def write_rgba_tiff(path, rgba_u8):
    h, w, c = rgba_u8.shape
    assert c == 4
    pixel_bytes = rgba_u8.tobytes()
    data_offset = 8
    bps_offset = data_offset + len(pixel_bytes)
    xres_offset = bps_offset + 8
    yres_offset = xres_offset + 8
    ifd_offset = yres_offset + 8
    if ifd_offset % 2:
        ifd_offset += 1
    entries = [
        (256, 4, 1, w),
        (257, 4, 1, h),
        (258, 3, 4, bps_offset),
        (259, 3, 1, 1),
        (262, 3, 1, 2),
        (273, 4, 1, data_offset),
        (277, 3, 1, 4),
        (278, 4, 1, h),
        (279, 4, 1, len(pixel_bytes)),
        (282, 5, 1, xres_offset),
        (283, 5, 1, yres_offset),
        (284, 3, 1, 1),
        (296, 3, 1, 2),
        (338, 3, 1, 2),
    ]
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(struct.pack("<2sHI", b"II", 42, ifd_offset))
        f.write(pixel_bytes)
        f.write(struct.pack("<4H", 8, 8, 8, 8))
        f.write(struct.pack("<II", 72, 1))
        f.write(struct.pack("<II", 72, 1))
        if f.tell() < ifd_offset:
            f.write(b"\x00")
        f.write(struct.pack("<H", len(entries)))
        for tag, typ, cnt, val in entries:
            f.write(struct.pack("<HHII", tag, typ, cnt, val))
        f.write(struct.pack("<I", 0))


def write_rgba_png(path, rgba_u8):
    h, w, _ = rgba_u8.shape
    raw = b"".join(b"\x00" + rgba_u8[y].tobytes() for y in range(h))
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def load_image_cached(abs_path, colorspace="sRGB"):
    key = (abs_path, colorspace)
    for img in bpy.data.images:
        if img.get("_gz_key") == str(key):
            return img
    img = bpy.data.images.load(abs_path, check_existing=False)
    img.colorspace_settings.name = colorspace
    img["_gz_key"] = str(key)
    return img


def make_pbr_mat(name, bcr_abs, nmo_abs, tint=(1.0, 1.0, 1.0, 1.0), normal_str=0.95, rough_bias=0.0, flip_v=False):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    nt.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])

    uv_vec = None
    if flip_v:
        tc = nt.nodes.new("ShaderNodeTexCoord")
        mp = nt.nodes.new("ShaderNodeMapping")
        mp.inputs["Location"].default_value = (0.0, 1.0, 0.0)
        mp.inputs["Scale"].default_value = (1.0, -1.0, 1.0)
        nt.links.new(tc.outputs["UV"], mp.inputs["Vector"])
        uv_vec = mp.outputs["Vector"]

    if bcr_abs and os.path.isfile(bcr_abs):
        tex_bcr = nt.nodes.new("ShaderNodeTexImage")
        tex_bcr.image = load_image_cached(bcr_abs, "sRGB")
        if uv_vec is not None:
            nt.links.new(uv_vec, tex_bcr.inputs["Vector"])
        col_out = tex_bcr.outputs["Color"]
        if tint[:3] != (1.0, 1.0, 1.0):
            mix = nt.nodes.new("ShaderNodeMix")
            mix.data_type = "RGBA"
            mix.blend_type = "MULTIPLY"
            mix.inputs["Factor"].default_value = 1.0
            mix.inputs[7].default_value = tint
            nt.links.new(col_out, mix.inputs[6])
            col_out = mix.outputs[2]
        nt.links.new(col_out, bsdf.inputs["Base Color"])

        if rough_bias != 0.0:
            add = nt.nodes.new("ShaderNodeMath")
            add.operation = "ADD"
            add.use_clamp = True
            add.inputs[1].default_value = rough_bias
            nt.links.new(tex_bcr.outputs["Alpha"], add.inputs[0])
            nt.links.new(add.outputs["Value"], bsdf.inputs["Roughness"])
        else:
            nt.links.new(tex_bcr.outputs["Alpha"], bsdf.inputs["Roughness"])
    else:
        bsdf.inputs["Base Color"].default_value = tint
        bsdf.inputs["Roughness"].default_value = 0.78

    if nmo_abs and os.path.isfile(nmo_abs):
        tex_nmo = nt.nodes.new("ShaderNodeTexImage")
        tex_nmo.image = load_image_cached(nmo_abs, "Non-Color")
        if uv_vec is not None:
            nt.links.new(uv_vec, tex_nmo.inputs["Vector"])
        sep = nt.nodes.new("ShaderNodeSeparateColor")
        comb = nt.nodes.new("ShaderNodeCombineColor")
        inv = nt.nodes.new("ShaderNodeMath")
        inv.operation = "SUBTRACT"
        inv.inputs[0].default_value = 1.0
        nt.links.new(tex_nmo.outputs["Color"], sep.inputs["Color"])
        nt.links.new(sep.outputs["Red"], comb.inputs["Red"])
        nt.links.new(sep.outputs["Green"], inv.inputs[1])
        nt.links.new(inv.outputs["Value"], comb.inputs["Green"])
        comb.inputs["Blue"].default_value = 1.0
        nmap = nt.nodes.new("ShaderNodeNormalMap")
        nmap.inputs["Strength"].default_value = normal_str
        nt.links.new(comb.outputs["Color"], nmap.inputs["Color"])
        nt.links.new(nmap.outputs["Normal"], bsdf.inputs["Normal"])

    bsdf.inputs["Specular IOR Level"].default_value = 0.35
    return mat


def import_lod0_fbx(fbx_path, scale=1.0, loc=(0, 0, 0), rot_deg=(0, 0, 0)):
    before = set(bpy.data.objects.keys())
    bpy.ops.import_scene.fbx(filepath=fbx_path)
    added_names = [k for k in bpy.data.objects.keys() if k not in before]
    keep_names = []
    for k in added_names:
        o = bpy.data.objects.get(k)
        if not o or o.type != "MESH":
            continue
        nm = o.name.upper()
        if any(s in nm for s in ("_LOD1", "_LOD2", "_LOD3", "_LOD4", "_LOD5", "UCX_", "UBX_", "UTM_")):
            bpy.data.objects.remove(o, do_unlink=True)
        else:
            keep_names.append(k)

    parent = bpy.data.objects.new(os.path.basename(fbx_path) + "_Root", None)
    bpy.context.scene.collection.objects.link(parent)
    keep_meshes = []
    for k in keep_names:
        o = bpy.data.objects.get(k)
        if not o:
            continue
        wm = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = wm
        for mod in list(o.modifiers):
            if mod.type == "ARMATURE":
                o.modifiers.remove(mod)
        o.parent = parent
        keep_meshes.append(o)
    for k in added_names:
        if k in keep_names:
            continue
        o = bpy.data.objects.get(k)
        if o:
            bpy.data.objects.remove(o, do_unlink=True)

    parent.scale = (scale, scale, scale)
    parent.rotation_euler = tuple(math.radians(a) for a in rot_deg)
    parent.location = loc
    bpy.context.view_layer.update()
    return parent, keep_meshes


def apply_nest_materials(meshes):
    cache = {}
    for o in meshes:
        for i, mat in enumerate(o.data.materials):
            if not mat:
                continue
            base = mat.name.split(".")[0]
            if base in MAT_SPECS:
                if base not in cache:
                    bcr_rel, nmo_rel, tint, nstr = MAT_SPECS[base]
                    cache[base] = make_pbr_mat(
                        base + "_Cycles",
                        os.path.join(ROOT, *bcr_rel.split("/")),
                        os.path.join(ROOT, *nmo_rel.split("/")),
                        tint=tint, normal_str=nstr,
                    )
                o.data.materials[i] = cache[base]


def apply_bird_material(meshes, bird_model):
    if bird_model == "PigeonFly":
        bcr = os.path.join(PIGEON_DDS_DIR, "Pigeon_Domestic_BCR.dds")
        nmo = os.path.join(PIGEON_DDS_DIR, "Pigeon_NMO.dds")
        # DDS is top-down vs TIFF/OpenGL bottom-up -> flip_v=True maps Rock Pigeon plumage cleanly!
        mat = make_pbr_mat("Pigeon_Cycles", bcr, nmo, tint=(1.0, 1.0, 1.0, 1.0), normal_str=0.85, rough_bias=0.05, flip_v=True)
    else:
        bcr = os.path.join(ROOT, "Assets", "Animals", "Birds", "Data", f"GZ_Bird_{bird_model}_Sit_Body_BCR.tif")
        nmo = os.path.join(ROOT, "Assets", "Animals", "Birds", "Data", f"GZ_Bird_{bird_model}_Sit_Body_NMO.tif")
        mat = make_pbr_mat(f"{bird_model}_Cycles", bcr, nmo, tint=(1.0, 1.0, 1.0, 1.0), normal_str=0.85, rough_bias=0.05)
    for o in meshes:
        if len(o.data.materials) == 0:
            o.data.materials.append(mat)
        else:
            for i in range(len(o.data.materials)):
                o.data.materials[i] = mat


def build_habitat_prop(habitat, scale_hint):
    objs = []
    if habitat == "ledge":
        # Sunlit Bamiyan sandstone/mud-brick building parapet ledge (drops away in back to show alpine sky!)
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, -0.02, -0.08))
        ledge = bpy.context.active_object
        ledge.scale = (1.5, 0.42, 0.16)
        bpy.ops.object.transform_apply(scale=True)
        bpy.ops.object.modifier_add(type="BEVEL")
        ledge.modifiers["Bevel"].width = 0.015
        ledge.modifiers["Bevel"].segments = 3
        mat = make_pbr_mat(
            "Habitat_Ledge",
            os.path.join(ROOT, "Prefabs/Structures/DirtWall_01/_Layers/DirtWallLayer_Mud_BCR.tif"),
            os.path.join(ROOT, "Prefabs/Structures/DirtWall_01/_Layers/DirtWallLayer_Mud_NMO.tif"),
            tint=(0.86, 0.77, 0.65, 1.0), normal_str=1.05,
        )
        ledge.data.materials.append(mat)
        objs.append(ledge)

    elif habitat in ("wall", "wall_eave"):
        # Mud-plaster village wall behind the nest + weathered wooden eave beam
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, -0.15, 0.18))
        wall = bpy.context.active_object
        wall.scale = (1.8, 0.30, 1.1)
        bpy.ops.object.transform_apply(scale=True)
        mat_wall = make_pbr_mat(
            "Habitat_Wall",
            os.path.join(ROOT, "Prefabs/Structures/DirtWall_01/_Layers/DirtWallLayer_Mud_BCR.tif"),
            os.path.join(ROOT, "Prefabs/Structures/DirtWall_01/_Layers/DirtWallLayer_Mud_NMO.tif"),
            tint=(0.88, 0.79, 0.66, 1.0), normal_str=1.05,
        )
        wall.data.materials.append(mat_wall)
        objs.append(wall)

        beam_z = -0.025 if habitat == "wall" else 0.037
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.075, beam_z))
        beam = bpy.context.active_object
        beam.scale = (1.4, 0.16, 0.05)
        bpy.ops.object.transform_apply(scale=True)
        bpy.ops.object.modifier_add(type="BEVEL")
        beam.modifiers["Bevel"].width = 0.008
        beam.modifiers["Bevel"].segments = 2
        mat_wood = make_pbr_mat(
            "Habitat_Beam",
            os.path.join(ROOT, "Assets/Props/Bamiyan/Textures/Bamiyan_PoplarBark_BCR.tif"),
            os.path.join(ROOT, "Assets/Props/Bamiyan/Textures/Bamiyan_PoplarBark_NMO.tif"),
            tint=(0.78, 0.70, 0.60, 1.0), normal_str=0.95,
        )
        beam.data.materials.append(mat_wood)
        objs.append(beam)

        if habitat == "wall_eave":
            # Overhanging roof eave beam cleanly above the swallow mud cup (doesn't clip or shadow heavily)
            bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.08, 0.245))
            eave = bpy.context.active_object
            eave.scale = (1.6, 0.18, 0.045)
            bpy.ops.object.transform_apply(scale=True)
            eave.data.materials.append(mat_wood)
            objs.append(eave)

    elif habitat == "tree":
        # Natural gnarled poplar branch fork: horizontal perch limb on right (-X) + forked nest cradle on left (+X)
        mat_bark = make_pbr_mat(
            "Habitat_Bark",
            os.path.join(ROOT, "Assets/Props/Bamiyan/Textures/Bamiyan_PoplarBark_BCR.tif"),
            os.path.join(ROOT, "Assets/Props/Bamiyan/Textures/Bamiyan_PoplarBark_NMO.tif"),
            tint=(0.76, 0.69, 0.60, 1.0), normal_str=1.1,
        )
        for loc, rot, rad, ln in [
            # Main horizontal limb spanning under both nest and bird (top at Z ≈ 0.032)
            ((0.0, 0.03, 0.0), (0, math.radians(90), math.radians(-5)), 0.032, 1.5),
            # Secondary fork arm cradling the back of the nest
            ((0.18, -0.08, 0.01), (math.radians(-14), math.radians(74), math.radians(28)), 0.028, 0.75),
            # Lower supporting bough sloping down
            ((-0.05, 0.0, -0.08), (math.radians(6), math.radians(102), math.radians(-8)), 0.042, 1.2),
        ]:
            bpy.ops.mesh.primitive_cylinder_add(vertices=20, radius=rad, depth=ln, location=loc, rotation=rot)
            br = bpy.context.active_object
            bpy.ops.object.shade_smooth()
            br.data.materials.append(mat_bark)
            objs.append(br)

    elif habitat in ("cliff", "ground"):
        # Sculpted sunlit Bamiyan sandstone/limestone cliff shelf with a clean cliff drop-off in back
        # so the rich Afghan cerulean-to-gold alpine sky frames the bird's head & silhouette!
        mesh = bpy.data.meshes.new("Habitat_Rock")
        bm = bmesh.new()
        sx = 1.15 * max(scale_hint, 1.0)
        sy = 0.58 * max(scale_hint, 1.0) if habitat == "cliff" else 0.90 * max(scale_hint, 1.0)
        bmesh.ops.create_grid(bm, x_segments=32, y_segments=20, size=1.0)
        for v in bm.verts:
            x = v.co.x * sx
            y = v.co.y * sy
            z = 0.0
            if habitat == "cliff":
                # Drop off steeply behind (-Y) and in front (+Y) to form a dramatic mountain crag ledge!
                if y < -0.22 * scale_hint:
                    z -= (-0.22 * scale_hint - y) * 0.95
                if y > 0.24 * scale_hint:
                    z -= (y - 0.24 * scale_hint) * 0.75
            else:
                # Gently rolling stony steppe hillock that drops off behind to reveal mountain sky
                if y < -0.25 * scale_hint:
                    z -= (-0.25 * scale_hint - y) * 0.35
                z += 0.028 * math.sin(x * 3.5) * math.cos(y * 3.0)
            z += 0.016 * scale_hint * (math.sin(x * 7.3 + y * 5.1) * 0.5 + math.cos(x * 13.7 - y * 9.3) * 0.5)
            # Keep contact pad level where bird & nest rest
            r2 = (x / (0.48 * scale_hint)) ** 2 + (y / (0.24 * scale_hint)) ** 2
            pad = max(0.0, 1.0 - r2)
            z *= (1.0 - 0.88 * pad * pad)
            v.co = Vector((x, y, z - 0.008))
        bm.to_mesh(mesh)
        bm.free()
        obj = bpy.data.objects.new("Habitat_Rock", mesh)
        bpy.context.scene.collection.objects.link(obj)
        uv_layer = mesh.uv_layers.new(name="UVMap")
        for poly in mesh.polygons:
            for li in poly.loop_indices:
                co = mesh.vertices[mesh.loops[li].vertex_index].co
                uv_layer.data[li].uv = (co.x * 1.4, co.y * 1.4)
        for p in mesh.polygons:
            p.use_smooth = True
        bcr_rel = (
            "Assets/Animals/Birds/Nests/Data/GZ_NestTex_RockyScrape_BCR.tif"
            if habitat == "ground"
            else "Prefabs/Rocks/Cliffs/_Layers/CliffLayer_SandCream_BCR.tif"
        )
        nmo_rel = (
            "Assets/Animals/Birds/Nests/Data/GZ_NestTex_RockyScrape_NMO.tif"
            if habitat == "ground"
            else "Prefabs/Rocks/Cliffs/_Layers/CliffLayer_Sand_NMO.tif"
        )
        tint = (0.94, 0.90, 0.82, 1.0) if habitat == "ground" else (0.76, 0.67, 0.55, 1.0)
        mat_rock = make_pbr_mat(
            "Habitat_RockMat",
            os.path.join(ROOT, *bcr_rel.split("/")),
            os.path.join(ROOT, *nmo_rel.split("/")),
            tint=tint, normal_str=1.20,
        )
        obj.data.materials.append(mat_rock)
        objs.append(obj)

    return objs


def setup_world_and_lights(sky_zenith, sky_horizon, extra_fill=False):
    scene = bpy.context.scene
    world = bpy.data.worlds.new("GM_Preview_World")
    scene.world = world
    world.use_nodes = True
    nt = world.node_tree
    nt.nodes.clear()

    out = nt.nodes.new("ShaderNodeOutputWorld")
    bg = nt.nodes.new("ShaderNodeBackground")
    bg.inputs["Strength"].default_value = 1.25

    # In Cycles World shader, TextureCoordinate.Generated returns ray direction in [-1, 1]
    # where Z = 0 is the horizon, Z > 0 is upper sky, Z < 0 is below horizon!
    # Wait: Generated on World actually returns (ray_dir.x, ray_dir.y, ray_dir.z) directly in Blender!
    # Wait — why was our v1 sky pale cream? Because camera looks slightly DOWN (-14 deg),
    # so camera background rays have Z in [-0.25, +0.05] — right below/at horizon!
    # Mapping Z from [-0.26, +0.18] puts a gorgeous warm sunlit Bamiyan valley mist at the bottom
    # transitioning smoothly into rich cerulean Afghan alpine sky across the upper 70% of the frame!
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sep = nt.nodes.new("ShaderNodeSeparateXYZ")
    mapr = nt.nodes.new("ShaderNodeMapRange")
    mapr.inputs["From Min"].default_value = -0.24
    mapr.inputs["From Max"].default_value = 0.16
    mapr.inputs["To Min"].default_value = 0.0
    mapr.inputs["To Max"].default_value = 1.0
    mapr.clamp = True

    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.inputs[6].default_value = (*sky_horizon, 1.0)
    mix.inputs[7].default_value = (*sky_zenith, 1.0)

    nt.links.new(tc.outputs["Generated"], sep.inputs["Vector"])
    nt.links.new(sep.outputs["Z"], mapr.inputs["Value"])
    nt.links.new(mapr.outputs["Result"], mix.inputs["Factor"])
    nt.links.new(mix.outputs[2], bg.inputs["Color"])
    nt.links.new(bg.outputs["Background"], out.inputs["Surface"])

    # Warm golden-hour sun key light
    sun_data = bpy.data.lights.new("KeySun", type="SUN")
    sun_data.energy = 4.0
    sun_data.color = (1.0, 0.93, 0.82)
    sun_data.angle = math.radians(2.2)
    sun = bpy.data.objects.new("KeySun", sun_data)
    sun.rotation_euler = (math.radians(66 if extra_fill else 50), math.radians(-8), math.radians(-35))
    scene.collection.objects.link(sun)

    # Crisp back-rim light separating plumage & twigs from the alpine sky
    rim_data = bpy.data.lights.new("RimLight", type="SUN")
    rim_data.energy = 1.8
    rim_data.color = (0.90, 0.96, 1.0)
    rim_data.angle = math.radians(8.0)
    rim = bpy.data.objects.new("RimLight", rim_data)
    rim.rotation_euler = (math.radians(68), math.radians(0), math.radians(146))
    scene.collection.objects.link(rim)

    if extra_fill:
        # Warm sunlit courtyard bounce fill shining softly up under the Barn Swallow's eave!
        fill_data = bpy.data.lights.new("EaveBounce", type="AREA")
        fill_data.energy = 18.0
        fill_data.size = 0.8
        fill_data.color = (1.0, 0.93, 0.82)
        fill = bpy.data.objects.new("EaveBounce", fill_data)
        fill.location = (-0.25, 0.65, -0.05)
        fill.rotation_euler = (math.radians(102), 0.0, math.radians(-20))
        scene.collection.objects.link(fill)


def compute_bounds(objects):
    mn = Vector((1e9, 1e9, 1e9))
    mx = Vector((-1e9, -1e9, -1e9))
    for o in objects:
        if o.type != "MESH":
            continue
        for c in o.bound_box:
            w = o.matrix_world @ Vector(c)
            mn.x = min(mn.x, w.x); mn.y = min(mn.y, w.y); mn.z = min(mn.z, w.z)
            mx.x = max(mx.x, w.x); mx.y = max(mx.y, w.y); mx.z = max(mx.z, w.z)
    return mn, mx


def render_species(cfg):
    name = cfg["name"]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 44
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 4
    scene.cycles.diffuse_bounces = 2
    scene.cycles.glossy_bounces = 2
    scene.cycles.transparent_max_bounces = 4
    scene.render.resolution_x = 512
    scene.render.resolution_y = 384
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.view_settings.view_transform = "AgX"
    try:
        scene.view_settings.look = "AgX - Medium High Contrast"
    except Exception:
        scene.view_settings.look = "None"
    scene.view_settings.exposure = 0.18

    setup_world_and_lights(*cfg["sky"], extra_fill=cfg.get("extra_fill", False))

    # Import Nest (LOD0)
    nest_fbx = os.path.join(ROOT, "Assets", "Animals", "Birds", "Nests", cfg["nest"])
    nest_root, nest_meshes = import_lod0_fbx(
        nest_fbx, scale=1.0, loc=cfg["nest_pos"], rot_deg=cfg["nest_rot"]
    )
    apply_nest_materials(nest_meshes)
    n_mn, n_mx = compute_bounds(nest_meshes)

    # Import Bird (LOD0)
    bm_name = cfg["bird_model"]
    if bm_name == "PigeonFly":
        bird_fbx = os.path.join(ROOT, "Assets", "Animals", "Birds", "Models", "GZ_Bird_Dove.fbx")
    else:
        bird_fbx = os.path.join(ROOT, "Assets", "Animals", "Birds", "Models", f"GZ_Bird_{bm_name}_Sit.fbx")
    bird_root, bird_meshes = import_lod0_fbx(
        bird_fbx, scale=cfg["scale"], loc=cfg["bird_pos"], rot_deg=cfg["bird_rot"]
    )
    apply_bird_material(bird_meshes, bm_name)

    # Seat bird cleanly according to seat_mode so ZERO birds bury inside nests or float!
    b_mn, b_mx = compute_bounds(bird_meshes)
    seat = cfg.get("seat_mode", "ground")
    if seat == "ground":
        dz = cfg["bird_pos"][2] - b_mn.z
        bird_root.location.z += dz
    elif seat == "branch":
        # Feet rest firmly right on top of the horizontal poplar limb (Z = 0.030)
        dz = (0.028 - b_mn.z)
        bird_root.location.z += dz
    elif seat == "on_nest_rim":
        # Eagle / Bearded Vulture perched proudly right on top of the nest rim (feet gripping upper sticks!)
        target_z = n_mx.z - 0.04
        dz = target_z - b_mn.z
        bird_root.location.z += dz
    bpy.context.view_layer.update()
    b_mn, b_mx = compute_bounds(bird_meshes)

    # Habitat plinth
    build_habitat_prop(cfg["habitat"], cfg["scale"])

    # Compute combined subject bounds (bird + nest)
    mn = Vector((min(b_mn.x, n_mn.x), min(b_mn.y, n_mn.y), min(b_mn.z, n_mn.z)))
    mx = Vector((max(b_mx.x, n_mx.x), max(b_mx.y, n_mx.y), max(b_mx.z, n_mx.z)))
    center = (mn + mx) * 0.5
    size = mx - mn
    # Push subject gently above GM card bottom title zone
    target = Vector((center.x, center.y, center.z - size.z * 0.11))
    span = max(size.x, size.y * 0.85, size.z * 1.25)

    # Camera setup (62mm wildlife telephoto -> flattering compression + clean sky separation)
    cam_data = bpy.data.cameras.new("PreviewCam")
    cam_data.lens = 62.0
    cam_data.clip_start = 0.02
    cam_data.clip_end = 100.0
    cam = bpy.data.objects.new("PreviewCam", cam_data)
    scene.collection.objects.link(cam)
    scene.camera = cam

    yaw = math.radians(cfg["cam_yaw"])
    pitch = math.radians(cfg["cam_pitch"])
    dist = span * 1.54 * cfg["zoom"]
    cam_dir = Vector((math.sin(yaw) * math.cos(pitch), math.cos(yaw) * math.cos(pitch), math.sin(pitch)))
    cam.location = target + cam_dir * dist
    look = (target - cam.location).normalized()
    cam.rotation_euler = look.to_track_quat("-Z", "Y").to_euler()

    cam_data.dof.use_dof = True
    bird_center = (b_mn + b_mx) * 0.5
    cam_data.dof.focus_distance = (bird_center - cam.location).length
    cam_data.dof.aperture_fstop = 5.6

    tmp_png = os.path.join(OUT_PNG_DIR, f"_{name}_raw.png")
    scene.render.filepath = tmp_png
    bpy.ops.render.render(write_still=True)

    img = bpy.data.images.load(tmp_png, check_existing=False)
    w, h = img.size[0], img.size[1]
    px = np.array(img.pixels[:], dtype=np.float32).reshape(h, w, 4)
    px = px[::-1].copy()

    # Subtle bottom dark gradient scrim (bottom 24% of card) for crisp white GM card title contrast
    ys = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    xs = np.linspace(-1.0, 1.0, w, dtype=np.float32)[None, :]
    scrim = np.clip((ys - 0.72) / 0.28, 0.0, 1.0) ** 1.45 * 0.54
    vign = np.clip((xs * xs * 0.40 + (ys * 2.0 - 1.0) ** 2 * 0.30 - 0.38) * 0.18, 0.0, 0.14)
    darken = 1.0 - np.clip(scrim + vign, 0.0, 0.62)
    px[:, :, :3] = np.clip(px[:, :, :3] * darken[:, :, None], 0.0, 1.0)
    px[:, :, 3] = 1.0

    rgba_u8 = (px * 255.0 + 0.5).clip(0, 255).astype(np.uint8)
    tif_path = os.path.join(OUT_TIF_DIR, f"GZ_BirdFlock_{name}.tif")
    png_path = os.path.join(OUT_PNG_DIR, f"GZ_BirdFlock_{name}.png")
    write_rgba_tiff(tif_path, rgba_u8)
    write_rgba_png(png_path, rgba_u8)
    try:
        os.remove(tmp_png)
    except OSError:
        pass
    print(f"[Preview] Rendered {name:16s} -> {tif_path}")
    return rgba_u8


def save_contact_sheet(tiles, out_path, cols=4):
    if not tiles:
        return
    h, w, _ = tiles[0].shape
    rows = (len(tiles) + cols - 1) // cols
    pad = 8
    sheet = np.full((rows * h + (rows + 1) * pad, cols * w + (cols + 1) * pad, 4), (24, 27, 32, 255), dtype=np.uint8)
    for idx, tile in enumerate(tiles):
        r, c = divmod(idx, cols)
        y0 = pad + r * (h + pad)
        x0 = pad + c * (w + pad)
        sheet[y0:y0 + h, x0:x0 + w] = tile
    write_rgba_png(out_path, sheet)
    print(f"[Preview] Saved contact sheet -> {out_path}")


def main():
    only = set(sys.argv[sys.argv.index("--") + 1:]) if "--" in sys.argv else set()
    rendered = []
    for cfg in SPECIES_CFG:
        if only and cfg["name"] not in only:
            continue
        rendered.append((cfg["name"], render_species(cfg)))

    if not only:
        save_contact_sheet([t for _, t in rendered[:7]], os.path.join(OUT_PNG_DIR, "sheet_1.png"), cols=4)
        save_contact_sheet([t for _, t in rendered[7:]], os.path.join(OUT_PNG_DIR, "sheet_2.png"), cols=3)


if __name__ == "__main__":
    main()
