//! What the game's bird animations lack: steps, hops, pecking and looking around. Bones are turned on top of the idle animation.
//! Bone axes, seen in the engine: the first angle bends a leg backwards (+) or forwards (-), a neck, the body or a wing tip up (+) or down (-), the tail down (+);
//! the second one rolls a neck or the tail, the third one turns to the side, a neck and the tail to the right (+).
class GZ_BirdPose
{
	protected static const float NECK = 0.45;       // share of the neck when the head turns
	protected static const ref array<float> BEND = {0.3, 0.27, 0.23, 0.2};   // up and down: shares of the three joints of the neck and of the head

	// our own models: a bird that bends down tips at the hips first, then the back and the whole neck follow. Degrees at a lean of 1
	protected static const float HIPS = 35;
	protected static const ref array<float> DOWN = {30, 18, 30, 26, 20};     // Spine, Chest, Neck_1, Neck_2, Neck_3
	protected static const float BILL = 88;         // degrees the bill points down at most, the head takes back the rest
	protected static const ref array<float> ROUND = {0.042, 0.0912, 0.2, 0.27, 0.35};   // looking round: shares of Chest, Neck_1, Neck_2, Neck_3 and Head

	protected static const vector ARM = "0 0 28";    // degrees the wing turns back in a dive, at the shoulder
	protected static const vector HAND = "0 0 42";   // and at the wrist
	protected static const vector PLATE_OUT = "13 -4 10";    // degrees a closed wing is held away from the body before it settles
	protected static const ref array<string> PLATE_BONES = {"LPlate", "LPlateB", "RPlate", "RPlateB"};
	protected static const ref array<string> ROOT_BONES = {"LRoot", "LRootB", "RRoot", "RRootB"};
	protected static const float RAISE = 24;        // degrees: on the ground the wings of the clips would hang into it while they close
	protected static const ref array<string> ANKLE_BONES = {"LLegAnkle", "RLegAnkle"};

	float m_fLean;          // 0 = upright, 1 = beak on the ground
	float m_fTip;           // degrees the body tips forward before a jump, the head stays level
	float m_fLook;          // degrees the head is turned
	float m_fNod;           // degrees, head of a walking bird ahead (+) of the body or behind (-)
	float m_fHeadBob;       // 1 = nods with every step as doves do, 0 = holds its head still as vultures do
	float m_fRoll;          // degrees the head takes back of what the body leans and turns
	float m_fTurn;
	ref GZ_BirdLegs m_Legs = new GZ_BirdLegs();
	float m_fTail;          // degrees, flick of the tail
	protected static const ref array<float> GRIP = {0.45, 0.8, 0.7};     // share of the joints of a toe around a cable

	float m_fGrip;          // degrees the toes bend down around a cable, for birds that are seen from far away
	bool m_bToes = true;    // close enough to see its toes
	bool m_bStill;          // stands, the landing is over
	ref GZ_BirdGrip m_Grip = new GZ_BirdGrip();
	protected float m_fHeld;                    // 0..1, the toes lie on the cable
	protected int m_iHold;                      // toes that have been laid on it
	protected int m_iMeasure;                   // frames until the toes are measured
	float m_fSweep;         // 0..1, wings drawn back in a dive
	float m_fClose;         // 0..1, the feathers of the flying model lie along the body
	bool m_bPlates;         // the model has closed wings of its own besides those that can spread
	float m_fShut = 1;      // 1 = the closed ones are seen, 0 = the others
	float m_fSettle;        // 0..1, the closed wings are still held away from the body
	float m_fSpread;        // 0..1, the wings of a standing bird are open
	float m_fLift;          // 0..1, the shoulders of the open wings have come up to where our birds have them
	float m_fStroke;        // degrees they are raised, on a path that leads forward and down
	float m_fTwist;         // degrees their leading edge is turned up
	float m_fBent;          // 0..1, the hand is bent on the way back up
	vector m_vAir;          // degrees the head turns in flight: up, roll, right
	protected float m_fBillKeep;    // degrees the bill still points up from before a change of the model
	protected float m_fShownBill;
	float m_fTailEnd;       // degrees, the outer half of the tail, on top of the flick
	float m_fTailTwist;     // degrees, the tail turns around its own length
	float m_fTailTurn;      // degrees, to the right
	float m_fTailFan;       // degrees each side opens
	float m_fTailOpen;      // degrees on top of it: the animation closes the tail further than our models can take
	float m_fTipLeft;       // degrees the wing tips bend up
	float m_fTipRight;
	float m_fFlutter;       // degrees the single tip feathers tremble
	float m_fFlutterTime;

	float m_fBeak;          // degrees the bill is open
	vector m_vArm;          // degrees the wings of a sitting bird move at the shoulder: up, turned, back
	vector m_vHand;         // and at the wrist
	float m_fUneven;        // -1..1, one wing does more than the other
	vector m_vNeckShift;    // m, along the axes of the bone: what the head is still away from its place after a change of the model
	vector m_vHeadShift;
	protected float m_fShownBeak;
	protected float m_fShownClose;
	protected GZ_BirdFold m_Fold;               // null: this model needs no help to close its wings
	protected ref array<int> m_aPlates = {};    // closed wings: left, its back part, right, its back part
	protected ref array<int> m_aRoots = {};     // the skin between the body and the open wings
	protected vector m_vShownWings;
	protected float m_fShownLift;
	protected vector m_vShownBeat;
	protected ref array<int> m_aFoldBones = {}; // left, right, left, ...
	protected vector m_vShownArm;
	protected int m_iBeak = -1;

	protected float m_fShownLean;
	protected float m_fShownLook;
	protected float m_fShownNod;
	protected float m_fShownRoll;
	protected float m_fShownTurn2;
	protected float m_fShownCurl;
	protected float m_fShownTail;
	protected float m_fShownSweep;
	protected vector m_vShownAir;
	protected vector m_vShownShift;
	protected float m_fShownTwist;
	protected float m_fShownTurn;
	protected float m_fShownFan;
	protected float m_fShownEnd;
	protected bool m_bTips;                     // the tips are bent at present
	protected bool m_bGull;                     // left wing of the gull's skeleton: axes the other way round
	protected int m_iFanLeft = -1;
	protected int m_iTailEnd = -1;
	protected int m_iFanRight = -1;
	protected ref array<int> m_aTips = {};      // left, right, left, ... from the outermost feathers inwards
	protected vector m_vWing = "1 1 1";
	protected int m_iLeftArm = -1;
	protected int m_iRightArm = -1;
	protected int m_iLeftHand = -1;
	protected int m_iRightHand = -1;
	protected float m_fHead = 1;
	protected ref GZ_BirdJoints m_Joints;       // null: one of the game's models
	protected int m_iChest = -1;
	protected vector m_vTail = "1 1 1";
	protected int m_iSpine = -1;
	protected int m_iNeck1 = -1;
	protected int m_iNeck2 = -1;
	protected int m_iNeck3 = -1;
	protected int m_iHead = -1;
	protected int m_iTail = -1;
	protected ref array<int> m_aToes = {};      // the three front toes of both feet
	protected ref array<int> m_aHeels = {};     // the toe that points backwards
	protected ref array<int> m_aClaws = {};     // own models: three joints for each of the four toes of both feet

	//------------------------------------------------------------------------------------------------
	//! Finds the bones and gives the bird the proportions of its kind. The stretching stays until the bone is set again
	void Init(IEntity entity, vector wing, vector tail, float head)
	{
		Animation anim = entity.GetAnimation();
		if (!anim)
			return;

		m_Joints = null;
		if (entity.GetVObject())
			m_Joints = GZ_BirdJoints.Get(entity.GetVObject().GetResourceName());
		m_iSpine = anim.GetBoneIndex("Spine");
		m_iChest = anim.GetBoneIndex("Chest");
		m_iNeck1 = anim.GetBoneIndex("Neck_1");
		m_iNeck2 = anim.GetBoneIndex("Neck_2");
		m_iNeck3 = anim.GetBoneIndex("Neck_3");
		m_iHead = anim.GetBoneIndex("Head");
		m_iTail = anim.GetBoneIndex("Tail_1");
		m_iBeak = anim.GetBoneIndex("Beak");
		m_fHead = head;
		m_vTail = tail;
		m_vWing = wing;
		m_iLeftArm = anim.GetBoneIndex("L_arm");
		m_iRightArm = anim.GetBoneIndex("R_arm");
		m_iLeftHand = anim.GetBoneIndex("L_wrist");
		m_iRightHand = anim.GetBoneIndex("R_wrist");
		m_iFanLeft = anim.GetBoneIndex("Tail_2_L");
		m_iTailEnd = anim.GetBoneIndex("Tail_2");
		m_iFanRight = anim.GetBoneIndex("Tail_2_R");
		m_bGull = anim.GetBoneIndex("LLegDigit32") == -1;
		m_Fold = null;
		m_aFoldBones.Clear();
		m_aPlates.Clear();
		foreach (string plate : PLATE_BONES)
			m_aPlates.Insert(anim.GetBoneIndex(plate));
		m_aRoots.Clear();
		foreach (string root : ROOT_BONES)
			m_aRoots.Insert(anim.GetBoneIndex(root));
		// the landing model has the bones of the closed wings too, but only the open ones to show
		m_bPlates = m_aPlates[0] != -1 && m_aRoots[0] != -1;
		// our standing birds and the pigeon of the game, whose toes have no joints. The models that land keep the wings of the clip
		if (entity.GetVObject() && (m_Joints || anim.GetBoneIndex("LLegToe1a") == -1))
			m_Fold = GZ_BirdFolds.Get(entity.GetVObject().GetResourceName());
		if (m_Fold)
		{
			foreach (string part : GZ_BirdFolds.BONES)
			{
				m_aFoldBones.Insert(anim.GetBoneIndex("L_" + part));
				m_aFoldBones.Insert(anim.GetBoneIndex("R_" + part));
			}
		}
		m_aTips.Clear();
		foreach (string tip : {"wrist_5a", "wrist_5b", "wrist_3b", "wrist_2b"})
		{
			m_aTips.Insert(anim.GetBoneIndex("L_" + tip));
			m_aTips.Insert(anim.GetBoneIndex("R_" + tip));
		}
		m_aToes.Clear();
		m_aHeels.Clear();
		foreach (string side : {"L", "R"})
		{
			m_aToes.Insert(anim.GetBoneIndex(side + "LegDigit11"));
			m_aToes.Insert(anim.GetBoneIndex(side + "LegDigit21"));
			m_aToes.Insert(anim.GetBoneIndex(side + "LegDigit31"));
			m_aHeels.Insert(anim.GetBoneIndex(side + "LegDigit32"));
		}

		m_aClaws.Clear();
		if (anim.GetBoneIndex("LLegToe1a") != -1)
		{
			foreach (string foot : {"L", "R"})
			{
				for (int t = 1; t <= 4; t++)
				{
					foreach (string joint : {"a", "b", "c"})
						m_aClaws.Insert(anim.GetBoneIndex(foot + "LegToe" + t + joint));
				}
			}
			foreach (int claw : m_aClaws)
				Set(entity, anim, claw, vector.Zero, "1 1 1");
			m_Legs.m_Grip = m_Grip;
		}
		else
		{
			m_Legs.m_Grip = null;
		}
		m_Grip.Forget();
		m_iMeasure = 3;
		m_iHold = 0;
		m_fHeld = 0;

		if (wing != "1 1 1")
		{
			Set(entity, anim, m_iLeftArm, vector.Zero, wing);
			Set(entity, anim, m_iRightArm, vector.Zero, wing);
		}
		if (tail != "1 1 1")
			Set(entity, anim, m_iTail, vector.Zero, tail);
		if (head != 1)
			Set(entity, anim, m_iHead, vector.Zero, Vector(head, head, head));
	}

	//------------------------------------------------------------------------------------------------
	//! What the legs do to the rest of the body: the head nods, and it stays level while the body leans from side to side
	void Follow()
	{
		// about 30 % of the length of a step in front and behind, at most 15 degrees
		m_fNod = m_Legs.m_fNod * m_fHeadBob * 13;
		m_fRoll = -m_Legs.m_fBodyRoll;
		m_fTurn = -m_Legs.m_fBodyTurn;
	}

	//------------------------------------------------------------------------------------------------
	//! Degrees the body tips forward at the hips, the legs have to know
	float GetPitch()
	{
		if (!m_Joints)
			return 0;
		return HIPS * Math.Clamp(m_fLean * m_Joints.m_fLean, 0, 1.2) + m_fTip;
	}

	//------------------------------------------------------------------------------------------------
	void Stand()
	{
		m_fNod = 0;
		m_fRoll = 0;
		m_fTurn = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Head and neck go back to where they belong, softly. k: part of the way in this frame
	void Calm(float k)
	{
		m_fNod = Less(m_fNod, k);
		m_fRoll = Less(m_fRoll, k);
		m_fTurn = Less(m_fTurn, k);
	}

	//------------------------------------------------------------------------------------------------
	//! The same for all that a sitting bird does with its body
	void Straighten(float k)
	{
		Calm(k);
		m_fLook = Less(m_fLook, k);
		if (m_fLean < 0.01)
			m_fLean = 0;
		else
			m_fLean -= m_fLean * k;
	}

	//------------------------------------------------------------------------------------------------
	protected float Less(float value, float k)
	{
		value -= value * k;
		if (Math.AbsFloat(value) < 0.3)
			return 0;
		return value;
	}

	//------------------------------------------------------------------------------------------------
	//! Lets go of the ground. What head and neck were doing fades in the air
	void Release()
	{
		m_fTip = 0;
		m_fGrip = 0;
		m_bStill = false;
		m_iHold = 0;
		m_fHeld = 0;
		m_fSweep = 0;
		m_vArm = vector.Zero;
		m_vHand = vector.Zero;
		m_fUneven = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! After a change of the model: moves the head to where it was seen before (in the space of the model), Settle takes it to its new place
	void KeepHead(IEntity entity, vector way)
	{
		Animation anim = entity.GetAnimation();
		if (!anim || m_iNeck3 == -1 || m_iHead == -1)
			return;

		vector neck[4], head[4];
		anim.GetBoneMatrix(m_iNeck3, neck);
		anim.GetBoneMatrix(m_iHead, head);
		for (int i = 0; i < 3; i++)
		{
			m_vNeckShift[i] = m_vNeckShift[i] + vector.Dot(way * 0.45, neck[i].Normalized());
			m_vHeadShift[i] = m_vHeadShift[i] + vector.Dot(way * 0.55, head[i].Normalized());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The same for the direction of the bill, in degrees up
	void KeepBill(float up)
	{
		m_fBillKeep += up;
	}

	//------------------------------------------------------------------------------------------------
	//! Pulls the head towards the body by up to this way, every frame a part of it
	//! \param part share of the way in this frame
	//! \param back share that Settle takes back in this frame
	void DrawIn(IEntity entity, vector way, float part, float back)
	{
		vector neck = m_vNeckShift;
		vector head = m_vHeadShift;
		float most = way.Length();
		if (most < 0.001 || neck.Length() + head.Length() > most)
			return;

		KeepHead(entity, way * Math.Min(part + back, 1));
	}

	//------------------------------------------------------------------------------------------------
	void Settle(float k)
	{
		m_fBillKeep = Less(m_fBillKeep, k);
		if (m_vNeckShift == vector.Zero && m_vHeadShift == vector.Zero)
			return;

		m_vNeckShift = m_vNeckShift * (1 - k);
		m_vHeadShift = m_vHeadShift * (1 - k);
		if (m_vNeckShift.LengthSq() + m_vHeadShift.LengthSq() < 0.0000005)
		{
			m_vNeckShift = vector.Zero;
			m_vHeadShift = vector.Zero;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		m_vNeckShift = vector.Zero;
		m_vHeadShift = vector.Zero;
		m_fBillKeep = 0;
		Stand();
		m_fLean = 0;
		m_fTip = 0;
		m_fLook = 0;
		m_fTail = 0;
		m_fTailEnd = 0;
		m_fGrip = 0;
		m_bStill = false;
		m_iHold = 0;
		m_fHeld = 0;
		m_fSweep = 0;
		m_fClose = 0;
		m_fShut = 1;
		m_fLift = 0;
		m_fSettle = 0;
		m_fSpread = 0;
		m_fStroke = 0;
		m_fTwist = 0;
		m_fBent = 0;
		m_vArm = vector.Zero;
		m_vHand = vector.Zero;
		m_fUneven = 0;
		Level();
	}

	//------------------------------------------------------------------------------------------------
	//! Nothing special in flight
	void Level()
	{
		m_vAir = vector.Zero;
		m_fTailTwist = 0;
		m_fTailTurn = 0;
		m_fTailFan = 0;
		m_fTailOpen = 0;
		m_fTipLeft = 0;
		m_fTipRight = 0;
		m_fFlutter = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Degrees the outer half of the tail is bent up (+) or down (-) by the animation alone, without what is taken back of it here
	float GetTailBend(IEntity entity)
	{
		Animation anim = entity.GetAnimation();
		if (!anim || m_iTail == -1 || m_iTailEnd == -1)
			return 0;

		vector base[4], end[4];
		anim.GetBoneMatrix(m_iTail, base);
		anim.GetBoneMatrix(m_iTailEnd, end);
		float bend = Math.Asin(Math.Clamp(end[0].Normalized()[1], -1, 1)) - Math.Asin(Math.Clamp(base[0].Normalized()[1], -1, 1));
		bend = bend * Math.RAD2DEG;
		if (m_fShownEnd < 500)
			bend += m_fShownEnd;
		return bend;
	}

	//------------------------------------------------------------------------------------------------
	//! Degrees the outer feathers of the tail stand off to each side in the animation alone, without what is added here. 52 when the tail is at rest
	float GetTailSpread(IEntity entity)
	{
		Animation anim = entity.GetAnimation();
		if (!anim || m_iFanLeft == -1 || m_iFanRight == -1)
			return 52;

		vector left[4], right[4];
		anim.GetBoneMatrix(m_iFanLeft, left);
		anim.GetBoneMatrix(m_iFanRight, right);
		float spread = Math.Asin(Math.Clamp(right[0].Normalized()[0], -1, 1)) - Math.Asin(Math.Clamp(left[0].Normalized()[0], -1, 1));
		spread = spread * 0.5 * Math.RAD2DEG;
		if (m_fShownFan < 500)
			spread -= m_fShownFan;
		return spread;
	}

	//------------------------------------------------------------------------------------------------
	//! After a change of the model: every bone is set again, whatever it was before
	void SetAnew()
	{
		m_fShownLean = 1000;
		m_fShownLook = 1000;
		m_fShownNod = 1000;
		m_fShownRoll = 1000;
		m_fShownTurn2 = 1000;
		m_fShownCurl = 1000;
		m_fShownTail = 1000;
		m_fShownSweep = 1000;
		m_vShownAir = "1000 0 0";
		m_fShownFan = 1000;
		m_fShownEnd = 1000;
		m_bTips = true;
		m_fShownBeak = 1000;
		m_fShownClose = 1000;
		m_vShownArm = "1000 0 0";
	}

	//------------------------------------------------------------------------------------------------
	//! Lays the toes around a cable, one per foot and frame
	void HoldCable(IEntity entity, vector point, vector along, float radius, float scale)
	{
		if (m_iHold >= 4 || !m_Grip.IsMeasured())
			return;

		Animation anim = entity.GetAnimation();
		m_Grip.SetCable(point, along, radius);
		vector world[4];
		entity.GetWorldTransform(world);
		foreach (int i, string ankle : ANKLE_BONES)
		{
			vector foot[4], place[4];
			anim.GetBoneMatrix(anim.GetBoneIndex(ankle), foot);
			for (int k = 0; k < 3; k++)
				place[k] = world[k].Normalized();
			place[3] = foot[3].Multiply4(world);
			m_Grip.Fit(entity, i, m_iHold, foot, place, scale);
		}
		m_iHold++;
	}

	//------------------------------------------------------------------------------------------------
	//! Moves only the bones that changed
	void Apply(IEntity entity)
	{
		Animation anim = entity.GetAnimation();
		if (!anim)
			return;

		bool air = vector.DistanceSq(m_vAir, m_vShownAir) > 0.25 || (m_vAir == vector.Zero && m_vShownAir != vector.Zero);
		bool shifts = m_vHeadShift != m_vShownShift || m_fBillKeep != m_fShownBill;
		bool nods = shifts || Changed(m_fNod, m_fShownNod, 0.3) || Changed(m_fRoll, m_fShownRoll, 0.3) || Changed(m_fTurn, m_fShownTurn2, 0.3);
		if (m_Joints)
		{
			if (air || nods || m_fTip > 0 || Changed(m_fLean, m_fShownLean, 0.01) || Changed(m_fLook, m_fShownLook, 0.5))
				Neck(entity, anim);
		}
		else if (air || nods || Changed(m_fLean, m_fShownLean, 0.01))
		{
			if (Changed(m_fLean, m_fShownLean, 0.01))
				Set(entity, anim, m_iSpine, Vector(-38 * m_fLean, 0, 0), "1 1 1");
			Set(entity, anim, m_iNeck2, Vector(-34 * m_fLean + m_vAir[0] * BEND[1], 0, 0), "1 1 1");
			Set(entity, anim, m_iNeck1, Vector(-52 * m_fLean - m_fNod + m_vAir[0] * BEND[0], m_vAir[1] * NECK, m_vAir[2] * NECK + m_fTurn), "1 1 1");
			m_fShownLean = m_fLean;
		}
		if (!m_Joints && (air || nods || Changed(m_fLook, m_fShownLook, 0.5)))
		{
			// the neck takes its share, or the skin twists under the head
			Set(entity, anim, m_iNeck3, Vector(m_vAir[0] * BEND[2], -NECK * m_fLook, 0), "1 1 1", m_vNeckShift);
			Set(entity, anim, m_iHead, Vector(m_vAir[0] * BEND[3] + m_fNod + m_fBillKeep, (1 - NECK) * m_vAir[1] + m_fRoll, (1 - NECK) * (m_fLook + m_vAir[2])), Vector(m_fHead, m_fHead, m_fHead), m_vHeadShift);
			m_vShownShift = m_vHeadShift;
			m_fShownBill = m_fBillKeep;
			m_fShownLook = m_fLook;
			m_fShownNod = m_fNod;
			m_fShownRoll = m_fRoll;
			m_fShownTurn2 = m_fTurn;
			m_vShownAir = m_vAir;
		}
		if (Changed(m_fTail, m_fShownTail, 0.5) || Changed(m_fTailTwist, m_fShownTwist, 0.4) || Changed(m_fTailTurn, m_fShownTurn, 0.4))
		{
			Set(entity, anim, m_iTail, Vector(m_fTail, m_fTailTwist, m_fTailTurn), m_vTail);
			m_fShownTail = m_fTail;
			m_fShownTwist = m_fTailTwist;
			m_fShownTurn = m_fTailTurn;
		}
		float open = m_fTailFan + m_fTailOpen;
		if (Changed(open, m_fShownFan, 0.4) || Changed(m_fTailEnd, m_fShownEnd, 0.5))
		{
			Set(entity, anim, m_iFanLeft, Vector(m_fTailEnd, 0, -open), "1 1 1");
			Set(entity, anim, m_iFanRight, Vector(m_fTailEnd, 0, open), "1 1 1");
			Set(entity, anim, m_iTailEnd, Vector(m_fTailEnd, 0, 0), "1 1 1");
			m_fShownFan = open;
			m_fShownEnd = m_fTailEnd;
		}
		bool closes = m_Fold && (m_bPlates || m_fClose > 0 || m_fShownClose > 0 || m_fSpread > 0 || m_vShownWings[2] > 0);
		if (!closes && (m_bTips || m_fTipLeft != 0 || m_fTipRight != 0 || m_fFlutter != 0))
		{
			m_bTips = m_fTipLeft != 0 || m_fTipRight != 0 || m_fFlutter != 0;
			foreach (int i, int feather : m_aTips)
			{
				// the outer half bends most, every feather trembles for itself
				float bend = m_fTipLeft;
				if (i % 2 == 1)
					bend = m_fTipRight;
				if (i < 2)
					bend = bend * 0.45;
				else
					bend = bend * (1.15 - 0.12 * i) + m_fFlutter * Math.Sin(m_fFlutterTime + i * 2.1) + m_fFlutter * 0.5 * Math.Sin(m_fFlutterTime * 1.73 + i);
				Set(entity, anim, feather, Vector(bend, 0, 0), "1 1 1");
			}
		}
		if (m_iBeak != -1 && Changed(m_fBeak, m_fShownBeak, 0.4))
		{
			Set(entity, anim, m_iBeak, Vector(-m_fBeak, 0, 0), "1 1 1");
			m_fShownBeak = m_fBeak;
		}
		vector flap = m_vArm + m_vHand * 0.31;
		if (closes)
			m_fShownSweep = 1000;
		else if (Changed(m_fSweep, m_fShownSweep, 0.02) || vector.DistanceSq(flap, m_vShownArm) > 0.2 || (flap == vector.Zero && m_vShownArm != vector.Zero))
		{
			float left = 1;
			if (m_bGull)
				left = -1;
			vector arm = ARM * m_fSweep;
			vector hand = HAND * m_fSweep;
			Set(entity, anim, m_iLeftArm, (arm + m_vArm * (1 + m_fUneven)) * left, m_vWing);
			Set(entity, anim, m_iRightArm, arm + m_vArm * (1 - m_fUneven), m_vWing);
			Set(entity, anim, m_iLeftHand, (hand + m_vHand * (1 + m_fUneven)) * left, "1 1 1");
			Set(entity, anim, m_iRightHand, hand + m_vHand * (1 - m_fUneven), "1 1 1");
			m_fShownSweep = m_fSweep;
			m_vShownArm = flap;
		}
		if (m_Fold)
		{
			vector wings = Vector(m_fShut, m_fSettle, m_fSpread);
			vector beat = Vector(m_fStroke, m_fTwist, m_fBent * 60 + m_fUneven * 30);
			if (Changed(m_fClose, m_fShownClose, 0.004) || Changed(m_fLift, m_fShownLift, 0.01) || vector.DistanceSq(wings, m_vShownWings) > 0.00001 || m_fSpread > 0 && vector.DistanceSq(beat, m_vShownBeat) > 0.1)
			{
				LayWings(entity, anim);
				m_vShownWings = wings;
				m_vShownBeat = beat;
				m_fShownLift = m_fLift;
			}
		}
		if (!m_bToes)
			return;

		if (!m_aClaws.IsEmpty() && !m_Grip.IsMeasured() && m_bStill)
		{
			// straight toes for a moment, to see where their joints are
			m_iMeasure--;
			if (m_iMeasure > 0)
				return;
			m_Grip.Measure(anim, m_aClaws);
			m_fShownCurl = 1000;
		}

		if (m_iHold == 4)
			m_fHeld = Math.Min(m_fHeld + 0.12, 1);
		float curl = m_fGrip + m_fHeld * 100;
		for (int j = 0; j < 8; j++)
			curl += m_Legs.GetToe(j / 4, j % 4) * (1 + j * 0.37);
		foreach (int c, int claw : m_aClaws)
			curl += m_Legs.GetToe(c / 12, (c / 3) % 4, c % 3) * (1 + c * 0.17);
		if (!m_aClaws.IsEmpty())
		{
			if (Changed(curl, m_fShownCurl, 0.4))
			{
				foreach (int k, int part : m_aClaws)
				{
					float angle = m_fGrip * GRIP[k % 3] + m_Legs.GetToe(k / 12, (k / 3) % 4, k % 3);
					if (m_fHeld > 0)
						angle += (m_Grip.m_aAngle[k] - angle) * m_fHeld;
					if ((k / 3) % 4 == 3)
						angle = -angle;
					Set(entity, anim, part, Vector(angle, 0, 0), "1 1 1");
				}
				m_fShownCurl = curl;
			}
		}
		else if (Changed(curl, m_fShownCurl, 0.4))
		{
			// around a cable, down to the ground, and closed while a foot swings forward
			foreach (int t, int toe : m_aToes)
				Set(entity, anim, toe, Vector(m_fGrip + m_Legs.GetToe(t / 3, t % 3), 0, 0), "1 1 1");
			foreach (int h, int heel : m_aHeels)
				Set(entity, anim, heel, Vector(-m_fGrip - m_Legs.GetToe(h, 3), 0, 0), "1 1 1");
			m_fShownCurl = curl;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Back, neck and head of our own models: every joint takes its share, and turns where the skin bends
	protected void Neck(IEntity entity, Animation anim)
	{
		float lean = m_fLean * m_Joints.m_fLean;
		float back = 0;
		foreach (float down : DOWN)
			back += down * lean;
		back = Math.Clamp(back + GetPitch() - m_fTip - BILL, 0, 40) + m_fTip;
		float look = m_fLook;
		array<vector> at = m_Joints.m_aAt;
		Set(entity, anim, m_iSpine, Vector(-DOWN[0] * lean, 0, 0), "1 1 1", "0 0 0", at[0]);
		Set(entity, anim, m_iChest, Vector(-DOWN[1] * lean, -ROUND[0] * look, ROUND[0] * look), "1 1 1", "0 0 0", at[1]);
		Set(entity, anim, m_iNeck1, Vector(-DOWN[2] * lean - m_fNod + m_vAir[0] * BEND[0], m_vAir[1] * NECK - ROUND[1] * look, m_vAir[2] * NECK + m_fTurn + 0.078 * look), "1 1 1", "0 0 0", at[2]);
		Set(entity, anim, m_iNeck2, Vector(-DOWN[3] * lean + m_vAir[0] * BEND[1], -ROUND[2] * look, 0), "1 1 1", "0 0 0", at[3]);
		Set(entity, anim, m_iNeck3, Vector(-DOWN[4] * lean + m_vAir[0] * BEND[2], -ROUND[3] * look, 0), "1 1 1", m_vNeckShift, at[4]);
		Set(entity, anim, m_iHead, Vector(back + m_vAir[0] * BEND[3] + m_fNod + m_fBillKeep, (1 - NECK) * m_vAir[1] + m_fRoll, ROUND[4] * look + (1 - NECK) * m_vAir[2]), Vector(m_fHead, m_fHead, m_fHead), m_vHeadShift, at[5]);
		m_fShownLean = m_fLean;
		m_vShownShift = m_vHeadShift;
		m_fShownBill = m_fBillKeep;
		m_fShownLook = m_fLook;
		m_fShownNod = m_fNod;
		m_fShownRoll = m_fRoll;
		m_fShownTurn2 = m_fTurn;
		m_vShownAir = m_vAir;
	}

	//------------------------------------------------------------------------------------------------
	//! All bones of the wings. Closed: every section by its own turn from the folded wing of the clip to where our closed wing lies. Open: from the same
	//! folded wing to the spread one. When they are closed the closed wings of the model take their place
	protected void LayWings(IEntity entity, Animation anim)
	{
		float shut = 0;
		if (m_bPlates)
			shut = Math.Clamp(m_fShut, 0, 1);
		float size = 1 - 0.35 * shut;
		if (shut >= 1)
			size = 0.001;
		foreach (int i, int bone : m_aFoldBones)
		{
			if (shut >= 1 && i > 1)
				break;      // hidden together with the arm

			int side = i % 2;
			float mirror = 1;
			float more = m_fUneven;
			if (side == 0)
				mirror = -1;
			else
				more = -m_fUneven;
			float spread = Math.Clamp(m_fSpread * (1 + more), 0, 1);
			float close = m_fClose * (1 - spread);
			vector turn = m_Fold.m_aTurns[i] * close;
			if (i > 1)
			{
				float open = spread;
				if (i > 3 && i < 18 || i > 25)
					open *= 1 - 0.42 * m_fBent;     // the bones of the hand
				SetWing(entity, anim, bone, turn, m_Fold.m_aOpen[i], open, 0, 0, side, "1 1 1", vector.Zero);
				continue;
			}
			vector whole = m_vWing * (size * (1 + (m_Fold.m_fSize - 1) * close));
			float up = Math.Clamp(Math.Max(close + spread, m_fLift), 0, 1);
			if (shut >= 1)
				up = 0;         // inside the body
			float raise = m_fStroke * spread + RAISE * m_fLift * (1 - close) * (1 - spread);
			SetWing(entity, anim, bone, turn, m_Fold.m_aOpen[i], spread, raise * mirror, -m_fTwist * spread, side, whole, m_Fold.m_aWay[side] * up);
		}
		if (m_bPlates)
		{
			float shown = 0.001;
			if (shut > 0)
				shown = 0.75 + 0.25 * shut;
			float skin = 1;
			if (shut >= 1)
				skin = 0.001;
			foreach (int root : m_aRoots)
				Set(entity, anim, root, vector.Zero, Vector(skin, skin, skin));
			vector held = PLATE_OUT * (m_fSettle * m_fSettle);
			foreach (int p, int plate : m_aPlates)
			{
				if (p < 2)
					Set(entity, anim, plate, held, Vector(shown, shown, shown));
				else
					Set(entity, anim, plate, Vector(-held[0], held[1], -held[2]), Vector(shown, shown, shown));
			}
		}
		m_fShownClose = m_fClose;
		m_bTips = true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param turn   degrees as in Set, comes last
	//! \param open   axis and degrees of the way to the spread wing, of which this share is done
	//! \param stroke degrees around the axis of the beat
	//! \param twist  degrees around the axis that raises the leading edge
	protected void SetWing(IEntity entity, Animation anim, int bone, vector turn, vector open, float share, float stroke, float twist, int side, vector size, vector shift)
	{
		if (bone == -1)
			return;

		vector turned[4], mat[4];
		Math3D.AnglesToMatrix(turn, turned);
		float degrees = open.Length() * share;
		vector way = open.Normalized();
		for (int i = 0; i < 3; i++)
		{
			vector axis = vector.Zero;
			axis[i] = 1;
			if (twist != 0)
				axis = Spun(axis, m_Fold.m_aLong[side], twist);
			if (stroke != 0)
				axis = Spun(axis, m_Fold.m_aAxis[side], stroke);
			if (degrees > 0)
				axis = Spun(axis, way, degrees);
			mat[i] = (turned[0] * axis[0] + turned[1] * axis[1] + turned[2] * axis[2]) * size[i];
		}
		mat[3] = shift;
		anim.SetBoneMatrix(entity, bone, mat);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the vector turned around an axis of the length 1
	static vector Spun(vector v, vector axis, float degrees)
	{
		float c = Math.Cos(degrees * Math.DEG2RAD);
		float s = Math.Sin(degrees * Math.DEG2RAD);
		vector across = Vector(axis[1] * v[2] - axis[2] * v[1], axis[2] * v[0] - axis[0] * v[2], axis[0] * v[1] - axis[1] * v[0]);
		return v * c + across * s + axis * (vector.Dot(axis, v) * (1 - c));
	}

	//------------------------------------------------------------------------------------------------
	//! Before the model is changed: the bones of the wings as they were built, other models have other bones in their places
	void Free(IEntity entity)
	{
		Animation anim = entity.GetAnimation();
		if (!anim || !m_bPlates)
			return;

		foreach (int plate : m_aPlates)
			Set(entity, anim, plate, vector.Zero, "1 1 1");
		foreach (int root : m_aRoots)
			Set(entity, anim, root, vector.Zero, "1 1 1");
		foreach (int bone : m_aFoldBones)
			Set(entity, anim, bone, vector.Zero, "1 1 1");
	}

	//------------------------------------------------------------------------------------------------
	protected bool Changed(float now, float shown, float least)
	{
		return Math.AbsFloat(now - shown) > least || (now == 0 && shown != 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Set(IEntity entity, Animation anim, int bone, vector angles, vector size, vector shift = "0 0 0", vector around = "0 0 0")
	{
		if (bone == -1)
			return;

		vector mat[4];
		Math3D.AnglesToMatrix(angles, mat);
		mat[0] = mat[0] * size[0];
		mat[1] = mat[1] * size[1];
		mat[2] = mat[2] * size[2];
		mat[3] = shift;
		if (around != vector.Zero)
			mat[3] = shift + around - around.Multiply3(mat);
		anim.SetBoneMatrix(entity, bone, mat);
	}
}
