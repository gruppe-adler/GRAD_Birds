# Feeding and trust (concept)

Birds that can be lured with food, pick it up, and slowly learn to trust a player.
Not implemented yet. This is the design for the in-game verdict, then the code.

Everything below builds on what the addon already has: the hunger clock of a
bird (`m_fFull`), the carrion pipeline (`GZ_BirdCarrion.Find` → `CheckCarrion` →
`TakePlace`/`PlaceAt` → `m_bFeast` with the PECK and FEED acts), the static
registries (`GZ_BirdCarrion`, `GZ_BirdPeople`), per-player entity resolution
(`MobWho()` uses `PlayerManager.GetPlayerControlledEntity`), and the replication
of bird records (`RplSave`/`RplLoad`). No new subsystem is needed, only
companions to existing ones.

## 1. Feed items

New script component `GZ_BirdFoodComponent : ScriptComponent`, attached to any
prefab. On spawn it registers its entity in a static registry, on delete it
unregisters (same pattern as `GZ_BirdPeople` / carcass reporting):

- `GZ_BirdFood.Register(entity) / Forget(entity)` in a new `GZ_BirdFood.c`
- `GZ_BirdFood.Find(home, radius, present)` mirrors `GZ_BirdCarrion.Find`:
  nearest food pile within radius, throttled list upkeep (the 1500 ms pattern)
- component fields: `m_eDiet` (what kind of food this is), `m_iPortions` (how
  many bites it holds, e.g. seeds 4, bread slice 2, meat scrap 3), `m_iFedBy`
  (player id of the last one who held it, set when it is dropped)

Diet enum, a habit-style bitmask:

```
enum GZ_EBirdDiet
{
    SEED = 1,      // grain, seeds
    BREAD = 2,     // crumbs, baked goods
    MEAT = 4,      // scraps of meat
    INSECT = 8,    // mealworms and the like
    FRUIT = 16,    // berries, fruit pieces
    BONE = 32      // for the bone breaker
}
```

Prefabs to ship (small pile models, placeholder meshes first):

- `GZ_BirdFeed_Seeds.et` (SEED, 4 portions)
- `GZ_BirdFeed_Bread.et` (BREAD, 2 portions)
- `GZ_BirdFeed_Meat.et` (MEAT, 3 portions)
- `GZ_BirdFeed_Worms.et` (INSECT, 2 portions)
- `GZ_BirdFeed_Fruit.et` (FRUIT, 2 portions)

Because the component can sit on any prefab, mission makers can also tag
copies of existing items (a vanilla bread prefab with the component added)
instead of using ours.

Consumption: each FEED peck takes one portion. The bird-side master asks the
pile through the food object (portion count is on the entity, so it is the same
on every machine by itself; when the last portion goes, the pile entity is
deleted by the game at runtime, no crafting or loot interaction for players).

## 2. Species profile

Two new flock attributes, per species, Workbench category "Kind":

- `m_eFeedDiet` (bitmask): what this kind eats at all
- `m_fFeedShy` (0..1): how much trust it needs before it dares, and how fast it
  learns

Likelihood of taking the bait, per species (start values, to be tuned after the
in-game verdict):

| Species | Diet | Shy | Likely? |
| --- | --- | --- | --- |
| Pigeon | SEED, BREAD, FRUIT | 0.1 | takes bait almost at once, fastest trust |
| Sparrow | SEED, BREAD, INSECT | 0.2 | same as pigeon in a group, but flighty |
| Dove | SEED, BREAD | 0.3 | a little more reserved |
| Chough | INSECT, SEED, FRUIT | 0.35 | tame in parks |
| Chukar | SEED, FRUIT | 0.5 | shy ground feeder |
| Magpie | MEAT, INSECT, SEED, FRUIT | 0.45 | curious, comes for meat |
| Crow | MEAT, SEED, BREAD, FRUIT, INSECT | 0.6 | smart: slow to trust, but the most persistent once it does |
| Kestrel | MEAT, INSECT | 0.7 | can be enticed with meat scraps |
| Roller | INSECT | 0.8 | eats in flight, rarely on the ground |
| Swallow | INSECT | 0.9 | feeds on the wing, bait hardly works |
| Eagle | MEAT | 0.9 | carrion is its food, not crumbs |
| Vulture | MEAT, BONE | 0.95 | sees people as a danger, not a source |
| Bearded Vulture | BONE, MEAT | 0.95 | bones only (BONES habit exists) |

So: pigeons and sparrows are the easy ones, as expected; crows are the long
game; raptors and swallows stay nearly out of reach, which keeps the species
characters intact.

## 3. Taking the bait

New flock attributes, category "Feed":

- `m_fFeedRadius` already exists (ground feeding area) and is not touched;
  new: `m_fFoodRadius` (how far from home a pile is found, e.g. 120 m)
- `m_bFeedable` (or a FEED habit bit 8192 in `GZ_EBirdHabit`) to switch the
  whole feature on per species

Flow, mirroring carrion (server/master decides, all machines simulate):

1. `CheckFood()`, called once a second next to `CheckCarrion()`: finds the
   nearest pile with a diet that overlaps `m_eFeedDiet`. If there is one and it
   differs from the last one, it becomes the flock's `m_Food`, and willing
   birds get their landing order like in `CheckCarrion` (the 0.12 roll).
2. Whether a bird is willing: `WantsFood(bird) = m_Food && m_fClock >
   bird.m_fFull` plus the likelihood roll below. A bird that has eaten becomes
   full again for 2-6 minutes (`m_fFull = m_fClock + RandFloatXY(120, 360)`,
   like after carrion at line ~4937).
3. Landing and eating: treat the pile as a miniature carcass. `GZ_BirdFood`
   offers `Part()` (2-3 spots around the pile) so `TakePlace`/`PlaceAt` and the
   whole `m_bFeast` machinery work unchanged. The bird hops to the pile, PECKs
   and FEEDs, one portion per peck.
4. While a pile has portions, `m_bCalm` rules apply as with carrion: landing is
   cancelled when somebody stands right next to it, unless trust allows it.

The per-check likelihood (why a pigeon comes and a vulture does not):

```
chance = base
       * hunger        (0 before m_fFull, 1 long after it)
       * diet bonus    (SEED for a pigeon 1.0, MEAT for a crow 1.0, wrong diet 0)
       * trust factor  (see below, 0.15 .. 2.0)
       * calm          (0 when the flock is not calm, e.g. a fight or a shot)
       * people factor (distance of the nearest person to the pile,
                        gated by trust stage, see below)
```

## 4. Trust

One value per flock and player, 0..100, held on the master and replicated
(records in `RplSave`/`RplLoad` next to `m_aRecords`: player id, trust, last
tick; capped list of maybe 16 entries). Stages:

| Trust | Stage | What the birds dare |
| --- | --- | --- |
| 0-19 | Wary | only when nobody is near (pile > 30 m from a person) |
| 20-44 | Curious | approach a pile with a person up to ~15 m away, if he is still or crouched |
| 45-69 | Tolerant | eat with the person up to ~8 m away |
| 70-89 | Tame | eat with the person right next to the pile, ~4 m |
| 90+ | Trusting | eat with the player at arm's length, pick from an open hand (phase 3) |

The person factor in the likelihood formula is this gate: below the stage's
distance, the factor is 0; above it, 1 (with Tame/Trusting scaled up).

The shyness `m_fFeedShy` shifts the stage thresholds for a species:
`stage = trust * (1 - 0.5 * m_fFeedShy)` is not needed; simpler and clearer:
thresholds are multiplied by `0.5 + m_fFeedShy`, so a pigeon (0.1) is Tolerant
at ~26 trust while a vulture (0.95) needs ~69. Tuned in game later.

### Gaining trust

- A bird takes a portion and the attributed player is within 15 m and the flock
  calm: +2 per portion (`m_fFeedShy` scales it: pigeon +3, crow +1.5).
- Passive habituation: a still or crouched player within 10 m of a feeding
  flock gains +1 per 10 s, at most +10 per flock until the next feeding.
- Feeding the same flock on three different visits (gaps of game-hours)
  grants a small bonus, so regulars are recognized.

Attribution: the pile stores `m_iFedBy` (who dropped it). The first portion is
credited to that player; if he is gone, to the nearest calm person within
15 m (the `MobWho()` pattern). That keeps it simple and fair.

### Losing trust

- A shot near the flock: -10
- A bird wounded by the player: -25 (and the mob attack already handles the
  rest, `HitByPlayer` exists)
- A bird killed: -60, effectively back to Wary for a long time
- Sprinting or driving through the sitting flock: -3
- Each fleeing of the whole flock caused by the player: -2

### Decay

-1 per in-game hour without contact, drifting toward 0. Never below 0.

## 5. What is reused, what is new

New files:
- `Scripts/Game/Birds/GZ_BirdFood.c` (component + registry + pile spots)
- feed prefabs under `Prefabs/Items/BirdFeed/`

Touched:
- `GZ_BirdFlock.c`: attributes (`m_eFeedDiet`, `m_fFeedShy`, `m_fFoodRadius`),
  `GZ_EBirdHabit.FEED` bit (8192), `CheckFood()`, `WantsFood()`, trust record
  array with `RplSave`/`RplLoad`, the trust gates in the willingness roll
- flock prefabs: diet and shyness per species

Unchanged and reused: landing order machinery, `m_bFeast`, PECK/FEED acts,
`m_fFull`, `m_bCalm`/`CheckThreats`, `GZ_BirdPeople`, `MobWho()` resolution,
record replication.

## 6. Phases

1. **Bait**: registry, prefabs, `CheckFood`, landing, eating, portions.
   No trust yet: birds come when calm and hungry, with per-species shyness as
   a flat chance modifier. Verdict in game.
2. **Trust**: the value, the stages, gains and losses, replication. Verdict.
3. **Polish** (only if it is fun): eating from an open hand at Trusting,
   crows bringing shiny things (a small entity dropped near the feeder),
   a feed call sound when the flock commits to a pile.

## 7. Verification checklist (Workbench + in game)

- [ ] Pigeon flock takes seeds within a minute when nobody is near
- [ ] Vulture never comes to seeds; comes to meat only when far from people
- [ ] Sparrows finish a bread pile portion by portion, become full, disperse
- [ ] Feeding the same pigeon flock repeatedly brings them closer each time
- [ ] A shot empties the trust: they stay away again
- [ ] Killing one crow makes the flock refuse food from that player (and mob)
- [ ] In multiplayer, a client sees the same approach distance behavior
      (trust is replicated)
- [ ] Leaving and rejoining keeps the trust values (JIP record sync)

## 8. Open questions

- Persistence beyond a mission? (Out of scope for now, trust lives with the
  flock entity.)
- Should vanilla items (bread and the like) be recognized automatically by a
  config list of prefab names, or only by the component on tagged prefabs?
- Cap for the trust list per flock (16 proposed), oldest entry dropped?
