13 species of custom-modeled, animated, and voiced birds featuring natural flocking, perching, nesting, carrion feeding, ballistics/hit reactions, and Game Master support on any terrain.

----


Questions: Gruppe Adler Discord: https://discord.gg/ZDqp45q

Features

- **Natural Flight & Ground Simulation**
  - Neighbour-based boid steering, thermal soaring, hovering, rolling dives, prey stoops, raptor mobbing, dust baths, and sentry watch.
  - Automatic perching on powerlines (`GZ_BirdWires`), poles, rooftops, ledges, and terrain — with biomechanically driven walking/hopping (`GZ_BirdLegs`), articulated toe gripping (`GZ_BirdGrip`), smooth wing-folding (`GZ_BirdFolds`), and head/tail/wingtip air response (`GZ_BirdPose`).
  - Dynamic carrion hierarchy (`GZ_BirdCarrion`): crows, magpies, vultures, and eagles discover fallen players/AI outdoors, circle overhead, land in rank order, and feed.
- **Procedural Nests & Homing**
  - 13 species-accurate multi-material PBR nest prefabs placed automatically on eaves, ledges, trees/poles, cliff crags, or ground scrapes (`GZ_BirdNests`) with zero manual placement required.
  - Birds claim persistent home nests and return to roost or hover-visit between flights.
- **Game Master & World Editor Integration**
  - 13 editable Game Master modules under **Systems** (`PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_*.et`) with head-only species portrait tiles, 3D world/map icons, hover tooltips, and custom double-click properties dialog.
  - Live-editable attributes (replicated in multiplayer): **Bird Count**, **Roam Radius**, **Home Nests**, **Nest Return Tendency**, **Flee Distance**, **Call Interval**, **Flight Style**, and **Independent Rhythm**.
- **Audio & Ballistics**
  - Species-specific calls and songs with audio-driven animated beaks (`GZ_BirdBeak`), plus state- and distance-gated wingbeat, takeoff, and landing audio — quiet at distance, audible up close (~9–12 m) or when startled, with heavy close-pass feather rattling for vultures and eagles.
  - Gunshot, explosion, vehicle, and rotor hit detection (`GZ_BirdHits`): grazing bumps trigger panicked flight with feather trails; kills leave falling bodies; direct high-energy bursts scatter wind-drifted feathers. A player's hits are decided on their own machine and passed on by the server.
  - Perch and flight droppings decals (`GZ_BirdDroppings`, capped and auto-cleaned).
- **Performance & Multiplayer Design**
  - The server decides: waypoints, frights, take-offs, landing places, special flights, steps on the ground, calls and hits. Players' machines only steer, animate and play sounds, so everybody sees the same birds do the same things. Positions are not streamed, only decisions.
  - The server simulates a flock only while a player is near it, without models on a dedicated server.
  - Distance-based spawn/despawn per species (220 m for sparrows up to 1,200 m for vultures) and frustum-aware update throttling.


Credits

- 3D Models (CC BY 4.0 — https://creativecommons.org/licenses/by/4.0/):
  - "Crow" by zixisun02 (https://sketchfab.com/3d-models/crow-45a169ef98804f06a9b7a4af1a04d6f9) — resized, rigged to base-game skeleton, LODs generated, darkened; modified into Red-billed Chough with curved red bill and red legs.
  - "Eurasian Magpie" by Fayer Wildlife 3D / faerbogdan99 (https://sketchfab.com/3d-models/eurasian-magpie-e3c0111732f04153b696bffd13169e70) — resized, rigged to base-game skeleton, LODs generated, minor brightness/eye adjustments.
- PBR Surface Textures: Poly Haven (CC0 1.0 — https://creativecommons.org/publicdomain/zero/1.0/).
- Bird Voices & Wing Audio: Generated with elevenlabs.io (non-commercial use).
- Base skeletons, animations, and vanilla audio references: Bohemia Interactive (Arma Reforger).


License

Arma Public License (APL): https://www.bohemia.net/community/licenses/arma-public-license
The third-party material named under Credits keeps its own license.
