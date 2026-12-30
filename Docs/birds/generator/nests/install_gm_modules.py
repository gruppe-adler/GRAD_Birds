"""Generates persistent GUIDs, custom bird GM system icon, Attribute Category,
Attribute List, Placeable Entities Registry, 13 Game Master editable bird flock
prefabs (PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_*.et), and TextureUI meta
files for all 13 GM preview cards.

Safe to re-run: preserves all previously assigned GUIDs in gm_guids.json.
"""
import hashlib
import json
import math
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", ".."))
GUIDS_PATH = os.path.join(os.path.dirname(__file__), "gm_guids.json")
NEST_GUIDS_PATH = os.path.join(os.path.dirname(__file__), "nest_guids.json")
BIRD_GUIDS_PATH = os.path.join(ROOT, "Docs", "birds", "generator", "guids.json")

SPECIES_META = [
    ("Pigeon", "Bird: Rock Pigeon",
     "Flock of rock pigeons foraging on rooftops, ledges, and village courtyards. Builds sparse twig nests on ledges and balconies."),
    ("Dove", "Bird: Laughing Dove",
     "Pairs and small groups of laughing doves perched on wires, walls, and paths. Builds fragile twig platforms on building ledges."),
    ("Sparrow", "Bird: Tree Sparrow",
     "Chattering troops of Eurasian tree sparrows hopping along mud walls and eaves. Builds domed woven-grass nests under roof eaves."),
    ("Swallow", "Bird: Barn Swallow",
     "Fast low-flying barn swallows skimming over fields and perching on power lines. Builds mud-cup nests under building eaves."),
    ("Crow", "Bird: Carrion Crow",
     "Loose company of carrion crows mobbing raptors, patrolling rooftops, and gathering at carrion. Builds stick nests in trees and on poles."),
    ("Magpie", "Bird: Eurasian Magpie",
     "Territorial pair of long-tailed magpies hopping across orchards and walls. Builds large domed thorny stick nests in trees."),
    ("Roller", "Bird: European Roller",
     "Solitary turquoise roller watching from power lines and sallying to the ground for beetles. Nests in wall cavities and steep earth banks."),
    ("Kestrel", "Bird: Common Kestrel",
     "Hovering falcon hunting over valley slopes and perching on poles. Uses bare gravel cliff scrapes and castle ledges for nesting."),
    ("Chough", "Bird: Red-billed Chough",
     "Acrobatic, noisy flock of red-billed choughs plunging along cliff faces and ruins. Builds wool-lined stick nests on crag ledges."),
    ("Chukar", "Bird: Chukar Partridge",
     "Ground-running covey of chukar partridges foraging on stony slopes and flushing when pressed. Nests in rock-sheltered ground scrapes."),
    ("Vulture", "Bird: Griffon Vulture",
     "High-soaring griffon vultures circling on thermals and descending to carrion. Builds sparse stick nests on sheer cliff ledges."),
    ("Eagle", "Bird: Golden Eagle",
     "Solitary golden eagle patrolling mountain ridges and striking prey from aloft. Builds massive stick eyries on high cliff crags."),
    ("BeardedVulture", "Bird: Bearded Vulture",
     "Lammergeier contouring along mountain ridges and dropping bones from aloft. Builds wool-and-bone eyries on high cliff ledges."),
]

# Official Arma Reforger TextureUI resource type GUIDs
TEXTURE_UI_CONFS = {
    "PC": "{3549C665CAA9A8EA}Configs/System/ResourceTypes/PC/TextureUI.conf",
    "XBOX_ONE": "{5E6D8E2B87D36B34}Configs/System/ResourceTypes/XBOX_ONE/TextureUI.conf",
    "XBOX_SERIES": "{03194CD39583675A}Configs/System/ResourceTypes/XBOX_SERIES/TextureUI.conf",
    "PS4": "{A752014F057BCE60}Configs/System/ResourceTypes/PS4/TextureUI.conf",
    "PS5": "{1AD9A05046DEA4ED}Configs/System/ResourceTypes/PS5/TextureUI.conf",
    "HEADLESS": "{E604D15366D985DF}Configs/System/ResourceTypes/HEADLESS/TextureUI.conf",
}


def load_existing_guids():
    used = set()
    for p in (BIRD_GUIDS_PATH, NEST_GUIDS_PATH):
        if os.path.isfile(p):
            with open(p, "r", encoding="utf-8") as f:
                data = json.load(f)
                used.update(str(v).upper() for v in data.values())
    gm = {}
    if os.path.isfile(GUIDS_PATH):
        with open(GUIDS_PATH, "r", encoding="utf-8") as f:
            gm = json.load(f)
            used.update(str(v).upper() for v in gm.values())
    return gm, used


def make_guid(key, gm, used):
    if key in gm:
        return gm[key]
    salt = 0
    while True:
        h = hashlib.sha256(f"GZ_BIRD_GM_V1::{key}::{salt}".encode("utf-8")).hexdigest().upper()
        cand = "6B30" + h[:12]
        if cand not in used:
            gm[key] = cand
            used.add(cand)
            return cand
        salt += 1


def read_base_flock_guid(species):
    meta_path = os.path.join(ROOT, "Prefabs", "Animals", "Birds", f"GZ_BirdFlock_{species}.et.meta")
    with open(meta_path, "r", encoding="utf-8") as f:
        txt = f.read()
    m = re.search(r'Name\s+"(\{[0-9A-Fa-f]+\}[^"]+)"', txt)
    if not m:
        raise RuntimeError(f"Could not read GUID from {meta_path}")
    return m.group(1)


def write_text(rel_path, content):
    full = os.path.join(ROOT, *rel_path.split("/"))
    os.makedirs(os.path.dirname(full), exist_ok=True)
    with open(full, "w", encoding="utf-8", newline="\n") as f:
        f.write(content)
    return full


def conf_meta(guid, rel_path):
    return (
        "MetaFileClass {\n"
        f' Name "{{{guid}}}{rel_path}"\n'
        " Configurations {\n"
        "  CONFResourceClass PC {\n"
        "  }\n"
        "  CONFResourceClass XBOX_ONE : PC {\n"
        "  }\n"
        "  CONFResourceClass XBOX_SERIES : PC {\n"
        "  }\n"
        "  CONFResourceClass PS4 : PC {\n"
        "  }\n"
        "  CONFResourceClass PS5 : PC {\n"
        "  }\n"
        "  CONFResourceClass HEADLESS : PC {\n"
        "  }\n"
        "  CONFResourceClass Xbox : PC {\n"
        "  }\n"
        " }\n"
        "}"
    )


def et_meta(guid, rel_path):
    return (
        "MetaFileClass {\n"
        f' Name "{{{guid}}}{rel_path}"\n'
        " Configurations {\n"
        "  EntityTemplateResourceClass PC {\n"
        "  }\n"
        "  EntityTemplateResourceClass XBOX_ONE : PC {\n"
        "  }\n"
        "  EntityTemplateResourceClass XBOX_SERIES : PC {\n"
        "  }\n"
        "  EntityTemplateResourceClass PS4 : PC {\n"
        "  }\n"
        "  EntityTemplateResourceClass PS5 : PC {\n"
        "  }\n"
        "  EntityTemplateResourceClass HEADLESS : PC {\n"
        "  }\n"
        "  EntityTemplateResourceClass Xbox : PC {\n"
        "  }\n"
        " }\n"
        "}"
    )


def tif_ui_meta(guid, rel_edds_path):
    return (
        "MetaFileClass {\n"
        f' Name "{{{guid}}}{rel_edds_path}"\n'
        " Configurations {\n"
        f'  TIFFResourceClass PC : "{TEXTURE_UI_CONFS["PC"]}" {{\n'
        "  }\n"
        f'  TIFFResourceClass XBOX_ONE : "{TEXTURE_UI_CONFS["XBOX_ONE"]}" {{\n'
        "  }\n"
        f'  TIFFResourceClass XBOX_SERIES : "{TEXTURE_UI_CONFS["XBOX_SERIES"]}" {{\n'
        "  }\n"
        f'  TIFFResourceClass PS4 : "{TEXTURE_UI_CONFS["PS4"]}" {{\n'
        "  }\n"
        f'  TIFFResourceClass PS5 : "{TEXTURE_UI_CONFS["PS5"]}" {{\n'
        "  }\n"
        f'  TIFFResourceClass HEADLESS : "{TEXTURE_UI_CONFS["HEADLESS"]}" {{\n'
        "  }\n"
        "  TIFFResourceClass Xbox : PC {\n"
        "  }\n"
        " }\n"
        "}"
    )


def write_rgba_tiff(path, rgba_u8):
    """Write an uncompressed 8-bit RGBA baseline TIFF (accepted natively by Workbench)."""
    import struct
    h, w, c = rgba_u8.shape
    assert c == 4
    pixel_bytes = rgba_u8.tobytes()
    # Header (8 bytes) + pixel data + IFD
    # Extra values: BitsPerSample (4x uint16 = 8 bytes), XRes (8), YRes (8)
    data_offset = 8
    bps_offset = data_offset + len(pixel_bytes)
    xres_offset = bps_offset + 8
    yres_offset = xres_offset + 8
    ifd_offset = yres_offset + 8
    if ifd_offset % 2:
        ifd_offset += 1

    entries = [
        (256, 4, 1, w),              # ImageWidth
        (257, 4, 1, h),              # ImageLength
        (258, 3, 4, bps_offset),     # BitsPerSample = 8,8,8,8
        (259, 3, 1, 1),              # Compression = None
        (262, 3, 1, 2),              # Photometric = RGB
        (273, 4, 1, data_offset),    # StripOffsets
        (277, 3, 1, 4),              # SamplesPerPixel = 4
        (278, 4, 1, h),              # RowsPerStrip
        (279, 4, 1, len(pixel_bytes)),  # StripByteCounts
        (282, 5, 1, xres_offset),    # XResolution
        (283, 5, 1, yres_offset),    # YResolution
        (284, 3, 1, 1),              # PlanarConfiguration = Chunky
        (296, 3, 1, 2),              # ResolutionUnit = Inch
        (338, 3, 1, 2),              # ExtraSamples = Unassociated Alpha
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
    """Minimal pure-Python RGBA PNG writer for visual inspection."""
    import struct, zlib
    h, w, _ = rgba_u8.shape
    raw = b"".join(b"\x00" + rgba_u8[y].tobytes() for y in range(h))
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def rasterize_polygon(mask, poly):
    """Even-odd scanline polygon fill into boolean/float 2D numpy array."""
    import numpy as np
    h, w = mask.shape
    ys = np.arange(h, dtype=np.float32) + 0.5
    xs = np.arange(w, dtype=np.float32) + 0.5
    n = len(poly)
    inside = np.zeros((h, w), dtype=bool)
    for i in range(n):
        x1, y1 = poly[i]
        x2, y2 = poly[(i + 1) % n]
        if y1 == y2:
            continue
        ymin, ymax = (y1, y2) if y1 < y2 else (y2, y1)
        row_mask = (ys >= ymin) & (ys < ymax)
        if not np.any(row_mask):
            continue
        ry = ys[row_mask]
        x_int = x1 + (ry - y1) * (x2 - x1) / (y2 - y1)
        inside[row_mask] ^= (xs[None, :] < x_int[:, None])
    mask |= inside


def generate_bird_icon_tif(out_path):
    """Generates a crisp 64x64 white-on-transparent soaring bird silhouette icon
    matching Arma Reforger's UI/Textures/Editor/EditableEntities/Systems/*.edds style.
    Supersampled 8x with smooth box-filter antialiasing.
    """
    import numpy as np

    S = 512  # 8x supersample -> downsample 8x8 -> 64x64
    mask = np.zeros((S, S), dtype=bool)

    def bezier_chain(segments, steps=24):
        pts = []
        for p0, p1, p2 in segments:
            for i in range(steps):
                t = i / steps
                u = 1.0 - t
                x = u * u * p0[0] + 2 * u * t * p1[0] + t * t * p2[0]
                y = u * u * p0[1] + 2 * u * t * p1[1] + t * t * p2[1]
                pts.append((x * S, y * S))
        return pts

    # Hero soaring bird silhouette: union of (1) torso+head+beak+tail+near wing and (2) far wing
    # Unioning separate non-self-intersecting polygons prevents any even-odd XOR cutout!
    body_and_near_wing = bezier_chain([
        # Sharp beak tip pointing right
        ((0.76, 0.30), (0.69, 0.27), (0.63, 0.26)),
        # Crown of head curving into back
        ((0.63, 0.26), (0.56, 0.26), (0.51, 0.31)),
        # Near (left) soaring wing leading edge sweeping high up-left
        ((0.51, 0.31), (0.37, 0.16), (0.12, 0.12)),
        # Left wingtip sweep
        ((0.12, 0.12), (0.07, 0.15), (0.15, 0.24)),
        # Left wing trailing edge curving smoothly into lower back
        ((0.15, 0.24), (0.27, 0.38), (0.43, 0.45)),
        # Tail upper edge sweeping down-left
        ((0.43, 0.45), (0.31, 0.57), (0.16, 0.67)),
        # Fanned tail tip
        ((0.16, 0.67), (0.22, 0.75), (0.34, 0.75)),
        # Tail lower edge into smooth rounded breast
        ((0.34, 0.75), (0.46, 0.64), (0.54, 0.51)),
        # Breast & throat curving up to lower beak
        ((0.54, 0.51), (0.64, 0.44), (0.67, 0.35)),
        ((0.67, 0.35), (0.71, 0.33), (0.76, 0.30)),
    ], steps=24)
    rasterize_polygon(mask, body_and_near_wing)

    far_wing = bezier_chain([
        ((0.49, 0.32), (0.58, 0.15), (0.81, 0.08)),
        ((0.81, 0.08), (0.85, 0.11), (0.78, 0.20)),
        ((0.78, 0.20), (0.69, 0.28), (0.58, 0.36)),
        ((0.58, 0.36), (0.53, 0.36), (0.49, 0.32)),
    ], steps=24)
    rasterize_polygon(mask, far_wing)

    # Two graceful distant soaring bird silhouettes (classic curved gull/bird arcs)
    def add_glider(cx, cy, s, angle_deg):
        rad = math.radians(angle_deg)
        ca, sa = math.cos(rad), math.sin(rad)
        def xform(p):
            x, y = p
            return (((x * ca - y * sa) * s + cx) * S, ((x * sa + y * ca) * s + cy) * S)
        segs = [
            ((-0.95, 0.15), (-0.48, -0.45), (0.0, -0.05)),
            ((0.0, -0.05), (0.48, -0.45), (0.95, 0.15)),
            ((0.95, 0.15), (0.45, -0.18), (0.0, 0.20)),
            ((0.0, 0.20), (-0.45, -0.18), (-0.95, 0.15)),
        ]
        pts = []
        for p0, p1, p2 in segs:
            q0, q1, q2 = xform(p0), xform(p1), xform(p2)
            for i in range(18):
                t = i / 18.0
                u = 1.0 - t
                pts.append((u * u * q0[0] + 2 * u * t * q1[0] + t * t * q2[0],
                            u * u * q0[1] + 2 * u * t * q1[1] + t * t * q2[1]))
        rasterize_polygon(mask, pts)

    add_glider(0.75, 0.66, 0.16, -12)
    add_glider(0.55, 0.80, 0.13, -18)

    alpha = (mask.reshape(64, 8, 64, 8).mean(axis=(1, 3)) * 255.0).round().clip(0, 255).astype(np.uint8)
    rgba = np.zeros((64, 64, 4), dtype=np.uint8)
    rgba[:, :, :3] = 255
    rgba[:, :, 3] = alpha
    write_rgba_tiff(out_path, rgba)

    # Save dark-background preview PNG in _work for visual inspection
    prev = np.zeros((256, 256, 4), dtype=np.uint8)
    a256 = np.repeat(np.repeat(alpha.astype(np.float32) / 255.0, 4, axis=0), 4, axis=1)
    bg = np.array([34, 38, 44], dtype=np.float32)
    fg = np.array([255, 255, 255], dtype=np.float32)
    prev[:, :, :3] = (bg[None, None, :] * (1.0 - a256[:, :, None]) + fg[None, None, :] * a256[:, :, None]).round().astype(np.uint8)
    prev[:, :, 3] = 255
    write_rgba_png(os.path.join(os.path.dirname(__file__), "_work", "gm_bird_icon_preview.png"), prev)


def main():
    gm, used = load_existing_guids()

    # 1. Custom 64x64 Bird Flock GM system & attribute category icon
    icon_edds_rel = "UI/Textures/Editor/EditableEntities/Systems/GZ_EditableEntity_Birds.edds"
    icon_tif_rel = "UI/Textures/Editor/EditableEntities/Systems/GZ_EditableEntity_Birds.tif"
    icon_guid = make_guid(icon_edds_rel, gm, used)
    icon_res = f"{{{icon_guid}}}{icon_edds_rel}"
    generate_bird_icon_tif(os.path.join(ROOT, *icon_tif_rel.split("/")))
    write_text(icon_edds_rel + ".meta", tif_ui_meta(icon_guid, icon_edds_rel))

    # 2. Attribute Category: Configs/Editor/AttributeCategories/GZ_Birds.conf
    cat_rel = "Configs/Editor/AttributeCategories/GZ_Birds.conf"
    cat_guid = make_guid(cat_rel, gm, used)
    cat_res = f"{{{cat_guid}}}{cat_rel}"
    cat_ui_id = make_guid("GZ_Birds_Category::UIInfo", gm, used)
    cat_body = (
        "SCR_EditorAttributeCategory {\n"
        f' m_UIInfo SCR_UIInfo "{{{cat_ui_id}}}" {{\n'
        '  Name "Bird Flock"\n'
        f'  Icon "{icon_res}"\n'
        " }\n"
        "}\n"
    )
    write_text(cat_rel, cat_body)
    write_text(cat_rel + ".meta", conf_meta(cat_guid, cat_rel))

    # 3. Attribute List: Configs/Editor/AttributeLists/GZ_Birds_Attributes.conf
    attr_rel = "Configs/Editor/AttributeLists/GZ_Birds_Attributes.conf"
    attr_guid = make_guid(attr_rel, gm, used)
    attr_res = f"{{{attr_guid}}}{attr_rel}"

    slider_layout = "{680E4985E42137FB}UI/layouts/Editor/Attributes/AttributePrefabs/AttributePrefab_Slider.layout"
    spinbox_layout = "{C3A25A51777A99BD}UI/layouts/Editor/Attributes/AttributePrefabs/AttributePrefab_Spinbox.layout"
    checkbox_layout = "{D0F3CE0C63A5AEBB}UI/layouts/Editor/Attributes/AttributePrefabs/AttributePrefab_Checkbox.layout"

    def slider_block(cls_name, title, desc, fmt, vmin, vmax, step, dec=0):
        aid = make_guid(f"Attr::{cls_name}", gm, used)
        uid = make_guid(f"Attr::{cls_name}::UI", gm, used)
        bid = make_guid(f"Attr::{cls_name}::Base", gm, used)
        return (
            f'  {cls_name} "{{{aid}}}" {{\n'
            f'   m_UIInfo SCR_EditorAttributeUIInfo "{{{uid}}}" {{\n'
            f'    Name "{title}"\n'
            f'    Description "{desc}"\n'
            "   }\n"
            f'   m_CategoryConfig "{cat_res}"\n'
            f'   m_Layout "{slider_layout}"\n'
            f'   m_baseValues SCR_EditorAttributeBaseValues "{{{bid}}}" {{\n'
            f'    m_sSliderValueFormating "{fmt}"\n'
            f"    m_fMin {vmin}\n"
            f"    m_fMax {vmax}\n"
            f"    m_fStep {step}\n"
            f"    m_iDecimals {dec}\n"
            "   }\n"
            "  }\n"
        )

    style_aid = make_guid("Attr::GZ_BirdFlightStyleEditorAttribute", gm, used)
    style_uid = make_guid("Attr::GZ_BirdFlightStyleEditorAttribute::UI", gm, used)
    style_entries = []
    for val, label, sdesc in [
        (0, "Flock (Group Flight)", "Flies together as a flock, landing on ground, roofs, wires, and nests."),
        (1, "Soar (Thermals)", "Circles high on still wings, descending to cliff perches, nests, or carrion."),
        (2, "Hover (Hunt)", "Hovers in the air scanning slopes before perching on poles or cliff ledges."),
        (3, "Ground Runner", "Stays on foot foraging on slopes and bursts into flight only when flushed."),
    ]:
        eid = make_guid(f"Attr::GZ_BirdFlightStyleEditorAttribute::V{val}", gm, used)
        style_entries.append(
            f'    SCR_EditorAttributeFloatStringValueHolder "{{{eid}}}" {{\n'
            f'     m_sEntryName "{label}"\n'
            f'     m_sEntryDescription "{sdesc}"\n'
            f"     m_fEntryFloatValue {val}\n"
            "    }\n"
        )

    own_aid = make_guid("Attr::GZ_BirdOwnRhythmEditorAttribute", gm, used)
    own_uid = make_guid("Attr::GZ_BirdOwnRhythmEditorAttribute::UI", gm, used)

    attr_body = (
        "SCR_EditorAttributeList {\n"
        " m_aAttributes {\n"
        + slider_block(
            "GZ_BirdCountEditorAttribute",
            "Bird Count",
            "Number of birds active in this flock.",
            "%1", 1, 60, 1, 0,
        )
        + slider_block(
            "GZ_BirdRoamRadiusEditorAttribute",
            "Roam Radius",
            "How far birds roam from the module position (meters).",
            "%1 m", 15, 350, 5, 0,
        )
        + slider_block(
            "GZ_BirdNestCountEditorAttribute",
            "Home Nests",
            "Number of nests placed near this flock (0 disables nesting).",
            "%1", 0, 20, 1, 0,
        )
        + slider_block(
            "GZ_BirdNestReturnEditorAttribute",
            "Nest Return Tendency",
            "How strongly birds prefer returning to their home nest over general perches.",
            "#AR-ValueUnit_Percentage", 0, 100, 5, 0,
        )
        + slider_block(
            "GZ_BirdShynessEditorAttribute",
            "Flee Distance",
            "Distance at which approaching infantry flush perched birds (0 = fearless).",
            "%1 m", 0, 60, 2, 0,
        )
        + slider_block(
            "GZ_BirdCallPauseEditorAttribute",
            "Call Interval",
            "Average seconds between vocal calls from the flock (0 = silent).",
            "#AR-ValueUnit_Short_Seconds", 0, 180, 5, 0,
        )
        + f'  GZ_BirdFlightStyleEditorAttribute "{{{style_aid}}}" {{\n'
        + f'   m_UIInfo SCR_EditorAttributeUIInfo "{{{style_uid}}}" {{\n'
        + '    Name "Flight Style"\n'
        + '    Description "Primary locomotion and hunting style of the birds."\n'
        + "   }\n"
        + f'   m_CategoryConfig "{cat_res}"\n'
        + f'   m_Layout "{spinbox_layout}"\n'
        + "   m_aValues {\n"
        + "".join(style_entries)
        + "   }\n"
        + "  }\n"
        + f'  GZ_BirdOwnRhythmEditorAttribute "{{{own_aid}}}" {{\n'
        + f'   m_UIInfo SCR_EditorAttributeUIInfo "{{{own_uid}}}" {{\n'
        + '    Name "Independent Rhythm"\n'
        + '    Description "When enabled, each bird chooses when to fly or perch on its own instead of moving as one coordinated flock."\n'
        + "   }\n"
        + f'   m_CategoryConfig "{cat_res}"\n'
        + f'   m_Layout "{checkbox_layout}"\n'
        + "  }\n"
        + " }\n"
        + "}\n"
    )
    write_text(attr_rel, attr_body)
    write_text(attr_rel + ".meta", conf_meta(attr_guid, attr_rel))

    # 4. Editable Bird Flock Prefabs + Preview Tile .edds.meta files
    placeable_prefab_refs = []
    for species, display_name, desc in SPECIES_META:
        base_ref = read_base_flock_guid(species)

        prev_edds_rel = f"UI/Textures/EditorPreviews/Birds/GZ_BirdFlock_{species}.edds"
        prev_guid = make_guid(prev_edds_rel, gm, used)
        prev_res = f"{{{prev_guid}}}{prev_edds_rel}"
        write_text(prev_edds_rel + ".meta", tif_ui_meta(prev_guid, prev_edds_rel))

        ed_rel = f"PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_{species}.et"
        ed_guid = make_guid(ed_rel, gm, used)
        ed_res = f"{{{ed_guid}}}{ed_rel}"
        placeable_prefab_refs.append(ed_res)

        comp_edit_id = make_guid(f"E_Flock::{species}::EditableComp", gm, used)
        ui_info_id = make_guid(f"E_Flock::{species}::UIInfo", gm, used)
        budget_id = make_guid(f"E_Flock::{species}::Budget", gm, used)
        rpl_id = make_guid(f"E_Flock::{species}::Rpl", gm, used)
        hier_id = make_guid(f"E_Flock::{species}::Hierarchy", gm, used)

        ed_body = (
            f'GZ_BirdFlock : "{base_ref}" {{\n'
            ' ID "6A95924F511D9861"\n'
            " components {\n"
            f'  SCR_EditableSystemComponent "{{{comp_edit_id}}}" {{\n'
            "   m_EntityType SYSTEM\n"
            f'   m_UIInfo SCR_EditableEntityUIInfo "{{{ui_info_id}}}" {{\n'
            f'    Name "{display_name}"\n'
            f'    Description "{desc}"\n'
            f'    Icon "{icon_res}"\n'
            f'    m_Image "{prev_res}"\n'
            "    m_aAuthoredLabels {\n"
            "     ENTITYTYPE_SYSTEM CONTENT_MODDED\n"
            "    }\n"
            "    m_EntityBudgetCost {\n"
            f'     SCR_EntityBudgetValue "{{{budget_id}}}" {{\n'
            "      m_BudgetType SYSTEMS\n"
            "      m_Value 1\n"
            "     }\n"
            "    }\n"
            "    m_bFullBackgroundAssetCard 1\n"
            "   }\n"
            "   m_bAutoRegister ALWAYS\n"
            "   m_bStatic 0\n"
            "   m_Flags 65\n"
            "  }\n"
            f'  RplComponent "{{{rpl_id}}}" {{\n'
            "  }\n"
            f'  Hierarchy "{{{hier_id}}}" {{\n'
            "  }\n"
            " }\n"
            "}\n"
        )
        write_text(ed_rel, ed_body)
        write_text(ed_rel + ".meta", et_meta(ed_guid, ed_rel))

    # 5. Placeable Entities Registry: Configs/Editor/PlaceableEntities/Systems/GZ_Birds.conf
    reg_rel = "Configs/Editor/PlaceableEntities/Systems/GZ_Birds.conf"
    reg_guid = make_guid(reg_rel, gm, used)
    reg_res = f"{{{reg_guid}}}{reg_rel}"
    reg_body = (
        "SCR_PlaceableEntitiesRegistry {\n"
        ' m_sAddon "GRAD_Birds"\n'
        " m_bExposed 1\n"
        " m_Prefabs {\n"
        + "".join(f'  "{r}"\n' for r in placeable_prefab_refs)
        + " }\n"
        "}\n"
    )
    write_text(reg_rel, reg_body)
    write_text(reg_rel + ".meta", conf_meta(reg_guid, reg_rel))

    # Save GUID store
    with open(GUIDS_PATH, "w", encoding="utf-8", newline="\n") as f:
        json.dump(dict(sorted(gm.items())), f, indent=2)

    print(f"Installed GM Bird Modules ({len(gm)} GUIDs saved to {GUIDS_PATH})")
    print(f"  ICON:       {icon_res}")
    print(f"  CATEGORY:   {cat_res}")
    print(f"  ATTRIBUTES: {attr_res}")
    print(f"  REGISTRY:   {reg_res}")


if __name__ == "__main__":
    main()
