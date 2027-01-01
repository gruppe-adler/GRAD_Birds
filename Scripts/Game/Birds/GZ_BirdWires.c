//! Powerlines as places to sit. The game gives scripts no access to a finished cable, but every power pole can read the line it belongs to while it is created.
//! That covers worlds whose layers still carry the Workbench generator output. Shipped worlds stream the poles and cables as plain entities, without the
//! generator (it exists in Workbench only), so the pole finds no cables around itself there: the flocks then also scan for cable entities at play time.
//! The drawn cable hangs as a parabola: straight line between its ends minus 2 x sag x length x u x (1 - u). The game picks the sag of each cable at random between two values
//! of its material; Assets/Structures/Infrastructure/Power/Powerlines/data in this addon sets both values equal, so that the birds' feet are on the wire.

//! One cable between two poles
class GZ_BirdWire
{
	vector m_vA;
	vector m_vB;
	float m_fSag;       // metres per metre of horizontal length
	float m_fLength;    // horizontal
	bool m_bGone;       // its pole was removed

	//------------------------------------------------------------------------------------------------
	//! Point of the hanging cable, 0 = first end, 1 = second end
	vector At(float u)
	{
		vector pos = m_vA + (m_vB - m_vA) * u;
		pos[1] = pos[1] - 2 * m_fSag * m_fLength * u * (1 - u);
		return pos;
	}

	//------------------------------------------------------------------------------------------------
	//! Upwards at a point of the cable, square to it
	vector UpAt(float u)
	{
		float step = 0.2 / m_fLength;
		vector along = At(u + step) - At(u - step);
		along.Normalize();
		vector up = vector.Up - along * along[1];
		return up.Normalized();
	}
}

//! A power pole. The generators lean each one by a few degrees, so its top is not above its foot
class GZ_BirdPole
{
	vector m_vPos;
	vector m_vUp;
	vector m_vAlong;    // along its cross-arm
	ref array<vector> m_aSlots = {};   // cable attachment points, in world space
	bool m_bLantern;     // a lantern or lamp without cables, only its cap is the seat
}

class GZ_BirdWires
{
	protected static ref array<ref GZ_BirdWire> s_aWires = {};
	protected static ref array<ref GZ_BirdPole> s_aPoles = {};
	protected static ref set<string> s_aKnownLines = new set<string>();

	static ref array<IEntity> s_aSeenLines = {};	// lines whose span was already built

	//------------------------------------------------------------------------------------------------
	static void ForgetWorld()
	{
		if (s_aWires)
			s_aWires.Clear();
		if (s_aPoles)
			s_aPoles.Clear();
		if (s_aKnownLines)
			s_aKnownLines.Clear();
		if (s_aSeenLines)
			s_aSeenLines.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Called by every pole while it is created: its own place, and once per line all cables of the line
	static vector AddPole(IEntitySource src)
	{
		vector mat[4];
		WorldTransform(src, mat);
		GZ_BirdPole pole = new GZ_BirdPole();
		pole.m_vPos = mat[3];
		pole.m_vUp = mat[1].Normalized();
		pole.m_vAlong = mat[0].Normalized();
		s_aPoles.Insert(pole);

		// the pole's cable attachment points, for spans that arrive without their line's data
		BaseContainerList slotGroups = src.GetObjectArray("m_aCableSlotGroups");
		if (slotGroups)
		{
			for (int g = 0; g < slotGroups.Count(); g++)
			{
				BaseContainer slotGroup = slotGroups.Get(g);
				if (!slotGroup)
					continue;

				BaseContainerList slots = slotGroup.GetObjectArray("m_aSlots");
				if (!slots)
					continue;

				for (int s = 0; s < slots.Count(); s++)
				{
					BaseContainer slot = slots.Get(s);
					if (!slot)
						continue;

					vector attach;
					if (slot.Get("m_vPosition", attach))
						pole.m_aSlots.Insert(attach.Multiply4(mat));
				}
			}
		}

		IEntitySource line = src.GetParent();
		if (!line)
			return pole.m_vPos;

		bool known = false;
		int count = line.GetNumChildren();
		for (int i = 0; i < count; i++)
		{
			IEntitySource child = line.GetChild(i);
			if (!child)
				continue;

			BaseContainerList cables = child.GetObjectArray("Cables");
			if (!cables || cables.Count() == 0)
				continue;

			WorldTransform(child, mat);
			ResourceName material;
			child.Get("Material", material);
			float sag = SagOf(material);
			for (int j = 0, amount = cables.Count(); j < amount; j++)
			{
				BaseContainer cable = cables.Get(j);
				vector a;
				vector b;
				cable.Get("StartPoint", a);
				cable.Get("EndPoint", b);
				a = a.Multiply4(mat);
				b = b.Multiply4(mat);
				if (!known)
				{
					// the first cable tells whether another pole of this line was here before
					string key = a.ToString() + b.ToString();
					if (s_aKnownLines.Contains(key))
						return pole.m_vPos;

					s_aKnownLines.Insert(key);
					known = true;
				}

				float length = vector.DistanceXZ(a, b);
				if (sag <= 0 || length < 6)
					continue;

				GZ_BirdWire wire = new GZ_BirdWire();
				wire.m_vA = a;
				wire.m_vB = b;
				wire.m_fSag = sag;
				wire.m_fLength = length;
				s_aWires.Insert(wire);
			}
		}
		return pole.m_vPos;
	}

	//------------------------------------------------------------------------------------------------
	//! A cable entity of the world, read at play time. Shipped worlds stream their powerlines
	//! without the Workbench generator that baked them, so no pole can read them while it is
	//! created; the flocks scan for them instead when a player comes near. The entity itself
	//! carries no readable cable data, so its box only tells the span: the wire runs between
	//! the two poles the box reaches, from slot to slot, and the sag comes from the box too
	static bool RegisterCableEntity(IEntity entity)
	{
		if (!entity)
			return false;


		string name;
		if (entity.GetPrefabData())
			name = entity.GetPrefabData().GetPrefabName();
		if (name.IsEmpty() || (!name.Contains("Powerline") && !name.Contains("PowerLine") && !name.Contains("powerline")))
			return false;


		// the poles carry the name too, and in Workbench play mode so do the generators
		if (SCR_PowerPole.Cast(entity) || name.Contains("Generator"))
		{
			return false;
		}

		vector low;
		vector high;
		entity.GetBounds(low, high);
		vector origin = entity.GetOrigin();

		// the cable ends sit at opposite corners of its box; the entity stands below one of them
		float farX = low[0];
		if (origin[0] < (low[0] + high[0]) * 0.5)
			farX = high[0];
		float farZ = low[2];
		if (origin[2] < (low[2] + high[2]) * 0.5)
			farZ = high[2];
		vector far = Vector(farX, 0, farZ);

		GZ_BirdPole poleA = NearestPole(origin, 4);
		GZ_BirdPole poleB = NearestPole(far, 12);
		if (!poleA || !poleB || poleA == poleB)
		{
			return true;
		}

		vector a = SlotNear(poleA, origin);
		vector b = SlotNear(poleB, far);
		if (a.LengthSq() < 1 || b.LengthSq() < 1)
		{
			return true;
		}

		float length = vector.DistanceXZ(a, b);
		if (length < 6 || length > 500)
		{
			return true;
		}

		// the sag of the drawn cable: its lowest point hangs half a sag below the middle of the chord
		float sag = 2 * ((a[1] + b[1]) * 0.5 - low[1]) / length;
		if (sag < 0.005 || sag > 0.5)
			sag = 0.07;

		AddCable(a, b, sag);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A pole entity of the play-time scan. The world query cannot see the cable entities:
	//! they carry no physics body. But a pole hangs under its line together with its cables
	static void RegisterPoleEntity(IEntity poleEnt)
	{
		if (!poleEnt)
			return;

		GZ_BirdPole pole = PoleAt(poleEnt.GetOrigin());
		int wiresBefore = s_aWires.Count();

		IEntity line = poleEnt.GetParent();
		bool walked = false;
		if (line)
		{
			bool seen = false;
			foreach (IEntity known : s_aSeenLines)
			{
				if (known == line)
				{
					seen = true;
					break;
				}
			}

			if (!seen)
			{
				walked = true;
				s_aSeenLines.Insert(line);

				string poleName = "";
				array<GZ_BirdPole> poles = {};
				IEntity child = line.GetChildren();
				while (child)
				{
					IEntity next = child.GetSibling();
					if (SCR_PowerPole.Cast(child))
					{
						GZ_BirdPole friend = PoleAt(child.GetOrigin());
						if (friend)
						{
							poles.Insert(friend);
							if (poleName == "")
								poleName = PrefabOf(child);
						}
					}
					else
					{
						RegisterCableEntity(child);
					}
					child = next;
				}

				// the cable entities did not tell the span: the poles' own slots do
				if (poles.Count() >= 2)
					PairSlots(poles, poleName);
			}
		}

		// nothing came of the line: this pole pairs with its nearest neighbour
		if ((!line || (walked && s_aWires.Count() == wiresBefore)) && pole)
			PairNeighbour(pole);
	}

	//------------------------------------------------------------------------------------------------
	//! The registered pole that stands at this place
	static GZ_BirdPole PoleAt(vector pos)
	{
		foreach (GZ_BirdPole pole : s_aPoles)
		{
			if (vector.DistanceSq(pole.m_vPos, pos) < 4)
				return pole;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! A lantern or lamp of the play-time scan: a pole without cables, whose cap is the seat.
	//! The entity's origin can sit anywhere, so the pole stands under the middle of its box
	static void RegisterLantern(IEntity entity)
	{
		if (!entity || PoleAt(entity.GetOrigin()))
			return;

		vector low, high;
		WorldBox(entity, low, high);
		if (high[1] - low[1] < 0.6 || high[1] - low[1] > 9)
			return;

		GZ_BirdPole pole = new GZ_BirdPole();
		pole.m_vPos = Vector((low[0] + high[0]) * 0.5, low[1], (low[2] + high[2]) * 0.5);
		pole.m_vUp = vector.Up;
		pole.m_vAlong = Vector(1, 0, 0);
		pole.m_bLantern = true;
		s_aPoles.Insert(pole);
	}

	//------------------------------------------------------------------------------------------------
	//! The world-space box of an entity, however it stands
	static void WorldBox(IEntity entity, out vector low, out vector high)
	{
		vector lo, hi;
		entity.GetBounds(lo, hi);
		low = entity.CoordToParent(lo);
		high = low;
		for (int sx = 0; sx < 2; sx++)
		{
			for (int sy = 0; sy < 2; sy++)
			{
				for (int sz = 0; sz < 2; sz++)
				{
					vector corner = Vector(lo[0], lo[1], lo[2]);
					if (sx == 1)
						corner[0] = hi[0];
					if (sy == 1)
						corner[1] = hi[1];
					if (sz == 1)
						corner[2] = hi[2];
					corner = entity.CoordToParent(corner);
					if (corner[0] < low[0])
						low[0] = corner[0];
					if (corner[1] < low[1])
						low[1] = corner[1];
					if (corner[2] < low[2])
						low[2] = corner[2];
					if (corner[0] > high[0])
						high[0] = corner[0];
					if (corner[1] > high[1])
						high[1] = corner[1];
					if (corner[2] > high[2])
						high[2] = corner[2];
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	static string PrefabOf(IEntity entity)
	{
		if (entity.GetPrefabData())
			return entity.GetPrefabData().GetPrefabName();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! The sag the vanilla materials of a pole family draw
	static float SagOfPole(string name)
	{
		if (name.Contains("EHV"))
			return 0.04;
		if (name.Contains("HV_02"))
			return 0.05;
		return 0.07;
	}

	//------------------------------------------------------------------------------------------------
	//! The wires between the poles of one line, slot against slot, pole by pole along it
	static int PairSlots(array<GZ_BirdPole> poles, string poleName)
	{
		if (poles.Count() < 2)
			return 0;

		// the order along the line: the farthest pole from the first gives the direction
		GZ_BirdPole first = poles[0];
		GZ_BirdPole last = first;
		float far = 0;
		foreach (GZ_BirdPole p : poles)
		{
			float distSq = vector.DistanceSq(p.m_vPos, first.m_vPos);
			if (distSq > far)
			{
				far = distSq;
				last = p;
			}
		}
		vector dir = last.m_vPos - first.m_vPos;
		dir[1] = 0;
		dir.Normalize();

		array<float> along = {};
		for (int i = 0; i < poles.Count(); i++)
			along.Insert(vector.Dot(poles[i].m_vPos - first.m_vPos, dir));

		// insertion sort by the place along the line
		for (int i = 1; i < poles.Count(); i++)
		{
			float key = along[i];
			GZ_BirdPole keyPole = poles[i];
			int j = i - 1;
			while (j >= 0 && along[j] > key)
			{
				along[j + 1] = along[j];
				poles[j + 1] = poles[j];
				j--;
			}
			along[j + 1] = key;
			poles[j + 1] = keyPole;
		}

		float sag = SagOfPole(poleName);
		int made = 0;
		for (int i = 1; i < poles.Count(); i++)
			made += PairPoles(poles[i - 1], poles[i], sag);
		return made;
	}

	//------------------------------------------------------------------------------------------------
	//! One span: every slot of the one pole joins the matching slot of the other
	static int PairPoles(GZ_BirdPole a, GZ_BirdPole b, float sag)
	{
		if (!a || !b || a == b)
			return 0;
		if (a.m_aSlots.IsEmpty() || b.m_aSlots.IsEmpty())
			return 0;

		float span = vector.DistanceXZ(a.m_vPos, b.m_vPos);
		if (span < 6 || span > 200)
			return 0;

		int made = 0;
		if (a.m_aSlots.Count() == b.m_aSlots.Count())
		{
			for (int i = 0; i < a.m_aSlots.Count(); i++)
			{
				if (AddCable(a.m_aSlots[i], b.m_aSlots[i], sag))
					made++;
			}
		}
		else
		{
			// an end pole: its slots differ, so each takes the nearest of the other pole
			foreach (vector slot : a.m_aSlots)
			{
				vector match;
				float bestSq = 4;
				foreach (vector other : b.m_aSlots)
				{
					float sq = (slot[0] - other[0]) * (slot[0] - other[0]) + (slot[2] - other[2]) * (slot[2] - other[2]);
					if (sq < bestSq)
					{
						bestSq = sq;
						match = other;
					}
				}
				if (match.LengthSq() > 0 && AddCable(slot, match, sag))
					made++;
			}
		}
		return made;
	}

	//------------------------------------------------------------------------------------------------
	//! Two poles that are each other's nearest neighbour share a span
	static int PairNeighbour(GZ_BirdPole pole)
	{
		if (!pole || pole.m_aSlots.IsEmpty())
			return 0;

		GZ_BirdPole best = null;
		float bestDist = 200;
		foreach (GZ_BirdPole p : s_aPoles)
		{
			if (p == pole)
				continue;
			float dist = vector.DistanceXZ(p.m_vPos, pole.m_vPos);
			if (dist < bestDist)
			{
				bestDist = dist;
				best = p;
			}
		}
		if (!best || bestDist < 6)
			return 0;

		// mutual: the nearest neighbour of the neighbour is this pole again
		GZ_BirdPole back = null;
		float backDist = 200;
		foreach (GZ_BirdPole p : s_aPoles)
		{
			if (p == best)
				continue;
			float dist = vector.DistanceXZ(p.m_vPos, best.m_vPos);
			if (dist < backDist)
			{
				backDist = dist;
				back = p;
			}
		}
		if (back != pole)
			return 0;

		return PairPoles(pole, best, SagOfPole(""));
	}

	//------------------------------------------------------------------------------------------------
	//! The registered pole whose foot is nearest to this place
	static GZ_BirdPole NearestPole(vector at, float maxDist)
	{
		GZ_BirdPole best = null;
		float bestDist = maxDist;
		foreach (GZ_BirdPole pole : s_aPoles)
		{
			float dist = vector.DistanceXZ(pole.m_vPos, at);
			if (dist < bestDist)
			{
				bestDist = dist;
				best = pole;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! The cable attachment point of a pole that lies over this place
	static vector SlotNear(GZ_BirdPole pole, vector at)
	{
		if (!pole || pole.m_aSlots.IsEmpty())
			return vector.Zero;

		vector best = vector.Zero;
		float bestSq = 1000000;
		foreach (vector slot : pole.m_aSlots)
		{
			float sq = (slot[0] - at[0]) * (slot[0] - at[0]) + (slot[2] - at[2]) * (slot[2] - at[2]);
			if (sq < bestSq)
			{
				bestSq = sq;
				best = slot;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! One cable, in world space. Cables that a pole already read are not added twice
	static bool AddCable(vector a, vector b, float sag)
	{
		float length = vector.DistanceXZ(a, b);
		if (sag <= 0 || length < 6)
			return false;

		string key = a.ToString() + b.ToString();
		if (s_aKnownLines.Contains(key))
			return false;

		foreach (GZ_BirdWire other : s_aWires)
		{
			if (vector.DistanceXZ(other.m_vA, a) < 0.25 && vector.DistanceXZ(other.m_vB, b) < 0.25)
				return false;
		}

		s_aKnownLines.Insert(key);

		GZ_BirdWire wire = new GZ_BirdWire();
		wire.m_vA = a;
		wire.m_vB = b;
		wire.m_fSag = sag;
		wire.m_fLength = length;
		s_aWires.Insert(wire);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A pole was destroyed or the world closes: its cables are no place to sit any more
	static void RemovePole(vector pos)
	{
		if (!s_aPoles || !s_aWires || !s_aKnownLines)
			return;

		for (int i = s_aPoles.Count() - 1; i >= 0; i--)
		{
			if (vector.DistanceSq(s_aPoles[i].m_vPos, pos) < 0.01)
				s_aPoles.Remove(i);
		}

		for (int i = s_aWires.Count() - 1; i >= 0; i--)
		{
			GZ_BirdWire wire = s_aWires[i];
			if (vector.DistanceXZ(wire.m_vA, pos) > 4 && vector.DistanceXZ(wire.m_vB, pos) > 4)
				continue;

			wire.m_bGone = true;
			s_aWires.Remove(i);
		}

		if (s_aPoles.IsEmpty())
		{
			s_aWires.Clear();
			s_aKnownLines.Clear();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Cables and poles around a place
	static void FindNear(vector center, float radius, notnull array<GZ_BirdWire> wires, notnull array<GZ_BirdPole> poles)
	{
		wires.Clear();
		poles.Clear();
		foreach (GZ_BirdWire wire : s_aWires)
		{
			if (vector.DistanceXZ((wire.m_vA + wire.m_vB) * 0.5, center) < radius + wire.m_fLength * 0.3)
				wires.Insert(wire);
		}
		foreach (GZ_BirdPole pole : s_aPoles)
		{
			if (vector.DistanceXZ(pole.m_vPos, center) < radius)
				poles.Insert(pole);
		}
	}

	//------------------------------------------------------------------------------------------------
	static int CountWires()
	{
		return s_aWires.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Sag in metres per metre, 0 = not known: nobody sits there.
	//! Any other powerline material, of any map or addon, is let through as well: its cable may sag a
	//! little differently, so the birds then sit a little too high or too low, but at least they sit there
	protected static float SagOf(ResourceName material)
	{
		if (material.Contains("WoodenSmall_01_powerline") || material.Contains("HV_03_powerline_wire") || material.Contains("default_powerline_wire"))
			return 0.07;
		if (material.Contains("HV_02_powerline_wire"))
			return 0.05;
		if (material.Contains("EHV_powerline_wire"))
			return 0.04;
		if (material.Contains("powerline") || material.Contains("Powerline") || material.Contains("PowerLine"))
			return 0.07;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Place of an entity in the world from the sources, before the entity itself is ready
	protected static void WorldTransform(IEntitySource src, out vector mat[4])
	{
		Math3D.MatrixIdentity4(mat);
		IEntitySource step = src;
		while (step)
		{
			vector pos;
			vector angles;
			step.Get("coords", pos);
			step.Get("angles", angles);
			vector local[4];
			Math3D.AnglesToMatrix(Vector(angles[1], angles[0], angles[2]), local);
			local[3] = pos;
			vector sum[4];
			Math3D.MatrixMultiply4(local, mat, sum);
			mat[0] = sum[0];
			mat[1] = sum[1];
			mat[2] = sum[2];
			mat[3] = sum[3];
			step = step.GetParent();
		}
	}
}

modded class SCR_PowerPole
{
	protected vector m_vBirdPole;
	protected bool m_bBirdPole;

	//------------------------------------------------------------------------------------------------
	void SCR_PowerPole(IEntitySource src, IEntity parent)
	{
		if (!src || !GZ_BirdPlay.In(this))
			return;

		m_vBirdPole = GZ_BirdWires.AddPole(src);
		m_bBirdPole = true;
	}

	//------------------------------------------------------------------------------------------------
	void ~SCR_PowerPole()
	{
		if (m_bBirdPole && !GZ_BirdPlay.Gone())
			GZ_BirdWires.RemovePole(m_vBirdPole);
	}
}
