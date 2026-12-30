//! What the droppings of a bird look like
enum GZ_EBirdDropping
{
	WHITE,	//!< birds of prey and vultures: white, chalky
	MIXED	//!< all others: white with a dark core
}

//! One dropping on its way down
class GZ_FallingDropping
{
	IEntity m_Entity;
	vector m_vPos;
	vector m_vVel;
	float m_fSize;
	GZ_EBirdDropping m_eKind;
	float m_fAge;
}

//! An old dropping that still has to be put under a perch
class GZ_OldDropping
{
	vector m_vPos;
	float m_fSize;
	GZ_EBirdDropping m_eKind;
}

[EntityEditorProps(category: "GRAD Birds/Birds", description: "Made by the bird flocks themselves, do not place", insertable: false)]
class GZ_BirdDroppingsClass : GenericEntityClass
{
}

//! Bird droppings: a falling drop, then a decal where it lands. Runs on each player's machine alone, like the birds.
//! The flocks only call Tick once per bird and frame. The entity makes itself when it is needed and sleeps when nothing falls.
class GZ_BirdDroppings : GenericEntity
{
	static const ResourceName DROP_MODEL = "{E726679DA3FCCB90}Particles/prefabs/Water_Drop/Water_Drop.xob";
	static const string DROP_SLOT = "Water_Drop_model";
	static const ResourceName DROP_MATERIAL = "{6B1D5851D2CEDDEA}Assets/Animals/Birds/Droppings/GZ_Dropping_Drop.emat";
	static const ResourceName WHITE_MATERIAL = "{6B1D4A9A967A4081}Assets/Animals/Birds/Droppings/GZ_Dropping_White.emat";
	static const ResourceName MIXED_MATERIAL = "{6B1D4C0147E427F9}Assets/Animals/Birds/Droppings/GZ_Dropping_Mixed.emat";
	static const ResourceName STREAK_MATERIAL = "{6B1DBCF56AC548AC}Assets/Animals/Birds/Droppings/GZ_Dropping_Streak.emat";

	static const int MAX_FALLING = 12;			//!< drops in the air at the same time
	static const int MAX_SPLATS = 180;			//!< marks at the same time, all flocks together
	static const int MAX_OLD = 120;				//!< no more old droppings under perches from this number of marks on: the rest is for falling ones
	static const int MAX_PLACES = 40;			//!< remembered perches
	static const float LIFETIME = 900;			//!< seconds a mark stays
	static const float RANGE = 60;				//!< metres from the camera, measured on the map
	static const float MAX_FALL = 160;			//!< metres an old dropping is looked for below a perch
	static const float OLD_DISTANCE = 12;		//!< old droppings under a perch never appear closer to the camera than this
	static const float STEEP = 0.7;			//!< surfaces with a smaller normal.y get a streak (steeper than about 45 degrees)
	static const float SPLAT_PART = 0.75;		//!< part of a picture that a splat fills
	static const float STREAK_LENGTH = 6;		//!< height of a streak's picture, as multiple of the mark's width; the streaks fill 35 to 95 % of it
	static const float STREAK_MAX = 0.8;		//!< metres
	static const float DROP_PART = 0.22;		//!< width of the drop, as part of the mark's width

	protected static GZ_BirdDroppings s_Instance;

	//------------------------------------------------------------------------------------------------
	static void ForgetWorld()
	{
		s_Instance = null;
	}

	protected ref array<ref GZ_FallingDropping> m_aFalling = {};
	protected ref array<ref GZ_OldDropping> m_aOld = {};
	protected ref array<IEntity> m_aSpare = {};
	protected ref array<float> m_aEnds = {};		// when the marks fade, oldest first
	protected ref array<vector> m_aPlaces = {};
	protected ref array<float> m_aPlaceEnds = {};
	protected ref TraceParam m_Trace = new TraceParam();
	protected vector m_vHit;
	protected vector m_vNormal;
	protected float m_fModelWidth = 0.01;

	//------------------------------------------------------------------------------------------------
	//! One bird, every frame.
	//! Uses the engine's own random numbers, not the flock's: the flock's are the same on all machines and must stay so.
	//! \param[in] left seconds until its next dropping, kept by the bird (0 at the start)
	//! \param[in] minutes mean time between two droppings; 0 = never
	//! \param[in] pos place of the tail
	//! \param[in] size width of the mark in metres
	//! \param[in] perched the bird sits on a wire, pole, wall or roof: then there are older droppings below it too
	//! \return the new value for left
	static float Tick(float left, float timeSlice, float minutes, vector pos, vector vel, float size, GZ_EBirdDropping kind, bool perched)
	{
		if (minutes <= 0)
			return 0;

		if (left <= 0)											// new bird: somewhere within the first interval
			return Math.RandomFloat(1, minutes * 60);

		float before = left;
		left -= timeSlice;
		if (perched && Math.Floor(before * 0.5) != Math.Floor(left * 0.5))		// every two seconds: the camera may have come near only now
			Settled(pos, size, kind);

		if (left > 0)
			return left;

		Drop(pos, vel, size, kind);
		return minutes * 60 * Math.RandomFloat(0.4, 1.6);
	}

	//------------------------------------------------------------------------------------------------
	//! Let one dropping fall
	//! \param[in] size width of the mark in metres
	static void Drop(vector pos, vector vel, float size, GZ_EBirdDropping kind)
	{
		GZ_BirdDroppings all = Get(pos);
		if (!all || all.m_aFalling.Count() >= MAX_FALLING)
			return;

		GZ_FallingDropping drop = new GZ_FallingDropping();
		drop.m_vPos = pos;
		drop.m_vVel = vel + Vector(Math.RandomFloat(-0.15, 0.15), -0.3, Math.RandomFloat(-0.15, 0.15));
		drop.m_fSize = size * Math.RandomFloat(0.7, 1.25);
		drop.m_eKind = kind;
		drop.m_Entity = all.TakeModel();
		all.m_aFalling.Insert(drop);
		all.Place(drop);
		all.SetEventMask(EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	//! A bird sits on a wire, pole or roof. The first time this is reported for a place, some older droppings are put below it.
	//! \param[in] pos place of the tail
	static void Settled(vector pos, float size, GZ_EBirdDropping kind, int count = 4)
	{
		if (count <= 0)
			return;

		GZ_BirdDroppings all = Get(pos);
		if (!all)
			return;

		float now = all.Now();
		while (!all.m_aEnds.IsEmpty() && all.m_aEnds[0] < now)
			all.m_aEnds.RemoveOrdered(0);
		while (!all.m_aPlaceEnds.IsEmpty() && all.m_aPlaceEnds[0] < now)
		{
			all.m_aPlaceEnds.RemoveOrdered(0);
			all.m_aPlaces.RemoveOrdered(0);
		}

		if (all.m_aPlaces.Count() >= MAX_PLACES || all.m_aEnds.Count() + all.m_aOld.Count() >= MAX_OLD)
			return;

		foreach (vector place : all.m_aPlaces)
		{
			if (vector.DistanceSq(place, pos) < 0.36)
				return;
		}

		all.m_aPlaces.Insert(pos);
		all.m_aPlaceEnds.Insert(now + LIFETIME);

		count = Math.RandomIntInclusive(Math.Max(1, count - 2), count + 2);
		for (int i = 0; i < count; i++)
		{
			GZ_OldDropping old = new GZ_OldDropping();
			float angle = Math.RandomFloat(0, Math.PI2);
			float far = Math.RandomFloat(0, 1) * Math.RandomFloat(0.05, 0.32);		// dense in the middle
			old.m_vPos = pos + Vector(Math.Sin(angle) * far, 0, Math.Cos(angle) * far);
			old.m_fSize = size * Math.RandomFloat(0.6, 1.2);
			old.m_eKind = kind;
			all.m_aOld.Insert(old);
		}

		all.SetEventMask(EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	//! The entity that holds everything, or null if this is no place for droppings
	protected static GZ_BirdDroppings Get(vector pos)
	{
		if (System.IsConsoleApp() || !GZ_BirdPlay.In(null))
			return null;

		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return null;

		vector camera[4];
		world.GetCurrentCamera(camera);
		float x = camera[3][0] - pos[0];
		float z = camera[3][2] - pos[2];
		if (x * x + z * z > RANGE * RANGE)
			return null;

		if (!s_Instance)
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			Math3D.MatrixIdentity4(params.Transform);
			s_Instance = GZ_BirdDroppings.Cast(GetGame().SpawnEntity(GZ_BirdDroppings, world, params));
		}

		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	protected float Now()
	{
		return GetWorld().GetWorldTime() * 0.001;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity TakeModel()
	{
		IEntity model;
		while (!model && !m_aSpare.IsEmpty())
		{
			model = m_aSpare[m_aSpare.Count() - 1];
			m_aSpare.Remove(m_aSpare.Count() - 1);
		}

		if (!model)
		{
			Resource resource = Resource.Load(DROP_MODEL);
			if (!resource || !resource.IsValid())
				return null;

			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			Math3D.MatrixIdentity4(params.Transform);
			model = GetGame().SpawnEntity(GenericEntity, GetWorld(), params);
			if (!model)
				return null;

			model.SetObject(resource.GetResource().ToVObject(), string.Format("$remap '%1' '%2';", DROP_SLOT, DROP_MATERIAL));
			vector low;
			vector high;
			model.GetBounds(low, high);
			m_fModelWidth = Math.Max(high[0] - low[0], 0.0001);
		}

		model.SetFlags(EntityFlags.VISIBLE, false);
		return model;
	}

	//------------------------------------------------------------------------------------------------
	//! Puts the model where the drop is, its upper end against the way it falls
	protected void Place(GZ_FallingDropping drop)
	{
		if (!drop.m_Entity)
			return;

		vector up = -drop.m_vVel.Normalized();
		vector side = Vector(up[2], 0, -up[0]);
		if (side.LengthSq() < 0.0001)
			side = "1 0 0";
		side.Normalize();

		float scale = drop.m_fSize * DROP_PART / m_fModelWidth;
		vector mat[4];
		mat[0] = side * scale;
		mat[1] = up * scale;
		mat[2] = side * up * scale;
		mat[3] = drop.m_vPos;
		drop.m_Entity.SetWorldTransform(mat);
		drop.m_Entity.Update();
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		if (GZ_BirdPlay.Gone())
			return;

		float now = Now();
		while (!m_aEnds.IsEmpty() && m_aEnds[0] < now)
			m_aEnds.RemoveOrdered(0);

		for (int i = m_aFalling.Count() - 1; i >= 0; i--)
		{
			GZ_FallingDropping drop = m_aFalling[i];
			if (Fall(drop, timeSlice))
				continue;

			if (drop.m_Entity)
			{
				drop.m_Entity.ClearFlags(EntityFlags.VISIBLE, false);
				m_aSpare.Insert(drop.m_Entity);
			}
			m_aFalling.Remove(i);
		}

		if (!m_aOld.IsEmpty())									// one a frame is enough
		{
			PutOld(m_aOld[0]);
			m_aOld.RemoveOrdered(0);
		}

		if (m_aFalling.IsEmpty() && m_aOld.IsEmpty())
			ClearEventMask(EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the drop has landed or is lost
	protected bool Fall(GZ_FallingDropping drop, float timeSlice)
	{
		drop.m_fAge += timeSlice;
		if (drop.m_fAge > 20)
			return false;

		// air drag: a drop does not get faster than about 11 m/s
		drop.m_vVel = drop.m_vVel - drop.m_vVel * Math.Min(1, drop.m_vVel.Length() * 0.08 * timeSlice);
		drop.m_vVel[1] = drop.m_vVel[1] - 9.81 * timeSlice;

		vector next = drop.m_vPos + drop.m_vVel * timeSlice;
		if (Hit(drop.m_vPos, next))
		{
			Mark(drop.m_fSize, drop.m_eKind);
			return false;
		}

		drop.m_vPos = next;
		Place(drop);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void PutOld(GZ_OldDropping old)
	{
		vector camera[4];
		GetWorld().GetCurrentCamera(camera);
		if (!Hit(old.m_vPos, old.m_vPos - vector.Up * MAX_FALL))
			return;

		if (vector.DistanceSq(camera[3], m_vHit) > OLD_DISTANCE * OLD_DISTANCE)
			Mark(old.m_fSize, old.m_eKind);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Hit(vector from, vector to)
	{
		m_Trace.Start = from;
		m_Trace.End = to;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		m_Trace.TraceEnt = null;
		float part = GetWorld().TraceMove(m_Trace, null);
		if (part >= 1)
			return false;

		m_vHit = from + (to - from) * part;
		m_vNormal = m_Trace.TraceNorm;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Leaves the mark at the last hit. The engine takes it away by itself after its lifetime.
	protected void Mark(float size, GZ_EBirdDropping kind)
	{
		IEntity entity = m_Trace.TraceEnt;
		if (!entity || m_aEnds.Count() >= MAX_SPLATS)
			return;

		if (ChimeraCharacter.Cast(entity) || ChimeraWorldUtils.TryGetWaterSurfaceSimple(GetWorld(), m_vHit))
			return;

		// size of CreateDecal = height of one picture in metres, stretch = width / height, angle 0 = picture upright on a wall
		World world = GetWorld();
		if (m_vNormal[1] >= STEEP)
		{
			ResourceName material = MIXED_MATERIAL;
			int pictures = 16;
			if (kind == GZ_EBirdDropping.WHITE)
			{
				material = WHITE_MATERIAL;
				pictures = 9;
			}

			float cell = size / SPLAT_PART;
			world.CreateDecal(entity, m_vHit + m_vNormal * 0.05, -m_vNormal, 0, 0.1 + cell * 0.5, Math.RandomFloat(0, Math.PI2), cell, 1, material, LIFETIME, 0xFFFFFFFF, Math.RandomInt(0, pictures));
		}
		else
		{
			// the drop hits where the head of the streak is, the rest runs down from there
			float high = Math.Min(size * STREAK_LENGTH, STREAK_MAX);
			vector down = m_vNormal * m_vNormal[1] - vector.Up;
			down.Normalize();
			world.CreateDecal(entity, m_vHit + down * (high * 0.42) + m_vNormal * 0.05, -m_vNormal, 0, 0.1 + size, 0, high, 0.25, STREAK_MATERIAL, LIFETIME, 0xFFFFFFFF, Math.RandomInt(0, 16));
		}

		m_aEnds.Insert(Now() + LIFETIME);
	}

	//------------------------------------------------------------------------------------------------
	void ~GZ_BirdDroppings()
	{
		if (s_Instance == this)
			s_Instance = null;

		BaseWorld world = GetWorld();
		if (world && !world.IsDestroying())
		{
			foreach (IEntity spare : m_aSpare)
			{
				if (spare)
					SCR_EntityHelper.DeleteEntityAndChildren(spare);
			}
			foreach (GZ_FallingDropping drop : m_aFalling)
			{
				if (drop && drop.m_Entity)
					SCR_EntityHelper.DeleteEntityAndChildren(drop.m_Entity);
			}
		}
		m_aSpare.Clear();
		m_aFalling.Clear();
		m_aOld.Clear();
	}
}
