"""
install_all_nests.py (v2 — Photogrammetry 2K PBR + Multi-Material LODs)
Creates:
  1. Enfusion .edds.meta files for the 4 bespoke 2K Nano Banana PBR texture pairs
     (GZ_NestTex_WoolFleece, TwigsDense, GrassWoven, RockyScrape — BCR + NMO)
  2. All 12 shared multi-material .emat (+ .emat.meta) files in Assets/Animals/Birds/Nests/Data/
  3. All 12 .xob.meta files with full MaterialAssigns in Assets/Animals/Birds/Nests/
  4. All 12 GenericEntity prefabs (.et + .et.meta) in Prefabs/Animals/Birds/

Preserves all existing GUIDs persistently in Docs/birds/generator/nests/nest_guids.json.
"""
import json
import os
import random

HERE = os.path.dirname(os.path.abspath(__file__))
ADDON = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
WORK = os.path.join(HERE, "_work")
GUID_PATH = os.path.join(HERE, "nest_guids.json")

NEST_DIR = "Assets/Animals/Birds/Nests/"
MAT_DIR = "Assets/Animals/Birds/Nests/Data/"
PREFAB_DIR = "Prefabs/Animals/Birds/"

os.makedirs(os.path.join(ADDON, MAT_DIR), exist_ok=True)
os.makedirs(os.path.join(ADDON, PREFAB_DIR), exist_ok=True)

# 4 bespoke Nano Banana 2K seamless PBR textures packed in Assets/Animals/Birds/Nests/Data/
BESPOKE_TEX = [
    "GZ_NestTex_WoolFleece",
    "GZ_NestTex_TwigsDense",
    "GZ_NestTex_GrassWoven",
    "GZ_NestTex_RockyScrape",
]

# Pre-existing compiled project 2K photo-scanned .edds GUIDs
PROJECT_TEX = {
    "Bark_BCR": "{6B319DF56B755B30}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Bark_BCR.edds",
    "Bark_NMO": "{6B31CC5AF22F076C}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Bark_NMO.edds",
    "BarkPale_BCR": "{6B316F94E2C55EBE}Assets/Animals/Birds/Nests/Data/GZ_NestTex_BarkPale_BCR.edds",
    "BarkPale_NMO": "{6B31A6DE99A65B4F}Assets/Animals/Birds/Nests/Data/GZ_NestTex_BarkPale_NMO.edds",
    "Twigs_BCR": "{6B310C818366F666}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Twigs_BCR.edds",
    "Twigs_NMO": "{6B31DE665D135F36}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Twigs_NMO.edds",
    "Grass_BCR": "{6B31AD65D07CE8BD}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Grass_BCR.edds",
    "Grass_NMO": "{6B31AC947BCA96A0}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Grass_NMO.edds",
    "Mud_BCR": "{6B31D59569C2BDD6}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Mud_BCR.edds",
    "Mud_NMO": "{6B31EE52D5A657D7}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Mud_NMO.edds",
    "Whitewash_BCR": "{6B318580DEAA8F32}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Whitewash_BCR.edds",
    "Whitewash_NMO": "{6B31552CCC17A7F3}Assets/Animals/Birds/Nests/Data/GZ_NestTex_Whitewash_NMO.edds",
    "Bone_BCR": "{6B1E7550CDF2464B}Assets/Animals/Birds/Bone/GZ_Bone_Sheep_BCR.edds",
    "Bone_NMO": "{6B1E2DD14AE9D0B1}Assets/Animals/Birds/Bone/GZ_Bone_Sheep_NMO.edds",
}


def load_guids():
    if os.path.exists(GUID_PATH):
        with open(GUID_PATH, "r", encoding="utf-8") as f:
            return json.load(f)
    return {}


def save_guids(g):
    with open(GUID_PATH, "w", encoding="utf-8") as f:
        json.dump(g, f, indent=2, sort_keys=True)


def write_text(rel_path, content):
    full = os.path.join(ADDON, rel_path.replace("/", os.sep))
    os.makedirs(os.path.dirname(full), exist_ok=True)
    with open(full, "w", encoding="utf-8", newline="\n") as f:
        f.write(content)


def bcr_edds_meta(guid, rel_path):
    return (
        f'MetaFileClass {{\n'
        f' Name "{{{guid}}}{rel_path}"\n'
        f' Configurations {{\n'
        f'  TIFFResourceClass PC : "{{EAB5DE3219F9CBA8}}Configs/System/ResourceTypes/PC/TextureColorMap.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass XBOX_ONE : "{{91D862F89991BFBE}}Configs/System/ResourceTypes/XBOX_ONE/TextureColorMap.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass XBOX_SERIES : "{{5FEAED1642ECE679}}Configs/System/ResourceTypes/XBOX_SERIES/TextureColorMap.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass PS4 : "{{12273E1A0928F0C4}}Configs/System/ResourceTypes/PS4/TextureColorMap.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass PS5 : "{{531A0D167B1ABD97}}Configs/System/ResourceTypes/PS5/TextureColorMap.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass HEADLESS : "{{BEAF5CD0C438676E}}Configs/System/ResourceTypes/HEADLESS/TextureColorMap.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass Xbox : PC {{\n'
        f'  }}\n'
        f' }}\n'
        f'}}\n'
    )


def nmo_edds_meta(guid, rel_path):
    return (
        f'MetaFileClass {{\n'
        f' Name "{{{guid}}}{rel_path}"\n'
        f' Configurations {{\n'
        f'  TIFFResourceClass PC : "{{A968DA7F9A1E3A3E}}Configs/System/ResourceTypes/PC/TextureNType.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass XBOX_ONE : "{{7F6A4D372443A88D}}Configs/System/ResourceTypes/XBOX_ONE/TextureNType.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass XBOX_SERIES : "{{065D289C7FF8B20D}}Configs/System/ResourceTypes/XBOX_SERIES/TextureNType.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass PS4 : "{{29DF4A6CBBABE916}}Configs/System/ResourceTypes/PS4/TextureNType.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass PS5 : "{{DED3C8CA8494EA99}}Configs/System/ResourceTypes/PS5/TextureNType.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass HEADLESS : "{{AFD658E4D0EB5FBC}}Configs/System/ResourceTypes/HEADLESS/TextureNType.conf" {{\n'
        f'  }}\n'
        f'  TIFFResourceClass Xbox : PC {{\n'
        f'  }}\n'
        f' }}\n'
        f'}}\n'
    )


def emat_meta(guid, rel_path):
    return (
        f'MetaFileClass {{\n'
        f' Name "{{{guid}}}{rel_path}"\n'
        f' Configurations {{\n'
        f'  EMATResourceClass PC {{\n'
        f'  }}\n'
        f'  EMATResourceClass XBOX_ONE : PC {{\n'
        f'  }}\n'
        f'  EMATResourceClass XBOX_SERIES : PC {{\n'
        f'  }}\n'
        f'  EMATResourceClass PS4 : PC {{\n'
        f'  }}\n'
        f'  EMATResourceClass PS5 : PC {{\n'
        f'  }}\n'
        f'  EMATResourceClass HEADLESS : PC {{\n'
        f'  }}\n'
        f'  EMATResourceClass Xbox : PC {{\n'
        f'  }}\n'
        f' }}\n'
        f'}}\n'
    )


def et_meta(guid, rel_path):
    return (
        f'MetaFileClass {{\n'
        f' Name "{{{guid}}}{rel_path}"\n'
        f' Configurations {{\n'
        f'  EntityTemplateResourceClass PC {{\n'
        f'  }}\n'
        f'  EntityTemplateResourceClass XBOX_ONE : PC {{\n'
        f'  }}\n'
        f'  EntityTemplateResourceClass XBOX_SERIES : PC {{\n'
        f'  }}\n'
        f'  EntityTemplateResourceClass PS4 : PC {{\n'
        f'  }}\n'
        f'  EntityTemplateResourceClass PS5 : PC {{\n'
        f'  }}\n'
        f'  EntityTemplateResourceClass HEADLESS : PC {{\n'
        f'  }}\n'
        f'  EntityTemplateResourceClass Xbox : PC {{\n'
        f'  }}\n'
        f' }}\n'
        f'}}\n'
    )


def xob_meta(guid, rel_path, mat_assigns):
    assigns_block = []
    for assign_id, src_mat, emat_ref in mat_assigns:
        assigns_block.append(
            f'    MaterialAssignClass "{{{assign_id}}}" {{\n'
            f'     SourceMaterial "{src_mat}"\n'
            f'     AssignedMaterial "{emat_ref}"\n'
            f'    }}'
        )
    assigns_str = "\n".join(assigns_block)
    return (
        f'MetaFileClass {{\n'
        f' Name "{{{guid}}}{rel_path}"\n'
        f' Configurations {{\n'
        f'  FBXResourceClass PC {{\n'
        f'   MaterialAssigns {{\n'
        f'{assigns_str}\n'
        f'   }}\n'
        f'   Common TXOCommonClass "{{86545BF5EB0733DA}}" : "{{0877E7C4BB2B2C9A}}Configs/System/ResourceTypes/PC/MeshObjectCommon.conf" {{\n'
        f'   }}\n'
        f'   ApplicationVendor "Blender Foundation"\n'
        f'   ApplicationName "Blender (stable FBX IO)"\n'
        f'   ApplicationVersion "5.3.1"\n'
        f'  }}\n'
        f'  FBXResourceClass XBOX_ONE : PC {{\n'
        f'   Common TXOCommonClass "{{1D11EB4BFAC85F24}}" : "{{9D5B6207F7628CE2}}Configs/System/ResourceTypes/XBOX_ONE/MeshObjectCommon.conf" {{\n'
        f'   }}\n'
        f'  }}\n'
        f'  FBXResourceClass XBOX_SERIES : PC {{\n'
        f'   Common TXOCommonClass "{{7820420373984FC0}}" : "{{DD9F02115C764647}}Configs/System/ResourceTypes/XBOX_SERIES/MeshObjectCommon.conf" {{\n'
        f'   }}\n'
        f'  }}\n'
        f'  FBXResourceClass PS4 : PC {{\n'
        f'   Common TXOCommonClass "{{29BD36E4583A9D45}}" : "{{53EC476BC921D99A}}Configs/System/ResourceTypes/PS4/MeshObjectCommon.conf" {{\n'
        f'   }}\n'
        f'  }}\n'
        f'  FBXResourceClass PS5 : PC {{\n'
        f'   Common TXOCommonClass "{{7E7C47806A065B02}}" : "{{F62AA8E7B8EA9D26}}Configs/System/ResourceTypes/PS5/MeshObjectCommon.conf" {{\n'
        f'   }}\n'
        f'  }}\n'
        f'  FBXResourceClass HEADLESS : PC {{\n'
        f'   Common TXOCommonClass "{{C24222B18FE90739}}" : "{{3A5B3356978039E8}}Configs/System/ResourceTypes/HEADLESS/MeshObjectCommon.conf" {{\n'
        f'   }}\n'
        f'  }}\n'
        f'  FBXResourceClass Xbox : PC {{\n'
        f'   Common TXOCommonClass "{{40140E2BF0EAC2D7}}" {{\n'
        f'   }}\n'
        f'  }}\n'
        f' }}\n'
        f'}}\n'
    )


def main():
    g = load_guids()
    rng = random.SystemRandom()

    def gid(key):
        if key not in g:
            while True:
                cand = "6B2E%012X" % rng.getrandbits(48)
                if cand not in g.values():
                    g[key] = cand
                    break
        return g[key]

    # 1. Bespoke Nano Banana 2K .edds.meta files (BCR + NMO)
    tex_refs = dict(PROJECT_TEX)
    for base in BESPOKE_TEX:
        bcr_rel = f"{MAT_DIR}{base}_BCR.edds"
        nmo_rel = f"{MAT_DIR}{base}_NMO.edds"
        bcr_g = gid(bcr_rel)
        nmo_g = gid(nmo_rel)
        write_text(bcr_rel + ".meta", bcr_edds_meta(bcr_g, bcr_rel))
        write_text(nmo_rel + ".meta", nmo_edds_meta(nmo_g, nmo_rel))
        tex_refs[f"{base}_BCR"] = f"{{{bcr_g}}}{bcr_rel}"
        tex_refs[f"{base}_NMO"] = f"{{{nmo_g}}}{nmo_rel}"

    # 2. All 12 shared .emat + .emat.meta files
    shared_mats = {
        "GZ_NestMat_Bark": ("0.76 0.72 0.66 1", tex_refs["Bark_BCR"], tex_refs["Bark_NMO"]),
        "GZ_NestMat_BarkPale": ("0.84 0.81 0.75 1", tex_refs["BarkPale_BCR"], tex_refs["BarkPale_NMO"]),
        "GZ_NestMat_TwigsDense": ("0.95 0.93 0.90 1", tex_refs["GZ_NestTex_TwigsDense_BCR"], tex_refs["GZ_NestTex_TwigsDense_NMO"]),
        "GZ_NestMat_Twigs": ("0.78 0.73 0.65 1", tex_refs["Twigs_BCR"], tex_refs["Twigs_NMO"]),
        "GZ_NestMat_GrassWoven": ("0.96 0.94 0.88 1", tex_refs["GZ_NestTex_GrassWoven_BCR"], tex_refs["GZ_NestTex_GrassWoven_NMO"]),
        "GZ_NestMat_Grass": ("0.90 0.84 0.69 1", tex_refs["Grass_BCR"], tex_refs["Grass_NMO"]),
        "GZ_NestMat_Wool": ("0.98 0.96 0.92 1", tex_refs["GZ_NestTex_WoolFleece_BCR"], tex_refs["GZ_NestTex_WoolFleece_NMO"]),
        "GZ_NestMat_Scrape": ("0.96 0.94 0.90 1", tex_refs["GZ_NestTex_RockyScrape_BCR"], tex_refs["GZ_NestTex_RockyScrape_NMO"]),
        "GZ_NestMat_Mud": ("0.84 0.78 0.68 1", tex_refs["Mud_BCR"], tex_refs["Mud_NMO"]),
        "GZ_NestMat_Whitewash": ("0.96 0.95 0.91 1", tex_refs["Whitewash_BCR"], tex_refs["Whitewash_NMO"]),
        "GZ_NestMat_Bone": ("0.94 0.91 0.84 1", tex_refs["Bone_BCR"], tex_refs["Bone_NMO"]),
        "GZ_NestMat_CavityDark": ("0.11 0.09 0.075 1", tex_refs["GZ_NestTex_TwigsDense_BCR"], tex_refs["GZ_NestTex_TwigsDense_NMO"]),
    }

    emat_refs = {}
    for mname, (col, bcr, nmo) in shared_mats.items():
        rel = f"{MAT_DIR}{mname}.emat"
        m_guid = gid(rel)
        emat_refs[mname] = f"{{{m_guid}}}{rel}"
        emat_body = (
            f'MatPBRBasic {{\n'
            f' Color {col}\n'
            f' Cull none\n'
            f' MetalnessScale 0\n'
            f' RoughnessScale 1\n'
            f' BCRMap "{bcr}"\n'
            f' NMOMap "{nmo}"\n'
            f'}}\n'
        )
        write_text(rel, emat_body)
        write_text(rel + ".meta", emat_meta(m_guid, rel))

    # 3. Per-nest .xob.meta + .et + .et.meta
    manifest = json.load(open(os.path.join(WORK, "manifest.json"), "r", encoding="utf-8"))
    for name, info in sorted(manifest.items()):
        xob_rel = f"{NEST_DIR}{name}.xob"
        xob_guid = gid(xob_rel)
        mat_assigns = []
        for mname in info["materials"]:
            aid = gid(f"{name}::assign::{mname}")
            mat_assigns.append((aid, mname, emat_refs[mname]))
        write_text(xob_rel + ".meta", xob_meta(xob_guid, xob_rel, mat_assigns))

        et_rel = f"{PREFAB_DIR}{name}.et"
        et_guid = gid(et_rel)
        ent_id = gid(f"{name}::EntityID")
        mo_id = gid(f"{name}::MeshObjectID")
        et_body = (
            f'GenericEntity {{\n'
            f' ID "{ent_id}"\n'
            f' components {{\n'
            f'  MeshObject "{{{mo_id}}}" {{\n'
            f'   Object "{{{xob_guid}}}{xob_rel}"\n'
            f'  }}\n'
            f' }}\n'
            f'}}\n'
        )
        write_text(et_rel, et_body)
        write_text(et_rel + ".meta", et_meta(et_guid, et_rel))

    save_guids(g)
    assert len(set(g.values())) == len(g), "Duplicate GUID detected!"
    print(f"INSTALLED_V2_OK | mats={len(shared_mats)} | bespoke_tex={len(BESPOKE_TEX)} | nests={len(manifest)} | total_guids={len(g)}")


if __name__ == "__main__":
    main()
