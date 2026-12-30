"""
build_all_nests.py (v2 — Photogrammetry-Grade Sculpting + Nano Banana 2K PBR)
Constructs all 12 bird nest models (LOD0-LOD3) in Blender 5.3 using:
  - 4 bespoke 2K seamless Nano Banana photogrammetry PBR texture pairs
    (WoolFleece, TwigsDense, GrassWoven, RockyScrape) + project 2K scans
  - High-resolution multi-octave fBM organic sculpted cores & fleece beds
    (ZERO smooth geometric bowls or marshmallow spheres)
  - Smoothly curved gnarled & forked 3D branches/twigs/thorns with tapered tips
  - Voronoi-bisected angular limestone rocks & sculpted 3D curved feathers
  - Genuine carved deep-shadowed recessed cavities for Sparrow, Roller, Magpie
  - Imported real sheep bones (GZ_Bone_Sheep.fbx) + sculpted ungulate ribs for Bearded Vulture

Run with:
  blender -b --factory-startup --python-exit-code 1 -P Docs/birds/generator/nests/build_all_nests.py
"""
import bpy
import bmesh
import json
import math
import os
import random
import sys
from mathutils import Vector, Matrix, Euler, noise

HERE = os.path.dirname(os.path.abspath(__file__))
ADDON = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
OUT_FBX_DIR = os.path.join(ADDON, "Assets", "Animals", "Birds", "Nests")
WORK_DIR = os.path.join(HERE, "_work")
RENDER_DIR = os.path.join(WORK_DIR, "renders_v2")
os.makedirs(OUT_FBX_DIR, exist_ok=True)
os.makedirs(WORK_DIR, exist_ok=True)
os.makedirs(RENDER_DIR, exist_ok=True)

# Material library: name -> (BCR rel, NMO rel, tint RGBA, uv_scale_m, normal_str)
MAT_SPECS = {
    "GZ_NestMat_Bark": (
        "Assets/Props/Bamiyan/Textures/Bamiyan_PoplarBark_BCR.tif",
        "Assets/Props/Bamiyan/Textures/Bamiyan_PoplarBark_NMO.tif",
        (0.76, 0.72, 0.66, 1.0), 0.30, 0.95,
    ),
    "GZ_NestMat_BarkPale": (
        "Prefabs/Vegetation/Tree/GZ_Poplar/GZ_Poplar_Bark_VarB_BCR.tif",
        "Prefabs/Vegetation/Tree/GZ_Poplar/GZ_Poplar_Bark_VarB_NMO.tif",
        (0.84, 0.81, 0.75, 1.0), 0.32, 0.95,
    ),
    "GZ_NestMat_TwigsDense": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_TwigsDense_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_TwigsDense_NMO.tif",
        (0.95, 0.93, 0.90, 1.0), 0.28, 1.10,
    ),
    "GZ_NestMat_Twigs": (
        "Prefabs/Structures/ClayCompounds/Data/ClayLayer_Stems_BCR.tif",
        "Prefabs/Structures/ClayCompounds/Data/ClayLayer_Stems_NMO.tif",
        (0.78, 0.73, 0.65, 1.0), 0.26, 0.90,
    ),
    "GZ_NestMat_GrassWoven": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_GrassWoven_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_GrassWoven_NMO.tif",
        (0.96, 0.94, 0.88, 1.0), 0.24, 1.05,
    ),
    "GZ_NestMat_Grass": (
        "Prefabs/Structures/ClayCompounds/Data/ClayLayer_Rush_BCR.tif",
        "Prefabs/Structures/ClayCompounds/Data/ClayLayer_Rush_NMO.tif",
        (0.90, 0.84, 0.69, 1.0), 0.22, 0.85,
    ),
    "GZ_NestMat_Wool": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_WoolFleece_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_WoolFleece_NMO.tif",
        (0.98, 0.96, 0.92, 1.0), 0.22, 1.00,
    ),
    "GZ_NestMat_Scrape": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_RockyScrape_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_RockyScrape_NMO.tif",
        (0.96, 0.94, 0.90, 1.0), 0.30, 1.05,
    ),
    "GZ_NestMat_Mud": (
        "Prefabs/Structures/DirtWall_01/_Layers/DirtWallLayer_Mud_BCR.tif",
        "Prefabs/Structures/DirtWall_01/_Layers/DirtWallLayer_Mud_NMO.tif",
        (0.84, 0.78, 0.68, 1.0), 0.28, 1.00,
    ),
    "GZ_NestMat_Whitewash": (
        "Prefabs/Rocks/Cliffs/_Layers/CliffLayer_SandCream_BCR.tif",
        "Prefabs/Rocks/Cliffs/_Layers/CliffLayer_Sand_NMO.tif",
        (0.96, 0.95, 0.91, 1.0), 0.28, 0.85,
    ),
    "GZ_NestMat_Bone": (
        "Assets/Animals/Birds/Bone/GZ_Bone_Sheep_BCR.tif",
        "Assets/Animals/Birds/Bone/GZ_Bone_Sheep_NMO.tif",
        (0.94, 0.91, 0.84, 1.0), 0.24, 0.90,
    ),
    "GZ_NestMat_CavityDark": (
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_TwigsDense_BCR.tif",
        "Assets/Animals/Birds/Nests/Data/GZ_NestTex_TwigsDense_NMO.tif",
        (0.11, 0.09, 0.075, 1.0), 0.26, 0.90,
    ),
}

IMG_CACHE = {}
SHEEP_BONE_CACHE = None


def load_sheep_bone_mesh():
    """Loads LOD0 geometry of Assets/Animals/Birds/Bone/GZ_Bone_Sheep.fbx once."""
    global SHEEP_BONE_CACHE
    if SHEEP_BONE_CACHE is not None:
        return SHEEP_BONE_CACHE
    fbx_path = os.path.join(ADDON, "Assets", "Animals", "Birds", "Bone", "GZ_Bone_Sheep.fbx")
    if not os.path.exists(fbx_path):
        SHEEP_BONE_CACHE = None
        return None
    before = set(bpy.data.objects.keys())
    bpy.ops.import_scene.fbx(filepath=fbx_path)
    added = [bpy.data.objects[k] for k in bpy.data.objects.keys() if k not in before and bpy.data.objects[k].type == "MESH"]
    # Pick highest-poly mesh (LOD0)
    added.sort(key=lambda o: len(o.data.polygons), reverse=True)
    src = added[0]
    me = src.data
    mw = src.matrix_world.copy()
    verts = [mw @ v.co for v in me.vertices]
    # Center and measure bone length
    ctr = sum(verts, Vector()) / max(len(verts), 1)
    verts = [v - ctr for v in verts]
    uv_layer = me.uv_layers.active
    faces = []
    face_uvs = []
    for p in me.polygons:
        faces.append(list(p.vertices))
        if uv_layer:
            face_uvs.append([tuple(uv_layer.data[li].uv) for li in p.loop_indices])
        else:
            face_uvs.append([(0.5, 0.5)] * len(p.vertices))
    for o in added:
        bpy.data.objects.remove(o, do_unlink=True)
    SHEEP_BONE_CACHE = (verts, faces, face_uvs)
    return SHEEP_BONE_CACHE


def load_image(rel_path, non_color=False):
    key = (rel_path, non_color)
    if key in IMG_CACHE and IMG_CACHE[key].name in bpy.data.images:
        return IMG_CACHE[key]
    full = os.path.join(ADDON, rel_path.replace("/", os.sep))
    img = bpy.data.images.load(full, check_existing=True)
    img.colorspace_settings.name = "Non-Color" if non_color else "sRGB"
    img.alpha_mode = "CHANNEL_PACKED"
    IMG_CACHE[key] = img
    return img


def get_material(name):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    bcr_rel, nmo_rel, tint, _, n_str = MAT_SPECS[name]
    mat = bpy.data.materials.new(name)
    nt = mat.node_tree
    nt.nodes.clear()
    lk = nt.links.new

    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.inputs["Metallic"].default_value = 0.0
    if "Specular IOR Level" in bsdf.inputs:
        bsdf.inputs["Specular IOR Level"].default_value = 0.22
    lk(bsdf.outputs["BSDF"], out.inputs["Surface"])

    tex_bcr = nt.nodes.new("ShaderNodeTexImage")
    tex_bcr.image = load_image(bcr_rel, non_color=False)

    tex_nmo = nt.nodes.new("ShaderNodeTexImage")
    tex_nmo.image = load_image(nmo_rel, non_color=True)

    mul_tint = nt.nodes.new("ShaderNodeMix")
    mul_tint.data_type = "RGBA"
    mul_tint.blend_type = "MULTIPLY"
    mul_tint.inputs[0].default_value = 1.0
    lk(tex_bcr.outputs["Color"], mul_tint.inputs[6])
    mul_tint.inputs[7].default_value = tint

    mul_ao = nt.nodes.new("ShaderNodeMix")
    mul_ao.data_type = "RGBA"
    mul_ao.blend_type = "MULTIPLY"
    mul_ao.inputs[0].default_value = 0.60
    lk(mul_tint.outputs[2], mul_ao.inputs[6])
    lk(tex_nmo.outputs["Alpha"], mul_ao.inputs[7])
    lk(mul_ao.outputs[2], bsdf.inputs["Base Color"])

    rough_map = nt.nodes.new("ShaderNodeMapRange")
    rough_map.inputs["From Min"].default_value = 0.0
    rough_map.inputs["From Max"].default_value = 1.0
    rough_map.inputs["To Min"].default_value = 0.72
    rough_map.inputs["To Max"].default_value = 0.98
    lk(tex_bcr.outputs["Alpha"], rough_map.inputs["Value"])
    lk(rough_map.outputs["Result"], bsdf.inputs["Roughness"])

    sep = nt.nodes.new("ShaderNodeSeparateColor")
    lk(tex_nmo.outputs["Color"], sep.inputs["Color"])
    inv_g = nt.nodes.new("ShaderNodeMath")
    inv_g.operation = "SUBTRACT"
    inv_g.inputs[0].default_value = 1.0
    lk(sep.outputs["Green"], inv_g.inputs[1])

    comb = nt.nodes.new("ShaderNodeCombineColor")
    lk(sep.outputs["Red"], comb.inputs["Red"])
    lk(inv_g.outputs["Value"], comb.inputs["Green"])
    comb.inputs["Blue"].default_value = 1.0

    nmap = nt.nodes.new("ShaderNodeNormalMap")
    nmap.inputs["Strength"].default_value = n_str
    lk(comb.outputs["Color"], nmap.inputs["Color"])
    lk(nmap.outputs["Normal"], bsdf.inputs["Normal"])
    return mat


def fbm3(p, octaves=4):
    val = 0.0
    amp = 0.5
    freq = 1.0
    for _ in range(octaves):
        val += amp * noise.noise(p * freq)
        freq *= 2.07
        amp *= 0.48
    return val


# ---------------------------------------------------------------------------
# Photogrammetry-Grade Organic Sculpting Builder
# ---------------------------------------------------------------------------
class NestBuilder:
    def __init__(self, seed=1):
        self.rng = random.Random(seed)
        self.bm = bmesh.new()
        self.uv_layer = self.bm.loops.layers.uv.new("UVMap")
        self.mat_names = []
        self.mat_index = {}

    def mat_idx(self, name):
        if name not in self.mat_index:
            self.mat_index[name] = len(self.mat_names)
            self.mat_names.append(name)
        return self.mat_index[name]

    def uv_scale(self, mat_name):
        return MAT_SPECS[mat_name][3]

    def add_tube(self, pts, radii, sides, mat_name, cap_ends=True, gnarl_amp=0.14):
        """Sweeps a smooth, organic bark-gnarled branch/stem with longitudinal UVs & tapered tips."""
        if len(pts) < 2:
            return
        mi = self.mat_idx(mat_name)
        sc = self.uv_scale(mat_name)
        u_off = self.rng.uniform(0.0, 1.0)
        v_off = self.rng.uniform(0.0, 1.0)

        rings = []
        cum_len = [0.0]
        for i in range(1, len(pts)):
            cum_len.append(cum_len[-1] + (pts[i] - pts[i - 1]).length)

        prev_n = None
        for i, p in enumerate(pts):
            if i == 0:
                t = (pts[1] - pts[0]).normalized()
            elif i == len(pts) - 1:
                t = (pts[-1] - pts[-2]).normalized()
            else:
                t = (pts[i + 1] - pts[i - 1]).normalized()
            if t.length < 1e-6:
                t = Vector((1, 0, 0))
            if prev_n is None:
                up = Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0))
                n1 = t.cross(up).normalized()
            else:
                n1 = prev_n - t * prev_n.dot(t)
                if n1.length < 1e-6:
                    up = Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0))
                    n1 = t.cross(up).normalized()
                else:
                    n1.normalize()
            prev_n = n1
            n2 = t.cross(n1).normalized()
            # Bark knot bump along branch length
            knot = 1.0 + 0.16 * math.sin(i * 2.3 + u_off * 12.0) * (1.0 if i not in (0, len(pts) - 1) else 0.0)
            r = radii[i] * knot
            ring = []
            for s in range(sides):
                ang = math.tau * s / sides
                wob = 1.0 + gnarl_amp * math.sin(ang * 2.0 + i * 1.9 + u_off * 6.28)
                v = self.bm.verts.new(p + (n1 * math.cos(ang) + n2 * math.sin(ang)) * (r * wob))
                ring.append(v)
            rings.append(ring)

        for i in range(len(rings) - 1):
            r0, r1 = rings[i], rings[i + 1]
            v0 = v_off + cum_len[i] / sc
            v1 = v_off + cum_len[i + 1] / sc
            circ = max(math.tau * radii[i], 0.012)
            u_span = circ / sc
            for s in range(sides):
                sn = (s + 1) % sides
                u0 = u_off + (s / sides) * u_span
                u1 = u_off + ((s + 1) / sides) * u_span
                try:
                    f = self.bm.faces.new((r0[s], r0[sn], r1[sn], r1[s]))
                    f.material_index = mi
                    f.smooth = True
                    for loop, uv in zip(f.loops, [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]):
                        loop[self.uv_layer].uv = uv
                except ValueError:
                    pass

        if cap_ends and sides >= 3:
            # Blunt diagonally-snapped deadwood fracture ends (zero sharpened pencil points!)
            t_start = (pts[0] - pts[1]).normalized()
            t_end = (pts[-1] - pts[-2]).normalized()
            for ring, tip_pos, flip, r_cap, t_dir in (
                (rings[0], pts[0] + t_start * (radii[0] * 0.22), True, radii[0], t_start),
                (rings[-1], pts[-1] + t_end * (radii[-1] * 0.25), False, radii[-1], t_end),
            ):
                # Slight diagonal break offset on ring verts + blunt jagged center
                diag = t_dir.cross(Vector((0.3, 0.7, 0.5))).normalized()
                for s_i, rv in enumerate(ring):
                    ang = math.tau * s_i / sides
                    rv.co += t_dir * (math.sin(ang) * r_cap * 0.45)
                vt = self.bm.verts.new(tip_pos + diag * (r_cap * 0.14))
                for s in range(sides):
                    sn = (s + 1) % sides
                    tri = (vt, ring[sn], ring[s]) if flip else (vt, ring[s], ring[sn])
                    a0 = math.tau * s / sides
                    a1 = math.tau * sn / sides
                    ru = max(0.03, r_cap / sc)
                    try:
                        f = self.bm.faces.new(tri)
                        f.material_index = mi
                        f.smooth = False  # crisp snapped wood fracture plane!
                        uv_tri = [
                            (u_off, v_off),
                            (u_off + math.cos(a1 if flip else a0) * ru, v_off + math.sin(a1 if flip else a0) * ru),
                            (u_off + math.cos(a0 if flip else a1) * ru, v_off + math.sin(a0 if flip else a1) * ru),
                        ]
                        for loop, uv in zip(f.loops, uv_tri):
                            loop[self.uv_layer].uv = uv
                    except ValueError:
                        pass

    def add_forked_branch(self, p0, p1, radius, mat_name, segs=6, sides=5, arch=0.02, gnarl=0.018,
                          forks=1, fork_len_frac=(0.22, 0.45), z_floor=0.003):
        """Gnarled curved branch with realistic Y-forks / lateral shoots / thorns."""
        d = p1 - p0
        L = d.length
        if L < 1e-4:
            return
        t = d / L
        up = Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0))
        s1 = t.cross(up).normalized()
        s2 = t.cross(s1).normalized()
        ph1 = self.rng.uniform(0, 6.28)
        ph2 = self.rng.uniform(0, 6.28)
        pts = []
        rads = []
        for i in range(segs + 1):
            u = i / segs
            p = p0.lerp(p1, u)
            env = math.sin(u * math.pi)
            p += Vector((0, 0, env * arch))
            p += s1 * (math.sin(u * math.pi * 1.8 + ph1) * gnarl * env)
            p += s2 * (math.cos(u * math.pi * 1.4 + ph2) * gnarl * env)
            if z_floor is not None and p.z < z_floor:
                p.z = z_floor
            pts.append(p)
            rads.append(radius * (1.15 - 0.45 * u))
        self.add_tube(pts, rads, sides, mat_name, cap_ends=(sides >= 4))

        # Add natural forked side-twigs / thorns along the branch
        for _ in range(forks):
            if segs < 3:
                break
            k = self.rng.randint(1, segs - 1)
            base_p = pts[k]
            bt = (pts[min(k + 1, segs)] - pts[max(k - 1, 0)]).normalized()
            side_ang = self.rng.uniform(0, math.tau)
            lat = (s1 * math.cos(side_ang) + s2 * math.sin(side_ang)).normalized()
            sign_f = self.rng.choice([-1.0, 1.0])
            fdir = (bt * sign_f * 0.65 + lat * 0.76 + Vector((0, 0, self.rng.uniform(-0.15, 0.28)))).normalized()
            fL = L * self.rng.uniform(*fork_len_frac)
            fp1 = base_p + fdir * fL
            if z_floor is not None and fp1.z < z_floor:
                fp1.z = z_floor + 0.005
            fpts = [
                base_p,
                base_p.lerp(fp1, 0.5) + lat * (fL * 0.08),
                fp1,
            ]
            fr = rads[k] * 0.62
            self.add_tube(fpts, [fr, fr * 0.72, fr * 0.35], max(3, sides - 1), mat_name, cap_ends=False)

    def add_woven_forked_ring(self, count, r_min, r_max, z_min, z_max, stick_len_range, rad_range,
                              mat_names, segs=6, sides=5, tilt_range=(-0.22, 0.22),
                              protrude=0.32, cone_slope=0.0, forks_prob=0.65,
                              fork_len_frac=(0.20, 0.42), curve_inward=0.08, rad_mult=1.0):
        """Weaves curved, forked 3D branches organically in layered interlocking rings."""
        for _ in range(count):
            th = self.rng.uniform(0.0, math.tau)
            u_h = self.rng.uniform(0.0, 1.0)
            z_mid = z_min + (z_max - z_min) * u_h
            r_scale = 1.0 + cone_slope * (u_h - 0.5)
            r_mid = self.rng.uniform(r_min, r_max) * max(0.35, r_scale)
            L = self.rng.uniform(*stick_len_range)
            rad = self.rng.uniform(*rad_range) * rad_mult
            tang = Vector((-math.sin(th), math.cos(th), 0.0))
            rad_v = Vector((math.cos(th), math.sin(th), 0.0))
            pitch = self.rng.uniform(*tilt_range)
            out_skew = self.rng.uniform(-protrude, protrude)
            dir_v = (tang + rad_v * out_skew + Vector((0, 0, pitch))).normalized()
            center = rad_v * r_mid + Vector((0, 0, z_mid))
            p0 = center - dir_v * (L * 0.5)
            p1 = center + dir_v * (L * 0.5)
            # Slight curvature hugging the nest perimeter
            arch = self.rng.uniform(-L * 0.05, L * 0.08)
            mat = self.rng.choice(mat_names) if isinstance(mat_names, (list, tuple)) else mat_names
            n_forks = (2 if self.rng.random() < 0.35 else 1) if self.rng.random() < forks_prob else 0
            # Build curved tangential arc if curve_inward > 0
            if curve_inward > 0 and segs >= 5:
                pts = []
                rads = []
                ph = self.rng.uniform(0, 6.28)
                for i in range(segs + 1):
                    u = i / segs
                    p = p0.lerp(p1, u)
                    env = math.sin(u * math.pi)
                    p -= rad_v * (env * L * curve_inward)
                    p.z += env * arch + math.sin(u * math.pi * 2.0 + ph) * L * 0.025 * env
                    if p.z < 0.004:
                        p.z = 0.004
                    pts.append(p)
                    rads.append(rad * (1.12 - 0.42 * u))
                self.add_tube(pts, rads, sides, mat, cap_ends=(sides >= 4))
                # Forks off the arc
                for _f in range(n_forks):
                    k = self.rng.randint(1, segs - 1)
                    bp = pts[k]
                    bt = (pts[min(k + 1, segs)] - pts[max(k - 1, 0)]).normalized()
                    fdir = (bt * self.rng.choice([-0.55, 0.55]) + rad_v * self.rng.uniform(0.35, 0.85) + Vector((0, 0, self.rng.uniform(-0.15, 0.35)))).normalized()
                    fL = L * self.rng.uniform(*fork_len_frac)
                    fp1 = bp + fdir * fL
                    if fp1.z < 0.005:
                        fp1.z = 0.005
                    fr = rads[k] * 0.60
                    self.add_tube([bp, bp.lerp(fp1, 0.5) + Vector((0, 0, fL * 0.05)), fp1],
                                  [fr, fr * 0.7, fr * 0.3], max(3, sides - 1), mat, cap_ends=False)
            else:
                self.add_forked_branch(p0, p1, rad, mat, segs=segs, sides=sides, arch=arch,
                                       gnarl=L * 0.04, forks=n_forks, fork_len_frac=fork_len_frac)

    def add_curved_grass_strand(self, center, radius_arc, z_base, arc_len_rad, mat_name,
                                thickness=0.0018, segs=6, sides=4, z_tilt=0.015, droop=0.0):
        """Organic, non-concentric criss-crossing curved grass/straw blade."""
        th0 = self.rng.uniform(0, math.tau)
        # Random eccentric offset + straight/chord mix prevents concentric bullseye circles!
        ecc_ang = self.rng.uniform(0, math.tau)
        ecc = Vector((math.cos(ecc_ang), math.sin(ecc_ang), 0.0)) * (radius_arc * self.rng.uniform(0.10, 0.35))
        chord_mix = self.rng.uniform(0.15, 0.55)
        pts = []
        rads = []
        r_var = self.rng.uniform(-0.22, 0.22)
        p_start = center + ecc + Vector((math.cos(th0 - arc_len_rad * 0.5) * radius_arc, math.sin(th0 - arc_len_rad * 0.5) * radius_arc, z_base))
        p_end = center + ecc + Vector((math.cos(th0 + arc_len_rad * 0.5) * radius_arc, math.sin(th0 + arc_len_rad * 0.5) * radius_arc, z_base + z_tilt))
        for i in range(segs + 1):
            u = i / segs
            th = th0 + arc_len_rad * (u - 0.5)
            r = radius_arc * (1.0 + r_var * (u - 0.5))
            z = z_base + z_tilt * (u - 0.5) - droop * (u * u)
            p_arc = center + ecc + Vector((math.cos(th) * r, math.sin(th) * r, z))
            p = p_arc.lerp(p_start.lerp(p_end, u), chord_mix)
            p.z = max(0.004, p.z)
            pts.append(p)
            rads.append(thickness * (1.0 - 0.42 * abs(u - 0.5)))
        self.add_tube(pts, rads, sides, mat_name, cap_ends=False, gnarl_amp=0.06)

    def add_sculpted_organic_mass(self, rx, ry, h_outer, depth_inner, segs_ang, segs_rad,
                                  mat_outer, mat_inner, disp_amp=0.02, skirt_feather=False,
                                  taper_bottom=0.60, irreg_edge=0.14, z_offset=0.0):
        """
        High-resolution 4-octave fBM sculpted organic core/mound/bed.
        Zero geometric bowl lips: organically scalloped edge & undulating displaced surface.
        When skirt_feather=True (Kestrel, Chukar), outer margin feathers smoothly to z=0.
        """
        mi_out = self.mat_idx(mat_outer)
        mi_in = self.mat_idx(mat_inner)
        sc_out = self.uv_scale(mat_outer)
        sc_in = self.uv_scale(mat_inner)
        off = Vector((self.rng.uniform(0, 60), self.rng.uniform(0, 60), self.rng.uniform(0, 60)))

        def edge_mod(th):
            p = Vector((math.cos(th) * 1.8, math.sin(th) * 1.8, 0.3)) + off
            return 1.0 + irreg_edge * fbm3(p, 3)

        if skirt_feather:
            # Ground / ledge sculpted mound: single continuous undulating surface from center -> rim -> feathered z=0 skirt
            v_ctr = self.bm.verts.new(Vector((0, 0, z_offset + max(0.004, h_outer - depth_inner))))
            rings = []
            for j in range(1, segs_rad + 1):
                t = j / segs_rad  # 0=center, ~0.55=raised rim, 1.0=feathered z=0 edge
                ring = []
                for i in range(segs_ang):
                    th = math.tau * i / segs_ang
                    em = edge_mod(th)
                    r = t * em
                    # Smooth profile: recessed center cup -> low organic mound rim -> gentle feather to z=0
                    if t < 0.58:
                        u = min(1.0, max(0.0, t / 0.58))
                        h = (h_outer - depth_inner) + depth_inner * (math.sin(u * math.pi * 0.5) ** 1.4)
                    else:
                        u = min(1.0, max(0.0, (t - 0.58) / 0.42))
                        h = h_outer * (max(0.0, 1.0 - u) ** 1.75)
                    x = math.cos(th) * rx * r
                    y = math.sin(th) * ry * r
                    # Fade micro-displacement to 0 right at outer boundary so skirt sits flush on ground!
                    fade = 1.0 - (t ** 4)
                    nval = fbm3(Vector((x, y, h)) * (5.5 / max(rx, 0.12)) + off, 4)
                    z = z_offset + max(0.0, h + nval * disp_amp * fade)
                    if j == segs_rad:
                        z = z_offset
                    ring.append(self.bm.verts.new(Vector((x, y, z))))
                rings.append(ring)

            # Center fan
            r0 = rings[0]
            for i in range(segs_ang):
                inext = (i + 1) % segs_ang
                f = self.bm.faces.new((v_ctr, r0[i], r0[inext]))
                f.material_index = mi_in
                f.smooth = True
                for loop in f.loops:
                    co = loop.vert.co
                    loop[self.uv_layer].uv = (co.x / sc_in, co.y / sc_in)

            # Radial strips
            for k in range(len(rings) - 1):
                ra, rb = rings[k], rings[k + 1]
                t_mid = (k + 1.5) / segs_rad
                mi = mi_in if t_mid < 0.54 else mi_out
                sc = sc_in if mi == mi_in else sc_out
                for i in range(segs_ang):
                    inext = (i + 1) % segs_ang
                    f = self.bm.faces.new((ra[i], rb[i], rb[inext], ra[inext]))
                    f.material_index = mi
                    f.smooth = True
                    for loop in f.loops:
                        co = loop.vert.co
                        loop[self.uv_layer].uv = (co.x / sc, co.y / sc)
            return

        # Watertight elevated organic mass (tucked inside 3D woven twigs!)
        v_bot = self.bm.verts.new(Vector((0, 0, z_offset)))
        rings = []
        ring_mats = []
        n_wall = max(3, segs_rad // 2)
        for j in range(1, n_wall + 1):
            t = j / n_wall
            rad_k = taper_bottom + (1.0 - taper_bottom) * (math.sin(t * math.pi * 0.5) ** 0.72)
            z_base = z_offset + h_outer * (t ** 0.90)
            ring = []
            for i in range(segs_ang):
                th = math.tau * i / segs_ang
                em = edge_mod(th)
                x = math.cos(th) * rx * rad_k * em
                y = math.sin(th) * ry * rad_k * em
                nvec = noise.turbulence_vector(Vector((x, y, z_base)) * (4.5 / max(rx, 0.12)) + off, 4, False)
                p = Vector((x + nvec.x * disp_amp, y + nvec.y * disp_amp, max(z_offset, z_base + nvec.z * disp_amp * 0.8)))
                ring.append(self.bm.verts.new(p))
            rings.append(ring)
            ring_mats.append(mi_out)

        # Curved sunken organic inner bed (no flat geometric rim — rolls smoothly into cup!)
        n_in = max(3, segs_rad - n_wall)
        z_cup_bot = max(z_offset + 0.01, z_offset + h_outer - depth_inner)
        for j in range(1, n_in + 1):
            t = min(1.0, j / n_in)
            rad_k = (1.0 - 0.10) * math.cos(t * math.pi * 0.46)
            z_base = z_cup_bot + (z_offset + h_outer - z_cup_bot) * (max(0.0, 1.0 - t) ** 1.35)
            ring = []
            for i in range(segs_ang):
                th = math.tau * i / segs_ang
                em = 1.0 + (edge_mod(th) - 1.0) * (1.0 - t * 0.7)
                x = math.cos(th) * rx * rad_k * em
                y = math.sin(th) * ry * rad_k * em
                nval = fbm3(Vector((x, y, z_base)) * (6.0 / max(rx, 0.12)) + off, 4)
                p = Vector((x, y, max(z_offset + 0.008, z_base + nval * disp_amp * 0.85)))
                ring.append(self.bm.verts.new(p))
            rings.append(ring)
            ring_mats.append(mi_in)

        v_top_c = self.bm.verts.new(Vector((0, 0, z_cup_bot)))

        # Bottom fan
        r0 = rings[0]
        for i in range(segs_ang):
            inext = (i + 1) % segs_ang
            f = self.bm.faces.new((v_bot, r0[inext], r0[i]))
            f.material_index = mi_out
            f.smooth = True
            for loop in f.loops:
                co = loop.vert.co
                loop[self.uv_layer].uv = (co.x / sc_out, co.y / sc_out)

        # Quad strips with true triplanar UVs on outer walls (zero vertical stretching!)
        for k in range(len(rings) - 1):
            ra, rb = rings[k], rings[k + 1]
            mi = ring_mats[k + 1]
            sc = sc_in if mi == mi_in else sc_out
            for i in range(segs_ang):
                inext = (i + 1) % segs_ang
                f = self.bm.faces.new((ra[i], ra[inext], rb[inext], rb[i]))
                f.material_index = mi
                f.smooth = True
                if mi == mi_in:
                    for loop in f.loops:
                        co = loop.vert.co
                        loop[self.uv_layer].uv = (co.x / sc, co.y / sc)
                else:
                    f.normal_update()
                    fn = f.normal
                    ax, ay, az = abs(fn.x), abs(fn.y), abs(fn.z)
                    for loop in f.loops:
                        co = loop.vert.co
                        if az >= ax and az >= ay:
                            loop[self.uv_layer].uv = (co.x / sc, co.y / sc)
                        elif ax >= ay:
                            loop[self.uv_layer].uv = (co.y / sc, co.z / sc)
                        else:
                            loop[self.uv_layer].uv = (co.x / sc, co.z / sc)

        rl = rings[-1]
        for i in range(segs_ang):
            inext = (i + 1) % segs_ang
            f = self.bm.faces.new((v_top_c, rl[i], rl[inext]))
            f.material_index = mi_in
            f.smooth = True
            for loop in f.loops:
                co = loop.vert.co
                loop[self.uv_layer].uv = (co.x / sc_in, co.y / sc_in)

    def add_sculpted_fleece_bed(self, rx, ry, z_floor, wall_h, cup_depth, segs_ang, segs_rad,
                                mat_name="GZ_NestMat_Wool", curl_amp=0.025):
        """
        Continuous high-res sculpted billowy sheep-wool fleece mattress (for Chough, Bearded Vulture, Crow).
        Zero marshmallow spheres: organic curled fleece ridges + ragged outer edge draping into the twigs!
        """
        mi = self.mat_idx(mat_name)
        sc = self.uv_scale(mat_name)
        off = Vector((self.rng.uniform(0, 80), self.rng.uniform(0, 80), self.rng.uniform(0, 80)))
        v_ctr = self.bm.verts.new(Vector((0, 0, z_floor)))
        rings = []
        for j in range(1, segs_rad + 1):
            t = j / segs_rad  # 0=cup bottom -> ~0.68=fluffy fleece rim -> 1.0=ragged drape tucking into twigs
            ring = []
            for i in range(segs_ang):
                th = math.tau * i / segs_ang
                # Irregular wispy outer silhouette (tattered fleece locks)
                lock = 1.0 + 0.22 * math.sin(th * 7.0 + off.x) * (t ** 1.5) + 0.16 * fbm3(Vector((math.cos(th) * 2.5, math.sin(th) * 2.5, t * 2.0)) + off, 3)
                r = t * lock
                x = math.cos(th) * rx * r
                y = math.sin(th) * ry * r
                # Fluffy rolled cushion profile rising around cup then draping over inner twigs
                if t < 0.72:
                    u = min(1.0, max(0.0, t / 0.72))
                    z_prof = z_floor + cup_depth * (max(0.0, math.sin(u * math.pi * 0.5)) ** 1.35)
                else:
                    u = min(1.0, max(0.0, (t - 0.72) / 0.28))
                    z_prof = z_floor + cup_depth - wall_h * 0.55 * (u ** 1.4)
                # Multi-octave billowy fleece curl displacement
                p_n = Vector((x, y, z_prof)) * (7.0 / max(rx, 0.12)) + off
                curl = fbm3(p_n, 4) * curl_amp + 0.45 * curl_amp * math.sin(th * 11.0 + t * 8.0 + off.y) * math.sin(t * math.pi)
                z = max(0.015, z_prof + curl)
                ring.append(self.bm.verts.new(Vector((x, y, z))))
            rings.append(ring)

        r0 = rings[0]
        for i in range(segs_ang):
            inext = (i + 1) % segs_ang
            f = self.bm.faces.new((v_ctr, r0[i], r0[inext]))
            f.material_index = mi
            f.smooth = True
            for loop in f.loops:
                co = loop.vert.co
                loop[self.uv_layer].uv = (co.x / sc, co.y / sc)

        for k in range(len(rings) - 1):
            ra, rb = rings[k], rings[k + 1]
            for i in range(segs_ang):
                inext = (i + 1) % segs_ang
                f = self.bm.faces.new((ra[i], rb[i], rb[inext], ra[inext]))
                f.material_index = mi
                f.smooth = True
                for loop in f.loops:
                    co = loop.vert.co
                    loop[self.uv_layer].uv = (co.x / sc, co.y / sc)

    def add_angular_rock(self, center, size, mat_name="GZ_NestMat_Scrape"):
        """Voronoi-chipped sharp-faceted limestone rock chip (authentic mountain gravel, NOT a smooth sphere)."""
        mi = self.mat_idx(mat_name)
        sc = self.uv_scale(mat_name)
        sub_bm = bmesh.new()
        bmesh.ops.create_icosphere(sub_bm, subdivisions=2, radius=1.0)
        # Flatten with 7 random fracture planes
        for _ in range(7):
            n = Vector((self.rng.uniform(-1, 1), self.rng.uniform(-1, 1), self.rng.uniform(-1, 1))).normalized()
            d = self.rng.uniform(0.50, 0.78)
            geom = list(sub_bm.verts) + list(sub_bm.edges) + list(sub_bm.faces)
            res = bmesh.ops.bisect_plane(sub_bm, geom=geom, plane_co=n * d, plane_no=n, clear_outer=True)
            cut_edges = [g for g in res["geom_cut"] if isinstance(g, bmesh.types.BMEdge)]
            if cut_edges:
                bmesh.ops.contextual_create(sub_bm, geom=cut_edges)
        sx = size * self.rng.uniform(0.85, 1.35)
        sy = size * self.rng.uniform(0.75, 1.20)
        sz = size * self.rng.uniform(0.38, 0.68)
        rot = Matrix.Rotation(self.rng.uniform(0, math.tau), 4, "Z")
        vmap = {}
        for v in sub_bm.verts:
            p = center + (rot @ Vector((v.co.x * sx, v.co.y * sy, v.co.z * sz)))
            if p.z < 0.002:
                p.z = 0.002
            vmap[v.index] = self.bm.verts.new(p)
        for sf in sub_bm.faces:
            try:
                f = self.bm.faces.new([vmap[v.index] for v in sf.verts])
                f.material_index = mi
                f.smooth = False  # crisp fractured rock facets!
                for loop in f.loops:
                    co = loop.vert.co
                    loop[self.uv_layer].uv = ((co.x + co.z * 0.5) / sc, (co.y + co.z * 0.5) / sc)
            except ValueError:
                pass
        sub_bm.free()

    def add_grass_tuft(self, base_pos, count=9, height=0.075, spread=0.032, mat_name="GZ_NestMat_Grass"):
        """Small cluster of arching dry steppe-grass blades rooted beside scrape rocks."""
        for _ in range(count):
            ang = self.rng.uniform(0, math.tau)
            h = height * self.rng.uniform(0.65, 1.35)
            sp = spread * self.rng.uniform(0.5, 1.35)
            dx, dy = math.cos(ang), math.sin(ang)
            pts = [
                base_pos + Vector((dx * 0.003, dy * 0.003, 0.0)),
                base_pos + Vector((dx * sp * 0.35, dy * sp * 0.35, h * 0.58)),
                base_pos + Vector((dx * sp * 0.78, dy * sp * 0.78, h * 0.92)),
                base_pos + Vector((dx * sp * 1.15, dy * sp * 1.15, h * 0.80)),
            ]
            r0 = self.rng.uniform(0.0012, 0.0019)
            self.add_tube(pts, [r0, r0 * 0.85, r0 * 0.55, r0 * 0.18], 3, mat_name, cap_ends=False, gnarl_amp=0.04)

    def add_sculpted_feather(self, pos, yaw, pitch, length=0.055, width=0.014, mat_name="GZ_NestMat_Wool"):
        """Delicate gently curved flat bird feather vane nestled flush in a scrape or entrance."""
        mi = self.mat_idx(mat_name)
        rot = Matrix.Rotation(yaw, 4, "Z") @ Matrix.Rotation(pitch, 4, "Y")
        segs = 6
        rows = []
        u0 = self.rng.uniform(0.1, 0.7)
        v0 = self.rng.uniform(0.1, 0.7)
        for i in range(segs + 1):
            u = i / segs
            x = (u - 0.5) * length
            w = width * (math.sin(u * math.pi) ** 0.85) * (0.25 + 0.75 * (1.0 - 0.4 * u))
            arch = math.sin(u * math.pi) * length * 0.04
            p_l = pos + (rot @ Vector((x, -w * 0.5, arch)))
            p_m = pos + (rot @ Vector((x, 0.0, arch + width * 0.03)))
            p_r = pos + (rot @ Vector((x, w * 0.5, arch)))
            rows.append((self.bm.verts.new(p_l), self.bm.verts.new(p_m), self.bm.verts.new(p_r)))
        for i in range(segs):
            a, b = rows[i], rows[i + 1]
            for j in (0, 1):
                try:
                    f = self.bm.faces.new((a[j], a[j + 1], b[j + 1], b[j]))
                    f.material_index = mi
                    f.smooth = True
                    for loop in f.loops:
                        loop[self.uv_layer].uv = (u0 + (i / segs) * 0.16, v0 + j * 0.07)
                except ValueError:
                    pass

    def add_curved_rib(self, pos, yaw, pitch, roll, length=0.30, mat_name="GZ_NestMat_Bone"):
        """Sculpts a weathered arched ungulate rib bone for the Bearded Vulture's eyrie."""
        rot = Matrix.Rotation(yaw, 4, "Z") @ Matrix.Rotation(pitch, 4, "Y") @ Matrix.Rotation(roll, 4, "X")
        segs = 8
        pts = []
        rads = []
        for i in range(segs + 1):
            u = i / segs
            ang = (u - 0.5) * 1.65
            x = math.sin(ang) * length * 0.58
            y = (1.0 - math.cos(ang)) * length * 0.36
            z = math.sin(u * math.pi) * length * 0.04
            pts.append(pos + (rot @ Vector((x, y, z))))
            # Thicker vertebral head at one end, flattened rib shaft
            rads.append(length * (0.046 if i == 0 else (0.028 + 0.008 * math.sin(u * math.pi))))
        self.add_tube(pts, rads, 6, mat_name, cap_ends=True, gnarl_amp=0.18)

    def add_imported_sheep_bone(self, pos, euler_xyz, scale=1.0, mat_name="GZ_NestMat_Bone"):
        """Stamps the real sculpted GZ_Bone_Sheep.fbx mesh into this nest."""
        data = load_sheep_bone_mesh()
        if data is None:
            self.add_curved_rib(pos, euler_xyz[2], euler_xyz[1], euler_xyz[0], length=0.28 * scale, mat_name=mat_name)
            return
        verts, faces, face_uvs = data
        mi = self.mat_idx(mat_name)
        rot = Euler(euler_xyz, "XYZ").to_matrix().to_4x4()
        vmap = [self.bm.verts.new(pos + (rot @ (v * scale))) for v in verts]
        for fv, fuv in zip(faces, face_uvs):
            try:
                f = self.bm.faces.new([vmap[i] for i in fv])
                f.material_index = mi
                f.smooth = True
                for loop, uv in zip(f.loops, fuv):
                    loop[self.uv_layer].uv = uv
            except ValueError:
                pass

    def add_carved_cavity_boss(self, rx, ry, rz, center, hole_rx, hole_rz, hole_depth,
                               segs_ang, segs_ring, mat_outer, mat_cavity="GZ_NestMat_CavityDark",
                               strata=False, disp_amp=0.014, wall_y=0.0):
        """
        High-resolution sculpted wall/bank mound or grass dome with a genuinely carved deep
        shadowed entrance cavity facing +Y (wall at y=wall_y).
        """
        mi_out = self.mat_idx(mat_outer)
        mi_cav = self.mat_idx(mat_cavity)
        sc = self.uv_scale(mat_outer)
        off = Vector((self.rng.uniform(0, 60), self.rng.uniform(0, 60), self.rng.uniform(0, 60)))

        # Build concentric polar rings starting at back wall -> dome bulge -> entrance lip -> deep tunnel interior
        # Profile tuples: (r_frac_x, r_frac_z, y_local, is_cavity)
        prof = [
            (1.00, 1.00, 0.000, False),
            (0.96, 0.96, ry * 0.34, False),
            (0.84, 0.84, ry * 0.72, False),
            (0.64, 0.64, ry * 0.95, False),
            (hole_rx / rx * 1.18, hole_rz / rz * 1.18, ry * 1.00, False),
            (hole_rx / rx * 0.95, hole_rz / rz * 0.95, ry * 0.82, True),
            (hole_rx / rx * 0.86, hole_rz / rz * 0.86, max(0.012, ry - hole_depth * 0.65), True),
            (hole_rx / rx * 0.78, hole_rz / rz * 0.78, max(0.008, ry - hole_depth), True),
        ]
        if segs_ring <= 4:
            prof = [prof[0], prof[2], prof[4], prof[7]]

        rings = []
        ring_cav = []
        for idx_p, (fx, fz, y_loc, is_cav) in enumerate(prof):
            ring = []
            for i in range(segs_ang):
                th = math.tau * i / segs_ang
                # Slightly asymmetric natural mound/pocket
                em = 1.0 + 0.14 * fbm3(Vector((math.cos(th) * 2.0, math.sin(th) * 2.0, idx_p * 0.5)) + off, 3)
                # Widen lower sill gently when eroded clay strata is on
                if strata and math.sin(th) < -0.2 and not is_cav and idx_p in (1, 2, 3):
                    em *= 1.14
                px = center.x + math.cos(th) * rx * fx * (em if not is_cav else 1.0)
                pz = center.z + math.sin(th) * rz * fz * (em if not is_cav else 1.0)
                py = wall_y + y_loc
                if idx_p > 0 and not is_cav:
                    n = fbm3(Vector((px, py, pz)) * 18.0 + off, 4)
                    # Horizontal geological strata ridges for Roller clay bank!
                    st = (math.sin(pz * 140.0 + n * 2.2) * 0.0045) if strata else 0.0
                    py = max(wall_y + 0.003, py + n * disp_amp + st)
                    px += n * disp_amp * 0.5
                    pz += n * disp_amp * 0.4
                ring.append(self.bm.verts.new(Vector((px, py, pz))))
            rings.append(ring)
            ring_cav.append(is_cav)

        v_back = self.bm.verts.new(Vector((center.x, wall_y + max(0.006, ry - hole_depth - 0.006), center.z)))

        for k in range(len(rings) - 1):
            ra, rb = rings[k], rings[k + 1]
            mi = mi_cav if ring_cav[k + 1] else mi_out
            for i in range(segs_ang):
                inext = (i + 1) % segs_ang
                f = self.bm.faces.new((ra[i], ra[inext], rb[inext], rb[i]))
                f.material_index = mi
                f.smooth = True
                # True triplanar UV projection per face normal -> zero flank stretching!
                f.normal_update()
                fn = f.normal
                ax, ay, az = abs(fn.x), abs(fn.y), abs(fn.z)
                for loop in f.loops:
                    co = loop.vert.co
                    if ay >= ax and ay >= az:
                        loop[self.uv_layer].uv = (co.x / sc, co.z / sc)
                    elif ax >= az:
                        loop[self.uv_layer].uv = (co.y / sc, co.z / sc)
                    else:
                        loop[self.uv_layer].uv = (co.x / sc, co.y / sc)

        rl = rings[-1]
        for i in range(segs_ang):
            inext = (i + 1) % segs_ang
            f = self.bm.faces.new((v_back, rl[i], rl[inext]))
            f.material_index = mi_cav
            f.smooth = True
            for loop in f.loops:
                co = loop.vert.co
                loop[self.uv_layer].uv = (co.x / sc, co.z / sc)

    def to_object(self, name):
        bmesh.ops.recalc_face_normals(self.bm, faces=self.bm.faces)
        mesh = bpy.data.meshes.new(name)
        self.bm.to_mesh(mesh)
        self.bm.free()
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        for mname in self.mat_names:
            obj.data.materials.append(get_material(mname))
        return obj


# ---------------------------------------------------------------------------
# 12 Photogrammetry-Quality Species Nest Sculptors (LOD 0..3)
# ---------------------------------------------------------------------------
def build_pigeon(lod):
    """Feral Pigeon: loose haphazard twig/straw platform with subtle tucked guano flakes (28 x 28 x 8 cm)."""
    b = NestBuilder(seed=201)
    k = [1.0, 0.42, 0.18, 0.0][lod]
    sa = [36, 18, 10, 6][lod]
    sr = [10, 6, 4, 2][lod]
    # Full-footprint silhouette match on LOD3 (zero shrinkage pop at LOD2 -> LOD3!)
    rx_c = 0.132 if lod == 3 else 0.098
    ry_c = 0.128 if lod == 3 else 0.094
    h_c = 0.058 if lod == 3 else 0.024
    b.add_sculpted_organic_mass(rx_c, ry_c, h_c, h_c * 0.55, sa, sr,
                                "GZ_NestMat_TwigsDense", "GZ_NestMat_TwigsDense",
                                disp_amp=0.009, skirt_feather=(lod < 3), irreg_edge=0.22)
    # Subtle dried guano flakes tucked right among the lower rim twigs (no white paper doily!)
    if lod <= 1:
        for _ in range([7, 3][lod]):
            th = b.rng.uniform(0, math.tau)
            r = b.rng.uniform(0.065, 0.115)
            b.add_angular_rock(Vector((math.cos(th) * r, math.sin(th) * r, 0.007)),
                               b.rng.uniform(0.012, 0.022), "GZ_NestMat_Whitewash")
    if k > 0:
        b.add_woven_forked_ring(int(96 * k), 0.042, 0.135, 0.010, 0.072,
                                (0.12, 0.23), (0.0020, 0.0040),
                                ["GZ_NestMat_Twigs", "GZ_NestMat_BarkPale", "GZ_NestMat_Bark"],
                                segs=6 if lod == 0 else 3, sides=5 if lod == 0 else 3,
                                tilt_range=(-0.18, 0.18), protrude=0.42, forks_prob=0.55)
        for _ in range(int(40 * k)):
            b.add_curved_grass_strand(Vector((0, 0, 0)), b.rng.uniform(0.03, 0.095),
                                      b.rng.uniform(0.022, 0.056), b.rng.uniform(0.7, 1.5),
                                      "GZ_NestMat_Grass", thickness=0.0014, segs=5 if lod == 0 else 3)
    if lod <= 1:
        for _ in range([3, 1][lod]):
            th = b.rng.uniform(0, math.tau)
            r = b.rng.uniform(0.02, 0.065)
            b.add_sculpted_feather(Vector((math.cos(th) * r, math.sin(th) * r, 0.026)),
                                   b.rng.uniform(0, math.tau), b.rng.uniform(-0.08, 0.08), 0.038, 0.010)
    return b


def build_dove(lod):
    """Laughing Dove: airy, sparse, delicate flat saucer of fine twigs & rootlets (21 x 21 x 5.5 cm)."""
    b = NestBuilder(seed=202)
    k = [1.0, 0.45, 0.20, 0.0][lod]
    sa = [28, 16, 10, 6][lod]
    sr = [8, 5, 3, 2][lod]
    # Full-footprint silhouette match on LOD3 (zero shrinkage pop)
    rx_c = 0.100 if lod == 3 else 0.072
    ry_c = 0.098 if lod == 3 else 0.070
    h_c = 0.042 if lod == 3 else 0.016
    b.add_sculpted_organic_mass(rx_c, ry_c, h_c, h_c * 0.52, sa, sr,
                                "GZ_NestMat_TwigsDense", "GZ_NestMat_GrassWoven",
                                disp_amp=0.006, skirt_feather=(lod < 3), irreg_edge=0.20)
    if k > 0:
        b.add_woven_forked_ring(int(82 * k), 0.032, 0.102, 0.006, 0.050,
                                (0.09, 0.17), (0.0013, 0.0026),
                                ["GZ_NestMat_Twigs", "GZ_NestMat_BarkPale"],
                                segs=6 if lod == 0 else 3, sides=4 if lod == 0 else 3,
                                tilt_range=(-0.15, 0.15), protrude=0.40, forks_prob=0.60, curve_inward=0.10)
        for _ in range(int(34 * k)):
            b.add_curved_grass_strand(Vector((0, 0, 0)), b.rng.uniform(0.025, 0.072),
                                      b.rng.uniform(0.016, 0.042), b.rng.uniform(0.9, 1.8),
                                      "GZ_NestMat_Grass", thickness=0.0011, segs=5 if lod == 0 else 3)
    return b


def build_sparrow(lod):
    """Tree Sparrow: tangentially woven globular golden straw ball under eave with dark recessed side hole & feathers (18 x 17 x 15 cm)."""
    b = NestBuilder(seed=203)
    k = [1.0, 0.42, 0.18, 0.0][lod]
    sa = [36, 20, 12, 8][lod]
    sr = [8, 6, 4, 3][lod]
    ctr = Vector((0.0, 0.0, -0.052))
    # Sculpted woven grass dome with genuine deep dark carved circular entrance facing +Y
    b.add_carved_cavity_boss(0.088, 0.145, 0.076, ctr, hole_rx=0.028, hole_rz=0.026,
                             hole_depth=0.085, segs_ang=sa, segs_ring=sr,
                             mat_outer="GZ_NestMat_GrassWoven", mat_cavity="GZ_NestMat_CavityDark",
                             strata=False, disp_amp=0.013, wall_y=0.0)
    # Dense TANGENTIAL weave of curving golden straw & grass stalks framing (never crossing!) the dark entrance
    if k > 0:
        ball_c = Vector((0.0, 0.068, -0.052))
        hole_dir = Vector((0.0, 1.0, 0.0))
        for _ in range(int(260 * k)):
            th = b.rng.uniform(-math.pi * 0.48, math.pi * 0.48)
            ph = b.rng.uniform(-1.18, 1.18)
            n = Vector((math.sin(th) * math.cos(ph), math.cos(th) * math.cos(ph), math.sin(ph))).normalized()
            if n.dot(hole_dir) > 0.84:
                continue
            ref_v = Vector((0, 0, 1)) if abs(n.z) < 0.85 else Vector((1, 0, 0))
            t1 = n.cross(ref_v).normalized()
            t2 = n.cross(t1).normalized()
            aw = b.rng.uniform(0, math.tau)
            tang = (t1 * math.cos(aw) + t2 * math.sin(aw)).normalized()
            L = b.rng.uniform(0.055, 0.115)
            pts = []
            rads = []
            segs = 6 if lod == 0 else 3
            r_surf = b.rng.uniform(0.076, 0.095)
            rad_s = b.rng.uniform(0.0009, 0.0017)
            droop = b.rng.uniform(0.0, 0.028) if b.rng.random() < 0.28 else 0.0
            blocked = False
            for i in range(segs + 1):
                u = (i / segs) - 0.5
                a_arc = u * (L / r_surf)
                dp = (n * math.cos(a_arc) + tang * math.sin(a_arc)).normalized()
                p = ball_c + Vector((dp.x * r_surf, dp.y * r_surf * 0.96, dp.z * r_surf * 0.88))
                p.z -= droop * ((i / segs) ** 2)
                if p.y < 0.003:
                    p.y = 0.003
                # Keep the open dark entrance tunnel 100% clear of clipping straw
                if p.y > 0.105 and math.hypot(p.x, p.z + 0.052) < 0.030:
                    blocked = True
                    break
                pts.append(p)
                rads.append(rad_s * (1.0 - 0.3 * abs(u)))
            if blocked:
                continue
            mat_s = "GZ_NestMat_Grass" if b.rng.random() < 0.85 else "GZ_NestMat_Twigs"
            b.add_tube(pts, rads, 4 if lod == 0 else 3, mat_s, cap_ends=False, gnarl_amp=0.06)
        # Soft hand-woven straw rim framing directly around the dark entrance lip (never crossing the hole!)
        for i_r in range(int(26 * k)):
            a0 = math.tau * i_r / max(1, int(26 * k)) + b.rng.uniform(-0.2, 0.2)
            a_span = b.rng.uniform(0.55, 1.15)
            r_lip = b.rng.uniform(0.031, 0.040)
            y_lip = b.rng.uniform(0.132, 0.146)
            pts_r = []
            for s in range(5):
                u = s / 4.0
                aa = a0 + a_span * (u - 0.5)
                pts_r.append(Vector((math.cos(aa) * r_lip, y_lip - abs(u - 0.5) * 0.012, -0.052 + math.sin(aa) * r_lip * 0.94)))
            b.add_tube(pts_r, [0.0012, 0.0015, 0.0015, 0.0013, 0.0009], 3, "GZ_NestMat_Grass", cap_ends=False, gnarl_amp=0.05)
    # Soft pale feathers tucked right inside the dark entrance lip!
    if lod <= 1:
        for dx, dz, yaw in ((-0.012, -0.074, 0.4), (0.008, -0.075, -0.5), (0.002, -0.072, 0.1), (-0.016, -0.068, 0.9), (0.016, -0.067, -0.8)):
            b.add_sculpted_feather(Vector((dx, 0.125, dz)), yaw + math.pi * 0.5, 0.25, 0.032, 0.009)
    return b


def build_crow(lod):
    """Carrion Crow: wild tangled forked stick basket around sunken woven grass/mud/wool cup (44 x 44 x 25 cm)."""
    b = NestBuilder(seed=204)
    k = [1.0, 0.42, 0.18, 0.0][lod]
    sa = [40, 20, 12, 6][lod]
    sr = [12, 7, 4, 2][lod]
    # Full-footprint silhouette match on LOD3 (zero shrinkage pop at LOD2 -> LOD3)
    rx_c = 0.210 if lod == 3 else 0.155
    ry_c = 0.205 if lod == 3 else 0.150
    h_c = 0.230 if lod == 3 else 0.195
    sa = [40, 20, 12, 10][lod]
    sr = [12, 7, 4, 4][lod]
    b.add_sculpted_organic_mass(rx_c, ry_c, h_c, 0.105, sa, sr,
                                "GZ_NestMat_TwigsDense", "GZ_NestMat_GrassWoven",
                                disp_amp=0.016, taper_bottom=0.52, irreg_edge=0.14)
    # Subtle soft sculpted wool/hair lining wisps inside the sunken cup
    if lod <= 2:
        b.add_sculpted_fleece_bed(0.108, 0.104, 0.100, 0.045, 0.052, [32, 16, 10][lod], [8, 5, 3][lod],
                                  "GZ_NestMat_Wool", curl_amp=0.012)
    # Dense interlocking forked weathered branches wrapping ALL the way over & past the rim
    if k > 0:
        b.add_woven_forked_ring(int(120 * k), 0.125, 0.215, 0.015, 0.235,
                                (0.20, 0.38), (0.0040, 0.0080),
                                ["GZ_NestMat_Bark", "GZ_NestMat_BarkPale", "GZ_NestMat_Twigs"],
                                segs=6 if lod == 0 else 3, sides=5 if lod == 0 else 3,
                                tilt_range=(-0.26, 0.26), protrude=0.38, cone_slope=0.34, forks_prob=0.72)
        b.add_woven_forked_ring(int(75 * k), 0.110, 0.175, 0.165, 0.245,
                                (0.14, 0.26), (0.0024, 0.0046),
                                ["GZ_NestMat_Twigs", "GZ_NestMat_BarkPale"],
                                segs=5 if lod == 0 else 3, sides=4 if lod == 0 else 3,
                                tilt_range=(-0.18, 0.18), protrude=0.30, forks_prob=0.65, curve_inward=0.11)
        for _ in range(int(45 * k)):
            b.add_curved_grass_strand(Vector((0, 0, 0)), b.rng.uniform(0.065, 0.125),
                                      b.rng.uniform(0.115, 0.195), b.rng.uniform(0.8, 1.8),
                                      "GZ_NestMat_Grass", thickness=0.0018, segs=6 if lod == 0 else 3)
    return b


def build_magpie(lod):
    """Eurasian Magpie: iconic thorny forked-twig spherical dome fortress with dark circular side entry (58 x 58 x 52 cm)."""
    b = NestBuilder(seed=205)
    k = [1.0, 0.52, 0.30, 0.0][lod]
    rm = [1.0, 1.32, 1.65, 1.0][lod]
    sa = [36, 18, 12, 10][lod]
    sr = [10, 6, 4, 4][lod]
    if lod == 3:
        # Closed lumpy thorny ovoid dome matching LOD0 full silhouette (~180 tris, zero bowl shape!)
        res = bmesh.ops.create_icosphere(b.bm, subdivisions=2, radius=1.0)
        mi_tw = b.mat_idx("GZ_NestMat_TwigsDense")
        sc = b.uv_scale("GZ_NestMat_TwigsDense")
        off = Vector((5.1, 8.3, 2.7))
        for v in res["verts"]:
            q = v.co.copy()
            w = 1.0 + 0.16 * fbm3(q * 2.4 + off, 3)
            p = Vector((q.x * 0.275 * w, q.y * 0.275 * w, max(0.0, 0.26 + q.z * 0.255 * w)))
            v.co = p
        for f in b.bm.faces:
            f.material_index = mi_tw
            f.smooth = True
            f.normal_update()
            fn = f.normal
            ax, ay, az = abs(fn.x), abs(fn.y), abs(fn.z)
            for loop in f.loops:
                co = loop.vert.co
                if az >= ax and az >= ay:
                    loop[b.uv_layer].uv = (co.x / sc, co.y / sc)
                elif ax >= ay:
                    loop[b.uv_layer].uv = (co.y / sc, co.z / sc)
                else:
                    loop[b.uv_layer].uv = (co.x / sc, co.z / sc)
        return b
    # Deep mud-and-twig lower inner cup + dark shadowed inner chamber behind the side entry
    b.add_sculpted_organic_mass(0.185, 0.180, 0.23, 0.105, sa, sr,
                                "GZ_NestMat_TwigsDense", "GZ_NestMat_CavityDark",
                                disp_amp=0.018, taper_bottom=0.52, irreg_edge=0.14)
    if lod <= 2:
        # Dark recessed interior shadow dome inside the thorny canopy (so the side hole reads deep & black!)
        res = bmesh.ops.create_icosphere(b.bm, subdivisions=2 if lod == 0 else 1, radius=1.0)
        mi_cav = b.mat_idx("GZ_NestMat_CavityDark")
        vset = set(res["verts"])
        for v in res["verts"]:
            co = v.co.copy()
            if co.y > 0.55 and abs(co.x) < 0.48 and abs(co.z) < 0.45:
                co.y *= 0.25
            v.co = Vector((co.x * 0.14, co.y * 0.14 - 0.02, 0.28 + co.z * 0.13))
        for f in b.bm.faces:
            if all(v in vset for v in f.verts):
                f.material_index = mi_cav
                f.smooth = True
                for loop in f.loops:
                    loop[b.uv_layer].uv = (0.5, 0.5)
    # Dense lower basket + upper spherical thorny forked lattice with clear side entrance hole at +Y, z~0.30
    if k > 0:
        b.add_woven_forked_ring(int(110 * k), 0.155, 0.265, 0.02, 0.27,
                                (0.22, 0.44), (0.0042, 0.0082),
                                ["GZ_NestMat_Bark", "GZ_NestMat_Twigs", "GZ_NestMat_BarkPale"],
                                segs=6 if lod == 0 else 3, sides=5 if lod == 0 else 3,
                                tilt_range=(-0.28, 0.28), protrude=0.36, cone_slope=0.28,
                                forks_prob=0.80, fork_len_frac=(0.16, 0.34), rad_mult=rm)
        dome_c = Vector((0.0, 0.0, 0.27))
        entry_dir = Vector((0.0, 1.0, 0.12)).normalized()
        for _ in range(int(160 * k)):
            th = b.rng.uniform(0, math.tau)
            ph = b.rng.uniform(-0.35, 1.38)
            n = Vector((math.cos(th) * math.cos(ph), math.sin(th) * math.cos(ph), math.sin(ph))).normalized()
            if n.dot(entry_dir) > 0.85:
                continue
            ref_v = Vector((0, 0, 1)) if abs(n.z) < 0.85 else Vector((1, 0, 0))
            t1 = n.cross(ref_v).normalized()
            t2 = n.cross(t1).normalized()
            aw = b.rng.uniform(0, math.tau)
            tang = (t1 * math.cos(aw) + t2 * math.sin(aw)).normalized()
            r_dom = b.rng.uniform(0.20, 0.275)
            L = b.rng.uniform(0.20, 0.38)
            segs = 6 if lod == 0 else 3
            pts = []
            rads = []
            rad_t = b.rng.uniform(0.0032, 0.0068) * rm
            for i in range(segs + 1):
                u = (i / segs) - 0.5
                a_arc = u * (L / r_dom)
                dp = (n * math.cos(a_arc) + tang * math.sin(a_arc)).normalized()
                p = dome_c + Vector((dp.x * r_dom, dp.y * r_dom, dp.z * r_dom * 0.94))
                if p.z < 0.04:
                    p.z = 0.04
                pts.append(p)
                rads.append(rad_t * (1.1 - 0.4 * abs(u)))
            mat_m = b.rng.choice(["GZ_NestMat_Bark", "GZ_NestMat_Twigs", "GZ_NestMat_BarkPale"])
            b.add_tube(pts, rads, 4 if lod == 0 else 3, mat_m, cap_ends=False)
            if lod == 0 and b.rng.random() < 0.72:
                idx_s = b.rng.randint(1, segs - 1)
                bp = pts[idx_s]
                sdir = (n * 0.7 + tang * b.rng.choice([-0.5, 0.5]) + Vector((0, 0, b.rng.uniform(-0.2, 0.4)))).normalized()
                sL = b.rng.uniform(0.035, 0.095)
                b.add_tube([bp, bp + sdir * sL], [rad_t * 0.65, rad_t * 0.22], 3, mat_m, cap_ends=False)
    return b


def build_roller(lod):
    """European Roller: eroded stratified arid clay-bank burrow cavity with worn perch sill & bark chips (26 x 24 x 20 cm)."""
    b = NestBuilder(seed=206)
    k = [1.0, 0.45, 0.20, 0.0][lod]
    sa = [40, 20, 12, 8][lod]
    sr = [8, 6, 4, 3][lod]
    # Eroded horizontally stratified arid clay-loess bank boss with broken organic edges & deep burrow tunnel
    b.add_carved_cavity_boss(0.132, 0.098, 0.108, Vector((0.0, 0.0, -0.025)),
                             hole_rx=0.044, hole_rz=0.038, hole_depth=0.090,
                             segs_ang=sa, segs_ring=sr,
                             mat_outer="GZ_NestMat_Mud", mat_cavity="GZ_NestMat_CavityDark",
                             strata=True, disp_amp=0.021, wall_y=0.0)
    # Embedded angular limestone grit chips & scattered dry bark/twig debris on the worn lower sill
    if k > 0:
        for _ in range(int(12 * k)):
            th = b.rng.uniform(0, math.tau)
            r = b.rng.uniform(0.055, 0.112)
            p = Vector((math.cos(th) * r, b.rng.uniform(0.035, 0.082), math.sin(th) * r * 0.85 - 0.025))
            b.add_angular_rock(p, b.rng.uniform(0.008, 0.018), "GZ_NestMat_Scrape")
        for _ in range(int(18 * k)):
            x = b.rng.uniform(-0.055, 0.055)
            y = b.rng.uniform(0.040, 0.092)
            z = -0.082 + b.rng.uniform(-0.008, 0.008)
            ang = b.rng.uniform(0, math.tau)
            L = b.rng.uniform(0.025, 0.062)
            p0 = Vector((x, y, z))
            p1 = p0 + Vector((math.cos(ang) * L, math.sin(ang) * L * 0.25, b.rng.uniform(-0.004, 0.004)))
            b.add_forked_branch(p0, p1, b.rng.uniform(0.0018, 0.0038), "GZ_NestMat_Bark",
                                segs=3, sides=4 if lod == 0 else 3, arch=0.003, gnarl=0.003, forks=0, z_floor=None)
    return b


def build_kestrel(lod):
    """Common Kestrel: feathered mountain limestone gravel scrape with angular rock chips, whitewash & feathers (38 x 38 x 5 cm)."""
    b = NestBuilder(seed=207)
    k = [1.0, 0.45, 0.20, 0.0][lod]
    sa = [44, 22, 12, 8][lod]
    sr = [12, 7, 4, 2][lod]
    # Feathered irregular rocky gravel scrape mound (using Nano Banana 2K RockyScrape PBR!)
    b.add_sculpted_organic_mass(0.188, 0.182, 0.036, 0.024, sa, sr,
                                "GZ_NestMat_Scrape", "GZ_NestMat_Scrape",
                                disp_amp=0.008, skirt_feather=True, irreg_edge=0.22)
    # Sharp Voronoi-fractured limestone pebbles & rock chips scattered organically around the rim
    if k > 0:
        for _ in range(int(36 * k)):
            th = b.rng.uniform(0, math.tau)
            r = b.rng.uniform(0.065, 0.175)
            sz = b.rng.uniform(0.009, 0.026)
            mat_r = "GZ_NestMat_Whitewash" if (r > 0.11 and b.rng.random() < 0.22) else "GZ_NestMat_Scrape"
            z_rock = 0.026 * max(0.25, 1.0 - max(0.0, (r - 0.10) / 0.09))
            b.add_angular_rock(Vector((math.cos(th) * r, math.sin(th) * r, z_rock)), sz, mat_r)
        # Sparse wind-blown dry grass stems + small rooted steppe tuft beside rim rocks
        for _ in range(int(14 * k)):
            b.add_curved_grass_strand(Vector((0, 0, 0)), b.rng.uniform(0.06, 0.135),
                                      0.026, b.rng.uniform(0.5, 1.1),
                                      "GZ_NestMat_Grass", thickness=0.0013, segs=4)
        if lod == 0:
            b.add_grass_tuft(Vector((0.125, 0.095, 0.015)), count=8, height=0.062, spread=0.028)
            b.add_grass_tuft(Vector((-0.115, -0.105, 0.014)), count=6, height=0.052, spread=0.024)
    # Actual sculpted 3D kestrel feathers resting inside the gravel hollow!
    if lod <= 1:
        for th, r, yaw in ((0.4, 0.045, 1.1), (2.2, 0.055, -0.4), (3.8, 0.048, 2.3), (5.1, 0.072, 0.8), (1.3, 0.088, -1.6)):
            b.add_sculpted_feather(Vector((math.cos(th) * r, math.sin(th) * r, 0.019 + (r > 0.07) * 0.012)),
                                   yaw, b.rng.uniform(-0.12, 0.12), b.rng.uniform(0.048, 0.068), 0.015)
    return b


def build_chough(lod):
    """Red-billed Chough: bulky forked heather/twig basket with deep sculpted billowy sheep-wool cup (40 x 40 x 20 cm)."""
    b = NestBuilder(seed=208)
    k = [1.0, 0.42, 0.18, 0.0][lod]
    sa = [44, 22, 12, 6][lod]
    sr = [12, 7, 4, 2][lod]
    # Full-footprint silhouette match on LOD3 (zero shrinkage pop)
    rx_c = 0.200 if lod == 3 else 0.152
    ry_c = 0.195 if lod == 3 else 0.148
    h_c = 0.185 if lod == 3 else 0.155
    sa = [44, 22, 12, 10][lod]
    sr = [12, 7, 4, 4][lod]
    b.add_sculpted_organic_mass(rx_c, ry_c, h_c, 0.078, sa, sr,
                                "GZ_NestMat_TwigsDense", "GZ_NestMat_TwigsDense",
                                disp_amp=0.016, taper_bottom=0.60, irreg_edge=0.16)
    # Continuous high-res sculpted billowy raw sheep-wool fleece cup (Nano Banana WoolFleece 2K PBR!)
    b.add_sculpted_fleece_bed(0.132, 0.128, 0.088, 0.060, 0.072, sa, [11, 7, 4, 2][lod],
                              "GZ_NestMat_Wool", curl_amp=0.018)
    # Dense interlocking forked heather stems & weathered twigs framing & partially cradling the wool rim
    if k > 0:
        b.add_woven_forked_ring(int(135 * k), 0.125, 0.205, 0.012, 0.188,
                                (0.15, 0.30), (0.0028, 0.0060),
                                ["GZ_NestMat_Twigs", "GZ_NestMat_Bark", "GZ_NestMat_BarkPale"],
                                segs=6 if lod == 0 else 3, sides=5 if lod == 0 else 3,
                                tilt_range=(-0.24, 0.24), protrude=0.38, cone_slope=0.25,
                                forks_prob=0.80, fork_len_frac=(0.18, 0.38))
        b.add_woven_forked_ring(int(48 * k), 0.115, 0.175, 0.125, 0.192,
                                (0.12, 0.22), (0.0018, 0.0036),
                                ["GZ_NestMat_Twigs", "GZ_NestMat_Grass"],
                                segs=5 if lod == 0 else 3, sides=4 if lod == 0 else 3,
                                tilt_range=(-0.16, 0.16), protrude=0.28, forks_prob=0.70, curve_inward=0.12)
    return b


def build_chukar(lod):
    """Chukar Partridge: organically scalloped stony ground scrape lined with curved dry grass & speckled feathers (28 x 28 x 5.5 cm)."""
    b = NestBuilder(seed=209)
    k = [1.0, 0.45, 0.20, 0.0][lod]
    sa = [44, 22, 12, 8][lod]
    sr = [12, 7, 4, 2][lod]
    # Feathered non-circular arid rocky soil patch (Nano Banana 2K RockyScrape outer + GrassWoven center!)
    b.add_sculpted_organic_mass(0.145, 0.140, 0.032, 0.022, sa, sr,
                                "GZ_NestMat_Scrape", "GZ_NestMat_GrassWoven",
                                disp_amp=0.007, skirt_feather=True, irreg_edge=0.25)
    # Sharp angular limestone rocks scattered around the outer stony patch
    if k > 0:
        for _ in range(int(28 * k)):
            th = b.rng.uniform(0, math.tau)
            r = b.rng.uniform(0.082, 0.140)
            sz = b.rng.uniform(0.008, 0.022)
            z_rock = 0.022 * max(0.2, 1.0 - max(0.0, (r - 0.08) / 0.07))
            b.add_angular_rock(Vector((math.cos(th) * r, math.sin(th) * r, z_rock)), sz, "GZ_NestMat_Scrape")
        # Woven ring of smooth curved dry steppe grass blades framing the shallow scrape + steppe grass tufts
        for _ in range(int(72 * k)):
            b.add_curved_grass_strand(Vector((0, 0, 0)), b.rng.uniform(0.042, 0.095),
                                      b.rng.uniform(0.016, 0.036), b.rng.uniform(0.7, 1.6),
                                      "GZ_NestMat_Grass", thickness=0.0013, segs=6 if lod == 0 else 3,
                                      z_tilt=b.rng.uniform(-0.008, 0.008))
        if lod == 0:
            b.add_grass_tuft(Vector((0.088, 0.076, 0.016)), count=11, height=0.078, spread=0.034)
            b.add_grass_tuft(Vector((-0.095, 0.052, 0.015)), count=8, height=0.064, spread=0.028)
            b.add_grass_tuft(Vector((0.035, -0.105, 0.014)), count=7, height=0.056, spread=0.026)
    # Delicate sculpted feathers nestled right in the dry grass bowl!
    if lod <= 1:
        for th, r, yaw in ((0.2, 0.028, 0.6), (1.3, 0.038, -1.1), (2.5, 0.032, 1.9), (3.7, 0.042, -0.4), (4.8, 0.035, 2.7), (5.7, 0.058, 0.2)):
            b.add_sculpted_feather(Vector((math.cos(th) * r, math.sin(th) * r, 0.018)),
                                   yaw, b.rng.uniform(-0.14, 0.14), b.rng.uniform(0.036, 0.052), 0.013)
    return b


def build_vulture(lod):
    """Griffon Vulture: wide low cliff-ledge stick & grass platform with guano-stained outer rocks/sticks (94 x 94 x 26 cm)."""
    b = NestBuilder(seed=210)
    k = [1.0, 0.50, 0.26, 0.0][lod]
    rm = [1.0, 1.30, 1.60, 1.0][lod]
    # Full-footprint silhouette match on LOD3 (zero shrinkage pop)
    rx_c = 0.45 if lod == 3 else 0.35
    ry_c = 0.43 if lod == 3 else 0.33
    h_c = 0.24 if lod == 3 else 0.195
    sa = [44, 22, 14, 14][lod]
    sr = [12, 7, 5, 5][lod]
    b.add_sculpted_organic_mass(rx_c, ry_c, h_c, 0.068, sa, sr,
                                "GZ_NestMat_TwigsDense", "GZ_NestMat_GrassWoven",
                                disp_amp=0.038 if lod == 3 else 0.028, taper_bottom=0.72, irreg_edge=0.18)
    # Whitewash-splattered angular ledge stones tucked along the lower cliff rim
    if lod <= 1:
        for _ in range([14, 6][lod]):
            th = b.rng.uniform(0, math.tau)
            r = b.rng.uniform(0.34, 0.45)
            b.add_angular_rock(Vector((math.cos(th) * r, math.sin(th) * r, b.rng.uniform(0.015, 0.055))),
                               b.rng.uniform(0.045, 0.095),
                               "GZ_NestMat_Whitewash" if b.rng.random() < 0.7 else "GZ_NestMat_Scrape")
    # Heavy interlocking pale mountain branches wrapping all around & overlapping the inner grass pad
    if k > 0:
        b.add_woven_forked_ring(int(135 * k), 0.23, 0.46, 0.02, 0.245,
                                (0.38, 0.78), (0.010, 0.020),
                                ["GZ_NestMat_BarkPale", "GZ_NestMat_Bark"],
                                segs=6 if lod == 0 else 3, sides=5 if lod == 0 else 3,
                                tilt_range=(-0.18, 0.18), protrude=0.38, cone_slope=0.18, forks_prob=0.72, rad_mult=rm)
        b.add_woven_forked_ring(int(60 * k), 0.18, 0.36, 0.15, 0.25,
                                (0.24, 0.48), (0.005, 0.010),
                                ["GZ_NestMat_Twigs", "GZ_NestMat_BarkPale"],
                                segs=5 if lod == 0 else 3, sides=4 if lod == 0 else 3,
                                tilt_range=(-0.14, 0.14), protrude=0.28, forks_prob=0.55, rad_mult=rm)
        for _ in range(int(68 * k)):
            b.add_curved_grass_strand(Vector((0, 0, 0)), b.rng.uniform(0.08, 0.28),
                                      b.rng.uniform(0.145, 0.215), b.rng.uniform(0.6, 1.4),
                                      "GZ_NestMat_Grass", thickness=0.0036 * rm, segs=6 if lod == 0 else 3)
    return b


def build_eagle(lod):
    """Golden Eagle: monumental multi-year weathered branch eyrie cradling sunken woven grass bowl (154 x 154 x 70 cm)."""
    b = NestBuilder(seed=211)
    k = [1.0, 0.50, 0.26, 0.0][lod]
    rm = [1.0, 1.32, 1.62, 1.0][lod]
    # Full-footprint silhouette match on LOD3 (zero shrinkage pop at LOD2 -> LOD3!)
    rx_c = 0.74 if lod == 3 else 0.56
    ry_c = 0.71 if lod == 3 else 0.54
    h_c = 0.66 if lod == 3 else 0.58
    sa = [48, 24, 14, 14][lod]
    sr = [14, 8, 5, 5][lod]
    b.add_sculpted_organic_mass(rx_c, ry_c, h_c, 0.15, sa, sr,
                                "GZ_NestMat_TwigsDense", "GZ_NestMat_GrassWoven",
                                disp_amp=0.068 if lod == 3 else 0.048, taper_bottom=0.48, irreg_edge=0.20)
    if k > 0:
        b.add_woven_forked_ring(int(175 * k), 0.34, 0.76, 0.04, 0.66,
                                (0.62, 1.25), (0.016, 0.035),
                                ["GZ_NestMat_BarkPale", "GZ_NestMat_Bark"],
                                segs=6 if lod == 0 else 3, sides=5 if lod == 0 else 3,
                                tilt_range=(-0.24, 0.24), protrude=0.40, cone_slope=0.42,
                                forks_prob=0.75, fork_len_frac=(0.20, 0.40), rad_mult=rm)
        b.add_woven_forked_ring(int(95 * k), 0.32, 0.64, 0.48, 0.69,
                                (0.38, 0.76), (0.008, 0.017),
                                ["GZ_NestMat_BarkPale", "GZ_NestMat_Twigs", "GZ_NestMat_Bark"],
                                segs=5 if lod == 0 else 3, sides=4 if lod == 0 else 3,
                                tilt_range=(-0.16, 0.16), protrude=0.34, forks_prob=0.68, curve_inward=0.10, rad_mult=rm)
        for _ in range(int(95 * k)):
            b.add_curved_grass_strand(Vector((0, 0, 0)), b.rng.uniform(0.10, 0.42),
                                      b.rng.uniform(0.47, 0.61), b.rng.uniform(0.55, 1.35),
                                      "GZ_NestMat_Grass", thickness=0.0042 * rm, segs=6 if lod == 0 else 3)
    return b


def build_bearded_vulture(lod):
    """Bearded Vulture: massive cliff-cave stick fortress overflowing with shaggy sheep wool & prominent real sheep bones (160 x 160 x 64 cm)."""
    b = NestBuilder(seed=212)
    k = [1.0, 0.50, 0.26, 0.0][lod]
    rm = [1.0, 1.32, 1.62, 1.0][lod]
    # Full-footprint silhouette match on LOD3 (zero shrinkage pop!)
    rx_c = 0.77 if lod == 3 else 0.60
    ry_c = 0.74 if lod == 3 else 0.58
    h_c = 0.56 if lod == 3 else 0.50
    sa = [48, 24, 14, 14][lod]
    sr = [14, 8, 5, 5][lod]
    b.add_sculpted_organic_mass(rx_c, ry_c, h_c, 0.14, sa, sr,
                                "GZ_NestMat_TwigsDense", "GZ_NestMat_TwigsDense",
                                disp_amp=0.065 if lod == 3 else 0.045, taper_bottom=0.54, irreg_edge=0.20)
    b.add_sculpted_fleece_bed(0.54, 0.52, 0.38, 0.14, 0.165, sa, [12, 7, 4, 3][lod],
                              "GZ_NestMat_Wool", curl_amp=0.042)
    if k > 0:
        b.add_woven_forked_ring(int(160 * k), 0.38, 0.79, 0.04, 0.58,
                                (0.58, 1.18), (0.015, 0.032),
                                ["GZ_NestMat_BarkPale", "GZ_NestMat_Bark"],
                                segs=6 if lod == 0 else 3, sides=5 if lod == 0 else 3,
                                tilt_range=(-0.22, 0.22), protrude=0.38, cone_slope=0.36,
                                forks_prob=0.75, fork_len_frac=(0.20, 0.38), rad_mult=rm)
        b.add_woven_forked_ring(int(65 * k), 0.36, 0.68, 0.42, 0.59,
                                (0.35, 0.68), (0.007, 0.015),
                                ["GZ_NestMat_Twigs", "GZ_NestMat_BarkPale"],
                                segs=5 if lod == 0 else 3, sides=4 if lod == 0 else 3,
                                tilt_range=(-0.15, 0.15), protrude=0.32, forks_prob=0.60, rad_mult=rm)
    # PROMINENT real imported sheep bones (GZ_Bone_Sheep.fbx) + sculpted ungulate ribs resting ON TOP of wool & rim!
    if lod <= 1:
        sheep_placements = [
            (Vector((0.32, -0.34, 0.595)), (0.14, 0.20, 0.65), 1.65),
            (Vector((-0.36, 0.28, 0.585)), (-0.12, -0.22, 2.25), 1.55),
            (Vector((0.38, 0.26, 0.590)), (0.20, 0.10, -0.75), 1.60),
            (Vector((-0.08, -0.10, 0.445)), (0.06, 0.12, 1.35), 1.35),
        ]
        for sp, sr_e, ssc in (sheep_placements if lod == 0 else sheep_placements[:2]):
            b.add_imported_sheep_bone(sp, sr_e, ssc)
        rib_placements = [
            (Vector((0.12, -0.44, 0.585)), 0.45, 0.18, 0.28, 0.38),
            (Vector((-0.44, -0.18, 0.575)), 0.95, 0.20, 0.35, 0.36),
            (Vector((0.46, -0.06, 0.570)), -1.15, -0.16, -0.25, 0.36),
            (Vector((-0.10, 0.44, 0.580)), 2.55, 0.15, 0.20, 0.35),
            (Vector((0.20, -0.18, 0.470)), 0.35, -0.08, 0.15, 0.32),
        ]
        for rp, ry, rpi, rro, rlen in (rib_placements if lod == 0 else rib_placements[:2]):
            b.add_curved_rib(rp, ry, rpi, rro, rlen)
    return b


NESTS = [
    ("GZ_Nest_Pigeon", build_pigeon, 0.30, False),
    ("GZ_Nest_Dove", build_dove, 0.22, False),
    ("GZ_Nest_Sparrow", build_sparrow, 0.20, True),
    ("GZ_Nest_Crow", build_crow, 0.46, False),
    ("GZ_Nest_Magpie", build_magpie, 0.64, False),
    ("GZ_Nest_Roller", build_roller, 0.26, True),
    ("GZ_Nest_Kestrel", build_kestrel, 0.38, False),
    ("GZ_Nest_Chough", build_chough, 0.42, False),
    ("GZ_Nest_Chukar", build_chukar, 0.28, False),
    ("GZ_Nest_Vulture", build_vulture, 0.96, False),
    ("GZ_Nest_Eagle", build_eagle, 1.56, False),
    ("GZ_Nest_BeardedVulture", build_bearded_vulture, 1.62, False),
]


def setup_render_scene(obj, span, wall_mounted):
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = 28
    sc.cycles.use_denoising = True
    sc.render.resolution_x = 640
    sc.render.resolution_y = 640
    sc.render.image_settings.file_format = "PNG"
    sc.view_settings.view_transform = "AgX"

    world = bpy.data.worlds.new("NestWorld")
    sc.world = world
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (0.50, 0.52, 0.55, 1.0)
        bg.inputs[1].default_value = 0.90

    ldata = bpy.data.lights.new("Sun", type="SUN")
    ldata.energy = 3.0
    ldata.angle = math.radians(10.0)
    lobj = bpy.data.objects.new("Sun", ldata)
    sc.collection.objects.link(lobj)
    lobj.rotation_euler = (math.radians(46), math.radians(18), math.radians(-35))

    bm = bmesh.new()
    if wall_mounted:
        bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=span * 2.6,
                              matrix=Matrix.Rotation(math.radians(90), 4, "X") @ Matrix.Translation((0, 0, 0.002)))
    else:
        bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=span * 2.6,
                              matrix=Matrix.Translation((0, 0, -0.002)))
    pmesh = bpy.data.meshes.new("Backdrop")
    bm.to_mesh(pmesh)
    bm.free()
    pobj = bpy.data.objects.new("Backdrop", pmesh)
    sc.collection.objects.link(pobj)
    pmat = bpy.data.materials.new("BackdropMat")
    pmat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.32, 0.31, 0.30, 1.0)
    pmat.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 0.94
    pobj.data.materials.append(pmat)

    cdata = bpy.data.cameras.new("Cam")
    cdata.lens = 48.0
    cdata.clip_start = 0.01
    cobj = bpy.data.objects.new("Cam", cdata)
    sc.collection.objects.link(cobj)
    sc.camera = cobj
    return cobj, pobj, lobj


def aim_camera(cobj, pos, target):
    cobj.location = pos
    direction = (target - pos).normalized()
    cobj.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()


def main():
    only = set(sys.argv[sys.argv.index("--") + 1:]) if "--" in sys.argv else None
    manifest = {}

    # Pre-cache sheep bone mesh once before per-nest resets
    bpy.ops.wm.read_factory_settings(use_empty=True)
    load_sheep_bone_mesh()

    for name, fn, span, wall_mounted in NESTS:
        if only and name not in only:
            continue

        bpy.ops.wm.read_factory_settings(use_empty=True)
        IMG_CACHE.clear()
        lods = []
        for lod in range(4):
            builder = fn(lod)
            obj = builder.to_object(f"{name}_LOD{lod}")
            lods.append(obj)
            tris = sum(len(p.vertices) - 2 for p in obj.data.polygons)
            print(f"BUILT {obj.name}: {tris} tris, mats={[m.name for m in obj.data.materials]}")

        manifest[name] = {
            "materials": [m.name for m in lods[0].data.materials],
            "tris_lod0": sum(len(p.vertices) - 2 for p in lods[0].data.polygons),
            "wall_mounted": wall_mounted,
        }

        for o in bpy.context.scene.objects:
            o.select_set(o in lods)
        bpy.context.view_layer.objects.active = lods[0]
        fbx_path = os.path.join(OUT_FBX_DIR, f"{name}.fbx")
        bpy.ops.export_scene.fbx(
            filepath=fbx_path,
            use_selection=True,
            object_types={"MESH"},
            use_mesh_modifiers=False,
            mesh_smooth_type="FACE",
            use_tspace=False,
            bake_anim=False,
            path_mode="STRIP",
        )
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(WORK_DIR, f"{name}.blend"))

        for o in lods[1:]:
            o.hide_render = True
        cobj, pobj, lobj = setup_render_scene(lods[0], span, wall_mounted)
        bb = [lods[0].matrix_world @ Vector(c) for c in lods[0].bound_box]
        ctr = sum(bb, Vector()) / 8.0
        bmin = Vector((min(v.x for v in bb), min(v.y for v in bb), min(v.z for v in bb)))
        bmax = Vector((max(v.x for v in bb), max(v.y for v in bb), max(v.z for v in bb)))
        half_r = max(bmax.x - bmin.x, bmax.y - bmin.y) * 0.5

        if wall_mounted:
            ov_pos = ctr + Vector((span * 0.65, span * 1.65, -span * 0.12))
            cu_pos = ctr + Vector((0.08, bmax.y + 0.34, 0.02))  # ~35 cm clear of front surface
            cu_tgt = ctr + Vector((0.0, 0.03, 0.0))
        else:
            ov_pos = ctr + Vector((span * 1.02, -span * 1.02, span * 0.92))
            # First-person close-up 35-45 cm outside the nearest outer rim (never clips a stick!)
            rim_pt = Vector((ctr.x + half_r * 0.55, ctr.y - half_r * 0.55, bmax.z * 0.72))
            cu_pos = rim_pt + Vector((0.26, -0.26, 0.28))
            cu_tgt = ctr + Vector((half_r * 0.18, -half_r * 0.18, (bmax.z - ctr.z) * 0.25))

        aim_camera(cobj, ov_pos, ctr)
        bpy.context.scene.render.filepath = os.path.join(RENDER_DIR, f"{name}_overview.png")
        bpy.ops.render.render(write_still=True)

        aim_camera(cobj, cu_pos, cu_tgt)
        bpy.context.scene.render.filepath = os.path.join(RENDER_DIR, f"{name}_closeup.png")
        bpy.ops.render.render(write_still=True)

    mpath = os.path.join(WORK_DIR, "manifest.json")
    prev = json.load(open(mpath)) if os.path.exists(mpath) else {}
    prev.update(manifest)
    json.dump(prev, open(mpath, "w"), indent=2)
    print("ALL_V2_NESTS_DONE", len(manifest))


if __name__ == "__main__":
    main()
