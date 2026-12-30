# Birds

Standalone ambient birds for Arma Reforger in place of the game's flocks, which follow a fixed curve. Models and animations are the game's
pigeon and herring gull; plumage, proportions and behaviour are ours. All kinds except the feral pigeon have models of their own on
the game's skeletons.

## Placing birds

Drag a `Prefabs/Animals/Birds/GZ_BirdFlock_<kind>.et` into the world. Its position is the birds' home.

| Prefab | Bird | What it does | Where |
|---|---|---|---|
| `Pigeon` | feral pigeon, 28 | flock that turns together, sometimes on a powerline | villages, ruins, mosque |
| `Dove` | laughing dove, 6 | each on its own, walks and pecks, sits on wires | villages, orchards |
| `Sparrow` | tree sparrow, 14 | hops, sits in rows, short flights | hedges, yards |
| `Swallow` | barn swallow, 16 | sits only on wires, hunts low and fast | near powerlines, water |
| `Crow` | carrion crow, 5 | walks and hops, sits on poles | fields, roads |
| `Magpie` | magpie, 2 | always hopping, long tail | gardens, trees |
| `Roller` | European roller, 1 | waits on a wire, drops to the ground for a moment | open land with powerlines |
| `Kestrel` | kestrel, 1, male or female | stands in the air, dives on mice, sits on poles | slopes, fields |
| `Chough` | red-billed chough, 16 | flock along cliffs | cliffs, castle |
| `Chukar` | chukar partridge, 9 | runs from people, flies off low when pressed and lands further away | stony slopes |
| `Vulture` | griffon vulture, 5 | circles high on still wings, comes down only to feed | mountains |
| `Eagle` | golden eagle, 1 | circles lower and alone, dives at chukars and doves, rests on poles | mountains |
| `BeardedVulture` | bearded vulture, 1 | follows the slopes, rests on the ground; the national symbol | mountains |

`worlds/bird_species_tests.ent` has one flock of every kind around a small powerline. In play mode it starts in the Game Master
camera beside the line; Y closes and opens it.

To disable the game's built-in flocks on a terrain, set `MaxActiveAnimals 0` on the `AIBirdManagerComponent` of `SCR_AIWorld`.

Bird models exist only on each player's machine and only near the camera; the server decides what the birds do (see Multiplayer below). Measured on the real map (diagnostic build, 2026-12-28): about
200 birds in reach in a village cost 2.4 to 3.4 ms per frame, 40 in the mountains 0.7 ms. `GZ_BirdFlock.IsDue` sets how often a bird
is moved: in every frame only when it is close and in view, 4 to 8 times a second behind the camera. Without it the villages cost 8 to 10 ms.
People come from one list (`GZ_BirdPeople`); no flock searches the world for them.

## Habits

`Habits` on the flock is a set of flags; `species.py` holds what each kind has.

| Flag | What happens |
|---|---|
| `COURT` | bows before another bird; steep climb and long glide (dove) |
| `TUMBLE` | climbs, stalls and comes down rocking from side to side (roller), see **Rolling** |
| `PLUNGE` | drops out of the flock with closed wings (chough) |
| `STRIKE` | kestrel: from hovering onto the ground; eagle: at birds with `PREY` |
| `SALLY` | from the wire to the ground and back (roller) |
| `MOB` | chases birds of prey (crow, magpie, swallow) |
| `SKIM` | hunts just above the ground (swallow) |
| `DUST` | dust baths, the others join in (sparrow, chukar) |
| `SENTRY` | one bird keeps watch, the watch changes every 30 s (crow, chough, chukar) |
| `CONTOUR` | follows the slopes (bearded vulture) |
| `BONES` | drops bones to break them; needs a model in `Bone`: `GZ_Bone_Sheep` (bearded vulture). It hangs in the feet, `CARRY_*` are the angles of the legs |
| `PREY` | flees from birds of prey |

**Dead people.** `GZ_BirdCarrion.c` remembers where players and AI die. Kinds with a `Carrion Radius` find a body under the open sky,
circle over it and land one after the other. The kind with the higher `Carrion Rank` eats, the others wait at a distance. The first
come after `Carrion Delay`: magpie and crow within a minute, vultures after one, eagle and bearded vulture after two to four.
Nobody stands inside another bird: a place at the body is taken only if the whole length of the bird fits beside those already there, of all flocks (`HasRoom`),
and on the way there it stops before it pushes into one (`PushesInto`). Who finds no place waits in a ring around the body. The one that pushes another aside
raises its wings and gapes (`m_fThreat`).

**On wires, poles and the ground** birds turn and tilt their heads in jerks, look up and down and comb their feathers. The voice of a flock
comes mostly from a sitting bird, which raises its head and sings; on a wire another one often answers. `Call Pause` sets how often.

**In the air** the head stays level while the body banks, the tail fans and twists to steer, and the wing tips bend with the load and
flutter in the wind (up to 70 m from the camera).

**Droppings.** `GZ_BirdDroppings.c` lets a drop fall now and then and leaves a decal, on walls a streak. At most 180 marks within 60 m of
the camera, each for 15 minutes; perches that have been used have some older marks below them. `Dropping Time` 0 switches it off for a flock.

**Swallow nests.** `GZ_BirdNests.c` puts up to `m_iNests` mud nests at the houses around a flock, when a player comes near. The places of the 115
kinds of houses on the map are in `GZ_BirdNestPlaces.c`: 547 places at 40 kinds, tested against the walls and roofs that are **drawn**, because many houses
have collision where nothing is to be seen, and nests hung in the air there. For houses that are not in the list it feels
from outside to the wall and up to the roof: the nest hangs right below a roof, in a corner if there is one, at least 2.5 m above the ground, stairs and
balconies. Nothing has to be placed and nothing is stored in the world. The position of the house is the seed, so all players see the same nests.
Swallows in the air fly there, flutter at the rim for a moment and leave; droppings gather below. `m_iNests 0` switches it off (all other kinds).
`FALSE_ROOFS` lists models whose collision does not match what is to be seen: there nests hung on bare walls or in the air. If one looks wrong, switch on
`m_bLog` (it prints each place and the model of the roof above it) and add the model there. The nests (`Assets/Animals/Birds/Nests`) come from `generator/nests`; the prefabs
`GZ_SwallowNest_A/B` can also be placed by hand: origin on the wall, Z away from it. New houses: `generator/nests/list.sh` (all places the search finds, in
an own game), `models.py` (their models), `verify.py +` (test against the drawn triangles), `genplaces.py` (the script).

## Powerlines

`GZ_BirdWires.c` reads the cables when the game creates a power pole (`SCR_PowerPole`), because scripts cannot ask a finished
`PowerlineEntity` for them. Birds find wires and poles within `Perch Radius` of their home, on their own.

The game picks a random sag for every cable and lets it swing in the wind; neither can be read. This addon therefore overrides
`HV_03_powerline_wire.emat` and `WoodenSmall_01_powerline.emat` with a fixed sag of 7 cm per metre and no swing.
**When these values change, change `GZ_BirdWires.SagOf` too**, or the birds sit next to the wire. Birds do not use wires with
another material until it is added there (its minimum and maximum sag must be equal).

The generator leans poles by up to 4 degrees, so the top is not above the foot: birds look for their place along the pole's own
axis, on the top or a cross-arm, and only take it when both feet stand on something. `Foot Ahead` is how far the feet are in front
of the bird's origin at size 1 (5.2 cm for the pigeon; eagle and vultures 12.5, magpie 4.8, kestrel 4.3). A wrong value puts the
feet beside the wire.

Curve: straight line between the ends minus `2 * sag * length * u * (1 - u)`.

## Steps, hops, pecking

`GZ_BirdPose.c` turns bones on top of the game's idle animation. It also gives each kind its wing, tail and head proportions.
The simpler models of the game's birds lose the outer wing bones, so a sitting bird would let its wings hang: sitting birds
keep the detailed model up to 40 m. Birds with a sitting model do not need this. When a bird turns its head, the neck takes 45 %.

**Walking.** `GZ_BirdLegs.c`: a foot stays where it stands while the body moves over it, the leg folds at the heel, and the foot swings
forward. The body rises over the leg that carries it and leans to that side. The length of the steps and the share of the time on
the ground follow the speed as measured by [Hancock, Stevens and Biknevicius 2007](https://people.ohio.edu/stevensn/documents/Hancock%20et%20al%202007%20Tinamous%20early%20view.pdf)
and [Bishop et al. 2018](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0192172). There is no source for the gait of
vultures; their values are our own judgement.

**Feet.** Each foot looks for ground below it and moves a little if there is none, lies on the slope, and bends each toe down to what is
below it. On poles, walls and prey the toes close harder; at a body one foot stands on it. The traces for this run only near the camera. A bird that settled far away puts its feet down roughly; when the camera comes near (30 m times the bird's size), `Wake()` lets feet and toes feel again.

**Claws.** The game's skeletons have one bone per toe, so our standing models bring three joints per toe (`LLegToe1a..c`: 1 inner,
2 middle, 3 outer, 4 hind), children of the foot. The script can turn bones that exist only in the model, as long as they hang on a
bone the animation knows and their axes lie like those of the game's toe bone. Models without these joints use the game's toe bones.
In a step the toes peel off from the foot to the claw, close in the air, and open again before the foot comes down (`GZ_BirdLegs.Claws`).

**Grip.** `GZ_BirdGrip.c` lays each toe on what the bird sits on, joint by joint: on a cable by calculation (cables have no collision), on
poles and roofs with traces, one toe per frame. On a cable the first joint lifts off (`ARCH`) and the claw presses in (`PRESS`), so
the toe makes a bow. The joints are measured once from the standing bird, not from the pose the model was built in.

**Turning.** A bird that wants to go somewhere behind it turns first: the head leads, then the feet follow in single steps
(`TurnOnSpot`); kinds that hop turn with small jumps.

**Landing.** The bird turns into the direction in which it is going to sit while it is still in the air; on a wire or pole it takes the side it is flying to
(`FaceAhead`). The wings brake until the feet are down: only then the landing clip runs faster (it would hold them up for another second) and
the model with folded wings follows. A kestrel that dives has less time to brake, so its landing clip runs up to 2.1 times as fast. The body rears up by `REAR` degrees, the legs reach forward, the feet arrive first (`LegsInAir`). After the take-off the legs
trail for half a second, then they disappear in the feathers. The landing animation of the game folds the tail in two places; the
script takes part of that back. More than 20 degrees of `REAR` bends the neck into a hook.

**Signals to the animation.** The game's graph goes from its take-off to flying only when `MovementSpeed` CHANGES to 1 after the take-off clip is over, and it
lands only out of flying. On hunts of half a second both signals came too early and were lost: the bird sat on the ground and beat its wings. `Remind`
repeats them for `DEAF` seconds after a take-off; in every other state they do nothing.

**Rolling.** The roller climbs steeply, stalls, and rocks over to alternating sides on its way down. Real birds do not turn like a rod on a spit: they
roll by beating the two wings differently and by drawing one in, the path swings to the side they lean to, and the head stays level. So `Rolled` gives
swings of uneven size and pace (`ROLL`, `ROLL_FROM`, `ROLL_TIME`), the path follows them, the wing on the inside is drawn in (`m_fTuck`), wing beats go on,
the nose dips with each swing, the body turns around its middle and not around its feet, and the head takes back what the neck allows.

**Closing the wings.** The landing clip ends with folded bones, but the feathers of our flying models would still hang down as a fan, and the
change to the sitting model was a jump. So 14 sections of each wing get a turn of their own in the last 0.2 s (`FOLD_WAIT`,
`GZ_BirdPose.CloseWings`), until the flying model has the outline of the sitting one; the tail closes with them (`TAIL_SHUT`). The turns are in
`GZ_BirdFolds.c`, solved by `generator/fold/solve.py` for each model and each side (the weights of the two wings differ) and written by `table.py`.
**Run them again after every new flying model.** A bird that sits upright comes up out of a stoop after the change (`Rise` in the flock prefab).
At the take-off the same turns run backwards while the wings open (`UNFOLD`).

**Take-off.** Before the jump the bird crouches (`Crouch`, 0.11 to 0.26 s by size): the head comes to the front, the knees bend (`CROUCH_DEEP`), the body
tips forward (`CROUCH_TIP`) and the head stays level. The feet keep their place and their height on a slope, only the body goes down (`GZ_BirdLegs.Hop` with -1);
what the slope adds to the height goes over to the flying model (`GetRise`). On a cable the legs stay as they are and the whole bird tips. The flying model takes
over in this posture (`m_fSink`, `m_fNose`) and comes up out of it while the wings open. The bird leaves the ground the way it faces and curves into its course (`LAUNCH_TURN` limits how far the way leads the body).
Heading and pitch turn separately (`TurnedTo`): a mean of two opposite directions would throw the body over its back. Head and neck
ease out of what they did before (`GZ_BirdPose.Release`).

**Change of model.** The models hold the head in different places and at different angles. After every change the head and the bill start where they were and
glide to their new place in about 0.3 s (`m_vSwapHead`, `KeepHead`, `BillTurn`, `KeepBill`). Both are compared in the world and not in the space of the bird: at the
take-off its tilt goes over from the bones to the whole bird in the same frame. `Neck In` draws in the neck of kinds with a short one (partridge), which the
take-off animation would pull long.

**Wings of a standing bird.** The `_Sit` models have both: the closed wings as plates of their own (bones `LPlate` to `RPlateB`), and the wings of the flying model
on the bones of the arm, folded away behind them. When a bird opens its wings the plates shrink and the real wings come out (`GZ_BirdPose.m_fSpread`, `m_fStroke`,
`m_fTwist`, `m_fBent`). `Flap()` does two things: it holds the wings out for one or two seconds, or it beats them three to seven times, `Beats()`. A bird that stands has no
wind from the front, so the wings do not beat straight up and down as in flight: they go down and to the front, and come back up with the leading edge raised and
the hands bent, as pigeons and magpies do at the take-off. `m_aAxis` in `GZ_BirdFolds.c` is the tilted axis of that beat. It happens on the ground, on wires, poles and roofs,
often after preening and bathing (`ChooseFlap`), and only where there is room for the wings (`HasWingRoom`).

The turns that lay the arm of the game's clip into the closed wing and open it again are in `GZ_BirdFolds.c`, written by `generator/fold/lift.py`, `openw.py` and
`table2.py` (`run2.py` runs the Blender part, `beat.py` draws the beat for a look). **Run them after every new sitting model.** The pigeon of the game has one model for everything and gets a row of its own.

**Preening.** `Preen()`: the bill goes to one place, strokes and nibbles there, moves on, and at the end the bird shakes itself (`ROUSE`).

**At a body** `Tear()` lowers the head until the tip of the bill is on the surface. A bird that finds no way through waits some seconds and looks on.

**Dust bath.** The body lies low, the open wings scoop dust over the back (`BATHE_ARM`, `BATHE_ARM_BEAT`), `GZ_BirdDust.ptc` is the dust. The others join in one after the other (`Join`, 0.7 to 7 s later, once they have finished what they do): all in the same moment looks like clockwork.

## Bills

Our models have a bone of their own, `Beak`, a child of the head with the hinge in the corner of the mouth. `GZ_BirdBeak.c` turns it: with the
voice, while eating, tearing and preening, for a yawn or a threat. The bill is cut along the painted line of the mouth (`generator/raptors/beak_lines.py`) by
`beak.py`, which all fitting scripts call; palate and tongue show a small painted patch of the texture (`mouthspot.py` finds a free
place, `mouthpaint.py` paints it). From the fourth level of detail on the bill is one piece.

Every recording has its own sound event (`SOUND_CALL_1` ...) and a curve of how far the bill is open, 25 values a second. `voicepack.py`
makes both from the samples and writes the curves into the prefabs (`Voices`). **Run it again when a sample changes.** `Beak Voice` is the angle
for the loudest place; 0 = the bill stays shut (doves coo with a closed bill).

## Voices

`Voice` is the call, `Song` the voice of a bird that sits, `Feast` the noise at a body; `Call Pause` 0 = silent. Kinds with samples of
their own are in `OWNVOICE` in `make_assets.py` (run `voicepack.py` after it), crow and magpie use samples of the game. `soundclean.py` made the samples from the
downloads: noise taken out, silence outside the call, mono, equal loudness.

**Wing beats.** `GZ_Bird_Wings.acp` holds single beats in three sizes, no loops. `GZ_BirdFlock.Beat` watches the hand of every bird and plays one
beat at each stroke downwards, so the sound always has the pace of the wings: slow for a vulture, whirring for a sparrow. A bird that sails or sits
is silent. `Wings` names the event (empty = silent), `Wings Reach` the distance (9 m small, 12 m medium, 32 m large), with tighter calm-flight gating
and a close-pass feather rattle for large raptors. `generator/wings/cut.py` cuts the beats out of recordings, `wingpack.py` puts them into the addon and the flocks.

## Own models

Bearded vulture, eagle and vulture are on the gull's skeleton, all others on the pigeon's. Sources and authors are in
`THIRD_PARTY_ASSETS.md`; three sitting birds need credit (CC BY 4.0), also on the Workshop page. A flock can have a second form
(`Other Bird`, `Other Sit Model`): each bird picks one of the two. The kestrel uses it for the male.

### Flying birds from three pictures

All flying models are made from pictures: exactly from above, exactly from below, exactly from the right side, on
plain magenta (`generator/photo/`). Above and below must have the same outline (`overlap.py`: 0.99, the vulture's 0.78 was
useless). The side picture gives the height of the body and the face. Pictures at least 2,000 px wide for birds over 1.5 m.

1. Save them as `refs/<bird>_above`, `_below`, `_side` (`.png` or `.jpg`) in the work folder.
2. `refsheet.py <bird>` puts a pixel grid over them. Read the measures and write a line in `birds_photo.py`. Pictures under
   1,500 px are doubled on loading, the measures are for the doubled size.
3. `full.sh <bird> <Name>`: `plan.py` (mesh, levels of detail, colours), `plan_fit.py` (skeleton, FBX, two test poses),
   `phototex.py` (engine textures), `through.py` (must print 0.0 everywhere).
4. `deploy.py <Name>` with Workbench open: installs in the right order and copies again what the importer missed.

- The neck starts at the bone `Neck_1`, so the head can move by itself. `warpabove.py` fits an upper picture to the outline of the lower one
  when they differ a little.
- Levels of detail are built like the full model, with every upper point above a lower one, and the weights depend only on the
  place in the wing plane. Simplifying the finished mesh instead let the underside show through on up to 60 % of a bent wing.
- `despill=3` takes the pink light out of thin feathers of brown birds, `2` only out of the edges (birds with much blue), `dark`
  keeps black feathers that reflect the background.

### Standing birds from three pictures

Vulture, eagle, bearded vulture, chukar, dove, sparrow, roller, swallow and both kestrels. Pictures `refs/<bird>stand_side`, `_front` and
`_above` on magenta. The side picture gives the outline, the other two the widths.

1. Read the measures from the pictures and write an entry in `stand_cfg.py`: joints, legs, toes, where the belly lies.
2. `stand1.sh <bird>`: `stand.py geo`, `stand_uv.py`, `stand.py tex` and a preview sheet. `folded triangles` must be 0.
3. `fitstand.sh <bird> <Name>`: `stand_fit.py` (skeleton, FBX) and the engine textures.
   For birds with steps on the breast: `breast.py <bird>` between the two, it smooths the outline that the pictures gave.
4. `install.py tex`, `mat`, `fbx` with `<Name>_Sit`. If Workbench does not import by itself, call `rebuild` for every `.tif` and `.fbx`.

**Neck and back.** The models hang on the skeleton of the game's birds, whose joints lie up to 10 cm beside the place where the skin of our birds bends. Turned
around the bones themselves a head swings to the side and drags the neck along. `generator/joints/dump.py` (Blender) and `solve.py` measure for
each model where the skin bends and write `GZ_BirdJoints.c`; `GZ_BirdPose.Neck` turns the bones around these points. A bird that pecks tips at the
hips (`HIPS`, the legs keep the feet in place), then back, chest and neck take their shares (`DOWN`), and the head takes back what goes beyond straight down.
`m_fLean` in the table is how far each kind has to bend until its bill is on the ground. **Run both again after every new or rebuilt model.** More bones
in the neck were tried offline and gain almost nothing.

**Changes without a jump.** Three things keep the change of the model from being seen. `SpareModels` hides a tiny copy of the other model inside
the nearest bird, because the game loads textures only when a model is first shown and the bird was white for a frame. The copy is squashed flat (`SPARE_FLAT`): before that its feet looked out of the belly like a second tiny pair. It turns with the breast bone; when it kept the direction of the whole bird, it cut through the belly of the diving roller as a pale bar. The head starts
where it was and glides to its new place (`KeepHead`); the same when a bird is startled in the middle of a bite. The landing animation of the
game folds long tails in the middle, first down, then up by 43 degrees: `GetTailBend` measures it and most of it is taken back.

**Three models per bird.** One model cannot have both good spread wings and good folded ones, so every kind that lands has a
second model, `GZ_Bird_<kind>_Sit`, with folded wings on the same bones. The third, `GZ_Bird_<kind>_Land` (`Land Model` of the flock), is the bird that
stands with open wings: body, head and legs of the sitting one, wings and tail of the flying one. It is shown in the second half of the landing
(`STAND_BODY`) and at the take-off (`FLY_BODY`), so body and legs are the same from the touchdown to the walk. Its flanks, which the
closed wings hide on the sitting bird, are painted from the pictures `refs/<bird>stand_open.png`. The sitting model wears the plumage of the flank under its
closed wings as well (`bare()` in `raptors/land.py`); before, a second, painted wing came to light when it opened them. Built by `raptors/land.py` (mesh), `stand_land.py`,
`wingless.py`, `land_tex.py` (skin) and `install_land.py`; run `fold/solve.py` and `table.py` after it, because the closing of the wings is solved on this model.
The flying skins no longer have the feet that were painted on the belly in the source pictures (`nofeet.py`): the birds have real legs there. The flock's `Sit Model` names it. The script changes the
model on the ground, when the hand is less than 8.5 cm from the body and the feathers are closed, and back at the moment of the take-off
(`GZ_BirdFlock.ChooseModel`). Empty = one model for everything, as before. For one frame after the change the engine
shows the simplest level of detail, so that one must still have the shape of the bird.

Scripts in `generator/raptors/`; the source meshes are not stored here. They expect the work folder described below, the
downloaded models as `free/<name>/mesh.npz` with their textures (`gdump.py`), and `pose.json`. Copy the scripts into
`<work folder>/raptor` (`cmpbones.py`, `bind.py`, `skel.py` into `tools`); `install.py` also needs `GZ_ADDON=<addon folder>`.

| Script | Makes |
|---|---|
| `sitbird.py <crow, magpie, chough>` | standing birds |
| `birdtex.py <kind or kind_sit>` | their colours, BCR and NMO |
| `birdfit.py` | shared: weights, levels of detail, FBX |
| `claws.py` | shared: the three joints of every toe |
| `install.py tex, mat, fbx <names>` | puts them into the addon; let Workbench build each step (`rebuild` on the `.tif` / `.fbx`) |
| `cmpbones.py <xob> <game model>` | compares the built bones with the game's; they must match exactly |

- **Eyes** (`eyes.py`, called by all fitting scripts): two raised domes of 98 triangles in the first three levels of detail, and the
  skin around them follows only the bone `Head`, so eyes do not stretch when the neck bends. Their places are in `eyes.json`.
  The scans get plain dark eyes, because their texture is cut up there. `eyegloss.py` makes the eyes smooth in the textures.
- **Legs of flying birds** (`legs_out.py`, `legs_pack.py`, `eyes.legs`): taken from the standing model of the same kind, their skin goes into
  a free corner of the flying texture. The thigh is continued into the body, otherwise it gapes when the leg swings forward.
  Order: standing model, `legs_out.py`, `legs_pack.py <Name>`, flying model, `eyegloss.py`.
- **Normals.** The rest pose of the game's skeletons folds the skin of the neck. Normals taken from that pose show up as grey patches and
  rings on the breast. `direct.py` computes them in the pose the bird has in the game and turns them back; the fitting scripts call it.
  After every build run `checknormals.py`: it must print 0.0 % for every model.
- Simplified levels must carry their weights through the simplifying (`birdfit.py`). Looking them up at the nearest point gave
  spikes between the feet.
- Workbench does not notice new files while Windows is locked or another user is active; `rebuild.py <pattern>` asks it to build them.
- Only use source models that already have the wanted pose. Bending a flying bird into a sitting one tears the shoulders.
- Sitting birds are built as the pigeon stands in the game; `unpose` then takes that pose out of the vertices. `pose.json`
  must come from a bird with a **straight head and flat toes**: with a turned head the neck gets a collar, with toes closed
  around a wire they point upwards on the ground.
- The FBX must not contain the bone `Scene_Root`: the importer adds it itself.
- The pictures are exposed like photos and look washed out in the engine's sun: `raptors/dim.py` holds a factor per bird, written as
  `Color` into both materials.
- Black plumage needs `DielectricReflectance 0.015`, otherwise the sky makes it grey.
- In `species.py` these kinds have the model `gull+` or `pigeon+`, and their wing, tail and head proportions stay at 1.

## Hits

`Scripts/Game/Birds/GZ_BirdHits.c`, switched on and off per flock with `m_bHits` (category "Hits").

| What | Result |
|---|---|
| Bullet of 10 kJ or more (12.7 mm and up), anywhere | torn up |
| Bullet through the body with more energy than the bird stands (`m_fBurstEnergy`, 0 = from its size: about 4.8 kJ for a crow, 0.5 kJ for a sparrow) | torn up |
| Weaker bullet through the body | falls dead, stays at least 4 minutes |
| Any other bullet through wing or tail | flees in panic for 5 s and leaves a trail of feathers |
| Vehicle or aircraft faster than 30 km/h, turning rotor | torn up |
| Vehicle from 1 m/s to 30 km/h | flees, trail of feathers |
| Explosion: up to the blast radius / twice / four times as far | torn up / dead / flees, if nothing solid is in between |

All flocks within 30 m take fright at a hit, within 60 m at an explosion. Lost birds come back after `m_fReturnTime` (10 minutes), but only while the camera is more than 150 m from the home of the flock.

The birds have no bodies in the physics, so the paths of projectiles (from `SCR_MuzzleEffectComponent.OnFired` and thrown grenades) and vehicles are compared with the birds. For the bullets of a player their own machine decides, because they aim at the birds they see; it tells the server, and the server tells everybody else. Vehicles, explosions and the shots of AI are decided by the server. Mines and placed charges are not covered: they do not come from a muzzle.

### What frightens birds

All of this is decided by the server. `R` is `m_fRunRadius`, `V` is `m_fVehicleRadius`, `C` is `m_fCalmRadius` (2 m).

| Threat | Birds on the ground | Birds on wires, poles, roofs (more than 2 m above it) |
|---|---|---|
| Person standing or crawling | within `C` / 2 | stay |
| Person walking, up to 2 m/s | within `C` | stay |
| Person from 2 to 5 m/s | from `C` up to `R` | from 0 up to `R` |
| Vehicle from 1 to 14 m/s | from 6 m up to `V` | stay below 30 km/h, then 0.16 to 0.4 `V` (reached at about 80 km/h) |
| Helicopter with running engine | 1.5 `V` | 1.5 `V` |
| Shot, explosion, hit | as before, everywhere | the same |

For runners and vehicles the height above them counts only 40 %. Golden eagle, bearded vulture, griffon vulture and kestrel have `m_bShy`: high up they flee just like on the ground, and their `C` is 6 to 13 m. Birds at a carcass leave from at least 0.35 `R`. A flock in the air that was frightened gets a new waypoint away from the danger. A flock ignores the same fright for half a second, but only if every bird it reaches has just been frightened: one dove scared by a walker does not hide the shot that follows from the others (`GZ_FlockBird.m_fFright`).

### Multiplayer

`GZ_BirdFlock` has an `RplComponent`; the machine that owns it, the server, is the master of the flock. Waypoints are replicated properties, everything a bird begins is an RPC of the flock (`RpcDo_*`). Clients run the same steering for their own copies, so a sitting bird is at exactly the same place for everybody and a flying one near it. Players who join get the state of all birds from `RplSave`/`RplLoad`. News from players (hits, explosions, own shots, far cameras) goes through `SCR_PlayerController` in `GZ_BirdNet.c`, which limits number and distance. A flock without an `RplComponent` is simulated by each machine alone.

Feathers: three small curved models per kind (`Assets/Animals/Birds/Feathers`), thrown by particle effects in `Particles/Animals/Feathers`, plus flakes of down. They tumble, come down and stay for 25 to 55 s. Remake: `feathers/tex.py`, `mesh.py`, then `install.py tex`, `mat`, `fbx`, `fx`. The pictures (`src/feather_<kind>.jpg`) show three feathers on magenta. Thin parts let the magenta through; `tex.py` takes it out with the blue-to-green ratio of the clean feather (table `BG`), and the fluff at the foot counts as nearly grey.

Learned on the way:
- `SizeRND` and `VelocityRND` are added to the value, they are not a share of it.
- `LifetimeShortening 1` deletes a particle when it touches the ground. `RotDampBySliding` stops it from spinning there.
- A feather lands flat only if it starts flat (`RandomAngle 0`, `RandomRotationSpace 0`) and spins about the vertical axis (`RotMultiplier_3D "4 200 4"`). `RotationSpeedMast` going to 0 ends the spin. The small feathers tumble freely, otherwise the burst is hardly seen from the side.
- Feathers of true length look too big beside the bird: the effects use 55 to 85 % of it.
- Flesh and blood are part of the burst effects: three small models (`GZ_Flesh_A` chunk, `_B` strip, `_C` with a bone splinter) with the raw meat texture of the game, and three blood emitters with the blood materials of the game. How much there is follows the weight of the bird (`MASS` in `install.py`).
- **Torn up** means feathers, flesh, blood, and parts of the bird itself: `Tear()` shows the bird's own model with all bones but one part shrunk (head, tail, pieces of the wings) and throws it. Whole wings
  look like a toy taken apart, so wings come in pieces: large birds (half span from `BIG_WING`, 0.55 m) always lose them in two or three pieces (arm, hand, tip), small ones in two, only 15 % (`WHOLE_WING`) in one. Any piece can be missing. At most `MAX_BITS` lie around.
- Stains on the ground are decals with materials of our own (`GZ_Blood_Stain*.emat`): the picture of the game's blood, but dark red and matt. The game's material is wet and nearly without roughness; from a low angle
  it mirrored the sky and looked blue. They need their texture loaded, otherwise the first one shows as a dark square: `Prepare()` puts invisible ones down first. Made by `generator/feathers/gore.py`, with the amounts of blood and flesh.
- A bird shot dead in one piece gets `GZ_Blood_Hit.ptc`; the script scales it to the length of the bird. A bump leaves no blood.
- `TagentialRestitution 0` and `Friction 1` keep the pieces where they land; with 0.3 and 0.9 they rolled down every slope.
- `FollowParent` of `ParticleEffectEntity` showed nothing, so the script moves the effect with the bird.
- **Never use `ExcludeArray` on a `TraceParam` that is used again.** The engine keeps every filled list it was ever given: 500 traces took 74 ms at first and 2674 ms after 19 rounds, on the same spot. `Exclude` for one entity, an empty list
  or a new `TraceParam` stay at 4 ms. The torn off parts did this at first, and the game went from 60 to 4 pictures per second for as long as they flew.
- An effect that lies around costs every trace near it a little, besides its own particles. So only `MAX_BURSTS` birds within three seconds get a cloud of feathers; blood and pieces are there for all of them. `Feathers()` also takes the flag `TRACEABLE` from the effect.
- A bullet launched by script (`ProjectileMoveComponent.Launch` with an ammo prefab) crashes the game when it strikes something, with or without these scripts. Test with a soldier who fires his weapon.

## Remaking textures and prefabs

`generator/` needs a work folder with unpacked game files (`GZ_BIRDS=<folder>`); nothing of them is stored here.
`make_assets.py <addon> rest <addon>` writes the prefabs and voices. `paint.py` and `make_assets.py tex` repaint the game's pigeon;
no kind uses that any more.

`species.py` holds the settings of all kinds. **`make_assets.py rest` overwrites the prefabs**, including changes made by hand
in Workbench. `guids.json` keeps the GUIDs: never delete it.

`flock_sim.py` is the offline check of the flocking rules.
