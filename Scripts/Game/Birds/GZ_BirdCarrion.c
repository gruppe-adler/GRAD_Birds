//! The dead people in the world, as food for the birds. Every machine keeps its own list: the engine reports each death everywhere, also to players who join later.
class GZ_Carcass
{
	IEntity m_Entity;
	vector m_vPos;
	vector m_vAxis = vector.Forward;    // from the hips to the head, level
	int m_iDied;                        // ms, tick count
	bool m_bOpen;                       // under the open sky, on the terrain or a roof

	protected static const ref array<string> PARTS = {"Hips", "Spine5", "LeftKnee", "RightKnee", "Head", "LeftForeArm", "RightForeArm"};
	protected static const ref array<float> WIDTHS = {0.17, 0.2, 0.08, 0.08, 0.1, 0.06, 0.06};
	protected ref TraceParam m_Trace = new TraceParam();

	//------------------------------------------------------------------------------------------------
	static int CountParts()
	{
		return PARTS.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Place of a part of the body and half its width
	bool Part(int part, out vector pos, out float width)
	{
		if (!m_Entity || part < 0 || part >= PARTS.Count())
			return false;

		width = WIDTHS[part];
		return Bone(PARTS[part], pos);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Bone(string boneName, out vector pos)
	{
		Animation anim = m_Entity.GetAnimation();
		if (!anim)
			return false;

		int bone = anim.GetBoneIndex(boneName);
		vector mat[4];
		if (bone == -1 || !anim.GetBoneMatrix(bone, mat))
			return false;

		pos = m_Entity.CoordToParent(mat[3]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Looks where the body lies now. False when it is gone
	bool Update()
	{
		if (!m_Entity || !m_Entity.GetWorld())
			return false;

		if (!Bone("Hips", m_vPos))
			m_vPos = m_Entity.GetOrigin();
		vector head;
		if (Bone("Head", head))
		{
			vector axis = head - m_vPos;
			axis[1] = 0;
			if (axis.LengthSq() > 0.04)
				m_vAxis = axis.Normalized();
		}

		// not in vehicles, houses, caves and tunnels
		m_bOpen = false;
		if (CompartmentAccessComponent.GetVehicleIn(m_Entity) || m_vPos[1] < m_Entity.GetWorld().GetSurfaceY(m_vPos[0], m_vPos[2]) - 0.6)
			return true;

		m_Trace.Start = m_vPos + vector.Up * 0.8;
		m_Trace.End = m_vPos + vector.Up * 40;
		m_Trace.Flags = TraceFlags.ENTS;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		m_Trace.Exclude = m_Entity;
		m_bOpen = m_Entity.GetWorld().TraceMove(m_Trace, null) >= 1;
		return true;
	}
}

class GZ_BirdCarrion
{
	protected static ref array<ref GZ_Carcass> s_aDead = {};
	protected static int s_iChecked;

	//------------------------------------------------------------------------------------------------
	static void ForgetWorld()
	{
		if (s_aDead)
			s_aDead.Clear();
		s_iChecked = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \param old  died before this player joined: the birds come at once
	static void Report(IEntity body, bool old)
	{
		if (!body || !GZ_BirdPlay.In(body))
			return;

		foreach (GZ_Carcass known : s_aDead)
		{
			if (known.m_Entity == body)
				return;
		}

		GZ_Carcass carcass = new GZ_Carcass();
		carcass.m_Entity = body;
		carcass.m_iDied = System.GetTickCount();
		if (old)
			carcass.m_iDied -= 3600000;
		carcass.m_vPos = body.GetOrigin();
		s_aDead.Insert(carcass);
	}

	//------------------------------------------------------------------------------------------------
	//! The body nearest to a place that has lain there long enough. A bird that has one already keeps it
	static GZ_Carcass Find(vector home, float radius, float delay, GZ_Carcass present)
	{
		int now = System.GetTickCount();
		if (Math.AbsInt(now - s_iChecked) > 1500)
		{
			s_iChecked = now;
			for (int i = s_aDead.Count() - 1; i >= 0; i--)
			{
				if (!s_aDead[i].Update())
					s_aDead.Remove(i);
			}
		}

		GZ_Carcass best;
		float least = radius;
		foreach (GZ_Carcass carcass : s_aDead)
		{
			if (!carcass.m_bOpen || now - carcass.m_iDied < delay * 1000)
				continue;

			float dist = vector.Distance(carcass.m_vPos, home);
			if (dist >= radius)
				continue;

			if (carcass == present)
				return present;

			if (dist < least)
			{
				least = dist;
				best = carcass;
			}
		}
		return best;
	}
}

//! All characters on this machine, for the birds that are afraid of them
class GZ_BirdPeople
{
	static ref array<IEntity> s_aAll = {};

	//------------------------------------------------------------------------------------------------
	static void ForgetWorld()
	{
		if (s_aAll)
			s_aAll.Clear();
	}
}

modded class SCR_CharacterControllerComponent
{
	protected bool m_bGZ_GrenadeHooked;
	protected bool m_bGZ_ShotHooked;

	//------------------------------------------------------------------------------------------------
	override void OnInit(IEntity owner)
	{
		super.OnInit(owner);
		if (!owner || !GZ_BirdPlay.In(owner))
			return;

		if (!GZ_BirdPeople.s_aAll.Contains(owner))
			GZ_BirdPeople.s_aAll.Insert(owner);

		// thrown grenades, for the birds that sit where they explode
		if (!System.IsConsoleApp())
		{
			EventHandlerManagerComponent events = EventHandlerManagerComponent.Cast(owner.FindComponent(EventHandlerManagerComponent));
			if (events)
			{
				events.RegisterScriptHandler("OnGrenadeThrown", this, GZ_OnGrenadeThrown);
				m_bGZ_GrenadeHooked = true;
			}
		}
		else
		{
			// without a screen there are no muzzle effects: shots and grenades of soldiers without a player are heard here
			EventHandlerManagerComponent handlers = EventHandlerManagerComponent.Cast(owner.FindComponent(EventHandlerManagerComponent));
			if (handlers)
			{
				handlers.RegisterScriptHandler("OnProjectileShot", this, GZ_OnProjectileShot);
				handlers.RegisterScriptHandler("OnGrenadeThrown", this, GZ_OnGrenadeThrown);
				m_bGZ_ShotHooked = true;
				m_bGZ_GrenadeHooked = true;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (owner)
		{
			if (GZ_BirdPeople.s_aAll)
				GZ_BirdPeople.s_aAll.RemoveItem(owner);

			if (m_bGZ_GrenadeHooked)
			{
				EventHandlerManagerComponent events = EventHandlerManagerComponent.Cast(owner.FindComponent(EventHandlerManagerComponent));
				if (events)
				{
					events.RemoveScriptHandler("OnGrenadeThrown", this, GZ_OnGrenadeThrown);
					if (m_bGZ_ShotHooked)
						events.RemoveScriptHandler("OnProjectileShot", this, GZ_OnProjectileShot);
				}
				m_bGZ_ShotHooked = false;
				m_bGZ_GrenadeHooked = false;
			}
		}
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void GZ_OnProjectileShot(int playerID, BaseWeaponComponent weapon, IEntity entity)
	{
		IEntity body = GetCharacter();
		if (!body)
			return;
		GZ_BirdHits.HearShot(body.GetOrigin(), body);
		GZ_BirdHits.Track(entity, body);
	}

	//------------------------------------------------------------------------------------------------
	protected void GZ_OnGrenadeThrown(int playerID, BaseWeaponComponent weapon, IEntity entity)
	{
		GZ_BirdHits.Track(entity, GetCharacter());
	}

	//------------------------------------------------------------------------------------------------
	override void OnLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState, bool isJIP)
	{
		super.OnLifeStateChanged(previousLifeState, newLifeState, isJIP);
		if (newLifeState == ECharacterLifeState.DEAD)
			GZ_BirdCarrion.Report(GetCharacter(), isJIP);
	}
}
