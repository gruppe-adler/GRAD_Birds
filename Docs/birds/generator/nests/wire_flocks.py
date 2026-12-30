"""
wire_flocks.py
Wires all 12 non-swallow GZ_BirdFlock_*.et prefabs with their authentic nest
prefab, placement mode (GZ_ENestMode), count, per-support cap, radius, spacing,
sit height, home-return probability, and m_bNestHover = 0.
Leaves GZ_BirdFlock_Swallow.et completely untouched.
"""
import json
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
ADDON = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
PREFAB_DIR = os.path.join(ADDON, "Prefabs", "Animals", "Birds")
GUIDS = json.load(open(os.path.join(HERE, "nest_guids.json"), "r", encoding="utf-8"))

# GZ_ENestMode: 0=WALL_EAVE, 1=LEDGE, 2=TREE_POLE, 3=CLIFF, 4=GROUND
# Species -> dict of attributes to set on GZ_BirdFlock_<Species>.et
CONFIG = {
    "Pigeon": dict(
        nest="GZ_Nest_Pigeon", m_iNests=8, m_iNestsPerHouse=3, m_fNestRadius=85,
        m_eNestMode=1, m_fNestApart=1.2, m_fNestSitHeight=0.035, m_fNestReturnShare=0.40, m_bNestHover=0,
    ),
    "Dove": dict(
        nest="GZ_Nest_Dove", m_iNests=4, m_iNestsPerHouse=2, m_fNestRadius=75,
        m_eNestMode=1, m_fNestApart=2.5, m_fNestSitHeight=0.025, m_fNestReturnShare=0.45, m_bNestHover=0,
    ),
    "Sparrow": dict(
        nest="GZ_Nest_Sparrow", m_iNests=6, m_iNestsPerHouse=3, m_fNestRadius=60,
        m_eNestMode=0, m_fNestApart=1.0, m_fNestSitHeight=-0.065, m_fNestReturnShare=0.35, m_bNestHover=0,
    ),
    "Crow": dict(
        nest="GZ_Nest_Crow", m_iNests=3, m_iNestsPerHouse=1, m_fNestRadius=120,
        m_eNestMode=2, m_fNestApart=8.0, m_fNestSitHeight=0.125, m_fNestReturnShare=0.50, m_bNestHover=0,
    ),
    "Magpie": dict(
        nest="GZ_Nest_Magpie", m_iNests=2, m_iNestsPerHouse=1, m_fNestRadius=85,
        m_eNestMode=2, m_fNestApart=10.0, m_fNestSitHeight=0.26, m_fNestReturnShare=0.55, m_bNestHover=0,
    ),
    "Roller": dict(
        nest="GZ_Nest_Roller", m_iNests=1, m_iNestsPerHouse=1, m_fNestRadius=90,
        m_eNestMode=0, m_fNestApart=6.0, m_fNestSitHeight=-0.075, m_fNestReturnShare=0.50, m_bNestHover=0,
    ),
    "Kestrel": dict(
        nest="GZ_Nest_Kestrel", m_iNests=1, m_iNestsPerHouse=1, m_fNestRadius=130,
        m_eNestMode=3, m_fNestApart=15.0, m_fNestSitHeight=0.025, m_fNestReturnShare=0.55, m_bNestHover=0,
    ),
    "Chough": dict(
        nest="GZ_Nest_Chough", m_iNests=6, m_iNestsPerHouse=2, m_fNestRadius=140,
        m_eNestMode=3, m_fNestApart=3.0, m_fNestSitHeight=0.105, m_fNestReturnShare=0.45, m_bNestHover=0,
    ),
    "Chukar": dict(
        nest="GZ_Nest_Chukar", m_iNests=3, m_iNestsPerHouse=1, m_fNestRadius=55,
        m_eNestMode=4, m_fNestApart=5.0, m_fNestSitHeight=0.022, m_fNestReturnShare=0.35, m_bNestHover=0,
    ),
    "Vulture": dict(
        nest="GZ_Nest_Vulture", m_iNests=3, m_iNestsPerHouse=1, m_fNestRadius=200,
        m_eNestMode=3, m_fNestApart=12.0, m_fNestSitHeight=0.155, m_fNestReturnShare=0.65, m_bNestHover=0,
    ),
    "Eagle": dict(
        nest="GZ_Nest_Eagle", m_iNests=1, m_iNestsPerHouse=1, m_fNestRadius=200,
        m_eNestMode=3, m_fNestApart=25.0, m_fNestSitHeight=0.48, m_fNestReturnShare=0.70, m_bNestHover=0,
    ),
    "BeardedVulture": dict(
        nest="GZ_Nest_BeardedVulture", m_iNests=1, m_iNestsPerHouse=1, m_fNestRadius=200,
        m_eNestMode=3, m_fNestApart=25.0, m_fNestSitHeight=0.42, m_fNestReturnShare=0.70, m_bNestHover=0,
    ),
}

KEYS = [
    "m_iNests", "m_iNestsPerHouse", "m_fNestRadius",
    "m_eNestMode", "m_fNestApart", "m_fNestSitHeight",
    "m_fNestReturnShare", "m_bNestHover",
]


def patch_et(path, cfg):
    text = open(path, "r", encoding="utf-8").read()
    nest_name = cfg["nest"]
    et_rel = f"Prefabs/Animals/Birds/{nest_name}.et"
    et_guid = GUIDS[et_rel]
    nest_ref = f"{{{et_guid}}}{et_rel}"

    # Remove any prior nest attributes cleanly
    for k in KEYS:
        text = re.sub(rf"(?m)^ {k} [^\n]*\n", "", text)
    text = re.sub(r"(?ms)^ m_aNestModels \{[^}]*\}\n", "", text)

    block = (
        f" m_iNests {cfg['m_iNests']}\n"
        f" m_iNestsPerHouse {cfg['m_iNestsPerHouse']}\n"
        f" m_fNestRadius {cfg['m_fNestRadius']}\n"
        f" m_aNestModels {{\n"
        f"  \"{nest_ref}\"\n"
        f" }}\n"
        f" m_eNestMode {cfg['m_eNestMode']}\n"
        f" m_fNestApart {cfg['m_fNestApart']}\n"
        f" m_fNestSitHeight {cfg['m_fNestSitHeight']}\n"
        f" m_fNestReturnShare {cfg['m_fNestReturnShare']}\n"
        f" m_bNestHover {cfg['m_bNestHover']}\n"
    )

    # Insert just before closing brace of root entity
    idx = text.rfind("}")
    assert idx != -1, f"No closing brace in {path}"
    new_text = text[:idx] + block + text[idx:]
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(new_text)


def main():
    for species, cfg in CONFIG.items():
        path = os.path.join(PREFAB_DIR, f"GZ_BirdFlock_{species}.et")
        assert os.path.exists(path), f"Missing {path}"
        patch_et(path, cfg)
        print(f"WIRED GZ_BirdFlock_{species}.et -> {cfg['nest']} (mode={cfg['m_eNestMode']}, count={cfg['m_iNests']})")


if __name__ == "__main__":
    main()
