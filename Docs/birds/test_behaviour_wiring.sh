#!/bin/sh
# Static tests for the wanted bird behaviours: the wiring every round of tuning relies on,
# plus the Enfusion traps this addon has already fallen into once. Besides the avoidance
# and curiosity wiring, the hits and gore energy table, the carrion rules, the nest and
# door search, the droppings and the multiplayer guards are pinned the same way.
#
#   Docs/birds/test_behaviour_wiring.sh
#
# Run from anywhere; it finds the addon root relative to itself. Pure grep/awk/tr,
# no Workbench needed. Exit code 0 = everything holds, 1 = something broke.
# The in-game side of the tests lives in Scripts/Game/Birds/GZ_BirdBehaviourTests.c
# (trigger file gz_bird_behaviour.req in the profile folder); this file only makes
# sure that code is still wired the way the logs taught us it must be.
# Shell note: the addon path contains a space, so no file list is ever word-split;
# every walk over the sources goes through "find | while read".

set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SRC="$ROOT/Scripts/Game"
[ -d "$ROOT/Scripts/Game/Birds" ] || SRC="$ROOT/Scripts"

PASS=0
FAIL=0

ok()  { PASS=$((PASS + 1)); printf 'PASS  %s\n' "$1"; }
bad() { FAIL=$((FAIL + 1)); printf 'FAIL  %s\n' "$1"; }

# ---------------------------------------------------------------------------
# 1. Enfusion traps, checked over every .c file of the addon
#    (one awk per file: class-type declaration before its entity, brace balance)
# ---------------------------------------------------------------------------

TRAPS=$(find "$SRC" -name '*.c' | sort | while read -r f; do
	awk -v f="$f" '
		function fail(msg) { print "  " msg }
		# a Class-type declaration marks its name as seen for this file
		/^class[ \t]+[A-Za-z0-9_]+Class[ \t]*:/ { seen[$2] = 1 }
		# a GenericEntity subclass needs that declaration before it, same file
		/^class[ \t]+[A-Za-z0-9_]+[ \t]*:[ \t]*GenericEntity/ {
			name = $2
			if (name !~ /Class$/ && !seen[name "Class"])
				fail("class-type trap: " f " names " name " but no " name "Class : GenericEntityClass before it")
		}
		{ o += gsub(/{/, ""); c += gsub(/}/, "") }
		END { if (o != c) fail("brace balance: " f " has " o " { but " c " }") }
	' "$f"
done)

if [ -z "$TRAPS" ]; then
	ok "class-type trap and brace balance hold in every .c file"
else
	printf '%s\n' "$TRAPS" | while read -r line; do bad "$line"; done
	FAIL=$(printf '%s\n' "$TRAPS" | grep -c .)
	PASS=$((PASS - 0))
fi

# no ternaries (the compiler rejects them, but a pasted snippet can carry one in)
TERNARY=$(find "$SRC" -name '*.c' | while read -r f; do
	grep -nE '[a-zA-Z0-9_) ] \? .* : ' "$f" | grep -v '//' | sed "s|^|$f:|"
done)
if [ -z "$TERNARY" ]; then ok "no ternary operators"; else printf '%s\n' "$TERNARY" | while read -r line; do bad "ternary: $line"; done; fi

# foreach always uses ':' in Enfusion, never 'in'
FOREACH=$(find "$SRC" -name '*.c' | while read -r f; do
	grep -nE 'foreach ?\([A-Za-z0-9_ :]+ in ' "$f" | sed "s|^|$f:|"
done)
if [ -z "$FOREACH" ]; then ok "no foreach with 'in'"; else printf '%s\n' "$FOREACH" | while read -r line; do bad "foreach with in: $line"; done; fi

# format strings carry at most nine arguments
FMT=$(find "$SRC" -name '*.c' | while read -r f; do
	grep -nE '%1[0-9]|%[2-9][0-9]' "$f" | sed "s|^|$f:|"
done)
if [ -z "$FMT" ]; then ok "no format argument beyond %9"; else printf '%s\n' "$FMT" | while read -r line; do bad "format argument beyond %9: $line"; done; fi

# RemoveItem takes the element value, never an index
RMITEM=$(find "$SRC" -name '*.c' | while read -r f; do
	grep -nE 'RemoveItem\([0-9]+\)' "$f" | sed "s|^|$f:|"
done)
if [ -z "$RMITEM" ]; then ok "no RemoveItem with an index"; else printf '%s\n' "$RMITEM" | while read -r line; do bad "RemoveItem with an index: $line"; done; fi

# never ExcludeArray on a TraceParam that is used again: the engine keeps every list it was
# ever given and each trace gets slower than the one before (cost the gore 60 -> 4 fps once)
EXCL=$(find "$SRC" -name '*.c' | while read -r f; do
	grep -n 'ExcludeArray' "$f" | grep -v '//' | sed "s|^|$f:|"
done)
if [ -z "$EXCL" ]; then ok "no ExcludeArray on a reused TraceParam"; else printf '%s\n' "$EXCL" | while read -r line; do bad "ExcludeArray: $line"; done; fi

# ---------------------------------------------------------------------------
# 2. avoidance wiring in GZ_BirdFlock.c, the levers of round 3e and their guards
# ---------------------------------------------------------------------------

FLOCK="$SRC/Birds/GZ_BirdFlock.c"
CURIOS="$SRC/Birds/GZ_BirdCuriosity.c"
TESTS="$SRC/Birds/GZ_BirdBehaviourTests.c"
PLAY="$SRC/Birds/GZ_BirdPlay.c"

grep_it() { # file, pattern, label
	if grep -qF "$2" "$1"; then ok "$3"; else bad "$3 (missing: $2)"; fi
}

grep_it "$FLOCK" 'm_WallTrace.Radius = 0.2 * bird.m_fScale' 'look-ahead probe is a wing-wide ball'
grep_it "$FLOCK" 'bird.m_vAvoid = push * force - bird.m_vVel * brake' 'evasion brakes against the flight direction'
grep_it "$FLOCK" 'force = force * 1.5' 'a re-hit gets a stronger push'
grep_it "$FLOCK" 'velocity = velocity + bird.m_vAvoid * dt' 'avoidance applies to the velocity directly in Fly'
grep_it "$FLOCK" 'bird.m_vVel = bird.m_vVel + bird.m_vAvoid * dt' 'avoidance applies to the velocity directly in Climb'
grep_it "$FLOCK" 'Math.Min(slowest, 1.5)' 'the speed floor gives way while a bird evades'
grep_it "$FLOCK" 'pull = pull * 0.2' 'the goal does not pull through the wall while a bird evades'
grep_it "$FLOCK" '0.15 / Math.Max' 'every bird is probed every 0.15 s'
grep_it "$FLOCK" 'm_fTime < 0.6' 'a takeoff does not take its own seat for a wall'
grep_it "$FLOCK" 'DoorOut(bird.m_vPos, door, inward)' 'a bird inside climbs out through the door'
grep_it "$FLOCK" 'target = away * 7 + vector.Up * 1.6' 'a wall-nest bird climbs out flat, under the eave'
grep_it "$FLOCK" 'bird.m_bWallLaunch = bird.m_ePerch == GZ_EBirdPerch.NEST' 'the wall launch is booked at takeoff'
grep_it "$FLOCK" 'vector.Dot(bird.m_vLaunch, bird.m_vFace) < 0.55' 'a wall-nest launch keeps the wall clearly behind it'
grep_it "$FLOCK" 'floor + 1.1' 'curiosity gates stay above the floor'
grep_it "$FLOCK" 'floor + 0.45' 'curiosity hovers stay above the floor'
grep_it "$FLOCK" 'best.m_iVisits = best.m_iVisits + 1' 'a booked visit counts'
grep_it "$FLOCK" 'best.m_Marker.LearnInside(GetWorld())' 'the visiting flock asks the marker for its own building'
grep_it "$FLOCK" 'CallLater(TraceBegin' 'the trace starts at a scattered moment per flock'
grep_it "$FLOCK" 'TRACE_SLICES' 'the trace cuts the flock into slices instead of one spike'
grep_it "$CURIOS" 'void LearnInside(BaseWorld world)' 'the marker learns its own building'
grep_it "$CURIOS" 'GZ_BirdNests.IsHouse(entity)' 'the marker judges buildings the way the nest search does'

# ---------------------------------------------------------------------------
# 2b. the door of round 3g: every bird carries its own way out in its pocket
# ---------------------------------------------------------------------------

grep_it "$FLOCK" 'bool m_bLeaveDoor;' 'the bird has a pocket for the way out'
grep_it "$FLOCK" 'bird.m_bLeaveDoor = bird.m_Nest && bird.m_Nest.m_bInterior' 'takeoff stashes the door of the nest it leaves'
grep_it "$FLOCK" 'bird.m_bLeaveDoor = spot.m_bInterior' 'nest visits stash the door on the way in'
grep_it "$FLOCK" 'bird.m_bLeaveDoor = best.m_bInterior' 'curiosity visits stash the door on the way in'
N_FALL=$(grep -c 'bool hasDoor = m_Nests && m_Nests.DoorOut' "$FLOCK")
if [ "$N_FALL" -eq 2 ]; then ok "climb and think both fall back to the pocket door ($N_FALL sites)"; else bad "pocket door fallback wired $N_FALL times, want 2 (climb and think)"; fi
grep_it "$FLOCK" 'bird.m_bLeaveDoor = false' 'the pocket empties once the bird is outside'
grep_it "$FLOCK" 'leaves a nest inside, but the way out is not known' 'the takeoff says when it has no door'

# ---------------------------------------------------------------------------
# 2c. hits and gore: the energy table, who decides, and the caps that keep the
#     frame rate (GZ_BirdHits.c and the decision code in GZ_BirdFlock.c)
# ---------------------------------------------------------------------------

HITS="$SRC/Birds/GZ_BirdHits.c"

grep_it "$HITS" 'static const float HEAVY_ENERGY = 10000' 'a 12.7 mm bullet tears up every bird, wherever it hits'
grep_it "$HITS" 'static const float HEAVY_SPEED = 8.34' 'a vehicle over 30 km/h tears a bird up'
grep_it "$HITS" 'static const float SLOWEST = 1' 'a vehicle under 1 m/s does nothing'
grep_it "$FLOCK" 'if (energy >= GZ_BirdHits.HEAVY_ENERGY || where == 2 && energy >= most)' 'the burst threshold sits in the flock decision'
grep_it "$FLOCK" 'hit = GZ_EBirdHit.KILL' 'a bullet through the body kills in one piece'
grep_it "$FLOCK" 'dist < radius * 2' 'a blast kills out to twice its radius'
grep_it "$FLOCK" 'if (speed > GZ_BirdHits.HEAVY_SPEED)' 'a fast vehicle bursts the bird it reaches'
grep_it "$HITS" 'shot.m_bOurs = player > 0 && player == local' 'only the shooter decides his own bullets'
grep_it "$HITS" 'if (player > 0 && player != local || player <= 0 && !Replication.IsServer())' "other players' bullets are left to the server"
grep_it "$HITS" 'GZ_BirdFlock.TestBlast(to, shot.m_fBlast, shot.m_Shooter)' 'the server decides explosions'
grep_it "$HITS" 'me.GZ_TellBirdBlast(to, shot.m_fBlast)' 'a player tells the server of his own blast'
grep_it "$HITS" 'if (all.m_aBursts.Count() >= MAX_BURSTS)' 'feather clouds are capped in a crowd'
grep_it "$FLOCK" 'if (GZ_BirdHits.HasFeathers())' 'the flock asks before a feather cloud'
grep_it "$HITS" 'made.ClearFlags(EntityFlags.TRACEABLE, true)' 'a spent effect costs no trace near it'
grep_it "$HITS" 'trail.SetOrigin(follow.GetOrigin()' 'the feather trail is moved by hand, not by FollowParent'
grep_it "$HITS" 'all.Prepare(pos)' 'the stain materials are loaded before the first stain'
grep_it "$HITS" 'static const float LIE_TIME = 240' 'a dead bird lies at least four minutes'
grep_it "$HITS" 'vector.DistanceSq(body.m_vPos, m_vCamera) > 1600' 'a body under a close camera stays'
grep_it "$HITS" 'static const int MAX_BITS = 60' 'torn off pieces are capped'
grep_it "$HITS" 'if (span < BIG_WING && chance < WHOLE_WING)' 'a big wing never flies off whole'

# ---------------------------------------------------------------------------
# 2d. carrion: deaths reported, open sky only, delay and rank honoured,
#     room for the whole bird at the body
# ---------------------------------------------------------------------------

CARR="$SRC/Birds/GZ_BirdCarrion.c"

grep_it "$CARR" 'GZ_BirdCarrion.Report(GetCharacter(), isJIP)' 'a death is reported to the birds'
grep_it "$CARR" 'carcass.m_iDied -= 3600000' 'a body from before the join draws birds at once'
grep_it "$CARR" 'CompartmentAccessComponent.GetVehicleIn(m_Entity)' 'a body in a vehicle is no carrion'
grep_it "$CARR" 'm_bOpen = m_Entity.GetWorld().TraceMove(m_Trace, null) >= 1' 'only a body under the open sky is carrion'
grep_it "$CARR" 'now - carcass.m_iDied < delay * 1000' 'the carrion delay is honoured'
grep_it "$FLOCK" 'm_Carcass = GZ_BirdCarrion.Find(m_vHome, m_fCarrionRadius, m_fCarrionDelay, m_Carcass)' 'the flock searches the bodies around its home'
grep_it "$FLOCK" 'flock.m_iCarrionRank <= m_iCarrionRank' 'a higher carrion rank eats first'
grep_it "$FLOCK" 'if (m_bOutranked || !TakePlace(bird))' 'the outranked wait in a ring around the body'
grep_it "$FLOCK" '!HasRoom(bird, place, -side)' 'a place at the body needs room for the whole bird'
grep_it "$FLOCK" 'PushesInto(bird, pos)' 'a bird stops before pushing into another at a body'
grep_it "$FLOCK" 'GZ_BirdCarrion.ForgetWorld()' 'the carrion list is emptied with the world'

# ---------------------------------------------------------------------------
# 2e. nests and doors: marker first, door panel deduced, ruins measured,
#     the gap judged live with the wing-wide ball, interior spots preferred
# ---------------------------------------------------------------------------

NESTS="$SRC/Birds/GZ_BirdNests.c"
MARKER="$SRC/Birds/GZ_BirdNestMarker.c"

grep_it "$MARKER" 'class GZ_BirdWallOpening : GenericEntity' 'the wall-opening marker exists'
grep_it "$MARKER" 'class GZ_BirdNestSpot : GenericEntity' 'the nest-spot marker exists'
grep_it "$NESTS" 'GZ_BirdWallOpening.Cast(entity)' 'a wall-opening marker wins over every search'
grep_it "$NESTS" 'GZ_BirdNestSpot.Cast(entity)' 'a curated nest spot beats a found one'
grep_it "$NESTS" 'entity.FindComponent(DoorComponent)' 'the way in is deduced from the door panel, not a name'
grep_it "$NESTS" 'RuinNamed(support)' 'only ruins fall back to measuring the walls'
grep_it "$NESTS" 'm_BallTrace.Radius = 0.15' 'the door gap is judged with the wing-wide ball'
grep_it "$NESTS" 'spot.m_bInterior = true' 'an interior spot is booked as inside'
grep_it "$NESTS" 'spot.m_vDoor = m_vDoor' 'the interior spot keeps its way in'
grep_it "$NESTS" 'spot.m_fScore += 1' 'an interior nest scores higher than one in the weather'
grep_it "$NESTS" 'foreach (string wrong : FALSE_ROOFS)' 'false roofs are judged against the drawn triangles'
grep_it "$FLOCK" 'if (m_iNests > 0 && world' 'm_iNests 0 switches the nest search off'

# ---------------------------------------------------------------------------
# 2f. droppings: client-only, capped, no marks on people or water,
#     a streak on steep walls, the flock's own random left alone
# ---------------------------------------------------------------------------

DROPS="$SRC/Birds/GZ_BirdDroppings.c"

grep_it "$DROPS" 'if (System.IsConsoleApp() || !GZ_BirdPlay.In(null))' 'the server makes no droppings'
grep_it "$DROPS" 'static const int MAX_SPLATS = 180' 'the marks are capped'
grep_it "$DROPS" 'static const float LIFETIME = 900' 'a mark stays fifteen minutes'
grep_it "$DROPS" 'static const float RANGE = 60' 'droppings only near the camera'
grep_it "$DROPS" 'if (minutes <= 0)' 'Dropping Time 0 switches a flock silent'
grep_it "$DROPS" 'Math.RandomFloat(1, minutes * 60)' 'droppings draw from the engine random, not the flock one'
grep_it "$DROPS" 'ChimeraCharacter.Cast(entity) || ChimeraWorldUtils.TryGetWaterSurfaceSimple' 'no marks on people or water'
grep_it "$DROPS" 'if (m_vNormal[1] >= STEEP)' 'flat ground takes a splat'
grep_it "$DROPS" 'STREAK_MATERIAL, LIFETIME' 'a steep wall takes a streak'
grep_it "$FLOCK" 'GZ_BirdDroppings.Tick(bird.m_fDropping, dt, m_fDroppingTime' 'every bird ticks its own dropping clock'
grep_it "$FLOCK" 'GZ_BirdDroppings.ForgetWorld()' 'the droppings are forgotten with the world'

# ---------------------------------------------------------------------------
# 2g. multiplayer: the server decides, news from players is rate-limited
#     and reach-checked, joining players get the state
# ---------------------------------------------------------------------------

NET="$SRC/Birds/GZ_BirdNet.c"

grep_it "$NET" '[RplRpc(RplChannel.Reliable, RplRcver.Server)]' 'news from players goes to the server'
grep_it "$NET" 'protected static const int GZ_BIRD_MOST = 30' 'a player is rate-limited'
grep_it "$NET" 'protected static const float GZ_BIRD_REACH = 2500' 'news from across the map is refused'
N_ACCEPT=$(grep -c 'GZ_AcceptBirds(' "$NET")
if [ "$N_ACCEPT" -eq 4 ]; then ok "every player report passes the rate and reach guard ($N_ACCEPT sites)"; else bad "rate/reach guard wired $N_ACCEPT times, want 4 (definition + hit, blast, shot)"; fi
grep_it "$NET" 'Math.Clamp(radius, 0, 25)' 'a reported blast radius is clamped'
grep_it "$NET" 'if (Math.AbsInt(now - m_iGZ_BirdShot) < 500)' 'a burst counts as one piece of news'
grep_it "$FLOCK" 'if (Tells())' 'only the master sends the orders'
grep_it "$FLOCK" 'Rpc(RpcDo_Hit, bird.m_iId, hit, way, speed)' 'a hit is an RPC of the flock'
grep_it "$FLOCK" 'me.GZ_TellBirdHit(m_Rpl.Id(), bird.m_iId, hit, way)' "the shooter's machine tells the server what it hit"
grep_it "$FLOCK" 'override protected bool RplSave(ScriptBitWriter writer)' 'joining players get the bird state saved'
grep_it "$FLOCK" 'override protected bool RplLoad(ScriptBitReader reader)' 'joining players get the bird state loaded'

# ---------------------------------------------------------------------------
# 3. the behaviour test harness itself is wired
# ---------------------------------------------------------------------------

if [ -f "$TESTS" ]; then ok "the in-game test harness exists"; else bad "the in-game test harness is missing"; fi
grep_it "$TESTS" 'gz_bird_behaviour.req' 'harness starts from gz_bird_behaviour.req'
grep_it "$TESTS" 'FillFlyingSample' 'harness samples the flying birds'
grep_it "$TESTS" 'GetVisitCount' 'harness reads the visit counters'
grep_it "$FLOCK" 'static ref array<vector> s_aSamplePos' 'flock offers the sample positions'
grep_it "$CURIOS" 'int GetVisitCount' 'curiosity offers its visit count'
grep_it "$CURIOS" 'int m_iVisits' 'curiosity keeps a visit counter'
grep_it "$PLAY" 'GZ_BirdBehaviourTests.InitPlayHooks()' 'harness starts with the game'
N_CLEAN=$(grep -c 'GZ_BirdBehaviourTests.CleanupPlayHooks' "$PLAY")
if [ "$N_CLEAN" -ge 3 ]; then ok "harness is cleaned up on world end ($N_CLEAN call sites)"; else bad "harness cleanup wired only $N_CLEAN times, want at least 3"; fi

# ---------------------------------------------------------------------------
# 4. the docs the behaviours are shipped with
# ---------------------------------------------------------------------------

grep_it "$ROOT/CHANGELOG.md" 'Walls that are flown around, not through' 'changelog tells the wall fix'
grep_it "$ROOT/CHANGELOG.md" 'Takeoffs through the door, launches away from the wall' 'changelog tells the takeoff fix'
grep_it "$ROOT/Docs/birds/README.md" '## Interest zones' 'README explains interest zones'

printf '\n%d PASS, %d FAIL\n' "$PASS" "$FAIL"
[ "$FAIL" -eq 0 ]
