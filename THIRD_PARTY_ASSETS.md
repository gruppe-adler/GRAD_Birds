# Third-Party Assets & Licenses — GRAD Birds

This document tracks the provenance and license of all third-party assets shipped in or referenced by **GRAD Birds** (`GRAD_Birds`).

---

## 1. Sketchfab Models — CC BY 4.0 (Attribution Required)

- **License URL:** https://creativecommons.org/licenses/by/4.0/
- **Terms:** Free to use, modify, and redistribute with author credit, license link, and statement of modifications. **Include these credits on every Workshop release page.**

All files are in `Assets/Animals/Birds/Models` and `Assets/Animals/Birds/Data` (`<name>_Body_{BCR,NMO}`). Both models were modified (2026-12-28): resized, rigged to the base-game pigeon skeleton, reduced to five LODs, and textures repacked into Enfusion BCR/NMO.

| Used For | Model | Author | Changes |
|---|---|---|---|
| `GZ_Bird_Crow_Sit`, `GZ_Bird_Chough_Sit` | ["Crow"](https://sketchfab.com/3d-models/crow-45a169ef98804f06a9b7a4af1a04d6f9) | [zixisun02](https://sketchfab.com/zixisun51) | Darkened. Chough: slim curved bill, bill and legs recoloured red |
| `GZ_Bird_Magpie_Sit` | ["Eurasian Magpie"](https://sketchfab.com/3d-models/eurasian-magpie-e3c0111732f04153b696bffd13169e70) | [Fayer Wildlife 3D (faerbogdan99)](https://sketchfab.com/faerbogdan99) | Slightly brightened, eye ring darkened |

---

## 2. Poly Haven — CC0 1.0 Universal (Public Domain)

- **License URL:** https://creativecommons.org/publicdomain/zero/1.0/

| Addon Path | Local Texture Stems | Poly Haven Asset ID |
|---|---|---|
| `Assets/Animals/Birds/Nests` | `GZ_SwallowNest_{A,B}_{BCR,NMO}` | `brown_mud_02`, `clay_plaster` |
| `Assets/Animals/Birds/Nests/Data` | `GZ_NestTex_Grass_{BCR,NMO}` | `tatami_mat_borderless` |
| `Assets/Animals/Birds/Nests/Data` | `GZ_NestTex_Twigs_{BCR,NMO}` | `thatch_roof_angled` |
| `Assets/Animals/Birds/Nests/Data` | `GZ_NestTex_Whitewash_{BCR,NMO}` | `sandy_gravel_02` |
| `Assets/Animals/Birds/Nests/Data` | `GZ_NestTex_Mud_{BCR,NMO}` | `clay_block_wall` |
| `Assets/Animals/Birds/Nests/Data` | `GZ_NestTex_Bark_{BCR,NMO}` | `bark_willow` |
| `Assets/Animals/Birds/Nests/Data` | `GZ_NestTex_BarkPale_{BCR,NMO}` | `bark_willow_02` |
| `Assets/Animals/Birds/Bone` | `GZ_Bone_Sheep_{BCR,NMO}` | `rock_boulder_dry` |

---

## 3. Audio — ElevenLabs

| Addon Path | Files | Source / License |
|---|---|---|
| `Sounds/Animals/Birds/Samples` | 72 files `GZ_Bird_*.wav` (`GZ_Bird_*.acp`) | **ElevenLabs** (AI sound effects generator, generated & supplied 2026-12-28; denoised, trimmed, converted to mono, level-matched via `Docs/birds/generator/soundclean.py`; original download names in `Docs/birds/generator/sound_sources.json`). Pay-as-you-go / free plan terms: non-commercial use, credit `elevenlabs.io` on release/Workshop page. |
| `Sounds/Animals/Birds/Samples` | 28 files `GZ_Bird_Wing{Small,Medium,Large}_NN.wav` (`GZ_Bird_Wings.acp`) | **ElevenLabs** (generated & supplied 2026-12-29; cut into single wing beats, slowed for medium/large species, mono, level-matched via `Docs/birds/generator/wings/cut.py`). Same attribution terms as above. |

---

## 4. In-House & AI-Generated Artwork (Project-Owned)

- **Bird flying/sitting/landing textures** (`Assets/Animals/Birds/Data`), **feathers** (`Assets/Animals/Birds/Feathers`), **droppings** (`Assets/Animals/Birds/Droppings`), **bespoke nest PBR maps** (`GZ_NestTex_{WoolFleece,TwigsDense,GrassWoven,RockyScrape}_{BCR,NMO}`), and **all 13 species head-only avatars & Game Master tiles** (`Docs/birds/avatars/GZ_BirdAvatar_*.png`, `Docs/birds/avatars/GRAD_Birds_Avatars_PR.png`, `UI/Textures/EditorPreviews/Birds/GZ_BirdFlock_*.{tif,edds}`): generated in-house with Google Gemini (Nano Banana) and standardized/composited in Blender (`Docs/birds/generator/`).

---

## 5. Bohemia Interactive Base Game — Arma Reforger Tools EULA

- **License URL:** https://www.bohemia.net/community/game-content-usage-rules
- Referenced by GUID only (not redistributed as binaries) from `ArmaReforger` (`58D0FB3206B6F859`): pigeon & gull skeletons/prefabs/animations, `Water_Drop.xob`, `MeatLeg_01_*`, blood/dust particle materials, vanilla Crow/Magpie/Pigeon audio samples, `ST_Rubber_Aged01_1m_BCR.edds`, and `EmptyArland.ent`.
