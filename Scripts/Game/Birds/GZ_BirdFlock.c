//! Bird flock with its own flight behaviour, in place of the game's flocks that follow a fixed curve.
//! Every bird steers by its nearest neighbours: keep a distance, match their course, stay with them. Some birds pull towards the goal, the rest follow.
//! Models, animations and sounds are the game's own. The models exist only on the players' machines and only while the camera is near.
//! The server decides what the birds do, near any player, and tells it to the others: see 'Orders' below and GZ_BirdNet.c. A dedicated server has birds without models.
//! Not every bird is a flock bird: with 'own rhythm' each one decides for itself when it moves on, and the style makes it soar, hover or run.
//! What is typical for a kind (dives, dust baths, chasing birds of prey, feeding on the dead ...) is switched on with its habits.
//! Birds sit on powerlines (GZ_BirdWires.c), poles, roofs and the ground, and walk, hop, peck and look around there (GZ_BirdPose.c).
//! The same rules are in Docs/birds/flock_sim.py (offline check of spacing, height and landing).

enum GZ_EBirdState
{
	GROUND,
	TAKEOFF,
	FLY,
	LAND,
	TOUCHDOWN
}

enum GZ_EBirdControl
{
	COMPONENT,
	GRAPH
}

enum GZ_EBirdStyle
{
	FLOCK,
	SOAR,
	HOVER,
	RUNNER
}

enum GZ_EBirdGait
{
	STAND,
	WALK,
	HOP,
	WALK_AND_HOP
}

enum GZ_EBirdPerch
{
	GROUND,
	WIRE,
	POLE,
	NEST
}

enum GZ_EBirdAct
{
	STAND,
	LOOK,
	PECK,
	WALK,
	HOP,
	RUN,
	BOW,
	BATHE,
	FEED,
	SING,
	PREEN,
	FLAP                // stretches its wings or beats them where it stands. Everybody sees his own, nothing is sent
}

//! What is typical for a kind. The numbers add up
enum GZ_EBirdHabit
{
	COURT = 1,          // struts and bows before another one, and shows itself with a steep climb and a long glide
	TUMBLE = 2,         // climbs and comes down rolling from side to side
	PLUNGE = 4,         // drops out of the flock with closed wings and swings up again
	STRIKE = 8,         // comes down on prey: from hovering onto the ground, from soaring at other birds
	SALLY = 16,         // from the wire to the ground for a beetle and back
	MOB = 32,           // chases birds of prey away
	SKIM = 64,          // hunts close above the ground
	DUST = 128,         // dust baths
	SENTRY = 256,       // one of them keeps watch while the others feed
	CONTOUR = 512,      // soars along the slopes, close to the ground
	BONES = 1024,       // lets bones fall from high up to break them
	PREY = 2048,         // flees from birds of prey
	MOB_PEOPLE = 4096    // comes back at whoever attacks them and wounds him, and only keeps away when too many of their own have died
}

//! Something a bird does in the air for a few seconds
enum GZ_EBirdStunt
{
	NONE,
	DISPLAY,
	TUMBLE,
	PLUNGE,
	STOOP,
	SALLY,
	BACK,
	MOB,
	CARRY,
	NEST,
	MOB_PERSON,
	CURIOS              // flies to a curiosity marker, looks at the spot in flight or landed, and flies on without a nest
}

//! One bird of a flock
class GZ_FlockBird
{
	IEntity m_Entity;
	BirdAnimationComponent m_Anim;
	GZ_EBirdState m_eState;
	int m_iId;              // its number in the flock, the same on all machines
	// the next take-off as the server has ordered it
	GZ_EBirdStunt m_eOrderStunt;
	vector m_vOrderLaunch;
	vector m_vOrderPlace;
	float m_fOrderClimb;
	int m_iOrderTurns;
	vector m_vPos;
	vector m_vVel;
	vector m_vAcc;
	vector m_vWant;         // acceleration the bird wants, renewed a few times per second
	vector m_vForward;
	vector m_vUp;
	vector m_vSpot;         // where it sits or is going to land
	vector m_vLaunch;
	bool m_bWallLaunch;     // the takeoff comes from a wall nest: the climb stays flat, the eave sits right above
	bool m_bLeaveDoor;      // the bird knows the way out of the building it starts in, from its own nest or its visit
	vector m_vLeaveDoor;     // that way: the middle of the opening
	vector m_vLeaveDoorIn;   // from the opening into the building, level
	float m_fFright = -1000;                // clock time of its last fright, only the server knows it
	vector m_vFlee;
	vector m_vAvoid;
	vector m_vStart;        // touchdown curve
	vector m_vStartVel;
	float m_fAvoid;
	vector m_vAvoidAt;   // where the probe hit: landing tells the seat apart from a wall before it
	bool m_bInside;      // the probe starts in geometry: logged once per slip-in
	float m_fThink;
	float m_fTime;          // time in the present state
	float m_fTimer = -1;    // countdown to the take-off, -1 = none
	float m_fCrouch;        // 0..1, the knees bend before it jumps
	float m_fLegTime = 10;  // s since the feet left the ground
	float m_fNose;          // degrees, still tipped forward from the crouch
	float m_fGround;
	float m_fLead;          // how much it cares about the goal
	float m_fLag;           // how late it notices a new goal
	float m_fCruise;
	float m_fHeight;
	float m_fClimb;
	float m_fSeed;
	float m_fLandWait;
	float m_fScale = 1;
	bool m_bGlide;          // wings held still: no thrust, hardly any turn
	float m_fGlide;         // 0 = flapping, 1 = gliding. The same number blends the animation and limits the flight
	float m_fGlideSent;
	float m_fGlideWait;     // time left in the present way of flying
	float m_fFlyAnim = -1;  // countdown to the flying animation, -1 = none
	float m_fSinceUp = 100; // s of animation since the last take-off
	int m_iSignal;          // what the animation was told last: 1 = fly, 2 = land, 0 = it has understood
	int m_iSignals;         // how often it was told again
	float m_fBeat = 1;      // own pace of the wings
	float m_fEffort;        // 0..1, how hard it works
	float m_fAnimStep;
	bool m_bFine;           // the detailed model is held
	bool m_bFolded;         // shows the model with folded wings
	bool m_bOpen;           // shows the one that stands with open wings
	bool m_bSwapped;        // the model has just been changed
	float m_fFoldWait;      // s until it is changed after the hand has reached the body
	bool m_bShut;           // its wings were open for a bath and have to be closed
	GZ_EBirdState m_eHeadState; // what it did in the frame before
	GZ_EBirdAct m_eHeadAct;
	bool m_bHeadSeen;
	vector m_vSwapHead;     // where the head was before, from m_vPos
	vector m_vSwapUp;       // and two of its axes
	vector m_vSwapAhead;
	bool m_bOther;          // is the second form of its kind
	// sitting
	GZ_EBirdPerch m_ePerch;
	GZ_BirdWire m_Wire;
	float m_fWirePart;      // 0..1 along the cable
	vector m_vFace;         // where it looks on a wire or pole
	vector m_vSeatUp;       // upwards of the perch: square to a hanging cable, so that both feet are on it
	vector m_vFeed;         // where it came down, it stays around here
	bool m_bTerrain;        // stands on the terrain, not on a roof
	float m_fStay;          // own rhythm: time left here
	float m_fDropping;      // s until the next dropping
	vector m_vTraceFrom;   // where the flight path trace drew its last line to
	bool m_bTraceOn;       // the trace follows it: set fresh at every take-off
	vector m_vHeadWant;     // degrees a sitting bird holds its head: up, tilted, to the side
	float m_fAir;           // own rhythm: time in the air until it looks for a place
	GZ_EBirdAct m_eAct;
	float m_fAct;           // time left for what it does
	float m_fActTime;       // time since it started
	float m_fHopLength;
	vector m_vHopFrom;
	vector m_vHopTo;
	float m_fLookWant;
	float m_fLookGo;        // on the way to it: no movement starts at full speed
	float m_fLeanGo;
	float m_fTailWait;
	bool m_bMoved;          // has to be placed again
	float m_fGo;            // 0..1, has come up to its walking speed
	float m_fTurn = -1;     // 0..1 through one step of a turn on the spot, -1 = none
	float m_fTurnTime;      // s, length of this step
	float m_fTurnAngle;     // radians, to the right
	float m_fTurnWait;
	vector m_vTurnFrom;
	bool m_bTurnHop;        // turns with a little jump
	ref GZ_BirdPose m_Pose = new GZ_BirdPose();
	ref GZ_BirdBeak m_Beak = new GZ_BirdBeak();
	bool m_bFlaps;          // sits, but with open wings
	float m_fFolding = 1;   // 0..1, the wings have closed after the landing
	float m_fSpreads;       // 0..1, they are open again
	float m_fWide = 1;      // how far it opens them
	bool m_bStretch;        // holds them open instead of beating them
	int m_iBeats;           // beats that have been heard
	float m_fThreat;        // s it still threatens with raised wings
	float m_fDust;          // s until the next cloud of dust
	float m_fJoin;          // s until it lies down in the dust beside another one, 0 = does not
	float m_fFluff;         // 0..1, feathers on end
	float m_fShake;         // part of its height the body leans over while it shakes its feathers
	float m_fStroke;        // s left for the feather it draws through its bill
	float m_fStrokeTime;
	// hovering
	vector m_vHover;
	int m_iHovers;
	float m_fHover;
	// habits
	GZ_EBirdStunt m_eStunt;
	ref GZ_NestSpot m_Nest; // nest currently visited or perched on
	ref GZ_NestSpot m_HomeNest; // persistent home nest this bird returns to
	float m_fOwed;          // time since its last update: distant birds are not moved in every frame
	float m_fStunt;         // time in it
	float m_fRolled;        // radians it is rolled over at present
	float m_fTuck;          // -1..1, how much it draws in the left (+) or the right wing to roll
	//! m_fStunt at the moment it lets the bone go
	float m_fLetGo;
	float m_fStuntWait;     // time until the next one
	int m_iTurns;           // steps or repeats left
	GZ_FlockBird m_Target;
	GZ_BirdFlock m_TargetFlock; // the flock of m_Target
	bool m_bGone;           // the bird has been removed, others may still point to it
	float m_fClimbNow;      // length of this take-off
	float m_fDown = 2;      // length of this touchdown
	float m_fSink;          // m, how deep it lies in the dust
	float m_fDodge;         // clock time until which it has had enough
	float m_fMobHit;         // clock time of its last strike at him
	float m_fMobCall;        // clock time until which this bird has screeched enough
	bool m_bAlert;          // has seen somebody and stretches its neck
	// small movements in flight
	float m_fGlance;        // s until it looks somewhere else
	float m_fGlanceUp;      // degrees
	float m_fGlanceSide;
	float m_fHand;          // height of the hands, to know how fast they move
	float m_fHandEnd;       // the highest or lowest point of this stroke of the wings
	bool m_bStroke;         // the wings are on their way down
	float m_fBank;
	float m_fGust;
	// carrion
	bool m_bFeast;          // is at a body or on the way down to it
	float m_fFull;          // clock time until which it is not hungry
	float m_fCircle;        // s it still circles above a body before it comes down
	int m_iPart = -1;       // part of the body it feeds on, -1 = waits
	float m_fDeep = 0.8;    // how far it leans down until its bill is in the food
	vector m_vPlace;        // where it stands for that
	vector m_vPlaceSide;    // from the food to that place, level, length 1
	float m_fDetour;        // radians, way around somebody
	int m_iBlocked;         // how often in a row there was no way on
	float m_fPatience;      // clock time until which it stays where it is
	float m_fPanic;         // s left of its panic after a graze or a push
	float m_fUnhurt;        // clock time until which nothing more happens to it
	int m_iCmdFly = -1;
	int m_iVarMove = -1;
	int m_iVarGlide = -1;
	int m_iBonePelvis = -1;
	int m_iBoneChest = -1;
	int m_iBoneHead = -1;
	int m_iBoneBeak = -1;
	int m_iBoneTail = -1;
	int m_iBoneLWrist = -1;
	int m_iBoneLWrist5b = -1;
	bool m_bBonesCached;
}

[EntityEditorProps(category: "GRAD Birds/Animals", description: "Flock of birds that fly, land, sit and take off when disturbed")]
class GZ_BirdFlockClass : GenericEntityClass
{
}

class GZ_BirdFlock : GenericEntity
{
	[Attribute("{93DE9B456D718A11}Prefabs/Animals/Birds/Columba_livia_domestica/Columba_livia_domestica.et", UIWidgets.ResourceNamePicker, "Prefab of one bird. It needs a BirdAnimationComponent", "et", category: "Flock")]
	protected ResourceName m_sBird;

	[Attribute("", UIWidgets.ResourceNamePicker, "Model with folded wings for sitting birds, on the same bones as the bird itself. Empty = the bird has one model for everything", "xob", category: "Kind")]
	protected ResourceName m_sSitModel;

	[Attribute("", UIWidgets.ResourceNamePicker, "Model with the body of the sitting bird and open wings, for landing, taking off and dust baths. Empty = the flying model does it", "xob", category: "Kind")]
	protected ResourceName m_sLandModel;

	[Attribute("", UIWidgets.ResourceNamePicker, "Prefab of a second form of this kind, for example the other sex. Every bird is one or the other. Empty = all look the same", "et", category: "Kind")]
	protected ResourceName m_sOtherBird;

	[Attribute("", UIWidgets.ResourceNamePicker, "Model with folded wings of the second form", "xob", category: "Kind")]
	protected ResourceName m_sOtherSitModel;

	[Attribute("", UIWidgets.ResourceNamePicker, "The same model of the second form with open wings", "xob", category: "Kind")]
	protected ResourceName m_sOtherLandModel;

	[Attribute("28", UIWidgets.Slider, "Number of birds", "1 60 1", category: "Flock")]
	protected int m_iCount;

	[Attribute("0", UIWidgets.EditBox, "Seed for goals and rhythm, 0 = from the position", category: "Flock")]
	protected int m_iSeed;

	[Attribute("450", UIWidgets.Slider, "Birds exist while the camera is closer than this (m)", "50 1500 10", category: "Flock")]
	protected float m_fShowDistance;

	[Attribute("0", UIWidgets.ComboBox, "FLOCK: flies among the others. SOAR: circles on still wings, sits down now and then if there is a ground time and a sitting model. HOVER: stands in the air over changing places, then sits. RUNNER: stays on foot and flies only when disturbed", "", ParamEnumArray.FromEnum(GZ_EBirdStyle), category: "Kind")]
	protected GZ_EBirdStyle m_eStyle;

	[Attribute("0", UIWidgets.CheckBox, "Each bird decides for itself when it moves on, instead of the whole flock together. For birds that live alone, in pairs or small groups", category: "Kind")]
	protected bool m_bOwnRhythm;

	[Attribute("1 1 1", UIWidgets.EditBox, "Proportions of the wings against the model: length, width, thickness", category: "Kind")]
	protected vector m_vWingShape;

	[Attribute("1 1 1", UIWidgets.EditBox, "Proportions of the tail against the model: length, width, thickness", category: "Kind")]
	protected vector m_vTailShape;

	[Attribute("1", UIWidgets.Slider, "Size of the head against the model", "0.5 2 0.05", category: "Kind")]
	protected float m_fHeadSize;

	[Attribute("1", UIWidgets.Slider, "Pace of the wing beats against the model: small birds beat faster", "0.3 3 0.05", category: "Kind")]
	protected float m_fBeatPace;

	[Attribute("0", UIWidgets.EditBox, "How far the bird still leans forward when its wings fold after a landing, then it rises. For kinds that sit upright, 0..1", category: "Kind")]
	protected float m_fRise;

	[Attribute("0", UIWidgets.EditBox, "How far the neck is drawn in while the bird jumps into the air, share of its length. For kinds with a short neck, which the animation would pull long, 0..0.6", category: "Kind")]
	protected float m_fNeckIn;

	[Attribute("", UIWidgets.EditBox, "Sound event of one beat of the wings, played at every stroke downwards. Empty = silent", category: "Kind")]
	protected string m_sWings;

	[Attribute("12", UIWidgets.EditBox, "Beats of the wings are heard up to this distance, m", category: "Kind")]
	protected float m_fWingsReach;

	[Attribute("SOUND_PIDGEON_COO", UIWidgets.EditBox, "Sound event of the voice, played by the sound component", category: "Kind")]
	protected string m_sCall;

	[Attribute("", UIWidgets.EditBox, "Sound event of a bird that sits and sings. Empty = the same as the voice", category: "Kind")]
	protected string m_sSong;

	[Attribute("", UIWidgets.EditBox, "Sound event of birds that feed on a dead body. Empty = silent", category: "Kind")]
	protected string m_sFeast;

	[Attribute("", UIWidgets.Auto, "One sound event for every recording of the voices, with the curve of the bill: \"event:digits\". Made by voicepack.py. Empty = the events above are played and the bill stays closed", category: "Kind")]
	protected ref array<string> m_aVoices;

	[Attribute("24", UIWidgets.Slider, "How far the bill opens at the loudest tone (degrees). 0 = calls with a closed bill, as doves do", "0 60 1", category: "Kind")]
	protected float m_fBeakVoice;

	[Attribute("0", UIWidgets.Slider, "Average time between two calls of the whole group (s), 0 = silent", "0 300 5", category: "Kind")]
	protected float m_fCallPause;

	[Attribute("0", UIWidgets.Flags, "What is typical for this kind. COURT: struts, bows, display flight. TUMBLE: rolling flight. PLUNGE: drops with closed wings. STRIKE: comes down on prey. SALLY: from the wire to the ground and back. MOB: chases birds of prey. MOB_PEOPLE: comes back at whoever attacks them and wounds him. SKIM: hunts close above the ground. DUST: dust baths. SENTRY: one keeps watch. CONTOUR: soars along the slopes. BONES: drops bones. PREY: flees from birds of prey", "", ParamEnumArray.FromEnum(GZ_EBirdHabit), category: "Kind")]
	protected GZ_EBirdHabit m_eHabits;

	[Attribute("2", UIWidgets.Slider, "How many of them somebody may kill before they give up on him and stay away (MOB_PEOPLE)", "0 10 1", category: "Kind")]
	protected int m_iMobPatience;

	[Attribute("5", UIWidgets.Slider, "How much one close strike of theirs hurts him (HP), 0 = they only screech (MOB_PEOPLE)", "0 25 0.5", category: "Kind")]
	protected float m_fMobDamage;

	[Attribute("1", UIWidgets.Slider, "How strongly and how often it flicks its tail", "0 3 0.1", category: "Kind")]
	protected float m_fTailFlick;

	[Attribute("6", UIWidgets.Slider, "Average time between two droppings of one bird (min), 0 = never", "0 60 0.5", category: "Kind")]
	protected float m_fDroppingTime;

	[Attribute("0.03", UIWidgets.Slider, "Width of the mark that a dropping leaves (m)", "0.005 0.2 0.005", category: "Kind")]
	protected float m_fDroppingSize;

	[Attribute("1", UIWidgets.ComboBox, "WHITE: birds of prey and vultures. MIXED: all others", "", ParamEnumArray.FromEnum(GZ_EBirdDropping), category: "Kind")]
	protected GZ_EBirdDropping m_eDropping;

	[Attribute("", UIWidgets.ResourceNamePicker, "Model of the bone that birds with the habit BONES let fall", "xob", category: "Kind")]
	protected ResourceName m_sBone;

	[Attribute("0", UIWidgets.Slider, "Feeds on dead people up to this far from home (m), 0 = never. Only on bodies under the open sky, and only with a model for sitting or walking birds", "0 1500 10", category: "Carrion")]
	protected float m_fCarrionRadius;

	[Attribute("60", UIWidgets.Slider, "Time from the death until these birds notice the body (s)", "0 900 5", category: "Carrion")]
	protected float m_fCarrionDelay;

	[Attribute("120", UIWidgets.Slider, "How long a bird stays at the body, on average (s)", "10 900 5", category: "Carrion")]
	protected float m_fCarrionTime;

	[Attribute("1", UIWidgets.Slider, "Who gives way at the body: birds with a lower number wait at some distance", "0 10 1", category: "Carrion")]
	protected int m_iCarrionRank;

	[Attribute("0.12", UIWidgets.Slider, "How far in front of the bird its beak touches the ground (m, at scale 1)", "0.05 0.5 0.01", category: "Carrion")]
	protected float m_fReach;

	[Attribute("0", UIWidgets.Slider, "How often the birds settle on a powerline, if there is one near: 1 = always", "0 1 0.05", category: "Perches")]
	protected float m_fWireShare;

	[Attribute("0", UIWidgets.Slider, "How often a bird settles on top of a power pole", "0 1 0.05", category: "Perches")]
	protected float m_fPoleShare;

	[Attribute("0.9", UIWidgets.Slider, "How strongly a high seat is preferred over the ground: a wire, then a pole, is tried with at least this chance when one is near. Ground birds (RUNNER) never leave the ground. 0 = only the wire and pole shares apply", "0 1 0.05", category: "Perches")]
	protected float m_fHighShare;

	[Attribute("90", UIWidgets.Slider, "Powerlines and poles are used up to this distance from home (m)", "10 400 5", category: "Perches")]
	protected float m_fPerchRadius;

	[Attribute("0", UIWidgets.CheckBox, "Draws a debug sphere on every seat the search knows: magenta on wires, orange on lanterns and poles, cyan on roofs. For testing: whatever has no sphere is not found", category: "Perches")]
	protected bool m_bMarkSpots;

	[Attribute("0.3", UIWidgets.Slider, "Distance between birds that sit side by side on a wire (m)", "0.1 3 0.05", category: "Perches")]
	protected float m_fPerchGap;

	[Attribute("0", UIWidgets.Slider, "Most nests at the houses around home, all together: 0 = none. Places are found by the script: below roofs, in corners first, out of a person's reach", "0 30 1", category: "Nests")]
	protected int m_iNests;

	[Attribute("2", UIWidgets.Slider, "Most nests at one house", "1 8 1", category: "Nests")]
	protected int m_iNestsPerHouse;

	[Attribute("70", UIWidgets.Slider, "Houses are looked at up to this distance from home (m)", "10 200 5", category: "Nests")]
	protected float m_fNestRadius;

	[Attribute("", UIWidgets.ResourceAssignArray, "Nests: origin in the middle of the rim on the wall (WALL_EAVE), or bottom center (horizontal nests)", "et", category: "Nests")]
	protected ref array<ResourceName> m_aNestModels;

	[Attribute("0", UIWidgets.ComboBox, "How nests are placed: WALL_EAVE (under roofs), LEDGE (building ledges/roofs), TREE_POLE (tree forks/poles), CLIFF (cliff/ruin ledges), GROUND (stony ground scrape)", "", ParamEnumArray.FromEnum(GZ_ENestMode), category: "Nests")]
	protected GZ_ENestMode m_eNestMode;

	[Attribute("1.2", UIWidgets.Slider, "Minimum distance between two nests (m)", "0.5 60 0.5", category: "Nests")]
	protected float m_fNestApart;

	[Attribute("0.06", UIWidgets.Slider, "Height above nest origin where a sitting bird's feet rest (m)", "-0.2 0.8 0.01", category: "Nests")]
	protected float m_fNestSitHeight;

	[Attribute("0.45", UIWidgets.Slider, "How often a resting bird returns home to its nest (0..1)", "0 1 0.05", category: "Nests")]
	protected float m_fNestReturnShare;

	[Attribute("1", UIWidgets.CheckBox, "True: swallow-style hover/flutter at the rim. False: land and sit/roost in the home nest", category: "Nests")]
	protected bool m_bNestHover;

	[Attribute("1", UIWidgets.ComboBox, "How the birds move on the ground", "", ParamEnumArray.FromEnum(GZ_EBirdGait), category: "Ground")]
	protected GZ_EBirdGait m_eGait;

	[Attribute("0.25", UIWidgets.Slider, "Walking speed (m/s)", "0.05 1.5 0.05", category: "Ground")]
	protected float m_fWalkSpeed;

	[Attribute("0.06 0.012 0", UIWidgets.EditBox, "Knee of the model with folded wings: height over the joint of the toes, metres in front of it", category: "Ground")]
	protected vector m_vKnee;

	[Attribute("0.02 -0.006 0", UIWidgets.EditBox, "Heel of the model with folded wings: height over the joint of the toes, metres in front of it", category: "Ground")]
	protected vector m_vHeel;

	[Attribute("0.045", UIWidgets.EditBox, "Length of the middle toe with its claw (m)", category: "Ground")]
	protected float m_fToe;

	[Attribute("0.052", UIWidgets.EditBox, "The middle of the feet is this far in front of the origin of the model with folded wings (m at scale 1). It comes to stand on the cable or the middle of the pole", category: "Ground")]
	protected float m_fFootAhead;

	[Attribute("1", UIWidgets.Slider, "How much a walking bird leans from side to side", "0 3 0.1", category: "Ground")]
	protected float m_fWaddle;

	[Attribute("1", UIWidgets.Slider, "Nods with every step: 1 = as a dove, 0 = holds its head still", "0 1.5 0.1", category: "Ground")]
	protected float m_fHeadBob;

	[Attribute("3", UIWidgets.Slider, "A bird walks up to this far from where it landed (m)", "0 40 0.5", category: "Ground")]
	protected float m_fGroundRoam;

	[Attribute("0.4", UIWidgets.Slider, "How much of the time on the ground goes into pecking for food", "0 1 0.05", category: "Ground")]
	protected float m_fPeck;

	[Attribute("11", UIWidgets.Slider, "Cruising speed (m/s)", "3 20 0.5", category: "Flight")]
	protected float m_fCruise;

	[Attribute("55", UIWidgets.Slider, "The flock roams within this distance of its home (m)", "15 300 5", category: "Flight")]
	protected float m_fRoam;

	[Attribute("10", UIWidgets.Slider, "Lowest flying height above the ground (m)", "3 100 1", category: "Flight")]
	protected float m_fMinHeight;

	[Attribute("28", UIWidgets.Slider, "Greatest flying height above the ground (m)", "5 200 1", category: "Flight")]
	protected float m_fMaxHeight;

	[Attribute("11", UIWidgets.Slider, "How hard a bird can turn (m/s2)", "3 25 0.5", category: "Flight")]
	protected float m_fMaxTurn;

	[Attribute("0.15", UIWidgets.Slider, "Share of the time a bird would like to glide. A gliding bird cannot climb or turn hard: it flaps again as soon as it has to. 0 = never glides", "0 0.6 0.05", category: "Flight")]
	protected float m_fGlideShare;

	[Attribute("1.6", UIWidgets.Slider, "Distance birds keep from each other (m)", "0.4 6 0.1", category: "Flocking")]
	protected float m_fSpacing;

	[Attribute("0.45", UIWidgets.Slider, "Pull towards the neighbours: more = tighter flock", "0 2 0.05", category: "Flocking")]
	protected float m_fCohesion;

	[Attribute("1.1", UIWidgets.Slider, "How much birds match the course of their neighbours", "0 3 0.05", category: "Flocking")]
	protected float m_fAlignment;

	[Attribute("2.2", UIWidgets.Slider, "Restlessness of each bird", "0 6 0.1", category: "Flocking")]
	protected float m_fRestless;

	[Attribute("45", UIWidgets.Slider, "Time in the air per round (s)", "0 600 5", category: "Rhythm")]
	protected float m_fAirTime;

	[Attribute("40", UIWidgets.Slider, "Time on the ground per round (s), 0 = never lands", "0 600 5", category: "Rhythm")]
	protected float m_fGroundTime;

	[Attribute("15", UIWidgets.Slider, "The flock lands within this distance of its home (m), 0 = always at home", "0 100 1", category: "Rhythm")]
	protected float m_fFeedRadius;

	[Attribute("5", UIWidgets.Slider, "Size of the landing place (m)", "1 30 0.5", category: "Rhythm")]
	protected float m_fLandRadius;

	[Attribute("2", UIWidgets.Slider, "Length of the last bit of the landing (s). Raise it when the landing animation starts too late", "0.5 5 0.1", category: "Rhythm")]
	protected float m_fTouchdown;

	[Attribute("120", UIWidgets.Slider, "A shot closer than this frightens the birds (m), 0 = off", "0 500 5", category: "Fright")]
	protected float m_fShotRadius;

	[Attribute("12", UIWidgets.Slider, "A running person closer than this frightens the birds (m), 0 = off. Slow people get much closer", "0 50 0.5", category: "Fright")]
	protected float m_fRunRadius;

	[Attribute("2", UIWidgets.Slider, "Somebody who walks slowly can come this close to birds on the ground (m), half of it when standing or crawling", "0 50 0.5", category: "Fright")]
	protected float m_fCalmRadius;

	[Attribute("0", UIWidgets.CheckBox, "Also flees from slow people and slow vehicles when it sits high up. Other birds on wires, poles and roofs only watch them", category: "Fright")]
	protected bool m_bShy;

	[Attribute("30", UIWidgets.Slider, "A vehicle at 50 km/h or more closer than this frightens the birds (m), slow ones get closer. 0 = off", "0 150 1", category: "Fright")]
	protected float m_fVehicleRadius;

	[Attribute("1", UIWidgets.ComboBox, "What drives the animation: the bird component's own functions or the commands of the animation graph", "", ParamEnumArray.FromEnum(GZ_EBirdControl), category: "Test")]
	protected GZ_EBirdControl m_eControl;

	[Attribute("0", UIWidgets.CheckBox, "Write to the log what the flock does and whether the wings move", category: "Test")]
	protected bool m_bLog;

	[Attribute("0", UIWidgets.CheckBox, "Show goal, courses and landing spots", category: "Test")]
	protected bool m_bDraw;

	//! The follow cam has no attribute any more: the Game Master starts and stops it from the
	//! context menu ("Bird follow cam"), Q and E jump to the previous or next bird
	protected bool m_bFollowCam;

	[Attribute("1", UIWidgets.CheckBox, "Bullets, explosions, vehicles and rotors hit these birds", category: "Hits")]
	protected bool m_bHits;

	[Attribute("0", UIWidgets.EditBox, "Energy of a bullet in the body that tears the bird up instead of killing it in one piece (J). 0 = from the size of the bird. 5.56 mm has about 1700, 7.62 mm 3500, 12.7 mm 17000", category: "Hits")]
	protected float m_fBurstEnergy;

	[Attribute("600", UIWidgets.Slider, "Time until a lost bird is replaced (s), but never while somebody is near. 0 = never", "0 3600 30", category: "Hits")]
	protected float m_fReturnTime;

	[Attribute("", UIWidgets.ResourceNamePicker, "Feathers of a bird that is torn up", "ptc", category: "Hits")]
	protected ResourceName m_sBurstFeathers;

	[Attribute("", UIWidgets.ResourceNamePicker, "Feathers that a hurt bird leaves behind", "ptc", category: "Hits")]
	protected ResourceName m_sTrailFeathers;

	[Attribute("", UIWidgets.ResourceNamePicker, "The same of the second form: torn up", "ptc", category: "Hits")]
	protected ResourceName m_sOtherBurstFeathers;

	[Attribute("", UIWidgets.ResourceNamePicker, "The same of the second form: hurt", "ptc", category: "Hits")]
	protected ResourceName m_sOtherTrailFeathers;

	protected const float HIT_BODY = 0.052;     // m at scale 1: half the width of a body
	protected const float HIT_WING = 0.045;     // m at scale 1: from the bones of the wing to the edge of its feathers
	protected const float HIT_REACH = 0.9;      // m at scale 1: nothing of a bird is further away from its origin
	protected const float CALM_PACE = 2;        // m/s, up to here somebody walks
	protected const float RUN_PACE = 5;         // m/s, from here on it is a run
	protected const float HIGH = 2;             // m above a person or vehicle, from here on a sitting bird feels safe
	protected const float FLATTER = 0.4;        // share of the height that counts when somebody runs or drives below a sitting bird
	protected const float DRIVE_BY = 8.34;      // m/s = 30 km/h, slower vehicles leave birds high up alone
	protected const float ACTS_DISTANCE = 90;   // m from the nearest player, further away steps on the ground are not sent
	protected const float PANIC = 5;            // s a hurt bird flees in zigzags
	protected const float UNHURT = 1.5;         // s until it can be hurt again: a car pushes it for several frames
	protected const float RETURN_DISTANCE = 150; // m, new birds only appear when the camera is further away
	protected const int NEIGHBOURS = 7;
	// a bird on the ground seen from above, as multiples of m_fReach: from its feet to the breast, to the tip of the tail, half its width
	protected static const float BREAST = 0.7;
	protected static const float TAIL = 1.8;
	protected static const float HALF_WIDTH = 0.55;
	protected const float SIGHT = 25;
	protected const float SEPARATION = 16;
	protected const float GOAL_PULL = 0.55;
	protected const float THINK = 0.08;
	protected const float SLOT = 7;
	protected const int SPAWN_PER_FRAME = 4;
	protected const float GLIDE_TURN = 2.5;     // m/s2 a gliding bird can turn with
	protected const float GLIDE_START = 4.5;    // glides only while it needs less than this
	protected const float GLIDE_BREAK = 7;      // and flaps again when it needs more
	protected const float GLIDE_SINK = 1;
	protected const float SOAR_SLOT = 70;       // s until soaring birds move on to the next rising air
	protected const float POSE_DISTANCE = 70;   // m, steps and head movements are not visible further away
	protected const float RUN_SPEED = 2.4;
	protected const float WIRE_RADIUS = 0.0125; // m, CableThickness 2.5 in the materials of the cables
	protected const float TURN = 0.62;          // radians a bird turns on the spot with one step of both feet
	protected const float TURN_HOP = 0.95;      // and with one little jump
	protected const float REAR = 20;            // degrees a landing bird raises its body to brake, on top of what the animation does
	protected const float SPARE_DISTANCE = 60;   // m, closer than this the model a bird changes to next is kept ready
	protected const float SPARE_SIZE = 0.2;      // size of the spare models, they must fit into the body
	protected const float SPARE_SPAN = 0.06;     // the spread wings are pressed together
	protected const float SPARE_FLAT = 0.05;     // and all of them are flat, or their feet look out of the belly like a second pair
	protected const float SPARE_LIFT = 0.25;     // above the line from the breast to the hips, there is the middle of the body
	protected const float SPARE_SIT_SIZE = 0.3;  // the one with folded wings can be larger
	protected const float TAIL_CALM = 0.8;       // share of the bend in the middle of the tail that is taken back
	protected const float TAIL_SHUT = 40;        // degrees the outer feathers of our models stand off in a closed tail
	protected const float HEAD_SHIFT = 0.12;     // m, but not further away than this, or it sinks into the neck
	protected const float BILL_JUMP = 5;         // degrees, the same for the direction of the bill
	protected const float HEAD_JUMP = 0.02;      // m at scale 1: a head that moves further in the frame of a change starts from where it was
	protected const float STROKE = 0.02;         // m at scale 1: less movement of the hands is no beat
	protected const float BEAT_GAP = 0.07;       // s between two beats that a flock lets be heard
	protected const float DETAIL_DISTANCE = 70;  // m at scale 1: closer birds move head, tail and wing tips
	protected const float TIP = 2.6;             // degrees a wing tip bends per m/s of the hand, at scale 1
	protected static const ResourceName DUST = "{6C60FB286932BD9E}Particles/Animals/GZ_BirdDust.ptc";
	protected const float BATHE_DISTANCE = 40;  // m: closer birds spread their wings in the dust
	protected const float BATHE_END = 0.9;      // s for standing up and shaking the dust out
	protected const float BATHE_BEAT = 8.5;     // flicks per second
	//! Degrees the wings are open while it bathes (up, turned, back), and how far each flick moves them
	protected static const vector BATHE_ARM = "38 0 -34";
	protected static const vector BATHE_ARM_BEAT = "36 0 8";
	protected static const vector BATHE_HAND = "0 0 -45";
	protected static const vector BATHE_HAND_BEAT = "22 0 14";
	protected const float BEAK_DISTANCE = 45;   // m at scale 1: closer birds open their bills
	protected const float DEAF = 4;                // s of animation after a take-off in which it may miss a signal
	protected const float LAND_CLIP = 2;           // s, from here on the bird of the landing clip stands
	protected const float FOLD_WAIT = 0.2;      // s from there until the feathers lie along the body
	protected const float CROUCH = 0.15;        // s a bird of the size of a pigeon bends its knees before it jumps
	protected const float CROUCH_DEEP = 0.34;   // share of the height of the knee
	protected const float CROUCH_TIP = 20;      // degrees, forward
	protected const float UNFOLD = 0.13;        // s until they are free again when the wings open
	protected const float STAND_BODY = 0.5;     // share of the landing after which the body is that of the standing bird
	protected const float TOUCH_LEAN = 0.3;      // share of the lean with which it appears: in the air the body is raised already
	protected const float FLY_BODY = 0.3;       // s after a take-off until it is that of the flying one, for a pigeon
	protected const float FOLD = 0.28;          // s a pigeon needs to lay its wings along the body
	protected const float SHUT = 0.12;          // s until the closed wings have taken their place
	protected const float UNSHUT = 0.07;        // s until they give it back
	protected const float SETTLE = 0.45;        // s until they lie tight
	protected const float SPREAD = 0.2;         // s to open the wings on the ground, and to close them
	protected const float FLAP_CHANCE = 0.015;  // each time a standing bird chooses what to do
	protected const float ROLL = 1.75;          // radians a rolling bird tips over to each side
	protected const float ROLL_FROM = 3.4;      // s of the stunt, when the climb is over
	protected const float ROLL_TIME = 2.8;      // s until it catches itself
	protected const float HOP_REST = 0.09;      // s between landing and the next push, and as long again
	protected const float TOE_AHEAD = 0.008;    // m at scale 1: from the middle of the foot to where the toes begin
	protected const float STEP_UP = 0.85;       // highest middle of a part of a body that a bird puts its foot on, share of the height of its knee
	protected const float FINE_DISTANCE = 40;   // m at a normal view: the simpler models lose the feather bones, and a sitting bird would let its wings hang

	protected static const ref array<string> HIT_WING_BONES = {"L_arm", "L_wrist", "L_wrist_5b", "R_arm", "R_wrist", "R_wrist_5b"};
	protected static ref array<GZ_BirdFlock> s_aFlocks = {};

	//------------------------------------------------------------------------------------------------
	//! Empties all static Bird registries on world cleanup / Workbench Play stop without touching freed entities
	static void ForgetWorld()
	{
		if (s_aFlocks)
			s_aFlocks.Clear();
		GZ_BirdNests.ForgetWorld();
		GZ_BirdCarrion.ForgetWorld();
		GZ_BirdPeople.ForgetWorld();
		GZ_BirdEyes.ForgetWorld();
		GZ_BirdHits.ForgetWorld();
		GZ_BirdDroppings.ForgetWorld();
		GZ_BirdWires.ForgetWorld();
		s_bPerfSuppress = false;
		s_bPerfMeasure = false;
		ResetPerfCounters();
	}

	// Optional zero-overhead performance benchmarking hooks (used only when GZ_BirdBenchmark runs)
	static bool s_bPerfSuppress;
	static bool s_bPerfMeasure;
	static int s_iPerfFlockMs;
	static int s_iPerfNestMs;
	static int s_iPerfFrameCalls;

	// The flying birds of one flock, filled by FillFlyingSample for the behaviour
	// tests (GZ_BirdBehaviourTests): positions, wing scales and states
	static ref array<vector> s_aSamplePos = {};
	static ref array<float> s_aSampleScale = {};
	static ref array<int> s_aSampleState = {};

	//------------------------------------------------------------------------------------------------
	static int GetFlockCount()
	{
		if (!s_aFlocks)
			return 0;
		return s_aFlocks.Count();
	}

	//------------------------------------------------------------------------------------------------
	static GZ_BirdFlock GetFlock(int index)
	{
		if (!s_aFlocks || index < 0 || index >= s_aFlocks.Count())
			return null;
		return s_aFlocks[index];
	}

	//------------------------------------------------------------------------------------------------
	int GetSpecies()
	{
		return m_iSpecies;
	}

	//------------------------------------------------------------------------------------------------
	//! The flying birds of this flock for the behaviour tests: read the static sample
	//! lists right after this call, they are filled per flock
	int FillFlyingSample()
	{
		s_aSamplePos.Clear();
		s_aSampleScale.Clear();
		s_aSampleState.Clear();
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_eState != GZ_EBirdState.FLY && bird.m_eState != GZ_EBirdState.TAKEOFF)
				continue;
			s_aSamplePos.Insert(bird.m_vPos);
			s_aSampleScale.Insert(bird.m_fScale);
			s_aSampleState.Insert(bird.m_eState);
		}
		return s_aSamplePos.Count();
	}

	//------------------------------------------------------------------------------------------------
	static void ResetPerfCounters()
	{
		s_iPerfFlockMs = 0;
		s_iPerfNestMs = 0;
		s_iPerfFrameCalls = 0;
	}

	//------------------------------------------------------------------------------------------------
	static void ForceCameraCheckAll()
	{
		if (!s_aFlocks)
			return;
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (flock)
				flock.m_fCameraWait = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Returns an elevated vantage point above the densest cluster of placed flocks (for map-agnostic benchmarking)
	static bool TryGetBenchmarkFocus(out vector focusPos)
	{
		if (!s_aFlocks || s_aFlocks.IsEmpty())
			return false;

		GZ_BirdFlock best;
		int bestNear = -1;
		foreach (GZ_BirdFlock a : s_aFlocks)
		{
			if (!a)
				continue;
			int nearCount = 0;
			foreach (GZ_BirdFlock b : s_aFlocks)
			{
				if (b && vector.DistanceSqXZ(a.m_vHome, b.m_vHome) < 250.0 * 250.0)
					nearCount++;
			}
			if (nearCount > bestNear)
			{
				bestNear = nearCount;
				best = a;
			}
		}
		if (!best)
			return false;

		focusPos = best.m_vHome + Vector(0, 18, -35);
		BaseWorld w = best.GetWorld();
		if (w)
			focusPos[1] = Math.Max(focusPos[1], w.GetSurfaceY(focusPos[0], focusPos[2]) + 14.0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void GetPerfSnapshot(out int totalFlocks, out int activeFlocks, out int activeBirds, out int activeNests, out int searchingNests, out int flyingBirds, out int sittingBirds, out int nestedBirds)
	{
		totalFlocks = 0;
		activeFlocks = 0;
		activeBirds = 0;
		activeNests = 0;
		searchingNests = 0;
		flyingBirds = 0;
		sittingBirds = 0;
		nestedBirds = 0;
		if (!s_aFlocks)
			return;

		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock)
				continue;
			totalFlocks++;
			if (!flock.m_bShown)
				continue;
			activeFlocks++;
			if (flock.m_Nests)
			{
				activeNests += flock.m_Nests.Count();
				if (flock.m_Nests.IsSearching())
					searchingNests++;
			}
			foreach (GZ_FlockBird b : flock.m_aBirds)
			{
				if (!b)
					continue;
				activeBirds++;
				if (b.m_eState == GZ_EBirdState.GROUND)
				{
					sittingBirds++;
					if (b.m_ePerch == GZ_EBirdPerch.NEST)
						nestedBirds++;
				}
				else
				{
					flyingBirds++;
				}
			}
		}
	}

	protected ref array<ref GZ_FlockBird> m_aBirds = {};
	protected ref array<float> m_aLost = {};    // clock time at which each lost bird was hit, oldest first
	protected vector m_vBoxMin;                 // around all birds, for the hits
	protected vector m_vBoxMax;
	protected int m_iBoxFrame = -1;
	protected ref RandomGenerator m_Rnd = new RandomGenerator();
	protected ref RandomGenerator m_SlotRnd = new RandomGenerator();
	protected ref Resource m_BirdResource;
	protected ref Resource m_SitResource;
	protected GZ_BirdFold m_Wings;              // null: the sitting model cannot open its wings
	protected GZ_BirdFold m_OtherWings;
	protected VObject m_FlyObject;
	protected ref Resource m_LandResource;
	protected ref Resource m_OtherLandResource;
	protected ref Resource m_OtherResource;
	protected ref Resource m_OtherSitResource;
	protected VObject m_OtherFlyObject;
	protected ref TraceParam m_Trace = new TraceParam();
	protected ref TraceSphere m_BallTrace = new TraceSphere();	// ways with the wings, like the bats of GRAD Zuhak
	protected ref TraceSphere m_WallTrace = new TraceSphere();	// the wall probe flies as a ball, like the body itself: a thin ray threads gaps the wings would not fit through
	protected SoundComponent m_Sound;
	protected SignalsManagerComponent m_Signals;
	protected int m_iFlyingSignal = -1;
	protected float m_fNextBeat;
	protected int m_iUsedSeed;
	protected bool m_bShown;
	protected bool m_bAirborne;             // what the rhythm asks for
	protected int m_iRound = -1;
	protected float m_fPhase;               // time since the last change of the rhythm
	protected float m_fClock;
	protected float m_fCameraWait;
	protected float m_fThreatWait;
	protected float m_fNoLanding;           // clock time until which nobody lands after a fright
	protected float m_fLastFright = -1000;
	protected float m_fLastTakeOffSound = -1000;
	protected float m_fLastLandSound = -1000;
	protected float m_fLastBigRattle = -1000;
	protected vector m_vHome;
	protected vector m_vLandCentre;
	protected int m_iSpecies;               // the kind of this flock, one bit of GZ_EBirdSpecies, for the curiosity markers
	protected ref array<GZ_BirdWire> m_aWires = {};
	protected ref GZ_BirdNests m_Nests;
	protected ref array<GZ_BirdPole> m_aPoles = {};
	protected ref array<IEntity> m_aRoofBuildings = {};   // houses around, seen by the last scan
	protected ref array<vector> m_aRoofs = {};            // seats on their roofs
	protected ref array<ref Shape> m_aSpotMarks = {};       // the debug spheres of m_bMarkSpots

	// the flight path trace of the config module
	protected static const int TRACE_CLEAR = 0xFF78C8FF;   // light blue: the way through the open
	protected static const int TRACE_HIT = 0xFFFF3C3C;     // red: the way through an object
	protected static const int TRACE_MAX = 4000;            // segments per flock, whatever the lifetime says
	protected static const int TRACE_SLICES = 5;            // the flock is traced in slices: the same cadence per bird, a fifth of the spike per frame
	protected static const int TRACE_TICK_MS = 100;         // five of these make the half second every bird keeps
	protected ref array<ref Shape> m_aTrace = {};          // the flight path lines of the trace
	protected int m_iTraceCursor;                           // which slice of the flock the next trace tick looks at
	protected CameraBase m_FollowCam;                     // the camera of m_bFollowCam, on the machine with the screen
	protected CameraBase m_PrevCam;                       // what the player looked through before
	protected SCR_ManualCamera m_EditorCam;               // the GM editor camera while we ride it
	protected vector m_vEditorCamSave[4];                 // where that camera stood before we moved it
	protected ref array<ref DebugTextScreenSpace> m_aFollowHud = {};  // its table in the corner
	protected int m_iFollowBird = -1;                     // which bird it follows
	protected float m_fFollowYaw;                         // where the seat stands around the bird, radians
	protected float m_fFollowPitch;                       // how high the seat sits above the bird, radians
	protected float m_fFollowDist = 3;                    // how far the seat stands from the bird, metres
	protected float m_fFollowDistTarget = 3;             // where the wheel wants that distance to glide to
	protected string m_sFollowContext;                   // the editor camera's input context, for the mouse drag
	protected bool m_bFollowKeys;                         // whether the Q/E listeners hang in the input manager
	protected float m_fFollowKeyDelay;                   // cooldown, so a held Q or E jumps one bird at a time
	protected bool m_bWireRound;            // the flock sits on wires this time
	protected GZ_BirdWire m_RoundWire;
	protected int m_iScanSeen;              // cable entities the last world scan saw
	// m_bLog debug of one round: where the birds sat, and why a wire was not taken
	protected int m_iSeatWire;
	protected int m_iSeatPole;
	protected int m_iSeatRoof;
	protected int m_iSeatNest;
	protected int m_iSeatGround;
	protected int m_iWireTryGone;
	protected int m_iWireTryMid;
	protected int m_iWireTryBusy;
	protected int m_iWireTryCam;
	protected int m_iWireTryUp;
	protected int m_iWireTryOk;
	protected bool m_bFootHit;
	protected float m_fCallWait;

	//! Colours of the m_bMarkSpots debug spheres, one per kind of seat
	static const int MARK_WIRE = 0xFFFF00FF;   // magenta
	static const int MARK_POLE = 0xFFFF8000;   // orange
	static const int MARK_ROOF = 0xFF00FFFF;   // cyan

	protected float m_fFeastNoise;                  // time of the next noise at a body
	protected int m_iFrame;
	protected float m_fTraceWait;
	protected int m_iTraceBird;
	protected ref array<float> m_aNearDist = {};
	protected ref array<GZ_FlockBird> m_aNear = {};

	protected RplComponent m_Rpl;
	protected bool m_bMaster = true;        // decides what the birds do: the server, or any machine for a flock that is not replicated
	protected bool m_bSeen;                 // the birds have models on this machine
	protected ref array<ref GZ_BirdRecord> m_aRecords = {}; // not on the master: what it has told about the birds
	protected int m_iRouteSlot = -1;
	protected vector m_vDanger;             // place of the last fright
	protected int m_iSaid;                  // number of the recording that was played last, -1 = none

	// The way of the flock, decided by the server
	[RplProp(onRplName: "OnRoute")]
	protected int m_iRouteSeed;

	[RplProp(onRplName: "OnRoute")]
	protected vector m_vGoalNow;

	[RplProp(onRplName: "OnRoute")]
	protected vector m_vGoalBefore;

	[RplProp(onRplName: "OnRoute")]
	protected float m_fGoalSince;

	// Replicated runtime overrides edited via Game Master attributes (-1 = use prefab default)
	[RplProp(onRplName: "OnGMConfigChanged")]
	protected int m_iGMCount = -1;

	[RplProp(onRplName: "OnGMConfigChanged")]
	protected float m_fGMRoam = -1;

	[RplProp(onRplName: "OnGMConfigChanged")]
	protected int m_iGMNests = -1;

	[RplProp(onRplName: "OnGMConfigChanged")]
	protected float m_fGMNestReturn = -1;

	[RplProp(onRplName: "OnGMConfigChanged")]
	protected float m_fGMRunRadius = -1;

	[RplProp(onRplName: "OnGMConfigChanged")]
	protected float m_fGMCallPause = -1;

	[RplProp(onRplName: "OnGMConfigChanged")]
	protected int m_iGMStyle = -1;

	[RplProp(onRplName: "OnGMConfigChanged")]
	protected int m_iGMOwnRhythm = -1;

	[RplProp(onRplName: "OnGMConfigChanged")]
	protected int m_iGMMarkSpots = -1;

	[RplProp(onRplName: "OnGMConfigChanged")]
	protected int m_iGMLog = -1;

	//------------------------------------------------------------------------------------------------
	int GetBirdCount() { return m_iCount; }
	float GetRoamRadius() { return m_fRoam; }
	int GetNestCount() { return m_iNests; }
	float GetNestReturnPercent() { return Math.Round(m_fNestReturnShare * 100); }
	float GetRunRadius() { return m_fRunRadius; }
	float GetCallPause() { return m_fCallPause; }
	int GetFlightStyle() { return m_eStyle; }
	bool GetOwnRhythm() { return m_bOwnRhythm; }
	bool GetMarkSpots() { return m_bMarkSpots; }
	bool GetLog() { return m_bLog; }

	//------------------------------------------------------------------------------------------------
	void SetBirdCount(int count)
	{
		m_iGMCount = Math.ClampInt(count, 1, 60);
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetRoamRadius(float radius)
	{
		m_fGMRoam = Math.Clamp(radius, 10, 400);
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetNestCount(int nests)
	{
		m_iGMNests = Math.ClampInt(nests, 0, 30);
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetNestReturnPercent(float percent)
	{
		m_fGMNestReturn = Math.Clamp(percent * 0.01, 0, 1);
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetRunRadius(float radius)
	{
		m_fGMRunRadius = Math.Clamp(radius, 0, 80);
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetCallPause(float pause)
	{
		m_fGMCallPause = Math.Clamp(pause, 0, 180);
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetFlightStyle(int style)
	{
		m_iGMStyle = Math.ClampInt(style, 0, 3);
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetOwnRhythm(bool own)
	{
		if (own)
			m_iGMOwnRhythm = 1;
		else
			m_iGMOwnRhythm = 0;
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetMarkSpots(bool mark)
	{
		if (mark)
			m_iGMMarkSpots = 1;
		else
			m_iGMMarkSpots = 0;
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetLog(bool log)
	{
		if (log)
			m_iGMLog = 1;
		else
			m_iGMLog = 0;
		Replication.BumpMe();
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	//! Applies replicated Game Master parameter changes locally on all clients (and server preview)
	protected void OnGMConfigChanged()
	{
		int prevNests = m_iNests;
		if (m_iGMCount > 0)
			m_iCount = m_iGMCount;
		if (m_fGMRoam > 0)
			m_fRoam = m_fGMRoam;
		if (m_iGMNests >= 0)
			m_iNests = m_iGMNests;
		if (m_fGMNestReturn >= 0)
			m_fNestReturnShare = m_fGMNestReturn;
		if (m_fGMRunRadius >= 0)
			m_fRunRadius = m_fGMRunRadius;
		if (m_fGMCallPause >= 0)
			m_fCallPause = m_fGMCallPause;
		if (m_iGMStyle >= 0)
			m_eStyle = m_iGMStyle;
		if (m_iGMOwnRhythm >= 0)
			m_bOwnRhythm = m_iGMOwnRhythm > 0;

		// Game Master seat markers, per machine: spawn or remove them right away
		if (m_iGMMarkSpots >= 0)
		{
			bool mark = m_iGMMarkSpots > 0;
			if (m_bMarkSpots != mark)
			{
				m_bMarkSpots = mark;
				if (m_bShown)
					MarkSpots();
			}
		}

		// Game Master logging of the flock, per machine
		if (m_iGMLog >= 0)
			m_bLog = m_iGMLog > 0;

		if (!m_bShown)
			return;

		// Trim excess birds cleanly if count was reduced
		while (m_bMaster && m_aBirds.Count() > m_iCount)
			DropBird(m_aBirds[m_aBirds.Count() - 1], false);
		m_aLost.Clear();

		// Rebuild nests if count changed
		if (m_iNests != prevNests)
		{
			foreach (GZ_FlockBird b : m_aBirds)
			{
				if (!b)
					continue;
				b.m_HomeNest = null;
				b.m_Nest = null;
			}
			if (m_Nests)
				m_Nests.Clear(true);
			BaseWorld world = GetWorld();
			if (m_iNests > 0 && world && m_aNestModels && !m_aNestModels.IsEmpty())
			{
				m_Nests = new GZ_BirdNests();
				m_Nests.Start(world, m_vHome, m_fNestRadius, m_aNestModels, m_iNests, m_iNestsPerHouse, m_bLog, m_eNestMode, m_fNestApart);
			}
			else
			{
				m_Nests = null;
			}
		}
	}

	protected GZ_Carcass m_Carcass;
	protected bool m_bCalm;                 // nobody near the body
	protected bool m_bOutranked;            // stronger birds are at the body
	protected float m_fPersonDist;
	protected float m_fCarrionWait;
	protected float m_fRaptorWait;
	protected int m_iMobDeaths;             // how many of their own one and the same somebody has killed
	protected float m_fMobGrudge;           // clock time until which the deaths add up
	protected float m_fMobWait;             // clock time until which no new ones go at him
	protected float m_fMobShot = -1000;     // clock time of the last shot that scattered the ones that mob him
	protected int m_iMobWho;                // player number of the person they mob, 0 = one of the people
	protected vector m_vMobAt;              // where they last saw him
	protected static const float MOB_GRUDGE = 300;   // s until deaths from long ago no longer count
	protected static const float MOB_SHOT_SCARED = 8;   // s they stay off him after a shot rings out
	protected static const float MOB_CALL_REACH = 80;   // m within which a mobbing bird is heard calling on the way
	protected float m_fAlertWait;
	protected IEntity m_Bone;
	protected ref array<IEntity> m_aSpare = {};             // tiny models inside birds near the camera, see SpareModels
	protected ref array<GZ_FlockBird> m_aSpareBirds = {};   // the birds that hide them
	protected ref array<int> m_aSpareChest = {};            // cached Chest bone index for each spare model
	protected ref array<GZ_FlockBird> m_aScratchBirds = {}; // reusable scratch buffer for Call / StartStunt
	protected ref array<GZ_BirdFlock> m_aScratchFlocks = {}; // the flocks of m_aScratchBirds in StartStunt
	protected ref array<int> m_aScratchInts = {};           // reusable scratch buffer for Say
	protected float m_fSpareTime;
	protected bool m_bBoneFalls;
	protected vector m_vBoneVel;

	// Birds outside the game's own flocks are not animated by the engine: the flock does it. If that shows no movement, the engine's update is tried
	protected bool m_bOwnUpdate = true;
	protected bool m_bTriedUpdate;
	protected bool m_bTriedControl;
	protected bool m_bAnimSettled;
	protected float m_fWingTime;
	protected float m_fWingWay;
	protected vector m_vWingLast;
	protected int m_iWingBird = -1;
	protected vector m_vCamera;
	protected vector m_vLook; // where the camera looks
	protected float m_fZoom = 1;            // how much larger things look than in a normal view
	protected vector m_vCentre;

	// log only: how the first landing looks, and the cost
	protected ref GZ_FlockBird m_LandBird;
	protected bool m_bLandLogged;
	protected float m_fLandTime;
	protected int m_iLandStep;
	protected float m_fLandWay;
	protected vector m_vLandLast;
	protected string m_sLandLine;
	protected float m_fCheckTime;
	protected int m_iGliding;
	protected int m_iAirborneSamples;
	protected int m_iCostMs;
	protected int m_iCostFrames;

	//------------------------------------------------------------------------------------------------
	void GZ_BirdFlock(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	void ~GZ_BirdFlock()
	{
		if (s_aFlocks)
			s_aFlocks.RemoveItem(this);

		// a closing world removes the birds itself
		BaseWorld world = GetWorld();

		// a deleted flock must not leave the GM editor camera without input, so the ride ends here
		if (m_bFollowCam || m_FollowCam || m_EditorCam)
		{
			if (world && !world.IsDestroying())
				StopFollowCam();
			else
			{
				// a closing world takes the cameras and the keys with it, so no calls here
				m_EditorCam = null;
				m_FollowCam = null;
				m_PrevCam = null;
				m_aFollowHud.Clear();
			}
		}

		if (world && !world.IsDestroying())
		{
			if (m_Nests)
				m_Nests.Clear(true);
			RemoveBirds();
		}
		else if (m_Nests)
		{
			m_Nests.Clear(false);
		}
		m_Nests = null;
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnInit(IEntity owner)
	{
		if (!GZ_BirdPlay.In(owner) || m_sBird.IsEmpty())
			return;

		m_Rpl = RplComponent.Cast(FindComponent(RplComponent));
		m_bMaster = !m_Rpl || Replication.IsServer();

		// the flight path trace of the config module, one look at every step: every flock
		// starts at its own scattered moment, no two of them trace in the same frame
		GetGame().GetCallqueue().CallLater(TraceBegin, Math.Round(m_Rnd.RandFloatXY(60, 500)), false);
		m_vHome = GetOrigin();
		m_vLandCentre = m_vHome;
		if (GetPrefabData())
			m_iSpecies = GZ_BirdCuriosity.SpeciesOf(GetPrefabData().GetPrefabName());
		m_iUsedSeed = m_iSeed;
		if (m_iUsedSeed == 0)
		{
			m_iUsedSeed = 1 + Math.AbsInt(m_vHome[0] * 13 + m_vHome[2] * 7);
			// different kinds at one place do not share their goals
			for (int i = 0, length = m_sBird.Length(); i < length; i++)
			{
				m_iUsedSeed += m_sBird.ToAscii(i) * (i + 1);
			}
		}

		if (m_bMaster)
			m_iRouteSeed = m_iUsedSeed;
		OnRoute();

		m_Rnd.SetSeed(m_iUsedSeed + System.GetTickCount());
		m_Sound = SoundComponent.Cast(FindComponent(SoundComponent));
		m_Signals = SignalsManagerComponent.Cast(FindComponent(SignalsManagerComponent));
		if (m_Signals)
			m_iFlyingSignal = m_Signals.AddOrFindSignal("IsFlying");

		s_aFlocks.Insert(this);
		SetFlags(EntityFlags.ACTIVE, false);
		SetEventMask(EntityEvent.FRAME);
		OnGMConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	//! Called for every shot fired near this player, and by the server for those it is told about
	static void ReportShot(vector pos)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (flock && flock.m_bShown)
				flock.Fright(pos, flock.m_fShotRadius, "shot", -1, false, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return true if there are birds on this machine
	static bool AnyShown()
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (flock && flock.m_bShown && (flock.m_bHits || flock.m_bMaster))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! A projectile has flown from one place to the other
	//! \param energy  J
	//! \param ours  fired by the player at this machine
	static void TestShot(vector from, vector to, float energy, bool ours, IEntity shooter)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (flock && flock.IsNear(from, to, 0))
				flock.Shot(from, to, energy, ours, shooter);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! An explosion. Closer than radius birds are torn up, up to twice as far away killed, up to four times hurt if nothing is in between
	static void TestBlast(vector pos, float radius, IEntity shooter)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock || !flock.m_bMaster)
				continue;
			if (flock.IsNear(pos, pos, radius * 4))
				flock.Blast(pos, radius, shooter);
			if (flock.m_bShown)
				flock.Fright(pos, Math.Max(flock.m_fShotRadius, 60), "explosion", -1, false, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A vehicle that has moved by way since the last frame
	static void TestVehicle(GZ_BirdVehicle vehicle, vector mat[4], vector way, float speed, bool rotors)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (flock && flock.m_bMaster && flock.IsNear(mat[3], mat[3] - way, vehicle.m_fReach))
				flock.Ram(vehicle, mat, way, speed, rotors);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The flock with this number in the replication
	static GZ_BirdFlock FromId(RplId id)
	{
		if (id == RplId.Invalid())
			return null;
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(id));
		if (!rpl)
			return null;
		return GZ_BirdFlock.Cast(rpl.GetEntity());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a player has hit this bird. His machine has decided it, there the bird was where he saw it
	void HitByPlayer(int id, int hit, vector way, IEntity shooter = null)
	{
		GZ_FlockBird bird = ById(id);
		if (!m_bMaster || !m_bShown || !m_bHits || !bird)
			return;
		if (way.LengthSq() > 0.01)
			way.Normalize();
		Strike(bird, Math.ClampInt(hit, GZ_EBirdHit.BUMP, GZ_EBirdHit.BURST), way, 4, true, shooter);
	}

	//------------------------------------------------------------------------------------------------
	//! Whether a way comes near the birds. The box around them is made once per frame at most, and only when something flies or drives
	protected bool IsNear(vector from, vector to, float reach)
	{
		if (!m_bShown || !m_bHits || m_aBirds.IsEmpty())
			return false;

		if (m_iBoxFrame != m_iFrame)
		{
			m_iBoxFrame = m_iFrame;
			m_vBoxMin = m_aBirds[0].m_vPos;
			m_vBoxMax = m_vBoxMin;
			float largest = 0;
			foreach (GZ_FlockBird bird : m_aBirds)
			{
				vector pos = bird.m_vPos;
				for (int i = 0; i < 3; i++)
				{
					m_vBoxMin[i] = Math.Min(m_vBoxMin[i], pos[i]);
					m_vBoxMax[i] = Math.Max(m_vBoxMax[i], pos[i]);
				}
				largest = Math.Max(largest, bird.m_fScale);
			}
			largest = largest * HIT_REACH + 0.3;
			m_vBoxMin = m_vBoxMin - Vector(largest, largest, largest);
			m_vBoxMax = m_vBoxMax + Vector(largest, largest, largest);
		}
		for (int k = 0; k < 3; k++)
		{
			if (Math.Max(from[k], to[k]) < m_vBoxMin[k] - reach || Math.Min(from[k], to[k]) > m_vBoxMax[k] + reach)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Distance of two pieces of straight line
	protected float Gap(vector a, vector b, vector c, vector d)
	{
		vector u = b - a;
		vector v = d - c;
		vector w = a - c;
		float uu = Math.Max(vector.Dot(u, u), 0.000001);
		float vv = Math.Max(vector.Dot(v, v), 0.000001);
		float uv = vector.Dot(u, v);
		float uw = vector.Dot(u, w);
		float vw = vector.Dot(v, w);
		float under = uu * vv - uv * uv;
		float s = 0;
		if (under > 0.000001 * uu * vv)
			s = Math.Clamp((uv * vw - vv * uw) / under, 0, 1);
		float t = Math.Clamp((uv * s + vw) / vv, 0, 1);
		s = Math.Clamp((uv * t - uw) / uu, 0, 1);
		return vector.Distance(a + u * s, c + v * t);
	}

	//------------------------------------------------------------------------------------------------
	//! Where the line passes the bird
	//! \return 0 = past it, 1 = through its feathers, 2 = through the body
	protected int Through(GZ_FlockBird bird, vector from, vector to)
	{
		float size = bird.m_fScale;
		vector middle = bird.m_vPos + vector.Up * (0.08 * size);
		float gap = Gap(from, to, middle, middle);
		if (gap > HIT_REACH * size)
			return 0;
		if (!bird.m_Entity)
		{
			// a bird without a model: only its body
			if (gap < HIT_BODY * 1.3 * size)
				return 2;
			return 0;
		}

		vector hips;
		vector chest;
		vector head;
		if (!BonePos(bird, "Pelvis", hips) || !BonePos(bird, "Chest", chest) || !BonePos(bird, "Head", head))
			return 0;

		vector mat[4];
		bird.m_Entity.GetWorldTransform(mat);
		hips = hips.Multiply4(mat);
		chest = chest.Multiply4(mat);
		head = head.Multiply4(mat);
		if (Gap(from, to, hips, chest) < HIT_BODY * size || Gap(from, to, chest, head) < HIT_BODY * 0.6 * size)
			return 2;

		vector tail;
		if (BonePos(bird, "Tail_1", tail) && Gap(from, to, hips, tail.Multiply4(mat)) < HIT_BODY * size)
			return 1;
		if (!WingsOpen(bird))
			return 0;

		vector last;
		foreach (int i, string bone : HIT_WING_BONES)
		{
			vector joint;
			if (!BonePos(bird, bone, joint))
				continue;
			joint = joint.Multiply4(mat);
			if (i % 3 > 0 && Gap(from, to, last, joint) < HIT_WING * size)
				return 1;
			last = joint;
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Shot(vector from, vector to, float energy, bool ours, IEntity shooter)
	{
		for (int i = m_aBirds.Count() - 1; i >= 0; i--)
		{
			if (i >= m_aBirds.Count())
				continue;

			GZ_FlockBird bird = m_aBirds[i];
			int where = Through(bird, from, to);
			if (where == 0)
				continue;

			float most = m_fBurstEnergy;
			if (most <= 0)
				most = Math.Clamp(3000 * bird.m_fScale * bird.m_fScale, 300, GZ_BirdHits.HEAVY_ENERGY);
			GZ_EBirdHit hit = GZ_EBirdHit.BUMP;
			if (energy >= GZ_BirdHits.HEAVY_ENERGY || where == 2 && energy >= most)
				hit = GZ_EBirdHit.BURST;
			else if (where == 2)
				hit = GZ_EBirdHit.KILL;
			vector way = to - from;
			way.Normalize();
			if (!m_bMaster)
			{
				// shown here at once, the server tells the others
				SCR_PlayerController me = SCR_PlayerController.Cast(GetGame().GetPlayerController());
				if (!ours || !me)
					continue;
				me.GZ_TellBirdHit(m_Rpl.Id(), bird.m_iId, hit, way);
			}
			Strike(bird, hit, way, 4, true, shooter);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Blast(vector pos, float radius, IEntity shooter)
	{
		// a shell may have dug itself in before it goes off
		vector centre = pos + vector.Up * 0.3;
		centre[1] = Math.Max(centre[1], GroundAt(pos[0], pos[2]) + 0.4);
		array<ref GZ_FlockBird> all = {};
		foreach (GZ_FlockBird one : m_aBirds)
		{
			all.Insert(one);
		}
		foreach (GZ_FlockBird bird : all)
		{
			vector middle = bird.m_vPos + vector.Up * (0.1 * bird.m_fScale);
			float dist = vector.Distance(middle, pos);
			if (dist > radius * 4)
				continue;

			// a hump in the ground does not save it, a wall does
			bool open = Clear(centre, middle + vector.Up * 0.1) || Clear(centre + vector.Up, middle + vector.Up * 0.2);
			if (GZ_BirdHits.s_bLog)
				Print(string.Format("[GZ_BirdFlock] blast of %1 m, bird %2 m away, open %3", radius, dist, open), LogLevel.NORMAL);
			if (!open)
				continue;

			GZ_EBirdHit hit = GZ_EBirdHit.BUMP;
			if (dist < radius)
				hit = GZ_EBirdHit.BURST;
			else if (dist < radius * 2)
				hit = GZ_EBirdHit.KILL;
			vector way = middle - pos + vector.Up * 0.5;
			way.Normalize();
			Strike(bird, hit, way, 12 * (1 - dist / (radius * 4)), true, shooter);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Ram(GZ_BirdVehicle vehicle, vector mat[4], vector way, float speed, bool rotors)
	{
		for (int i = m_aBirds.Count() - 1; i >= 0; i--)
		{
			if (i >= m_aBirds.Count())
				continue;

			GZ_FlockBird bird = m_aBirds[i];
			vector middle = bird.m_vPos + vector.Up * (0.08 * bird.m_fScale);
			float wide = 0.09 * bird.m_fScale;
			if (vector.DistanceSq(middle, mat[3]) > Math.Pow(vehicle.m_fReach + way.Length() + 1, 2))
				continue;

			vector off = middle - mat[3];
			vector at = Vector(vector.Dot(off, mat[0]), vector.Dot(off, mat[1]), vector.Dot(off, mat[2]));
			if (rotors && InRotor(vehicle.m_Rotors, at, wide))
			{
				vector outwards = off;
				outwards[1] = 0;
				outwards.Normalize();
				Strike(bird, GZ_EBirdHit.BURST, outwards, 9, true);
				continue;
			}

			// seen from the vehicle the bird came towards it: the piece of its way must not touch the box
			vector back = way - bird.m_vVel * 0.016;
			vector start = Vector(at[0] + vector.Dot(back, mat[0]), at[1] + vector.Dot(back, mat[1]), at[2] + vector.Dot(back, mat[2]));
			if (speed < GZ_BirdHits.SLOWEST || !InBox(start, at, vehicle.m_vMin, vehicle.m_vMax, wide))
				continue;

			vector push = way + vector.Up * (way.Length() * 0.3);
			push.Normalize();
			GZ_EBirdHit hit = GZ_EBirdHit.BUMP;
			if (speed > GZ_BirdHits.HEAVY_SPEED)
				hit = GZ_EBirdHit.BURST;
			Strike(bird, hit, push, speed, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool InBox(vector from, vector to, vector low, vector high, float more)
	{
		float enters = 0;
		float leaves = 1;
		for (int i = 0; i < 3; i++)
		{
			float least = low[i] - more;
			float most = high[i] + more;
			float way = to[i] - from[i];
			if (Math.AbsFloat(way) < 0.0001)
			{
				if (from[i] < least || from[i] > most)
					return false;
				continue;
			}
			float a = (least - from[i]) / way;
			float b = (most - from[i]) / way;
			enters = Math.Max(enters, Math.Min(a, b));
			leaves = Math.Min(leaves, Math.Max(a, b));
		}
		return enters <= leaves;
	}

	//------------------------------------------------------------------------------------------------
	protected bool InRotor(VehicleHelicopterSimulation rotors, vector at, float wide)
	{
		if (!rotors)
			return false;
		for (int i = 0, count = rotors.RotorCount(); i < count; i++)
		{
			if (rotors.RotorGetRPM(i) < 60)
				continue;
			vector hub;
			vector axis;
			rotors.RotorGetPosition(i, hub);
			rotors.RotorGetAxis(i, axis);
			axis.Normalize();
			vector off = at - hub;
			float high = vector.Dot(off, axis);
			if (Math.AbsFloat(high) < 0.25 + wide && (off - axis * high).Length() < rotors.RotorGetRadius(i) + wide)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Something has hit this bird
	//! \param way  direction it is pushed to
	//! \param speed  m/s it is pushed with
	//! \param alarm  the others take fright
	protected void Strike(GZ_FlockBird bird, GZ_EBirdHit hit, vector way, float speed, bool alarm, IEntity shooter = null)
	{
		if (!bird || bird.m_bGone || hit == GZ_EBirdHit.BUMP && m_fClock < bird.m_fUnhurt)
			return;
		if (Tells())
			Rpc(RpcDo_Hit, bird.m_iId, hit, way, speed);
		if (!m_bMaster && hit != GZ_EBirdHit.BUMP)
			Forget(bird.m_iId);
		bool shown = bird.m_Entity != null;

		if (m_bLog)
			Print(string.Format("[GZ_BirdFlock] hit: %1 at %2, state %3", typename.EnumToString(GZ_EBirdHit, hit), bird.m_vPos, typename.EnumToString(GZ_EBirdState, bird.m_eState)), LogLevel.NORMAL);

		ResourceName burst = m_sBurstFeathers;
		ResourceName trail = m_sTrailFeathers;
		if (bird.m_bOther && !m_sOtherBurstFeathers.IsEmpty())
			burst = m_sOtherBurstFeathers;
		if (bird.m_bOther && !m_sOtherTrailFeathers.IsEmpty())
			trail = m_sOtherTrailFeathers;

		vector pos = bird.m_vPos + vector.Up * (0.08 * bird.m_fScale);
		vector burstPos = pos + vector.Up * (0.14 * bird.m_fScale);
		if (hit == GZ_EBirdHit.BUMP)
		{
			bird.m_fUnhurt = m_fClock + UNHURT;
			if (shown)
				GZ_BirdHits.Feathers(trail, burstPos, vector.Up);
			Panics(bird, way, speed);
		}
		else if (!shown)
		{
			Lose(bird);
		}
		else if (hit == GZ_EBirdHit.KILL)
		{
			GZ_BirdHits.Feathers(trail, burstPos, vector.Up);
			vector low, high;
			bird.m_Entity.GetBounds(low, high);
			GZ_BirdHits.Blood(pos, way + vector.Up * 0.4, (high[2] - low[2]) * bird.m_fScale * 0.5);
			GZ_BirdHits.Splatter(pos, way, (high[2] - low[2]) * bird.m_fScale * 0.5, 2, 4);
			bool stood = bird.m_eState == GZ_EBirdState.GROUND && bird.m_ePerch == GZ_EBirdPerch.GROUND;
			bird.m_Pose.Release();
			VObject model = ModelOf(bird.m_bOther, 1);
			if (!model)
				model = ModelOf(bird.m_bOther, 0);
			if (model)
				bird.m_Entity.SetObject(model, "");
			bird.m_Entity.SetFixedLOD(-1);
			vector fall = bird.m_vVel * 0.7 + way * Math.Min(speed, 6);
			if (stood)
				fall = vector.Zero;
			if (!GZ_BirdHits.AddBody(bird.m_Entity, bird.m_Anim, bird.m_vPos, fall, bird.m_vForward, bird.m_fScale, stood))
				SCR_EntityHelper.DeleteEntityAndChildren(bird.m_Entity);
			bird.m_Entity = null;
			Lose(bird);
		}
		else
		{
			if (GZ_BirdHits.HasFeathers())
				GZ_BirdHits.Feathers(burst, burstPos, vector.Up);
			vector least, most;
			bird.m_Entity.GetBounds(least, most);
			GZ_BirdHits.Splatter(pos, way, (most[2] - least[2]) * bird.m_fScale * 0.5, 7, 6);
			GZ_BirdHits.Tear(ModelOf(bird.m_bOther, 0), pos, bird.m_vForward, bird.m_vVel * 0.5 + way * Math.Min(speed, 7), bird.m_fScale);
			float burstSoundReach = Math.Max(m_fWingsReach, 12.0);
			if (IsLargeWings())
				burstSoundReach = Math.Max(m_fWingsReach + 4.0, 36.0);
			if (vector.DistanceSq(pos, m_vCamera) <= burstSoundReach * burstSoundReach)
				PlayAt("SOUND_FLOCK_TAKEOFF", pos, true);
			Lose(bird);
		}

		if (!alarm || !m_bMaster)
			return;
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (flock && flock.m_bShown)
				flock.Fright(pos, 30, "hit");
		}

		// MOB_PEOPLE: they know who has attacked them, and go at him
		if (!Has(GZ_EBirdHabit.MOB_PEOPLE))
			return;
		if (hit == GZ_EBirdHit.KILL || hit == GZ_EBirdHit.BURST)
			MobDead(shooter, pos);
		else
			MobAngry(shooter, pos);
	}

	//------------------------------------------------------------------------------------------------
	//! Off and away, wherever it was and whatever it did
	protected void Panics(GZ_FlockBird bird, vector way, float speed)
	{
		vector away = way;
		away[1] = 0;
		if (away.LengthSq() < 0.01)
			away = bird.m_vForward;
		away[1] = 0;
		away.Normalize();
		bird.m_fPanic = PANIC;
		bird.m_vFlee = away * 9;
		if (bird.m_Nest)
			LeaveNest(bird);
		bird.m_eStunt = GZ_EBirdStunt.NONE;
		bird.m_Target = null;
		bird.m_bFeast = false;
		if (bird.m_eState == GZ_EBirdState.GROUND || bird.m_eState == GZ_EBirdState.TOUCHDOWN)
		{
			TakeOff(bird);
			bird.m_vVel = away * Math.Min(speed, 5) + vector.Up * 2.5;
		}
		else
		{
			if (bird.m_eState == GZ_EBirdState.LAND)
			{
				bird.m_eState = GZ_EBirdState.FLY;
				bird.m_fTime = 0;
			}
			bird.m_vVel = bird.m_vVel + way * Math.Min(speed, 5) - vector.Up * 1.5;
		}
		bird.m_fThink = 0;
		m_fNoLanding = Math.Max(m_fNoLanding, m_fClock + 20);
		if (m_sCall != string.Empty)
			Say(bird, m_sCall, bird.m_vPos, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Fast, low, in zigzags, always beating its wings
	protected vector Panic(GZ_FlockBird bird)
	{
		bird.m_bGlide = false;
		bird.m_fGround = GroundAt(bird.m_vPos[0], bird.m_vPos[2]);
		vector course = bird.m_vFlee + bird.m_vVel * 0.3;
		course[1] = 0;
		if (course.LengthSq() < 0.01)
			course = bird.m_vForward;
		course.Normalize();
		float beat = (m_fClock - Math.Floor(m_fClock / 3600.0) * 3600.0) * 4.6 + bird.m_fSeed;
		vector side = vector.Up * course;
		vector want = (course * (m_fCruise * 1.7) - bird.m_vVel) * 1.6 + side * (Math.Sin(beat) * 15 + Math.Sin(beat * 0.43) * 8);
		want[1] = Math.Clamp((bird.m_fGround + Math.Max(m_fMinHeight * 0.5, 4) - bird.m_vPos[1]) * 0.8, -4, 6) - bird.m_vVel[1] * 0.9 + Math.Sin(beat * 1.37) * 6;
		want = Limit(want, m_fMaxTurn + 9);
		return want;
	}

	//------------------------------------------------------------------------------------------------
	//! This bird is no longer part of the flock
	protected void Lose(GZ_FlockBird bird)
	{
		DropBird(bird, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void DropBird(GZ_FlockBird bird, bool recordLost)
	{
		if (!bird)
			return;

		if (bird.m_Nest)
			LeaveNest(bird);
		bird.m_HomeNest = null;
		if (Carries(bird))
		{
			m_bBoneFalls = true;
			m_vBoneVel = bird.m_vVel;
		}
		foreach (int i, GZ_FlockBird holder : m_aSpareBirds)
		{
			if (holder != bird)
				continue;
			if (m_aSpare[i])
				SCR_EntityHelper.DeleteEntityAndChildren(m_aSpare[i]);
			m_aSpare[i] = null;
			m_aSpareBirds[i] = null;
			if (i < m_aSpareChest.Count())
				m_aSpareChest[i] = -1;
		}
		if (m_LandBird == bird)
			m_LandBird = null;
		m_iWingBird = -1;
		m_iBoxFrame = -1;
		bird.m_bGone = true;
		bird.m_Target = null;
		if (bird.m_Entity)
			SCR_EntityHelper.DeleteEntityAndChildren(bird.m_Entity);
		bird.m_Entity = null;
		if (Tells())
			SendBird(bird, GZ_EBirdOrder.GONE);
		if (recordLost && m_bMaster)
			m_aLost.Insert(m_fClock);
		int idx = m_aBirds.Find(bird);
		if (idx >= 0)
			m_aBirds.RemoveOrdered(idx);
	}

	//------------------------------------------------------------------------------------------------
	//! Frightens the birds within radius of pos. Those on the ground take the others with them. Only the server does this, the others hear of it.
	//! \param high  radius for birds that sit well above pos. -1 = the same, 0 = they stay
	//! \param flat  the height counts little for sitting birds: somebody runs or drives below them
	//! \param mobToo  a shot or an explosion: the ones that mob a person break off, see MobScared
	void Fright(vector pos, float radius, string reason, float high = -1, bool flat = false, bool mobToo = false)
	{
		if (!m_bMaster || Math.Max(radius, high) <= 0 || m_aBirds.IsEmpty())
			return;

		if (mobToo)
			MobScared(pos, Math.Max(radius, high));

		float nearest = 100000;
		bool news;
		foreach (GZ_FlockBird a : m_aBirds)
		{
			float gap;
			if (Reach(a, pos, radius, high, flat, gap) <= gap)
				continue;
			nearest = Math.Min(nearest, gap);
			if (m_fClock - a.m_fFright >= 0.5)
				news = true;
		}
		if (nearest >= 100000)
			return;

		m_fNoLanding = m_fClock + m_Rnd.RandFloatXY(25, 45);
		if (m_eStyle == GZ_EBirdStyle.RUNNER)
			m_fNoLanding = m_fClock + m_Rnd.RandFloatXY(3, 6);
		// all of them have just been frightened. Somebody who has scared one bird does not hide a shot from the others
		if (!news)
			return;

		// partridges fly low, straight away from the danger, and come down again soon
		if (m_eStyle == GZ_EBirdStyle.RUNNER)
		{
			vector course = m_aBirds[0].m_vPos - pos;
			course[1] = 0;
			course.Normalize();
			vector place = m_aBirds[0].m_vPos + course * m_fRoam;
			vector fromHome = place - m_vHome;
			fromHome[1] = 0;
			if (fromHome.Length() > m_fRoam * 1.5)
				place = m_vHome + Vector(course[2], 0, -course[0]) * (m_fRoam * 0.6);
			m_vLandCentre = place;
		}

		m_fLastFright = m_fClock;
		m_vDanger = pos;
		// a flock in the air goes somewhere else
		if (m_eStyle == GZ_EBirdStyle.FLOCK && !m_bOwnRhythm)
			NewGoal(Away(GoalAt(m_fClock)), m_fClock);
		if (Tells())
			Rpc(RpcDo_Fright, pos, Math.Max(radius, high));
		if (m_bLog)
			Print(string.Format("[GZ_BirdFlock] frightened by %1, %2 m away", reason, nearest), LogLevel.NORMAL);

		foreach (GZ_FlockBird b : m_aBirds)
		{
			float dist;
			float reach = Reach(b, pos, radius, high, flat, dist);
			if (dist >= reach)
				continue;

			b.m_fFright = m_fClock;
			vector away = b.m_vPos - pos;
			away[1] = 0;
			away.Normalize();
			b.m_vFlee = away * (9.0 * (1.0 - 0.6 * dist / reach));

			if (b.m_eState == GZ_EBirdState.GROUND || b.m_eState == GZ_EBirdState.TOUCHDOWN)
			{
				float delay = m_Rnd.RandFloatXY(0.1, 0.45) + (dist - nearest) / 25.0;
				if (b.m_fTimer < 0 || delay < b.m_fTimer)
					b.m_fTimer = delay;
			}
			else if (b.m_eState == GZ_EBirdState.LAND)
			{
				b.m_eState = GZ_EBirdState.FLY;
				b.m_fTime = 0;
				b.m_bFeast = false;
				if (b.m_Nest)
					LeaveNest(b);
				b.m_eStunt = GZ_EBirdStunt.NONE;
				b.m_Target = null;
				SendStunt(b);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! How close pos may come to a bird before it flees
	//! \param[out] gap  how close it is
	protected float Reach(GZ_FlockBird bird, vector pos, float radius, float high, bool flat, out float gap)
	{
		vector way = bird.m_vPos - pos;
		bool sits = bird.m_eState == GZ_EBirdState.GROUND || bird.m_eState == GZ_EBirdState.TOUCHDOWN;
		bool above = sits && way[1] > HIGH && (bird.m_ePerch != GZ_EBirdPerch.GROUND || !bird.m_bTerrain);
		if (flat && above)
			way[1] = way[1] * FLATTER;
		gap = way.Length();
		if (above && high >= 0)
			return high;
		return radius;
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		if (timeSlice <= 0 || GZ_BirdPlay.Gone())
			return;

		int started = System.GetTickCount();
		float dt = Math.Min(timeSlice, 0.1);

		m_fCameraWait -= dt;
		if (m_fCameraWait <= 0)
		{
			m_fCameraWait = 0.5;
			if (!m_bShown && !m_aLost.IsEmpty())
				UpdateClock();
			CheckCamera();
		}

		if (!m_bShown)
			return;

		UpdateClock();
		if (m_bMaster)
			UpdateRoute();

		if (m_Nests)
		{
			if (s_bPerfMeasure)
			{
				int nt0 = System.GetTickCount();
				m_Nests.Work(GetWorld());
				s_iPerfNestMs += System.GetTickCount() - nt0;
			}
			else
			{
				m_Nests.Work(GetWorld());
			}
		}
		SpawnBirds();
		m_fThreatWait -= dt;
		if (m_fThreatWait <= 0)
		{
			m_fThreatWait = 0.4;
			CheckThreats();
		}

		if (m_fCallPause > 0 && m_bMaster)
			Call(dt);

		m_fCarrionWait -= dt;
		if (m_fCarrionWait <= 0)
		{
			m_fCarrionWait = 1;
			if (m_fCarrionRadius > 0)
				CheckCarrion();
			if (Has(GZ_EBirdHabit.MOB) && m_bMaster)
				CheckRaptors();
			if (Has(GZ_EBirdHabit.MOB_PEOPLE) && m_bMaster)
				CheckMobPeople();
		}
		m_iFrame++;
		FindCentre();
		m_fTraceWait -= dt;
		if (m_fTraceWait <= 0)
		{
			// every bird about six times a second: a fast bird crosses three metres
			// between two probes, and the sixth of a second closes most of that gap
			m_fTraceWait = 0.15 / Math.Max(m_aBirds.Count(), 1);
			LookAhead();
		}
		if (!System.IsConsoleApp())
		{
			vector eye[4];
			GetWorld().GetCurrentCamera(eye);
			m_vCamera = eye[3];
			m_vLook = eye[2];
		}
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			bird.m_fOwed += dt;
			if (!IsDue(bird))
				continue;

			float owed = bird.m_fOwed;
			bird.m_fOwed = 0;
			MoveBird(bird, owed);
		}
		// after the birds, or it trails behind the one that carries it
		if (m_Bone)
			MoveBone(dt);
		if (m_SitResource && m_bSeen)
			SpareModels();

		if (m_bSeen && !m_bAnimSettled)
			CheckAnimation(dt);

		if (m_bDraw)
			Draw();

		if (m_bFollowCam || m_FollowCam || m_EditorCam)
			FollowCam(dt);

		if (m_bLog)
			LogState(dt, started);

		if (s_bPerfMeasure)
		{
			s_iPerfFlockMs += System.GetTickCount() - started;
			s_iPerfFrameCalls++;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Middle of the birds in the air: stragglers come back to it
	protected void FindCentre()
	{
		vector sum = vector.Zero;
		int count = 0;
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_eState == GZ_EBirdState.GROUND)
				continue;

			sum = sum + bird.m_vPos;
			count++;
		}
		if (count > 0)
			m_vCentre = sum * (1.0 / count);
	}

	//------------------------------------------------------------------------------------------------
	//! Server time in ms
	protected int NowMs()
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetWorld());
		if (world)
			return world.GetServerTimestamp().DiffMilliseconds(null);
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Rhythm of flying and sitting from the server time, the same for all players
	protected void UpdateClock()
	{
		int length = Math.Max(1000, (m_fAirTime + m_fGroundTime) * 1000);
		int now = NowMs();

		m_fClock = now * 0.001;
		now += (m_iUsedSeed * 137) % length; // flocks do not all start together

		int round = now / length;
		float inRound = (now - round * length) * 0.001;
		bool airborne = inRound < m_fAirTime || m_fGroundTime <= 0;
		if (airborne)
			m_fPhase = inRound;
		else
			m_fPhase = inRound - m_fAirTime;

		if (round != m_iRound)
		{
			// m_bLog: what the birds did in the round that just ended
			if (m_bLog && m_bShown && m_iSeatWire + m_iSeatPole + m_iSeatRoof + m_iSeatNest + m_iSeatGround > 0)
			{
				Print(string.Format("[GZ_BirdFlock] round %1 over, wire round %2: wire %3, pole %4, roof %5, nest %6, ground %7",
					m_iRound, m_bWireRound, m_iSeatWire, m_iSeatPole, m_iSeatRoof, m_iSeatNest, m_iSeatGround), LogLevel.NORMAL);
				Print(string.Format("[GZ_BirdFlock] knows %1 wires, %2 poles, %3 roofs; wire tries: taken %4, gone %5, middle %6, busy %7, camera %8, steep %9",
					m_aWires.Count(), m_aPoles.Count(), m_aRoofs.Count(),
					m_iWireTryOk, m_iWireTryGone, m_iWireTryMid, m_iWireTryBusy, m_iWireTryCam, m_iWireTryUp), LogLevel.NORMAL);
			}
			m_iSeatWire = 0;
			m_iSeatPole = 0;
			m_iSeatRoof = 0;
			m_iSeatNest = 0;
			m_iSeatGround = 0;
			m_iWireTryGone = 0;
			m_iWireTryMid = 0;
			m_iWireTryBusy = 0;
			m_iWireTryCam = 0;
			m_iWireTryUp = 0;
			m_iWireTryOk = 0;

			m_iRound = round;
			m_SlotRnd.SetSeed(m_iUsedSeed * 31 + round);
			float angle = m_SlotRnd.RandFloatXY(0, Math.PI2);
			float dist = m_fFeedRadius * Math.Sqrt(m_SlotRnd.RandFloat01());
			m_vLandCentre = m_vHome + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
			// ground birds stay on the ground, all others like a high seat when there is one
			float highRound = m_fHighShare;
			if (m_eStyle == GZ_EBirdStyle.RUNNER)
				highRound = 0;
			m_bWireRound = m_SlotRnd.RandFloat01() < Math.Max(m_fWireShare, highRound);
			m_RoundWire = null;
		}

		if (airborne != m_bAirborne)
		{
			m_bAirborne = airborne;
			if (m_bLog && m_bShown)
				Print(string.Format("[GZ_BirdFlock] rhythm: airborne %1", airborne), LogLevel.NORMAL);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Where the flock wants to be. Birds with a lag notice a new goal later, so turns run through the flock.
	protected vector GoalAt(float time)
	{
		if (time < m_fGoalSince)
			return m_vGoalBefore;
		return m_vGoalNow;
	}

	//------------------------------------------------------------------------------------------------
	//! A goal from the seed of the server: for birds that fly alone, everybody has another slot
	protected vector SlotGoal(int slot)
	{
		m_SlotRnd.SetSeed(m_iUsedSeed * 17 + slot);
		float angle = m_SlotRnd.RandFloatXY(0, Math.PI2);
		float dist = m_fRoam * Math.Sqrt(m_SlotRnd.RandFloatXY(0.1, 1.0));
		float height = m_SlotRnd.RandFloatXY(m_fMinHeight, Math.Max(m_fMinHeight, m_fMaxHeight));
		return Vector(m_vHome[0] + Math.Cos(angle) * dist, height, m_vHome[2] + Math.Sin(angle) * dist);
	}

	//------------------------------------------------------------------------------------------------
	//! s until the flock gets its next goal
	protected float RouteTime()
	{
		if (m_eStyle != GZ_EBirdStyle.SOAR)
			return SLOT;
		if (Has(GZ_EBirdHabit.CONTOUR))
			return 26;
		return SOAR_SLOT;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: the next goal when it is time
	protected void UpdateRoute()
	{
		float length = RouteTime();
		int slot = Math.Floor(m_fClock / length);
		if (slot == m_iRouteSlot)
			return;

		if (m_iRouteSlot < 0)
			m_vGoalNow = SlotGoal(slot);
		m_iRouteSlot = slot;
		vector goal = SlotGoal(slot);
		if (m_fClock < m_fNoLanding)
			goal = Away(goal);
		NewGoal(goal, slot * length);
	}

	//------------------------------------------------------------------------------------------------
	//! Server
	protected void NewGoal(vector goal, float since)
	{
		m_vGoalBefore = m_vGoalNow;
		m_vGoalNow = goal;
		m_fGoalSince = since;
		if (Tells())
			Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! The goal, or one on the other side of home when it is near the danger
	protected vector Away(vector goal)
	{
		if (vector.DistanceXZ(goal, m_vDanger) > m_fRoam * 0.6 || m_fClock - m_fLastFright > 45)
			return goal;
		vector way = m_vHome - m_vDanger;
		way[1] = 0;
		if (way.LengthSq() < 1)
			way = m_vHome - goal;
		way[1] = 0;
		if (way.LengthSq() < 1)
			way = vector.Forward;
		way.Normalize();
		return Vector(m_vHome[0] + way[0] * m_fRoam * 0.8, goal[1], m_vHome[2] + way[2] * m_fRoam * 0.8);
	}

	//------------------------------------------------------------------------------------------------
	//! The server has sent its seed or the next goal
	protected void OnRoute()
	{
		if (m_iRouteSeed != 0)
			m_iUsedSeed = m_iRouteSeed;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckCamera()
	{
		if (s_bPerfSuppress)
		{
			if (m_bShown)
			{
				m_bShown = false;
				if (m_Nests)
					m_Nests.Clear();
				m_Nests = null;
				ClearSpotMarks();
				RemoveBirds();
			}
			return;
		}

		BaseWorld world = GetWorld();
		if (!world)
			return;

		// Detect if the flock module was moved (e.g. dragged by Game Master)
		vector curOrigin = GetOrigin();
		if (vector.DistanceSq(curOrigin, m_vHome) > 0.25)
		{
			m_vHome = curOrigin;
			m_vLandCentre = curOrigin;
			if (m_bShown)
			{
				foreach (GZ_FlockBird b : m_aBirds)
				{
					if (!b)
						continue;
					b.m_HomeNest = null;
					b.m_Nest = null;
				}
				ScanWires(world);
				GZ_BirdWires.FindNear(m_vHome, m_fPerchRadius, m_aWires, m_aPoles);
				MarkSpots();
				if (m_Nests)
					m_Nests.Clear(true);
				if (m_iNests > 0 && m_aNestModels && !m_aNestModels.IsEmpty())
				{
					m_Nests = new GZ_BirdNests();
					m_Nests.Start(world, m_vHome, m_fNestRadius, m_aNestModels, m_iNests, m_iNestsPerHouse, m_bLog, m_eNestMode, m_fNestApart);
				}
				else
				{
					m_Nests = null;
				}
			}
		}

		float dist = 100000;
		m_fZoom = 1;
		if (!System.IsConsoleApp())
		{
			vector camera[4];
			world.GetCurrentCamera(camera);
			m_vCamera = camera[3];
			CameraManager manager = GetGame().GetCameraManager();
			if (manager && manager.CurrentCamera())
				m_fZoom = Math.Max(0.577 / Math.Max(Math.Tan(manager.CurrentCamera().GetVerticalFOV() * Math.DEG2RAD * 0.5), 0.05), 1);
			dist = vector.Distance(camera[3], m_vHome);
			if (!m_bMaster)
				GZ_BirdEyes.Tell(m_vCamera);
		}
		bool seen = !System.IsConsoleApp() && dist < m_fShowDistance;
		if (m_bSeen && dist < m_fShowDistance + 60)
			seen = true;
		if (m_bMaster)
		{
			// near any player, and a little earlier than the players see them
			vector near;
			float nearest = Math.Sqrt(GZ_BirdEyes.NearestSq(m_vHome, near)) - 40;
			if (System.IsConsoleApp())
				m_vCamera = near;
			dist = Math.Min(dist, nearest);
		}
		if (!m_bShown && dist < m_fShowDistance)
		{
			m_bShown = true;
			if (m_bHits || m_bMaster)
				GZ_BirdHits.Get();
			if (m_Nests)
				m_Nests.Clear(true);
			if (m_iNests > 0 && m_aNestModels && !m_aNestModels.IsEmpty())
			{
				m_Nests = new GZ_BirdNests();
				m_Nests.Start(world, m_vHome, m_fNestRadius, m_aNestModels, m_iNests, m_iNestsPerHouse, m_bLog, m_eNestMode, m_fNestApart);
			}
			else
			{
				m_Nests = null;
			}
			ScanWires(world);
			GZ_BirdWires.FindNear(m_vHome, m_fPerchRadius, m_aWires, m_aPoles);
			MarkSpots();
			if (m_bLog)
				Print(string.Format("[GZ_BirdFlock] %1 of %2 cables and %3 poles in reach, %4 cable entities seen", m_aWires.Count(), GZ_BirdWires.CountWires(), m_aPoles.Count(), m_iScanSeen), LogLevel.NORMAL);
		}
		else if (m_bShown && dist > m_fShowDistance + 60)
		{
			m_bShown = false;
			StopFollowCam(false);
			if (m_Nests)
				m_Nests.Clear(true);
			m_Nests = null;
			RemoveBirds();
		}
		if (seen != m_bSeen)
			ShowModels(seen);
		if (!m_aLost.IsEmpty() && m_fReturnTime > 0 && m_fClock - m_aLost[0] > m_fReturnTime && dist > RETURN_DISTANCE)
			m_aLost.RemoveOrdered(0);
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnBirds()
	{
		if (m_bMaster && m_aBirds.Count() >= m_iCount - m_aLost.Count())
			return;
		if (!m_bMaster && m_aBirds.Count() >= m_aRecords.Count())
			return;

		if (!m_BirdResource)
		{
			m_BirdResource = Resource.Load(m_sBird);
			if (!m_sSitModel.IsEmpty())
				m_SitResource = Resource.Load(m_sSitModel);
			if (m_SitResource && !m_SitResource.IsValid())
				m_SitResource = null;
			m_Wings = GZ_BirdFolds.Get(m_sSitModel);
			m_OtherWings = GZ_BirdFolds.Get(m_sOtherSitModel);
			if (!m_SitResource)
				m_Wings = GZ_BirdFolds.Get(m_sBird);
			if (!m_sLandModel.IsEmpty())
				m_LandResource = Resource.Load(m_sLandModel);
			if (m_LandResource && !m_LandResource.IsValid())
				m_LandResource = null;
			if (!m_sOtherLandModel.IsEmpty())
				m_OtherLandResource = Resource.Load(m_sOtherLandModel);
			if (m_OtherLandResource && !m_OtherLandResource.IsValid())
				m_OtherLandResource = null;
			if (!m_sOtherBird.IsEmpty())
				m_OtherResource = Resource.Load(m_sOtherBird);
			if (m_OtherResource && !m_OtherResource.IsValid())
				m_OtherResource = null;
			if (!m_sOtherSitModel.IsEmpty())
				m_OtherSitResource = Resource.Load(m_sOtherSitModel);
			if (m_OtherSitResource && !m_OtherSitResource.IsValid())
				m_OtherSitResource = null;
		}

		if (!m_BirdResource || !m_BirdResource.IsValid())
		{
			Print("[GZ_BirdFlock] bird prefab not found: " + m_sBird, LogLevel.ERROR);
			m_iCount = 0;
			return;
		}

		if (!m_bMaster)
		{
			// the birds the server has told about
			int made = 0;
			foreach (GZ_BirdRecord known : m_aRecords)
			{
				if (made >= SPAWN_PER_FRAME)
					break;
				if (ById(known.m_iId))
					continue;

				GZ_FlockBird told = MakeBird(known.m_iId);
				told.m_vSpot = known.m_vSpot;
				told.m_ePerch = known.m_iPerch;
				told.m_vFace = known.m_vFace;
				told.m_vSeatUp = known.m_vUp;
				told.m_bFeast = known.m_bFeast;
				Settle(told, !known.m_bDown);
				// just told: right where it is on the server
				float age = (System.GetTickCount() - known.m_iWhen) * 0.001;
				if (!known.m_bDown && known.m_iWhen != 0 && age >= 0 && age < 4)
				{
					told.m_vPos = known.m_vSpot + known.m_vFace * age;
					told.m_vVel = known.m_vFace;
					told.m_vFace = told.m_vForward;
				}
				if (!AddBird(told))
					return;
				made++;
			}
			return;
		}

		for (int i = 0; i < SPAWN_PER_FRAME && m_aBirds.Count() < m_iCount - m_aLost.Count(); i++)
		{
			int id = 0;
			while (ById(id))
			{
				id++;
			}
			GZ_FlockBird bird = MakeBird(id);
			bird.m_vSpot = PickSpot(bird);
			Settle(bird, m_bAirborne && (!m_bOwnRhythm || m_eStyle == GZ_EBirdStyle.SOAR));
			if (!AddBird(bird))
				return;
			if (bird.m_eState == GZ_EBirdState.FLY)
				SendBird(bird, GZ_EBirdOrder.FLIES);
			else
				SendBird(bird, GZ_EBirdOrder.SITS);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected GZ_FlockBird ById(int id)
	{
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_iId == id)
				return bird;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! A bird with everything that is its own. It follows from the seed and the number, so it is the same on all machines
	protected GZ_FlockBird MakeBird(int id)
	{
		GZ_FlockBird bird = new GZ_FlockBird();
		bird.m_iId = id;
		m_SlotRnd.SetSeed(m_iUsedSeed * 53 + id * 101 + 7);
		bird.m_fLead = 1;
		if (m_SlotRnd.RandFloat01() < 0.7)
			bird.m_fLead = m_SlotRnd.RandFloatXY(0.15, 1.0);
		bird.m_fLag = m_SlotRnd.RandFloatXY(0, 1.6);
		bird.m_fCruise = m_fCruise * m_SlotRnd.RandFloatXY(0.93, 1.07);
		bird.m_fHeight = m_SlotRnd.RandFloatXY(-3, 3);
		bird.m_fClimb = m_SlotRnd.RandFloatXY(1.6, 2.6);
		bird.m_fSeed = m_SlotRnd.RandFloatXY(0, 1000);
		bird.m_fLandWait = m_SlotRnd.RandFloatXY(0, 8);
		bird.m_fBeat = m_fBeatPace * m_SlotRnd.RandFloatXY(0.92, 1.08);
		float size = m_SlotRnd.RandFloatXY(0.94, 1.05);
		bird.m_bOther = m_OtherResource && m_SlotRnd.RandFloat01() < 0.5;
		if (bird.m_bOther)
			bird.m_fScale = SizeOf(m_OtherResource) * size;
		else
			bird.m_fScale = SizeOf(m_BirdResource) * size;

		bird.m_fThink = m_Rnd.RandFloatXY(0, THINK);
		bird.m_fOwed = m_Rnd.RandFloatXY(0, 0.1); // not all in the same frame
		bird.m_fGlideWait = m_Rnd.RandFloatXY(1, 6);
		bird.m_fStay = m_fGroundTime * m_Rnd.RandFloatXY(0.05, 1.2);
		if (m_eStyle == GZ_EBirdStyle.SOAR)
			bird.m_fAir = m_fAirTime * m_Rnd.RandFloatXY(0.15, 1.3);
		bird.m_fTailWait = m_Rnd.RandFloatXY(1, 8);
		bird.m_vUp = vector.Up;
		bird.m_fStuntWait = m_Rnd.RandFloatXY(6, 40);
		bird.m_fCircle = m_Rnd.RandFloatXY(4, 40);
		bird.m_fDown = m_fTouchdown;
		float yaw = m_Rnd.RandFloatXY(0, Math.PI2);
		bird.m_vForward = Vector(Math.Sin(yaw), 0, Math.Cos(yaw));
		return bird;
	}

	//------------------------------------------------------------------------------------------------
	//! A new bird sits at its place, or is in the air near the goal
	protected void Settle(GZ_FlockBird bird, bool flies)
	{
		bird.m_vPos = bird.m_vSpot;
		bird.m_vFeed = bird.m_vSpot;
		bird.m_bTerrain = bird.m_ePerch == GZ_EBirdPerch.GROUND && Math.AbsFloat(bird.m_vSpot[1] - GroundAt(bird.m_vSpot[0], bird.m_vSpot[2])) < 0.12;
		if (bird.m_vFace.LengthSq() > 0.5)
			bird.m_vForward = bird.m_vFace;
		else
			bird.m_vFace = bird.m_vForward;
		bird.m_eState = GZ_EBirdState.GROUND;
		if (!flies)
			return;

		vector goal = GoalAt(m_fClock);
		bird.m_bGlide = m_eStyle == GZ_EBirdStyle.SOAR;
		float x = goal[0] + m_Rnd.RandFloatXY(-8, 8);
		float z = goal[2] + m_Rnd.RandFloatXY(-8, 8);
		bird.m_vPos = Vector(x, GroundAt(x, z) + goal[1] + m_Rnd.RandFloatXY(-3, 3), z);
		bird.m_vVel = bird.m_vForward * bird.m_fCruise;
		bird.m_fGround = GroundAt(x, z);
		bird.m_eState = GZ_EBirdState.FLY;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddBird(GZ_FlockBird bird)
	{
		if (m_bSeen && !Embody(bird))
			return false;
		m_aBirds.Insert(bird);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Gives a bird its model
	protected bool Embody(GZ_FlockBird bird)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = bird.m_vPos;
		Resource form = m_BirdResource;
		if (bird.m_bOther)
			form = m_OtherResource;
		bird.m_Entity = GetGame().SpawnEntityPrefabLocal(form, GetWorld(), params);
		if (!bird.m_Entity)
		{
			Print("[GZ_BirdFlock] could not create a bird", LogLevel.ERROR);
			m_iCount = 0;
			m_aRecords.Clear();
			return false;
		}

		if (bird.m_bOther && !m_OtherFlyObject)
			m_OtherFlyObject = bird.m_Entity.GetVObject();
		if (!bird.m_bOther && !m_FlyObject)
			m_FlyObject = bird.m_Entity.GetVObject();
		bird.m_Pose.Init(bird.m_Entity, m_vWingShape, m_vTailShape, m_fHeadSize);
		CacheBones(bird);
		SetLegs(bird);
		bird.m_Anim = BirdAnimationComponent.Cast(bird.m_Entity.FindComponent(BirdAnimationComponent));
		if (bird.m_Anim)
		{
			bird.m_iCmdFly = bird.m_Anim.BindCommand("CMD_Fly");
			bird.m_iVarMove = bird.m_Anim.BindIntVariable("MovementSpeed");
			bird.m_iVarGlide = bird.m_Anim.BindFloatVariable("GlidingSpeed");
			bird.m_Anim.EnableUpdate(bird.m_Entity, !m_bOwnUpdate);
		}

		if (m_aBirds.IsEmpty() && m_bLog)
		{
			bool updates = false;
			if (bird.m_Anim)
				updates = bird.m_Anim.IsUpdateEnabled(bird.m_Entity);
			Print(string.Format("[GZ_BirdFlock] first bird: component %1, updates %2, command %3, variables %4 %5", bird.m_Anim != null, updates, bird.m_iCmdFly, bird.m_iVarMove, bird.m_iVarGlide), LogLevel.NORMAL);
		}

		if (bird.m_eState != GZ_EBirdState.GROUND)
		{
			AnimTakeOff(bird);
			bird.m_fFlyAnim = 1.6;
		}
		else if (bird.m_fTime > 0)
		{
			// was here before without a model
			Place(bird, 0.01);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The camera came near or went away. On the server the birds live on without models as long as another player is near
	protected void ShowModels(bool on)
	{
		m_bSeen = on;
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (on && !bird.m_Entity)
			{
				if (!Embody(bird))
					return;
			}
			else if (!on && bird.m_Entity)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(bird.m_Entity);
				bird.m_Entity = null;
				bird.m_Anim = null;
				bird.m_Pose = new GZ_BirdPose();
				bird.m_bFine = false;
				bird.m_bFolded = false;
				bird.m_bOpen = false;
				bird.m_bHeadSeen = false;
				bird.m_iSignal = 0;
			}
		}
		if (!on)
			DropSpares();
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveBirds()
	{
		if (!m_aBirds)
			return;

		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (!bird)
				continue;

			bird.m_bGone = true;
			bird.m_Target = null;
			if (bird.m_Nest)
				bird.m_Nest.m_bBusy = false;
			bird.m_Nest = null;
			bird.m_HomeNest = null;
			if (bird.m_Entity)
				SCR_EntityHelper.DeleteEntityAndChildren(bird.m_Entity);
			bird.m_Entity = null;
		}
		if (m_Bone)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_Bone);
			m_Bone = null;
		}
		m_bBoneFalls = false;
		DropSpares();
		m_aBirds.Clear();
		if (Tells())
			Rpc(RpcDo_Clear);
		m_RoundWire = null;
		m_iWingBird = -1;
		m_LandBird = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void DropSpares()
	{
		foreach (IEntity spare : m_aSpare)
		{
			if (spare)
				SCR_EntityHelper.DeleteEntityAndChildren(spare);
		}
		m_aSpare.Clear();
		m_aSpareBirds.Clear();
		m_aSpareChest.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected float GroundAt(float x, float z)
	{
		return GetWorld().GetSurfaceY(x, z);
	}

	//------------------------------------------------------------------------------------------------
	//! Next place to sit: a wire, a pole, or the ground or a roof. Birds with their own rhythm like to settle near others.
	protected vector PickSpot(GZ_FlockBird self)
	{
		if (self.m_Nest)
		{
			self.m_Nest.m_bBusy = false;
			self.m_Nest = null;
		}
		self.m_ePerch = GZ_EBirdPerch.GROUND;
		self.m_Wire = null;
		self.m_vFace = vector.Zero;
		self.m_vSeatUp = vector.Up;
		self.m_bFeast = false;

		if (WantsCarrion(self) && m_bCalm)
		{
			// comes down some steps away from the body and walks the rest
			self.m_bFeast = true;
			self.m_iPart = -1;
			float from = m_Rnd.RandFloatXY(0, Math.PI2);
			float off = m_Rnd.RandFloatXY(1.8, 3.2) * Math.Max(self.m_fScale, 1);
			m_iSeatGround++;
			return PickGround(self, m_Carcass.m_vPos + Vector(Math.Cos(from) * off, 0, Math.Sin(from) * off), 0.8);
		}

		// ground birds stay on the ground, all others like a high seat when there is one
		float high = m_fHighShare;
		if (m_eStyle == GZ_EBirdStyle.RUNNER)
			high = 0;

		bool wire = m_bWireRound;
		if (m_bOwnRhythm)
			wire = m_Rnd.RandFloat01() < Math.Max(m_fWireShare, high);

		vector spot;
		if (!m_bNestHover && m_fNestReturnShare > 0 && m_Nests && m_Nests.Count() > 0 && m_Rnd.RandFloat01() < m_fNestReturnShare && PickNest(self, spot))
		{
			m_iSeatNest++;
			return spot;
		}

		if (wire && PickWire(self, spot))
		{
			m_iSeatWire++;
			return spot;
		}

		// the high rounds take what is around: a lantern or a pole, else a house roof, before the ground
		if (wire && PickPole(self, spot))
		{
			m_iSeatPole++;
			return spot;
		}

		if (wire && PickRoof(self, spot))
		{
			m_iSeatRoof++;
			return spot;
		}

		if (m_Rnd.RandFloat01() < Math.Max(m_fPoleShare, high) && PickPole(self, spot))
		{
			m_iSeatPole++;
			return spot;
		}

		vector center = m_vLandCentre;
		if (m_bOwnRhythm)
		{
			float angle = m_Rnd.RandFloatXY(0, Math.PI2);
			float dist = m_fFeedRadius * Math.Sqrt(m_Rnd.RandFloat01());
			center = m_vHome + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
			GZ_FlockBird friend = RandomFriend(self, GZ_EBirdPerch.GROUND);
			if (friend && m_Rnd.RandFloat01() < 0.6)
				center = friend.m_vSpot;
		}
		m_iSeatGround++;
		return PickGround(self, center);
	}

	//------------------------------------------------------------------------------------------------
	//! Another bird that sits, or is about to sit, on this kind of place
	protected GZ_FlockBird RandomFriend(GZ_FlockBird self, GZ_EBirdPerch perch)
	{
		int count = m_aBirds.Count();
		if (count == 0)
			return null;

		int first = m_Rnd.RandInt(0, count);
		for (int i = 0; i < count; i++)
		{
			int at = first + i;
			if (at >= count)
				at -= count;

			GZ_FlockBird other = m_aBirds[at];
			if (other != self && other.m_ePerch == perch && other.m_eState != GZ_EBirdState.FLY && other.m_eState != GZ_EBirdState.TAKEOFF)
				return other;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Assigns a persistent home nest to this bird (if not yet assigned) and returns its landing spot when free
	protected bool PickNest(GZ_FlockBird self, out vector spot)
	{
		if (!m_Nests || m_Nests.Count() == 0)
			return false;

		if (!self.m_HomeNest)
		{
			int idx = m_aBirds.Find(self);
			if (idx < 0)
				idx = m_Rnd.RandInt(0, m_Nests.Count());
			self.m_HomeNest = m_Nests.GetSpot(idx % m_Nests.Count());
		}

		GZ_NestSpot home = self.m_HomeNest;
		if (!home || home.m_bBusy)
			return false;

		vector seat;
		if (home.m_bWall)
			seat = home.m_vPos + home.m_vOut * 0.12 + vector.Up * m_fNestSitHeight;
		else
			seat = home.m_vPos + vector.Up * m_fNestSitHeight;

		if (vector.DistanceSq(seat, m_vCamera) < 9)
			return false;

		home.m_bBusy = true;
		self.m_Nest = home;
		self.m_ePerch = GZ_EBirdPerch.NEST;
		self.m_vSeatUp = vector.Up;
		vector face = home.m_vOut;
		face[1] = 0;
		if (face.LengthSq() < 0.01)
			face = Vector(1, 0, 0);
		face.Normalize();
		self.m_vFace = face;
		spot = seat - face * (m_fFootAhead * self.m_fScale * 0.35);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Powerlines that the world streams without the generator that baked them: no pole could
	//! read them while it was created, so the flock looks for cable entities around its home
	protected void ScanWires(BaseWorld world)
	{
		if (!world)
			return;

		m_iScanSeen = 0;
		m_aRoofBuildings.Clear();
		world.QueryEntitiesBySphere(m_vHome, m_fPerchRadius + 60, AddCableEntity, null, EQueryEntitiesFlags.ALL);
		FindRoofs(world);
	}

	//------------------------------------------------------------------------------------------------
	//! Level, out-of-reach places on the roofs of the houses around, for the high rounds
	protected void FindRoofs(BaseWorld world)
	{
		m_aRoofs.Clear();
		foreach (IEntity house : m_aRoofBuildings)
		{
			if (!house || m_aRoofs.Count() >= 12)
				continue;

			// a roof worth sitting on: a real house, not a door or a chimney slab
			vector lo, hi;
			house.GetBounds(lo, hi);
			if (hi[0] - lo[0] < 3 || hi[0] - lo[0] > 40 || hi[2] - lo[2] < 3 || hi[2] - lo[2] > 40 || hi[1] - lo[1] < 2.5)
				continue;

			for (int i = 0; i < 5 && m_aRoofs.Count() < 12; i++)
			{
				vector at = Vector(Math.Lerp(lo[0], hi[0], 0.15 + m_Rnd.RandFloat01() * 0.7), hi[1] + 3, Math.Lerp(lo[2], hi[2], 0.15 + m_Rnd.RandFloat01() * 0.7));
				vector top = house.CoordToParent(at);

				float ground = world.GetSurfaceY(top[0], top[2]);
				m_Trace.Start = top;
				m_Trace.End = Vector(top[0], ground + 1, top[2]);
				m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
				m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
				float part = world.TraceMove(m_Trace, null);
				if (part >= 1 || m_Trace.TraceNorm[1] < 0.7)
					continue;

				// the roof, not a step or a wall ledge near the ground
				vector pos = vector.Lerp(m_Trace.Start, m_Trace.End, part);
				if (pos[1] - ground < 2.5)
					continue;

				m_aRoofs.Insert(pos);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! With m_bMarkSpots: a colored debug sphere on every seat the search knows, so the ones it
	//! misses can be found. Whatever has no sphere is not seen as a seat
	protected void MarkSpots()
	{
		ClearSpotMarks();
		if (!m_bMarkSpots)
			return;

		foreach (GZ_BirdWire wire : m_aWires)
		{
			MarkSpot(wire.At(0.15), MARK_WIRE);
			MarkSpot(wire.At(0.85), MARK_WIRE);
		}
		foreach (GZ_BirdPole pole : m_aPoles)
		{
			vector pos;
			if (TracePole(pole, 0, 0, pos))
				MarkSpot(pos, MARK_POLE);
		}
		foreach (vector roof : m_aRoofs)
			MarkSpot(roof, MARK_ROOF);
	}

	//------------------------------------------------------------------------------------------------
	protected void MarkSpot(vector pos, int color)
	{
		if (m_aSpotMarks.Count() >= 60)
			return;

		// a local debug shape, like the ones of m_bDraw: no entity, nothing replicated
		Shape shape = Shape.CreateSphere(color, ShapeFlags.NOZBUFFER | ShapeFlags.NOOUTLINE | ShapeFlags.TRANSP, pos, 0.3);
		if (shape)
			m_aSpotMarks.Insert(shape);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearSpotMarks()
	{
		// dropping the references removes the debug shapes
		m_aSpotMarks.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Flight path trace of the config module: a line behind every flying bird, red where the
	//! way went through an object instead of around it. Needs debug rendering (Workbench or -debug)
	//------------------------------------------------------------------------------------------------
	//! The trace's first beat, at a scattered moment: every flock keeps this offset forever,
	//! so a map full of flocks does not trace all of its birds in one and the same frame
	protected void TraceBegin()
	{
		GetGame().GetCallqueue().CallLater(TraceTick, TRACE_TICK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void TraceTick()
	{
		bool on = GZ_BirdsConfig.TracePaths();

		// off: drop the segments, they vanish with their references
		if (!on)
		{
			if (m_aTrace.Count() > 0)
			{
				m_aTrace.Clear();
				foreach (GZ_FlockBird bird : m_aBirds)
				{
					bird.m_bTraceOn = false;
				}
			}
			return;
		}

		int count = m_aBirds.Count();
		if (count == 0)
			return;

		// how many segments the trace keeps: the set lifetime per bird, capped
		int keep = GZ_BirdsConfig.TraceLife() * 2 * count;
		if (keep > TRACE_MAX)
			keep = TRACE_MAX;

		// one slice of the flock per tick: every bird keeps its half-second cadence, and
		// a frame carries a fifth of the flock instead of all of it, on every machine
		int slice = count / TRACE_SLICES + 1;
		for (int n = 0; n < slice; n++)
		{
			if (m_iTraceCursor >= count)
				m_iTraceCursor = 0;
			GZ_FlockBird bird = m_aBirds[m_iTraceCursor];
			m_iTraceCursor = m_iTraceCursor + 1;

			bool flying = bird.m_eState == GZ_EBirdState.FLY || bird.m_eState == GZ_EBirdState.TAKEOFF;

			// sitting: no line, and the next flight starts a fresh one
			if (!flying)
			{
				bird.m_bTraceOn = false;
				continue;
			}

			if (!bird.m_bTraceOn)
			{
				bird.m_bTraceOn = true;
				bird.m_vTraceFrom = bird.m_vPos;
				continue;
			}

			if (vector.DistanceSq(bird.m_vPos, bird.m_vTraceFrom) < 0.04)
				continue;

			// the same ball trace the wing check uses: red where no wing would have fit,
			// and one script.log line that says what the bird was doing there
			int color = TRACE_CLEAR;
			m_BallTrace.Start = bird.m_vTraceFrom;
			m_BallTrace.End = bird.m_vPos;
			m_BallTrace.Radius = 0.15 * bird.m_fScale;
			m_BallTrace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
			m_BallTrace.LayerMask = EPhysicsLayerDefs.Projectile;
			float hit = GetWorld().TraceMove(m_BallTrace, null);
			if (hit < 1)
			{
				// the push-off from the seat itself is not a pass-through, it is the perch
				bool perch = bird.m_eState == GZ_EBirdState.TAKEOFF && hit < 0.25;
				if (!perch)
				{
					color = TRACE_HIT;
					TraceRed(bird, hit);
				}
			}

			Shape seg = Shape.CreateLine(color, ShapeFlags.NOZBUFFER, bird.m_vTraceFrom, bird.m_vPos);
			if (seg)
				m_aTrace.Insert(seg);
			bird.m_vTraceFrom = bird.m_vPos;
		}

		// the oldest segments go first, so every line lives its set time
		while (m_aTrace.Count() > keep)
			m_aTrace.RemoveItem(m_aTrace[0]);
	}

	//------------------------------------------------------------------------------------------------
	//! One red segment of the trace, in the script.log: state, stunt and the avoid force say
	//! which steering has to bend, and whether the probe never saw the wall at all
	protected void TraceRed(GZ_FlockBird bird, float hit)
	{
		float force = Math.Sqrt(bird.m_vAvoid.LengthSq());
		float spot = vector.DistanceXZ(bird.m_vSpot, bird.m_vPos);
		Print(string.Format("[GZ_BirdFlock] red %1: stunt %2, hit at %3, %4 m up, speed %5, avoid %6 left at force %7, spot %8 m",
			typename.EnumToString(GZ_EBirdState, bird.m_eState),
			typename.EnumToString(GZ_EBirdStunt, bird.m_eStunt),
			hit,
			Math.Round(bird.m_vPos[1] - bird.m_fGround),
			Math.Round(bird.m_vVel.Length()),
			Math.Round(bird.m_fAvoid * 100),
			Math.Round(force),
			Math.Round(spot)));
	}


	//------------------------------------------------------------------------------------------------
	protected bool AddCableEntity(IEntity entity)
	{
		if (SCR_PowerPole.Cast(entity))
		{
			GZ_BirdWires.RegisterPoleEntity(entity);
		}
		else
		{
			string name = GZ_BirdWires.PrefabOf(entity);
			if (!name.IsEmpty())
			{
				// lanterns and lamps: poles without cables, their cap is the seat
				if (name.Contains("Lantern") || name.Contains("lantern") || name.Contains("Lamp") || name.Contains("lamp"))
					GZ_BirdWires.RegisterLantern(entity);

				// houses around: their roofs are seats for the high rounds
				if (m_eStyle != GZ_EBirdStyle.RUNNER && (name.Contains("AfghanHouse") || name.Contains("Barn") || KnownHouse(name)))
					m_aRoofBuildings.Insert(entity);
			}
		}
		if (GZ_BirdWires.RegisterCableEntity(entity))
			m_iScanSeen++;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! One of the houses the nest search has looked at
	protected bool KnownHouse(string name)
	{
		array<ref GZ_NestSpot> spots = {};
		return GZ_BirdNestPlaces.Get(name, spots);
	}

	//------------------------------------------------------------------------------------------------
	//! Free place on a cable. Most birds join others, and they keep to the parts near the poles, where the wind moves a cable least
	protected bool PickWire(GZ_FlockBird self, out vector spot)
	{
		if (m_aWires.IsEmpty())
			return false;

		for (int i = 0; i < 16; i++)
		{
			GZ_BirdWire wire;
			float part;
			GZ_FlockBird friend;
			if (m_Rnd.RandFloat01() < 0.8)
				friend = RandomFriend(self, GZ_EBirdPerch.WIRE);

			if (friend && friend.m_Wire)
			{
				wire = friend.m_Wire;
				float gap = m_fPerchGap * m_Rnd.RandFloatXY(1, 2.4) / wire.m_fLength;
				if (m_Rnd.RandFloat01() < 0.5)
					gap = -gap;
				part = friend.m_fWirePart + gap;
			}
			else
			{
				wire = m_aWires[m_Rnd.RandInt(0, m_aWires.Count())];
				if (!m_bOwnRhythm)
				{
					// a flock takes one line, not wires all around
					if (!m_RoundWire || m_RoundWire.m_bGone)
						m_RoundWire = wire;
					else if (vector.DistanceXZ(wire.At(0.5), m_RoundWire.At(0.5)) > 6)
						wire = m_RoundWire;
				}
				part = m_Rnd.RandFloatXY(0.04, 0.3);
				if (m_Rnd.RandFloat01() < 0.5)
					part = 1.0 - part;
			}

			if (wire.m_bGone)
			{
				m_iWireTryGone++;
				continue;
			}

			if (part < 0.02 || part > 0.98 || (part > 0.36 && part < 0.64))
			{
				m_iWireTryMid++;
				continue;
			}

			if (!WireFree(self, wire, part))
			{
				m_iWireTryBusy++;
				continue;
			}

			vector pos = wire.At(part);
			if (vector.DistanceSq(pos, m_vCamera) < 9)
			{
				m_iWireTryCam++;
				continue;
			}

			vector up = wire.UpAt(part);
			if (up[1] < 0.94)
			{
				m_iWireTryUp++;
				continue;
			}

			self.m_vSeatUp = up;
			vector along = wire.m_vB - wire.m_vA;
			along[1] = 0;
			along.Normalize();
			float side = 1;
			if ((m_iUsedSeed % 2 == 0) == (m_Rnd.RandFloat01() < 0.85))
				side = -1;
			self.m_vFace = Vector(along[2] * side, 0, -along[0] * side);
			spot = pos + up * WIRE_RADIUS - self.m_vFace * (m_fFootAhead * self.m_fScale);
			self.m_ePerch = GZ_EBirdPerch.WIRE;
			self.m_Wire = wire;
			self.m_fWirePart = part;
			m_iWireTryOk++;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Nobody of any flock sits there or is about to
	protected bool WireFree(GZ_FlockBird self, GZ_BirdWire wire, float part)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock)
				continue;
			float gap = Math.Max(m_fPerchGap, flock.m_fPerchGap) * 0.95 / wire.m_fLength;
			foreach (GZ_FlockBird other : flock.m_aBirds)
			{
				if (other != self && other.m_Wire == wire && Math.AbsFloat(other.m_fWirePart - part) < gap)
					return false;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool PoleFree(GZ_FlockBird self, vector pos)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock)
				continue;
			foreach (GZ_FlockBird other : flock.m_aBirds)
			{
				if (other != self && other.m_ePerch == GZ_EBirdPerch.POLE && vector.DistanceSq(other.m_vSpot, pos) < 0.5)
					return false;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool PickPole(GZ_FlockBird self, out vector spot)
	{
		if (m_aPoles.IsEmpty())
			return false;

		for (int i = 0; i < 8; i++)
		{
			GZ_BirdPole pole = m_aPoles[m_Rnd.RandInt(0, m_aPoles.Count())];
			// half of the tries go for the top, the others for the cross-arm, if it has one
			float aside = 0;
			if (i % 2 == 1)
				aside = m_Rnd.RandFloatXY(-1.3, 1.3);

			vector pos;
			if (!TracePole(pole, aside, 0, pos))
				continue;

			// both feet need support
			vector left;
			vector right;
			if (!TracePole(pole, aside - 0.05, pos[1], left) || !TracePole(pole, aside + 0.05, pos[1], right))
				continue;

			if (vector.DistanceSq(pos, m_vCamera) < 9 || !PoleFree(self, pos))
				continue;

			vector face = Vector(pole.m_vAlong[2], 0, -pole.m_vAlong[0]);
			face.Normalize();
			if (m_Rnd.RandFloat01() < 0.5)
				face = -face;
			self.m_vFace = face;
			spot = pos - face * (m_fFootAhead * self.m_fScale);
			self.m_ePerch = GZ_EBirdPerch.POLE;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Level surface near the top of a pole, looked for along the pole itself, because it leans.
	//! A lantern is much lower than a power pole, and its cap is barely above its foot
	protected bool TracePole(GZ_BirdPole pole, float aside, float level, out vector pos)
	{
		vector foot = pole.m_vPos + pole.m_vAlong * aside;
		float top = 40;
		float bottom = 4;
		if (pole.m_bLantern)
		{
			top = 8;
			bottom = 0.3;
		}
		m_Trace.Start = foot + pole.m_vUp * top;
		m_Trace.End = foot + pole.m_vUp * bottom;
		m_Trace.Flags = TraceFlags.ENTS;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		float part = GetWorld().TraceMove(m_Trace, null);
		if (part >= 1 || m_Trace.TraceNorm[1] < 0.8)
			return false;

		pos = vector.Lerp(m_Trace.Start, m_Trace.End, part);
		return level == 0 || Math.AbsFloat(pos[1] - level) < 0.02;
	}

	//------------------------------------------------------------------------------------------------
	//! A seat on the roof of a house around, for the high rounds without a wire or a pole
	protected bool PickRoof(GZ_FlockBird self, out vector spot)
	{
		int count = m_aRoofs.Count();
		if (count == 0)
			return false;

		for (int i = 0; i < 4; i++)
		{
			vector pos = m_aRoofs[m_Rnd.RandInt(0, count)];
			if (vector.DistanceSq(pos, m_vCamera) < 9 || !RoofFree(self, pos))
				continue;

			spot = pos;
			self.m_ePerch = GZ_EBirdPerch.GROUND;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Nobody of any flock sits on that roof place or is about to
	protected bool RoofFree(GZ_FlockBird self, vector pos)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock)
				continue;
			foreach (GZ_FlockBird other : flock.m_aBirds)
			{
				if (other != self && other.m_ePerch == GZ_EBirdPerch.GROUND && !other.m_bTerrain && vector.DistanceSq(other.m_vSpot, pos) < 0.5)
					return false;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! First fairly level surface below a point
	protected bool TraceDown(vector top, float depth, out vector pos)
	{
		m_Trace.Start = top;
		m_Trace.End = top - vector.Up * depth;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		float part = GetWorld().TraceMove(m_Trace, null);
		if (part >= 1 || m_Trace.TraceNorm[1] < 0.8)
			return false;

		pos = vector.Lerp(m_Trace.Start, m_Trace.End, part);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Free spot on fairly level ground or a roof. Falls back to the terrain below the centre.
	protected vector PickGround(GZ_FlockBird self, vector center, float radius = -1)
	{
		if (radius < 0)
			radius = m_fLandRadius;
		vector result = center;
		result[1] = GroundAt(result[0], result[2]);
		float apart = Math.Max(m_fPerchGap * m_fPerchGap * 2.2, 0.03);
		float shy = Math.Min(m_fRunRadius * 0.6, 8);

		for (int i = 0; i < 8; i++)
		{
			float angle = m_Rnd.RandFloatXY(0, Math.PI2);
			float dist = radius * Math.Sqrt(m_Rnd.RandFloat01());
			vector top = center + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
			float ground = GroundAt(top[0], top[2]);
			top[1] = Math.Max(ground, center[1]) + 25;
			vector pos;
			if (!TraceDown(top, top[1] - ground + 1, pos))
				continue;

			result = pos;
			bool free = vector.DistanceSq(pos, m_vCamera) > shy * shy;
			foreach (GZ_FlockBird other : m_aBirds)
			{
				if (other != self && vector.DistanceSq(other.m_vSpot, pos) < apart)
				{
					free = false;
					break;
				}
			}
			if (free)
				break;
		}
		return result;
	}

	//------------------------------------------------------------------------------------------------
	//! One bird of the flock looks ahead: buildings, cliffs and trees push the bird away,
	//! and make it slide along them the way it was already going, so the way bends around
	//! the corner instead of pressing against the wall
	protected void LookAhead()
	{
		int count = m_aBirds.Count();
		if (count == 0)
			return;

		m_iTraceBird++;
		if (m_iTraceBird >= count)
			m_iTraceBird = 0;

		GZ_FlockBird bird = m_aBirds[m_iTraceBird];
		if (bird.m_eState != GZ_EBirdState.FLY && bird.m_eState != GZ_EBirdState.TAKEOFF && bird.m_eState != GZ_EBirdState.LAND)
			return;

		// a bird that hardly moves sits on its seat: its probe would only see the seat
		if (bird.m_vVel.LengthSq() < 9)
			return;

		m_WallTrace.Start = bird.m_vPos;
		m_WallTrace.End = bird.m_vPos + bird.m_vVel * 1.5;
		m_WallTrace.Radius = 0.2 * bird.m_fScale;
		m_WallTrace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_WallTrace.LayerMask = EPhysicsLayerDefs.Projectile;
		float part = GetWorld().TraceMove(m_WallTrace, null);
		if (part >= 1)
		{
			bird.m_bInside = false;
			return;
		}

		// a takeoff that begins inside its own seat geometry is a perch contact, not a
		// wall; past the first step the probe no longer sits in the seat, every hit is real
		if (bird.m_eState == GZ_EBirdState.TAKEOFF && part < 0.25 && bird.m_fTime < 0.6)
		{
			bird.m_bInside = false;
			return;
		}

		bird.m_vAvoidAt = bird.m_vPos + bird.m_vVel * (1.5 * part);

		// already inside: the way out is up and back where it came from, never the far
		// wall's normal, which would push it straight through the building
		vector push;
		if (part < 0.05)
		{
			if (!bird.m_bInside)
			{
				bird.m_bInside = true;
				Print(string.Format("[GZ_BirdFlock] bird %1 slipped inside at %2, state %3, stunt %4, speed %5",
					bird.m_iId, bird.m_vPos, typename.EnumToString(GZ_EBirdState, bird.m_eState),
					typename.EnumToString(GZ_EBirdStunt, bird.m_eStunt), Math.Round(bird.m_vVel.Length())));
			}
			vector back = bird.m_vVel;
			back.NormalizeSize();
			push = vector.Up * 1.4 - back * 0.6;
			push.Normalize();
			bird.m_vAvoid = push * 30;
			bird.m_fAvoid = 0.9;
			return;
		}
		bird.m_bInside = false;

		// over the wall first, along it only a little: skimming along it ends in a corner.
		// a bird that is still blocked after one push takes the pure way over the top
		vector normal = m_WallTrace.TraceNorm;
		bool again = bird.m_fAvoid > 0;
		vector slide = Vector(normal[2], 0, -normal[0]);
		if (slide.LengthSq() > 0.01 && !again)
		{
			slide.Normalize();
			float along = vector.Dot(slide, bird.m_vVel);
			float sign = 1.0;
			if (along < 0)
				sign = -1.0;
			push = normal * 1.3 + vector.Up * 1.1 + slide * (0.35 * sign);
		}
		else
			push = normal * 1.3 + vector.Up * 1.3;
		push.Normalize();

		float force = 32.0 * (1.1 - part);
		if (part < 0.45)
			force = force + 12;
		if (again)
			force = force * 1.5;
		// and it brakes, harder the closer the wall is: a bird would rather all but
		// stand in the air than be dragged along a wall and into a corner
		float brake = 0.9 * (1.0 - part);
		if (brake < 0.15)
			brake = 0.15;
		bird.m_vAvoid = push * force - bird.m_vVel * brake;
		// a bird that is still blocked keeps its push longer
		if (again)
			bird.m_fAvoid = 1.2;
		else
			bird.m_fAvoid = 0.9;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckThreats()
	{
		if (!m_bMaster)
			return;

		// birds that fear nobody find every body calm
		m_bCalm = m_fClock > m_fNoLanding;
		if (m_aBirds.IsEmpty() || (m_fRunRadius <= 0 && m_fVehicleRadius <= 0))
			return;

		if (m_Carcass)
		{
			m_fPersonDist = 1000;
			CheckPeople(m_Carcass.m_vPos, Math.Max(m_fRunRadius, m_fVehicleRadius) + 8);
			m_bCalm = m_fPersonDist > m_fRunRadius * 0.7 && m_fClock > m_fNoLanding;
		}

		bool sitting = false;
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_eState == GZ_EBirdState.GROUND && !bird.m_bFeast)
			{
				sitting = true;
				break;
			}
		}
		if (!sitting)
			return;

		// birds with their own rhythm sit all around, the others at one place
		vector center = m_vLandCentre;
		float radius = Math.Max(m_fRunRadius, m_fVehicleRadius) + m_fLandRadius + m_fGroundRoam;
		if (m_bWireRound && m_RoundWire)
		{
			center = m_RoundWire.At(0.5);
			radius += m_RoundWire.m_fLength * 0.5;
		}
		if (m_bOwnRhythm)
		{
			center = m_vHome;
			radius += m_fFeedRadius;
			if (m_fWireShare > 0 || m_fPoleShare > 0)
				radius = Math.Max(radius, m_fPerchRadius + 15);
		}
		CheckPeople(center, radius);
		CheckVehicles(center, radius + m_fVehicleRadius * 0.5);
	}

	//------------------------------------------------------------------------------------------------
	//! Everybody around a place, on foot or in a vehicle. From the list of all people: every flock searching the world for itself was expensive
	protected void CheckPeople(vector center, float radius)
	{
		for (int i = GZ_BirdPeople.s_aAll.Count() - 1; i >= 0; i--)
		{
			IEntity person = GZ_BirdPeople.s_aAll[i];
			if (!person)
			{
				GZ_BirdPeople.s_aAll.Remove(i);
				continue;
			}
			if (vector.DistanceSq(person.GetOrigin(), center) > radius * radius)
				continue;

			// people in vehicles are frightening as a vehicle, see CheckVehicles
			if (!CompartmentAccessComponent.GetVehicleIn(person))
				CheckPerson(ChimeraCharacter.Cast(person));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPerson(ChimeraCharacter character)
	{
		if (!character || m_fRunRadius <= 0)
			return;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller || controller.IsDead())
			return;

		vector pos = character.GetOrigin();
		float speed = controller.GetVelocity().Length();
		float pace = Math.Clamp(speed / RUN_PACE, 0.15, 1.0);
		float haste = Math.Clamp((speed - CALM_PACE) / (RUN_PACE - CALM_PACE), 0, 1);
		float radius = Math.Min(m_fCalmRadius, m_fRunRadius);
		if (speed < 0.3)
			radius *= 0.5;
		radius += (m_fRunRadius - radius) * haste;
		if (m_Carcass)
		{
			// large birds on the ground need time to get away
			m_fPersonDist = Math.Min(m_fPersonDist, vector.Distance(pos, m_Carcass.m_vPos));
			pace = Math.Max(pace, 0.35);
			radius = Math.Max(radius, m_fRunRadius * pace);
		}
		// high up nobody minds people who walk
		float high = m_fRunRadius * haste;
		if (m_bShy)
			high = radius;

		Alert(pos, m_fRunRadius * 2.2 * Math.Max(pace, 0.4));
		if (m_eStyle == GZ_EBirdStyle.RUNNER)
			RunFrom(pos, m_fRunRadius * 2.5 * pace);
		Fright(pos, radius, "person", high, haste > 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Vehicles, with or without somebody inside. The faster, the further away they frighten. Turning rotors always do
	protected void CheckVehicles(vector center, float radius)
	{
		array<ref GZ_BirdVehicle> all = GZ_BirdHits.GetMoving();
		if (!all || m_fVehicleRadius <= 0)
			return;

		foreach (GZ_BirdVehicle vehicle : all)
		{
			if (!vehicle.m_Entity)
				continue;
			vector pos = vehicle.m_Entity.GetOrigin();
			if (vector.DistanceSq(pos, center) > radius * radius)
				continue;

			if (vehicle.m_Rotors && vehicle.m_Rotors.EngineIsOn())
			{
				Fright(pos, m_fVehicleRadius * 1.5, "rotors");
				continue;
			}

			float speed = vehicle.m_vVel.Length();
			if (speed < 1)
				continue;

			float reach = Math.Min(6, m_fVehicleRadius);
			reach += (m_fVehicleRadius - reach) * Math.Clamp((speed - 1) / 13, 0, 1);
			float high = 0;
			if (m_bShy)
				high = reach;
			else if (speed > DRIVE_BY)
				high = m_fVehicleRadius * 0.4 * Math.Clamp((speed - DRIVE_BY) / 14, 0.4, 1);
			Alert(pos, reach * 1.5);
			Fright(pos, reach, "vehicle", high, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Close birds move in every frame, the others less often: by distance, and much less behind the camera. This is most of what the birds cost
	protected bool IsDue(GZ_FlockBird bird)
	{
		if (!bird.m_Entity)
		{
			// nobody sees it here, only its decisions count
			if (bird.m_eState == GZ_EBirdState.GROUND && bird.m_eAct != GZ_EBirdAct.WALK && bird.m_eAct != GZ_EBirdAct.HOP && bird.m_eAct != GZ_EBirdAct.RUN)
				return bird.m_fOwed >= 0.2;
			return bird.m_fOwed >= 0.07;
		}

		vector way = bird.m_vPos - m_vCamera;
		float far = way.LengthSq();
		float ahead = vector.Dot(way, m_vLook);
		bool hidden = far > 150 && (ahead < 0 || ahead * ahead < 0.12 * far);
		float large = m_fZoom * Math.Max(bird.m_fScale, 1);
		float seen = far / (large * large);
		float pause = 0;
		if (bird.m_eState == GZ_EBirdState.GROUND && bird.m_fTime > 3)
		{
			if (hidden || seen > 22500)
				pause = 0.25;
			else if (seen > 6400)
				pause = 0.1;
			else if (seen > 1600)
				pause = 0.032;
		}
		else if (hidden)
		{
			pause = 0.12;
		}
		else if (seen > 62500)
		{
			pause = 0.05;
		}
		else if (seen > 14400)
		{
			pause = 0.032;
		}
		else if (seen > 3600)
		{
			pause = 0.014;
		}
		return bird.m_fOwed >= pause;
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveBird(GZ_FlockBird bird, float dt)
	{
		bird.m_fTime += dt;
		switch (bird.m_eState)
		{
			case GZ_EBirdState.GROUND:
				Sit(bird, dt);
				break;

			case GZ_EBirdState.TAKEOFF:
				Climb(bird, dt);
				break;

			case GZ_EBirdState.TOUCHDOWN:
				Touchdown(bird);
				break;

			default:
				Fly(bird, dt);
				break;
		}

		if (bird.m_eState != GZ_EBirdState.GROUND || bird.m_fTime < 1.5 || bird.m_bMoved)
			Place(bird, dt);

		if (!bird.m_Entity)
			return;
		Animate(bird, dt);

		bool perched = bird.m_eState == GZ_EBirdState.GROUND && !bird.m_bTerrain;
		bird.m_fDropping = GZ_BirdDroppings.Tick(bird.m_fDropping, dt, m_fDroppingTime, Vent(bird), bird.m_vVel, m_fDroppingSize, m_eDropping, perched);
	}

	//------------------------------------------------------------------------------------------------
	//! Below the root of the tail
	protected vector Vent(GZ_FlockBird bird)
	{
		vector tail;
		if (bird.m_fDropping > 0.25 || !BonePos(bird, "Tail_1", tail))
			return bird.m_vPos + vector.Up * (0.045 * bird.m_fScale);

		vector mat[4];
		bird.m_Entity.GetWorldTransform(mat);
		tail = tail + Vector(-tail[0], -0.3 * tail[1], -0.012);
		return tail.Multiply4(mat);
	}

	//------------------------------------------------------------------------------------------------
	//! The size that is set in the prefab of a bird. It gets lost when the prefab is spawned at a place
	protected float SizeOf(Resource form)
	{
		float size = 1;
		IEntitySource source = form.GetResource().ToEntitySource();
		if (source)
			source.Get("scale", size);
		if (size <= 0)
			return 1;
		return size;
	}

	//------------------------------------------------------------------------------------------------
	//! A feeding bird puts one foot on what it tears at and leaves it there while it looks around
	protected void HoldPrey(GZ_FlockBird bird)
	{
		GZ_BirdLegs legs = bird.m_Pose.m_Legs;
		bool feeds = bird.m_eState == GZ_EBirdState.GROUND && bird.m_eAct == GZ_EBirdAct.FEED;
		if (feeds && legs.m_fHold == 0)
		{
			vector prey;
			float width = 0;
			if (m_Carcass && m_Carcass.Part(bird.m_iPart, prey, width) && prey[1] - bird.m_vPos[1] < STEP_UP * m_vKnee[0] * bird.m_fScale)
				legs.Grab(prey, width);
		}
		else if (!feeds && legs.m_fHold > 0 && (bird.m_eState != GZ_EBirdState.GROUND || bird.m_eAct != GZ_EBirdAct.LOOK))
		{
			legs.Grab(vector.Zero, 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Moves the wings. The pace follows what the bird has to do: a hard turn or a climb takes faster beats
	protected void Animate(GZ_FlockBird bird, float dt)
	{
		if (!m_bOwnUpdate || !bird.m_Anim || !bird.m_Entity)
			return;

		float effort = 0;
		float pace = 1;
		if (bird.m_eState == GZ_EBirdState.FLY || bird.m_eState == GZ_EBirdState.LAND)
		{
			effort = Math.Clamp((bird.m_vAcc.Length() * 0.4 + Math.Max(bird.m_vVel[1], 0)) / 5.0, 0, 1);
			pace = bird.m_fBeat * (0.95 + 0.35 * bird.m_fEffort);
		}
		else if (bird.m_eState == GZ_EBirdState.TAKEOFF)
		{
			effort = 1;
			pace = bird.m_fBeat * 1.15;
		}
		else if (bird.m_eState == GZ_EBirdState.TOUCHDOWN)
		{
			// the feet reach the ground when the clip is LAND_CLIP old
			pace = Math.Clamp(LAND_CLIP / bird.m_fDown, 1, 2.1);
		}
		else if (bird.m_eState == GZ_EBirdState.GROUND && WingsOpen(bird) && !bird.m_bFlaps && bird.m_fTime < 1.6)
		{
			// standing safely it folds the wings, in the clip only one second later
			pace = 1 + (2.4 / Math.Max(Math.Sqrt(bird.m_fScale), 0.9) - 1) * Smooth(bird.m_fTime / 0.15);
		}
		if (bird.m_fGlide > 0.5 && bird.m_eState != GZ_EBirdState.GROUND && bird.m_eState != GZ_EBirdState.TOUCHDOWN)
			pace = Math.Min(pace, 1);
		bird.m_fEffort += (effort - bird.m_fEffort) * Ease(3, dt);
		bird.m_fAnimStep += dt * pace;

		float far = vector.DistanceSq(bird.m_vPos, m_vCamera);
		float large = m_fZoom * Math.Max(bird.m_fScale, 1);
		float seen = far / (large * large);
		if (bird.m_bFeast)
			HoldPrey(bird);
		if (seen < 900 && bird.m_eState == GZ_EBirdState.GROUND && bird.m_ePerch != GZ_EBirdPerch.WIRE)
			bird.m_Pose.m_Legs.Wake();
		bird.m_Pose.m_Legs.m_fPitch = bird.m_Pose.GetPitch();
		bool legs = bird.m_eState == GZ_EBirdState.GROUND && bird.m_ePerch != GZ_EBirdPerch.WIRE && seen < 10000 && (bird.m_Pose.m_Legs.IsActive() || !bird.m_Pose.m_Legs.IsReady());

		// a diving bird draws its wings in
		float sweep = 0;
		if (bird.m_eStunt == GZ_EBirdStunt.STOOP && bird.m_eState != GZ_EBirdState.GROUND && bird.m_eState != GZ_EBirdState.TOUCHDOWN || bird.m_eStunt == GZ_EBirdStunt.PLUNGE && bird.m_fStunt < 1.4)
			sweep = 1;
		bird.m_Pose.m_fSweep += (sweep - bird.m_Pose.m_fSweep) * Ease(7, dt);
		if (sweep == 0 && bird.m_Pose.m_fSweep < 0.01)
			bird.m_Pose.m_fSweep = 0;

		if (m_SitResource)
			ChooseModel(bird, seen, dt);
		else if (m_Wings)
			SpreadWings(bird, seen, dt);
		if (bird.m_bFolded && bird.m_Pose.m_bPlates)
			FoldWings(bird, seen, dt);

		// the simple versions of the game's models let the wings hang; the model with folded wings has none to hang
		bool fine = WingsOpen(bird) && (bird.m_eState == GZ_EBirdState.GROUND || bird.m_eState == GZ_EBirdState.TOUCHDOWN) && far < FINE_DISTANCE * FINE_DISTANCE * m_fZoom * m_fZoom;
		if (fine != bird.m_bFine)
		{
			bird.m_bFine = fine;
			if (fine)
				bird.m_Entity.SetFixedLOD(0);
			else
				bird.m_Entity.SetFixedLOD(-1);
		}

		InTheAir(bird, dt, seen);
		if (seen < BEAK_DISTANCE * BEAK_DISTANCE)
		{
			bird.m_Beak.m_fFood = BeakFor(bird);
			bird.m_Beak.Update(dt);
			bird.m_Pose.m_fBeak = bird.m_Beak.m_fOpen;
		}
		else if (bird.m_Pose.m_fBeak > 0)
		{
			bird.m_Beak.Close();
			bird.m_Pose.m_fBeak = 0;
		}
		bird.m_Pose.m_bToes = seen < 3600;

		if (bird.m_iSignal != 0)
			Remind(bird);
		bird.m_fSinceUp += bird.m_fAnimStep;
		bird.m_Anim.UpdateController(bird.m_Entity, bird.m_fAnimStep);
		bird.m_fAnimStep = 0;
		if (bird.m_eState == GZ_EBirdState.GROUND && (Stands(bird) || !m_SitResource) && bird.m_ePerch != GZ_EBirdPerch.WIRE && (legs || bird.m_bMoved))
		{
			bird.m_Pose.m_Legs.m_bFeel = seen < 900;
			if (bird.m_Pose.m_Legs.m_fSpeed <= 0)
				bird.m_fGo = 0;
			bird.m_Pose.m_Legs.Update(bird.m_Entity, dt, bird.m_vPos - vector.Up * bird.m_fSink, bird.m_vForward, bird.m_fScale, bird.m_bTerrain);
			bird.m_Pose.Follow();
		}
		bird.m_Pose.m_bStill = bird.m_eState == GZ_EBirdState.GROUND && Stands(bird) && bird.m_fTime > 0.25;
		if (bird.m_Pose.m_bStill && bird.m_ePerch == GZ_EBirdPerch.WIRE && seen < 2500)
		{
			vector up = bird.m_vSeatUp;
			bird.m_Pose.HoldCable(bird.m_Entity, bird.m_vPos + bird.m_vFace * (m_fFootAhead * bird.m_fScale) - up * WIRE_RADIUS, (up * bird.m_vFace).Normalized(), WIRE_RADIUS, bird.m_fScale);
		}
		bird.m_fLegTime += dt;
		if (m_SitResource && !Stands(bird))
			LegsInAir(bird, seen);
		bird.m_Pose.Settle(Ease(8, dt));
		bird.m_Pose.Apply(bird.m_Entity);
		bird.m_Entity.Update();
		// the two models hold their heads in different places, and a startled bird begins another animation in the middle of a bite:
		// the head starts where it was
		vector head;
		if (seen < 3600 && HeadPos(bird, head))
		{
			bool change = bird.m_bSwapped || bird.m_eState != bird.m_eHeadState || bird.m_eAct != bird.m_eHeadAct;
			if (change && bird.m_bHeadSeen)
			{
				// the bill points where it did: turned, measured, and turned again by what is missing
				float sign = 1;
				float turn = BillTurn(bird);
				for (int go = 0; go < 3 && Math.AbsFloat(turn) > BILL_JUMP && Math.AbsFloat(turn) < 100; go++)
				{
					bird.m_Pose.KeepBill(turn * sign);
					bird.m_Pose.Apply(bird.m_Entity);
					bird.m_Entity.Update();
					float left = BillTurn(bird);
					if (Math.AbsFloat(left) > Math.AbsFloat(turn))
					{
						// the wrong way round
						bird.m_Pose.KeepBill(-turn * sign);
						sign = -sign;
						bird.m_Pose.Apply(bird.m_Entity);
						bird.m_Entity.Update();
						left = turn;
					}
					turn = left;
				}
				HeadPos(bird, head);
			}
			vector place[4];
			bird.m_Entity.GetWorldTransform(place);
			if (change && bird.m_bHeadSeen)
			{
				// in the world, without the way the bird has flown: its tilt and its height jump in the same frame
				vector gap = bird.m_vSwapHead - (head.Multiply4(place) - bird.m_vPos);
				float size = Math.Max(place[0].Length(), 0.1);
				vector way;
				for (int axis = 0; axis < 3; axis++)
					way[axis] = vector.Dot(gap, place[axis]) / (size * size);
				float length = way.Length();
				if (length > HEAD_JUMP)
				{
					if (length > HEAD_SHIFT)
						way = way * (HEAD_SHIFT / length);
					bird.m_Pose.KeepHead(bird.m_Entity, way);
					bird.m_Pose.Apply(bird.m_Entity);
					bird.m_Entity.Update();
					HeadPos(bird, head);
				}
			}
			vector chest;
			if (m_fNeckIn > 0 && bird.m_bOpen && bird.m_eState == GZ_EBirdState.TAKEOFF && BonePos(bird, "Chest", chest))
			{
				// against Settle, which takes it back: after a tenth of a second the head is where it should be
				bird.m_Pose.DrawIn(bird.m_Entity, (chest - head) * m_fNeckIn, Ease(20, dt), Ease(8, dt));
			}
			bird.m_vSwapHead = head.Multiply4(place) - bird.m_vPos;
			HeadAxes(bird, bird.m_vSwapUp, bird.m_vSwapAhead);
			bird.m_bHeadSeen = true;
		}
		else
		{
			bird.m_bHeadSeen = false;
		}
		bird.m_bSwapped = false;
		bird.m_eHeadState = bird.m_eState;
		bird.m_eHeadAct = bird.m_eAct;
	}

	//------------------------------------------------------------------------------------------------
	//! Our flying birds keep their legs in the feathers. For the landing they reach forward, after the take-off they trail behind for a moment
	protected void LegsInAir(GZ_FlockBird bird, float seen)
	{
		GZ_BirdLegs legs = bird.m_Pose.m_Legs;
		float pitch = Rear(bird);
		if (seen > 6400)
		{
			legs.Reach(bird.m_Entity, 0, 0, 0, 0);
		}
		else if (bird.m_eState == GZ_EBirdState.TOUCHDOWN || bird.m_eState == GZ_EBirdState.GROUND)
		{
			float part = 1;
			if (bird.m_eState == GZ_EBirdState.TOUCHDOWN)
				part = Math.Min(bird.m_fTime / bird.m_fDown, 1);
			// from below the tail to the front, then down onto the ground
			float shows = Smooth((part - 0.2) / 0.22);
			float ahead = Smooth((part - 0.24) / 0.34);
			float down = Smooth((part - 0.8) / 0.2);
			legs.Reach(bird.m_Entity, shows, -50 + 82 * ahead - 34 * down - pitch, -10 + 68 * ahead - 42 * down - pitch, -10 + 126 * ahead - 26 * down - pitch);
		}
		else if (bird.m_fLegTime < 0.9)
		{
			// a short hunt lands again before they are all the way back
			float back = Smooth(bird.m_fLegTime / 0.45);
			legs.Reach(bird.m_Entity, 1 - Smooth((bird.m_fLegTime - 0.4) / 0.4), -8 - 54 * back, 5 - 60 * back, 80 - 145 * back, 0, 0, true);
		}
		else if (m_Bone && bird.m_eStunt == GZ_EBirdStunt.CARRY && (bird.m_iTurns > 0 || bird.m_fStunt < bird.m_fLetGo + 0.8))
		{
			// the feet hold the bone below the belly, then go back into the feathers
			float shown = Smooth(bird.m_fStunt / 0.4);
			if (bird.m_iTurns <= 0)
				shown = 1 - Smooth((bird.m_fStunt - bird.m_fLetGo - 0.2) / 0.6);
			legs.Reach(bird.m_Entity, shown, CARRY_SHIN, CARRY_SHAFT, CARRY_SOLE, CARRY_APART, 0.8);
			if (bird.m_iTurns > 0)
				bird.m_Pose.m_fGrip = CARRY_GRIP;
			else
				bird.m_Pose.m_fGrip = 0;
		}
		else
		{
			legs.Reach(bird.m_Entity, 0, 0, 0, 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Large soaring birds (vultures, eagles) carry a deeper wingbeat and close-pass feather rattle
	protected bool IsLargeWings()
	{
		return m_sWings == "SOUND_WINGS_LARGE" || m_fWingsReach > 18;
	}

	//------------------------------------------------------------------------------------------------
	//! Every stroke of the wings downwards is heard when startling or flying close by. Sailing birds are silent
	protected void Beat(GZ_FlockBird bird, float hand)
	{
		if (bird.m_bStroke)
		{
			bird.m_fHandEnd = Math.Min(bird.m_fHandEnd, hand);
			if (hand - bird.m_fHandEnd > STROKE)
			{
				bird.m_bStroke = false;
				bird.m_fHandEnd = hand;
			}
			return;
		}

		bird.m_fHandEnd = Math.Max(bird.m_fHandEnd, hand);
		if (bird.m_fHandEnd - hand < STROKE)
			return;

		bird.m_bStroke = true;
		bird.m_fHandEnd = hand;
		// the ones that go at a person beat hard, and are heard over the wings of the others
		bool mobbing = bird.m_eStunt == GZ_EBirdStunt.MOB_PERSON;
		if (m_sWings.IsEmpty() || m_fWingsReach <= 0 || bird.m_fGlide > 0.5 || bird.m_eState == GZ_EBirdState.GROUND || (!mobbing && m_fClock < m_fNextBeat))
			return;

		bool urgent = mobbing
			|| bird.m_eState == GZ_EBirdState.TAKEOFF
			|| bird.m_eState == GZ_EBirdState.TOUCHDOWN
			|| bird.m_fPanic > 0
			|| bird.m_vFlee.LengthSq() >= 1
			|| (m_fClock - m_fLastFright < 3.5);
		float reach = m_fWingsReach;
		if (!urgent)
		{
			if (IsLargeWings())
				reach *= 0.85;
			else
				reach *= 0.8;
		}
		if (vector.DistanceSq(bird.m_vPos, m_vCamera) > reach * reach)
			return;

		if (!mobbing)
			m_fNextBeat = m_fClock + BEAT_GAP;
		PlayAt(m_sWings, bird.m_vPos, true);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Carries(GZ_FlockBird bird)
	{
		return m_Bone && bird.m_eStunt == GZ_EBirdStunt.CARRY && bird.m_iTurns > 0;
	}

	//------------------------------------------------------------------------------------------------
	protected float Smooth(float x)
	{
		x = Math.Clamp(x, 0, 1);
		return x * x * (3 - 2 * x);
	}

	//------------------------------------------------------------------------------------------------
	//! Degrees a landing bird has raised its body: the wings and the open tail brake, the feet come forward
	protected float Rear(GZ_FlockBird bird)
	{
		if (bird.m_eState != GZ_EBirdState.TOUCHDOWN)
			return 0;

		float part = bird.m_fTime / bird.m_fDown;
		return REAR * Smooth((part - 0.1) / 0.4) * (1 - Smooth((part - 0.76) / 0.24));
	}

	//------------------------------------------------------------------------------------------------
	//! What makes a flying bird alive: the head stays level and looks around, the tail steers, the wing tips give way to the air
	protected void InTheAir(GZ_FlockBird bird, float dt, float seen)
	{
		GZ_BirdPose pose = bird.m_Pose;
		bool fly = bird.m_eState == GZ_EBirdState.FLY || bird.m_eState == GZ_EBirdState.LAND;
		if (seen > DETAIL_DISTANCE * DETAIL_DISTANCE || (!fly && bird.m_eState == GZ_EBirdState.GROUND && bird.m_fTime > 1 && (bird.m_bFolded || bird.m_fTime > 1.8)))
		{
			if (bird.m_eState == GZ_EBirdState.GROUND && seen <= DETAIL_DISTANCE * DETAIL_DISTANCE)
			{
				// the head belongs to what the bird does on its seat, see Idle
				vector head = pose.m_vAir;
				if (bird.m_eAct != GZ_EBirdAct.BATHE && bird.m_eAct != GZ_EBirdAct.FLAP && (pose.m_fFlutter != 0 || pose.m_fTailFan != 0 || pose.m_fTailTwist != 0))
					pose.Level();
				pose.m_vAir = head;
				if (!bird.m_bFolded && m_SitResource)
					pose.m_fTailOpen = Math.Clamp(TAIL_SHUT - pose.GetTailSpread(bird.m_Entity), 0, 60);
			}
			else if (pose.m_vAir != vector.Zero || pose.m_fFlutter != 0 || pose.m_fTailFan != 0)
			{
				pose.Level();
			}
			if (bird.m_eState != GZ_EBirdState.GROUND)
				pose.Straighten(1);
			return;
		}

		// what the head did on the ground fades away
		if (bird.m_eState != GZ_EBirdState.GROUND)
			pose.Straighten(Ease(9, dt));

		vector mat[4];
		bird.m_Entity.GetWorldTransform(mat);
		float size = Math.Max(bird.m_fScale, 0.1);
		float bank = Math.Asin(Math.Clamp(mat[0][1] / size, -1, 1)) * Math.RAD2DEG;
		float climb = Math.Asin(Math.Clamp(mat[2][1] / size, -1, 1)) * Math.RAD2DEG;
		bool still = m_eStyle == GZ_EBirdStyle.HOVER && bird.m_vVel.LengthSq() < 9;
		bool roll = bird.m_eStunt == GZ_EBirdStunt.PLUNGE && bird.m_fRolled != 0;

		// the eyes need a quiet picture: the head does not lean with the body
		bird.m_fGlance -= dt;
		if (bird.m_fGlance <= 0)
		{
			bird.m_fGlanceUp = 0;
			bird.m_fGlanceSide = 0;
			if (still)
			{
				bird.m_fGlanceUp = -m_Rnd.RandFloatXY(30, 45);
				bird.m_fGlanceSide = m_Rnd.RandFloatXY(-9, 9);
				bird.m_fGlance = m_Rnd.RandFloatXY(1.2, 3.5);
			}
			else if (m_eStyle == GZ_EBirdStyle.SOAR || m_eStyle == GZ_EBirdStyle.HOVER)
			{
				bird.m_fGlanceUp = -m_Rnd.RandFloatXY(8, 32);
				bird.m_fGlanceSide = m_Rnd.RandFloatXY(-38, 38);
				bird.m_fGlance = m_Rnd.RandFloatXY(1.2, 4);
			}
			else if (m_Rnd.RandFloat01() < 0.45)
			{
				bird.m_fGlanceUp = m_Rnd.RandFloatXY(-16, 6);
				bird.m_fGlanceSide = m_Rnd.RandFloatXY(-34, 34);
				bird.m_fGlance = m_Rnd.RandFloatXY(0.35, 0.9);
			}
			else
				bird.m_fGlance = m_Rnd.RandFloatXY(1.5, 5);
		}

		vector want = vector.Zero;
		if ((fly || bird.m_eState == GZ_EBirdState.TOUCHDOWN) && !roll && bird.m_eStunt != GZ_EBirdStunt.STOOP)
			want = Vector(Math.Clamp(bird.m_fGlanceUp - climb * 0.8, -42, 30), Math.Clamp(bank * 0.9, -48, 48), bird.m_fGlanceSide);
		// a rolling bird keeps its head level as far as the neck can turn
		if (bird.m_eStunt == GZ_EBirdStunt.TUMBLE && bird.m_fRolled != 0)
			want = Vector(want[0], Math.Clamp(bank * 0.9, -65, 65), 0);
		// climbing away it looks ahead, not into the sky
		if (bird.m_eState == GZ_EBirdState.TAKEOFF && bird.m_fTime > 0.1)
			want = Vector(Math.Clamp(-climb * 0.75, -42, 20), Math.Clamp(bank * 0.9, -48, 48), 0);
		// the landing animation already holds the head down: only a little more, or the neck becomes a hook
		if (bird.m_eState == GZ_EBirdState.TOUCHDOWN)
			want = Vector(Math.Clamp(-climb * 0.4, -14, 8), want[1] * 0.5, 0);
		pose.m_vAir = pose.m_vAir + (want - pose.m_vAir) * Ease(9, dt);
		// the landing animation of the game folds the tail in two places, too much for a long one: half of it is taken back
		if (!fly)
		{
			pose.m_fTail = -1.1 * Rear(bird);
			// after the touchdown the same animation throws the end of the tail up: measured, most of it is taken back
			pose.m_fTailEnd = Math.Clamp(pose.GetTailBend(bird.m_Entity) * TAIL_CALM, -45, 45);
			if (m_SitResource)
				pose.m_fTailOpen = Math.Clamp(TAIL_SHUT - pose.GetTailSpread(bird.m_Entity), 0, 60);
		}
		else if (pose.m_fTailEnd != 0)
		{
			pose.m_fTailEnd -= pose.m_fTailEnd * Ease(8, dt);
			if (Math.AbsFloat(pose.m_fTailEnd) < 0.6)
				pose.m_fTailEnd = 0;
		}
		if (fly && pose.m_fTailOpen != 0)
		{
			pose.m_fTailOpen -= pose.m_fTailOpen * Ease(8, dt);
			if (pose.m_fTailOpen < 0.6)
				pose.m_fTailOpen = 0;
		}
		// the neck comes forward with the head level, or a rearing bird looks like a goose
		if (bird.m_eState == GZ_EBirdState.TOUCHDOWN)
			pose.m_fNod = 1.4 * Rear(bird);

		// the tail: turns against a change of the bank, opens to brake, in tight turns and when slow
		float change = 0;
		if (dt > 0.001)
			change = Math.Clamp((bank - bird.m_fBank) / dt, -120, 120);
		bird.m_fBank = bank;
		float speed = bird.m_vVel.Length() / Math.Max(m_fCruise, 1);
		float fan = Math.Clamp(Math.AbsFloat(bank) / 45, 0, 1) * 7 + Math.Clamp(1.1 - speed, 0, 1) * 9;
		if (bird.m_eState == GZ_EBirdState.LAND || bird.m_eState == GZ_EBirdState.TOUCHDOWN)
			fan = 13;
		// the tail closes together with the wings
		if (bird.m_eState == GZ_EBirdState.GROUND)
			fan = -5 * pose.m_fClose;
		if (still)
			fan = 13;
		if (pose.m_fSweep > 0.2)
			fan = -4;
		float time = m_fClock + bird.m_fSeed * 10;
		float small = Math.Sin(time * 1.9) + Math.Sin(time * 3.1 + 1.3);
		float calm = 0.4 + 0.6 * bird.m_fGlide;
		float twist = change * 0.12 + small * 3.2 * calm;
		float turn = -bank * 0.12 + Math.Sin(time * 2.3 + 0.7) * 2 * calm;
		if (still)
			twist = twist * 2;
		float slow = Ease(6, dt);
		pose.m_fTailFan += (fan - pose.m_fTailFan) * slow;
		pose.m_fTailTwist += (twist - pose.m_fTailTwist) * slow;
		pose.m_fTailTurn += (turn - pose.m_fTailTurn) * slow;

		// wing tips: the air holds them back while the hand moves, on still wings gusts play with them
		vector hand;
		float bend = 0;
		if (BonePos(bird, "L_wrist", hand))
		{
			if (dt > 0.001 && bird.m_fHand != 0)
				bend = Math.Clamp((bird.m_fHand - hand[1]) / dt * TIP, -20, 20);
			bird.m_fHand = hand[1];
			Beat(bird, hand[1]);
		}

		// close low pass, hard bank, stoop or braking of a griffon / eagle: heavy primary-feather rattle
		if (IsLargeWings() && bird.m_eState != GZ_EBirdState.GROUND
			&& m_fClock - m_fLastBigRattle > 6.5
			&& m_fClock - m_fLastTakeOffSound > 3.5
			&& m_fClock - m_fLastLandSound > 3.5)
		{
			float rattleReach = Math.Min(m_fWingsReach, 32.0);
			float distSq = vector.DistanceSq(bird.m_vPos, m_vCamera);
			if (rattleReach > 0 && distSq <= rattleReach * rattleReach)
			{
				float velSq = bird.m_vVel.LengthSq();
				bool heavyRush = bird.m_eState == GZ_EBirdState.TOUCHDOWN
					|| bird.m_eStunt == GZ_EBirdStunt.STOOP
					|| (Math.AbsFloat(bank) > 20 && velSq > 49)
					|| (distSq <= 484 && velSq > 64);
				if (heavyRush)
				{
					m_fLastBigRattle = m_fClock;
					PlayAt("SOUND_FLOCK_LAND", bird.m_vPos, true);
				}
			}
		}
		float gust = Math.Sin(time * 0.9) * Math.Sin(time * 2.7 + 0.4);
		float lift = bird.m_fGlide * (4 + 3 * gust);
		float quick = Ease(22, dt);
		pose.m_fTipLeft += (bend + lift + bird.m_fGlide * small - pose.m_fTipLeft) * quick;
		pose.m_fTipRight += (bend + lift - bird.m_fGlide * small - pose.m_fTipRight) * quick;
		pose.m_fFlutter = 0.5 + bird.m_fGlide * (1.1 + 0.9 * gust);
		pose.m_fFlutterTime += dt * 26 / Math.Max(Math.Sqrt(size), 0.7);
		if (pose.m_fFlutterTime > 6283.185)
			pose.m_fFlutterTime -= 6283.185;
	}

	//------------------------------------------------------------------------------------------------
	//! Changes the model. In the air it is the flying one. While a bird brakes, stands with open wings or jumps off, it is the one with the body of the
	//! standing bird and open wings: the body does not change any more when the wings close. With closed wings it is the sitting one
	protected void ChooseModel(GZ_FlockBird bird, float seen, float dt)
	{
		// the wings brake until the feet are down, only then they fold
		bool down = bird.m_eState == GZ_EBirdState.GROUND;
		bool whole = WingsOf(bird) != null;
		if (bird.m_bFlaps && !whole)
			down = false;
		if (!down && !bird.m_bFolded)
		{
			if (bird.m_Pose.m_fClose > 0)
				bird.m_Pose.m_fClose = Math.Max(bird.m_Pose.m_fClose - dt / UNFOLD, 0);
			bird.m_Pose.m_fLift = 0;
			if (bird.m_Pose.m_fSpread > 0)
				bird.m_Pose.m_fSpread = Math.Max(bird.m_Pose.m_fSpread - dt / UNFOLD, 0);
		}

		int now = 0;
		if (bird.m_bFolded)
			now = 2;
		else if (bird.m_bOpen)
			now = 1;
		int want = 0;
		if (down)
			want = 2;
		else if (HasLandModel(bird) && seen < 10000)
		{
			float off = FLY_BODY * Math.Max(Math.Sqrt(bird.m_fScale), 0.7);
			if (bird.m_eState == GZ_EBirdState.TOUCHDOWN && bird.m_fTime > STAND_BODY * bird.m_fDown)
				want = 1;
			else if (bird.m_eState == GZ_EBirdState.GROUND)
				want = 1;
			else if (bird.m_eState == GZ_EBirdState.TAKEOFF && now > 0 && bird.m_fTime < off)
			{
				want = 1;
				// the body of the flying bird lies flatter
				if (now == 1)
					bird.m_Pose.m_fLean = m_fRise * Smooth(bird.m_fTime / off);
			}
		}
		// straight from the air onto the ground: the wings close on the body that stands
		if (want == 2 && !whole && now == 0 && bird.m_fTime > 0 && bird.m_fTime < 1.6 && seen < 10000 && HasLandModel(bird))
			want = 1;
		if (want == now)
			return;

		if (want == 2 && !whole)
		{
			// on the ground the clip needs a moment to fold them: before that the hands are only close because the wings point up
			if (bird.m_fTime < 0.4 && bird.m_fTime > 0)
				return;

			const float limit = 0.085;
			vector hand;
			if (bird.m_Pose.m_fClose <= 0 && BonePos(bird, "L_wrist_5b", hand) && Math.AbsFloat(hand[0]) >= limit && bird.m_fTime < 1.6)
			{
				bird.m_fFoldWait = FOLD_WAIT;
				return;
			}
			// the hand is at the body first, the long feathers follow: then both models have the same outline
			if (bird.m_fTime > 0 && (bird.m_fTime < 1.8 || bird.m_bShut) && seen < 3600)
			{
				bird.m_fFoldWait -= dt;
				bird.m_Pose.m_fClose = Smooth(1 - bird.m_fFoldWait / FOLD_WAIT);
				if (bird.m_fFoldWait > 0)
					return;
			}
		}

		VObject model = ModelOf(bird.m_bOther, want);
		if (!model)
			return;

		bird.m_bSwapped = true;
		bird.m_bFolded = want == 2;
		bird.m_bOpen = want == 1;
		bird.m_Pose.Free(bird.m_Entity);
		bird.m_Entity.SetObject(model, "");
		bird.m_bFine = false;
		bird.m_Entity.SetFixedLOD(-1);
		bird.m_Pose.Init(bird.m_Entity, m_vWingShape, m_vTailShape, m_fHeadSize);
		CacheBones(bird);
		bird.m_Pose.SetAnew();
		bird.m_fFoldWait = FOLD_WAIT;
		bird.m_bShut = bird.m_bFlaps;
		// out of the closed wings they open, in every other change they stay as they are
		if (whole && want == 2)
		{
			// this model can do both: its wings stay open until the bird stands
			bool lands = bird.m_fTime > 0 && bird.m_fTime < 1.6 && seen < 10000;
			bird.m_fSpreads = 0;
			bird.m_fFolding = 1;
			if (lands)
				bird.m_fFolding = 0;
			bird.m_Pose.m_fClose = bird.m_fFolding;
			bird.m_Pose.m_fShut = bird.m_fFolding;
			bird.m_Pose.m_fSettle = 0;
			bird.m_Pose.m_fSpread = 0;
			bird.m_Pose.m_fLift = 0;
		}
		else if (!whole && (now == 2 || want == 2) || seen >= 3600)
		{
			bird.m_Pose.m_fClose = 0;
			bird.m_Pose.m_fSpread = 0;
		}
		if (!whole && now == 2 && seen < 3600 && (bird.m_bFlaps || bird.m_fTime < 0.5))
			bird.m_Pose.m_fClose = 1;
		SetLegs(bird);
		// between the lying and the upright body: a bird that sits upright comes up out of the crouch of its landing
		if (want == 0)
			bird.m_Pose.m_fLean = 0;
		else if (now == 0 && bird.m_fTime < 1.6 && bird.m_fTime > 0)
		{
			float lean = m_fRise;
			if (bird.m_eState == GZ_EBirdState.TOUCHDOWN)
				lean *= TOUCH_LEAN;
			bird.m_fLeanGo = lean;
			bird.m_Pose.m_fLean = lean;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return null if its sitting model has only closed wings
	protected GZ_BirdFold WingsOf(GZ_FlockBird bird)
	{
		if (bird.m_bOther && m_OtherSitResource)
			return m_OtherWings;
		return m_Wings;
	}

	//------------------------------------------------------------------------------------------------
	protected bool WingsOpen(GZ_FlockBird bird)
	{
		return !bird.m_bFolded || bird.m_Pose.m_bPlates && bird.m_Pose.m_fShut < 1;
	}

	//------------------------------------------------------------------------------------------------
	//! The landing is over, the legs carry it
	protected bool Stands(GZ_FlockBird bird)
	{
		return bird.m_bFolded && (!bird.m_Pose.m_bPlates || bird.m_fFolding >= 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Big birds take longer for everything they do with their wings
	protected float WingPace(GZ_FlockBird bird)
	{
		return Math.Clamp(Math.Sqrt(bird.m_fScale), 0.7, 1.6);
	}

	//------------------------------------------------------------------------------------------------
	//! m from the middle to the tip of an open wing, 0 = it cannot open them on the ground
	protected float WingSpan(GZ_FlockBird bird)
	{
		GZ_BirdFold wings = WingsOf(bird);
		if (!wings)
			return 0;
		return wings.m_fSpan * bird.m_fScale;
	}

	//------------------------------------------------------------------------------------------------
	//! Beats per second on the ground
	protected float FlapRate(GZ_FlockBird bird)
	{
		return Math.Clamp(2.7 * Math.Pow(Math.Max(WingSpan(bird), 0.05), -0.6), 1.8, 11);
	}

	//------------------------------------------------------------------------------------------------
	//! Would open wings hit a neighbour? \param share how far it opens them
	protected bool HasWingRoom(GZ_FlockBird bird, float share, GZ_FlockBird without = null)
	{
		float span = WingSpan(bird) * share;
		vector ahead = bird.m_vForward;
		ahead[1] = 0;
		ahead.Normalize();
		foreach (GZ_FlockBird other : m_aBirds)
		{
			if (other == bird || other == without || other.m_eState != GZ_EBirdState.GROUND && other.m_eState != GZ_EBirdState.TOUCHDOWN)
				continue;

			vector to = other.m_vPos - bird.m_vPos;
			if (to.LengthSq() > 16 || Math.AbsFloat(to[1]) > 1)
				continue;
			float along = Math.AbsFloat(vector.Dot(to, ahead));
			float aside = Math.AbsFloat(to[0] * ahead[2] - to[2] * ahead[0]);
			if (aside < span + 0.1 * other.m_fScale && along < 0.45 * span + 0.2 * other.m_fScale)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The wings of a bird on the ground. After the landing they are laid along the body, then the closed ones of the model take over and settle.
	//! For a bath, a stretch or a few beats the same way back
	protected void FoldWings(GZ_FlockBird bird, float seen, float dt)
	{
		GZ_BirdPose pose = bird.m_Pose;
		if (seen >= 3600)
		{
			bird.m_bFlaps = false;
			bird.m_fFolding = 1;
			bird.m_fSpreads = 0;
			pose.m_fClose = 1;
			pose.m_fShut = 1;
			pose.m_fSettle = 0;
			pose.m_fSpread = 0;
			return;
		}

		float pace = WingPace(bird);
		if (bird.m_bFlaps && bird.m_fFolding >= 1)
		{
			if (pose.m_fShut > 0)
			{
				pose.m_fShut = Math.Max(pose.m_fShut - dt / UNSHUT, 0);
				pose.m_fSettle = Math.Min(pose.m_fSettle + dt / UNSHUT, 1);
			}
			else
			{
				bird.m_fSpreads = Math.Min(bird.m_fSpreads + dt / (SPREAD * pace), 1);
			}
		}
		else if (bird.m_fSpreads > 0)
		{
			bird.m_fSpreads = Math.Max(bird.m_fSpreads - dt / (SPREAD * pace), 0);
		}
		else if (bird.m_fFolding < 1)
		{
			// in the clip the hands come to the body first
			vector hand;
			if (bird.m_fFolding > 0 || bird.m_fTime > 1.6 || bird.m_fTime > 0.3 && BonePos(bird, "L_wrist_5b", hand) && Math.AbsFloat(hand[0]) < 0.38 * WingsOf(bird).m_fSpan)
				bird.m_fFolding = Math.Min(bird.m_fFolding + dt / (FOLD * pace), 1);
			pose.m_fLift = Math.Max(pose.m_fLift, Smooth(bird.m_fTime / 0.25));
			if (bird.m_fFolding >= 1)
				pose.m_Legs.Free(bird.m_Entity);
		}
		else if (pose.m_fShut < 1)
		{
			pose.m_fSettle = 1;
			pose.m_fShut = Math.Min(pose.m_fShut + dt / SHUT, 1);
		}
		else if (pose.m_fSettle > 0)
		{
			pose.m_fSettle = Math.Max(pose.m_fSettle - dt / (SETTLE * pace), 0);
		}
		pose.m_fClose = Smooth(bird.m_fFolding);
		pose.m_fSpread = Smooth(bird.m_fSpreads) * bird.m_fWide;
	}

	//------------------------------------------------------------------------------------------------
	//! The same for a bird with one model for everything, the pigeon of the game: its clips fold the wings
	protected void SpreadWings(GZ_FlockBird bird, float seen, float dt)
	{
		float way = dt / (SPREAD * WingPace(bird));
		if (bird.m_bFlaps && bird.m_eState == GZ_EBirdState.GROUND && seen < 3600)
			bird.m_fSpreads = Math.Min(bird.m_fSpreads + way, 1);
		else
			bird.m_fSpreads = Math.Max(bird.m_fSpreads - way, 0);
		bird.m_Pose.m_fSpread = Smooth(bird.m_fSpreads) * bird.m_fWide;
	}

	//------------------------------------------------------------------------------------------------
	//! Where it stands it stretches its wings, or beats them a few times. A bird that does not move forward beats them on a flatter path: down and to the
	//! front, then back up with the leading edge raised and the hands bent. The body stands more upright
	protected void Flap(GZ_FlockBird bird, float dt)
	{
		GZ_BirdPose pose = bird.m_Pose;
		float pace = WingPace(bird);
		float time = bird.m_fActTime;
		bird.m_bFlaps = bird.m_fAct > SPREAD * pace;
		float still = Math.Sin(time * 2.1 + bird.m_fSeed * 9);
		if (bird.m_bStretch)
		{
			bird.m_fWide = 0.92 + 0.04 * still;
			pose.m_fStroke = 30 * Smooth(time / (0.7 * pace)) + 3 * still;
			pose.m_fTwist = 6;
			pose.m_fBent = 0.12;
		}
		else
		{
			bird.m_fWide = 1;
			Beats(bird, (time - UNSHUT - SPREAD * pace * 0.5) * FlapRate(bird), 42, 12);
		}
		pose.m_fTailFan = 11 * pose.m_fSpread;
	}

	//------------------------------------------------------------------------------------------------
	//! \param beats number of beats since the start, below 0 the wings are raised for the first one
	//! \param wide  degrees up and down
	//! \param middle degrees above level
	protected void Beats(GZ_FlockBird bird, float beats, float wide, float middle)
	{
		GZ_BirdPose pose = bird.m_Pose;
		beats = Math.Max(beats, 0);
		// down takes a little longer than up
		float part = beats - Math.Floor(beats);
		if (part < 0.55)
			part = part / 0.55 * 0.5;
		else
			part = 0.5 + (part - 0.55) / 0.45 * 0.5;
		float back = Math.Max(-Math.Sin(part * Math.PI2), 0);
		pose.m_fStroke = middle + wide * Math.Cos(part * Math.PI2);
		pose.m_fTwist = 14 + 38 * back;
		pose.m_fBent = back;

		int count = Math.Floor(beats);
		if (count == bird.m_iBeats || bird.m_fSpreads < 0.6)
			return;
		bird.m_iBeats = count;
		float reach = 0.6 * m_fWingsReach;
		if (m_sWings.IsEmpty() || m_fClock < m_fNextBeat || vector.DistanceSq(bird.m_vPos, m_vCamera) > reach * reach)
			return;
		m_fNextBeat = m_fClock + BEAT_GAP;
		PlayAt(m_sWings, bird.m_vPos, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true if it does that now
	protected bool ChooseFlap(GZ_FlockBird bird, GZ_EBirdAct before)
	{
		float chance = FLAP_CHANCE;
		if (before == GZ_EBirdAct.PREEN)
			chance = 0.25;
		else if (before == GZ_EBirdAct.BATHE)
			chance = 0.6;
		if (bird.m_fTime < 3 || bird.m_fTimer >= 0 || bird.m_ePerch == GZ_EBirdPerch.NEST || m_Rnd.RandFloat01() > chance || !WingsOf(bird) || !HasWingRoom(bird, 0.75))
			return false;

		float opens = UNSHUT + SPREAD * WingPace(bird);
		bird.m_eAct = GZ_EBirdAct.FLAP;
		bird.m_bStretch = before != GZ_EBirdAct.BATHE && m_Rnd.RandFloat01() < 0.3;
		if (bird.m_bStretch)
			bird.m_fAct = opens * 2 + m_Rnd.RandFloatXY(1, 2);
		else
			bird.m_fAct = opens * 1.5 + m_Rnd.RandIntInclusive(3, 7) / FlapRate(bird);
		bird.m_iBeats = -1;
		bird.m_fLookWant = 0;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasLandModel(GZ_FlockBird bird)
	{
		if (bird.m_bOther)
			return m_OtherLandResource != null;
		return m_LandResource != null;
	}

	//------------------------------------------------------------------------------------------------
	//! \param form 0 = flying, 1 = standing with open wings, 2 = sitting
	protected VObject ModelOf(bool other, int form)
	{
		Resource source;
		if (form == 0)
		{
			if (other)
				return m_OtherFlyObject;
			return m_FlyObject;
		}
		if (form == 1)
		{
			source = m_LandResource;
			if (other)
				source = m_OtherLandResource;
		}
		else
		{
			source = m_SitResource;
			if (other && m_OtherSitResource)
				source = m_OtherSitResource;
		}
		if (!source)
			return null;
		return source.GetResource().ToVObject();
	}

	//------------------------------------------------------------------------------------------------
	//! The game loads the textures of a model when it is first shown, so a bird changing its model was white for one frame.
	//! Near the camera a tiny copy of the other model waits inside the body of the nearest bird: both are loaded then
	protected void SpareModels()
	{
		if (m_fClock > m_fSpareTime)
		{
			m_fSpareTime = m_fClock + 0.3;
			while (m_aSpare.Count() < 6)
			{
				m_aSpare.Insert(null);
				m_aSpareBirds.Insert(null);
				m_aSpareChest.Insert(-1);
			}
			for (int i = 0; i < 6; i++)
			{
				bool other = i > 2;
				int form = i % 3;
				float best = SPARE_DISTANCE * SPARE_DISTANCE;
				m_aSpareBirds[i] = null;
				foreach (GZ_FlockBird bird : m_aBirds)
				{
					if (bird.m_bOther != other || !bird.m_Entity)
						continue;
					if (form == 0 && !bird.m_bFolded && !bird.m_bOpen || form == 1 && bird.m_bOpen || form == 2 && bird.m_bFolded)
						continue;
					float far = vector.DistanceSq(bird.m_vPos, m_vCamera);
					if (far > best)
						continue;
					best = far;
					m_aSpareBirds[i] = bird;
				}
				if (!m_aSpareBirds[i])
				{
					if (m_aSpare[i])
						SCR_EntityHelper.DeleteEntityAndChildren(m_aSpare[i]);
					m_aSpare[i] = null;
					m_aSpareChest[i] = -1;
					continue;
				}
				VObject model = ModelOf(other, form);
				if (m_aSpare[i] || !model)
					continue;
				EntitySpawnParams params = new EntitySpawnParams();
				params.TransformMode = ETransformMode.WORLD;
				Math3D.MatrixIdentity4(params.Transform);
				params.Transform[3] = m_aSpareBirds[i].m_vPos;
				m_aSpare[i] = GetGame().SpawnEntity(GenericEntity, GetWorld(), params);
				if (m_aSpare[i])
				{
					m_aSpare[i].SetObject(model, "");
					Animation spareAnim = m_aSpare[i].GetAnimation();
					if (spareAnim)
						m_aSpareChest[i] = spareAnim.GetBoneIndex("Chest");
					else
						m_aSpareChest[i] = -1;
				}
			}
		}

		vector mat[4];
		vector body[4];
		vector rest[4];
		vector world[4];
		vector hips;
		foreach (int k, IEntity spare : m_aSpare)
		{
			GZ_FlockBird holder = m_aSpareBirds[k];
			if (!spare || !holder || !holder.m_Entity || !BonePos(holder, "Pelvis", hips))
				continue;
			Animation still = spare.GetAnimation();
			Animation moving = holder.m_Entity.GetAnimation();
			if (!still || !moving)
				continue;
			int bone = m_aSpareChest[k];
			int joint = holder.m_iBoneChest;
			if (!holder.m_bBonesCached)
				joint = moving.GetBoneIndex("Chest");
			if (bone == -1 || joint == -1 || !still.GetBoneMatrix(bone, rest) || !moving.GetBoneMatrix(joint, body))
				continue;

			float part = SPARE_SIZE;
			float span = SPARE_SPAN;
			if (k % 3 == 2)
			{
				part = SPARE_SIT_SIZE;
				span = part;
			}

			// it turns with the breast bone: a roller dives and rolls in its bones, a plate that stayed level came out of its belly
			holder.m_Entity.GetWorldTransform(world);
			for (int a = 0; a < 3; a++)
			{
				mat[a] = (body[0] * rest[0][a] + body[1] * rest[1][a] + body[2] * rest[2][a]).Normalized();
			}
			vector middle = (body[3] + hips) * 0.5 + mat[1] * (vector.Distance(body[3], hips) * SPARE_LIFT);
			mat[0] = mat[0].Multiply3(world) * span;
			mat[1] = mat[1].Multiply3(world) * SPARE_FLAT;
			mat[2] = mat[2].Multiply3(world) * part;
			vector inside = rest[3];
			mat[3] = middle.Multiply4(world) - (mat[0] * inside[0] + mat[1] * inside[1] + mat[2] * inside[2]);
			spare.SetWorldTransform(mat);
			spare.Update();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Where one sees the head: at the corner of the bill
	protected bool HeadPos(GZ_FlockBird bird, out vector pos)
	{
		return BonePos(bird, "Beak", pos) || BonePos(bird, "Head", pos);
	}

	//------------------------------------------------------------------------------------------------
	protected bool HeadAxes(GZ_FlockBird bird, out vector up, out vector ahead)
	{
		up = vector.Zero;
		ahead = vector.Zero;
		if (!bird.m_Entity)
			return false;
		Animation anim = bird.m_Entity.GetAnimation();
		if (!anim)
			return false;
		int bone = bird.m_iBoneHead;
		if (!bird.m_bBonesCached)
			bone = anim.GetBoneIndex("Head");
		vector mat[4];
		if (bone == -1 || !anim.GetBoneMatrix(bone, mat))
			return false;

		// in the world: at the take-off the lean goes over from the bones to the whole bird
		vector world[4];
		bird.m_Entity.GetWorldTransform(world);
		up = mat[1].Multiply3(world).Normalized();
		ahead = mat[2].Multiply3(world).Normalized();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Degrees the head has to nod to point where it did in the last frame, around its own axis
	protected float BillTurn(GZ_FlockBird bird)
	{
		vector up, ahead;
		if (bird.m_vSwapUp == vector.Zero || !HeadAxes(bird, up, ahead))
			return 0;

		return Math.Atan2(vector.Dot(bird.m_vSwapUp, ahead) - vector.Dot(bird.m_vSwapAhead, up), vector.Dot(bird.m_vSwapUp, up) + vector.Dot(bird.m_vSwapAhead, ahead)) * Math.RAD2DEG;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetLegs(GZ_FlockBird bird)
	{
		bird.m_Pose.m_Legs.Forget();
		bird.m_Pose.m_Legs.SetJoints(m_vKnee, m_vHeel, m_fToe);
		bird.m_Pose.m_Legs.m_fAhead = m_fFootAhead;
		bird.m_Pose.m_Legs.m_fWaddle = m_fWaddle;
		bird.m_Pose.m_fHeadBob = m_fHeadBob;
	}

	//------------------------------------------------------------------------------------------------
	protected void Sit(GZ_FlockBird bird, float dt)
	{
		bird.m_vVel = vector.Zero;
		bird.m_vAcc = vector.Zero;
		bird.m_bMoved = false;
		if (bird.m_fTimer < 0 && m_bMaster)
		{
			if (bird.m_Wire && bird.m_Wire.m_bGone)
			{
				bird.m_fTimer = CrouchTime(bird) + m_Rnd.RandFloatXY(0.01, 0.4);
			}
			else if (bird.m_bFeast)
			{
				bird.m_fStay -= dt;
				if (!m_Carcass || bird.m_fStay <= 0)
					bird.m_fTimer = m_Rnd.RandFloatXY(0.01, 4);
			}
			else if (m_bOwnRhythm || m_eStyle == GZ_EBirdStyle.SOAR)
			{
				bird.m_fStay -= dt;
				if (bird.m_fStay <= 0 && m_eStyle != GZ_EBirdStyle.RUNNER)
				{
					bird.m_fTimer = CrouchTime(bird);
					if (Has(GZ_EBirdHabit.SALLY))
						ChooseSally(bird);
				}
			}
			else if (m_bAirborne && m_fPhase > bird.m_fLandWait * 0.3)
			{
				bird.m_fTimer = CrouchTime(bird);
			}
		}

		if (bird.m_fTimer >= 0)
		{
			bird.m_fTimer -= dt;
			if (bird.m_fTimer <= 0)
			{
				TakeOff(bird);
				return;
			}
		}

		// the toes lie against the cable: the bigger the foot, the further they reach around
		if (bird.m_ePerch == GZ_EBirdPerch.WIRE)
			bird.m_Pose.m_fGrip = Math.Asin(Math.Min(TOE_AHEAD * bird.m_fScale / WIRE_RADIUS, 0.85)) * Math.RAD2DEG;

		// on wires and poles the bird turns until it sits across
		if (vector.Dot(bird.m_vForward, bird.m_vFace) < 0.999)
			bird.m_bMoved = true;

		float visible = POSE_DISTANCE * m_fZoom * Math.Max(bird.m_fScale, 1);
		if (!bird.m_bFeast && WatchedSq(bird.m_vPos) > visible * visible && bird.m_eAct != GZ_EBirdAct.RUN)
			return;

		if (bird.m_fTimer >= 0 && bird.m_fTimer < CrouchTime(bird) && bird.m_bFolded && !IsHopping(bird))
		{
			Crouch(bird, dt);
			return;
		}

		if (bird.m_fTime > 0.8)
			Idle(bird, dt);
	}

	//------------------------------------------------------------------------------------------------
	//! Square of the distance to whoever sees the bird: here the camera, on the server the nearest of all players
	protected float WatchedSq(vector pos)
	{
		vector eye;
		if (m_bMaster)
			return GZ_BirdEyes.NearestSq(pos, eye);
		return vector.DistanceSq(pos, m_vCamera);
	}

	//------------------------------------------------------------------------------------------------
	//! Between the jump and the landing of a small hop
	protected bool IsHopping(GZ_FlockBird bird)
	{
		return bird.m_eAct == GZ_EBirdAct.HOP && bird.m_fHopLength > 0;
	}

	//------------------------------------------------------------------------------------------------
	protected float CrouchTime(GZ_FlockBird bird)
	{
		return CROUCH * Math.Clamp(Math.Sqrt(bird.m_fScale), 0.75, 1.7);
	}

	//------------------------------------------------------------------------------------------------
	//! The last moment on the ground: the head comes to the front, the knees bend and the body tips forward
	protected void Crouch(GZ_FlockBird bird, float dt)
	{
		bird.m_fCrouch = Math.Min(bird.m_fCrouch + dt / CrouchTime(bird), 1);
		float low = Smooth(bird.m_fCrouch);
		if (bird.m_ePerch != GZ_EBirdPerch.WIRE)
			bird.m_Pose.m_Legs.Hop(-1, low * CROUCH_DEEP);
		bird.m_Pose.m_fTip = low * CROUCH_TIP;
		if (bird.m_ePerch == GZ_EBirdPerch.WIRE)
			bird.m_fNose = low * CROUCH_TIP;      // the legs stay as they are on a cable, the whole bird tips
		bird.m_Pose.m_fLean -= bird.m_Pose.m_fLean * Ease(14, dt);
		bird.m_fLeanGo = bird.m_Pose.m_fLean;
		bird.m_fLookWant = 0;
		bird.m_Pose.m_fLook -= bird.m_Pose.m_fLook * Ease(14, dt);
		bird.m_bMoved = true;
	}

	//------------------------------------------------------------------------------------------------
	//! What a sitting bird does: look around, peck, walk, hop
	protected void Idle(GZ_FlockBird bird, float dt)
	{
		GZ_BirdPose pose = bird.m_Pose;
		bird.m_fAct -= dt;
		bird.m_fActTime += dt;
		if (bird.m_fJoin > 0)
			Join(bird, dt);
		if (bird.m_fAct <= 0 && !IsHopping(bird))
			NextAct(bird);

		// at a body: half open wings while it hops aside, raised ones to threaten
		bird.m_fThreat = Math.Max(bird.m_fThreat - dt, 0);
		bool hops = bird.m_bFeast && bird.m_eAct == GZ_EBirdAct.HOP && WingSpan(bird) > 0.8 && HasWingRoom(bird, 0.5);
		if (hops || bird.m_fThreat > 0)
		{
			bird.m_bFlaps = true;
			bird.m_fWide = 0.5;
			pose.m_fStroke = 26 + 9 * Math.Sin(bird.m_fActTime * 11);
			if (!hops)
			{
				bird.m_fWide = 0.66;
				pose.m_fStroke = 38 + 4 * Math.Sin(bird.m_fThreat * 9);
			}
			pose.m_fTwist = 12;
			pose.m_fBent = 0.2;
		}
		else if (bird.m_bFlaps && bird.m_eAct != GZ_EBirdAct.BATHE && bird.m_eAct != GZ_EBirdAct.FLAP)
		{
			bird.m_bFlaps = false;
			pose.m_fUneven = 0;
		}

		// heads turn in jerks, not smoothly
		float look = bird.m_fLookWant;
		if (bird.m_ePerch != GZ_EBirdPerch.WIRE && bird.m_eAct != GZ_EBirdAct.PECK && bird.m_eAct != GZ_EBirdAct.FEED && bird.m_eAct != GZ_EBirdAct.PREEN)
		{
			// a bird that turns looks there first, the body follows
			float round = Math.Atan2(vector.Dot(vector.Up * bird.m_vForward, bird.m_vFace), vector.Dot(bird.m_vForward, bird.m_vFace)) * Math.RAD2DEG;
			if (Math.AbsFloat(round) > 5)
				look = Math.Clamp(round, -72, 72);
		}
		bird.m_fLookGo += (look - bird.m_fLookGo) * Ease(32, dt);
		pose.m_fLook += (bird.m_fLookGo - pose.m_fLook) * Ease(32, dt);
		if (bird.m_eAct != GZ_EBirdAct.WALK && bird.m_eAct != GZ_EBirdAct.RUN)
			pose.Calm(Ease(12, dt));
		vector head = bird.m_vHeadWant;
		if (bird.m_eAct == GZ_EBirdAct.SING && bird.m_fAct > 0.25)
		{
			// the throat works and every tone lifts the bill. Without a curve: any rhythm
			if (bird.m_Beak.IsSpeaking())
				head[0] = head[0] + 9 * bird.m_Beak.GetLoudness() + 2 * Math.Sin(bird.m_fActTime * 41);
			else
				head[0] = head[0] + 4 * Math.Sin(bird.m_fActTime * 41) + 5 * Math.Sin(bird.m_fActTime * 13);
		}
		else if (bird.m_eAct == GZ_EBirdAct.PREEN)
			head = Preen(bird, dt);
		if (bird.m_eAct != GZ_EBirdAct.PREEN && bird.m_eAct != GZ_EBirdAct.BATHE && (bird.m_fFluff > 0 || bird.m_fShake != 0))
		{
			bird.m_fShake = 0;
			bird.m_fFluff = Math.Max(bird.m_fFluff - dt * 2.5, 0);
			bird.m_bMoved = true;
		}
		pose.m_vAir = pose.m_vAir + (head - pose.m_vAir) * Ease(18, dt);
		if (head == vector.Zero && pose.m_vAir.LengthSq() < 0.3)
			pose.m_vAir = vector.Zero;

		bird.m_fTailWait -= dt;
		if (bird.m_fTailWait < -0.35)
		{
			bird.m_fTailWait = m_Rnd.RandFloatXY(2, 9) / Math.Max(m_fTailFlick, 0.1);
			pose.m_fTail = 0;
		}
		else if (bird.m_fTailWait < 0)
		{
			pose.m_fTail = Math.Sin(-bird.m_fTailWait / 0.35 * Math.PI) * 16 * m_fTailFlick;
		}

		float lean = 0;
		float quick = 13;
		switch (bird.m_eAct)
		{
			case GZ_EBirdAct.PECK:
				// a row of fast pecks, small birds faster than big ones, up again when the time is over
				lean = Peck(bird);
				if (bird.m_fActTime > 0.15)
					quick = 45;
				if (bird.m_fAct < 0.25)
				{
					lean = 0;
					quick = 16;
				}
				break;

			case GZ_EBirdAct.WALK:
				Step(bird, dt, m_fWalkSpeed);
				break;

			case GZ_EBirdAct.RUN:
				Step(bird, dt, RUN_SPEED);
				break;

			case GZ_EBirdAct.HOP:
				HopOn(bird, dt);
				break;

			case GZ_EBirdAct.LOOK:
				if (bird.m_bAlert)
					lean = -0.22;
				break;

			case GZ_EBirdAct.SING:
				lean = -0.2;
				if (m_fBeakVoice == 0)
					lean = 0.04 - 0.1 * bird.m_Beak.GetLoudness();     // bill on the breast, the throat swells
				else if (m_fBeakVoice >= 28)
					lean = -0.24 + 0.4 * bird.m_Beak.GetLoudness();    // crows throw themselves into every caw
				quick = 20;
				break;

			case GZ_EBirdAct.PREEN:
				lean = 0.16;
				break;

			case GZ_EBirdAct.BOW:
				lean = 0.2 + 0.17 * Math.Sin(bird.m_fActTime * 6);
				bird.m_vFace = Turned(bird.m_vFace, dt * 2.4);
				bird.m_bMoved = true;
				break;

			case GZ_EBirdAct.BATHE:
				lean = 0.12;
				Bathe(bird, dt);
				break;

			case GZ_EBirdAct.FLAP:
				lean = -0.2;
				if (m_eStyle == GZ_EBirdStyle.SOAR)
					lean = -0.12;
				Flap(bird, dt);
				break;

			case GZ_EBirdAct.FEED:
				m_fTearStep = dt;
				lean = Tear(bird);
				break;
		}
		bird.m_fLeanGo += (lean - bird.m_fLeanGo) * Ease(quick * 2, dt);
		pose.m_fLean += (bird.m_fLeanGo - pose.m_fLean) * Ease(quick * 2, dt);
		if (lean == 0 && Math.AbsFloat(pose.m_fLean) < 0.01 && Math.AbsFloat(bird.m_fLeanGo) < 0.01)
			pose.m_fLean = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return how far the head is down: it shoots to the ground, touches it for a moment and comes half up again
	protected float Peck(GZ_FlockBird bird)
	{
		float beat = bird.m_fActTime * 2.4 / Math.Sqrt(Math.Max(bird.m_fScale, 0.2));
		float number = Math.Floor(beat);
		beat -= number;
		// no peck is like the other, and now and then it only looks at what lies there
		float luck = Math.Sin(number * 12.9 + bird.m_fSeed * 78);
		if (luck > 0.8)
			return 0.6;

		float up = 0.56 + 0.12 * luck;
		float strike = Smooth(beat / 0.24) * (1 - Smooth((beat - 0.36) / 0.3));
		return up + (1 - up) * strike;
	}

	//------------------------------------------------------------------------------------------------
	//! The bill opens on the way down, closes on the grain and works a little when the head is up again
	protected float PeckBeak(GZ_FlockBird bird)
	{
		float beat = bird.m_fActTime * 2.4 / Math.Sqrt(Math.Max(bird.m_fScale, 0.2));
		beat -= Math.Floor(beat);
		float open = 15 * Smooth(beat / 0.14) * (1 - Smooth((beat - 0.26) / 0.08));
		if (beat > 0.55)
			open = 6 * Math.AbsFloat(Math.Sin(bird.m_fActTime * 31)) * (1 - beat);
		return open;
	}

	//------------------------------------------------------------------------------------------------
	//! Open on the way in, closed on the meat while it pulls, open again when something has come off. The times are those of Tear
	protected float TearBeak(GZ_FlockBird bird)
	{
		float part = (bird.m_fActTime + bird.m_fSeed) * 0.75;
		part -= Math.Floor(part);
		if (part < 0.4)
			return 13 + 9 * Math.Sin(bird.m_fActTime * 19);
		if (part < 0.85)
			return 4;
		return 20 * Math.Sin((part - 0.85) / 0.15 * Math.PI);
	}

	//------------------------------------------------------------------------------------------------
	protected void EndBath(GZ_FlockBird bird)
	{
		bird.m_fFluff = 0;
		bird.m_bFlaps = false;
		bird.m_fThreat = 0;
		bird.m_Pose.m_vArm = vector.Zero;
		bird.m_Pose.m_vHand = vector.Zero;
		bird.m_Pose.m_fUneven = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void NextAct(GZ_FlockBird bird)
	{
		ChooseAct(bird);
		SendAct(bird);
	}

	//------------------------------------------------------------------------------------------------
	protected void ChooseAct(GZ_FlockBird bird)
	{
		GZ_EBirdAct before = bird.m_eAct;
		bird.m_fActTime = 0;
		bird.m_eAct = GZ_EBirdAct.STAND;
		bird.m_fAct = m_Rnd.RandFloatXY(0.4, 1.6);
		bird.m_bAlert = false;
		bird.m_vHeadWant = vector.Zero;
		if (bird.m_fSink > 0)
		{
			EndBath(bird);
			bird.m_fSink = 0;
			bird.m_vSeatUp = vector.Up;
			bird.m_bMoved = true;
		}
		if ((!bird.m_bFeast || bird.m_iPart < 0) && ChooseFlap(bird, before))
			return;
		if (bird.m_bFeast)
		{
			if (m_bMaster)
			{
				NextFeastAct(bird);
				return;
			}
			// until the server says what comes next it looks around
			bird.m_eAct = GZ_EBirdAct.LOOK;
			bird.m_fAct = m_Rnd.RandFloatXY(0.6, 2.4);
			bird.m_fLookWant = m_Rnd.RandFloatXY(-55, 55);
			return;
		}

		// down for a moment only: straight to the food
		if (bird.m_eStunt == GZ_EBirdStunt.STOOP || bird.m_eStunt == GZ_EBirdStunt.SALLY)
		{
			if (bird.m_fTime > 0.9 && m_Rnd.RandFloat01() < 0.75)
			{
				bird.m_eAct = GZ_EBirdAct.PECK;
				bird.m_fAct = m_Rnd.RandFloatXY(0.8, 2.2);
				bird.m_fLookWant = 0;
				return;
			}
		}
		else if (m_bMaster && bird.m_ePerch == GZ_EBirdPerch.GROUND && bird.m_fTime > 2.4 && ChooseHabit(bird))
		{
			return;
		}

		bool walker = m_eGait == GZ_EBirdGait.WALK || m_eGait == GZ_EBirdGait.WALK_AND_HOP;
		bool hopper = m_eGait == GZ_EBirdGait.HOP || m_eGait == GZ_EBirdGait.WALK_AND_HOP;
		float dice = m_Rnd.RandFloat01();
		if (bird.m_ePerch == GZ_EBirdPerch.GROUND && bird.m_fTime > 2.4)
		{
			if (dice < m_fPeck)
			{
				bird.m_eAct = GZ_EBirdAct.PECK;
				bird.m_fAct = m_Rnd.RandFloatXY(0.8, 2.2);
				bird.m_fLookWant = 0;
				return;
			}

			// steps come from the server: they decide where the bird is
			if (m_bMaster && dice < m_fPeck + (1.0 - m_fPeck) * 0.65 && m_eGait != GZ_EBirdGait.STAND && m_fGroundRoam > 0)
			{
				bird.m_fLookWant = 0;
				NewCourse(bird);
				if (hopper && (!walker || m_Rnd.RandFloat01() < 0.45))
				{
					bird.m_eAct = GZ_EBirdAct.HOP;
					bird.m_fAct = m_Rnd.RandFloatXY(0.3, 1.8);
					bird.m_fHopLength = -1;
				}
				else
				{
					bird.m_eAct = GZ_EBirdAct.WALK;
					bird.m_fAct = m_Rnd.RandFloatXY(0.8, 3.5);
				}
				return;
			}
		}

		// combs its feathers: the head far back over a shoulder
		if (bird.m_fTime > 5 && m_Rnd.RandFloat01() < 0.07)
		{
			bird.m_eAct = GZ_EBirdAct.PREEN;
			bird.m_fAct = m_Rnd.RandFloatXY(3, 8);
			bird.m_fStroke = 0;
			bird.m_fLookWant = 88;
			if (m_Rnd.RandFloat01() < 0.5)
				bird.m_fLookWant = -88;
			bird.m_vHeadWant = "-30 0 0";
			return;
		}

		bird.m_eAct = GZ_EBirdAct.LOOK;
		bird.m_fAct = m_Rnd.RandFloatXY(0.25, 1.7);
		bird.m_fLookWant = m_Rnd.RandFloatXY(-66, 66);
		if (m_Rnd.RandFloat01() < 0.25)
			bird.m_fLookWant = 0;
		// up to the sky or down below, and with one eye when it wants to see something well
		bird.m_vHeadWant = Vector(m_Rnd.RandFloatXY(-20, 14), 0, 0);
		if (m_Rnd.RandFloat01() < 0.35)
			bird.m_vHeadWant[1] = m_Rnd.RandFloatXY(-26, 26);
	}

	//------------------------------------------------------------------------------------------------
	//! Combs its feathers: takes one after the other, on the shoulder, the breast or below the wing, and draws each through the bill. Shakes itself at the end
	protected vector Preen(GZ_FlockBird bird, float dt)
	{
		float time = bird.m_fActTime;
		bird.m_bMoved = true;
		if (bird.m_fAct < ROUSE)
		{
			float hard = Smooth(bird.m_fAct / 0.25) * Smooth((ROUSE - bird.m_fAct) / 0.3);
			bird.m_fLookWant = 0;
			bird.m_fFluff += (hard - bird.m_fFluff) * Ease(12, dt);
			bird.m_fShake = 0.15 * hard * Math.Sin(time * 52);
			bird.m_Pose.m_fTailTwist = 10 * hard * Math.Sin(time * 52 - 1);
			return Vector(4, 16 * hard * Math.Sin(time * 47), 0);
		}

		bird.m_fShake = 0;
		bird.m_fFluff += (0.35 - bird.m_fFluff) * Ease(2, dt);
		bird.m_fStroke -= dt;
		if (bird.m_fStroke <= 0)
		{
			bird.m_fStroke = m_Rnd.RandFloatXY(0.45, 1.3);
			bird.m_fStrokeTime = bird.m_fStroke;
			float side = 1;
			if (bird.m_fLookWant < 0)
				side = -1;
			if (time > 1.5 && m_Rnd.RandFloat01() < 0.12)
				side = -side;
			bird.m_fLookWant = side * m_Rnd.RandFloatXY(58, 96);
			bird.m_vHeadWant = Vector(m_Rnd.RandFloatXY(-44, -14), m_Rnd.RandFloatXY(-22, 22), 0);
		}
		// in quickly, a few nibbles, then out along the feather
		float part = 1 - bird.m_fStroke / bird.m_fStrokeTime;
		vector head = bird.m_vHeadWant;
		head[0] = head[0] - 6 + 20 * Smooth((part - 0.35) / 0.65) + 3 * Math.Sin(time * 46);
		head[2] = 5 * Math.Sin(time * 23) * (1 - part);
		return head;
	}

	//------------------------------------------------------------------------------------------------
	//! Raises the head and sings for a moment
	protected void Sing(GZ_FlockBird bird)
	{
		bird.m_eAct = GZ_EBirdAct.SING;
		bird.m_fActTime = 0;
		bird.m_fAct = m_Rnd.RandFloatXY(1.2, 2.6);
		bird.m_fLookWant = m_Rnd.RandFloatXY(-25, 25);
		bird.m_vHeadWant = "7 0 0";
	}

	//------------------------------------------------------------------------------------------------
	//! Direction for the next steps: roughly ahead, or back to where it came down
	protected void NewCourse(GZ_FlockBird bird)
	{
		vector ahead = bird.m_vForward;
		ahead[1] = 0;
		vector anchor = bird.m_vFeed;
		// Ground runners (e.g. Chukar) gravitate back toward their assigned home nest scrape
		if (m_eStyle == GZ_EBirdStyle.RUNNER && m_Nests && m_Nests.Count() > 0 && m_fNestReturnShare > 0)
		{
			if (!bird.m_HomeNest)
			{
				int idx = m_aBirds.Find(bird);
				if (idx < 0)
					idx = 0;
				bird.m_HomeNest = m_Nests.GetSpot(idx % m_Nests.Count());
			}
			if (bird.m_HomeNest && m_Rnd.RandFloat01() < m_fNestReturnShare)
				anchor = bird.m_HomeNest.m_vPos;
		}
		vector home = anchor - bird.m_vPos;
		home[1] = 0;
		if (home.Length() > m_fGroundRoam)
			ahead = home;
		ahead.Normalize();
		float turn = m_Rnd.RandFloatXY(-1.2, 1.2);
		float c = Math.Cos(turn);
		float sn = Math.Sin(turn);
		bird.m_vFace = Vector(ahead[0] * c - ahead[2] * sn, 0, ahead[0] * sn + ahead[2] * c);
	}

	//------------------------------------------------------------------------------------------------
	//! Height for the feet at a place next to the bird. False when it goes up or down too far there, or somebody else stands there
	protected bool Foot(GZ_FlockBird bird, vector to, float least, out vector pos)
	{
		pos = to;
		if (bird.m_bTerrain)
		{
			pos[1] = GroundAt(to[0], to[2]);
		}
		else if (!TraceDown(to + vector.Up * 0.4, 0.8, pos))
		{
			return false;
		}
		// from a stone it jumps down when there is no other way
		float deepest = 0.25;
		if (bird.m_iBlocked == 2)
			deepest = 0.8;
		if (pos[1] - bird.m_vSpot[1] > 0.25 || bird.m_vSpot[1] - pos[1] > deepest)
			return false;

		foreach (GZ_FlockBird other : m_aBirds)
		{
			if (other == bird || other.m_eState == GZ_EBirdState.FLY)
				continue;

			float gap = vector.DistanceSq(other.m_vSpot, pos);
			if (gap < least * least && gap < vector.DistanceSq(other.m_vSpot, bird.m_vPos))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Wants to walk somewhere else than ahead, and has not started yet
	protected bool TurnsFirst(GZ_FlockBird bird)
	{
		if (bird.m_eAct != GZ_EBirdAct.WALK || bird.m_fGo > 0 || bird.m_fTime < 1.1)
			return false;
		return bird.m_fTurn >= 0 || vector.Dot(bird.m_vForward, bird.m_vFace) < 0.88;
	}

	//------------------------------------------------------------------------------------------------
	protected void Step(GZ_FlockBird bird, float dt, float speed)
	{
		// looks and turns into the new direction before it walks off
		if (TurnsFirst(bird))
		{
			bird.m_fAct += dt;
			bird.m_bMoved = true;
			return;
		}

		// starts and stops within a step
		bird.m_fGo = Math.Min(bird.m_fGo + dt * 4.5, 1);
		speed *= Math.Min(bird.m_fGo, 0.25 + 3.5 * Math.Max(bird.m_fAct, 0));
		vector ahead = bird.m_vForward;
		ahead[1] = 0;
		ahead.Normalize();
		if (bird.m_eAct == GZ_EBirdAct.WALK)
			speed *= Math.Clamp(0.3 + vector.Dot(ahead, bird.m_vFace), 0.35, 1);
		vector pos;
		float least = m_fPerchGap * 0.8;
		if (bird.m_bFeast)
			least = m_fReach * bird.m_fScale;		// side by side, PushesInto looks at the whole body
		if (!Foot(bird, bird.m_vPos + ahead * (speed * dt), least, pos) || bird.m_bFeast && m_bMaster && PushesInto(bird, pos))
		{
			bird.m_fAct = 0;
			bird.m_iBlocked++;
			bird.m_vFace = -bird.m_vFace;
			if (bird.m_bFeast)
			{
				// somebody in the way: waits a moment, then walks around
				bird.m_vFace = bird.m_vForward;
				bird.m_vFace[1] = 0;
				bird.m_vFace.Normalize();
				bird.m_iPart = -1;
				bird.m_fDetour = 1.1;
				if (m_Rnd.RandFloat01() < 0.5)
					bird.m_fDetour = -1.1;
			}
			return;
		}
		bird.m_vPos = pos;
		bird.m_vSpot = pos;
		bird.m_bMoved = true;
		if (bird.m_fGo >= 1)
			bird.m_iBlocked = 0;
		bird.m_Pose.m_Legs.m_fSpeed = speed;
	}

	//------------------------------------------------------------------------------------------------
	//! Hops: short jumps with both legs and a tiny rest between them
	protected void HopOn(GZ_FlockBird bird, float dt)
	{
		float air = 0.17 + 0.05 * bird.m_fScale;
		if (bird.m_fHopLength < 0)
		{
			// rest, then the next jump
			// the knees give way, then they push
			float rest = Math.Clamp((bird.m_fActTime + HOP_REST) / (HOP_REST * 2), 0, 1);
			bird.m_Pose.m_Legs.Hop(-1, 0.04 + 0.1 * Math.Sin(Math.PI * rest));
			bird.m_bMoved = true;
			if (bird.m_fActTime < HOP_REST)
				return;

			vector ahead = bird.m_vForward;
			ahead[1] = 0;
			ahead.Normalize();
			vector pos;
			float wide = m_Rnd.RandFloatXY(0.1, 0.19) * bird.m_fScale;
			float least = m_fPerchGap * 0.8;
			if (bird.m_bFeast)
				least = m_fReach * bird.m_fScale;
			if (!Foot(bird, bird.m_vPos + ahead * wide, least, pos) || bird.m_bFeast && m_bMaster && PushesInto(bird, pos))
			{
				bird.m_fAct = 0;
				bird.m_iBlocked++;
				return;
			}
			bird.m_iBlocked = 0;
			bird.m_vHopFrom = bird.m_vPos;
			bird.m_vHopTo = pos;
			bird.m_vSpot = pos;
			bird.m_fHopLength = wide;
			bird.m_fActTime = 0;
		}

		float part = Math.Min(bird.m_fActTime / air, 1);
		vector now = vector.Lerp(bird.m_vHopFrom, bird.m_vHopTo, part);
		now[1] = now[1] + bird.m_fHopLength * 1.5 * part * (1 - part);
		bird.m_vPos = now;
		bird.m_bMoved = true;
		bird.m_Pose.m_Legs.Hop(part, 0);
		if (part < 1)
		{
			bird.m_fAct = Math.Max(bird.m_fAct, 0.02); // never stops in the air
			return;
		}
		bird.m_vPos = bird.m_vHopTo;
		bird.m_fHopLength = -1;
		bird.m_fActTime = -m_Rnd.RandFloatXY(0.6, 1) * HOP_REST;
	}

	//------------------------------------------------------------------------------------------------
	//! Partridges run before they fly
	protected void RunFrom(vector pos, float radius)
	{
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_eState != GZ_EBirdState.GROUND || bird.m_fTime < 2.4 || bird.m_ePerch != GZ_EBirdPerch.GROUND || vector.Distance(bird.m_vPos, pos) > radius)
				continue;

			vector away = bird.m_vPos - pos;
			away[1] = 0;
			away.Normalize();
			away = away + bird.m_vForward * 0.4;
			away[1] = 0;
			away.Normalize();
			bird.m_vFace = away;
			bird.m_Pose.m_fLean = 0;
			bird.m_eAct = GZ_EBirdAct.RUN;
			bird.m_fAct = m_Rnd.RandFloatXY(0.9, 1.8);
			bird.m_vFeed = bird.m_vPos;
			SendAct(bird);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! In the air they call, on a seat they sing
	protected string VoiceOf(GZ_FlockBird bird)
	{
		if (m_sSong != string.Empty && bird.m_eState == GZ_EBirdState.GROUND)
			return m_sSong;
		return m_sCall;
	}

	//------------------------------------------------------------------------------------------------
	//! Noise of the crowd at the body
	protected void FeastNoise(GZ_FlockBird bird)
	{
		if (m_sFeast == string.Empty || m_fClock < m_fFeastNoise)
			return;

		m_fFeastNoise = m_fClock + m_Rnd.RandFloatXY(4, 9);
		PlayAt(m_sFeast, bird.m_vPos, false);
		if (!bird.m_Beak.IsSpeaking())
			bird.m_Beak.Gape(20, 0.7);
	}

	//------------------------------------------------------------------------------------------------
	//! One voice of the group now and then
	protected void Call(float dt)
	{
		m_fCallWait -= dt;
		if (m_fCallWait > 0 || m_aBirds.IsEmpty())
			return;

		m_fCallWait = m_fCallPause * m_Rnd.RandFloatXY(0.3, 1.7);
		GZ_FlockBird bird = m_aBirds[m_Rnd.RandInt(0, m_aBirds.Count())];

		bool sings = false;
		// rather one that sits: on a wire they sing, and another one often answers
		m_aScratchBirds.Clear();
		foreach (GZ_FlockBird other : m_aBirds)
		{
			if (other.m_eState == GZ_EBirdState.GROUND && other.m_fTime > 2.4 && !other.m_bFeast && !other.m_bAlert && (other.m_eAct == GZ_EBirdAct.STAND || other.m_eAct == GZ_EBirdAct.LOOK))
				m_aScratchBirds.Insert(other);
		}
		if (!m_aScratchBirds.IsEmpty() && m_Rnd.RandFloat01() < 0.8)
		{
			bird = m_aScratchBirds[m_Rnd.RandInt(0, m_aScratchBirds.Count())];
			Sing(bird);
			sings = true;
			if (bird.m_ePerch != GZ_EBirdPerch.GROUND)
			{
				m_fCallWait *= 0.5;
				if (m_aScratchBirds.Count() > 1 && m_Rnd.RandFloat01() < 0.45)
					m_fCallWait = m_Rnd.RandFloatXY(0.8, 2.6);
			}
		}
		float length = Say(bird, VoiceOf(bird), bird.m_vPos, bird.m_eState == GZ_EBirdState.FLY);
		if (bird.m_eAct == GZ_EBirdAct.SING && length > 0)
			bird.m_fAct = length + 0.4;
		if (Tells())
			Rpc(RpcDo_Call, bird.m_iId, m_iSaid, sings);
	}

	//------------------------------------------------------------------------------------------------
	//! One bird calls: any of the recordings of this voice, and its bill moves with it
	//! \param line  a certain recording, -1 = any
	//! \return length of the recording (s), 0 = unknown
	protected float Say(GZ_FlockBird bird, string voice, vector pos, bool flying, int line = -1)
	{
		m_iSaid = -1;
		if (voice == string.Empty)
			return 0;

		m_aScratchInts.Clear();
		if (m_aVoices)
		{
			foreach (int i, string recording : m_aVoices)
			{
				if (recording.StartsWith(voice + "_"))
					m_aScratchInts.Insert(i);
			}
		}
		if (m_aScratchInts.IsEmpty())
		{
			PlayAt(voice, pos, flying);
			return 0;
		}

		m_iSaid = m_aScratchInts[m_Rnd.RandInt(0, m_aScratchInts.Count())];
		if (line >= 0 && line < m_aVoices.Count())
			m_iSaid = line;
		string chosen = m_aVoices[m_iSaid];
		int colon = chosen.IndexOf(":");
		PlayAt(chosen.Substring(0, colon), pos, flying);
		return bird.m_Beak.Speak(chosen.Substring(colon + 1, chosen.Length() - colon - 1), m_fBeakVoice);
	}

	//------------------------------------------------------------------------------------------------
	//! What the bill does besides calling: takes food, swallows, nibbles at feathers, feeds the young, snaps at insects
	protected float BeakFor(GZ_FlockBird bird)
	{
		if (bird.m_eState == GZ_EBirdState.GROUND)
		{
			switch (bird.m_eAct)
			{
				case GZ_EBirdAct.PECK:
					return PeckBeak(bird);

				case GZ_EBirdAct.FEED:
					return TearBeak(bird);

				case GZ_EBirdAct.PREEN:
					// nibbles along the feather
					if (bird.m_fAct < ROUSE)
						return 0;
					return 6 + 5 * Math.Sin(bird.m_fActTime * 46);

				case GZ_EBirdAct.LOOK:
					// swallows what it has torn off
					if (bird.m_bFeast && bird.m_iPart >= 0 && bird.m_fActTime < 1.3)
						return 16 * Math.Max(0, Math.Sin(bird.m_fActTime * 11)) * (1 - bird.m_fActTime / 1.3);
					break;
			}
		}
		else if (bird.m_eStunt == GZ_EBirdStunt.NEST && bird.m_fStunt > 0.85)
		{
			return 24 * Math.Max(0, Math.Sin(bird.m_fStunt * 7.5));
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeOff(GZ_FlockBird bird)
	{
		bird.m_fTimer = -1;
		bird.m_fTime = 0;
		bird.m_eState = GZ_EBirdState.TAKEOFF;
		bird.m_fClimbNow = bird.m_fClimb;
		bird.m_fDown = m_fTouchdown;
		bird.m_vSeatUp = vector.Up;
		EndBath(bird);
		// it comes up out of the crouch while it opens the wings
		if (bird.m_fCrouch > 0 && bird.m_ePerch != GZ_EBirdPerch.WIRE)
			bird.m_fSink = (0.6 * bird.m_Pose.m_Legs.GetDrop(Smooth(bird.m_fCrouch) * CROUCH_DEEP) - bird.m_Pose.m_Legs.GetRise()) * bird.m_fScale;
		bird.m_fNose = Smooth(bird.m_fCrouch) * CROUCH_TIP;
		bird.m_fHopLength = 0;
		bird.m_fLegTime = 0;
		bird.m_fCrouch = 0;
		bird.m_bAlert = false;
		bird.m_fShake = 0;
		bird.m_fFluff = 0;
		bool fled = bird.m_vFlee.LengthSq() >= 1;
		bool fed = bird.m_bFeast && !fled;
		bool caught = bird.m_eStunt == GZ_EBirdStunt.STOOP;
		if (fled || (bird.m_eStunt != GZ_EBirdStunt.SALLY && bird.m_eStunt != GZ_EBirdStunt.BACK && bird.m_eStunt != GZ_EBirdStunt.MOB && bird.m_eStunt != GZ_EBirdStunt.MOB_PERSON))
		{
			bird.m_eStunt = GZ_EBirdStunt.NONE;
			bird.m_Target = null;
		}
		if (bird.m_eStunt == GZ_EBirdStunt.SALLY && bird.m_ePerch == GZ_EBirdPerch.GROUND)
			bird.m_eStunt = GZ_EBirdStunt.BACK;
		if (!m_bMaster)
			bird.m_eStunt = bird.m_eOrderStunt;
		bird.m_fStunt = 0;
		bird.m_iTurns = 0;
		bird.m_bFeast = false;
		bird.m_iPart = -1;
		if (fed)
			bird.m_fFull = m_fClock + m_Rnd.RandFloatXY(120, 360);

		vector heading = bird.m_vFlee;
		if (heading.LengthSq() < 1)
			heading = GoalAt(m_fClock) - bird.m_vPos;
		if (bird.m_eStunt == GZ_EBirdStunt.SALLY)
			heading = bird.m_vFace;
		heading[1] = 0;
		heading.Normalize();
		float turn = m_Rnd.RandFloatXY(-0.6, 0.6);
		float c = Math.Cos(turn);
		float s = Math.Sin(turn);
		bird.m_vLaunch = Vector(heading[0] * c - heading[2] * s, 0, heading[0] * s + heading[2] * c);
		if (bird.m_vLaunch.LengthSq() < 0.5)
			bird.m_vLaunch = bird.m_vForward;
		if (!m_bMaster && bird.m_vOrderLaunch.LengthSq() > 0.5)
			bird.m_vLaunch = bird.m_vOrderLaunch;
		// a wall-nest bird launches out of the wall, away from the house: a heading that
		// only partly points out of it skims along the wall and into the eave, so the
		// launch has to keep the wall clearly behind it, not merely avoid pointing into it
		bird.m_bWallLaunch = bird.m_ePerch == GZ_EBirdPerch.NEST && bird.m_vFace.LengthSq() > 0.5;
		if (bird.m_bWallLaunch && vector.Dot(bird.m_vLaunch, bird.m_vFace) < 0.55)
		{
			bird.m_vLaunch = bird.m_vFace;
			bird.m_vLaunch[1] = 0;
			bird.m_vLaunch.Normalize();
		}
		bird.m_bGlide = false;
		bird.m_fGlide = 0;
		bird.m_ePerch = GZ_EBirdPerch.GROUND;
		bird.m_Wire = null;
		// the way out of the building, taken from the bird's own nest before the nest is
		// forgotten: a flock whose barn list does not carry the building (a rebuild after
		// a retune, a scan that has not come back to it) would otherwise let the takeoff
		// climb straight into the roof
		bird.m_bLeaveDoor = bird.m_Nest && bird.m_Nest.m_bInterior && bird.m_Nest.m_vDoor.LengthSq() > 0.01;
		if (bird.m_bLeaveDoor)
		{
			bird.m_vLeaveDoor = bird.m_Nest.m_vDoor;
			bird.m_vLeaveDoorIn = bird.m_Nest.m_vDoorIn;
		}
		else if (bird.m_Nest && bird.m_Nest.m_bInterior && m_bLog)
			Print(string.Format("[GZ_BirdFlock] bird %1 leaves a nest inside, but the way out is not known", bird.m_iId), LogLevel.NORMAL);
		if (bird.m_Nest)
		{
			bird.m_Nest.m_bBusy = false;
			bird.m_Nest = null;
		}
		bird.m_eAct = GZ_EBirdAct.STAND;
		bird.m_fAct = 0;
		bird.m_fLookWant = 0;
		bird.m_Pose.Release();
		bird.m_Pose.m_Legs.Reset(bird.m_Entity);
		bird.m_fAir = m_fAirTime * m_Rnd.RandFloatXY(0.15, 1.3);
		bird.m_iHovers = m_Rnd.RandIntInclusive(2, 5);
		bird.m_fHover = -1;
		if (caught && m_Rnd.RandFloat01() < 0.6)
		{
			// takes the mouse to a pole
			bird.m_iHovers = 0;
			bird.m_fAir = 0;
		}
		if (m_bMaster && !fled)
			PlanFlight(bird, fed);
		else if (!m_bMaster)
			FlyAsOrdered(bird);
		AnimTakeOff(bird);
		SendUp(bird);
		if (m_bOwnRhythm && bird.m_vFlee.LengthSq() < 1)
		{
			if (!m_bMaster)
				return;

			// the company sometimes follows after a while
			foreach (GZ_FlockBird mate : m_aBirds)
			{
				if (mate.m_eState == GZ_EBirdState.GROUND && mate.m_fTimer < 0 && mate.m_fTime > 6 && vector.DistanceSq(mate.m_vPos, bird.m_vPos) < 200 && m_Rnd.RandFloat01() < 0.45)
					mate.m_fTimer = m_Rnd.RandFloatXY(0.4, 3);
			}
			return;
		}

		// the alarm jumps to birds sitting close by
		foreach (GZ_FlockBird other : m_aBirds)
		{
			if (!m_bMaster || other.m_eState != GZ_EBirdState.GROUND || other.m_fTimer >= 0)
				continue;

			if (vector.DistanceSq(other.m_vPos, bird.m_vPos) < 12.25 && m_Rnd.RandFloat01() < 0.9)
			{
				other.m_fTimer = m_Rnd.RandFloatXY(0.08, 0.5);
				if (other.m_vFlee.LengthSq() < 1)
					other.m_vFlee = bird.m_vFlee;
			}
		}

		if (!m_bOwnRhythm && m_eStyle != GZ_EBirdStyle.RUNNER && m_fNoLanding < m_fClock + 12)
			m_fNoLanding = m_fClock + 12;

		bool startled = fled || (m_fClock - m_fLastFright < 3.5);
		float takeOffReach = m_fWingsReach;
		if (IsLargeWings())
			takeOffReach = Math.Max(m_fWingsReach + 4.0, 36.0);
		else if (m_eStyle == GZ_EBirdStyle.RUNNER && startled)
			takeOffReach = Math.Max(m_fWingsReach, 15.0);
		else if (!startled)
			takeOffReach = Math.Min(m_fWingsReach, 9.0);
		if (takeOffReach > 0 && m_fClock - m_fLastTakeOffSound > 4 && vector.DistanceSq(bird.m_vPos, m_vCamera) <= takeOffReach * takeOffReach)
		{
			m_fLastTakeOffSound = m_fClock;
			PlayAt("SOUND_FLOCK_TAKEOFF", bird.m_vPos, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Climb(GZ_FlockBird bird, float dt)
	{
		if (bird.m_fTime > 0.12)
		{
			// away in a curve: the way leads the body by a quarter turn at most, no bird starts backwards
			vector away = bird.m_vLaunch;
			vector nose = bird.m_vForward;
			nose[1] = 0;
			if (nose.LengthSq() > 0.01)
			{
				nose.Normalize();
				float round = Math.Atan2(vector.Dot(vector.Up * nose, away), vector.Dot(nose, away));
				if (Math.AbsFloat(round) > LAUNCH_TURN)
					away = Turned(nose, Math.Clamp(round, -LAUNCH_TURN, LAUNCH_TURN));
			}
			vector target = away * 7 + vector.Up * 4.2;
			if (bird.m_eStunt == GZ_EBirdStunt.SALLY)
				target = away * 7 + vector.Up * 0.3;
			else if (bird.m_eStunt == GZ_EBirdStunt.DISPLAY)
				target = away * 5 + vector.Up * 6.5;
			else if (bird.m_bWallLaunch)
				// a wall-eave nest sits right under the roof: rising steeply rams the eave,
				// so the bird flies out from the wall first and rises gently, the goal can
				// pull it up once the house is behind it
				target = away * 7 + vector.Up * 1.6;
			// a bird that starts inside a building leaves through its opening, not through
			// the roof: the flock's barn list names the door, and a bird whose flock has
			// not scanned the building carries the door of its own nest
			vector door;
			vector inward;
			bool hasDoor = m_Nests && m_Nests.DoorOut(bird.m_vPos, door, inward);
			if (!hasDoor && bird.m_bLeaveDoor && vector.Dot(bird.m_vPos - bird.m_vLeaveDoor, bird.m_vLeaveDoorIn) >= 0)
			{
				door = bird.m_vLeaveDoor;
				inward = bird.m_vLeaveDoorIn;
				hasDoor = true;
			}
			if (hasDoor)
			{
				vector toDoor = door - bird.m_vPos;
				toDoor[1] = toDoor[1] + 0.6;
				float farDoor = toDoor.NormalizeSize();
				target = toDoor * Math.Min(4.5 + farDoor * 0.5, bird.m_fCruise);
			}
			bird.m_vAcc = (target - bird.m_vVel) * 2.2;
			bird.m_vVel = bird.m_vVel + (target - bird.m_vVel) * Ease(2.2, dt);
		}

		if (bird.m_fAvoid > 0)
		{
			bird.m_fAvoid -= dt;
			if (bird.m_fAvoid <= 0)
			{
				bird.m_fAvoid = 0;
				bird.m_vAvoid = vector.Zero;
			}
			bird.m_vVel = bird.m_vVel + bird.m_vAvoid * dt;
		}

		bird.m_vPos = bird.m_vPos + bird.m_vVel * dt;
		if (bird.m_fTime > bird.m_fClimbNow)
		{
			bird.m_eState = GZ_EBirdState.FLY;
			bird.m_fGround = GroundAt(bird.m_vPos[0], bird.m_vPos[2]);     // the last one is from another place
			if (bird.m_eStunt == GZ_EBirdStunt.SALLY || bird.m_eStunt == GZ_EBirdStunt.BACK)
				bird.m_eState = GZ_EBirdState.LAND;     // the place is chosen already
			bird.m_fTime = 0;
			AnimFly(bird);
			if (bird.m_eState == GZ_EBirdState.LAND)
				SendBird(bird, GZ_EBirdOrder.LANDS);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Fly(GZ_FlockBird bird, float dt)
	{
		if ((bird.m_eStunt == GZ_EBirdStunt.NEST || bird.m_eStunt == GZ_EBirdStunt.CURIOS) && bird.m_iTurns < 2)
		{
			AtNest(bird, dt);
			return;
		}

		bird.m_fThink -= dt;
		if (bird.m_fThink <= 0)
		{
			bird.m_fThink = Math.Max(bird.m_fThink + THINK, 0);
			if (bird.m_fThink < 0)
				bird.m_fThink = 0;
			Think(bird);
		}

		if (bird.m_fAvoid > 0)
		{
			bird.m_fAvoid -= dt;
			if (bird.m_fAvoid <= 0)
			{
				bird.m_fAvoid = 0;
				bird.m_vAvoid = vector.Zero;
			}
		}
		if (bird.m_eStunt != GZ_EBirdStunt.NONE)
			bird.m_fStunt += dt;

		bird.m_fGlideWait -= dt;
		float glide = 0;
		if (bird.m_bGlide && bird.m_fFlyAnim < 0)
			glide = 1;
		bool still = m_eStyle == GZ_EBirdStyle.HOVER && bird.m_eState == GZ_EBirdState.FLY;
		bird.m_fGlide += (glide - bird.m_fGlide) * Ease(7, dt);
		bird.m_vFlee = bird.m_vFlee * (1.0 - Ease(0.7, dt));
		bird.m_vAcc = bird.m_vAcc + (bird.m_vWant - bird.m_vAcc) * Ease(8, dt);
		vector velocity = bird.m_vVel + bird.m_vAcc * dt;
		float speed = velocity.Length();
		float slowest = 2;
		if (bird.m_eState == GZ_EBirdState.FLY)
			slowest = m_fCruise * 0.55;
		if (still)
			slowest = 0;
		float fastest = m_fCruise * 1.45;
		if (bird.m_eStunt == GZ_EBirdStunt.STOOP)
			fastest = m_fCruise * 2;
		if (bird.m_fPanic > 0)
		{
			bird.m_fPanic -= dt;
			fastest = Math.Max(fastest, m_fCruise * 1.9);
			slowest = m_fCruise * 0.8;
		}
		// an evading bird may brake almost to a standstill instead of being carried into a wall
		if (bird.m_fAvoid > 0)
			slowest = Math.Min(slowest, 1.5);
		velocity = velocity * (Math.Clamp(speed, slowest, fastest) / Math.Max(speed, 0.01));

		// the wall push works on the velocity itself: through the steering it arrives
		// a quarter turn late, when the bird is already in the wall. Nests and curiosity
		// spots steer at their door, their approach must not be pushed around
		if (bird.m_fAvoid > 0 && bird.m_eState == GZ_EBirdState.FLY
			&& bird.m_eStunt != GZ_EBirdStunt.NEST && bird.m_eStunt != GZ_EBirdStunt.CURIOS)
			velocity = velocity + bird.m_vAvoid * dt;

		vector pos = bird.m_vPos + velocity * dt;
		float lowest = 1.2;
		if (Has(GZ_EBirdHabit.SKIM))
			lowest = 0.4;
		if (bird.m_eState == GZ_EBirdState.FLY && pos[1] < bird.m_fGround + lowest)
		{
			pos[1] = pos[1] + Math.Min((bird.m_fGround + lowest - pos[1]) * Math.Min(1, dt * 6), dt * 12);
			velocity[1] = Math.Max(velocity[1], 0.5);
		}
		bird.m_vVel = velocity;
		bird.m_vPos = pos;

		if (bird.m_eState == GZ_EBirdState.FLY)
		{
			float wait = bird.m_fLandWait;
			if (m_eStyle == GZ_EBirdStyle.RUNNER)
				wait *= 0.25;
			bool land = !m_bAirborne && m_fClock > m_fNoLanding + wait && m_fPhase > wait;
			if (m_bOwnRhythm)
				land = bird.m_fTime > bird.m_fAir && m_fClock > m_fNoLanding;
			bool hasHome = !m_bNestHover && m_fNestReturnShare > 0 && m_Nests && m_Nests.Count() > 0;
			bool rests = m_eStyle == GZ_EBirdStyle.SOAR && (m_fGroundTime > 0 || hasHome) && m_SitResource && bird.m_fTime > bird.m_fAir && m_fClock > m_fNoLanding && !WantsCarrion(bird);
			if (m_eStyle == GZ_EBirdStyle.SOAR)
				land = bird.m_fCircle <= 0 && m_bCalm && m_SitResource && WantsCarrion(bird) && vector.DistanceXZ(pos, m_Carcass.m_vPos) < 90 && pos[1] - m_Carcass.m_vPos[1] < 60;
			if (rests)
				land = true;
			if (bird.m_eStunt != GZ_EBirdStunt.NONE)
				land = false;
			if (still && bird.m_iHovers > 0 && bird.m_fTime < 90)
				land = false;
			if (land && m_bMaster)
			{
				// Soaring birds with m_fGroundTime == 0 (e.g. griffon vulture) only rest at their cliff nest, never on random ground
				if (rests && m_fGroundTime <= 0)
				{
					vector nestSpot;
					if (PickNest(bird, nestSpot))
					{
						bird.m_eState = GZ_EBirdState.LAND;
						bird.m_fTime = 0;
						bird.m_vSpot = nestSpot;
						bird.m_bGlide = false;
						SendBird(bird, GZ_EBirdOrder.LANDS);
					}
					else
					{
						bird.m_fAir = bird.m_fTime + m_Rnd.RandFloatXY(30, 80);
					}
				}
				else
				{
					bird.m_eState = GZ_EBirdState.LAND;
					bird.m_fTime = 0;
					bird.m_vSpot = PickSpot(bird);
					bird.m_bGlide = false;
					SendBird(bird, GZ_EBirdOrder.LANDS);
				}
			}
		}
		else
		{
			float dist = vector.Distance(bird.m_vSpot, pos);
			float least = 2.5;
			if (bird.m_eStunt == GZ_EBirdStunt.STOOP)
				least = 1.2;
			if (dist < Math.Max(least, velocity.Length() * bird.m_fDown * 0.55))
			{
				bird.m_eState = GZ_EBirdState.TOUCHDOWN;
				bird.m_fTime = 0;
				FaceAhead(bird, velocity);
				bird.m_vStart = pos;
				bird.m_vStartVel = velocity * bird.m_fDown;
				AnimLand(bird);
			}
			else if (m_bMaster && bird.m_fTime > 25 && (bird.m_fTime > 70 || m_eStyle != GZ_EBirdStyle.SOAR || WantsCarrion(bird)))
			{
				bird.m_fTime = 0;
				if (bird.m_Nest)
					LeaveNest(bird);
				bird.m_eStunt = GZ_EBirdStunt.NONE;
				bird.m_Target = null;
				if (m_eStyle == GZ_EBirdStyle.SOAR && !WantsCarrion(bird))
				{
					bird.m_eState = GZ_EBirdState.FLY;
					bird.m_bFeast = false;
					SendStunt(bird);
				}
				else
				{
					bird.m_vSpot = PickSpot(bird);
					SendBird(bird, GZ_EBirdOrder.LANDS);
				}
			}
		}

		if (bird.m_fFlyAnim >= 0)
		{
			bird.m_fFlyAnim -= dt;
			if (bird.m_fFlyAnim < 0)
				AnimFly(bird);
		}
		else if (bird.m_eState != GZ_EBirdState.TOUCHDOWN && Math.AbsFloat(bird.m_fGlide - bird.m_fGlideSent) > 0.03)
		{
			AnimGlide(bird, bird.m_fGlide);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Decides where the bird wants to go
	protected void Think(GZ_FlockBird bird)
	{
		vector pos = bird.m_vPos;
		vector vel = bird.m_vVel;
		if (bird.m_fPanic > 0 && bird.m_eState == GZ_EBirdState.FLY)
		{
			bird.m_vWant = Panic(bird);
			return;
		}
		// a bird inside a barn leaves through its opening, not through a wall: the
		// flock's barn list names the door, a bird carrying its own nest's door uses
		// that, and once it is out on the free side the pocket is emptied again
		if (bird.m_eStunt == GZ_EBirdStunt.NONE && bird.m_eState == GZ_EBirdState.FLY)
		{
			vector door;
			vector inward;
			bool hasDoor = m_Nests && m_Nests.DoorOut(pos, door, inward);
			if (!hasDoor && bird.m_bLeaveDoor)
			{
				if (vector.Dot(pos - bird.m_vLeaveDoor, bird.m_vLeaveDoorIn) >= 0)
				{
					door = bird.m_vLeaveDoor;
					inward = bird.m_vLeaveDoorIn;
					hasDoor = true;
				}
				else
				{
					bird.m_bLeaveDoor = false;
				}
			}
			if (hasDoor)
			{
				vector toDoor = door - pos;
				toDoor[1] = toDoor[1] + 0.6;
				float farDoor = toDoor.NormalizeSize();
				bird.m_vWant = Limit((toDoor * Math.Min(4.5 + farDoor * 0.5, bird.m_fCruise) - vel) * 3.5, 26);
				return;
			}
		}
		FindNeighbours(bird);

		vector apart = vector.Zero;
		vector sumPos = vector.Zero;
		vector sumVel = vector.Zero;
		int count = m_aNear.Count();
		foreach (int i, GZ_FlockBird other : m_aNear)
		{
			float gap = Math.Sqrt(m_aNearDist[i]);
			if (gap < m_fSpacing)
				apart = apart + (pos - other.m_vPos) * ((1.0 - gap / m_fSpacing) * SEPARATION / Math.Max(gap, 0.05));
			sumPos = sumPos + other.m_vPos;
			sumVel = sumVel + other.m_vVel;
		}

		float ground = GroundAt(pos[0], pos[2]);
		bird.m_fGround = ground;

		if (bird.m_eState == GZ_EBirdState.LAND)
		{
			vector aim = bird.m_vSpot;
			float flat = vector.DistanceXZ(aim, pos);
			if (bird.m_eStunt != GZ_EBirdStunt.STOOP)
				aim[1] = aim[1] + Math.Min(flat * 0.35, 9);
			// across the wire, not along it
			if (bird.m_ePerch != GZ_EBirdPerch.GROUND && bird.m_vFace.LengthSq() > 0.5)
			{
				float across = Math.Min(flat * 0.6, 4);
				if (vector.Dot(bird.m_vFace, vel) < 0)
					across = -across;
				aim = aim - bird.m_vFace * across;
			}
			vector way = aim - pos;
			float far = way.NormalizeSize();
			if (bird.m_eStunt == GZ_EBirdStunt.STOOP)
			{
				bird.m_bGlide = true;
				bird.m_vWant = Limit((way * Math.Min(5 + far * 2, 17) - vel) * 4, 30);
				return;
			}
			// the large ones sail down
			bird.m_bGlide = m_eStyle == GZ_EBirdStyle.SOAR && far > 16;
			float approach = 5.0 + (bird.m_fCruise - 5.0) * Math.Min(far / 30.0, 1);
			bird.m_vWant = Limit(apart * 0.6 + (way * approach - vel) * 2.2, 14);
			// the descent bends around what stands before the seat, never around the seat itself
			if (bird.m_fAvoid > 0 && vector.DistanceSq(bird.m_vAvoidAt, bird.m_vSpot) > 4)
				bird.m_vWant = bird.m_vWant + bird.m_vAvoid * 0.8;
			return;
		}

		if (bird.m_eStunt == GZ_EBirdStunt.NONE)
			StartStunt(bird, ground);
		if (bird.m_eStunt != GZ_EBirdStunt.NONE)
		{
			vector trick = Stunt(bird, ground) + apart * 0.3 + bird.m_vFlee;
			bird.m_vWant = trick;
			return;
		}

		if (m_eStyle == GZ_EBirdStyle.SOAR || m_eStyle == GZ_EBirdStyle.HOVER)
		{
			vector alone;
			if (m_eStyle == GZ_EBirdStyle.SOAR)
				alone = Soar(bird, ground);
			else
				alone = Hover(bird);
			alone = alone + apart * 0.4 + bird.m_vFlee;
			bird.m_vWant = alone;
			return;
		}

		vector want = apart;
		if (count > 0)
		{
			float share = 1.0 / count;
			want = want + (sumVel * share - vel) * m_fAlignment + (sumPos * share - pos) * m_fCohesion;
		}

		// alone, every bird has goals of its own
		float when = m_fClock - bird.m_fLag;
		if (m_bOwnRhythm)
			when = m_fClock + Math.Round(bird.m_fSeed) * SLOT;
		vector goal;
		if (m_bOwnRhythm)
			goal = SlotGoal(Math.Floor(when / SLOT));
		else
			goal = GoalAt(when);
		vector course = goal - pos;
		course[1] = 0;
		course.Normalize();
		vector change = course * bird.m_fCruise - vel;
		change[1] = 0;
		float pull = GOAL_PULL * bird.m_fLead;
		// while a wall push is active the goal waits: it is the pull through the building
		if (bird.m_fAvoid > 0)
			pull = pull * 0.2;
		want = want + change * pull;

		// height above the ground here and a second ahead
		float ahead = GroundAt(pos[0] + vel[0] * 1.2, pos[2] + vel[2] * 1.2);
		float height = Math.Max(ground, ahead) + goal[1] + bird.m_fHeight;
		if (Has(GZ_EBirdHabit.SKIM))
		{
			// most of the time close above the ground, then up for a moment
			float part = (m_fClock + bird.m_fSeed) / 12.0;
			part -= Math.Floor(part);
			if (part < 0.62)
				height = Math.Max(ground, ahead) + 1.1 + 0.6 * Math.Sin(m_fClock * 0.7 + bird.m_fSeed);
		}
		want[1] = want[1] + Math.Clamp((height - pos[1]) * 0.35, -2.5, 3.5) - vel[1] * 0.7;

		// every bird has a mind of its own
		float t = m_fClock - Math.Floor(m_fClock / 3600.0) * 3600.0;
		float seed = bird.m_fSeed;
		vector whim;
		whim[0] = Math.Sin(t * 0.9 + seed) + Math.Sin(t * 1.7 + seed * 2.1);
		whim[1] = 0.5 * Math.Sin(t * 1.1 + seed * 3.3);
		whim[2] = Math.Cos(t * 0.8 + seed * 1.3) + Math.Sin(t * 1.9 + seed * 0.7);
		want = want + whim * (0.5 * m_fRestless);

		float speed = vel.Length();
		if (speed > 0.1)
			want = want + vel * ((bird.m_fCruise - speed) * 0.9 / speed);

		// a bird that lost the others comes back
		vector back = m_vCentre - pos;
		back[1] = 0;
		float lost = back.NormalizeSize() - 14.0 - m_iCount * 0.3;
		if (lost > 0 && !m_bOwnRhythm)
			want = want + back * Math.Min(lost * 0.25, 5);

		want = want + bird.m_vFlee;
		ChooseWings(bird, want.Length(), speed);

		// Held wings give no thrust and little turn. The bird has to start flapping before it can climb or turn hard
		float held = bird.m_fGlide;
		if (held > 0.3 && speed > 0.1)
		{
			vector dir = vel * (1.0 / speed);
			want = want - dir * (Math.Max(vector.Dot(want, dir), 0) * held);
			want[1] = want[1] * (1.0 - held) - (GLIDE_SINK + vel[1]) * held;
		}
		want = Limit(want, m_fMaxTurn + (GLIDE_TURN - m_fMaxTurn) * held);

		bird.m_vWant = want;
	}

	//------------------------------------------------------------------------------------------------
	//! Circles in rising air, drifts on to the next place, and beats its wings only now and then
	protected vector Soar(GZ_FlockBird bird, float ground)
	{
		bool hungry = WantsCarrion(bird);
		if (Has(GZ_EBirdHabit.CONTOUR) && !hungry)
			return Contour(bird, ground);

		// each one notices a little later that the others have moved on
		vector center = GoalAt(m_fClock - bird.m_fLag * 6);
		center[1] = m_vHome[1];
		float side = 1;
		m_SlotRnd.SetSeed(m_iUsedSeed * 23 + Math.Floor((m_fClock - bird.m_fLag * 6) / SOAR_SLOT));
		if (m_SlotRnd.RandFloat01() < 0.5)
			side = -1;

		if (hungry)
			center = m_Carcass.m_vPos;

		vector pos = bird.m_vPos;
		vector vel = bird.m_vVel;
		vector inward = center - pos;
		inward[1] = 0;
		float far = inward.NormalizeSize();
		float radius = bird.m_fCruise * (2.2 + bird.m_fLead * 1.4);
		if (hungry)
		{
			// as narrow as it can turn, everybody on a circle of its own
			radius = bird.m_fCruise * bird.m_fCruise / m_fMaxTurn * (1.15 + bird.m_fLead * 0.35);
			if (far < radius + 40)
				bird.m_fCircle -= THINK;
		}
		vector round = Vector(inward[2] * side, 0, -inward[0] * side);
		vector course = round + inward * Math.Clamp((far - radius) / radius * 1.6, -1.2, 2.5);
		course.Normalize();
		vector want = (course * bird.m_fCruise - vel) * 0.8;

		float swell = 0.5 - 0.5 * Math.Cos((m_fClock + bird.m_fSeed) / 95.0 * Math.PI2);
		float height = Math.Max(ground, m_vHome[1]) + m_fMinHeight + (m_fMaxHeight - m_fMinHeight) * swell + bird.m_fHeight;
		float sink = -1.6;
		if (hungry)
		{
			height = center[1] + 26 + 18 * swell + bird.m_fHeight * 2;
			sink = -3.5;
		}
		want[1] = Math.Clamp((height - pos[1]) * 0.12, sink, 2.2) - vel[1] * 0.8;

		if (bird.m_fGlideWait <= 0)
		{
			bird.m_bGlide = !bird.m_bGlide;
			if (bird.m_bGlide)
				bird.m_fGlideWait = m_Rnd.RandFloatXY(9, 30);
			else
				bird.m_fGlideWait = m_Rnd.RandFloatXY(1.5, 4);
		}
		if (pos[1] < ground + 14)
			bird.m_bGlide = false;      // just taken off: works its way up
		return Limit(want, m_fMaxTurn);
	}

	//------------------------------------------------------------------------------------------------
	//! Flies to a place, stands there in the air against the wind and looks for mice, then goes on to the next one
	protected vector Hover(GZ_FlockBird bird)
	{
		if (bird.m_fHover < 0 && !m_bMaster)
		{
			// the next place comes from the server
			bird.m_fHover = 0;
			if (bird.m_vHover == vector.Zero)
				bird.m_vHover = bird.m_vPos;
		}
		if (bird.m_fHover < 0)
		{
			float angle = m_Rnd.RandFloatXY(0, Math.PI2);
			float dist = m_fRoam * Math.Sqrt(m_Rnd.RandFloatXY(0.05, 1));
			float x = m_vHome[0] + Math.Cos(angle) * dist;
			float z = m_vHome[2] + Math.Sin(angle) * dist;
			bird.m_vHover = Vector(x, GroundAt(x, z) + m_Rnd.RandFloatXY(m_fMinHeight, m_fMaxHeight), z);
			bird.m_fHover = m_Rnd.RandFloatXY(4, 11);
			if (Tells())
				Rpc(RpcDo_Hover, bird.m_iId, bird.m_vHover);
		}

		vector way = bird.m_vHover - bird.m_vPos;
		float far = way.NormalizeSize();
		float speed = Math.Min(bird.m_fCruise, far * 0.8);
		bird.m_bGlide = far > 25 && bird.m_vVel.Length() > bird.m_fCruise * 0.8 && Math.Sin(m_fClock * 0.9 + bird.m_fSeed) > 0.2;
		if (far < 1.5 && m_bMaster)
		{
			bird.m_fHover -= THINK;
			if (bird.m_fHover < 0)
			{
				if (!Has(GZ_EBirdHabit.STRIKE) || !Pounce(bird))
					bird.m_iHovers--;
			}
		}
		return Limit((way * speed - bird.m_vVel) * 2, m_fMaxTurn);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Has(GZ_EBirdHabit habit)
	{
		return (m_eHabits & habit) != 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Would like to feed on the body that has been found
	protected bool WantsCarrion(GZ_FlockBird bird)
	{
		return m_Carcass && m_fClock > bird.m_fFull;
	}

	//------------------------------------------------------------------------------------------------
	//! Looks for a dead person and sends the birds there, one after the other
	protected void CheckCarrion()
	{
		GZ_Carcass before = m_Carcass;
		m_Carcass = GZ_BirdCarrion.Find(m_vHome, m_fCarrionRadius, m_fCarrionDelay, m_Carcass);
		m_bOutranked = false;
		if (!m_Carcass || !m_bMaster)
			return;

		if (before != m_Carcass)
		{
			m_bCalm = false;    // CheckThreats has a look first
			foreach (GZ_FlockBird bird : m_aBirds)
			{
				bird.m_fCircle = m_Rnd.RandFloatXY(6, 45);
			}
			if (m_bLog)
				Print(string.Format("[GZ_BirdFlock] a body has been found, %1 m from home", vector.Distance(m_vHome, m_Carcass.m_vPos)), LogLevel.NORMAL);
		}

		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock || flock == this || flock.m_iCarrionRank <= m_iCarrionRank)
				continue;

			foreach (GZ_FlockBird other : flock.m_aBirds)
			{
				if (other.m_bFeast && other.m_eState == GZ_EBirdState.GROUND && vector.DistanceSq(other.m_vPos, m_Carcass.m_vPos) < 30)
					m_bOutranked = true;
			}
		}

		if (!m_bOwnRhythm || !m_bCalm)
			return;

		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_bFeast || !WantsCarrion(bird) || m_Rnd.RandFloat01() > 0.12)
				continue;

			if (bird.m_eState == GZ_EBirdState.FLY)
				bird.m_fAir = 0;
			else if (bird.m_eState == GZ_EBirdState.GROUND && bird.m_fTimer < 0)
				bird.m_fTimer = 0.01;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A free place at the body, on the bird's side of it. False when there is none
	protected bool TakePlace(GZ_FlockBird bird)
	{
		vector spot;
		if (bird.m_iPart >= 0)
			return PlaceAt(bird, bird.m_iPart, bird.m_vPlace, spot, bird.m_vPlaceSide);

		float least = 1000;
		for (int i = 0, count = GZ_Carcass.CountParts(); i < count; i++)
		{
			// square to it as the bird likes it, or slanting to one side: so more of them find room next to each other
			for (int k = -1; k <= 1; k++)
			{
				float slant = k * 0.6;
				if (k == 0)
					slant = 0.45 * Math.Sin(bird.m_fSeed * 7);
				vector place;
				vector side = vector.Zero;
				if (!PlaceAt(bird, i, place, spot, side, slant) || !HasRoom(bird, place, -side))
					continue;

				float cost = vector.DistanceXZ(place, bird.m_vPos) + m_Rnd.RandFloatXY(0, 0.8);
				if (cost < least)
				{
					least = cost;
					bird.m_iPart = i;
					bird.m_vPlace = place;
					bird.m_vPlaceSide = side;
				}
			}
		}
		return bird.m_iPart >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the bird has to stand to reach a part of the body with its beak
	//! \param[in,out] side  from the food to the bird. Zero = is looked for
	//! \param slant  radians
	protected bool PlaceAt(GZ_FlockBird bird, int part, out vector place, out vector food, inout vector side, float slant = 0)
	{
		float width;
		if (!m_Carcass.Part(part, food, width))
			return false;

		if (side == vector.Zero)
			side = SideOf(bird, food, width, slant);
		// near enough to put a foot on it
		float away = width + m_fReach * bird.m_fScale;
		if (food[1] - GroundAt(food[0], food[2]) < STEP_UP * m_vKnee[0] * bird.m_fScale)
			away = Math.Min(away, width * 0.75 + 1.05 * m_vKnee[0] * bird.m_fScale);
		place = food + side * away;
		place[1] = GroundAt(place[0], place[2]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected vector SideOf(GZ_FlockBird bird, vector food, float width, float slant)
	{
		vector axis = m_Carcass.m_vAxis;
		vector across = Vector(axis[2], 0, -axis[0]);
		vector from = bird.m_vPos - food;
		from[1] = 0;
		// at arms and legs always from outside, never between them
		vector limb = food - m_Carcass.m_vPos;
		limb[1] = 0;
		if (width < 0.1 && Math.AbsFloat(vector.Dot(limb, across)) > 0.07)
		{
			from = across * vector.Dot(limb, across);
			if (vector.Dot(limb, m_Carcass.m_vAxis) < 0)
			{
				// a leg points away from the hips: square to it
				limb.Normalize();
				across = Vector(limb[2], 0, -limb[0]);
			}
		}
		if (vector.Dot(from, across) < 0)
			across = -across;
		return Turned(across, slant);
	}

	//------------------------------------------------------------------------------------------------
	//! Level distance of a point to a line from a to b
	protected static float ToLine(vector point, vector a, vector b)
	{
		vector line = b - a;
		vector way = point - a;
		line[1] = 0;
		way[1] = 0;
		float part = Math.Clamp(vector.Dot(way, line) / Math.Max(line.LengthSq(), 0.0001), 0, 1);
		return (way - line * part).Length();
	}

	//------------------------------------------------------------------------------------------------
	//! Room between two birds on the ground (m), less than 0 = one is inside the other. A bird is a line from its breast to the tip of its tail, with a width
	protected float RoomBetween(GZ_FlockBird bird, vector pos, vector face, GZ_BirdFlock flock, GZ_FlockBird other, vector otherPos, vector otherFace)
	{
		float mine = m_fReach * bird.m_fScale;
		float its = flock.m_fReach * other.m_fScale;
		float far = vector.DistanceXZ(pos, otherPos);
		if (far > 2.4 * (mine + its))
			return far;

		face[1] = 0;
		face.Normalize();
		otherFace[1] = 0;
		otherFace.Normalize();
		vector a = pos + face * (mine * BREAST);
		vector b = pos - face * (mine * TAIL);
		vector c = otherPos + otherFace * (its * BREAST);
		vector d = otherPos - otherFace * (its * TAIL);
		float least = 1000;
		for (int i = 0; i <= 4; i++)
		{
			least = Math.Min(least, ToLine(vector.Lerp(a, b, i * 0.25), c, d));
			least = Math.Min(least, ToLine(vector.Lerp(c, d, i * 0.25), a, b));
		}
		return least - (mine + its) * HALF_WIDTH;
	}

	//------------------------------------------------------------------------------------------------
	//! Can a bird stand there without being inside another one? Those on the way to their place count as if they were there
	protected bool HasRoom(GZ_FlockBird bird, vector place, vector face)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock)
				continue;
			foreach (GZ_FlockBird other : flock.m_aBirds)
			{
				if (other == bird || other.m_eState != GZ_EBirdState.GROUND && other.m_eState != GZ_EBirdState.TOUCHDOWN)
					continue;

				vector pos = other.m_vPos;
				vector ahead = other.m_vForward;
				if (other.m_bFeast && other.m_iPart >= 0)
				{
					pos = other.m_vPlace;
					ahead = -other.m_vPlaceSide;
				}
				if (RoomBetween(bird, place, face, flock, other, pos, ahead) < 0)
					return false;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Is somebody in the way of a bird at a body that wants to go on to pos? It may always go away from the others
	protected bool PushesInto(GZ_FlockBird bird, vector pos)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock)
				continue;
			foreach (GZ_FlockBird other : flock.m_aBirds)
			{
				if (other == bird || other.m_eState != GZ_EBirdState.GROUND)
					continue;

				float room = RoomBetween(bird, pos, bird.m_vForward, flock, other, other.m_vPos, other.m_vForward);
				if (room < 0 && room < RoomBetween(bird, bird.m_vPos, bird.m_vForward, flock, other, other.m_vPos, other.m_vForward))
					return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! What a bird does at the body: walks up, tears, looks up, pushes others aside, or waits until the stronger ones are done
	protected void NextFeastAct(GZ_FlockBird bird)
	{
		bird.m_fLookWant = 0;
		bool fed = bird.m_eAct == GZ_EBirdAct.FEED;
		bird.m_eAct = GZ_EBirdAct.LOOK;
		bird.m_fAct = m_Rnd.RandFloatXY(0.6, 2.4);
		if (!m_Carcass)
			return;

		if (bird.m_fDetour == 0 && bird.m_iPart < 0 && bird.m_fTime < 1.5)
			return;     // folds its wings first

		// no way through: it does not turn round and round, it waits and looks on
		if (bird.m_iBlocked > 2)
		{
			bird.m_iBlocked = 0;
			bird.m_fDetour = 0;
			bird.m_iPart = -1;
			bird.m_fPatience = m_fClock + m_Rnd.RandFloatXY(5, 14);
		}
		if (m_fClock < bird.m_fPatience)
		{
			vector there = m_Carcass.m_vPos - bird.m_vPos;
			there[1] = 0;
			if (there.LengthSq() > 0.01)
				bird.m_vFace = there.Normalized();
			bird.m_fLookWant = m_Rnd.RandFloatXY(-55, 55);
			bird.m_vHeadWant = Vector(m_Rnd.RandFloatXY(-16, 8), 0, 0);
			return;
		}

		vector place;
		if (m_bOutranked || !TakePlace(bird))
		{
			// waits around the body
			bird.m_iPart = -1;
			vector from = bird.m_vPos - m_Carcass.m_vPos;
			from[1] = 0;
			float dist = from.NormalizeSize();
			float ring = 2.6 + 0.8 * Math.Sin(bird.m_fSeed);
			if (Math.AbsFloat(dist - ring) < 0.8 && HasRoom(bird, bird.m_vPos, -from))
			{
				bird.m_vFace = -from;
				bird.m_fLookWant = m_Rnd.RandFloatXY(-50, 50);
				return;
			}
			place = m_Carcass.m_vPos + from * ring;
			for (int turn = 0; turn < 8; turn++)
			{
				// 0, 20, -20, 40, -40 ... degrees around the body
				float angle = 0.35 * ((turn + 1) / 2);
				if (turn % 2 == 0)
					angle = -angle;
				vector outside = Turned(from, angle);
				if (!HasRoom(bird, m_Carcass.m_vPos + outside * ring, -outside))
					continue;
				place = m_Carcass.m_vPos + outside * ring;
				break;
			}
		}
		else
		{
			place = bird.m_vPlace;
		}

		vector way = place - bird.m_vPos;
		way[1] = 0;
		float far = way.NormalizeSize();
		if (far > 0.045 * bird.m_fScale)
		{
			bird.m_vFace = way;
			bool hop = m_eGait != GZ_EBirdGait.WALK && far > 0.8 && m_Rnd.RandFloat01() < 0.5 || bird.m_iBlocked == 2;
			bird.m_eAct = GZ_EBirdAct.WALK;
			bird.m_fAct = Math.Clamp(far / m_fWalkSpeed, 0.05, 2);
			if (hop)
			{
				bird.m_eAct = GZ_EBirdAct.HOP;
				bird.m_fHopLength = -1;
				bird.m_fAct = m_Rnd.RandFloatXY(0.5, 1.2);
			}
			if (bird.m_fDetour != 0)
			{
				bird.m_vFace = Turned(way, bird.m_fDetour);
				bird.m_fDetour = 0;
				bird.m_fAct = 0.9;
			}
			return;
		}

		// at its place
		vector food;
		float width;
		if (bird.m_iPart < 0 || !m_Carcass.Part(bird.m_iPart, food, width))
			return;

		vector at = food - bird.m_vPos;
		at[1] = 0;
		if (at.LengthSq() > 0.0001)
			bird.m_vFace = at.Normalized();
		if (fed && m_Rnd.RandFloat01() < 0.55)
		{
			// swallows and has a look around
			bird.m_fLookWant = m_Rnd.RandFloatXY(-55, 55);
			if (m_Rnd.RandFloat01() < 0.25)
				Quarrel(bird);
			return;
		}
		FeastNoise(bird);
		bird.m_eAct = GZ_EBirdAct.FEED;
		bird.m_fAct = m_Rnd.RandFloatXY(2.5, 7);
	}

	//------------------------------------------------------------------------------------------------
	//! Drives the nearest one of its own kind away from its place
	protected void Quarrel(GZ_FlockBird bird)
	{
		foreach (GZ_FlockBird other : m_aBirds)
		{
			if (other == bird || !other.m_bFeast || other.m_iPart < 0 || other.m_eState != GZ_EBirdState.GROUND || other.m_eAct == GZ_EBirdAct.HOP)
				continue;

			vector away = other.m_vPos - bird.m_vPos;
			away[1] = 0;
			if (away.NormalizeSize() > 0.9 * bird.m_fScale)
				continue;

			bird.m_vFace = away;
			bird.m_fLookWant = 0;
			other.m_iPart = -1;
			other.m_vFace = Turned(away, m_Rnd.RandFloatXY(-0.7, 0.7));
			other.m_eAct = GZ_EBirdAct.HOP;
			other.m_fHopLength = -1;
			other.m_fActTime = 0;
			other.m_fAct = m_Rnd.RandFloatXY(0.8, 1.6);
			SendAct(other);
			if (m_sFeast != string.Empty)
				FeastNoise(bird);
			else if (m_fCallPause > 0)
				Say(bird, m_sCall, bird.m_vPos, false);
			bird.m_Beak.Gape(26, 0.8);      // threatens
			if (HasWingRoom(bird, 0.6, other))
				bird.m_fThreat = 0.9;
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Digs in with the beak, then pulls back and shakes its head until something comes off. Returns how far it leans down
	protected float Tear(GZ_FlockBird bird)
	{
		float part = (bird.m_fActTime + bird.m_fSeed) * 0.75;
		part -= Math.Floor(part);
		if (bird.m_fAct < 0.35)
			return 0.25;

		bird.m_fLookWant = 0;
		if (part < 0.4)
		{
			// the bill finds the surface, the head stays outside
			vector bill, food;
			float width;
			if (part > 0.12 && m_Carcass && m_Carcass.Part(bird.m_iPart, food, width) && BonePos(bird, "Beak", bill))
			{
				vector mat[4];
				bird.m_Entity.GetWorldTransform(mat);
				bill = bill.Multiply4(mat);
				float high = bill[1] - food[1] - width * 0.5 - BILL * bird.m_fScale;
				bird.m_fDeep = Math.Clamp(bird.m_fDeep + Math.Clamp(high * 4, -0.8, 0.8) * m_fTearStep, 0.4, 0.94);
			}
			return bird.m_fDeep + 0.05 * Math.Sin(bird.m_fActTime * 19);
		}

		float pull = Math.Sin((part - 0.4) / 0.6 * Math.PI);
		bird.m_fLookWant = 16 * pull * Math.Sin(bird.m_fActTime * 21);
		return bird.m_fDeep - 0.32 * pull;
	}

	//------------------------------------------------------------------------------------------------
	//! Habits on the ground. False = nothing special now
	protected bool ChooseHabit(GZ_FlockBird bird)
	{
		if (Has(GZ_EBirdHabit.SENTRY) && IsSentry(bird))
		{
			bird.m_eAct = GZ_EBirdAct.LOOK;
			bird.m_fAct = m_Rnd.RandFloatXY(0.8, 3);
			bird.m_fLookWant = m_Rnd.RandFloatXY(-70, 70);
			bird.m_bAlert = true;
			return true;
		}

		float dice = m_Rnd.RandFloat01();
		if (Has(GZ_EBirdHabit.DUST) && bird.m_bTerrain && dice < 0.05)
		{
			Lie(bird);
			// others join in, each in its own time: all at once looks like clockwork
			foreach (GZ_FlockBird other : m_aBirds)
			{
				if (other != bird && other.m_eState == GZ_EBirdState.GROUND && other.m_bTerrain && other.m_ePerch == GZ_EBirdPerch.GROUND && other.m_fTime > 2.4 && other.m_eAct != GZ_EBirdAct.BATHE && other.m_eAct != GZ_EBirdAct.HOP && vector.DistanceSq(other.m_vPos, bird.m_vPos) < 4 && m_Rnd.RandFloat01() < 0.4)
				{
					other.m_fJoin = m_Rnd.RandFloatXY(0.7, 7);
				}
			}
			return true;
		}

		if (Has(GZ_EBirdHabit.COURT) && dice < 0.07)
		{
			GZ_FlockBird friend = RandomFriend(bird, GZ_EBirdPerch.GROUND);
			if (friend && vector.DistanceSq(friend.m_vPos, bird.m_vPos) < 5)
			{
				bird.m_eAct = GZ_EBirdAct.BOW;
				bird.m_fAct = m_Rnd.RandFloatXY(3, 6);
				bird.m_fLookWant = 0;
				vector to = friend.m_vPos - bird.m_vPos;
				to[1] = 0;
				if (to.LengthSq() > 0.001)
					bird.m_vFace = to.Normalized();
				if (m_fCallPause > 0)
					Say(bird, VoiceOf(bird), bird.m_vPos, false);
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Has seen another one bathe and lies down too as soon as it is ready and has finished what it does
	protected void Join(GZ_FlockBird bird, float dt)
	{
		bird.m_fJoin -= dt;
		if (bird.m_fJoin > 0)
			return;

		bird.m_fJoin = 0;
		if (!bird.m_bTerrain || bird.m_ePerch != GZ_EBirdPerch.GROUND || bird.m_fTime < 2.4 || bird.m_bFeast || bird.m_eAct == GZ_EBirdAct.BATHE)
			return;

		if (bird.m_eAct == GZ_EBirdAct.HOP || bird.m_eAct == GZ_EBirdAct.FLAP || IsHopping(bird))
		{
			bird.m_fJoin = 0.3;
			return;
		}
		bird.m_fActTime = 0;
		Lie(bird);
		SendAct(bird);
	}

	//------------------------------------------------------------------------------------------------
	protected void Lie(GZ_FlockBird bird)
	{
		bird.m_fJoin = 0;
		bird.m_eAct = GZ_EBirdAct.BATHE;
		bird.m_fAct = m_Rnd.RandFloatXY(7, 15);
		bird.m_fLookWant = 0;
		vector level = bird.m_vForward;
		level[1] = 0;
		bird.m_vFace = level.Normalized();
	}

	//------------------------------------------------------------------------------------------------
	//! Squats in the dust, feathers on end, and throws it over itself with quick flicks of its half open wings, first more with one, then more
	//! with the other. After every bout a short rest. In the end it stands up and shakes the dust out.
	//! A sitting model without wings that open cannot do that: while it bathes such a bird shows the other one
	protected void Bathe(GZ_FlockBird bird, float dt)
	{
		GZ_BirdPose pose = bird.m_Pose;
		float time = bird.m_fActTime;
		bool ends = bird.m_fAct < BATHE_END;
		float work = Smooth((Math.Sin(time * 2.3 - 1.1) + 0.45) / 0.35) * Smooth((time - 0.5) / 0.3);
		if (ends)
			work = 0;

		float deep = 0.06 * bird.m_fScale;
		float fluff = 0.6 + 0.4 * work;
		if (ends)
		{
			deep = 0;
			fluff = Smooth(bird.m_fAct / 0.4);
		}
		bird.m_fSink += (deep - bird.m_fSink) * Ease(6, dt);
		bird.m_fFluff += (fluff - bird.m_fFluff) * Ease(7, dt);

		float side = Math.Sin(time * 1.7 + bird.m_fSeed);        // lies over to one side, then to the other
		float shake = side * 0.26 + work * (0.16 * Math.Sin(time * 43) + 0.12 * Math.Sin(time * 11));
		if (ends)
			shake = 0.3 * Math.Sin(time * 60) * Smooth(bird.m_fAct / 0.3);
		bird.m_vSeatUp = vector.Up + Vector(bird.m_vFace[2], 0, -bird.m_vFace[0]) * shake;
		bird.m_vFace = Turned(bird.m_vFace, dt * (0.3 + 0.5 * side));
		bird.m_bMoved = true;

		bool near = (m_SitResource || m_Wings) && vector.DistanceSq(bird.m_vPos, m_vCamera) < BATHE_DISTANCE * BATHE_DISTANCE * m_fZoom * m_fZoom;
		bird.m_bFlaps = near && time > 0.45 && !ends;
		float beat = Math.Sin(time * BATHE_BEAT * Math.PI2);
		float open = work * (0.75 + 0.25 * Math.Sin(time * 5.3));
		pose.m_vArm = BATHE_ARM * open + BATHE_ARM_BEAT * (work * beat);
		pose.m_vHand = BATHE_HAND * open + BATHE_HAND_BEAT * (work * Math.Sin(time * BATHE_BEAT * Math.PI2 - 0.9));
		pose.m_fUneven = -side * 0.45;
		if (WingsOf(bird))
		{
			// the same with the wings of the sitting model
			bird.m_fWide = 0.2 + 0.24 * open;
			pose.m_fStroke = 8 * open + 60 * work * beat;
			pose.m_fTwist = 16;
			pose.m_fBent = 0.5 - 0.5 * Math.Sin(time * BATHE_BEAT * Math.PI2 - 0.9);
			pose.m_vArm = vector.Zero;
			pose.m_vHand = vector.Zero;
		}
		pose.m_fTailFan = 14 * work;
		pose.m_fTailTwist = 9 * work * Math.Sin(time * 19);
		if (!bird.m_bFlaps)
		{
			pose.m_vArm = vector.Zero;
			pose.m_vHand = vector.Zero;
		}

		bird.m_fDust -= dt;
		if (work > 0.6 && near && bird.m_fDust <= 0)
		{
			bird.m_fDust = m_Rnd.RandFloatXY(0.14, 0.32);
			Dust(bird, 1);
		}
		else if (ends && near && bird.m_fDust < 1)
		{
			bird.m_fDust = 5;
			Dust(bird, 1.5);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A small cloud of dust at the bird
	protected void Dust(GZ_FlockBird bird, float size)
	{
		if (!bird.m_Entity)
			return;

		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		vector aside = Turned(bird.m_vFace, m_Rnd.RandFloatXY(1, 2.1));
		if (m_Rnd.RandFloat01() < 0.5)
			aside = -aside;
		params.Transform[3] = bird.m_vPos + aside * (0.05 * bird.m_fScale) + vector.Up * 0.01;
		params.UseFrameEvent = true;
		ParticleEffectEntity cloud = ParticleEffectEntity.SpawnParticleEffect(DUST, params);
		if (cloud)
			cloud.SetScale(size * Math.Max(bird.m_fScale, 0.6));
	}

	//------------------------------------------------------------------------------------------------
	//! One bird after the other keeps watch, each for half a minute
	protected bool IsSentry(GZ_FlockBird bird)
	{
		int count = m_aBirds.Count();
		if (count < 3)
			return false;

		int turn = Math.Floor(m_fClock / 30.0) + m_iUsedSeed;
		return m_aBirds[turn % count] == bird;
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody comes near: heads go up before anybody flees
	protected void Alert(vector pos, float radius)
	{
		if (m_fClock < m_fAlertWait)
			return;

		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_eState != GZ_EBirdState.GROUND || bird.m_fTime < 2.4 || bird.m_eAct == GZ_EBirdAct.RUN || bird.m_eAct == GZ_EBirdAct.HOP || vector.DistanceSq(bird.m_vPos, pos) > radius * radius)
				continue;

			m_fAlertWait = m_fClock + m_Rnd.RandFloatXY(4, 9);
			if (m_Rnd.RandFloat01() < 0.3)
				continue;

			bird.m_eAct = GZ_EBirdAct.LOOK;
			bird.m_fActTime = 0;
			bird.m_fAct = m_Rnd.RandFloatXY(1, 2.6);
			bird.m_bAlert = true;
			vector to = pos - bird.m_vPos;
			vector ahead = bird.m_vForward;
			float angle = Math.Atan2(ahead[2] * to[0] - ahead[0] * to[2], ahead[0] * to[0] + ahead[2] * to[2]) * Math.RAD2DEG;
			bird.m_fLookWant = Math.Clamp(angle, -70, 70);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Level direction turned to the right by an angle in radians
	protected vector Turned(vector dir, float angle)
	{
		float c = Math.Cos(angle);
		float s = Math.Sin(angle);
		return Vector(dir[0] * c + dir[2] * s, 0, dir[2] * c - dir[0] * s);
	}

	//------------------------------------------------------------------------------------------------
	//! End of a rest on a wire: now and then down to the ground and back up, instead of a flight
	protected void ChooseSally(GZ_FlockBird bird)
	{
		if (bird.m_eStunt == GZ_EBirdStunt.SALLY)
			bird.m_eStunt = GZ_EBirdStunt.BACK;
		else if (bird.m_ePerch != GZ_EBirdPerch.GROUND && m_Rnd.RandFloat01() < 0.7)
			bird.m_eStunt = GZ_EBirdStunt.SALLY;
	}

	//------------------------------------------------------------------------------------------------
	//! Flights that are decided at the take-off. The direction is set already
	protected void PlanFlight(GZ_FlockBird bird, bool fed)
	{
		if (bird.m_eStunt == GZ_EBirdStunt.SALLY)
		{
			bird.m_vSpot = PickGround(bird, bird.m_vPos + bird.m_vLaunch * m_Rnd.RandFloatXY(7, 16), 3);
			bird.m_fClimbNow = 0.5;
			return;
		}

		if (bird.m_eStunt == GZ_EBirdStunt.BACK)
		{
			vector spot;
			if (PickWire(bird, spot) || PickPole(bird, spot))
			{
				bird.m_vSpot = spot;
				bird.m_fClimbNow = 1;
			}
			else
			{
				bird.m_eStunt = GZ_EBirdStunt.NONE;
			}
			return;
		}

		if (bird.m_eStunt != GZ_EBirdStunt.NONE)
			return;

		if (Has(GZ_EBirdHabit.BONES) && !m_sBone.IsEmpty() && (fed || (m_Bone && m_Rnd.RandFloat01() < 0.5)))
		{
			// with a bone up to where it breaks
			if (!m_Bone)
				CreateBone();
			if (m_Bone)
			{
				m_bBoneFalls = false;
				bird.m_eStunt = GZ_EBirdStunt.CARRY;
				bird.m_iTurns = 1;
				bird.m_vPlace = bird.m_vPos + Turned(vector.Forward, m_Rnd.RandFloatXY(0, Math.PI2)) * m_Rnd.RandFloatXY(20, 60);
			}
			return;
		}

		if (m_bOwnRhythm && Has(GZ_EBirdHabit.COURT) && m_Rnd.RandFloat01() < 0.25)
		{
			bird.m_eStunt = GZ_EBirdStunt.DISPLAY;
			bird.m_fClimbNow = m_Rnd.RandFloatXY(2.4, 3.4);
		}
		else if (Has(GZ_EBirdHabit.TUMBLE) && m_Rnd.RandFloat01() < 0.4)
		{
			bird.m_eStunt = GZ_EBirdStunt.TUMBLE;
			bird.m_iTurns = m_Rnd.RandIntInclusive(1, 2);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Now and then something special out of the normal flight
	protected void StartStunt(GZ_FlockBird bird, float ground)
	{
		if (!m_bMaster)
			return;

		bird.m_fStuntWait -= THINK;
		if (bird.m_fStuntWait > 0 || bird.m_fTime < 2)
			return;

		// a curiosity marker that invites this kind: now and then a bird goes and looks
		if (m_iSpecies != 0 && GZ_BirdCuriosity.s_aAll && !GZ_BirdCuriosity.s_aAll.IsEmpty() && m_Rnd.RandFloat01() < 0.35 && ChooseCurious(bird))
			return;

		if (m_bNestHover && m_Nests && m_Nests.Count() > 0 && m_fClock > m_fNoLanding)
		{
			ChooseNest(bird);
			return;
		}

		if (Has(GZ_EBirdHabit.PLUNGE) && bird.m_vPos[1] > ground + 22)
		{
			bird.m_fStuntWait = m_Rnd.RandFloatXY(12, 45);
			StartPlunge(bird);
			SendStunt(bird);
			// the nearest ones are carried away
			foreach (GZ_FlockBird mate : m_aNear)
			{
				if (mate.m_eState == GZ_EBirdState.FLY && mate.m_eStunt == GZ_EBirdStunt.NONE && m_Rnd.RandFloat01() < 0.3)
					mate.m_fStuntWait = m_Rnd.RandFloatXY(0.1, 0.6);
			}
			return;
		}

		bird.m_fStuntWait = 5;
		if (m_eStyle != GZ_EBirdStyle.SOAR || !Has(GZ_EBirdHabit.STRIKE) || (WantsCarrion(bird) && m_bCalm))
			return;

		// an eagle looks for partridges and doves below
		m_aScratchBirds.Clear();
		m_aScratchFlocks.Clear();
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock || flock == this || !flock.m_bShown || !flock.Has(GZ_EBirdHabit.PREY))
				continue;

			foreach (GZ_FlockBird other : flock.m_aBirds)
			{
				if (other.m_ePerch == GZ_EBirdPerch.GROUND && other.m_vPos[1] < bird.m_vPos[1] - 15 && vector.DistanceXZ(other.m_vPos, bird.m_vPos) < 260)
				{
					m_aScratchBirds.Insert(other);
					m_aScratchFlocks.Insert(flock);
				}
			}
		}
		if (m_aScratchBirds.IsEmpty())
			return;

		int prey = m_Rnd.RandInt(0, m_aScratchBirds.Count());
		bird.m_Target = m_aScratchBirds[prey];
		bird.m_TargetFlock = m_aScratchFlocks[prey];
		bird.m_eStunt = GZ_EBirdStunt.STOOP;
		bird.m_fStunt = 0;
		bird.m_iTurns = 1;
		bird.m_fStuntWait = m_Rnd.RandFloatXY(100, 240);
		SendStunt(bird);
	}

	//------------------------------------------------------------------------------------------------
	protected void StartPlunge(GZ_FlockBird bird)
	{
		bird.m_eStunt = GZ_EBirdStunt.PLUNGE;
		bird.m_fStunt = 0;
		bird.m_iTurns = m_Rnd.RandInt(0, 2);    // 1 = rolls once around itself
	}

	//------------------------------------------------------------------------------------------------
	//! Where a bird wants to go during a stunt
	protected vector Stunt(GZ_FlockBird bird, float ground)
	{
		vector pos = bird.m_vPos;
		vector vel = bird.m_vVel;
		vector ahead = vel;
		ahead[1] = 0;
		if (ahead.LengthSq() < 0.5)
		{
			ahead = bird.m_vForward;
			ahead[1] = 0;
		}
		ahead.Normalize();
		float time = bird.m_fStunt;
		float cruise = bird.m_fCruise;
		float side = 1;
		if (Math.Sin(bird.m_fSeed * 5) < 0)
			side = -1;

		switch (bird.m_eStunt)
		{
			case GZ_EBirdStunt.DISPLAY:
				// the climb is over: down in a wide curve on spread wings
				bird.m_bGlide = true;
				if (time > 9 || pos[1] < ground + 5)
				{
					bird.m_eStunt = GZ_EBirdStunt.NONE;
					bird.m_fTime = 0;
					bird.m_fAir = 0;
				}
				return Limit((Turned(ahead, 0.45 * side) * (cruise * 0.8) - vector.Up * 1.9 - vel) * 2, 10);

			case GZ_EBirdStunt.TUMBLE:
				bird.m_bGlide = false;
				// up with hard strokes until it has no speed left
				if (time < ROLL_FROM)
					return Limit((ahead * (cruise * (0.5 - 0.15 * Smooth((time - 2.6) / 0.8))) + vector.Up * (7 - 5.5 * Smooth((time - 2.6) / 0.8)) - vel) * 2, 14);
				if (time < ROLL_FROM + ROLL_TIME && pos[1] > ground + 5)
				{
					// down with quick strokes. A wing that points down lifts to its side: the way swings along with the body
					float lift = Math.Sin(bird.m_fRolled);
					return Limit((ahead * (cruise * 0.85) - (vector.Up * ahead) * (lift * cruise * 0.5) - vector.Up * (7.2 + 1.6 * (1 - Math.Cos(bird.m_fRolled))) - vel) * 2.4, 20);
				}
				bird.m_fStunt = Math.Max(time, ROLL_FROM + ROLL_TIME);
				if (bird.m_fStunt > 7.4)
				{
					bird.m_fStunt = 0;
					bird.m_iTurns--;
					if (bird.m_iTurns <= 0)
					{
						bird.m_eStunt = GZ_EBirdStunt.NONE;
						bird.m_fTime = 0;
						bird.m_fAir = 3;
					}
				}
				return Limit((ahead * cruise + vector.Up * 3 - vel) * 3, 22);

			case GZ_EBirdStunt.PLUNGE:
				bird.m_bGlide = true;
				if (time < 1.4 && pos[1] > ground + 9)
					return Limit((ahead * (cruise * 0.6) - (vector.Up * ahead) * (Math.Sin(bird.m_fRolled) * cruise * 0.35) - vector.Up * 15 - vel) * 3, 26);
				bird.m_fStunt = Math.Max(time, 1.4);
				if (time > 2.7)
					bird.m_eStunt = GZ_EBirdStunt.NONE;
				return Limit((ahead * cruise + vector.Up * 8 - vel) * 3, 26);

			case GZ_EBirdStunt.STOOP:
				return Stoop(bird, ahead, ground);

			case GZ_EBirdStunt.MOB:
				return Mob(bird);

			case GZ_EBirdStunt.MOB_PERSON:
				return MobPerson(bird);

			case GZ_EBirdStunt.CARRY:
				return Carry(bird, ground);

			case GZ_EBirdStunt.NEST:
				return ToNest(bird);

			case GZ_EBirdStunt.CURIOS:
				return ToNest(bird);
		}
		bird.m_eStunt = GZ_EBirdStunt.NONE;
		return vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	//! A bird goes to feed its young, if a nest is free and the way to it is clear
	protected void ChooseNest(GZ_FlockBird bird)
	{
		bird.m_fStuntWait = m_Rnd.RandFloatXY(0.5, 1.2);
		// prefer this bird's own home nest first, otherwise nearest free nest with a clear approach
		if (!bird.m_HomeNest && m_Nests.Count() > 0)
		{
			int idx = m_aBirds.Find(bird);
			if (idx < 0)
				idx = m_Rnd.RandInt(0, m_Nests.Count());
			bird.m_HomeNest = m_Nests.GetSpot(idx % m_Nests.Count());
		}
		GZ_NestSpot spot;
		float nearest = 4900;
		if (bird.m_HomeNest && !bird.m_HomeNest.m_bBusy)
		{
			if (bird.m_HomeNest.m_bInterior)
			{
				// a nest inside a barn: the way runs through its opening, and with the wings it must fit
				if (bird.m_HomeNest.m_vDoor.LengthSq() > 0.01)
				{
					float hdist = vector.DistanceSq(bird.m_vPos, bird.m_HomeNest.m_vDoor);
					if (hdist <= nearest && ClearWing(bird.m_vPos, bird.m_HomeNest.m_vDoor, 0.15 * bird.m_fScale) && ClearWing(bird.m_HomeNest.m_vDoor, NestGate(bird.m_HomeNest), 0.15 * bird.m_fScale))
						spot = bird.m_HomeNest;
				}
			}
			else
			{
				vector hgate = NestGate(bird.m_HomeNest);
				vector hway = hgate - bird.m_vPos;
				if (hway.LengthSq() <= nearest && vector.Dot(hway, bird.m_HomeNest.m_vOut) <= -1.5 && Clear(bird.m_vPos, hgate) && Clear(hgate, NestPlace(bird.m_HomeNest)))
					spot = bird.m_HomeNest;
			}
		}
		if (!spot)
		{
			for (int i = 0, count = m_Nests.Count(); i < count; i++)
			{
				GZ_NestSpot other = m_Nests.GetSpot(i);
				if (other.m_bBusy)
					continue;

				if (other.m_bInterior)
				{
					// inside a barn: reach it through its opening, wide enough for the wings
					if (other.m_vDoor.LengthSq() < 0.01)
						continue;
					float d = vector.DistanceSq(bird.m_vPos, other.m_vDoor);
					if (d > nearest || !ClearWing(bird.m_vPos, other.m_vDoor, 0.15 * bird.m_fScale) || !ClearWing(other.m_vDoor, NestGate(other), 0.15 * bird.m_fScale))
						continue;

					nearest = d;
					spot = other;
					continue;
				}

				vector gate = NestGate(other);
				vector way = gate - bird.m_vPos;
				float dist = way.LengthSq();
				if (dist > nearest || vector.Dot(way, other.m_vOut) > -1.5)
					continue;

				if (!Clear(bird.m_vPos, gate) || !Clear(gate, NestPlace(other)))
					continue;

				nearest = dist;
				spot = other;
			}
		}
		if (!spot)
			return;

		spot.m_bBusy = true;
		bird.m_Nest = spot;
		bird.m_eStunt = GZ_EBirdStunt.NEST;
		// the bird carries the door of the spot it is about to enter, so its takeoff
		// from inside finds the way out even when the flock has not scanned the barn
		bird.m_bLeaveDoor = spot.m_bInterior && spot.m_vDoor.LengthSq() > 0.01;
		if (bird.m_bLeaveDoor)
		{
			bird.m_vLeaveDoor = spot.m_vDoor;
			bird.m_vLeaveDoorIn = spot.m_vDoorIn;
		}
		bird.m_fStunt = 0;
		bird.m_iTurns = 2;
		SendStunt(bird);
		if (m_bLog)
		{
			string where = "outside";
			if (spot.m_bInterior)
				where = "through the opening";
			Print(string.Format("[GZ_BirdFlock] to the nest at %1, %2 m, %3", spot.m_vPos, Math.Sqrt(nearest), where), LogLevel.NORMAL);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A curiosity marker within reach invites this kind: a bird goes and looks. In flight it
	//! hovers at the marker and flies on; landed it sits down on the spot. Inside a barn the
	//! visit runs through its opening, and the way must fit the wings as always
	protected bool ChooseCurious(GZ_FlockBird bird)
	{
		bird.m_fStuntWait = m_Rnd.RandFloatXY(1, 4);
		if (!GZ_BirdCuriosity.s_aAll)
			return false;

		// 70 m like the nest visits: the flight to the marker has the same ten-second budget
		float reach = Math.Min(m_fPerchRadius + 60, 70);
		GZ_CurioSpot best;
		float bestDist = 0;
		foreach (GZ_BirdCuriosity marker : GZ_BirdCuriosity.s_aAll)
		{
			GZ_CurioSpot spot = marker.GetSpot();
			if (!spot || spot.m_bBusy || marker.GetMode() < 0 || !marker.Invites(m_iSpecies))
				continue;

			float dist = vector.DistanceXZ(bird.m_vPos, spot.m_vPos);
			if (dist > reach)
				continue;
			if (!best || dist < bestDist)
			{
				best = spot;
				bestDist = dist;
			}
		}
		if (!best)
			return false;

		// the way there: the marker's own building knowledge serves every kind, a flock
		// that has nest-scanned the barn brings its own; without either, the way from
		// outside leads through the barn wall and never fits the wings
		best.m_Marker.LearnInside(GetWorld());
		vector door, inward;
		if (best.m_bInside)
		{
			best.m_bInterior = true;
			best.m_vDoor = best.m_vInDoor;
			best.m_vDoorIn = best.m_vInDoorIn;
		}
		else
		{
			best.m_bInterior = m_Nests && m_Nests.DoorOut(best.m_vPos, door, inward);
			best.m_vDoor = door;
			best.m_vDoorIn = inward;
		}

		// a marker on the ground has the nest-rim offsets underground: the gate and the
		// hover point are held above the floor the marker stands on, or no way ever fits
		m_Trace.Start = best.m_vPos + vector.Up * 0.2;
		m_Trace.End = best.m_vPos - vector.Up * 5;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		float downPart = GetWorld().TraceMove(m_Trace, null);
		float floor = best.m_vPos[1] - 5;
		if (downPart >= 0.05)
			floor = best.m_vPos[1] + 0.2 - 5.2 * Math.Min(downPart, 1);
		else
			floor = best.m_vPos[1];
		best.m_vGate = best.m_vPos + best.m_vOut * 2.4;
		float gateY = best.m_vPos[1] - 0.9;
		if (gateY < floor + 1.1)
			gateY = floor + 1.1;
		best.m_vGate[1] = gateY;
		best.m_vHover = best.m_vPos + best.m_vOut * 0.17;
		float hoverY = best.m_vPos[1] - 0.095;
		if (hoverY < floor + 0.45)
			hoverY = floor + 0.45;
		best.m_vHover[1] = hoverY;

		bool way;
		if (best.m_bInterior && best.m_vDoor.LengthSq() > 0.01)
		{
			way = ClearWing(bird.m_vPos, best.m_vDoor, 0.15 * bird.m_fScale) && ClearWing(best.m_vDoor, best.m_vGate, 0.15 * bird.m_fScale);
		}
		else
		{
			way = ClearWing(bird.m_vPos, best.m_vGate, 0.15 * bird.m_fScale) && ClearWing(best.m_vGate, best.m_vHover, 0.15 * bird.m_fScale);
		}
		if (!way)
		{
			if (m_bLog)
				Print(string.Format("[GZ_BirdFlock] marker at %1 invites, but the way does not fit the wings", best.m_vPos), LogLevel.NORMAL);
			return false;
		}

		int mode = best.m_Marker.GetMode();
		best.m_bLand = mode == 1 || (mode == 2 && m_Rnd.RandFloat01() < 0.5);
		best.m_bBusy = true;
		best.m_iVisits = best.m_iVisits + 1;
		bird.m_Nest = best;
		bird.m_eStunt = GZ_EBirdStunt.CURIOS;
		// same as with nests: the bird carries the marker's door out in its pocket
		bird.m_bLeaveDoor = best.m_bInterior && best.m_vDoor.LengthSq() > 0.01;
		if (bird.m_bLeaveDoor)
		{
			bird.m_vLeaveDoor = best.m_vDoor;
			bird.m_vLeaveDoorIn = best.m_vDoorIn;
		}
		bird.m_fStunt = 0;
		bird.m_iTurns = 2;
		bird.m_fStuntWait = m_Rnd.RandFloatXY(20, 60);
		SendStunt(bird);
		if (m_bLog)
		{
			string how = "in flight";
			if (best.m_bLand)
				how = "landed";
			Print(string.Format("[GZ_BirdFlock] curious about the marker at %1, %2 m, %3", best.m_vPos, Math.Sqrt(bestDist), how), LogLevel.NORMAL);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! In front of a nest, from here the last bit is a fixed curve
	protected vector NestGate(GZ_NestSpot spot)
	{
		return spot.m_vPos + spot.m_vOut * 2.4 + spot.m_vFree * 0.6 - vector.Up * 0.9;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the bird flutters: a little below the rim, with room for its wings
	protected vector NestPlace(GZ_NestSpot spot)
	{
		return spot.m_vPos + spot.m_vOut * 0.17 + spot.m_vFree * 0.05 - vector.Up * 0.095;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Clear(vector from, vector to)
	{
		m_Trace.Start = from;
		m_Trace.End = to;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		return GetWorld().TraceMove(m_Trace, null) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Like Clear, but the way has to fit the wings: nothing flies where a ball of this size
	//! touches, the same measure the bats of GRAD Zuhak take their rooms with
	protected bool ClearWing(vector from, vector to, float radius)
	{
		m_BallTrace.Start = from;
		m_BallTrace.End = to;
		m_BallTrace.Radius = radius;
		m_BallTrace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_BallTrace.LayerMask = EPhysicsLayerDefs.Projectile;
		return GetWorld().TraceMove(m_BallTrace, null) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	protected void LeaveNest(GZ_FlockBird bird)
	{
		if (bird.m_Nest)
			bird.m_Nest.m_bBusy = false;
		bird.m_Nest = null;
		bird.m_eStunt = GZ_EBirdStunt.NONE;
		bird.m_Target = null;
		bird.m_fStuntWait = m_Rnd.RandFloatXY(15, 50);
	}

	//------------------------------------------------------------------------------------------------
	//! Flight to the point in front of the nest
	protected vector ToNest(GZ_FlockBird bird)
	{
		bird.m_bGlide = false;
		GZ_CurioSpot curio = GZ_CurioSpot.Cast(bird.m_Nest);
		if ((!curio && !m_Nests) || !bird.m_Nest || bird.m_fStunt > 10 || m_fClock < m_fNoLanding)
		{
			LeaveNest(bird);
			return vector.Zero;
		}

		// a nest inside a barn is reached through its opening, until the bird is within
		vector gate;
		if (curio)
			gate = curio.m_vGate;
		else
			gate = NestGate(bird.m_Nest);
		bool throughDoor = false;
		if (bird.m_Nest.m_bInterior && bird.m_Nest.m_vDoor.LengthSq() > 0.01 && vector.Dot(bird.m_vPos - bird.m_Nest.m_vDoor, bird.m_Nest.m_vDoorIn) < 0)
		{
			gate = bird.m_Nest.m_vDoor + bird.m_Nest.m_vDoorIn * 2.5;
			throughDoor = true;
		}
		vector way = gate - bird.m_vPos;
		float far = way.NormalizeSize();
		if (!throughDoor && far < 1.3)
		{
			if (curio && curio.m_bLand)
			{
				// the landed check-out: the bird sits down on the spot and looks around there,
				// and takes off with the others when its rest is over
				curio.m_bBusy = false;
				bird.m_Nest = null;
				bird.m_eStunt = GZ_EBirdStunt.NONE;
				bird.m_fStuntWait = m_Rnd.RandFloatXY(20, 60);
				bird.m_ePerch = GZ_EBirdPerch.GROUND;
				bird.m_Wire = null;
				bird.m_vFace = vector.Zero;
				bird.m_vSeatUp = vector.Up;
				bird.m_bFeast = false;
				m_iSeatGround++;
				bird.m_eState = GZ_EBirdState.LAND;
				bird.m_fTime = 0;
				bird.m_bGlide = false;
				bird.m_vSpot = curio.m_vPos;
				SendBird(bird, GZ_EBirdOrder.LANDS);
				return vector.Zero;
			}
			bird.m_iTurns = 1;
			bird.m_fStunt = 0;
			if (curio)
				bird.m_fHover = m_Rnd.RandFloatXY(2.2, 5.5);
			else
				bird.m_fHover = m_Rnd.RandFloatXY(1.4, 3.6);
			bird.m_vStart = bird.m_vPos;
			bird.m_vStartVel = bird.m_vVel;
			return vector.Zero;
		}
		return Limit((way * Math.Min(4.5 + far * 0.5, bird.m_fCruise) - bird.m_vVel) * 3.5, 26);
	}

	//------------------------------------------------------------------------------------------------
	//! The last two metres, the time at the nest and the start away from it
	protected void AtNest(GZ_FlockBird bird, float dt)
	{
		GZ_NestSpot spot = bird.m_Nest;
		GZ_CurioSpot curio = GZ_CurioSpot.Cast(spot);
		if ((!curio && !m_Nests) || !spot)
		{
			LeaveNest(bird);
			return;
		}

		const float IN = 0.75;
		bool before = bird.m_fStunt < IN;
		bird.m_fStunt += dt;
		bird.m_fAvoid = 0;
		bird.m_vAcc = vector.Zero;
		vector place;
		if (curio)
			place = curio.m_vHover;
		else
			place = NestPlace(spot);
		vector pos;
		if (bird.m_fStunt < IN)
		{
			// from the flight into the hover, without a jump in place or speed
			float t = bird.m_fStunt / IN;
			float t2 = t * t;
			float t3 = t2 * t;
			pos = bird.m_vStart * (2 * t3 - 3 * t2 + 1) + bird.m_vStartVel * (IN * (t3 - 2 * t2 + t)) + place * (3 * t2 - 2 * t3);
		}
		else
		{
			if (before)
			{
				if (!m_sCall.IsEmpty() && m_Rnd.RandFloat01() < 0.6)
					Say(bird, m_sCall, place, true);
				if (m_fDroppingTime > 0)
					GZ_BirdDroppings.Settled(spot.m_vPos + spot.m_vOut * 0.13 - vector.Up * 0.2, m_fDroppingSize, GZ_EBirdDropping.MIXED, 7);
			}

			float time = m_fClock + bird.m_fSeed;
			float ease = Math.Min((bird.m_fStunt - IN) * 2, 1);
			pos = place + vector.Up * (Math.Sin(time * 9) * 0.012 * ease) + spot.m_vOut * (Math.Sin(time * 5.3) * 0.012 * ease) + (vector.Up * spot.m_vOut) * (Math.Sin(time * 3.7) * 0.015 * ease);
			if (bird.m_fStunt > IN + bird.m_fHover || m_fClock < m_fNoLanding)
			{
				// falls away from the wall and turns
				bird.m_vVel = (spot.m_vOut + spot.m_vFree * 0.5 + (vector.Up * spot.m_vOut) * m_Rnd.RandFloatXY(-0.4, 0.4)) * (bird.m_fCruise * 0.6) - vector.Up * 0.8;
				bird.m_vWant = bird.m_vVel;
				bird.m_vPos = pos;
				LeaveNest(bird);
				return;
			}
		}

		if (dt > 0.001)
			bird.m_vVel = (pos - bird.m_vPos) * (1 / dt);
		bird.m_vPos = pos;
		bird.m_fGlide = 0;
		if (bird.m_fGlideSent > 0.03)
			AnimGlide(bird, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! How far a bird wants to be rolled over, in radians, + = to the left
	protected float Roll(GZ_FlockBird bird)
	{
		if (bird.m_eState != GZ_EBirdState.FLY)
			return 0;

		if (bird.m_eStunt == GZ_EBirdStunt.TUMBLE && bird.m_fStunt > ROLL_FROM && bird.m_fStunt < ROLL_FROM + ROLL_TIME)
		{
			// the first swings are slow, then they become quicker. No two go equally far, and it stays on its side for a moment
			float t = bird.m_fStunt - ROLL_FROM;
			float phase = 4.6 * t + 0.6 * t * t + 0.4 * (Math.Sin(t * 2.3 + bird.m_fSeed) - Math.Sin(bird.m_fSeed));
			int swing = Math.Floor(phase / Math.PI);
			float chance = Math.Sin(swing * 12.99 + bird.m_fSeed * 78.23) * 437.58;
			chance -= Math.Floor(chance);
			float wave = Math.Sin(phase);
			wave = wave * (1.4 - 0.4 * wave * wave);
			if (Math.Sin(bird.m_fSeed * 3.7) < 0)
				wave = -wave;
			return wave * ROLL * (0.65 + 0.45 * chance) * Smooth(t / 0.8) * (1 - Smooth((t - ROLL_TIME + 0.55) / 0.55));
		}

		if (bird.m_eStunt == GZ_EBirdStunt.PLUNGE && bird.m_iTurns == 1 && bird.m_fStunt < 1.1)
		{
			float part = bird.m_fStunt / 1.1;
			return part * part * (3 - 2 * part) * Math.PI2;
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! An eagle falls on birds on the ground. They get away, it swings up again
	protected vector Stoop(GZ_FlockBird bird, vector ahead, float ground)
	{
		GZ_FlockBird prey = bird.m_Target;
		bird.m_bGlide = true;
		if (!prey || prey.m_bGone || bird.m_fStunt > 16)
		{
			bird.m_eStunt = GZ_EBirdStunt.NONE;
			bird.m_Target = null;
			return vector.Zero;
		}

		vector way = prey.m_vPos + vector.Up * 3.5 - bird.m_vPos;
		float far = way.NormalizeSize();
		if (far < 32 && bird.m_iTurns > 0)
		{
			bird.m_iTurns = 0;
			ReportRaptor(prey.m_vPos, 45);
		}
		if (far < 9)
		{
			bird.m_eStunt = GZ_EBirdStunt.NONE;
			bird.m_Target = null;
			bird.m_bGlide = false;
			bird.m_fGlideWait = m_Rnd.RandFloatXY(4, 7);
			return ahead * 4 + vector.Up * 14;
		}
		return Limit((way * (m_fCruise * 1.9) - bird.m_vVel) * 1.6, 16);
	}

	//------------------------------------------------------------------------------------------------
	//! A hovering bird first drops lower, then onto the ground. False = nothing seen, on to the next place
	protected bool Pounce(GZ_FlockBird bird)
	{
		if (bird.m_iTurns == 0)
		{
			if (m_Rnd.RandFloat01() < 0.45)
				return false;

			float ground = GroundAt(bird.m_vHover[0], bird.m_vHover[2]);
			bird.m_vHover[1] = ground + Math.Max((bird.m_vHover[1] - ground) * 0.45, 5);
			bird.m_fHover = m_Rnd.RandFloatXY(1.2, 3);
			bird.m_iTurns = 1;
			if (Tells())
				Rpc(RpcDo_Hover, bird.m_iId, bird.m_vHover);
			return true;
		}

		bird.m_iTurns = 0;
		vector spot = PickGround(bird, bird.m_vPos, 2.5);
		// not onto roofs and into bushes
		if (Math.AbsFloat(spot[1] - GroundAt(spot[0], spot[2])) > 0.15)
			return false;

		bird.m_ePerch = GZ_EBirdPerch.GROUND;
		bird.m_Wire = null;
		if (bird.m_Nest)
		{
			bird.m_Nest.m_bBusy = false;
			bird.m_Nest = null;
		}
		bird.m_vFace = vector.Zero;
		bird.m_vSeatUp = vector.Up;
		bird.m_vSpot = spot;
		bird.m_eStunt = GZ_EBirdStunt.STOOP;
		bird.m_fStunt = 0;
		bird.m_eState = GZ_EBirdState.LAND;
		bird.m_fTime = 0;
		bird.m_fDown = 0.9;
		SendBird(bird, GZ_EBirdOrder.LANDS);
		ReportRaptor(spot, 25);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void ReportRaptor(vector pos, float radius)
	{
		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (flock && flock.m_bShown && flock.Has(GZ_EBirdHabit.PREY))
				flock.Fright(pos, radius, "bird of prey");
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Crows and swallows do not put up with a bird of prey: some of them go up and chase it
	protected void CheckRaptors()
	{
		if (m_fClock < m_fRaptorWait || m_fClock < m_fNoLanding)
			return;

		foreach (GZ_BirdFlock flock : s_aFlocks)
		{
			if (!flock || flock == this || !flock.m_bShown || (flock.m_eStyle != GZ_EBirdStyle.SOAR && !flock.Has(GZ_EBirdHabit.STRIKE)))
				continue;

			foreach (GZ_FlockBird raptor : flock.m_aBirds)
			{
				if (raptor.m_eState != GZ_EBirdState.FLY || raptor.m_eStunt != GZ_EBirdStunt.NONE || m_fClock < raptor.m_fDodge)
					continue;

				int called = 0;
				foreach (GZ_FlockBird bird : m_aBirds)
				{
					if (called >= 3 || bird.m_bFeast || bird.m_eStunt != GZ_EBirdStunt.NONE || vector.DistanceSq(bird.m_vPos, raptor.m_vPos) > 12100)
						continue;

					if (bird.m_eState == GZ_EBirdState.GROUND && bird.m_fTime > 4)
						bird.m_fTimer = m_Rnd.RandFloatXY(0.1, 2);
					else if (bird.m_eState != GZ_EBirdState.FLY)
						continue;

					bird.m_eStunt = GZ_EBirdStunt.MOB;
					bird.m_fStunt = 0;
					bird.m_Target = raptor;
					bird.m_TargetFlock = flock;
					SendStunt(bird);
					called++;
				}
				if (called == 0)
					continue;

				raptor.m_fDodge = m_fClock + 90;
				m_fRaptorWait = m_fClock + m_Rnd.RandFloatXY(60, 160);
				if (m_fCallPause > 0)
					m_fCallWait = 0;
				if (m_bLog)
					Print(string.Format("[GZ_BirdFlock] %1 birds chase a bird of prey", called), LogLevel.NORMAL);
				return;
			}
		}
		m_fRaptorWait = m_fClock + 3;
	}

	//------------------------------------------------------------------------------------------------
	//! Follows a bird of prey and swoops at it from above, again and again
	protected vector Mob(GZ_FlockBird bird)
	{
		GZ_FlockBird raptor = bird.m_Target;
		bird.m_bGlide = false;
		if (!raptor || raptor.m_bGone || raptor.m_eState != GZ_EBirdState.FLY || bird.m_fStunt > 18 + bird.m_fLead * 14 || vector.DistanceXZ(bird.m_vPos, m_vHome) > m_fRoam + 160)
		{
			bird.m_eStunt = GZ_EBirdStunt.NONE;
			bird.m_Target = null;
			bird.m_fTime = 0;
			return vector.Zero;
		}

		float swing = Math.Sin(bird.m_fStunt * 1.7 + bird.m_fSeed);
		vector course = raptor.m_vVel;
		course[1] = 0;
		course.Normalize();
		vector aim = raptor.m_vPos + vector.Up * (2.2 + 2 * swing) - course * 1.2 + Turned(course, Math.PI * 0.5) * (2 * Math.Sin(bird.m_fStunt * 0.9 + bird.m_fSeed * 3));
		vector way = aim - bird.m_vPos;
		if (vector.DistanceSq(bird.m_vPos, raptor.m_vPos) < 5 && raptor.m_vFlee.LengthSq() < 1)
		{
			// the big one turns aside and has to beat its wings
			vector away = raptor.m_vPos - bird.m_vPos;
			away[1] = -0.3;
			away.Normalize();
			raptor.m_vFlee = away * 5;
			raptor.m_bGlide = false;
			raptor.m_fGlideWait = 1.5;
			if (m_fCallPause > 0)
				Say(bird, m_sCall, bird.m_vPos, true);
		}
		vector want = raptor.m_vVel + way * 1.3;
		return Limit((Limit(want, m_fCruise * 1.45) - bird.m_vVel) * 2.6, 16);
	}

	//------------------------------------------------------------------------------------------------
	//! The person they mob, resolved on this machine
	protected IEntity MobWho()
	{
		IEntity person;
		PlayerManager players = GetGame().GetPlayerManager();
		if (m_iMobWho > 0 && players)
			person = players.GetPlayerControlledEntity(m_iMobWho);

		if (!person && GZ_BirdPeople.s_aAll)
		{
			// not a player, or he has gone: the nearest of the people to where they last saw him
			float least = 2500;
			foreach (IEntity one : GZ_BirdPeople.s_aAll)
			{
				if (!one)
					continue;
				float gap = vector.DistanceSqXZ(one.GetOrigin(), m_vMobAt);
				if (gap < least)
				{
					least = gap;
					person = one;
				}
			}
		}

		if (person)
			m_vMobAt = person.GetOrigin();
		return person;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the person they mob is now, on this machine. vector.Zero when there is none
	protected vector MobAt()
	{
		IEntity person = MobWho();
		if (!person)
			return m_vMobAt;

		return m_vMobAt;
	}

	//------------------------------------------------------------------------------------------------
	//! One of them strikes at his head as it flies past. It hurts, and it can make him bleed
	protected void MobStrike(GZ_FlockBird bird)
	{
		IEntity person = MobWho();
		if (!person)
			return;

		SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.GetDamageManager(person);
		if (!dmg || dmg.GetState() == EDamageState.DESTROYED)
			return;

		bird.m_fMobHit = m_fClock + m_Rnd.RandFloatXY(2.5, 4.5);
		dmg.DamageRandomHitZones(m_fMobDamage, EDamageType.MELEE, Instigator.CreateInstigator(this));
		MobHitMark(person);
		if (m_bLog)
			Print(string.Format("[GZ_BirdFlock] mob strike, %1 HP", m_fMobDamage), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! The player they have struck gets a red vignette on his screen: his machine is told,
	//! or it is shown here at once when this machine is his (single player)
	protected void MobHitMark(IEntity person)
	{
		PlayerManager players = GetGame().GetPlayerManager();
		if (!players)
			return;

		int who = players.GetPlayerIdFromControlledEntity(person);
		if (who <= 0)
			return;

		if (Tells())
			Rpc(RpcDo_MobHit, who);
		else if (who == SCR_PlayerController.GetLocalPlayerId())
			GZ_BirdVignette.Flash();
	}

	//------------------------------------------------------------------------------------------------
	//! Swoops at the head of whoever has attacked them, again and again, and wounds him
	protected vector MobPerson(GZ_FlockBird bird)
	{
		bird.m_bGlide = false;
		vector at = MobAt();
		if (at == vector.Zero || bird.m_fStunt > 22 + bird.m_fLead * 12 || vector.DistanceXZ(bird.m_vPos, m_vHome) > m_fRoam + 160)
		{
			bird.m_eStunt = GZ_EBirdStunt.NONE;
			bird.m_fTime = 0;
			return vector.Zero;
		}

		float swing = Math.Sin(bird.m_fStunt * 1.7 + bird.m_fSeed);
		vector aim = at + vector.Up * (1.5 + 0.7 * swing) + Turned(bird.m_vForward, Math.PI * 0.5) * (2 * Math.Sin(bird.m_fStunt * 0.9 + bird.m_fSeed * 3));
		vector way = aim - bird.m_vPos;
		// one screech per close pass, and one every few seconds besides, so the attack is heard coming
		if (m_fCallPause > 0 && m_fClock > bird.m_fMobCall)
		{
			bool close = vector.DistanceSq(bird.m_vPos, at) < 16;
			if (close || vector.DistanceSq(bird.m_vPos, m_vCamera) < MOB_CALL_REACH * MOB_CALL_REACH)
			{
				float heard = Say(bird, m_sCall, bird.m_vPos, true);
				float gap = Math.Max(heard, 1) + m_Rnd.RandFloatXY(1.5, 4);
				if (close)
					gap = Math.Max(heard, 1) + m_Rnd.RandFloatXY(0.5, 2);
				bird.m_fMobCall = m_fClock + gap;
			}
			else
			{
				bird.m_fMobCall = m_fClock + 1;
			}
		}
		if (m_bMaster && m_fMobDamage > 0 && bird.m_fStunt > 1.5 && m_fClock > bird.m_fMobHit && vector.DistanceSq(bird.m_vPos, at) < 2.25)
			MobStrike(bird);

		// a person walks, he does not fly: no course to match, only close passes over his head
		vector want = way * 1.3 + vector.Up * 1.2;
		return Limit((Limit(want, m_fCruise * 1.45) - bird.m_vVel) * 2.6, 16);
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody has attacked them. They know who it was, and the next ones go at him
	protected void MobAngry(IEntity shooter, vector pos)
	{
		vector at = pos;
		int who = 0;
		if (shooter)
		{
			at = shooter.GetOrigin();
			PlayerManager players = GetGame().GetPlayerManager();
			if (players)
				who = players.GetPlayerIdFromControlledEntity(shooter);
		}

		if (at == vector.Zero)
			return;

		m_iMobWho = who;
		m_vMobAt = at;
		m_fMobWait = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! One of them has been killed by somebody. They keep at him until too many of their own have died
	protected void MobDead(IEntity shooter, vector pos)
	{
		if (m_fClock > m_fMobGrudge)
			m_iMobDeaths = 0;
		m_iMobDeaths++;
		m_fMobGrudge = m_fClock + MOB_GRUDGE;

		if (m_iMobDeaths > Math.MaxInt(m_iMobPatience, 0))
		{
			MobKeepAway();
			return;
		}

		MobAngry(shooter, pos);
	}

	//------------------------------------------------------------------------------------------------
	//! Too many have died: they give up on him and stay away from him for a long while
	protected void MobKeepAway()
	{
		if (m_bLog)
			Print(string.Format("[GZ_BirdFlock] %1 of them have died: they keep away from him", m_iMobDeaths), LogLevel.NORMAL);

		m_iMobWho = 0;
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_eStunt == GZ_EBirdStunt.MOB_PERSON)
			{
				SetFree(bird);
				SendStunt(bird);
			}

			bird.m_fFright = m_fClock;
			vector away = bird.m_vPos - m_vMobAt;
			away[1] = 0;
			if (away.LengthSq() < 0.01)
				away = bird.m_vForward;
			away[1] = 0;
			away.Normalize();
			bird.m_vFlee = away * 9;
		}

		m_vDanger = m_vMobAt;
		m_fLastFright = m_fClock;
		m_fNoLanding = m_fClock + 240;
		if (m_eStyle == GZ_EBirdStyle.FLOCK && !m_bOwnRhythm)
			NewGoal(Away(GoalAt(m_fClock)), m_fClock);
		if (Tells())
			Rpc(RpcDo_Fright, m_vMobAt, 300);
	}

	//------------------------------------------------------------------------------------------------
	//! A shot rings out close by: the ones that swoop at him break off and flee, and while he
	//! keeps shooting no new ones dare. Only the server does this, the others hear of it.
	protected void MobScared(vector pos, float radius)
	{
		bool broken = false;
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_eStunt != GZ_EBirdStunt.MOB_PERSON || vector.DistanceSq(bird.m_vPos, pos) > radius * radius)
				continue;

			SetFree(bird);
			SendStunt(bird);
			vector away = bird.m_vPos - pos;
			away[1] = 0;
			if (away.LengthSq() < 0.01)
				away = bird.m_vForward;
			away[1] = 0;
			away.Normalize();
			bird.m_vFlee = away * 9;
			broken = true;
		}

		// the one they go at stands near the shot: they stay off him while he shoots
		bool atTarget = m_vMobAt != vector.Zero && vector.DistanceSq(m_vMobAt, pos) <= radius * radius;
		if (!broken && !atTarget)
			return;

		m_fMobShot = m_fClock;
		if (broken && m_bLog)
			Print("[GZ_BirdFlock] a shot rings out: they break off the attack", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Sends a few of them at whoever has attacked them, while he is near and they still dare
	protected void CheckMobPeople()
	{
		if (m_aBirds.IsEmpty() || m_fClock < m_fMobWait || m_fClock > m_fMobGrudge || m_iMobDeaths > Math.MaxInt(m_iMobPatience, 0) || m_fClock - m_fMobShot < MOB_SHOT_SCARED)
			return;

		vector at = MobAt();
		if (at == vector.Zero || vector.DistanceXZ(at, m_vHome) > m_fRoam + 120)
			return;

		int called = 0;
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (called >= 3 || bird.m_bFeast || bird.m_eStunt != GZ_EBirdStunt.NONE || bird.m_eState == GZ_EBirdState.LAND)
				continue;

			if (bird.m_eState == GZ_EBirdState.GROUND && bird.m_fTime > 4)
				bird.m_fTimer = m_Rnd.RandFloatXY(0.1, 2);
			else if (bird.m_eState != GZ_EBirdState.FLY)
				continue;

			bird.m_eStunt = GZ_EBirdStunt.MOB_PERSON;
			bird.m_fStunt = 0;
			SendStunt(bird);
			called++;
		}

		if (called > 0)
			m_fMobWait = m_fClock + m_Rnd.RandFloatXY(9, 16);
	}

	//------------------------------------------------------------------------------------------------
	//! Glides from place to place along the slopes, always close above the ground
	protected vector Contour(GZ_FlockBird bird, float ground)
	{
		vector pos = bird.m_vPos;
		vector vel = bird.m_vVel;
		vector course = GoalAt(m_fClock) - pos;
		course[1] = 0;
		if (course.NormalizeSize() < 50)
			course = Turned(course, 1.4);
		vector want = (course * bird.m_fCruise - vel) * 0.7;

		float top = ground;
		for (int i = 1; i <= 3; i++)
		{
			top = Math.Max(top, GroundAt(pos[0] + vel[0] * i * 1.7, pos[2] + vel[2] * i * 1.7));
		}
		float swell = 0.5 - 0.5 * Math.Cos((m_fClock + bird.m_fSeed) / 70.0 * Math.PI2);
		float rise = top + m_fMinHeight + (m_fMaxHeight - m_fMinHeight) * 0.35 * swell - pos[1];
		want[1] = Math.Clamp(rise * 0.25, -2.5, 4.5) - vel[1] * 0.9;
		bird.m_bGlide = rise < 7 && Math.Sin((m_fClock + bird.m_fSeed) * 0.31) > -0.93;
		return Limit(want, m_fMaxTurn + 2);
	}

	//------------------------------------------------------------------------------------------------
	//! Up in circles with a bone, lets go, and sails down after it
	protected vector Carry(GZ_FlockBird bird, float ground)
	{
		vector pos = bird.m_vPos;
		vector vel = bird.m_vVel;
		if (!m_Bone || bird.m_fStunt > 120)
		{
			bird.m_eStunt = GZ_EBirdStunt.NONE;
			return vector.Zero;
		}

		vector inward = bird.m_vPlace - pos;
		inward[1] = 0;
		float far = inward.NormalizeSize();
		float radius = bird.m_fCruise * bird.m_fCruise / m_fMaxTurn;
		vector course = Turned(inward, Math.PI * 0.5) + inward * Math.Clamp((far - radius) / radius * 1.6, -1.2, 2.5);
		course.Normalize();
		vector want = (course * bird.m_fCruise - vel) * 0.8;
		if (bird.m_iTurns > 0)
		{
			bird.m_bGlide = false;
			want[1] = 2.8 - vel[1];
			if (pos[1] > ground + 48)
			{
				bird.m_iTurns = 0;
				bird.m_fLetGo = bird.m_fStunt;
				m_bBoneFalls = true;
				m_vBoneVel = vel;
				if (m_bLog)
					Print("[GZ_BirdFlock] a bone falls", LogLevel.NORMAL);
			}
		}
		else
		{
			bird.m_bGlide = true;
			want[1] = -3.2 - vel[1];
			if (m_bMaster && !m_bBoneFalls && pos[1] < ground + 26)
			{
				if (m_SitResource && m_fClock > m_fNoLanding)
				{
					bird.m_eState = GZ_EBirdState.LAND;
					bird.m_fTime = 0;
					bird.m_ePerch = GZ_EBirdPerch.GROUND;
					bird.m_vSeatUp = vector.Up;
					bird.m_vFace = vector.Zero;
					bird.m_vSpot = PickGround(bird, m_Bone.GetOrigin(), 0.6);
					SendBird(bird, GZ_EBirdOrder.LANDS);
				}
				else
				{
					bird.m_eStunt = GZ_EBirdStunt.NONE;
				}
			}
		}
		return Limit(want, m_fMaxTurn + 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void CreateBone()
	{
		Resource model = Resource.Load(m_sBone);
		if (!model || !model.IsValid())
		{
			Print("[GZ_BirdFlock] model of the bone not found: " + m_sBone, LogLevel.WARNING);
			m_sBone = "";
			return;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = m_vHome;
		m_Bone = GetGame().SpawnEntity(GenericEntity, GetWorld(), params);
		if (m_Bone)
			m_Bone.SetObject(model.GetResource().ToVObject(), "");
	}

	//! The bone lies this far below the middle of the feet (m, bird of scale 1)
	protected static const float BONE_BELOW = 0.008;
	//! Legs that hold a bone: directions of shin, shaft and foot (degrees, 0 = down, 90 = ahead) against the legs as the flying
	//! animation tucks them in: about 65 and 37 degrees further back than asked for
	protected static const float BILL = 0.05;           // m at scale 1: corner of the mouth above the food when the tip of the bill is in it
	protected float m_fTearStep;
	protected static const float ROUSE = 0.75;          // s a bird shakes itself after combing its feathers
	protected static const float LAUNCH_TURN = 1.2;     // rad the way of a starting bird leads its body at most
	protected static const float AIR_TURN = 6.5;        // rad/s at scale 1, how fast a body turns in the air at most
	protected static const float STEEPEST = 1.45;       // rad, steepest climb and dive of the body
	protected static const float CARRY_SHIN = -68;
	protected static const float CARRY_SHAFT = 48;
	protected static const float CARRY_SOLE = 70;
	//! One foot holds the bone in front of the other (degrees between the legs), toes closed around it
	protected static const float CARRY_APART = 16;
	protected static const float CARRY_GRIP = 62;

	//------------------------------------------------------------------------------------------------
	//! The bone hangs below the bird that carries it, or falls, or lies on the ground
	protected void MoveBone(float dt)
	{
		vector mat[4];
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (!Carries(bird) || !bird.m_Entity || !bird.m_Pose)
				continue;

			bird.m_Entity.GetWorldTransform(mat);
			vector hold = bird.m_Pose.m_Legs.Held(bird.m_Entity).Multiply4(mat);
			mat[0].Normalize();
			mat[1].Normalize();
			mat[2].Normalize();
			mat[3] = hold - mat[1] * (BONE_BELOW * bird.m_fScale);
			m_Bone.SetWorldTransform(mat);
			m_Bone.Update();
			return;
		}
		if (!m_bBoneFalls)
			return;

		m_vBoneVel = m_vBoneVel * (1.0 - 0.12 * dt) - vector.Up * (9.81 * dt);
		m_Bone.GetWorldTransform(mat);
		vector pos = mat[3] + m_vBoneVel * dt;
		vector spin[3];
		Math3D.AnglesToMatrix(Vector(310 * dt, 170 * dt, 0), spin);
		vector turned[3];
		vector now[3];
		for (int i = 0; i < 3; i++)
		{
			now[i] = mat[i];
		}
		Math3D.MatrixMultiply3(now, spin, turned);
		float ground = GroundAt(pos[0], pos[2]) + 0.03;
		if (pos[1] < ground)
		{
			pos[1] = ground;
			m_vBoneVel[1] = -m_vBoneVel[1] * 0.3;
			m_vBoneVel = m_vBoneVel * 0.45;
			if (m_vBoneVel.Length() < 1)
			{
				m_bBoneFalls = false;
				Math3D.AnglesToMatrix(Vector(m_Rnd.RandFloatXY(0, 360), 0, 0), turned);
			}
		}
		for (int k = 0; k < 3; k++)
		{
			mat[k] = turned[k];
		}
		mat[3] = pos;
		m_Bone.SetWorldTransform(mat);
		m_Bone.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! Flap or glide, from what is asked of the bird
	protected void ChooseWings(GZ_FlockBird bird, float need, float speed)
	{
		if (bird.m_bGlide)
		{
			if (bird.m_fGlideWait <= 0 || need > GLIDE_BREAK || speed < bird.m_fCruise * 0.8 || bird.m_fAvoid > 0)
			{
				bird.m_bGlide = false;
				bird.m_fGlideWait = m_Rnd.RandFloatXY(0.6, 1.4) * 0.9 * (1.0 - m_fGlideShare) / Math.Max(m_fGlideShare, 0.01);
			}
			return;
		}

		if (m_fGlideShare <= 0 || bird.m_fGlideWait > 0 || need > GLIDE_START || bird.m_fAvoid > 0)
			return;

		if (bird.m_vVel[1] < 0.6 && speed > bird.m_fCruise * 0.93)
		{
			bird.m_bGlide = true;
			bird.m_fGlideWait = m_Rnd.RandFloatXY(0.5, 1.3);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The nearest birds in the air, up to NEIGHBOURS, into m_aNear and m_aNearDist (squared distance)
	protected void FindNeighbours(GZ_FlockBird bird)
	{
		m_aNear.Clear();
		m_aNearDist.Clear();
		vector pos = bird.m_vPos;
		float sight = SIGHT * SIGHT;
		foreach (GZ_FlockBird other : m_aBirds)
		{
			if (other == bird || other.m_eState == GZ_EBirdState.GROUND)
				continue;

			float d = vector.DistanceSq(other.m_vPos, pos);
			if (d > sight)
				continue;

			int count = m_aNear.Count();
			if (count == NEIGHBOURS)
			{
				if (d >= m_aNearDist[count - 1])
					continue;

				m_aNear.Remove(count - 1);
				m_aNearDist.Remove(count - 1);
				count--;
			}

			int at = count;
			while (at > 0 && m_aNearDist[at - 1] > d)
			{
				at--;
			}
			m_aNear.InsertAt(other, at);
			m_aNearDist.InsertAt(d, at);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! On a wire or pole it can look to both sides: it takes the one it is flying to, so it does not have to turn round afterwards
	protected void FaceAhead(GZ_FlockBird bird, vector velocity)
	{
		if (bird.m_ePerch == GZ_EBirdPerch.GROUND || bird.m_vFace.LengthSq() < 0.5 || vector.Dot(bird.m_vFace, velocity) >= 0)
			return;

		bird.m_vSpot = bird.m_vSpot + bird.m_vFace * (2 * m_fFootAhead * bird.m_fScale);
		bird.m_vFace = -bird.m_vFace;
	}

	//------------------------------------------------------------------------------------------------
	//! Last bit of the landing on a curve that ends exactly on the spot
	protected void Touchdown(GZ_FlockBird bird)
	{
		float u = Math.Min(bird.m_fTime / bird.m_fDown, 1);
		float u2 = u * u;
		float u3 = u2 * u;
		vector pos = bird.m_vStart * (2 * u3 - 3 * u2 + 1);
		pos = pos + bird.m_vStartVel * (u3 - 2 * u2 + u);
		pos = pos + bird.m_vSpot * (3 * u2 - 2 * u3);
		pos = pos + vector.Up * ((u3 - u2) * -0.4 * bird.m_fDown);

		vector slope = bird.m_vStart * (6 * u2 - 6 * u) + bird.m_vStartVel * (3 * u2 - 4 * u + 1) + bird.m_vSpot * (6 * u - 6 * u2);
		bird.m_vVel = slope * (1.0 / bird.m_fDown);
		bird.m_vAcc = vector.Zero;
		bird.m_vPos = pos;
		if (u < 1)
			return;

		bird.m_vPos = bird.m_vSpot;
		bird.m_vVel = vector.Zero;
		bird.m_vFlee = vector.Zero;
		bird.m_eState = GZ_EBirdState.GROUND;
		bird.m_fTime = 0.001;       // not 0: that is a bird that has been sitting there from the start
		bird.m_vFeed = bird.m_vSpot;
		bird.m_bTerrain = bird.m_ePerch == GZ_EBirdPerch.GROUND && Math.AbsFloat(bird.m_vSpot[1] - GroundAt(bird.m_vSpot[0], bird.m_vSpot[2])) < 0.12;
		bird.m_fStay = m_fGroundTime * m_Rnd.RandFloatXY(0.3, 1.7);
		if (bird.m_ePerch == GZ_EBirdPerch.NEST)
		{
			bird.m_fStay = Math.Max(bird.m_fStay * 1.45, m_Rnd.RandFloatXY(25, 70));
			if (m_fDroppingTime > 0 && bird.m_Nest)
				GZ_BirdDroppings.Settled(bird.m_Nest.m_vPos + bird.m_Nest.m_vOut * 0.25 - vector.Up * 0.15, m_fDroppingSize, m_eDropping, 5);
		}
		if (bird.m_bFeast)
			bird.m_fStay = m_fCarrionTime * m_Rnd.RandFloatXY(0.6, 1.5);
		else if (bird.m_eStunt == GZ_EBirdStunt.CARRY)
			bird.m_fStay = m_Rnd.RandFloatXY(20, 45);
		else if (bird.m_eStunt == GZ_EBirdStunt.STOOP || bird.m_eStunt == GZ_EBirdStunt.SALLY)
			bird.m_fStay = m_Rnd.RandFloatXY(3, 8);
		if (bird.m_eStunt == GZ_EBirdStunt.BACK || bird.m_eStunt == GZ_EBirdStunt.CARRY)
			bird.m_eStunt = GZ_EBirdStunt.NONE;
		if (bird.m_vFace.LengthSq() < 0.5)
		{
			vector level = bird.m_vForward;
			level[1] = 0;
			bird.m_vFace = level.Normalized();
		}
		bird.m_fAct = 0;
		if (m_eStyle == GZ_EBirdStyle.RUNNER)
			m_vLandCentre = bird.m_vSpot;
		float landReach = Math.Min(m_fWingsReach, 9.0);
		if (IsLargeWings())
			landReach = Math.Max(m_fWingsReach, 32.0);
		if (landReach > 0 && m_fClock - m_fLastLandSound > 6 && vector.DistanceSq(bird.m_vPos, m_vCamera) <= landReach * landReach)
		{
			m_fLastLandSound = m_fClock;
			PlayAt("SOUND_FLOCK_LAND", bird.m_vPos, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Turns the bird into its course, banks it in curves and moves the model
	protected void Place(GZ_FlockBird bird, float dt)
	{
		if (!bird.m_Entity)
		{
			// without a model only the direction counts
			vector course = bird.m_vVel;
			if (bird.m_eState == GZ_EBirdState.GROUND)
				course = bird.m_vFace;
			if (course.LengthSq() > 0.01)
				bird.m_vForward = course.Normalized();
			return;
		}

		vector forward = bird.m_vVel;
		vector up = vector.Up;
		if (bird.m_eState == GZ_EBirdState.FLY || bird.m_eState == GZ_EBirdState.LAND)
		{
			// bank as an aircraft does: gravity and the sideways pull add up
			vector side = bird.m_vAcc;
			side[1] = 0;
			up = vector.Up * 9.81 + Limit(side, 14);
			up.Normalize();
		}
		else
		{
			// taking off and landing: nearly level, no nose dive
			if (bird.m_eState == GZ_EBirdState.TAKEOFF && bird.m_fTime > 0.12)
			{
				vector pull = bird.m_vAcc;
				pull[1] = 0;
				up = vector.Up * 9.81 + Limit(pull, 7);
				up.Normalize();
			}
			forward[1] = Math.Clamp(forward[1], -1, 2) * 0.5;
			if (bird.m_eState == GZ_EBirdState.TOUCHDOWN && bird.m_vFace.LengthSq() > 0.5)
			{
				// turns in the air into the direction in which it will sit
				float turned = Smooth((bird.m_fTime / bird.m_fDown - 0.1) / 0.6);
				vector flatly = Vector(forward[0], 0, forward[2]);
				if (flatly.LengthSq() < 0.05)
					flatly = Vector(bird.m_vForward[0], 0, bird.m_vForward[2]);
				flatly.Normalize();
				float round = Math.Atan2(vector.Dot(vector.Up * flatly, bird.m_vFace), vector.Dot(flatly, bird.m_vFace));
				forward = Turned(flatly, round * turned) + vector.Up * forward[1];
			}
			float rear = Rear(bird) * Math.DEG2RAD;
			if (rear > 0)
			{
				forward[1] = 0;
				if (forward.LengthSq() < 0.1)
					forward = Vector(bird.m_vForward[0], 0, bird.m_vForward[2]);
				forward.Normalize();
				forward = forward * Math.Cos(rear) + vector.Up * Math.Sin(rear);
			}
		}

		if (bird.m_eState == GZ_EBirdState.GROUND)
		{
			forward = bird.m_vFace;
			up = bird.m_vSeatUp;
		}
		else if (m_eStyle == GZ_EBirdStyle.HOVER && bird.m_eState == GZ_EBirdState.FLY && forward.LengthSq() < 9)
		{
			// standing in the air: against the wind, body up
			float wind = m_iUsedSeed;
			forward = Vector(Math.Sin(wind), 0.35, Math.Cos(wind));
		}

		else if (bird.m_eStunt == GZ_EBirdStunt.NEST && bird.m_iTurns < 2 && bird.m_Nest && bird.m_fStunt > 0.4)
		{
			// beak to the rim, body steep
			forward = vector.Up * 0.75 - bird.m_Nest.m_vOut;
			up = vector.Up;
		}

		if (forward.LengthSq() < 0.3)
		{
			forward = bird.m_vForward;
			forward[1] = 0;
		}
		forward.Normalize();

		float jump = 0;
		bool walks = bird.m_eAct == GZ_EBirdAct.WALK && !TurnsFirst(bird) || bird.m_eAct == GZ_EBirdAct.RUN || bird.m_eAct == GZ_EBirdAct.BATHE;
		if (bird.m_eState == GZ_EBirdState.GROUND && bird.m_fTime > 1 && bird.m_bFolded && !walks && bird.m_ePerch != GZ_EBirdPerch.WIRE && !IsHopping(bird))
		{
			jump = TurnOnSpot(bird, forward, dt);
		}
		else if (bird.m_eState == GZ_EBirdState.GROUND && bird.m_fTime > 1)
		{
			bird.m_fTurn = -1;
			bird.m_Pose.m_Legs.m_vAim = vector.Zero;
			// on its feet it turns in small steps, big birds slower than small ones
			float angle = Math.Atan2(vector.Dot(vector.Up * bird.m_vForward, forward), vector.Dot(bird.m_vForward, forward));
			float most = 4.2 * dt / Math.Max(Math.Sqrt(bird.m_fScale), 0.6);
			if (Math.AbsFloat(angle) > most)
				forward = Turned(bird.m_vForward, Math.Clamp(angle * Ease(9, dt), -most, most));
			else
				forward = bird.m_vForward + (forward - bird.m_vForward) * Ease(9, dt);
			bird.m_vForward = forward;
		}
		else
		{
			// a turn that the take-off cut short must not go on after the next landing
			if (bird.m_fTurn >= 0)
			{
				bird.m_fTurn = -1;
				bird.m_Pose.m_Legs.m_vAim = vector.Zero;
			}
			bird.m_vForward = TurnedTo(bird, forward, dt);
		}
		float swing = 7;
		if (bird.m_eState == GZ_EBirdState.GROUND && bird.m_eAct == GZ_EBirdAct.BATHE)
			swing = 60;
		bird.m_vUp = bird.m_vUp + (up - bird.m_vUp) * Ease(swing, dt);
		if (bird.m_vForward.LengthSq() < 0.01)
			bird.m_vForward = forward;

		vector mat[4];
		vector top = bird.m_vUp.Normalized();
		if (bird.m_eState != GZ_EBirdState.GROUND)
		{
			if (bird.m_fSink != 0)
				bird.m_fSink -= bird.m_fSink * Ease(10, dt);        // below 0: the slope carried it higher
			// only the sideways part banks it, the less the steeper it climbs or dives: otherwise it would flip over
			vector course = bird.m_vForward;
			course.Normalize();
			course[1] = 0;
			float level = course.Length();
			course.Normalize();
			vector wing = vector.Up * course;
			top = vector.Up * Math.Max(top[1], 0.2) + wing * (vector.Dot(top, wing) * level);
			top.Normalize();
		}
		if (bird.m_fShake != 0)
			top = top + (vector.Up * bird.m_vForward.Normalized()) * bird.m_fShake;
		vector ahead = bird.m_vForward.Normalized();
		vector middle = vector.Zero;
		float roll = Rolled(bird, dt);
		if (roll != 0)
		{
			vector upright = (top - ahead * vector.Dot(top, ahead)).Normalized();
			vector left = ahead * upright;
			top = upright * Math.Cos(roll) + left * Math.Sin(roll);
			// around the middle of the body, not around the feet
			vector chest;
			if (BonePos(bird, "Chest", chest))
				middle = (upright - top) * (chest[1] * bird.m_fScale);
			// the nose follows the lower wing and sinks
			ahead = (ahead + left * (0.3 * Math.Sin(roll)) - vector.Up * (0.14 * (1 - Math.Cos(roll)))).Normalized();
		}
		if (bird.m_fNose > 0)
		{
			if (bird.m_eState != GZ_EBirdState.GROUND)
				bird.m_fNose -= bird.m_fNose * Ease(11, dt);
			if (bird.m_fNose < 0.3 || bird.m_eState == GZ_EBirdState.GROUND && bird.m_fTimer < 0)
				bird.m_fNose = 0;
			float dip = bird.m_fNose * Math.DEG2RAD;
			vector over = (top - ahead * vector.Dot(top, ahead)).Normalized();
			top = over * Math.Cos(dip) + ahead * Math.Sin(dip);
			ahead = ahead * Math.Cos(dip) - over * Math.Sin(dip);
		}
		Math3D.DirectionAndUpMatrix(ahead, top, mat);
		float size = bird.m_fScale * (1 + 0.08 * bird.m_fFluff);
		mat[0] = mat[0] * size;
		mat[1] = mat[1] * size;
		mat[2] = mat[2] * size;
		mat[3] = bird.m_vPos + middle + vector.Up * (jump - bird.m_fSink);
		bird.m_Entity.SetWorldTransform(mat);
		bird.m_Entity.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! How far it is rolled over now. A body has weight: it follows the wish a little later, also when the flight is broken off.
	//! The wing on the side it rolls to is drawn in, the other one lifts
	protected float Rolled(GZ_FlockBird bird, float dt)
	{
		float want = Roll(bird);
		if (bird.m_eState == GZ_EBirdState.GROUND || bird.m_eState == GZ_EBirdState.TOUCHDOWN)
			bird.m_fRolled = 0;
		float before = bird.m_fRolled;
		// once around is the same as upright
		if (want < 1 && before > 4)
			before -= Math.PI2;
		if (want == 0 && before == 0 && bird.m_fTuck == 0)
		{
			bird.m_fRolled = 0;
			return 0;
		}

		bird.m_fRolled = before + (want - before) * Ease(16, dt);
		if (want == 0 && Math.AbsFloat(bird.m_fRolled) < 0.01)
			bird.m_fRolled = 0;
		float rate = 0;
		if (dt > 0.001)
			rate = Math.Clamp((bird.m_fRolled - before) / dt / 9, -1, 1);
		bird.m_fTuck += (rate - bird.m_fTuck) * Ease(14, dt);
		if (bird.m_fRolled == 0 && Math.AbsFloat(bird.m_fTuck) < 0.02)
			bird.m_fTuck = 0;
		float tuck = Math.AbsFloat(bird.m_fTuck);
		bird.m_Pose.m_vArm = Vector(0, 0, 13 * tuck);
		bird.m_Pose.m_vHand = Vector(0, 0, 26 * tuck);
		bird.m_Pose.m_fUneven = 0;
		if (tuck > 0)
			bird.m_Pose.m_fUneven = 0.9 * bird.m_fTuck / tuck;
		return bird.m_fRolled;
	}

	//------------------------------------------------------------------------------------------------
	//! The next direction of the body in the air. Heading and pitch turn separately: a mean of two opposite directions would lead over the back
	protected vector TurnedTo(GZ_FlockBird bird, vector to, float dt)
	{
		vector now = bird.m_vForward.Normalized();
		float pitch = Math.Asin(Math.Clamp(now[1], -1, 1));
		float want = Math.Clamp(Math.Asin(Math.Clamp(to[1], -1, 1)), -STEEPEST, STEEPEST);
		vector flat = Vector(now[0], 0, now[2]);
		vector goal = Vector(to[0], 0, to[2]);
		if (flat.LengthSq() < 0.0001)
			flat = goal;
		if (flat.LengthSq() < 0.0001)
			return now;
		flat.Normalize();
		float ease = Ease(9, dt);
		// straight up or down there is no heading: it keeps its own
		if (goal.LengthSq() > 0.02)
		{
			goal.Normalize();
			float round = Math.Atan2(vector.Dot(vector.Up * flat, goal), vector.Dot(flat, goal));
			float most = AIR_TURN * dt / Math.Max(Math.Sqrt(bird.m_fScale), 0.6);
			flat = Turned(flat, Math.Clamp(round * ease, -most, most));
		}
		pitch = Math.Clamp(pitch + (want - pitch) * ease, -STEEPEST, STEEPEST);
		return flat * Math.Cos(pitch) + vector.Up * Math.Sin(pitch);
	}

	//------------------------------------------------------------------------------------------------
	//! Turns a standing bird in steps: the body swings round while one foot after the other is put into the new direction, then a short rest.
	//! Birds that hop do it with little jumps. The head looks there first, see Idle.
	//! \return how high it is above its place (m)
	protected float TurnOnSpot(GZ_FlockBird bird, vector to, float dt)
	{
		GZ_BirdLegs legs = bird.m_Pose.m_Legs;
		if (bird.m_fTurn < 0)
		{
			float angle = Math.Atan2(vector.Dot(vector.Up * bird.m_vForward, to), vector.Dot(bird.m_vForward, to));
			if (Math.AbsFloat(angle) < 0.12)
			{
				bird.m_vForward = bird.m_vForward + (to - bird.m_vForward) * Ease(9, dt);
				if (!legs.IsStepping())
					legs.m_vAim = vector.Zero;
				return 0;
			}

			// a jerk of the head comes first
			bird.m_fTurnWait -= dt;
			if (bird.m_fTurnWait > 0 || legs.IsStepping())
				return 0;

			bird.m_bTurnHop = m_eGait == GZ_EBirdGait.HOP && bird.m_ePerch == GZ_EBirdPerch.GROUND;
			float most = TURN;
			if (bird.m_bTurnHop)
				most = TURN_HOP;
			if (Math.AbsFloat(angle) > most && Math.AbsFloat(angle) < most * 1.4)
				most = Math.AbsFloat(angle) * 0.5;
			bird.m_fTurnAngle = Math.Clamp(angle, -most, most);
			float share = Math.AbsFloat(bird.m_fTurnAngle) / most;
			if (bird.m_bTurnHop)
				bird.m_fTurnTime = 0.13 + 0.05 * bird.m_fScale;
			else
				bird.m_fTurnTime = (0.27 + 0.15 * bird.m_fScale) * (0.65 + 0.35 * share);
			bird.m_vTurnFrom = Vector(bird.m_vForward[0], 0, bird.m_vForward[2]);
			bird.m_vTurnFrom.Normalize();
			bird.m_fTurn = 0;
			if (!bird.m_bTurnHop)
				legs.m_vAim = Turned(bird.m_vTurnFrom, bird.m_fTurnAngle);
		}

		bird.m_fTurn = Math.Min(bird.m_fTurn + dt / bird.m_fTurnTime, 1);
		bird.m_vForward = Turned(bird.m_vTurnFrom, bird.m_fTurnAngle * Smooth(bird.m_fTurn));
		bird.m_bMoved = true;
		float jump = 0;
		if (bird.m_bTurnHop)
		{
			jump = 0.09 * bird.m_fScale * bird.m_fTurn * (1 - bird.m_fTurn);
			legs.Hop(bird.m_fTurn, 0);
		}
		if (bird.m_fTurn >= 1)
		{
			bird.m_fTurn = -1;
			bird.m_fTurnWait = m_Rnd.RandFloatXY(0.02, 0.16);
		}
		return jump;
	}

	//------------------------------------------------------------------------------------------------
	protected void AnimTakeOff(GZ_FlockBird bird)
	{
		if (!bird.m_Anim)
			return;

		if (m_eControl == GZ_EBirdControl.GRAPH)
		{
			// 1 = take off and beat upwards until MovementSpeed changes to 1. It also works out of a landing
			bird.m_Anim.SetIntVariable(bird.m_iVarMove, 0);
			bird.m_Anim.CallCommand(bird.m_iCmdFly, 1, 0);
			bird.m_fSinceUp = 0;
			bird.m_iSignal = 0;
		}
		else
			bird.m_Anim.TakeOff();
	}

	//------------------------------------------------------------------------------------------------
	protected void AnimFly(GZ_FlockBird bird)
	{
		if (!bird.m_Anim)
			return;

		bird.m_fFlyAnim = -1;
		bird.m_fGlideSent = 0;
		if (m_eControl == GZ_EBirdControl.GRAPH)
		{
			bird.m_Anim.SetIntVariable(bird.m_iVarMove, 1);
			bird.m_Anim.SetFloatVariable(bird.m_iVarGlide, 0);
			bird.m_iSignal = 1;
			bird.m_iSignals = 0;
		}
		else
		{
			bird.m_Anim.Flap();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AnimGlide(GZ_FlockBird bird, float amount)
	{
		bird.m_fGlideSent = amount;
		if (!bird.m_Anim)
			return;

		if (m_eControl == GZ_EBirdControl.GRAPH)
			bird.m_Anim.SetFloatVariable(bird.m_iVarGlide, amount);
		else if (amount < 0.05)
			bird.m_Anim.Flap();
		else
			bird.m_Anim.Glide(amount);
	}

	//------------------------------------------------------------------------------------------------
	protected void AnimLand(GZ_FlockBird bird)
	{
		bird.m_fFlyAnim = -1;
		if (m_bLog && !m_bLandLogged && !m_LandBird)
		{
			m_LandBird = bird;
			m_fLandTime = 0;
			m_iLandStep = 0;
			m_fLandWay = 0;
			m_sLandLine = "";
		}

		if (!bird.m_Anim)
			return;

		if (m_eControl == GZ_EBirdControl.GRAPH)
		{
			bird.m_Anim.CallCommand(bird.m_iCmdFly, 0, 0);
			bird.m_Anim.SetIntVariable(bird.m_iVarMove, 0);
			bird.m_iSignal = 2;
			bird.m_iSignals = 0;
		}
		else
		{
			bird.m_Anim.Land();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The animation goes on to flying only when MovementSpeed CHANGES to 1 after its take-off clip is over, and lands only out of flying.
	//! On a short way both signals came too early and were lost: the bird sat on the ground and beat its wings. So they are repeated
	//! until it must have understood; in every other state they mean nothing to it
	protected void Remind(GZ_FlockBird bird)
	{
		int step = bird.m_iSignals % 3;
		bird.m_iSignals++;
		bool lands = bird.m_iSignal == 2;
		if (step == 0)
			return;         // it has to see the last signal first

		if (bird.m_fSinceUp > DEAF && bird.m_iSignals > 6 && step == 2)
			bird.m_iSignal = 0;
		if (step == 1)
		{
			int other = 0;
			if (lands)
				other = 1;
			bird.m_Anim.SetIntVariable(bird.m_iVarMove, other);
			return;
		}
		if (lands)
		{
			bird.m_Anim.CallCommand(bird.m_iCmdFly, 0, 0);
			bird.m_Anim.SetIntVariable(bird.m_iVarMove, 0);
		}
		else
		{
			bird.m_Anim.SetIntVariable(bird.m_iVarMove, 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Orders. The server sends what a bird begins, every other machine lets its own copy of that bird do the same.
	//! \return true if there may be somebody to tell
	protected bool Tells()
	{
		return m_bMaster && m_Rpl && Replication.IsRunning();
	}

	//------------------------------------------------------------------------------------------------
	//! A bird is there, comes down to a place or is gone
	protected void SendBird(GZ_FlockBird bird, GZ_EBirdOrder order)
	{
		if (!Tells())
			return;

		int what = bird.m_iId | (order << 8) | (bird.m_ePerch << 12);
		if (bird.m_bFeast)
			what |= 1 << 16;
		if (bird.m_eStunt == GZ_EBirdStunt.STOOP)
			what |= 1 << 17;
		if (order == GZ_EBirdOrder.FLIES)
		{
			Rpc(RpcDo_Bird, what, bird.m_vPos, bird.m_vVel, vector.Up);
			return;
		}
		Rpc(RpcDo_Bird, what, bird.m_vSpot, bird.m_vFace, bird.m_vSeatUp);
	}

	//------------------------------------------------------------------------------------------------
	//! A bird takes off
	protected void SendUp(GZ_FlockBird bird)
	{
		if (!Tells())
			return;

		vector place = bird.m_vSpot;
		if (bird.m_eStunt == GZ_EBirdStunt.CARRY)
			place = bird.m_vPlace;
		Rpc(RpcDo_Up, bird.m_iId | (bird.m_eStunt << 8) | (bird.m_iTurns << 12), bird.m_vLaunch, bird.m_vFlee, place, bird.m_fClimbNow);
	}

	//------------------------------------------------------------------------------------------------
	//! What a bird does in the air. Without a stunt: it goes on flying and does not land
	protected void SendStunt(GZ_FlockBird bird)
	{
		if (!Tells())
			return;

		vector place;
		if (bird.m_Nest)
			place = bird.m_Nest.m_vPos;
		RplId flock = RplId.Invalid();
		int target = -1;
		if (bird.m_Target && bird.m_TargetFlock && bird.m_TargetFlock.m_Rpl)
		{
			flock = bird.m_TargetFlock.m_Rpl.Id();
			target = bird.m_Target.m_iId;
		}
		else if (bird.m_eStunt == GZ_EBirdStunt.MOB_PERSON)
		{
			// who they mob is known everywhere: a player by his number, anybody else by his position
			flock = RplId.Invalid();
			target = m_iMobWho;
			place = m_vMobAt;
		}
		Rpc(RpcDo_Stunt, bird.m_iId | (bird.m_eStunt << 8) | (bird.m_iTurns << 12), place, flock, target);
	}

	//------------------------------------------------------------------------------------------------
	//! What a bird does on the ground, if it moves from its place or concerns others, and only while somebody can see it
	protected void SendAct(GZ_FlockBird bird)
	{
		if (!Tells())
			return;

		switch (bird.m_eAct)
		{
			case GZ_EBirdAct.WALK:
			case GZ_EBirdAct.HOP:
			case GZ_EBirdAct.RUN:
			case GZ_EBirdAct.BOW:
			case GZ_EBirdAct.BATHE:
			case GZ_EBirdAct.FEED:
				break;

			default:
				return;
		}
		if (WatchedSq(bird.m_vPos) > ACTS_DISTANCE * ACTS_DISTANCE)
			return;
		Rpc(RpcDo_Act, bird.m_iId | (bird.m_eAct << 8) | ((bird.m_iPart + 1) << 12), bird.m_vPos, bird.m_vFace, bird.m_fAct);
	}

	//------------------------------------------------------------------------------------------------
	protected GZ_BirdRecord RecordOf(int id)
	{
		foreach (GZ_BirdRecord known : m_aRecords)
		{
			if (known.m_iId == id)
				return known;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! In the air, but nobody has told where
	protected void SetAway(GZ_BirdRecord known)
	{
		known.m_bDown = false;
		known.m_iWhen = 0;
		known.m_iPerch = GZ_EBirdPerch.GROUND;
		known.m_bFeast = false;
		known.m_vUp = vector.Up;
		known.m_vFace = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	//! There is no such bird any more
	protected void Forget(int id)
	{
		for (int i = m_aRecords.Count() - 1; i >= 0; i--)
		{
			if (m_aRecords[i].m_iId == id)
				m_aRecords.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Bird(int what, vector spot, vector face, vector up)
	{
		int id = what & 255;
		GZ_EBirdOrder order = (what >> 8) & 15;
		GZ_FlockBird bird = ById(id);
		if (order == GZ_EBirdOrder.GONE)
		{
			Forget(id);
			if (bird)
				DropBird(bird, false);
			return;
		}

		GZ_BirdRecord known = RecordOf(id);
		if (!known)
		{
			known = new GZ_BirdRecord();
			known.m_iId = id;
			m_aRecords.Insert(known);
		}
		known.m_bDown = order != GZ_EBirdOrder.FLIES;
		known.m_iPerch = (what >> 12) & 15;
		known.m_bFeast = (what & (1 << 16)) != 0;
		known.m_vSpot = spot;
		known.m_vFace = face;
		known.m_vUp = up;
		known.m_iWhen = System.GetTickCount();
		// without a bird yet SpawnBirds makes it from this
		if (!bird || order != GZ_EBirdOrder.LANDS)
			return;

		if (bird.m_eState == GZ_EBirdState.GROUND || bird.m_eState == GZ_EBirdState.TOUCHDOWN)
		{
			bird.m_eOrderStunt = bird.m_eStunt;
			bird.m_vOrderLaunch = vector.Zero;
			TakeOff(bird);
		}
		if (bird.m_eState == GZ_EBirdState.TAKEOFF)
			AnimFly(bird);
		if (bird.m_eStunt != GZ_EBirdStunt.CARRY && bird.m_eStunt != GZ_EBirdStunt.SALLY && bird.m_eStunt != GZ_EBirdStunt.BACK)
			SetFree(bird);
		bird.m_eState = GZ_EBirdState.LAND;
		bird.m_fTime = 0;
		bird.m_bGlide = false;
		bird.m_ePerch = known.m_iPerch;
		bird.m_bFeast = known.m_bFeast;
		bird.m_iPart = -1;
		bird.m_vSpot = spot;
		bird.m_vFace = face;
		bird.m_vSeatUp = up;
		if ((what & (1 << 17)) != 0)
		{
			bird.m_eStunt = GZ_EBirdStunt.STOOP;
			bird.m_fStunt = 0;
			bird.m_fDown = 0.9;
		}
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Up(int what, vector launch, vector flee, vector place, float climb)
	{
		int id = what & 255;
		GZ_BirdRecord known = RecordOf(id);
		if (known)
			SetAway(known);
		GZ_FlockBird bird = ById(id);
		if (!bird)
			return;

		bird.m_vFlee = flee;
		if (bird.m_eState == GZ_EBirdState.LAND)
		{
			// was still on the way down here
			SetFree(bird);
			return;
		}
		if (bird.m_eState != GZ_EBirdState.GROUND && bird.m_eState != GZ_EBirdState.TOUCHDOWN)
			return;

		bird.m_eOrderStunt = (what >> 8) & 15;
		bird.m_iOrderTurns = (what >> 12) & 15;
		bird.m_vOrderLaunch = launch;
		bird.m_vOrderPlace = place;
		bird.m_fOrderClimb = climb;
		// close to the camera it bends its knees first
		if (bird.m_eState == GZ_EBirdState.GROUND && bird.m_bFolded)
			bird.m_fTimer = CrouchTime(bird);
		else
			TakeOff(bird);
	}

	//------------------------------------------------------------------------------------------------
	//! The part of a take-off that PlanFlight does on the server
	protected void FlyAsOrdered(GZ_FlockBird bird)
	{
		bird.m_iTurns = bird.m_iOrderTurns;
		if (bird.m_fOrderClimb > 0)
			bird.m_fClimbNow = bird.m_fOrderClimb;
		if (bird.m_eStunt == GZ_EBirdStunt.SALLY || bird.m_eStunt == GZ_EBirdStunt.BACK)
		{
			bird.m_vSpot = bird.m_vOrderPlace;
		}
		else if (bird.m_eStunt == GZ_EBirdStunt.CARRY)
		{
			bird.m_vPlace = bird.m_vOrderPlace;
			if (!m_Bone && !m_sBone.IsEmpty())
				CreateBone();
			m_bBoneFalls = false;
		}
		bird.m_eOrderStunt = GZ_EBirdStunt.NONE;
		bird.m_vOrderLaunch = vector.Zero;
		bird.m_fOrderClimb = 0;
		bird.m_iOrderTurns = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Goes on flying, whatever it was about to do
	protected void SetFree(GZ_FlockBird bird)
	{
		if (bird.m_Nest)
			LeaveNest(bird);
		bird.m_eStunt = GZ_EBirdStunt.NONE;
		bird.m_Target = null;
		bird.m_bFeast = false;
		if (bird.m_eState != GZ_EBirdState.LAND)
			return;
		bird.m_eState = GZ_EBirdState.FLY;
		bird.m_fTime = 0;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Stunt(int what, vector place, RplId flock, int target)
	{
		int id = what & 255;
		GZ_EBirdStunt stunt = (what >> 8) & 15;
		if (stunt == GZ_EBirdStunt.NONE)
		{
			GZ_BirdRecord known = RecordOf(id);
			if (known)
				SetAway(known);
		}
		GZ_FlockBird bird = ById(id);
		if (!bird)
			return;

		SetFree(bird);
		if (stunt == GZ_EBirdStunt.NONE)
			return;

		if (stunt == GZ_EBirdStunt.NEST)
		{
			// the nests are at the same places everywhere, but not always found in the same order
			for (int i = 0; m_Nests && i < m_Nests.Count(); i++)
			{
				GZ_NestSpot spot = m_Nests.GetSpot(i);
				if (vector.DistanceSq(spot.m_vPos, place) < 0.25)
					bird.m_Nest = spot;
			}
			if (!bird.m_Nest)
				return;
			bird.m_Nest.m_bBusy = true;
		}
		else if (stunt == GZ_EBirdStunt.MOB || stunt == GZ_EBirdStunt.STOOP)
		{
			GZ_BirdFlock others = FromId(flock);
			if (others)
				bird.m_Target = others.ById(target);
			if (!bird.m_Target)
				return;
		}
		else if (stunt == GZ_EBirdStunt.MOB_PERSON)
		{
			// who they mob: a player by his number, anybody else by where they last saw him
			m_iMobWho = target;
			if (place != vector.Zero)
				m_vMobAt = place;
		}
		bird.m_eStunt = stunt;
		bird.m_iTurns = (what >> 12) & 15;
		bird.m_fStunt = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Birds that sit get their own orders, those in the air turn away at once
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Fright(vector pos, float radius)
	{
		m_fLastFright = m_fClock;
		m_fNoLanding = m_fClock + 25;
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			if (bird.m_eState == GZ_EBirdState.GROUND || bird.m_eState == GZ_EBirdState.TOUCHDOWN)
				continue;
			vector away = bird.m_vPos - pos;
			float dist = away.Length();
			if (dist >= radius)
				continue;
			away[1] = 0;
			away.Normalize();
			bird.m_vFlee = away * (9.0 * (1.0 - 0.6 * dist / radius));
		}
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Hit(int id, int hit, vector way, float speed)
	{
		if (hit != GZ_EBirdHit.BUMP)
			Forget(id);
		// on the machine of the shooter it has happened already
		GZ_FlockBird bird = ById(id);
		if (bird)
			Strike(bird, hit, way, speed, false);
	}

	//------------------------------------------------------------------------------------------------
	//! One of them has struck a player: his machine shows a red vignette
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_MobHit(int player)
	{
		if (player != SCR_PlayerController.GetLocalPlayerId())
			return;
		GZ_BirdVignette.Flash();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Broadcast)]
	protected void RpcDo_Hover(int id, vector place)
	{
		GZ_FlockBird bird = ById(id);
		if (!bird)
			return;
		bird.m_vHover = place;
		bird.m_fHover = 0;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Broadcast)]
	protected void RpcDo_Call(int id, int line, bool sings)
	{
		GZ_FlockBird bird = ById(id);
		if (!bird)
			return;
		sings = sings && bird.m_eState == GZ_EBirdState.GROUND && bird.m_fTime > 1 && !IsHopping(bird);
		if (sings)
			Sing(bird);
		float length = Say(bird, VoiceOf(bird), bird.m_vPos, bird.m_eState == GZ_EBirdState.FLY, line);
		if (sings && length > 0)
			bird.m_fAct = length + 0.4;
	}

	//------------------------------------------------------------------------------------------------
	//! \param from  where the bird begins it on the server. If it stands a little beside that here, it walks to the same end
	[RplRpc(RplChannel.Unreliable, RplRcver.Broadcast)]
	protected void RpcDo_Act(int what, vector from, vector face, float time)
	{
		GZ_FlockBird bird = ById(what & 255);
		if (!bird || bird.m_eState != GZ_EBirdState.GROUND || bird.m_ePerch != GZ_EBirdPerch.GROUND || bird.m_fTime < 0.8 && bird.m_fTime > 0 || bird.m_fTimer >= 0 || IsHopping(bird))
			return;

		GZ_EBirdAct act = (what >> 8) & 15;
		if (bird.m_eAct == GZ_EBirdAct.BATHE || bird.m_eAct == GZ_EBirdAct.FLAP)
			EndBath(bird);
		if (vector.DistanceSq(bird.m_vPos, from) > 9)
		{
			bird.m_vPos = from;
			bird.m_vSpot = from;
			bird.m_bMoved = true;
		}

		float pace = 0;
		if (act == GZ_EBirdAct.WALK)
			pace = m_fWalkSpeed;
		else if (act == GZ_EBirdAct.RUN)
			pace = RUN_SPEED;
		else if (act == GZ_EBirdAct.HOP)
			pace = 0.4 * bird.m_fScale;
		if (pace > 0)
		{
			vector way = from + face * (pace * time) - bird.m_vPos;
			way[1] = 0;
			float far = way.NormalizeSize();
			if (far < 0.03)
				return;
			face = way;
			time = Math.Clamp(far / pace, 0.1, time * 1.6 + 0.3);
		}
		bird.m_eAct = act;
		bird.m_fAct = time;
		bird.m_fActTime = 0;
		bird.m_fHopLength = 0;
		if (act == GZ_EBirdAct.HOP)
			bird.m_fHopLength = -1;
		bird.m_fGo = 0;
		bird.m_bAlert = false;
		bird.m_fLookWant = 0;
		bird.m_vHeadWant = vector.Zero;
		bird.m_vFace = face;
		bird.m_iPart = ((what >> 12) & 15) - 1;
		if (act == GZ_EBirdAct.FEED)
			FeastNoise(bird);
		else if (act == GZ_EBirdAct.BOW && m_fCallPause > 0)
			Say(bird, VoiceOf(bird), bird.m_vPos, false);
	}

	//------------------------------------------------------------------------------------------------
	//! No player is near the flock any more
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_Clear()
	{
		m_aRecords.Clear();
		RemoveBirds();
	}

	//------------------------------------------------------------------------------------------------
	//! For players who join: where all birds are
	override protected bool RplSave(ScriptBitWriter writer)
	{
		int count = m_aBirds.Count();
		writer.WriteInt(count);
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			bool down = bird.m_eState == GZ_EBirdState.GROUND || bird.m_eState == GZ_EBirdState.LAND || bird.m_eState == GZ_EBirdState.TOUCHDOWN;
			writer.WriteInt(bird.m_iId);
			writer.WriteBool(down);
			writer.WriteInt(bird.m_ePerch);
			writer.WriteBool(bird.m_bFeast);
			if (down)
			{
				writer.WriteVector(bird.m_vSpot);
				writer.WriteVector(bird.m_vFace);
			}
			else
			{
				writer.WriteVector(bird.m_vPos);
				writer.WriteVector(bird.m_vVel);
			}
			writer.WriteVector(bird.m_vSeatUp);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool RplLoad(ScriptBitReader reader)
	{
		m_aRecords.Clear();
		int count;
		if (!reader.ReadInt(count))
			return false;
		for (int i = 0; i < count; i++)
		{
			GZ_BirdRecord known = new GZ_BirdRecord();
			if (!reader.ReadInt(known.m_iId) || !reader.ReadBool(known.m_bDown) || !reader.ReadInt(known.m_iPerch) || !reader.ReadBool(known.m_bFeast)
				|| !reader.ReadVector(known.m_vSpot) || !reader.ReadVector(known.m_vFace) || !reader.ReadVector(known.m_vUp))
				return false;
			known.m_iWhen = System.GetTickCount();
			m_aRecords.Insert(known);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void PlayAt(string eventName, vector pos, bool flying)
	{
		if (!m_bSeen)
			return;

		if (m_Signals && m_iFlyingSignal != -1)
			m_Signals.SetSignalValue(m_iFlyingSignal, flying);

		if (!m_Sound || eventName == string.Empty)
			return;

		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[3] = pos;
		m_Sound.SoundEventTransform(eventName, mat);
	}

	//------------------------------------------------------------------------------------------------
	//! Share of the way to go in this step, independent of the frame rate
	protected float Ease(float rate, float dt)
	{
		return 1.0 - Math.Pow(Math.E, -rate * dt);
	}

	//------------------------------------------------------------------------------------------------
	protected vector Limit(vector v, float most)
	{
		float length = v.Length();
		if (length > most)
			return v * (most / length);
		return v;
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw()
	{
		vector goal = GoalAt(m_fClock);
		goal[1] = goal[1] + GroundAt(goal[0], goal[2]);
		Shape.CreateSphere(ARGB(255, 255, 160, 0), ShapeFlags.ONCE | ShapeFlags.WIREFRAME, goal, 1);
		foreach (GZ_FlockBird bird : m_aBirds)
		{
			int color = ARGB(255, 0, 200, 255);
			if (bird.m_fAvoid > 0)
				color = ARGB(255, 255, 0, 0);
			Shape.CreateLine(color, ShapeFlags.ONCE, bird.m_vPos, bird.m_vPos + bird.m_vVel * 0.5);
			if (bird.m_eState == GZ_EBirdState.LAND || bird.m_eState == GZ_EBirdState.TOUCHDOWN)
				Shape.CreateLine(ARGB(255, 0, 255, 0), ShapeFlags.ONCE, bird.m_vPos, bird.m_vSpot);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! With m_bFollowCam, started by the Game Master from the context menu: the view sits behind
	//! one bird and looks at it, Q and E jump to the previous or next bird, the wheel pulls the
	//! seat closer or pushes it away, and the right mouse drags it around the bird. Those keys
	//! come from our own input context, which the cam activates every frame while it runs. A
	//! table in the corner says what the bird does and with which chances the seats are drawn.
	//! It rides the editor camera itself, which the editor would force back every frame
	//! otherwise; when the editor closes, the ride keeps going on a scripted camera of its
	//! own, and X ends it from anywhere, opening the editor again when it was closed. Only
	//! on the machine with the screen, and only on one flock at a time
	protected void FollowCam(float dt)
	{
		if (!m_bFollowCam)
		{
			StopFollowCam();
			return;
		}

		// no screen on a server, nothing to follow while nobody is near
		if (System.IsConsoleApp() || !m_bShown || m_aBirds.IsEmpty())
			return;

		// the cam runs on our own input context, GZ_BirdsFollowContext from
		// Configs/System/chimeraInputCommon.conf: Q and E, wheel and right mouse, alive in the
		// editor and on foot alike, because we activate it every frame while the cam runs
		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;
		if (!m_bFollowKeys)
			RegisterFollowKeys();
		input.ActivateContext("GZ_BirdsFollowContext");
		if (m_sFollowContext.IsEmpty())
			m_sFollowContext = "ManualCameraContext";
		input.ActivateContext(m_sFollowContext);

		// one bird for as long as the Game Master wants, no automatic switch; Q and E pick
		m_fFollowKeyDelay -= dt;
		bool start = m_iFollowBird < 0 || m_iFollowBird >= m_aBirds.Count();
		if (start)
			m_iFollowBird = 0;
		GZ_FlockBird bird = m_aBirds[m_iFollowBird];
		if (!bird)
			return;
		if (start)
			FollowCamAngles(bird);

		// while the editor is open, its camera is forced back every frame by the editor
		// itself, so a camera of our own would be thrown out right away. We ride the
		// editor camera instead: its input goes off, and every frame carries it to the bird
		if (!m_EditorCam)
		{
			SCR_ManualCamera editorCam = SCR_CameraEditorComponent.GetCameraInstance();
			if (editorCam)
			{
				m_EditorCam = editorCam;
				m_EditorCam.GetWorldTransform(m_vEditorCamSave);
				m_EditorCam.SetInputEnabled(false);
				string editorContext = m_EditorCam.GZ_GetActionContextName();
				if (!editorContext.IsEmpty())
					m_sFollowContext = editorContext;
				StopOwnFollowCam();
			}
		}

		// the wheel pulls the seat closer or pushes it away, the right mouse drags it around.
		// The wheel only says where it wants the distance to end up, and the seat glides
		// there every frame, exactly like the editor camera's own zoom inertia does it
		float zoomIn = input.GetActionValue("GZ_BirdsFollowZoomIn");
		float zoomOut = input.GetActionValue("GZ_BirdsFollowZoomOut");
		if (zoomIn != 0 || zoomOut != 0)
			m_fFollowDistTarget = Math.Clamp(m_fFollowDistTarget * (1 + (zoomOut - zoomIn) * 0.2), 1.2, 80);
		m_fFollowDist = Math.Lerp(m_fFollowDist, m_fFollowDistTarget, Math.Min(dt / 0.08, 1));
		if (input.GetActionValue("GZ_BirdsFollowOrbit") > 0)
		{
			// the drag rides on the manual camera's own look actions, like the free camera does
			m_fFollowYaw += input.GetActionValue("ManualCameraRotateYaw") * Math.DEG2RAD * 90 * dt;
			m_fFollowPitch -= input.GetActionValue("ManualCameraRotatePitch") * Math.DEG2RAD * 90 * dt;
			m_fFollowPitch = Math.Clamp(m_fFollowPitch, -1.4, 1.4);
		}

		// the seat stands behind and above the bird, wherever the drag left it, and looks at it
		float cosPitch = Math.Cos(m_fFollowPitch);
		vector seat = bird.m_vPos + Vector(Math.Sin(m_fFollowYaw) * cosPitch, Math.Sin(m_fFollowPitch), Math.Cos(m_fFollowYaw) * cosPitch) * m_fFollowDist;
		vector to = bird.m_vPos - seat;
		if (to[0] * to[0] + to[2] * to[2] > 0.01)
		{
			vector mat[4];
			Math3D.DirectionAndUpMatrix(to.Normalized(), vector.Up, mat);
			mat[3] = seat;
			if (m_EditorCam)
			{
				m_EditorCam.SetWorldTransform(mat);
			}
			else
			{
				// no editor camera, so we take one of our own, like the benchmark takes it.
				// The game pushes the player camera back every frame, so ours has to be
				// set again every frame too
				CameraManager manager = GetGame().GetCameraManager();
				if (!manager)
					return;
				if (!m_FollowCam)
				{
					EntitySpawnParams params = new EntitySpawnParams();
					params.TransformMode = ETransformMode.WORLD;
					Math3D.MatrixIdentity4(params.Transform);
					params.Transform[3] = bird.m_vPos + vector.Up * 2;
					m_PrevCam = manager.CurrentCamera();
					m_FollowCam = CameraBase.Cast(GetGame().SpawnEntity(CameraBase, GetWorld(), params));
					if (m_FollowCam)
						manager.SetCamera(m_FollowCam);
				}
				if (!m_FollowCam)
					return;
				m_FollowCam.SetWorldTransform(mat);
				if (manager.CurrentCamera() != m_FollowCam)
					manager.SetCamera(m_FollowCam);
			}
		}
		DrawFollowHud(bird);
	}

	//------------------------------------------------------------------------------------------------
	//! the seat starts behind and a little above the bird, as if the cam still stood where it began
	protected void FollowCamAngles(GZ_FlockBird bird)
	{
		vector fwd = bird.m_vForward;
		fwd[1] = 0;
		if (fwd.Length() < 0.1)
			fwd = Vector(0, 0, 1);
		fwd.Normalize();
		m_fFollowYaw = Math.Atan2(-fwd[0], -fwd[2]);
		m_fFollowPitch = 0.45;
		m_fFollowDist = 3;
		m_fFollowDistTarget = 3;
	}

	//------------------------------------------------------------------------------------------------
	//! wishOff: the whole thing ends and the wish goes with it. False only parks it while the
	//! flock is out of sight, so it starts again by itself when the flock is shown once more
	protected void StopFollowCam(bool wishOff = true)
	{
		// the editor camera goes back to where it stood, and its input comes back
		if (m_EditorCam)
		{
			m_EditorCam.SetWorldTransform(m_vEditorCamSave);
			m_EditorCam.SetInputEnabled(true);
			m_EditorCam = null;
		}
		StopOwnFollowCam();
		RemoveFollowKeys();
		m_iFollowBird = -1;
		m_fFollowKeyDelay = 0;
		m_aFollowHud.Clear();
		if (wishOff)
			m_bFollowCam = false;
	}

	//------------------------------------------------------------------------------------------------
	//! only the camera of our own, without touching the editor camera: the editor took its
	//! camera back, so ours is not needed anymore
	protected void StopOwnFollowCam()
	{
		if (m_FollowCam)
		{
			CameraManager manager = GetGame().GetCameraManager();
			if (manager && m_PrevCam)
				manager.SetCamera(m_PrevCam);
			SCR_EntityHelper.DeleteEntityAndChildren(m_FollowCam);
		}
		m_FollowCam = null;
		m_PrevCam = null;
	}

	//------------------------------------------------------------------------------------------------
	//! The Game Master context menu calls this: the view rides behind one bird after the other
	//! while the flock is in reach, and the same entry hands the view back
	void ToggleFollowCam()
	{
		if (m_bFollowCam)
		{
			StopFollowCam();
			return;
		}
		m_bFollowCam = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Q, E and X sit on the actions of our own input context (Configs/System/chimeraInputCommon.conf),
	//! so they fire while the cam runs, however the Game Master looks at the world
	protected void RegisterFollowKeys()
	{
		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;
		input.AddActionListener("GZ_BirdsFollowPrev", EActionTrigger.DOWN, OnFollowPrev);
		input.AddActionListener("GZ_BirdsFollowNext", EActionTrigger.DOWN, OnFollowNext);
		input.AddActionListener("GZ_BirdsFollowExit", EActionTrigger.DOWN, OnFollowExit);
		m_bFollowKeys = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveFollowKeys()
	{
		InputManager input = GetGame().GetInputManager();
		if (!input || !m_bFollowKeys)
			return;
		input.RemoveActionListener("GZ_BirdsFollowPrev", EActionTrigger.DOWN, OnFollowPrev);
		input.RemoveActionListener("GZ_BirdsFollowNext", EActionTrigger.DOWN, OnFollowNext);
		input.RemoveActionListener("GZ_BirdsFollowExit", EActionTrigger.DOWN, OnFollowExit);
		m_bFollowKeys = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnFollowPrev()
	{
		FollowStep(-1);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnFollowNext()
	{
		FollowStep(1);
	}

	//------------------------------------------------------------------------------------------------
	//! X hands the view back: the GM camera where it stood, and the editor again when it was
	//! closed while the ride kept going, so X always returns to the Game Master
	protected void OnFollowExit()
	{
		SCR_EditorManagerEntity editorManager = SCR_EditorManagerEntity.GetInstance();
		bool editorClosed = false;
		if (editorManager && !editorManager.IsOpened())
			editorClosed = true;
		StopFollowCam();
		if (editorClosed)
			editorManager.Open();
	}

	//------------------------------------------------------------------------------------------------
	//! One keypress, one bird: the cooldown keeps a held Q or E from running through the flock
	protected void FollowStep(int step)
	{
		if ((!m_FollowCam && !m_EditorCam) || m_aBirds.IsEmpty() || m_fFollowKeyDelay > 0)
			return;
		m_fFollowKeyDelay = 0.25;
		int count = m_aBirds.Count();
		m_iFollowBird = m_iFollowBird + step;
		if (m_iFollowBird < 0)
			m_iFollowBird = count - 1;
		if (m_iFollowBird >= count)
			m_iFollowBird = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The corner table of the follow cam: the followed bird, and the values behind its choices
	protected void DrawFollowHud(GZ_FlockBird bird)
	{
		if (m_aFollowHud.IsEmpty())
		{
			for (int i = 0; i < 9; i++)
				m_aFollowHud.Insert(DebugTextScreenSpace.Create(GetWorld(), "", DebugTextFlags.DEFAULT, 20, 60 + i * 22, 13, 0xFFC8D0DC, 0xE61B1F27));
		}
		m_aFollowHud[0].SetText(string.Format(" GZ bird cam: bird %1 of %2, Q/E: previous/next, wheel: zoom, right mouse: orbit, X: exit ", bird.m_iId, m_aBirds.Count()));
		m_aFollowHud[1].SetText(string.Format(" state %1, %2 for %3 s ", StateName(bird), ActName(bird), (int)Math.Round(bird.m_fTime)));
		m_aFollowHud[2].SetText(string.Format(" speed %1 m/s, %2 m up, seat %3 ", (int)Math.Round(bird.m_vVel.Length()), (int)Math.Round(bird.m_vPos[1] - bird.m_fGround), PerchName(bird)));
		m_aFollowHud[3].SetText(string.Format(" round %1, airborne %2, wire round %3 ", m_iRound, YesNo(m_bAirborne), YesNo(m_bWireRound)));
		m_aFollowHud[4].SetText(string.Format(" seat chances in percent: high %1, wire %2, pole %3 ", (int)Math.Round(m_fHighShare * 100), (int)Math.Round(m_fWireShare * 100), (int)Math.Round(m_fPoleShare * 100)));
		m_aFollowHud[5].SetText(string.Format(" own rhythm %1, perch radius %2 m, perch gap %3 cm ", YesNo(m_bOwnRhythm), (int)Math.Round(m_fPerchRadius), (int)Math.Round(m_fPerchGap * 100)));
		m_aFollowHud[6].SetText(string.Format(" air time %1 s, ground time %2 s, feed radius %3 m ", (int)Math.Round(m_fAirTime), (int)Math.Round(m_fGroundTime), (int)Math.Round(m_fFeedRadius)));
		m_aFollowHud[7].SetText(string.Format(" this round: wire %1, pole %2, roof %3, nest %4, ground %5 ", m_iSeatWire, m_iSeatPole, m_iSeatRoof, m_iSeatNest, m_iSeatGround));
		m_aFollowHud[8].SetText(string.Format(" found: %1 wires, %2 poles, %3 roofs, %4 birds ", m_aWires.Count(), m_aPoles.Count(), m_aRoofs.Count(), m_aBirds.Count()));
	}

	//------------------------------------------------------------------------------------------------
	protected string StateName(GZ_FlockBird bird)
	{
		switch (bird.m_eState)
		{
		case GZ_EBirdState.GROUND:
			return "on the ground";
		case GZ_EBirdState.TAKEOFF:
			return "taking off";
		case GZ_EBirdState.FLY:
			return "flying";
		case GZ_EBirdState.LAND:
			return "landing";
		case GZ_EBirdState.TOUCHDOWN:
			return "touching down";
		}
		return "unknown";
	}

	//------------------------------------------------------------------------------------------------
	protected string ActName(GZ_FlockBird bird)
	{
		switch (bird.m_eAct)
		{
		case GZ_EBirdAct.STAND:
			return "standing";
		case GZ_EBirdAct.LOOK:
			return "looking";
		case GZ_EBirdAct.PECK:
			return "pecking";
		case GZ_EBirdAct.WALK:
			return "walking";
		case GZ_EBirdAct.HOP:
			return "hopping";
		case GZ_EBirdAct.RUN:
			return "running";
		case GZ_EBirdAct.BOW:
			return "bowing";
		case GZ_EBirdAct.BATHE:
			return "bathing";
		case GZ_EBirdAct.FEED:
			return "feeding";
		case GZ_EBirdAct.SING:
			return "singing";
		case GZ_EBirdAct.PREEN:
			return "preening";
		case GZ_EBirdAct.FLAP:
			return "flapping";
		}
		return "idle";
	}

	//------------------------------------------------------------------------------------------------
	protected string PerchName(GZ_FlockBird bird)
	{
		switch (bird.m_ePerch)
		{
		case GZ_EBirdPerch.GROUND:
			return "ground";
		case GZ_EBirdPerch.WIRE:
			return "wire";
		case GZ_EBirdPerch.POLE:
			return "pole";
		case GZ_EBirdPerch.NEST:
			return "nest";
		}
		return "none";
	}

	//------------------------------------------------------------------------------------------------
	protected string YesNo(bool value)
	{
		if (value)
			return "yes";
		return "no";
	}

	//------------------------------------------------------------------------------------------------
	//! Caches frequently queried bone indices on spawn and after every model swap
	protected void CacheBones(GZ_FlockBird bird)
	{
		if (!bird || !bird.m_Entity)
			return;

		Animation anim = bird.m_Entity.GetAnimation();
		if (!anim)
		{
			bird.m_bBonesCached = false;
			return;
		}

		bird.m_iBonePelvis = anim.GetBoneIndex("Pelvis");
		bird.m_iBoneChest = anim.GetBoneIndex("Chest");
		bird.m_iBoneHead = anim.GetBoneIndex("Head");
		bird.m_iBoneBeak = anim.GetBoneIndex("Beak");
		bird.m_iBoneTail = anim.GetBoneIndex("Tail_1");
		bird.m_iBoneLWrist = anim.GetBoneIndex("L_wrist");
		bird.m_iBoneLWrist5b = anim.GetBoneIndex("L_wrist_5b");
		bird.m_bBonesCached = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Place of a bone in the model, from the pose shown now
	protected bool BonePos(GZ_FlockBird bird, string boneName, out vector pos)
	{
		if (!bird.m_Entity)
			return false;

		Animation anim = bird.m_Entity.GetAnimation();
		if (!anim)
			return false;

		int bone = -1;
		if (bird.m_bBonesCached)
		{
			if (boneName == "Pelvis")
				bone = bird.m_iBonePelvis;
			else if (boneName == "Chest")
				bone = bird.m_iBoneChest;
			else if (boneName == "Head")
				bone = bird.m_iBoneHead;
			else if (boneName == "Beak")
				bone = bird.m_iBoneBeak;
			else if (boneName == "Tail_1")
				bone = bird.m_iBoneTail;
			else if (boneName == "L_wrist")
				bone = bird.m_iBoneLWrist;
			else if (boneName == "L_wrist_5b")
				bone = bird.m_iBoneLWrist5b;
			else
				bone = anim.GetBoneIndex(boneName);
		}
		else
		{
			bone = anim.GetBoneIndex(boneName);
		}
		vector mat[4];
		if (bone == -1 || !anim.GetBoneMatrix(bone, mat))
			return false;

		pos = mat[3];
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Measures whether the wings of a flapping bird move, and tries the other ways of animating if they do not
	protected void CheckAnimation(float dt)
	{
		if (m_iWingBird < 0 || m_iWingBird >= m_aBirds.Count())
		{
			foreach (int i, GZ_FlockBird candidate : m_aBirds)
			{
				if (candidate.m_eState == GZ_EBirdState.FLY && candidate.m_fTime > 3 && candidate.m_fGlide < 0.05 && vector.DistanceSq(candidate.m_vPos, m_vCamera) < 14400)
				{
					m_iWingBird = i;
					m_fWingTime = 0;
					m_fWingWay = 0;
					break;
				}
			}
			return;
		}

		GZ_FlockBird bird = m_aBirds[m_iWingBird];
		vector wing;
		if (bird.m_eState != GZ_EBirdState.FLY || bird.m_fGlide > 0.1 || !BonePos(bird, "L_wrist", wing))
		{
			m_iWingBird = -1;
			return;
		}

		if (m_fWingTime > 0)
			m_fWingWay += vector.Distance(wing, m_vWingLast);
		m_vWingLast = wing;
		m_fWingTime += dt;
		if (m_fWingTime < 1.0)
			return;

		m_iWingBird = -1;
		float pace = m_fWingWay / m_fWingTime;
		if (pace > 0.25)
		{
			m_bAnimSettled = true;
			if (m_bLog)
				Print(string.Format("[GZ_BirdFlock] wings move: %1 m/s, own update %2, control %3, MovementSpeed %4", pace, m_bOwnUpdate, m_eControl, bird.m_Anim.GetIntVariable(bird.m_iVarMove)), LogLevel.NORMAL);
			return;
		}

		if (pace < 0.005 && !m_bTriedUpdate)
		{
			m_bTriedUpdate = true;
			m_bOwnUpdate = !m_bOwnUpdate;
			Print(string.Format("[GZ_BirdFlock] wings stand still, switching to own update %1", m_bOwnUpdate), LogLevel.WARNING);
		}
		else if (!m_bTriedControl)
		{
			m_bTriedControl = true;
			if (m_eControl == GZ_EBirdControl.GRAPH)
				m_eControl = GZ_EBirdControl.COMPONENT;
			else
				m_eControl = GZ_EBirdControl.GRAPH;
			Print(string.Format("[GZ_BirdFlock] wings hardly move (%1 m/s), switching to control %2", pace, m_eControl), LogLevel.WARNING);
		}
		else
		{
			m_bAnimSettled = true;
			Print(string.Format("[GZ_BirdFlock] wings do not move (%1 m/s) with any way of animating", pace), LogLevel.ERROR);
			return;
		}

		foreach (GZ_FlockBird other : m_aBirds)
		{
			if (!other.m_Anim || !other.m_Entity)
				continue;

			other.m_Anim.EnableUpdate(other.m_Entity, !m_bOwnUpdate);
			if (other.m_eState != GZ_EBirdState.FLY && other.m_eState != GZ_EBirdState.LAND)
				continue;

			AnimTakeOff(other);
			other.m_fFlyAnim = 1.6;
			other.m_fTime = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Log only: numbers of the flock, its cost, and the course of one landing animation
	protected void LogState(float dt, int started)
	{
		LogLanding(dt);
		m_iCostMs += System.GetTickCount() - started;
		m_iCostFrames++;
		m_fCheckTime += dt;
		int flying;
		int sitting;
		foreach (GZ_FlockBird b : m_aBirds)
		{
			if (b.m_eState == GZ_EBirdState.GROUND)
			{
				sitting++;
				continue;
			}
			flying++;
			m_iAirborneSamples++;
			if (b.m_fGlide > 0.5)
				m_iGliding++;
		}

		if (m_fCheckTime < 5)
			return;

		float share = 100.0 * m_iGliding / Math.Max(m_iAirborneSamples, 1);
		Print(string.Format("[GZ_BirdFlock] %1 flying, %2 sitting, gliding %3 percent, cost %4 ms in %5 frames", flying, sitting, Math.Round(share), m_iCostMs, m_iCostFrames), LogLevel.NORMAL);
		m_fCheckTime = 0;
		m_iCostMs = 0;
		m_iCostFrames = 0;
		m_iGliding = 0;
		m_iAirborneSamples = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Wing way per half second and height of the body after the start of the landing animation: shows when the wings fold
	protected void LogLanding(float dt)
	{
		if (!m_LandBird)
			return;

		vector wing;
		vector body;
		if (m_LandBird.m_eState == GZ_EBirdState.TAKEOFF || !BonePos(m_LandBird, "L_wrist", wing) || !BonePos(m_LandBird, "Pelvis", body))
		{
			m_LandBird = null;
			return;
		}

		if (m_fLandTime > 0)
			m_fLandWay += vector.Distance(wing, m_vLandLast);
		m_vLandLast = wing;
		m_fLandTime += dt;
		if (m_fLandTime < (m_iLandStep + 1) * 0.5)
			return;

		m_iLandStep++;
		m_sLandLine += string.Format(" %1s:%2/%3", m_iLandStep * 0.5, m_fLandWay, body[1]);
		m_fLandWay = 0;
		if (m_iLandStep < 10)
			return;

		m_bLandLogged = true;
		m_LandBird = null;
		Print("[GZ_BirdFlock] landing, wing way/body height per half second:" + m_sLandLine, LogLevel.NORMAL);
	}
}

//! Every shot shows a muzzle effect on the players' machines: that is where the birds hear it. A dedicated server hears it from the shooter, see GZ_BirdHits.HearShot
modded class SCR_MuzzleEffectComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnFired(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectileEntity)
	{
		super.OnFired(effectEntity, muzzle, projectileEntity);
		if (effectEntity)
			GZ_BirdHits.HearShot(effectEntity.GetOrigin(), effectEntity);
		GZ_BirdHits.Track(projectileEntity, effectEntity);
	}
}
