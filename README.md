# GRAD Birds

![GRAD Birds — 13 Species](Docs/birds/avatars/GRAD_Birds_Avatars_PR.png)

Ambient addon for **Arma Reforger**. It replaces fixed-curve ambient birds with 13 species of custom-modeled, animated, and voiced birds featuring natural flocking, perching, nesting, carrion feeding, ballistics/hit reactions, and Game Master support on any terrain.

---

## Screenshots

| | |
|:---:|:---:|
| ![Bearded vulture above the Bamiyan valley](Docs/screenshots/bearded_vulture.jpg)<br>*Bearded vulture above the Bamiyan valley* | ![Flock of red-billed choughs](Docs/screenshots/chough_flock.jpg)<br>*Flock of red-billed choughs* |
| ![Tree sparrows on a power line](Docs/screenshots/sparrows_powerline.jpg)<br>*Tree sparrows on a power line* | ![Barn swallow under a roof](Docs/screenshots/barn_swallow.jpg)<br>*Barn swallow under a roof* |
| ![Griffon vulture over a base](Docs/screenshots/griffon_vulture.jpg)<br>*Griffon vulture over a base* | ![Crows and magpies gather around a fallen soldier](Docs/screenshots/crows_magpies_carrion.jpg)<br>*Crows and magpies gather around a fallen soldier* |

---

## Species Roster (13 Species)

| Prefab (`GZ_BirdFlock_*`) | Species | Scientific Name | Behavior & Habitat | Nesting |
|---|---|---|---|---|
| `Pigeon` | Rock Pigeon | *Columba livia* | Cohesive village flocks, rooftops, powerlines, courtyards | Sparse twig ledge platform |
| `Dove` | Laughing Dove | *Spilopelia senegalensis* | Independent pairs/groups, courtship climbs & glides, wires | Shallow twig ledge saucer |
| `Sparrow` | Tree Sparrow | *Passer montanus* | Chattering hopping troops, wire rows, dust baths | Domed grass nest under eaves |
| `Swallow` | Barn Swallow | *Hirundo rustica* | Wire perches, fast low skimming flights, mobbing; nests and flies inside barns | Mud half-cup under eaves and on barn walls inside |
| `Crow` | Carrion Crow | *Corvus corone* | Patrols poles/fields, sentry watch, raptor mobbing, carrion | Deep stick cup in trees/poles |
| `Magpie` | Eurasian Magpie | *Pica pica* | Territorial hopping pairs, long tail, mobbing, carrion | Domed thorny stick nest |
| `Roller` | European Roller | *Coracias garrulus* | Wire perches, beetle sallies, acrobatic rolling displays | Wall/bank cavity rim |
| `Kestrel` | Common Kestrel | *Falco tinnunculus* | Dimorphic male/female, wind-hovering hunts, prey stoops | Bare gravel cliff/ledge scrape |
| `Chough` | Red-billed Chough | *Pyrrhocorax pyrrhocorax* | Acrobatic cliff flocks, wing-folded plunges, sentry watch | Wool-lined cliff stick cup |
| `Chukar` | Chukar Partridge | *Alectoris chukar* | Ground-running coveys, dust baths, explosive low flush | Sheltered stony ground scrape |
| `Vulture` | Griffon Vulture | *Gyps fulvus* | High thermal soaring, descends in hierarchy to carrion | Wide whitewashed cliff platform |
| `Eagle` | Golden Eagle | *Aquila chrysaetos* | Solitary ridge soaring, dives on prey species, carrion | Massive multi-year cliff eyrie |
| `BeardedVulture` | Bearded Vulture | *Gypaetus barbatus* | Slope contour soaring, carries and drops sheep bones | Wool-and-bone cliff eyrie |

---

## Capabilities

- **Natural Flight & Ground Simulation**
  - Neighbour-based boid steering, thermal soaring, hovering, rolling dives, prey stoops, raptor mobbing, dust baths, and sentry watch.
  - Automatic perching on powerlines (`GZ_BirdWires`) on any terrain — baked Workbench lines and streamed vanilla lines alike — plus lanterns and lamp posts, poles, rooftops, ledges, and terrain, with biomechanically driven walking/hopping (`GZ_BirdLegs`), articulated toe gripping (`GZ_BirdGrip`), smooth wing-folding, stretching and flapping on the ground and on wires (`GZ_BirdFolds`), and head/tail/wingtip air response (`GZ_BirdPose`).
  - Dynamic carrion hierarchy (`GZ_BirdCarrion`): crows, magpies, vultures, and eagles discover fallen players/AI outdoors, circle overhead, land in rank order, and feed.
- **Procedural Nests & Homing**
  - 13 species-accurate multi-material PBR nest prefabs placed automatically on eaves, ledges, trees/poles, cliff crags, or ground scrapes (`GZ_BirdNests`) with zero manual placement required.
  - Barn swallows nest **inside barns**: the search finds the opening in the barn walls, checks it is wide enough for the wings (a ball trace, like the bats of GRAD Zuhak measure their rooms), places nests on the inner walls under the roof, and the birds fly in and out through the opening.
  - Birds claim persistent home nests and return to roost or hover-visit between flights.
- **Game Master & World Editor Integration**
  - 13 editable Game Master modules under **Systems** (`PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_*.et`) with head-only species portrait tiles, 3D world/map icons, hover tooltips, and custom double-click properties dialog — including a **Populate Terrain** switch that spreads configurable flocks over the whole map from one module (village species at houses, wild species over open land) and a **Mark Spots** debug checkbox for missing-seat hunts.
  - Live-editable attributes (replicated in multiplayer): **Bird Count**, **Roam Radius**, **Home Nests**, **Nest Return Tendency**, **Flee Distance**, **Call Interval**, **Flight Style**, and **Independent Rhythm**.
- **Audio & Ballistics**
  - Species-specific calls and songs with audio-driven animated beaks (`GZ_BirdBeak`), plus state- and distance-gated wingbeat, takeoff, and landing audio — quiet at distance, audible up close (~9–12 m) or when startled, with heavy close-pass feather rattling for vultures and eagles.
  - Gunshot, explosion, vehicle, and rotor hit detection (`GZ_BirdHits`): grazing bumps trigger panicked flight with feather trails; kills leave falling bodies; direct high-energy bursts scatter wind-drifted feathers, flesh, blood and torn wings, tails and heads. A player's hits are decided on their own machine and passed on by the server.
  - Perch and flight droppings decals (`GZ_BirdDroppings`, capped and auto-cleaned).
- **Performance & Multiplayer Design**
  - The server decides: waypoints, frights, take-offs, landing places, special flights, steps on the ground, calls and hits. Players' machines only steer, animate and play sounds, so everybody sees the same birds do the same things. Positions are not streamed, only decisions.
  - The server simulates a flock only while a player is near it, without models on a dedicated server.
  - Distance-based spawn/despawn per species (220 m for sparrows up to 1,200 m for vultures) and frustum-aware update throttling.

---

## Quick Usage

1. **Add Dependency:** Add `GRAD_Birds` (`6B311554E0050E15`) to your scenario or terrain `addon.gproj`.
2. **Place Flocks:**
   - **World Editor:** Drag any `Prefabs/Animals/Birds/GZ_BirdFlock_<Species>.et` onto the terrain (its position defines the flock's home territory).
   - **Game Master:** Open the **Systems** browser, place any `Bird: <Species>` module, and double-click it to tune count, roam radius, nesting, and flight behavior live — or tick **Populate Terrain** on one module and it fills the whole map with flocks, no hand placement needed.
3. **Optional — Disable Vanilla Flocks:** Set `MaxActiveAnimals 0` on `AIBirdManagerComponent` inside `SCR_AIWorld` to replace default engine birds completely.
4. **Test Worlds:** Open `worlds/bird_species_tests.ent` (all 13 species showcased around a test powerline) or `worlds/bird_tests.ent` on Arland.

---

## Documentation & Licensing

- **Technical Architecture & Asset Pipeline:** [Docs/birds/README.md](Docs/birds/README.md) · [Docs/birds/Nests_Research.md](Docs/birds/Nests_Research.md)
- **Changelog:** [CHANGELOG.md](CHANGELOG.md)
- **Species Avatars & PR Assets:** [Docs/birds/avatars/](Docs/birds/avatars/)
- **License:** [Arma Public License (APL)](LICENSE): share and adapt with credit, non-commercial, Arma games only. Third-party material keeps its own license.
- **Third-Party Credits & Licenses:** [THIRD_PARTY_ASSETS.md](THIRD_PARTY_ASSETS.md)
