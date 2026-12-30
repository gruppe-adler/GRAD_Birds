//! One leg of a bird that walks
class GZ_BirdFoot
{
	int m_iShin = -1;       // bones: the thigh carries the shin of our models, the third one the shaft of the foot, then the foot itself
	int m_iShaft = -1;
	int m_iFoot = -1;
	int m_iToe = -1;
	vector m_mShin[4];      // how the animation holds them, in the space of the model
	vector m_mShaft[4];
	vector m_mFoot[4];
	vector m_vKnee;         // joints of a standing bird, in the space of the model
	vector m_vHeel;
	vector m_vHome;
	vector m_vShift;        // stands this far from its home, because there is nothing below that
	vector m_vAt;           // where the foot stands on the ground
	vector m_vDir;          // where its toes point
	vector m_vFrom;
	vector m_vFromDir;
	float m_fSwing = -1;    // 0..1 through the air, -1 = on the ground
	float m_fStep = 0;      // s, a single step in place takes this long; 0 = part of the walk
	float m_fRaise;         // how high the foot was when it left the ground
	float m_fPitch;         // degrees, toes up (+) or down (-)
	float m_fCurl;          // degrees the toes close
	float m_fTo;            // height of the ground where it comes down
	vector m_vNormal = "0 1 0";                 // slope the foot lies on
	vector m_vWant = "0 1 0";
	ref array<float> m_aToe = {0, 0, 0, 0};     // degrees the inner, middle, outer and hind toe bend down, at the foot
	ref array<float> m_aMid = {0, 0, 0, 0};     // and in their middle
	ref array<float> m_aTip = {0, 0, 0, 0};     // and before the claw
	ref array<float> m_aWant = {0, 0, 0, 0};
	int m_iFit;             // on a pole or a roof: this many toes have been laid on it
}

//! Walking birds: a foot stays where it stands while the body moves over it, then the leg folds at the heel, the toes close and swing
//! forward, open and come down in front. The body rises over the leg that carries it, leans to that side and turns a little with every step.
//! Feet lie on the slope they stand on, every toe bends down to what is below it or closes around an edge.
//! Length of the steps and share of the time on the ground follow the speed as measured by Hancock, Stevens and Biknevicius (2007, Ibis).
class GZ_BirdLegs
{
	protected static const float FEMUR = 0.25;      // share of a step that the knee takes part in
	protected static const float CROUCH = 0.1;      // a walking bird goes this much lower, share of the height of the knee
	protected static const float ROLL_OFF = 0.72;   // from this part of the time on the ground on, the foot rolls over its toes
	protected static const float TILT = 0.5;        // steepest slope a foot follows, sine
	protected static const float EDGE = 52;         // degrees a toe closes where nothing is below it
	protected static const float REACH = 1.12;      // farthest a foot is put ahead onto the prey, share of the height of the knee
	protected static const float STRAIGHT = 0.965;  // a leg that carries the bird is never longer than this share of its bones
	protected static const float OFF = 38;          // degrees it is raised when it leaves the ground
	protected static const ref array<float> TOE_ANGLES = {0.52, 0, -0.6, Math.PI};
	protected static const ref array<float> TOE_LENGTHS = {0.76, 1, 0.78, 0.56};

	float m_fSpeed;         // m/s, set every frame by a walking bird
	float m_fPitch;         // degrees the body tips forward at the hips, set every frame
	protected float m_fShownPitch;
	float m_fWaddle = 1;    // how much the body leans from side to side
	bool m_bFeel = true;    // the feet feel for the ground: a few traces with every step, only for birds that are seen from near
	float m_fAhead = 0.052; // where the feet of the standing model are, ahead of its origin (scale 1)
	protected vector m_vSeen;
	protected int m_iQuiet;
	float m_fHold;          // > 0: one foot goes forward and stands on the prey, share of the height of the knee
	vector m_vPrey;         // what it tears at, and half its width. 0 = not known
	float m_fPreyWidth;
	protected bool m_bOnPrey;
	float m_fNod;           // -1 = head behind, 1 = head ahead of the body, for birds that bob their heads
	float m_fBodyRoll;      // degrees, what the neck has to take back so that the head stays level
	float m_fBodyTurn;
	float m_fStepLength;    // m, of the last step

	protected ref array<ref GZ_BirdFoot> m_aFeet = {};
	protected bool m_bReady;
	protected bool m_bPrepared;                     // the ground under the feet is known
	protected bool m_bActive;
	protected bool m_bBent;                         // bones are turned at present
	protected int m_iPelvis = -1;
	protected vector m_mPelvis[4];
	protected float m_fPhase;
	protected float m_fDuty = 0.7;
	protected float m_fWalk;                        // 0..1, how much the body takes part
	protected float m_fReach;                       // longest way of a foot on the ground, at scale 1
	protected float m_fCentre;                      // middle of that way against the standing foot
	protected float m_fHeight;                      // of the knee
	protected float m_fHip;
	protected float m_fToe;                         // from the joint of the toes to where the foot rolls off
	protected float m_fToeLength;                   // middle toe with its claw
	protected float m_fSettle;                      // s until the toes have found their place
	protected ref TraceParam m_Trace = new TraceParam();
	ref GZ_BirdGrip m_Grip;                         // lays the toes on poles and roofs
	vector m_vAim;                                  // turns on the spot: where it is going to look, 0 = nowhere else
	protected float m_fRise;                        // the body goes up or down with the ground below both feet, at scale 1
	protected float m_fWeight;                      // -1 = all on the left foot, 1 = on the right one, in single steps
	protected ref array<ref GZ_BirdFoot> m_aAir = {};   // the legs of a flying bird
	protected ref array<ref GZ_BirdFoot> m_aLive = {};  // the same as the animation holds them in this frame
	protected float m_fOut = -1;                    // how far they are out of the feathers
	protected float m_fSink;                        // the body goes down, share of the height of the knee
	protected bool m_bJumps;                        // off the ground with both feet
	protected float m_fJump = -1;                   // 0..1 through a hop
	protected vector m_vKneeAt;
	protected vector m_vHeelAt;

	//------------------------------------------------------------------------------------------------
	//! Where the joints of the model are: height over the foot and metres in front of it, at scale 1
	void SetJoints(vector knee, vector heel, float toe)
	{
		m_fToeLength = toe;
		m_fToe = toe * 0.5;
		m_vKneeAt = Vector(0, knee[0], knee[1]);
		m_vHeelAt = Vector(0, heel[0], heel[1]);
		m_bReady = false;
	}

	//------------------------------------------------------------------------------------------------
	bool IsActive()
	{
		return m_bActive || m_fSpeed > 0 || Math.AbsFloat(m_fPitch - m_fShownPitch) > 0.3;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts one foot on the prey, or takes it off when the width is 0
	void Grab(vector prey, float width)
	{
		m_vPrey = prey;
		m_fPreyWidth = width;
		m_bOnPrey = false;
		m_fHold = 0;
		if (width > 0)
			m_fHold = 0.7;
		m_bActive = true;
		m_fSettle = 0.4;
	}

	//------------------------------------------------------------------------------------------------
	//! Stands on its feet already
	bool IsReady()
	{
		return m_bReady;
	}

	//------------------------------------------------------------------------------------------------
	//! In flight: forget the ground
	void Reset(IEntity entity)
	{
		m_vAim = vector.Zero;
		m_fPitch = 0;
		m_fShownPitch = 0;
		m_fRise = 0;
		m_fWeight = 0;
		m_fSpeed = 0;
		m_bActive = false;
		m_bReady = false;
		m_fWalk = 0;
		m_fNod = 0;
		m_fBodyRoll = 0;
		m_fBodyTurn = 0;
		m_fSink = 0;
		m_fJump = -1;
		m_fHold = 0;
		foreach (GZ_BirdFoot old : m_aFeet)
		{
			for (int i = 0; i < 4; i++)
			{
				old.m_aToe[i] = 0;
				old.m_aMid[i] = 0;
				old.m_aTip[i] = 0;
			}
		}
		if (!m_bBent || !entity)
			return;

		m_bBent = false;
		Animation anim = entity.GetAnimation();
		if (!anim)
			return;

		vector none[4];
		Math3D.MatrixIdentity4(none);
		if (m_iPelvis != -1)
			anim.SetBoneMatrix(entity, m_iPelvis, none);
		foreach (GZ_BirdFoot foot : m_aFeet)
		{
			anim.SetBoneMatrix(entity, foot.m_iShin, none);
			anim.SetBoneMatrix(entity, foot.m_iShaft, none);
			anim.SetBoneMatrix(entity, foot.m_iFoot, none);
			foot.m_fCurl = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The model was exchanged: all bones are straight again
	void Forget()
	{
		m_bBent = false;
		m_aAir.Clear();
		m_aLive.Clear();
		m_fOut = -1;
		Reset(null);
	}

	//------------------------------------------------------------------------------------------------
	//! The landing is over: what Reach did with the bones is taken back, from here on the bird walks on them
	void Free(IEntity entity)
	{
		Animation anim = entity.GetAnimation();
		if (!anim)
			return;

		vector none[4];
		Math3D.MatrixIdentity4(none);
		foreach (GZ_BirdFoot leg : m_aAir)
		{
			anim.SetBoneMatrix(entity, leg.m_iShin, none);
			anim.SetBoneMatrix(entity, leg.m_iShaft, none);
			anim.SetBoneMatrix(entity, leg.m_iFoot, none);
		}
		Forget();
	}

	//------------------------------------------------------------------------------------------------
	//! How far the body goes down with the knees bent by this share, at scale 1
	float GetDrop(float sink)
	{
		return sink * m_fHeight;
	}

	//------------------------------------------------------------------------------------------------
	//! How much higher the ground below the feet carries the body, at scale 1
	float GetRise()
	{
		return m_fRise;
	}

	//------------------------------------------------------------------------------------------------
	//! Both feet together: 0 = pushing off, 1 = landing, -1 = on the ground; sink: how far the knees bend
	void Hop(float part, float sink)
	{
		m_fJump = part;
		m_fSink = sink;
		m_bActive = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody comes near: feet and toes were only put down roughly, now they look for what is below them
	void Wake()
	{
		if (!m_bReady || m_bFeel)
			return;

		m_bFeel = true;
		m_bPrepared = false;
		m_bActive = true;
		foreach (GZ_BirdFoot foot : m_aFeet)
			foot.m_iFit = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! One foot is on its way
	bool IsStepping()
	{
		foreach (GZ_BirdFoot foot : m_aFeet)
		{
			if (foot.m_fSwing >= 0)
				return true;
		}
		return false;
	}

	//! Between the toes of a flying bird with its legs out, in the space of the model
	vector Held(IEntity entity)
	{
		Animation anim = entity.GetAnimation();
		if (!anim || m_aAir.IsEmpty())
			return vector.Zero;

		vector held;
		vector mat[4];
		foreach (GZ_BirdFoot leg : m_aAir)
		{
			anim.GetBoneMatrix(leg.m_iFoot, mat);
			held = held + mat[3] * 0.25;
			anim.GetBoneMatrix(leg.m_iToe, mat);
			held = held + mat[3] * 0.25;
		}
		return held;
	}

	//------------------------------------------------------------------------------------------------
	//! The legs of a flying bird. part: 0 = hidden in its feathers, 1 = out; then the wanted directions of shin, shaft and foot
	//! in the space of the model (degrees, 0 = down, 90 = ahead)
	//! \param apart degrees one leg is further ahead than the other
	//! \param inward 0..1, how far the feet come together below the middle of the body
	//! \param live the animation moves the legs meanwhile: look at them in every frame, or both movements add up
	void Reach(IEntity entity, float part, float shin, float shaft, float sole, float apart = 0, float inward = 0, bool live = false)
	{
		Animation anim = entity.GetAnimation();
		if (!anim || part == m_fOut && part == 0)
			return;

		m_fOut = part;
		if (m_aAir.IsEmpty())
		{
			foreach (string side : {"L", "R"})
			{
				GZ_BirdFoot leg = new GZ_BirdFoot();
				leg.m_iShin = anim.GetBoneIndex(side + "Leg1");
				leg.m_iShaft = anim.GetBoneIndex(side + "Leg3");
				leg.m_iFoot = anim.GetBoneIndex(side + "LegAnkle");
				int toe = anim.GetBoneIndex(side + "LegDigit21");
				if (leg.m_iShin == -1 || leg.m_iShaft == -1 || leg.m_iFoot == -1 || toe == -1)
				{
					m_aAir.Clear();
					return;
				}
				leg.m_iToe = toe;
				Look(anim, leg);
				m_aAir.Insert(leg);
				GZ_BirdFoot now = new GZ_BirdFoot();
				now.m_iShin = leg.m_iShin;
				now.m_iShaft = leg.m_iShaft;
				now.m_iFoot = leg.m_iFoot;
				now.m_iToe = toe;
				m_aLive.Insert(now);
			}
		}

		ref array<ref GZ_BirdFoot> legs = m_aAir;
		if (live)
		{
			legs = m_aLive;
			vector none[4];
			Math3D.MatrixIdentity4(none);
			foreach (GZ_BirdFoot l : legs)
			{
				anim.SetBoneMatrix(entity, l.m_iShin, none);
				anim.SetBoneMatrix(entity, l.m_iShaft, none);
				anim.SetBoneMatrix(entity, l.m_iFoot, none);
			}
			entity.Update();
			foreach (GZ_BirdFoot l2 : legs)
				Look(anim, l2);
		}

		float size = Math.Clamp(part * 2.5, 0.01, 1);
		foreach (int i, GZ_BirdFoot leg : legs)
		{
			vector m1[4], m3[4], m4[4];
			float more = apart * (0.5 - i);
			Turn(0, Apart(leg.m_vHeel - leg.m_vKnee, shin + more), m1);
			m1[3] = leg.m_vKnee - leg.m_vKnee.Multiply3(m1);
			vector heel = leg.m_vHeel.Multiply4(m1);
			Turn(0, Apart(leg.m_vHome - leg.m_vHeel, shaft), m3);
			m3[3] = heel - leg.m_vHeel.Multiply3(m3);
			vector end = leg.m_vHome.Multiply4(m3);
			float aside = end[0] * inward;
			end[0] = end[0] - aside;
			m3[3] = m3[3] - Vector(aside * 0.5, 0, 0);
			Turn(0, Apart(leg.m_vAt - leg.m_vHome, sole), m4);
			m4[3] = end - leg.m_vHome.Multiply3(m4);
			Hang(entity, anim, leg, m1, m3, m4, size);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Notes where the bones of a leg are
	protected void Look(Animation anim, GZ_BirdFoot leg)
	{
		vector tip[4];
		anim.GetBoneMatrix(leg.m_iShin, leg.m_mShin);
		anim.GetBoneMatrix(leg.m_iShaft, leg.m_mShaft);
		anim.GetBoneMatrix(leg.m_iFoot, leg.m_mFoot);
		anim.GetBoneMatrix(leg.m_iToe, tip);
		leg.m_vKnee = leg.m_mShin[3];
		leg.m_vHeel = leg.m_mShaft[3];
		leg.m_vHome = leg.m_mFoot[3];
		leg.m_vAt = tip[3];
	}

	//------------------------------------------------------------------------------------------------
	//! Radians from the way a bone points to a wanted angle: 0 = down, 90 = ahead
	protected float Apart(vector way, float want)
	{
		float turn = want * Math.DEG2RAD - Math.Atan2(way[2], -way[1]);
		if (turn > Math.PI)
			turn -= Math.PI2;
		if (turn < -Math.PI)
			turn += Math.PI2;
		return turn;
	}

	//------------------------------------------------------------------------------------------------
	//! Degrees a toe bends down: 0 inner, 1 middle, 2 outer, 3 hind toe
	float GetToe(int side, int toe)
	{
		if (side >= m_aFeet.Count())
			return 0;
		return m_aFeet[side].m_aToe[toe];
	}

	//------------------------------------------------------------------------------------------------
	//! Degrees a toe bends down in its middle (joint 1) or before the claw (joint 2)
	float GetToe(int side, int toe, int joint)
	{
		if (side >= m_aFeet.Count())
			return 0;
		if (joint == 1)
			return m_aFeet[side].m_aMid[toe];
		if (joint == 2)
			return m_aFeet[side].m_aTip[toe];
		return m_aFeet[side].m_aToe[toe];
	}

	//------------------------------------------------------------------------------------------------
	//! Moves the joints of a toe towards the wanted angles
	protected void Claw(GZ_BirdFoot foot, int toe, float base, float middle, float tip, float quick)
	{
		foot.m_aToe[toe] = foot.m_aToe[toe] + (base - foot.m_aToe[toe]) * quick;
		foot.m_aMid[toe] = foot.m_aMid[toe] + (middle - foot.m_aMid[toe]) * quick;
		foot.m_aTip[toe] = foot.m_aTip[toe] + (tip - foot.m_aTip[toe]) * quick;
	}

	//------------------------------------------------------------------------------------------------
	//! The toes in a step: they peel off the ground from the foot to the claw, close in the air, open and spread before the foot comes down, and take hold
	protected void Claws(GZ_BirdFoot foot, float dt, float clutch)
	{
		float quick = Math.Min(dt * 30, 1);
		float s = foot.m_fSwing;
		if (s >= 0)
		{
			float closed = Smooth(s / 0.26) * (1 - Smooth((s - 0.46) / 0.34));
			float open = Math.Sin(Math.PI * Math.Clamp((s - 0.7) / 0.36, 0, 1));
			if (foot.m_fStep > 0)
				closed = closed * 0.7;      // only a small step on the spot
			foot.m_fCurl = closed;
			for (int i = 0; i < 3; i++)
				Claw(foot, i, 30 * closed - 15 * open, 48 * closed - 9 * open, 40 * closed - 4 * open, quick);
			Claw(foot, 3, 44 * closed - 10 * open, 36 * closed, 30 * closed, quick);
			return;
		}

		float roll = foot.m_fPitch;     // < 0: the heel is up already
		for (int t = 0; t < 4; t++)
		{
			float want = foot.m_aWant[t];
			int k = m_aFeet.Find(foot) * 12 + t * 3;
			if (foot.m_iFit == 4 && m_Grip)
				Claw(foot, t, m_Grip.m_aAngle[k], m_Grip.m_aAngle[k + 1], m_Grip.m_aAngle[k + 2] + 7, quick * 0.5);
			else if (t < 3)
				Claw(foot, t, want * 0.45 - 4 + roll * 0.5, want * 0.45 + 5 + 9 * clutch + roll * 0.45, want * 0.5 + 9 + 16 * clutch - roll * 0.35, quick);
			else
				Claw(foot, t, want * 0.45 - 3, want * 0.45 + 5 + 12 * clutch - roll * 0.4, want * 0.5 + 9 + 18 * clutch - roll * 0.5, quick);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the claws on the near side of the prey, or as far ahead as the leg allows
	protected void StepOnPrey(IEntity entity, GZ_BirdFoot foot, vector home, vector forward, vector pos, float scale, bool terrain)
	{
		float height = m_fHeight * scale;
		vector way = m_vPrey - home;
		float far = vector.Dot(way, forward);
		m_fHold = 0.3;
		if (m_fPreyWidth > 0)
			m_fHold = Math.Clamp((far - m_fPreyWidth * 0.75) / height, 0.3, REACH);
		vector at = home + forward * (m_fHold * height);
		if (!Feel(entity, foot, at, forward, pos, scale, terrain))
			foot.m_fTo = pos[1];        // starts inside the body

		// the body as a roll across the way of the bird: its collision has gaps
		float off = far - m_fHold * height;
		if (m_fPreyWidth <= 0 || Math.AbsFloat(off) >= m_fPreyWidth)
			return;

		float top = m_vPrey[1] + Math.Sqrt(m_fPreyWidth * m_fPreyWidth - off * off);
		top = Math.Min(top, pos[1] + height);
		if (top <= foot.m_fTo)
			return;

		foot.m_fTo = top;
		float slope = Math.Clamp(off / m_fPreyWidth, -TILT, TILT);
		foot.m_vWant = forward * -slope + vector.Up * Math.Sqrt(1 - slope * slope);
		foot.m_aWant[0] = 22;
		foot.m_aWant[1] = 18;
		foot.m_aWant[2] = 22;
		foot.m_aWant[3] = 30;
	}

	//------------------------------------------------------------------------------------------------
	//! Looks for a place to stand. Where nothing is below the foot, on a pole or at an edge, it goes closer to the other one
	protected bool Hold(IEntity entity, GZ_BirdFoot foot, inout vector at, vector dir, vector pos, vector right, vector forward, float scale, bool terrain)
	{
		foot.m_vShift = vector.Zero;
		if (Feel(entity, foot, at, dir, pos, scale, terrain))
			return true;

		for (int i = 1; i < 4; i++)
		{
			vector shift = Vector(-0.25 * i * foot.m_vHome[0], 0, 0);
			for (int k = 0; k < 3; k++)
			{
				shift[2] = m_fToeLength * (0.3 * k * (1 - k * 1.5));      // here, a bit back, a bit ahead
				vector near = at + right * (shift[0] * scale) + forward * (shift[2] * scale);
				if (!Feel(entity, foot, near, dir, pos, scale, terrain))
					continue;

				foot.m_vShift = shift;
				at = near;
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Looks at the ground where a foot will stand. False = nothing there that it can stand on
	protected bool Feel(IEntity entity, GZ_BirdFoot foot, vector at, vector dir, vector pos, float scale, bool terrain)
	{
		foot.m_fTo = pos[1];
		foot.m_vWant = vector.Up;
		for (int i = 0; i < 4; i++)
			foot.m_aWant[i] = 0;
		float most = 0.45 * m_fHeight * scale;
		if (!m_bFeel)
		{
			if (terrain)
				foot.m_fTo = pos[1] + Math.Clamp(entity.GetWorld().GetSurfaceY(at[0], at[2]) - pos[1], -most, most);
			return true;
		}

		at[1] = pos[1];
		vector hit, normal;
		if (!Down(entity, at + vector.Up * most, most * 2, hit, normal))
			return false;

		foot.m_fTo = hit[1];
		normal[1] = Math.Max(normal[1], 0.05);
		normal.Normalize();
		float slope = Math.Sqrt(normal[0] * normal[0] + normal[2] * normal[2]);
		if (slope > TILT)
		{
			normal[0] = normal[0] * TILT / slope;
			normal[2] = normal[2] * TILT / slope;
			normal[1] = Math.Sqrt(1 - TILT * TILT);
		}
		if (!terrain)
		{
			// on a ridge or a rounded top the foot lies across it, not on one side
			vector front, back, any;
			float half = m_fToeLength * scale * 0.4;
			if (Down(entity, at + dir * half + vector.Up * most, most * 2, front, any) && Down(entity, at - dir * half + vector.Up * most, most * 2, back, any))
			{
				float rise = Math.Clamp((front[1] - back[1]) / (2 * half), -TILT, TILT);
				normal = vector.Up - dir * rise;
				normal.Normalize();
			}
		}
		foot.m_vWant = normal;

		// every toe: how far below or above the sole is the ground at its tip
		float inside = 1;
		if (foot.m_vHome[0] > 0)
			inside = -1;
		vector right = vector.Up * dir;
		for (int toe = 0; toe < 4; toe++)
		{
			float angle = TOE_ANGLES[toe];
			if (toe < 3)
				angle *= inside;
			float length = TOE_LENGTHS[toe] * m_fToeLength * scale * 0.9;
			vector way = dir * Math.Cos(angle) + right * Math.Sin(angle);
			vector tip = hit + way * length;
			tip[1] = hit[1] - (normal[0] * way[0] + normal[2] * way[2]) / normal[1] * length;
			vector below, side;
			if (Down(entity, tip + vector.Up * (length * 0.5), length * 1.3, below, side))
				foot.m_aWant[toe] = Math.Asin(Math.Clamp((tip[1] - below[1]) / length, -0.3, 0.78)) * Math.RAD2DEG;
			else
				foot.m_aWant[toe] = EDGE;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Down(IEntity entity, vector top, float depth, out vector hit, out vector normal)
	{
		m_Trace.Start = top;
		m_Trace.End = top - vector.Up * depth;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		m_Trace.Exclude = entity;
		float part = entity.GetWorld().TraceMove(m_Trace, null);
		if (part >= 1 || part <= 0)
			return false;

		hit = vector.Lerp(m_Trace.Start, m_Trace.End, part);
		normal = m_Trace.TraceNorm;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Prepare(Animation anim, vector pos, vector right, vector forward, float scale)
	{
		m_iPelvis = anim.GetBoneIndex("Pelvis");
		if (m_iPelvis == -1 || !anim.GetBoneMatrix(m_iPelvis, m_mPelvis))
			return false;

		// the model has to stand: right after the change of the model it is still in the pose it was built in, then in the end of the landing
		vector left[4];
		int ankle = anim.GetBoneIndex("LLegAnkle");
		if (ankle == -1 || !anim.GetBoneMatrix(ankle, left))
			return false;
		bool quiet = vector.DistanceSq(left[3], m_vSeen) < 0.0000003;
		m_vSeen = left[3];
		if (quiet && Math.AbsFloat(left[3][2] - m_fAhead) < 0.016)
			m_iQuiet++;
		else
			m_iQuiet = 0;
		if (m_iQuiet < 2)
			return false;

		m_aFeet.Clear();
		foreach (string side : {"L", "R"})
		{
			GZ_BirdFoot foot = new GZ_BirdFoot();
			foot.m_iShin = anim.GetBoneIndex(side + "Leg1");
			foot.m_iShaft = anim.GetBoneIndex(side + "Leg3");
			foot.m_iFoot = anim.GetBoneIndex(side + "LegAnkle");
			if (foot.m_iShin == -1 || foot.m_iShaft == -1 || foot.m_iFoot == -1)
				return false;

			anim.GetBoneMatrix(foot.m_iShin, foot.m_mShin);
			anim.GetBoneMatrix(foot.m_iShaft, foot.m_mShaft);
			anim.GetBoneMatrix(foot.m_iFoot, foot.m_mFoot);
			foot.m_vHome = foot.m_mFoot[3];
			foot.m_vKnee = foot.m_vHome + m_vKneeAt;
			foot.m_vHeel = foot.m_vHome + m_vHeelAt;
			foot.m_vAt = ToWorld(foot.m_vHome, pos, right, forward, scale);
			foot.m_vDir = forward;
			m_aFeet.Insert(foot);
			m_bPrepared = false;
			m_fHip = foot.m_mShin[3][1];
		}

		m_fHeight = m_vKneeAt[1];
		float full = 0.985 * (vector.Distance(m_vKneeAt, m_vHeelAt) + m_vHeelAt.Length());
		float low = m_fHeight * (1 - CROUCH);
		m_fReach = 2 * Math.Sqrt(Math.Max(full * full - low * low, 0.04 * m_fHeight * m_fHeight)) / (1 - FEMUR);
		m_fCentre = m_vKneeAt[2] / (1 - FEMUR);
		m_bReady = true;
		m_fSettle = 0.5;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Point on the ground below a point of the model
	protected vector ToWorld(vector local, vector pos, vector right, vector forward, float scale)
	{
		return pos + right * (local[0] * scale) + forward * (local[2] * scale);
	}

	//------------------------------------------------------------------------------------------------
	protected float Smooth(float x)
	{
		x = Math.Clamp(x, 0, 1);
		return x * x * (3 - 2 * x);
	}

	//------------------------------------------------------------------------------------------------
	protected void Lift(GZ_BirdFoot foot, float time, float raise)
	{
		foot.m_vFrom = foot.m_vAt;
		foot.m_vFromDir = foot.m_vDir;
		foot.m_fSwing = 0;
		foot.m_iFit = 0;
		foot.m_fStep = time;
		foot.m_fRaise = raise;
	}

	//------------------------------------------------------------------------------------------------
	//! Moves feet and body on and sets the bones. pos: where the bird stands, forward: level
	void Update(IEntity entity, float dt, vector pos, vector forward, float scale, bool terrain)
	{
		float speed = m_fSpeed;
		m_fSpeed = 0;
		Animation anim = entity.GetAnimation();
		if (!anim || m_vKneeAt[1] <= 0)
			return;

		forward[1] = 0;
		forward.Normalize();
		vector right = vector.Up * forward;
		if (!m_bReady && !Prepare(anim, pos, right, forward, scale))
			return;

		if (!m_bPrepared)
		{
			m_bPrepared = true;
			foreach (GZ_BirdFoot stands : m_aFeet)
			{
				if (!Hold(entity, stands, stands.m_vAt, forward, pos, right, forward, scale, terrain))
					stands.m_fTo = pos[1];
				stands.m_vAt[1] = stands.m_fTo;
			}
		}
		if (m_fJump >= 0)
		{
			m_bPrepared = m_fJump < 1;      // it comes down somewhere else: the feet look for the ground again
			Jump(entity, anim, pos, right, forward, scale);
			return;
		}
		m_bJumps = false;

		bool walks = speed > 0.02;
		bool started = walks && m_fWalk < 0.02 && !m_bActive;
		m_fWalk += (walks - m_fWalk) * Math.Min(dt * 7, 1);
		if (!walks && m_fWalk < 0.01)
			m_fWalk = 0;

		float stride = 1;
		if (walks)
		{
			float hip = m_fHip * scale;
			float froude = speed * speed / (9.81 * hip);
			m_fDuty = Math.Clamp(0.56 * Math.Pow(froude, -0.14), 0.4, 0.74);
			stride = Math.Min(2.14 * Math.Pow(froude, 0.26) * hip, m_fReach * scale / m_fDuty);
			m_fStepLength = stride * 0.5;
			if (started)
				m_fPhase = m_fDuty;
			m_fPhase += speed * dt / stride;
			m_fPhase -= Math.Floor(m_fPhase);
		}

		bool busy = walks || m_fWalk > 0;
		// a bird that turns puts its feet where they will be right at the end of the turn, first the one on that side
		vector aim = forward;
		vector aside = right;
		int lead = -1;
		if (!walks && m_vAim != vector.Zero)
		{
			aim = m_vAim;
			aside = vector.Up * aim;
			lead = 0;
			if (vector.Dot(right, aim) > 0)
				lead = 1;
		}
		foreach (int i, GZ_BirdFoot foot : m_aFeet)
		{
			vector home = ToWorld(foot.m_vHome, pos, right, forward, scale);
			float part = m_fPhase + i * 0.5;
			part -= Math.Floor(part);
			foot.m_fCurl = 0;
			foot.m_fPitch = 0;
			if (walks)
			{
				foot.m_vShift = vector.Zero;
				if (part >= m_fDuty && foot.m_fSwing < 0)
				{
					Lift(foot, 0, m_fToe * Math.Sin(OFF * Math.DEG2RAD) * scale);
					Feel(entity, foot, home + forward * (m_fCentre * scale + stride * m_fDuty * 0.5 + (1 - part) * stride), forward, pos, scale, terrain);
				}
				if (part < m_fDuty && foot.m_fSwing >= 0)
					foot.m_fSwing = -1;
				if (foot.m_fSwing >= 0)
				{
					foot.m_fSwing = (part - m_fDuty) / (1 - m_fDuty);
					foot.m_fStep = 0;
					float ahead = m_fCentre * scale + stride * m_fDuty * 0.5 + (1 - part) * stride;
					foot.m_vAt = vector.Lerp(foot.m_vFrom, home + forward * ahead, Smooth(foot.m_fSwing));
					foot.m_vDir = vector.Lerp(foot.m_vFromDir, forward, Smooth(foot.m_fSwing));
				}
				else if (part > m_fDuty * ROLL_OFF)
				{
					float off = (part / m_fDuty - ROLL_OFF) / (1 - ROLL_OFF);
					foot.m_fPitch = -OFF * off * off;
				}
			}
			else
			{
				// stops or turns on the spot: the feet are put back below the body one after the other
				float time = 0.15 + 0.09 * scale;
				home = ToWorld(foot.m_vHome, pos, aside, aim, scale);
				bool holds = m_fHold > 0 && i == 0;
				home = home + aside * (foot.m_vShift[0] * scale) + aim * (foot.m_vShift[2] * scale);
				if (holds && m_bOnPrey)
					home = home + aim * (m_fHold * m_fHeight * scale);
				if (foot.m_fSwing < 0)
				{
					GZ_BirdFoot other = m_aFeet[1 - i];
					vector gap = home - foot.m_vAt;
					gap[1] = 0;
					float off = gap.Length() / (m_fHeight * scale) + (1 - vector.Dot(foot.m_vDir, aim)) * 2.5;
					bool waits = lead == 1 - i && 1 - vector.Dot(other.m_vDir, aim) > 0.03;
					if ((off > 0.13 && !waits || holds && !m_bOnPrey) && other.m_fSwing < 0 && m_fSink <= 0)
					{
						Lift(foot, time, 0);
						if (holds)
						{
							m_bOnPrey = true;
							StepOnPrey(entity, foot, ToWorld(foot.m_vHome, pos, aside, aim, scale), aim, pos, scale, terrain);
						}
						else
						{
							home = ToWorld(foot.m_vHome, pos, aside, aim, scale);
							Hold(entity, foot, home, aim, pos, aside, aim, scale, terrain);
						}
					}
				}
				if (foot.m_fSwing >= 0)
				{
					if (foot.m_fStep == 0)
						foot.m_fStep = time;
					foot.m_fSwing += dt / foot.m_fStep;
					foot.m_vAt = vector.Lerp(foot.m_vFrom, home, Smooth(foot.m_fSwing));
					foot.m_vDir = vector.Lerp(foot.m_vFromDir, aim, Smooth(foot.m_fSwing));
					if (foot.m_fSwing >= 1)
						foot.m_fSwing = -1;
				}
				if (foot.m_fSwing < 0 && foot.m_iFit < 4 && !terrain && m_bFeel && m_fHold == 0 && m_Grip)
				{
					// one toe per frame
					busy = true;
					if (m_Grip.IsMeasured())
					{
						vector place[4];
						place[1] = foot.m_vWant;
						place[2] = foot.m_vDir - place[1] * vector.Dot(place[1], foot.m_vDir);
						place[2].Normalize();
						place[0] = place[1] * place[2];
						place[3] = Vector(foot.m_vAt[0], foot.m_fTo + foot.m_vHome[1] * scale, foot.m_vAt[2]);
						m_Grip.SetCable(vector.Zero, vector.Zero, 0);
						m_Grip.Fit(entity, i, foot.m_iFit, foot.m_mFoot, place, scale);
						foot.m_iFit++;
					}
				}
			}
			foot.m_vDir[1] = 0;
			foot.m_vDir.Normalize();
			if (foot.m_fSwing >= 0)
			{
				foot.m_vAt[1] = foot.m_vFrom[1] + (foot.m_fTo - foot.m_vFrom[1]) * Smooth(foot.m_fSwing * 1.3);
				busy = true;
				m_fSettle = 0.4;
			}
			else
			{
				foot.m_vAt[1] = foot.m_fTo;
			}
			float quick = Math.Min(dt * 22, 1);
			foot.m_vNormal = foot.m_vNormal + (foot.m_vWant - foot.m_vNormal) * quick;
		}
		m_fSettle -= dt;
		if (m_fSink > 0)
			m_fSettle = 0.4;
		m_bActive = busy || m_fSettle > 0 || m_fWeight != 0;

		Rise(dt, pos, forward, scale);

		// the body: highest over the standing leg, towards that side, and the hip of the leg in front goes ahead
		float left = (m_fPhase - m_fDuty * 0.5) * Math.PI2;
		float weight = 0;
		if (!walks && m_aFeet[0].m_fSwing >= 0)
			weight = 1;
		else if (!walks && m_aFeet[1].m_fSwing >= 0)
			weight = -1;
		m_fWeight += (weight - m_fWeight) * Math.Min(dt * 14, 1);
		if (weight == 0 && Math.AbsFloat(m_fWeight) < 0.02)
			m_fWeight = 0;
		float side = m_fWeight * 0.8 - Math.Cos(left) * m_fWalk;
		m_fBodyRoll = side * 3.2 * m_fWaddle;
		m_fBodyTurn = Math.Cos(m_fPhase * Math.PI2) * 3.5 * m_fWalk;
		vector shift = Vector(side * 0.22 * Math.AbsFloat(m_aFeet[0].m_vHome[0]) * m_fWaddle, m_fRise - (0.04 * Math.AbsFloat(m_fWeight) + m_fSink) * m_fHeight, 0);
		m_fSink = 0;

		// the head waits in its place while the body passes below it, then it shoots ahead: once with every step
		float beat = m_fPhase * 2 + 0.1;
		beat -= Math.Floor(beat);
		if (beat < 0.64)
			m_fNod = (1 - beat / 0.32) * m_fWalk;
		else
			m_fNod = (Smooth((beat - 0.64) / 0.36) * 2 - 1) * m_fWalk;

		vector body[4];
		Body(entity, anim, m_fBodyRoll, m_fBodyTurn, shift, body);
		foreach (GZ_BirdFoot foot : m_aFeet)
		{
			float raise = m_fToe * -Math.Sin(Math.Min(foot.m_fPitch, 0) * Math.DEG2RAD);
			float push = m_fToe * (1 - Math.Cos(foot.m_fPitch * Math.DEG2RAD));
			if (foot.m_fSwing >= 0)
			{
				float s = foot.m_fSwing;
				float high = 0.25 * m_fHeight;
				if (foot.m_fStep > 0)
					high = 0.12 * m_fHeight;
				float start = foot.m_fRaise / scale;
				raise = start * (1 - s) * (1 - s) + high * Math.Sin(Math.PI * Math.Pow(s, 0.8));
				push = m_fToe * (1 - Math.Cos(OFF * Math.DEG2RAD)) * (1 - s);
				float droop = 24;
				if (start > 0)
				{
					droop = 30;
					foot.m_fPitch = -OFF * (1 - Smooth(s * 1.4));
				}
				foot.m_fPitch = foot.m_fPitch - droop * Math.Sin(Math.PI * Math.Clamp(s / 0.7, 0, 1)) + 11 * Math.Sin(Math.PI * Math.Clamp((s - 0.6) / 0.4, 0, 1));
				if (start == 0)
					push = 0;
			}
			float clutch = 0;       // on a pole, a wall or its prey a bird takes a firm hold
			if (!terrain || m_fHold > 0 && foot == m_aFeet[0])
				clutch = 1;
			Claws(foot, dt, clutch);
			vector way = foot.m_vAt - pos;
			vector local = Vector(vector.Dot(way, right) / scale, way[1] / scale + foot.m_vHome[1] + raise, vector.Dot(way, forward) / scale + push);
			vector toes = Vector(vector.Dot(foot.m_vDir, right), 0, vector.Dot(foot.m_vDir, forward));
			vector slope = Vector(vector.Dot(foot.m_vNormal, right), foot.m_vNormal[1], vector.Dot(foot.m_vNormal, forward));
			Bend(entity, anim, foot, body, local, foot.m_fPitch * Math.DEG2RAD, toes, slope, raise);
		}
		m_bBent = true;
	}

	//------------------------------------------------------------------------------------------------
	//! How high the body is carried: as the feet stand, but never higher than the legs on the ground can reach.
	//! So it goes over a straight leg and sinks between the steps, and uphill the leg in front does not fold up below it
	protected void Rise(float dt, vector pos, vector forward, float scale)
	{
		float full = STRAIGHT * (vector.Distance(m_vKneeAt, m_vHeelAt) + m_vHeelAt.Length());
		float most = 1000;
		float mean = 0;
		foreach (GZ_BirdFoot foot : m_aFeet)
		{
			float high = (foot.m_fTo - pos[1]) / scale;
			mean += high * 0.5;
			if (foot.m_fSwing >= 0)
				continue;

			float ahead = vector.Dot(foot.m_vAt - pos, forward) / scale - foot.m_vHome[2] + m_fToe * (1 - Math.Cos(foot.m_fPitch * Math.DEG2RAD));
			float way = ahead * (1 - FEMUR) - m_vKneeAt[2];
			float raise = m_fToe * -Math.Sin(Math.Min(foot.m_fPitch, 0) * Math.DEG2RAD);
			most = Math.Min(most, high + raise + Math.Sqrt(Math.Max(full * full - way * way, 0.3 * full * full)) - m_fHeight);
		}
		float want = Math.Min(most, mean - 0.03 * m_fHeight * m_fWalk);
		want = Math.Clamp(want, -0.4 * m_fHeight, 0.4 * m_fHeight);
		if (!m_bBent)
			m_fRise = 0;        // it has just come down: no jerk
		m_fRise += (want - m_fRise) * Math.Min(dt * 16, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Both feet push off, hang below the body with closed toes and come forward for the landing
	protected void Jump(IEntity entity, Animation anim, vector pos, vector right, vector forward, float scale)
	{
		m_fWalk = 0;
		m_fNod = 0;
		m_fBodyRoll = 0;
		m_fBodyTurn = 0;
		m_fSettle = 0.4;
		if (!m_bJumps)
		{
			// on a slope the feet stood higher or lower than the bird: that goes away in the air
			m_bJumps = true;
			foreach (GZ_BirdFoot stood : m_aFeet)
				stood.m_fRaise = (stood.m_fTo - pos[1]) / scale;
		}
		float fade = 1 - Smooth(m_fJump * 1.6);
		vector body[4];
		Body(entity, anim, 0, 0, Vector(0, m_fRise * fade - m_fSink * m_fHeight, 0), body);
		foreach (GZ_BirdFoot foot : m_aFeet)
		{
			vector local = foot.m_vHome;
			local[1] = local[1] + foot.m_fRaise * fade;
			float pitch = 0;
			foot.m_fCurl = 0;
			foot.m_fSwing = -1;
			float air = Math.Sin(Math.PI * m_fJump);
			local[1] = local[1] + 0.16 * m_fHeight * air;
			local[2] = local[2] + m_fHeight * (0.42 * m_fJump - 0.24) * air;
			pitch = -42 * Math.DEG2RAD * Math.Sin(Math.PI * Math.Clamp(m_fJump * 1.25, 0, 1));
			foot.m_fCurl = air;
			foot.m_vAt = ToWorld(foot.m_vHome, pos, right, forward, scale);
			foot.m_vDir = forward;
			for (int t = 0; t < 4; t++)
				Claw(foot, t, 20 * foot.m_fCurl, 5 + 36 * foot.m_fCurl, 9 + 28 * foot.m_fCurl, 1);
			foot.m_vNormal = vector.Up;
			Bend(entity, anim, foot, body, local, pitch, vector.Forward, vector.Up, 0);
		}
		m_bBent = true;
		m_bActive = true;
		if (m_fJump >= 1)
		{
			m_fRise = 0;
			m_bJumps = false;
		}
		m_fJump = -1;
		m_fSink = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Leans, turns and shifts the body around its hips
	protected void Body(IEntity entity, Animation anim, float roll, float turn, vector shift, out vector body[4])
	{
		float s = Math.Sin(roll * Math.DEG2RAD);
		float c = Math.Cos(roll * Math.DEG2RAD);
		float ts = Math.Sin(turn * Math.DEG2RAD);
		float tc = Math.Cos(turn * Math.DEG2RAD);
		body[0] = Vector(c * tc, -s, -c * ts);
		body[1] = Vector(s * tc, c, -s * ts);
		body[2] = Vector(ts, 0, tc);
		body[3] = vector.Zero;
		body[3] = m_mPelvis[3] + shift - m_mPelvis[3].Multiply3(body);
		m_fShownPitch = m_fPitch;
		if (m_fPitch != 0)
		{
			// first it tips forward where the legs begin
			float ps = Math.Sin(m_fPitch * Math.DEG2RAD);
			float pc = Math.Cos(m_fPitch * Math.DEG2RAD);
			vector hips = (m_aFeet[0].m_vKnee + m_aFeet[1].m_vKnee) * 0.5;
			vector stays = hips.Multiply4(body);
			vector over = body[1];
			body[1] = over * pc + body[2] * ps;
			body[2] = body[2] * pc - over * ps;
			body[3] = vector.Zero;
			body[3] = stays - hips.Multiply3(body);
		}
		vector bone[4];
		Change(m_mPelvis, body, bone);
		anim.SetBoneMatrix(entity, m_iPelvis, bone);
	}

	//------------------------------------------------------------------------------------------------
	//! Bends one leg until its foot is at a point of the model
	protected void Bend(IEntity entity, Animation anim, GZ_BirdFoot foot, vector body[4], vector target, float pitch, vector toes, vector slope, float raise)
	{
		vector to = target.InvMultiply4(body);
		float ahead = to[2] - foot.m_vHome[2];
		vector knee = foot.m_vKnee + Vector(0, 0.3 * raise - 0.2 * FEMUR * Math.AbsFloat(ahead), FEMUR * ahead + 0.3 * raise);

		// how the leg stands when the bird does
		vector shin = foot.m_vHeel - foot.m_vKnee;
		vector shaft = foot.m_vHome - foot.m_vHeel;
		float a = shin.Length();
		float b = shaft.Length();

		// sideways first, the rest happens in one plane; the heel always points backwards
		vector way = to - knee;
		float side = Math.Atan2(way[0], -way[1]);
		float deep = Math.Sqrt(way[0] * way[0] + way[1] * way[1]);
		float far = Math.Clamp(Math.Sqrt(deep * deep + way[2] * way[2]), Math.AbsFloat(a - b) * 1.05 + 0.001, (a + b) * 0.998);
		float aim = Math.Atan2(way[2], deep);
		float shinTurn = aim - Math.Acos(Math.Clamp((a * a + far * far - b * b) / (2 * a * far), -1, 1)) - Math.Atan2(shin[2], -shin[1]);
		float shaftTurn = aim + Math.Acos(Math.Clamp((b * b + far * far - a * a) / (2 * b * far), -1, 1)) - Math.Atan2(shaft[2], -shaft[1]);

		vector m1[4], m3[4], m4[4];
		Turn(side, shinTurn, m1);
		m1[3] = knee - foot.m_vKnee.Multiply3(m1);
		vector heel = foot.m_vHeel.Multiply4(m1);
		Turn(side, shaftTurn, m3);
		m3[3] = heel - foot.m_vHeel.Multiply3(m3);
		vector end = foot.m_vHome.Multiply4(m3);

		// the foot lies on the ground whatever the body does
		float ps = Math.Sin(pitch);
		float pc = Math.Cos(pitch);
		slope.Normalize();
		toes = toes - slope * vector.Dot(slope, toes);
		toes.Normalize();
		vector level[4];
		level[0] = slope * toes;
		level[1] = slope * pc - toes * ps;
		level[2] = toes * pc + slope * ps;
		for (int i = 0; i < 3; i++)
			m4[i] = level[i].InvMultiply3(body);
		m4[3] = vector.Zero;
		m4[3] = end - foot.m_vHome.Multiply3(m4);

		Hang(entity, anim, foot, m1, m3, m4);
	}

	//------------------------------------------------------------------------------------------------
	//! Moves shin, shaft and foot, all given in the space of the model
	protected void Hang(IEntity entity, Animation anim, GZ_BirdFoot foot, vector m1[4], vector m3[4], vector m4[4], float size = 1)
	{
		vector bone[4], before[4], after[4];
		Change(foot.m_mShin, m1, bone);
		if (size < 1)
		{
			for (int i = 0; i < 3; i++)
				bone[i] = bone[i] * size;
		}
		anim.SetBoneMatrix(entity, foot.m_iShin, bone);
		Join(m1, foot.m_mShaft, before);
		Join(m3, foot.m_mShaft, after);
		Between(before, after, bone);
		anim.SetBoneMatrix(entity, foot.m_iShaft, bone);
		Join(m3, foot.m_mFoot, before);
		Join(m4, foot.m_mFoot, after);
		Between(before, after, bone);
		anim.SetBoneMatrix(entity, foot.m_iFoot, bone);
	}

	//------------------------------------------------------------------------------------------------
	//! Forwards by an angle, then sideways
	protected void Turn(float side, float ahead, out vector mat[4])
	{
		float s = Math.Sin(ahead);
		float c = Math.Cos(ahead);
		float ss = Math.Sin(side);
		float sc = Math.Cos(side);
		mat[0] = Vector(sc, ss, 0);
		mat[1] = Vector(-c * ss, c * sc, -s);
		mat[2] = Vector(-s * ss, s * sc, c);
		mat[3] = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	//! One movement after the other: first b, then a
	protected void Join(vector a[4], vector b[4], out vector mat[4])
	{
		for (int i = 0; i < 3; i++)
			mat[i] = b[i].Multiply3(a);
		mat[3] = b[3].Multiply4(a);
	}

	//------------------------------------------------------------------------------------------------
	//! What is missing from one place of a bone to the other, seen from the bone
	protected void Between(vector before[4], vector after[4], out vector mat[4])
	{
		for (int i = 0; i < 3; i++)
			mat[i] = after[i].InvMultiply3(before);
		mat[3] = after[3].InvMultiply4(before);
	}

	//------------------------------------------------------------------------------------------------
	//! A movement in the space of the model, seen from the bone
	protected void Change(vector bone[4], vector move[4], out vector mat[4])
	{
		vector after[4];
		Join(move, bone, after);
		Between(bone, after, mat);
	}
}
