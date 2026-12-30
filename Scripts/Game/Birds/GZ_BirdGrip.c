//! How toes lie on what a bird sits on: every joint bends until its part of the toe touches the cable, the wood or the stone below it.
//! Works for our own models, whose toes have three joints.
class GZ_BirdGrip
{
	protected static const float STEP = 9;          // degrees between two tries
	protected static const float MOST = 82;         // a joint does not bend further
	protected static const float CLAW = 0.8;        // length of the last part with its claw, share of the part before
	protected static const float ARCH = 17;          // degrees the first part of a toe lifts off
	protected static const float PRESS = 14;         // degrees the claw goes deeper than the surface
	protected static const float LOOSE = 34;        // degrees where nothing is in reach

	ref array<float> m_aAngle = {};                 // degrees each joint bends down: 2 feet x 4 toes x 3 joints
	protected ref array<vector> m_aLocal = {};      // the joints of straight toes, seen from the bone of the foot
	protected vector m_vCable;                      // a point of the cable and its direction
	protected vector m_vAlong;
	protected float m_fCable;                       // its radius, 0 = no cable: looks for collisions
	protected ref TraceParam m_Trace = new TraceParam();

	//------------------------------------------------------------------------------------------------
	void GZ_BirdGrip()
	{
		for (int i = 0; i < 24; i++)
			m_aAngle.Insert(0);
	}

	//------------------------------------------------------------------------------------------------
	bool IsMeasured()
	{
		return m_aLocal.Count() == 24;
	}

	//------------------------------------------------------------------------------------------------
	//! Another model, other toes
	void Forget()
	{
		m_aLocal.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Learns where the joints are. The toes have to be straight
	void Measure(Animation anim, array<int> joints)
	{
		m_aLocal.Clear();
		if (joints.Count() != 24)
			return;

		foreach (int i, int joint : joints)
		{
			string side = "L";
			if (i >= 12)
				side = "R";
			vector foot[4], toe[4];
			if (joint == -1 || !anim.GetBoneMatrix(anim.GetBoneIndex(side + "LegAnkle"), foot) || !anim.GetBoneMatrix(joint, toe))
			{
				m_aLocal.Clear();
				return;
			}
			vector way = toe[3] - foot[3];
			m_aLocal.Insert(way.InvMultiply3(foot));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The bird sits on a cable. Radius 0: on something with a collision
	void SetCable(vector point, vector along, float radius)
	{
		m_vCable = point;
		m_vAlong = along;
		m_fCable = radius;
	}

	//------------------------------------------------------------------------------------------------
	//! Bends one toe. foot: the bone of the foot in the space of the model while it stands level;
	//! place: right, up and ahead of the foot in the world, and where its joint is
	void Fit(IEntity entity, int side, int toe, vector foot[4], vector place[4], float scale)
	{
		int first = side * 12 + toe * 3;
		vector joint[3];
		for (int i = 0; i < 3; i++)
			joint[i] = m_aLocal[first + i].Multiply3(foot);

		vector ahead = joint[2] - joint[0];
		ahead[1] = 0;
		if (ahead.LengthSq() < 0.000001)
			return;

		ahead.Normalize();
		ahead = ahead.Multiply3(place);
		vector up = place[1];
		vector pos = joint[0].Multiply3(place) * scale + place[3];
		float bent = 0;
		for (int k = 0; k < 3; k++)
		{
			// how the straight toe lies, how long this part is and how thick at both ends
			vector part;
			if (k < 2)
				part = joint[k + 1] - joint[k];
			else
				part = (joint[2] - joint[1]) * CLAW;
			float length = part.Length() * scale;
			float rest = Math.Atan2(-part[1], Math.Sqrt(part[0] * part[0] + part[2] * part[2])) * Math.RAD2DEG;
			float thick = Math.Max(foot[3][1] + joint[k][1], 0.0015) * scale;
			float end = 0;
			if (k < 2)
				end = Math.Max(foot[3][1] + joint[k + 1][1], 0.0015) * scale;

			float low = -14;
			if (k == 0)
				low = -24;
			float angle = LOOSE;
			for (float turn = low; turn <= MOST; turn += STEP)
			{
				if (!Touches(entity, pos, ahead, up, bent + rest + turn, length, thick, end))
					continue;

				float free = turn - STEP;
				float hit = turn;
				for (int n = 0; n < 3; n++)
				{
					float mid = (free + hit) * 0.5;
					if (Touches(entity, pos, ahead, up, bent + rest + mid, length, thick, end))
						hit = mid;
					else
						free = mid;
				}
				angle = Math.Max(free, low);
				// a bird that holds on lifts its knuckles: the toe makes a bow and the claw presses into what it holds
				if (k == 0 && m_fCable > 0)
					angle -= ARCH;
				else if (k == 0)
					angle -= 3;
				else if (k == 2)
					angle += PRESS;
				break;
			}
			m_aAngle[first + k] = angle;
			bent += angle;
			float down = (bent + rest) * Math.DEG2RAD;
			pos = pos + (ahead * Math.Cos(down) - up * Math.Sin(down)) * length;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Would this part of a toe be inside of what it lies on
	protected bool Touches(IEntity entity, vector pos, vector ahead, vector up, float down, float length, float thick, float end)
	{
		float s = Math.Sin(down * Math.DEG2RAD);
		float c = Math.Cos(down * Math.DEG2RAD);
		vector sole = up * -c - ahead * s;
		vector from = pos + sole * (thick * 0.6);
		vector to = pos + (ahead * c - up * s) * length + sole * (end * 0.9);
		if (m_fCable > 0)
		{
			for (int i = 1; i <= 3; i++)
			{
				vector off = vector.Lerp(from, to, i / 3.0) - m_vCable;
				off = off - m_vAlong * vector.Dot(off, m_vAlong);
				if (off.Length() < m_fCable)
					return true;
			}
			return false;
		}

		m_Trace.Start = from;
		m_Trace.End = to;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		m_Trace.Exclude = entity;
		return entity.GetWorld().TraceMove(m_Trace, null) < 1;
	}
}
