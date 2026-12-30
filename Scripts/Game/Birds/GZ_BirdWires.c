//! Powerlines as places to sit. The game gives scripts no access to a finished cable, but every power pole can read the line it belongs to while it is created.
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
}

class GZ_BirdWires
{
	protected static ref array<ref GZ_BirdWire> s_aWires = {};
	protected static ref array<ref GZ_BirdPole> s_aPoles = {};
	protected static ref set<string> s_aKnownLines = new set<string>();

	//------------------------------------------------------------------------------------------------
	static void ForgetWorld()
	{
		if (s_aWires)
			s_aWires.Clear();
		if (s_aPoles)
			s_aPoles.Clear();
		if (s_aKnownLines)
			s_aKnownLines.Clear();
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
	//! Sag in metres per metre, 0 = not known: nobody sits there
	protected static float SagOf(ResourceName material)
	{
		if (material.Contains("WoodenSmall_01_powerline") || material.Contains("HV_03_powerline_wire"))
			return 0.07;
		if (material.Contains("EHV_powerline_wire"))
			return 0.04;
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
		if (!src || System.IsConsoleApp() || !GZ_BirdPlay.In(this))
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
