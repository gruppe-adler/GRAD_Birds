# Bird Nests — Ornithological Research & Asset Plan

Research and design specification for all 13 bird species in GRAD Birds. Barn swallows already have wall-mounted mud nests (`GZ_SwallowNest_A/B`); this document covers the remaining 12 species and the unified home-return behavior.

## Species Nest Matrix

| Species | Scientific Name | Nest Type | Outer Size (W × D × H) | Materials | Placement Mode | Home-Return Behavior |
|---|---|---|---|---|---|---|
| **Swallow** *(existing)* | *Hirundo rustica* | Half-cup mud & straw nest | 18 × 10 × 11 cm | Mud pellets, straw | `WALL_EAVE` (under eaves/corners) | Hover-flutter at rim (existing) |
| **Pigeon** | *Columba livia domestica* | Sparse, messy twig & straw platform | 28 × 28 × 8 cm | Coarse twigs, dry straw, guano-stained base | `LEDGE` (building ledges, roofs, alcoves) | Return to home nest, land & rest on platform |
| **Dove** | *Spilopelia senegalensis* | Flimsy, shallow flat twig saucer | 20 × 20 × 5 cm | Fine dry twigs, rootlets, sparse grass stems | `LEDGE` / `TREE_POLE` (ledges, wall tops, tree forks) | Return to home nest, land & sit on saucer |
| **Sparrow** | *Passer montanus* | Untidy domed grass & feather ball with side opening | 17 × 17 × 14 cm | Coarse dry grass, straw, weeds; thick feather/wool lining | `WALL_EAVE` (tucked under eaves, building crevices) | Return to home nest, perch at entrance/dome |
| **Crow** | *Corvus corone* | Sturdy, deep stick cup with mud-bound interior | 42 × 42 × 24 cm | Medium branches & twigs, mud-bound inner bowl, wool/grass lining | `TREE_POLE` (tree crowns, power pole cross-arms) | Return to home nest, land on rim/cup |
| **Magpie** | *Pica pica* | Iconic domed/roofed thorny stick fortress with side entry | 58 × 58 × 52 cm | Heavy thorny twig canopy/dome, mud-plastered cup, rootlet lining | `TREE_POLE` (tree crowns, tall shrubs/poles) | Return to home nest, perch at side entry/top |
| **Roller** | *Coracias garrulus* | Unlined cavity/burrow rim (earth bank or masonry hole) | 22 × 24 × 18 cm | Eroded clay/mud collar & dark cavity opening, sparse wood/debris chips | `WALL_EAVE` / `LEDGE` (walls, ruins, clay banks) | Return to home cavity, perch on entrance lip |
| **Kestrel** | *Falco tinnunculus* | Shallow gravel/dust scrape on ledge (no built stick nest) | 34 × 34 × 7 cm | Scraped rocky gravel, dust rim, scattered feathers, pellets & whitewash | `CLIFF` / `LEDGE` (cliff ledges, high ruin/tower ledges) | Return to home scrape after hovering/hunting |
| **Chough** | *Pyrrhocorax pyrrhocorax* | Bulky stick & heather cup thickly lined with sheep wool | 38 × 38 × 19 cm | Interlocking sticks, heather stems, roots; thick white sheep wool cup | `CLIFF` (cliff ledges, castle/ruin crevices) | Return to home nest on cliffs/castle |
| **Chukar** | *Alectoris chukar* | Concealed ground scrape lined with dry grass & feathers | 24 × 24 × 6 cm | Shallow dirt/pebble rim, dry grass blades, leaves, speckled feathers | `GROUND` (stony slopes, near rocks/ground) | Return to home scrape on foot or low flight |
| **Vulture** | *Gyps fulvus* | Wide, flat stick & grass cliff platform with whitewash | 92 × 92 × 26 cm | Thick weathered sticks, dry grass/straw center, heavy whitewash stain | `CLIFF` (high mountain cliff ledges) | Return to home cliff platform to roost/rest |
| **Eagle** | *Aquila chrysaetos* | Massive thick-branch eyrie piled over years | 150 × 150 × 70 cm | Heavy weathered branches/limbs, interlocking sticks, grass-lined top bowl | `CLIFF` (high mountain crags & cliff ledges) | Return to home eyrie after soaring/hunting |
| **BeardedVulture** | *Gypaetus barbatus* | Massive stick-and-wool cliff cave nest with sheep bones | 155 × 155 × 62 cm | Heavy branches, thick matted sheep/goat wool cup, bleached sheep bones | `CLIFF` (sheltered mountain cliff ledges/overhangs) | Return to home eyrie (especially after carrying bones) |

## Material & Photogrammetry Sculpting Architecture (v2)
- **Zero low-texel baked atlases:** All 12 new nests use **multi-material slots** referencing full `2048×2048` seamless PBR `.emat` materials (`>= 1500–5000+ px/m` in first-person view).
- **Bespoke Nano Banana 2K Photogrammetry PBR Scans (`Assets/Animals/Birds/Nests/Data/`):**
  - `GZ_NestTex_WoolFleece_BCR/NMO` — raw unwashed sheep wool curls, goat hair, and downy bird feathers
  - `GZ_NestTex_TwigsDense_BCR/NMO` — densely tangled lichen-flecked dry twigs and dark organic crevices
  - `GZ_NestTex_GrassWoven_BCR/NMO` — tightly interwoven fine dry golden grass blades and frayed straw fibers
  - `GZ_NestTex_RockyScrape_BCR/NMO` — arid limestone gravel chips, dusty soil, tiny feathers, and whitewash flecks
  - Packed via `Docs/birds/generator/nests/make_pbr_maps.py` with periodic FFT seamless wrap, 3-octave Scharr height-to-Normal (DirectX green-down), multi-scale cavity AO, and calibrated dielectric Roughness.
- **Shared Enfusion `.emat` Material Library (`Assets/Animals/Birds/Nests/Data/`):**
  1. `GZ_NestMat_Bark` — dark weathered poplar deadwood (`Bamiyan_PoplarBark`)
  2. `GZ_NestMat_BarkPale` — sun-bleached pale mountain deadwood (`GZ_Poplar_Bark_VarB`)
  3. `GZ_NestMat_TwigsDense` — tangled twigs core (`GZ_NestTex_TwigsDense`)
  4. `GZ_NestMat_Twigs` — individual fine twigs & heather stems (`ClayLayer_Stems`)
  5. `GZ_NestMat_GrassWoven` — woven inner grass cup (`GZ_NestTex_GrassWoven`)
  6. `GZ_NestMat_Grass` — individual curved dry grass & straw stalks (`ClayLayer_Rush`)
  7. `GZ_NestMat_Wool` — sculpted raw sheep wool & feather bed (`GZ_NestTex_WoolFleece`)
  8. `GZ_NestMat_Scrape` — feathered rocky gravel & limestone scrapes (`GZ_NestTex_RockyScrape`)
  9. `GZ_NestMat_Mud` — stratified eroded clay burrow (`DirtWallLayer_Mud`)
  10. `GZ_NestMat_Whitewash` — chalky guano crust (`CliffLayer_SandCream` + `CliffLayer_Sand_NMO`)
  11. `GZ_NestMat_Bone` — weathered sheep bones (`GZ_Bone_Sheep`, imported directly from `GZ_Bone_Sheep.fbx` + sculpted curved ribs)
  12. `GZ_NestMat_CavityDark` — deeply shadowed recessed cavity interior (Magpie, Sparrow, Roller)
- **Advanced Sculpting:** Multi-octave fBM organic cores (zero smooth geometric bowl rims), continuous sculpted billowy fleece beds (zero marshmallow spheres), curved forked/thorny branches with radial-UV tapered tips, Voronoi-bisected fractured limestone rocks, sculpted 3D feathers, and triplanar-mapped deep carved burrow/dome cavities.
- **LODs:** Each nest exports `LOD0` (hero close-up photogrammetry detail), `LOD1`, `LOD2`, and `LOD3` (lightweight distant silhouette).
- **Origin Convention:**
  - `WALL_EAVE` nests (Swallow, Sparrow, Roller): origin at back center on the wall, `+Z` (Enfusion) / `+Y` (Blender) pointing away from the wall.
  - All horizontal/resting nests (`LEDGE`, `TREE_POLE`, `CLIFF`, `GROUND`): origin at bottom center resting on the support surface (`Z = 0` in Blender, `Y = 0` in Enfusion), with a defined perch/sit height offset (`m_fNestSitHeight`) so birds land cleanly inside the cup or on the rim.
