//! How hard a bird is hit
enum GZ_EBirdHit
{
	BUMP,	//!< a graze or a push: it panics and loses feathers on its way
	KILL,	//!< dead in one piece: it falls and stays lying
	BURST	//!< torn to pieces: feathers, flesh and blood
}

//! A projectile on its way
class GZ_BirdShot
{
	IEntity m_Entity;
	IEntity m_Shooter;
	BaseTriggerComponent m_Trigger;
	vector m_vPos;
	vector m_vVel;
	float m_fMass;		// kg
	float m_fBlast;		// m, everything closer than this is torn up when it explodes; 0 = no explosive
	float m_fAge;
	bool m_bOurs;		// fired by the player at this machine: the others are told what it hits
}

//! A vehicle that moves
class GZ_BirdVehicle
{
	IEntity m_Entity;
	VehicleHelicopterSimulation m_Rotors;
	vector m_vLast[4];
	vector m_vVel;
	vector m_vMin;
	vector m_vMax;
	float m_fReach;		// m from its origin
	bool m_bFresh = true;
}

//! A dead bird that falls or lies on the ground
class GZ_BirdBody
{
	IEntity m_Entity;
	BirdAnimationComponent m_Anim;
	int m_iVarMove = -1;
	vector m_vPos;
	vector m_vVel;
	vector m_vAhead;
	vector m_vUp;
	float m_fSize = 1;
	float m_fSpin;		// rad/s
	float m_fAge;
	float m_fLies = -1;	// s since it came down, -1 = still falls
	float m_fStain;		// m, the blood below it
}

//! Blood on its way to the ground, a wall or a vehicle. It is not seen, the stain it leaves is
class GZ_BirdBlood
{
	vector m_vPos;
	vector m_vVel;
	float m_fAge;
	float m_fSize;		// m, the stain
	bool m_bSplash;
}

//! A torn off wing, tail or head. It flies off, tumbles and stays where it falls
class GZ_BirdBit
{
	IEntity m_Entity;
	vector m_vPos;
	vector m_vVel;
	vector m_vMiddle;	// m at scale 1, where the piece is in its model
	vector m_vAhead;
	vector m_vUp;
	vector m_vAxis;
	float m_fSpin;		// rad/s
	float m_fSize;
	float m_fDrag;		// wings sail, a head falls
	float m_fAge;
	float m_fStain;
	bool m_bLies;
}

class GZ_BirdHitsClass : GenericEntityClass
{
}

//! What hits birds: projectiles, explosions, vehicles and rotors. The birds have no bodies in the game's physics,
//! so the paths of projectiles and vehicles are compared with the birds.
//! Bullets of a player: his machine decides, because he aims at the birds he sees, and tells the server. Everything else, also explosions, the server decides.
class GZ_BirdHits : GenericEntity
{
	static const float RANGE = 600;				//!< m from the camera, further away nothing is looked at
	static const float HEAVY_SPEED = 8.34;		//!< m/s = 30 km/h: a faster vehicle tears a bird up
	static const float SLOWEST = 1;				//!< m/s, slower vehicles do nothing
	static const float HEAVY_ENERGY = 10000;	//!< J: 12.7 mm and more tears up every bird, wherever it hits
	static const int MAX_SHOTS = 60;
	static const int MAX_BODIES = 12;
	protected static const ResourceName BLOOD = "{6B2F714AEBE494CF}Particles/Animals/Feathers/GZ_Blood_Hit.ptc";
	protected static const ref array<ResourceName> SPLASHES = {
		"{6B2F478758E8D0F0}Particles/Animals/Feathers/GZ_Blood_StainA.emat",
		"{6B2F27209C6B19A7}Particles/Animals/Feathers/GZ_Blood_StainB.emat"
	};
	protected static const ResourceName SPOT = "{6B2F08AB6ACF6F77}Particles/Animals/Feathers/GZ_Blood_StainSmall.emat";
	static const int MAX_BLOOD = 50;			//!< drops in the air at the same time
	static const int MAX_STAINS = 80;			//!< at the same time, the oldest goes first
	static const float STAIN_TIME = 600;		//!< s
	static const float STAIN_RANGE = 80;		//!< m from the camera, further away nobody sees them
	protected static const float BIG_WING = 0.55;	//!< m, half the span: such a wing never flies off whole
	protected static const float WHOLE_WING = 0.15;	//!< chance of the smaller ones
	protected static const int MAX_BURSTS = 14;		//!< clouds of feathers within BURST_TIME: 140 at once took half of the pictures per second
	protected static const float BURST_TIME = 3000;	//!< ms
	static const int MAX_BITS = 60;				//!< torn off pieces, the oldest goes first
	static const float BIT_TIME = 180;			//!< s
	static const float LIE_TIME = 240;			//!< s a dead bird lies there at least

	static ref array<Vehicle> s_aVehicles = {};	//!< all on this machine
	static bool s_bLog;

	protected static GZ_BirdHits s_Instance;

	protected ref array<ref GZ_BirdShot> m_aShots = {};
	protected ref array<ref GZ_BirdVehicle> m_aMoving = {};
	protected ref array<ref GZ_BirdBody> m_aBodies = {};
	protected ref array<ref GZ_BirdBlood> m_aBlood = {};
	protected ref array<ref GZ_BirdBit> m_aBits = {};
	protected ref array<float> m_aBursts = {};	// ms, world time of the last clouds of feathers
	protected float m_fStainsFrom;              // ms, world time
	protected ref array<Decal> m_aStains = {};
	protected ref array<float> m_aStainAges = {};
	protected static ref array<ref Resource> s_aLoaded;		// kept, else the first stain is a black square for a moment
	protected ref array<ParticleEffectEntity> m_aTrails = {};	// effects that go along with a bird
	protected ref array<IEntity> m_aTrailBirds = {};
	// never with ExcludeArray: a TraceParam that is used again keeps every list it was ever given, and each trace gets slower than the one before
	protected ref TraceParam m_Trace = new TraceParam();
	protected float m_fVehicleWait;
	protected vector m_vCamera;

	//------------------------------------------------------------------------------------------------
	static void ForgetWorld()
	{
		if (s_aVehicles)
			s_aVehicles.Clear();
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	void GZ_BirdHits(IEntitySource src, IEntity parent)
	{
		SetFlags(EntityFlags.ACTIVE, false);
		SetEventMask(EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	void ~GZ_BirdHits()
	{
		if (s_Instance == this)
			s_Instance = null;

		BaseWorld world = GetWorld();
		if (world && !world.IsDestroying())
		{
			foreach (GZ_BirdBody body : m_aBodies)
			{
				if (body && body.m_Entity)
					SCR_EntityHelper.DeleteEntityAndChildren(body.m_Entity);
			}
			foreach (GZ_BirdBit bit : m_aBits)
			{
				if (bit && bit.m_Entity)
					SCR_EntityHelper.DeleteEntityAndChildren(bit.m_Entity);
			}
			foreach (ParticleEffectEntity trail : m_aTrails)
			{
				if (trail)
					trail.StopEmission();
			}
		}
		m_aBodies.Clear();
		m_aBits.Clear();
		m_aBlood.Clear();
		m_aStains.Clear();
		m_aStainAges.Clear();
		m_aTrails.Clear();
		m_aTrailBirds.Clear();
		m_aShots.Clear();
		m_aMoving.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! The entity that does it, or null where there are no birds. The flocks call this when they appear
	static GZ_BirdHits Get()
	{
		if (!GZ_BirdPlay.In(null))
			return null;

		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return null;

		if (!s_Instance)
		{
			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			Math3D.MatrixIdentity4(params.Transform);
			s_Instance = GZ_BirdHits.Cast(GetGame().SpawnEntity(GZ_BirdHits, world, params));
		}
		if (s_Instance)
			s_Instance.SetEventMask(EntityEvent.FRAME);
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! All vehicles near the birds with their speed, or null
	static array<ref GZ_BirdVehicle> GetMoving()
	{
		if (!s_Instance)
			return null;
		return s_Instance.m_aMoving;
	}

	//------------------------------------------------------------------------------------------------
	//! A weapon was fired. The server decides who is afraid of it; it does not see muzzle effects itself when it has no screen, so the shooter tells it
	static void HearShot(vector pos, IEntity shooter)
	{
		GZ_BirdFlock.ReportShot(pos);
		if (Replication.IsServer() || !shooter || !GZ_BirdFlock.AnyShown())
			return;

		SCR_PlayerController me = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		int local = SCR_PlayerController.GetLocalPlayerId();
		if (me && local > 0 && ShooterOf(shooter.GetRootParent()) == local)
			me.GZ_TellBirdShot(pos);
	}

	//------------------------------------------------------------------------------------------------
	//! Close enough to somebody who can see birds
	protected bool InRange(vector pos, float range)
	{
		if (!Replication.IsServer())
			return vector.DistanceSq(pos, m_vCamera) < range * range;
		vector eye;
		return GZ_BirdEyes.NearestSq(pos, eye) < range * range;
	}

	//------------------------------------------------------------------------------------------------
	//! A weapon was fired or a grenade thrown
	//! \param shooter  the weapon or the person: it does not stop its own bullet
	static void Track(IEntity projectile, IEntity shooter)
	{
		if (!projectile || !GZ_BirdFlock.AnyShown())
			return;

		GZ_BirdHits all = Get();
		if (!all || all.m_aShots.Count() >= MAX_SHOTS || !all.InRange(projectile.GetOrigin(), RANGE * 2))
			return;

		foreach (GZ_BirdShot known : all.m_aShots)
		{
			if (known.m_Entity == projectile)
				return;
		}

		ProjectileMoveComponent mover = ProjectileMoveComponent.Cast(projectile.FindComponent(ProjectileMoveComponent));
		if (!mover)
			return;

		GZ_BirdShot shot = new GZ_BirdShot();
		shot.m_Entity = projectile;
		if (shooter)
			shot.m_Shooter = shooter.GetRootParent();
		shot.m_vPos = projectile.GetOrigin();
		shot.m_vVel = mover.GetVelocity();
		shot.m_fMass = 0.01;
		BaseContainer source = mover.GetComponentSource(projectile);
		if (source)
		{
			source.Get("Mass", shot.m_fMass);
			if (shot.m_vVel.LengthSq() < 1)
			{
				float speed = 0;
				source.Get("InitSpeed", speed);
				vector mat[4];
				projectile.GetWorldTransform(mat);
				shot.m_vVel = mat[2] * speed;
			}
		}
		shot.m_fBlast = BlastOf(projectile, shot.m_fMass);
		if (shot.m_fBlast > 0)
			shot.m_Trigger = BaseTriggerComponent.Cast(projectile.FindComponent(BaseTriggerComponent));

		// only the shooter's machine decides about the shots of a player, and only the server about all others
		int player = ShooterOf(shot.m_Shooter);
		int local = SCR_PlayerController.GetLocalPlayerId();
		if (player > 0 && player != local || player <= 0 && !Replication.IsServer())
			return;
		shot.m_bOurs = player > 0 && player == local;

		if (s_bLog)
			Print(string.Format("[GZ_BirdHits] shot, %1 kg, %2 m/s, blast %3 m, player %4", shot.m_fMass, shot.m_vVel.Length(), shot.m_fBlast, player), LogLevel.NORMAL);
		all.m_aShots.Insert(shot);
	}

	//------------------------------------------------------------------------------------------------
	//! \param shooter  person or vehicle
	//! \return number of the player who fires, 0 = none. In a vehicle the player at a gun before the one who drives
	protected static int ShooterOf(IEntity shooter)
	{
		PlayerManager players = GetGame().GetPlayerManager();
		if (!shooter || !players)
			return 0;
		if (ChimeraCharacter.Cast(shooter))
			return players.GetPlayerIdFromControlledEntity(shooter);

		array<int> all = {};
		players.GetPlayers(all);
		int driver = 0;
		foreach (int id : all)
		{
			ChimeraCharacter person = ChimeraCharacter.Cast(players.GetPlayerControlledEntity(id));
			if (!person || person.GetRootParent() != shooter)
				continue;
			CompartmentAccessComponent access = person.GetCompartmentAccessComponent();
			if (!access)
				continue;
			BaseCompartmentSlot seat = access.GetCompartment();
			if (TurretCompartmentSlot.Cast(seat))
				return id;
			if (PilotCompartmentSlot.Cast(seat))
				driver = id;
		}
		return driver;
	}

	//------------------------------------------------------------------------------------------------
	//! m within which the explosion of this projectile tears up birds. 0 for bullets, smoke, flares and practice rounds
	protected static float BlastOf(IEntity projectile, float mass)
	{
		if (mass < 0.1)
			return 0;

		EntityPrefabData data = projectile.GetPrefabData();
		if (data)
		{
			string name = data.GetPrefabName();
			if (name.Contains("Flare") || name.Contains("Smoke") || name.Contains("Illum") || name.Contains("Practice"))
				return 0;
		}

		array<Managed> triggers = {};
		projectile.FindComponents(BaseTriggerComponent, triggers);
		foreach (Managed one : triggers)
		{
			BaseTriggerComponent trigger = BaseTriggerComponent.Cast(one);
			if (!trigger)
				continue;
			BaseContainer source = trigger.GetComponentSource(projectile);
			if (!source)
				continue;
			BaseContainerList effects = source.GetObjectArray("PROJECTILE_EFFECTS");
			if (!effects)
				continue;
			for (int i = 0, count = effects.Count(); i < count; i++)
			{
				ResourceName warhead;
				if (!effects.Get(i).Get("EffectPrefab", warhead) || warhead.IsEmpty() || warhead.Contains("Smoke") || warhead.Contains("Practice"))
					continue;
				return Math.Clamp(4 * Math.Pow(mass / 0.4, 0.333), 2, 25);
			}
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		if (timeSlice <= 0 || GZ_BirdPlay.Gone())
			return;

		if (!System.IsConsoleApp())
		{
			vector camera[4];
			GetWorld().GetCurrentCamera(camera);
			m_vCamera = camera[3];
		}

		for (int i = m_aBodies.Count() - 1; i >= 0; i--)
		{
			if (!MoveBody(m_aBodies[i], timeSlice))
				m_aBodies.Remove(i);
		}

		for (int bit = m_aBits.Count() - 1; bit >= 0; bit--)
		{
			if (!MoveBit(m_aBits[bit], timeSlice))
				m_aBits.RemoveOrdered(bit);
		}
		for (int d = m_aBlood.Count() - 1; d >= 0; d--)
		{
			if (!MoveBlood(m_aBlood[d], timeSlice))
				m_aBlood.Remove(d);
		}
		for (int e = m_aStainAges.Count() - 1; e >= 0; e--)
		{
			m_aStainAges[e] = m_aStainAges[e] + timeSlice;
			if (m_aStainAges[e] < STAIN_TIME - 5)
				continue;
			// the engine takes it away
			m_aStainAges.RemoveOrdered(e);
			m_aStains.RemoveOrdered(e);
		}

		for (int n = m_aTrails.Count() - 1; n >= 0; n--)
		{
			ParticleEffectEntity trail = m_aTrails[n];
			IEntity follow = m_aTrailBirds[n];
			if (trail && follow)
			{
				// Feather trail EmittingTime is 3.4 s; stop moving the emitter once emission has ended
				if (trail.GetTotalSimulationTime() > 4.0)
				{
					m_aTrails.Remove(n);
					m_aTrailBirds.Remove(n);
					continue;
				}
				trail.SetOrigin(follow.GetOrigin() + vector.Up * 0.06);
				trail.Update();
				if (s_bLog)
					Print(string.Format("[GZ_BirdHits] trail %1 bird %2 time %3 state %4 particles %5", trail.GetOrigin(), follow.GetOrigin(), trail.GetTotalSimulationTime(), trail.GetState(), trail.HasActiveParticles()), LogLevel.NORMAL);
				continue;
			}
			// the feathers that are out go on falling
			if (trail)
				trail.StopEmission();
			m_aTrails.Remove(n);
			m_aTrailBirds.Remove(n);
		}

		if (!GZ_BirdFlock.AnyShown())
		{
			m_aShots.Clear();
			m_aMoving.Clear();
			if (m_aBodies.IsEmpty() && m_aBits.IsEmpty() && m_aTrails.IsEmpty() && m_aBlood.IsEmpty() && m_aStains.IsEmpty())
				ClearEventMask(EntityEvent.FRAME);
			return;
		}

		for (int k = m_aShots.Count() - 1; k >= 0; k--)
		{
			if (!MoveShot(m_aShots[k], timeSlice))
				m_aShots.Remove(k);
		}

		// only the server looks at vehicles
		if (!Replication.IsServer())
			return;
		m_fVehicleWait -= timeSlice;
		if (m_fVehicleWait <= 0)
		{
			m_fVehicleWait = 0.4;
			FindVehicles();
		}
		foreach (GZ_BirdVehicle vehicle : m_aMoving)
		{
			MoveVehicle(vehicle, timeSlice);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when it is gone
	protected bool MoveShot(GZ_BirdShot shot, float dt)
	{
		shot.m_fAge += dt;
		vector from = shot.m_vPos;
		vector before = shot.m_vVel;
		float was = before.Length();
		bool alive = shot.m_Entity != null;
		if (alive && shot.m_fBlast > 0)
		{
			// what is left of a grenade stays a while after the explosion
			if (shot.m_Trigger && shot.m_Trigger.WasTriggered())
			{
				alive = false;
				shot.m_vPos = shot.m_Entity.GetOrigin();
				shot.m_vVel = vector.Zero;
				from = shot.m_vPos;
				before = vector.Zero;
				was = 0;
			}
		}
		vector to = from + before * (dt * 1.5);
		vector bend = to;
		bool bent = !alive && was > 1;
		if (alive)
		{
			to = shot.m_Entity.GetOrigin();
			vector way = to - from;
			float far = way.Length();
			if (far < 0.001)
				return shot.m_fAge < 60;

			// It has struck something in this frame and flies on in another direction.
			// The speed is taken from the way
			vector along = way * (1 / far);
			before.Normalize();
			float now = Math.Min(far / Math.Max(dt, 0.001), was);
			if (was < 1)
				now = far / Math.Max(dt, 0.001);
			if (was > 1 && vector.Dot(along, before) < 0.999)
			{
				bent = true;
				bend = from + before * far;
			}
			else
			{
				// single frames are uneven, it only slows down bit by bit
				now = Math.Max(now, was * 0.98);
			}
			shot.m_vVel = along * now;
		}
		if (bent)
		{
			// as far as its way was free
			m_Trace.Start = from;
			m_Trace.End = bend;
			m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
			m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
			m_Trace.Exclude = shot.m_Shooter;
			bend = from + (bend - from) * GetWorld().TraceMove(m_Trace, FilterShot);
			m_Trace.Exclude = null;
			if (!alive)
				to = bend;
		}
		shot.m_vPos = to;

		float speed = Math.Max(was, shot.m_vVel.Length());
		if (s_bLog && shot.m_fAge < 0.3)
			Print(string.Format("[GZ_BirdHits] way %1 to %2 over %3, there %4, %5 m/s", from, to, bend, alive, speed), LogLevel.NORMAL);
		if (speed > 15)
		{
			if (bent)
				GZ_BirdFlock.TestShot(from, bend, 0.5 * shot.m_fMass * speed * speed, shot.m_bOurs, shot.m_Shooter);
			speed = shot.m_vVel.Length();
			if (alive && bent)
				GZ_BirdFlock.TestShot(bend, to, 0.5 * shot.m_fMass * speed * speed, shot.m_bOurs, shot.m_Shooter);
			else if (alive)
				GZ_BirdFlock.TestShot(from, to, 0.5 * shot.m_fMass * speed * speed, shot.m_bOurs, shot.m_Shooter);
		}

		if (!alive && shot.m_fBlast > 0)
		{
			SCR_PlayerController me = SCR_PlayerController.Cast(GetGame().GetPlayerController());
			if (Replication.IsServer())
				GZ_BirdFlock.TestBlast(to, shot.m_fBlast, shot.m_Shooter);
			else if (me)
				me.GZ_TellBirdBlast(to, shot.m_fBlast);
		}
		return alive && shot.m_fAge < 60 && InRange(to, RANGE * 3);
	}

	//------------------------------------------------------------------------------------------------
	//! A projectile does not stop at other projectiles
	protected bool FilterShot(IEntity entity)
	{
		return entity && !entity.FindComponent(ProjectileMoveComponent);
	}

	//------------------------------------------------------------------------------------------------
	//! A few times a second: which vehicles are near and move
	protected void FindVehicles()
	{
		for (int i = m_aMoving.Count() - 1; i >= 0; i--)
		{
			if (!m_aMoving[i].m_Entity || !InRange(m_aMoving[i].m_Entity.GetOrigin(), RANGE))
				m_aMoving.Remove(i);
		}

		for (int k = s_aVehicles.Count() - 1; k >= 0; k--)
		{
			Vehicle vehicle = s_aVehicles[k];
			if (!vehicle)
			{
				s_aVehicles.Remove(k);
				continue;
			}
			if (!InRange(vehicle.GetOrigin(), RANGE))
				continue;

			bool known = false;
			foreach (GZ_BirdVehicle one : m_aMoving)
			{
				if (one.m_Entity == vehicle)
				{
					known = true;
					break;
				}
			}
			if (known)
				continue;

			GZ_BirdVehicle fresh = new GZ_BirdVehicle();
			fresh.m_Entity = vehicle;
			fresh.m_Rotors = VehicleHelicopterSimulation.Cast(vehicle.FindComponent(VehicleHelicopterSimulation));
			vehicle.GetBounds(fresh.m_vMin, fresh.m_vMax);
			fresh.m_fReach = Math.Max(fresh.m_vMin.Length(), fresh.m_vMax.Length());
			if (fresh.m_Rotors)
				fresh.m_fReach += 6;
			m_aMoving.Insert(fresh);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveVehicle(GZ_BirdVehicle vehicle, float dt)
	{
		if (!vehicle.m_Entity)
			return;

		vector now[4];
		vehicle.m_Entity.GetWorldTransform(now);
		vector before = vehicle.m_vLast[3];
		Math3D.MatrixCopy(now, vehicle.m_vLast);
		if (vehicle.m_bFresh)
		{
			vehicle.m_bFresh = false;
			return;
		}

		// its own way and not the physics: on other machines a vehicle is only shown
		vector way = now[3] - before;
		if (way.LengthSq() > 400)
			return;		// was put somewhere else
		vehicle.m_vVel = vehicle.m_vVel + (way * (1 / dt) - vehicle.m_vVel) * Math.Min(dt * 12, 1);
		bool turns = vehicle.m_Rotors && vehicle.m_Rotors.EngineIsOn();
		float speed = vehicle.m_vVel.Length();
		if (speed < SLOWEST && !turns)
			return;

		GZ_BirdFlock.TestVehicle(vehicle, now, way, speed, turns);
	}

	//------------------------------------------------------------------------------------------------
	//! A dead bird: the flock has let it go, from now on it belongs to this entity
	static bool AddBody(IEntity entity, BirdAnimationComponent anim, vector pos, vector vel, vector ahead, float size, bool stood)
	{
		GZ_BirdHits all = Get();
		if (!all || !entity || !anim)
			return false;

		if (all.m_aBodies.Count() >= MAX_BODIES)
		{
			if (all.m_aBodies[0].m_Entity)
				SCR_EntityHelper.DeleteEntityAndChildren(all.m_aBodies[0].m_Entity);
			all.m_aBodies.RemoveOrdered(0);
		}

		GZ_BirdBody body = new GZ_BirdBody();
		body.m_Entity = entity;
		body.m_Anim = anim;
		body.m_vPos = pos;
		body.m_vVel = vel;
		body.m_vAhead = ahead;
		body.m_vUp = vector.Up;
		body.m_fSize = size;
		vector low, high;
		entity.GetBounds(low, high);
		body.m_fStain = Math.Clamp((high[2] - low[2]) * size * 0.8, 0.12, 0.7);
		body.m_fSpin = Math.RandomFloat(1.5, 4);
		if (Math.RandomFloat01() < 0.5)
			body.m_fSpin = -body.m_fSpin;
		body.m_iVarMove = anim.BindIntVariable("MovementSpeed");
		int dies = anim.BindCommand("CMD_Death");
		if (stood)
		{
			body.m_fLies = 0;
			body.m_fSpin = 0;
			anim.SetIntVariable(body.m_iVarMove, 0);
		}
		else
		{
			anim.SetIntVariable(body.m_iVarMove, 1);
		}
		anim.CallCommand(dies, 1, 0);
		all.m_aBodies.Insert(body);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when it is taken away
	protected bool MoveBody(GZ_BirdBody body, float dt)
	{
		if (!body.m_Entity)
			return false;

		body.m_fAge += dt;
		if (body.m_fLies > LIE_TIME)
		{
			// not while somebody looks at it from close by
			if (body.m_fLies > LIE_TIME * 3 || vector.DistanceSq(body.m_vPos, m_vCamera) > 1600)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(body.m_Entity);
				return false;
			}
		}
		if (body.m_fLies >= 0)
			body.m_fLies += dt;
		if (body.m_fLies > 4)
			return true;

		if (body.m_fLies < 0)
		{
			// the air brakes a small bird more than a big one
			float fastest = 11 * Math.Sqrt(Math.Max(body.m_fSize, 0.3));
			float speed = body.m_vVel.Length();
			body.m_vVel = body.m_vVel - body.m_vVel * Math.Min(speed * 9.81 / (fastest * fastest) * dt, 1) - vector.Up * (9.81 * dt);
			vector next = body.m_vPos + body.m_vVel * dt;
			m_Trace.Exclude = null;
			m_Trace.Start = body.m_vPos;
			m_Trace.End = next;
			m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
			m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
			float part = GetWorld().TraceMove(m_Trace, null);
			if (part < 1)
			{
				next = body.m_vPos + (next - body.m_vPos) * part;
				if (m_Trace.TraceNorm[1] > 0.45)
				{
					Lies(body, m_Trace.TraceNorm);
				}
				else
				{
					// drops down along the wall
					next = next + m_Trace.TraceNorm * 0.03;
					body.m_vVel = m_Trace.TraceNorm * 0.6 - vector.Up * Math.AbsFloat(body.m_vVel[1]) * 0.5;
				}
			}
			body.m_vPos = next;
			if (body.m_fAge > 30 && body.m_fLies < 0)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(body.m_Entity);
				return false;
			}
			float turn = body.m_fSpin * dt;
			float c = Math.Cos(turn);
			float s = Math.Sin(turn);
			body.m_vAhead = Vector(body.m_vAhead[0] * c - body.m_vAhead[2] * s, body.m_vAhead[1] * (1 - Math.Min(dt * 4, 1)), body.m_vAhead[0] * s + body.m_vAhead[2] * c);
		}

		vector mat[4];
		vector ahead = body.m_vAhead - body.m_vUp * vector.Dot(body.m_vAhead, body.m_vUp);
		if (ahead.LengthSq() < 0.01)
			ahead = "0 0 1";
		ahead.Normalize();
		Math3D.DirectionAndUpMatrix(ahead, body.m_vUp, mat);
		mat[0] = mat[0] * body.m_fSize;
		mat[1] = mat[1] * body.m_fSize;
		mat[2] = mat[2] * body.m_fSize;
		mat[3] = body.m_vPos;
		body.m_Entity.SetWorldTransform(mat);
		body.m_Anim.UpdateController(body.m_Entity, dt);
		body.m_Entity.Update();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Lies(GZ_BirdBody body, vector normal)
	{
		body.m_fLies = 0;
		body.m_vUp = normal;
		body.m_vVel = vector.Zero;
		body.m_Anim.SetIntVariable(body.m_iVarMove, 0);
		Drip(body.m_vPos + normal * 0.1, normal * -2, body.m_fStain, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Tears a bird apart. The wings break at the joints of the hand, a whole one is rare and big birds never lose one: a wing of two metres that sails
	//! through the air looks like a toy. Tail and head fly off in one piece
	//! \param way  m/s, where they fly to
	static void Tear(VObject model, vector pos, vector ahead, vector way, float size)
	{
		if (!model || System.IsConsoleApp())
			return;
		GZ_BirdHits all = Get();
		if (!all || vector.DistanceSq(pos, all.m_vCamera) > STAIN_RANGE * STAIN_RANGE)
			return;

		float span = 0.3 * size;
		GZ_BirdFold wings = GZ_BirdFolds.Get(model.GetResourceName());
		if (wings)
			span = wings.m_fSpan * size;
		foreach (int side, string arm : {"L_arm", "R_arm"})
		{
			string wrist = "L_wrist";
			if (side == 1)
				wrist = "R_wrist";
			string tip = wrist + "_5a";
			float chance = Math.RandomFloat01();
			if (span < BIG_WING && chance < WHOLE_WING)
			{
				all.TearOff(model, arm, string.Empty, side, pos, ahead, way, size);
				continue;
			}
			if (chance < 0.8)
				all.TearOff(model, arm, wrist, side, pos, ahead, way, size);
			if (span < BIG_WING || Math.RandomFloat01() < 0.3)
			{
				if (Math.RandomFloat01() < 0.7)
					all.TearOff(model, wrist, string.Empty, side, pos, ahead, way, size);
				continue;
			}
			if (Math.RandomFloat01() < 0.75)
				all.TearOff(model, wrist, tip, side, pos, ahead, way, size);
			if (Math.RandomFloat01() < 0.75)
				all.TearOff(model, tip, string.Empty, side, pos, ahead, way, size);
		}
		if (Math.RandomFloat01() < 0.7)
			all.TearOff(model, "Tail_1", string.Empty, 2, pos, ahead, way, size);
		if (Math.RandomFloat01() < 0.88)
			all.TearOff(model, "Head", string.Empty, 3, pos, ahead, way, size);
	}

	//------------------------------------------------------------------------------------------------
	//! One piece of a bird: the flying model with all other bones shrunk to nothing
	//! \param bone  with all that hangs on it
	//! \param cut   up to this one, empty = to the end
	//! \param kind  0 = left wing, 1 = right wing, 2 = tail, 3 = head
	protected void TearOff(VObject model, string bone, string cut, int kind, vector pos, vector ahead, vector way, float size)
	{
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = pos;
		IEntity piece = GetGame().SpawnEntity(GenericEntity, GetGame().GetWorld(), params);
		if (!piece)
			return;
		piece.SetObject(model, "");
		Animation anim = piece.GetAnimation();
		int root = -1;
		int part = -1;
		if (anim)
		{
			root = anim.GetBoneIndex("Pelvis");
			part = anim.GetBoneIndex(bone);
		}
		vector middle[4];
		if (root == -1 || part == -1 || !anim.GetBoneMatrix(root, middle))
		{
			SCR_EntityHelper.DeleteEntityAndChildren(piece);
			return;
		}
		ScaleBone(piece, anim, root, 0.001);
		ScaleBone(piece, anim, part, 1000);
		if (kind < 2)
		{
			// broken, no wing hangs like the other
			string side = bone.Substring(0, 2);
			foreach (string joint : {"elb", "wrist", "wrist_5a", "wrist_3a"})
			{
				int at = anim.GetBoneIndex(side + joint);
				if (at == -1 || at == part)
					continue;
				vector bent[4];
				Math3D.AnglesToMatrix(Vector(Math.RandomFloat(-26, 26), 0, Math.RandomFloat(-22, 22)), bent);
				bent[3] = vector.Zero;
				anim.SetBoneMatrix(piece, at, bent);
			}
		}
		if (!cut.IsEmpty() && anim.GetBoneIndex(cut) != -1)
			ScaleBone(piece, anim, anim.GetBoneIndex(cut), 0.001);

		GZ_BirdBit bit = new GZ_BirdBit();
		bit.m_Entity = piece;
		bit.m_vPos = pos;
		bit.m_vMiddle = middle[3];
		bit.m_fSize = size;
		bit.m_vAhead = ahead;
		bit.m_vUp = vector.Up;
		vector aside = vector.Up * ahead;
		if (kind == 0)
			bit.m_vVel = aside * Math.RandomFloat(-2.8, -1);
		else if (kind == 1)
			bit.m_vVel = aside * Math.RandomFloat(1, 2.8);
		else if (kind == 2)
			bit.m_vVel = ahead * -1.8;
		else
			bit.m_vVel = ahead * 1.8;
		bit.m_vVel = bit.m_vVel + way * Math.RandomFloat(0.35, 0.75) + Vector(Math.RandomFloat(-1.3, 1.3), Math.RandomFloat(1, 3.4), Math.RandomFloat(-1.3, 1.3));
		bit.m_fDrag = 2.4;
		if (kind == 3)
			bit.m_fDrag = 0.3;
		else if (!cut.IsEmpty())
			bit.m_fDrag = 1.2;		// the arm is the heavy part
		bit.m_vAxis = Vector(Math.RandomFloat(-1, 1), Math.RandomFloat(-1, 1), Math.RandomFloat(-1, 1));
		if (bit.m_vAxis.LengthSq() < 0.05)
			bit.m_vAxis = "1 0 0";
		bit.m_vAxis.Normalize();
		bit.m_fSpin = Math.RandomFloat(6, 15) / Math.Max(Math.Sqrt(size), 0.7);
		bit.m_fStain = Math.Clamp(0.22 * size, 0.08, 0.4);
		if (m_aBits.Count() >= MAX_BITS)
		{
			if (m_aBits[0].m_Entity)
				SCR_EntityHelper.DeleteEntityAndChildren(m_aBits[0].m_Entity);
			m_aBits.RemoveOrdered(0);
		}
		m_aBits.Insert(bit);
		PlaceBit(bit);
	}

	//------------------------------------------------------------------------------------------------
	protected static void ScaleBone(IEntity entity, Animation anim, int bone, float size)
	{
		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[0] = mat[0] * size;
		mat[1] = mat[1] * size;
		mat[2] = mat[2] * size;
		anim.SetBoneMatrix(entity, bone, mat);
	}

	//------------------------------------------------------------------------------------------------
	protected void PlaceBit(GZ_BirdBit bit)
	{
		vector mat[4];
		Math3D.DirectionAndUpMatrix(bit.m_vAhead, bit.m_vUp, mat);
		mat[0] = mat[0] * bit.m_fSize;
		mat[1] = mat[1] * bit.m_fSize;
		mat[2] = mat[2] * bit.m_fSize;
		mat[3] = bit.m_vPos - bit.m_vMiddle.Multiply3(mat);
		bit.m_Entity.SetWorldTransform(mat);
		bit.m_Entity.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when it is taken away
	protected bool MoveBit(GZ_BirdBit bit, float dt)
	{
		if (!bit.m_Entity)
			return false;
		bit.m_fAge += dt;
		if (bit.m_fAge > BIT_TIME)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(bit.m_Entity);
			return false;
		}
		if (bit.m_bLies)
			return true;

		bit.m_vVel = bit.m_vVel * (1 - Math.Min(dt * bit.m_fDrag, 1)) - vector.Up * (9.81 * dt);
		vector next = bit.m_vPos + bit.m_vVel * dt;
		m_Trace.Exclude = bit.m_Entity;
		m_Trace.Start = bit.m_vPos;
		m_Trace.End = next - vector.Up * 0.02;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		m_Trace.TraceEnt = null;
		float part = GetWorld().TraceMove(m_Trace, null);
		float turn = bit.m_fSpin * dt * Math.RAD2DEG;
		bit.m_vAhead = GZ_BirdPose.Spun(bit.m_vAhead, bit.m_vAxis, turn);
		bit.m_vUp = GZ_BirdPose.Spun(bit.m_vUp, bit.m_vAxis, turn);
		if (part < 1)
		{
			vector normal = m_Trace.TraceNorm;
			next = vector.Lerp(m_Trace.Start, m_Trace.End, part) + normal * 0.012;
			if (normal[1] < 0.5)
			{
				// slides down a wall
				bit.m_vVel = normal * 0.5;
			}
			else
			{
				bit.m_bLies = true;
				bit.m_fAge = 0;
				if (vector.Dot(bit.m_vUp, normal) < 0)
					bit.m_vUp = -normal;
				else
					bit.m_vUp = normal;
				bit.m_vAhead = bit.m_vAhead - normal * vector.Dot(bit.m_vAhead, normal);
				if (bit.m_vAhead.LengthSq() < 0.01)
					bit.m_vAhead = Vector(normal[1], -normal[0], 0.1);
				bit.m_vAhead.Normalize();
				Drip(next + normal * 0.1, normal * -2, bit.m_fStain, false);
			}
		}
		bit.m_vPos = next;
		PlaceBit(bit);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Blood where a bird is shot dead. The effect is made for a body of 0.2 m
	//! \param way  where the most of it flies to
	static void Blood(vector pos, vector way, float body)
	{
		ParticleEffectEntity made = Feathers(BLOOD, pos, way);
		if (!made || !made.GetParticles())
			return;

		float k = Math.Clamp(body / 0.2, 0.5, 3);
		made.GetParticles().MultParam(-1, EmitterParam.SIZE, k);
	}

	//------------------------------------------------------------------------------------------------
	//! Blood that flies off and stains what it hits: the game's own stains
	//! \param way  where the thing that hit the bird was going
	//! \param body  m, length of the bird
	//! \param count  how many small stains, next to the big one behind it
	//! \param force  m/s
	static void Splatter(vector pos, vector way, float body, int count, float force)
	{
		if (System.IsConsoleApp())
			return;
		GZ_BirdHits all = Get();
		if (!all || vector.DistanceSq(pos, all.m_vCamera) > STAIN_RANGE * STAIN_RANGE)
			return;

		if (!s_aLoaded)
		{
			s_aLoaded = {};
			foreach (ResourceName splash : SPLASHES)
			{
				s_aLoaded.Insert(Resource.Load(splash));
			}
			s_aLoaded.Insert(Resource.Load(SPOT));
			all.Prepare(pos);
		}

		if (way.LengthSq() > 0.01)
			way.Normalize();
		else
			way = vector.Zero;
		all.Drip(pos, way * (force * 2), Math.Clamp(body * 1.6, 0.2, 1.1), true);
		for (int i = 0; i < count; i++)
		{
			vector apart = Vector(Math.RandomFloat(-1, 1), Math.RandomFloat(-0.8, 0.7), Math.RandomFloat(-1, 1));
			all.Drip(pos, (way * 0.6 + apart) * (force * Math.RandomFloat(0.4, 1)), Math.Clamp(body * Math.RandomFloat(0.3, 0.9), 0.07, 0.5), false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Drip(vector pos, vector vel, float size, bool splash)
	{
		if (m_aBlood.Count() >= MAX_BLOOD || System.IsConsoleApp())
			return;
		GZ_BirdBlood blood = new GZ_BirdBlood();
		blood.m_vPos = pos;
		blood.m_vVel = vel;
		blood.m_fSize = size;
		blood.m_bSplash = splash;
		m_aBlood.Insert(blood);
	}

	//------------------------------------------------------------------------------------------------
	//! People do not stop it: stains on them would not go along with their limbs
	protected bool TakesBlood(IEntity e, vector start = "0 0 0", vector dir = "0 0 0")
	{
		return e && !ChimeraCharacter.Cast(e.GetRootParent());
	}

	//------------------------------------------------------------------------------------------------
	//! A stain is a dark square until its picture has been loaded. Invisible ones of full size fetch it, the first real stains wait for that long
	protected void Prepare(vector pos)
	{
		World world = GetWorld();
		m_fStainsFrom = world.GetWorldTime() + 200;
		m_Trace.Exclude = null;
		m_Trace.Start = pos;
		m_Trace.End = pos - vector.Up * 100;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		m_Trace.TraceEnt = null;
		float part = world.TraceMove(m_Trace, TakesBlood);
		if (part >= 1 || !m_Trace.TraceEnt)
			return;

		vector at = vector.Lerp(m_Trace.Start, m_Trace.End, part);
		vector normal = m_Trace.TraceNorm;
		array<ResourceName> all = {SPOT};
		all.InsertAll(SPLASHES);
		foreach (ResourceName material : all)
			world.CreateDecal(m_Trace.TraceEnt, at + normal * 0.05, -normal, 0, 0.4, 0, 1.2, 1, material, 3, 0x00FFFFFF);
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when it has come down
	protected bool MoveBlood(GZ_BirdBlood blood, float dt)
	{
		blood.m_fAge += dt;
		if (blood.m_fAge > 5)
			return false;

		blood.m_vVel = blood.m_vVel * (1 - Math.Min(dt * 0.5, 1)) - vector.Up * (9.81 * dt);
		vector next = blood.m_vPos + blood.m_vVel * dt;
		m_Trace.Exclude = null;
		m_Trace.Start = blood.m_vPos;
		m_Trace.End = next;
		m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		m_Trace.TraceEnt = null;
		float part = GetWorld().TraceMove(m_Trace, TakesBlood);
		if (part >= 1)
		{
			blood.m_vPos = next;
			return true;
		}

		World world = GetWorld();
		if (world.GetWorldTime() < m_fStainsFrom)
		{
			blood.m_vVel = vector.Up * -0.5;
			return true;
		}
		vector at = vector.Lerp(blood.m_vPos, next, part);
		if (!m_Trace.TraceEnt || !world || ChimeraWorldUtils.TryGetWaterSurfaceSimple(world, at))
			return false;
		if (m_aStains.Count() >= MAX_STAINS)
		{
			if (m_aStains[0])
				world.RemoveDecal(m_aStains[0]);
			m_aStains.RemoveOrdered(0);
			m_aStainAges.RemoveOrdered(0);
		}
		ResourceName material = SPOT;
		if (blood.m_bSplash)
			material = SPLASHES.GetRandomElement();
		vector normal = m_Trace.TraceNorm;
		Decal stain = world.CreateDecal(m_Trace.TraceEnt, at + normal * 0.05, -normal, 0, 0.1 + blood.m_fSize * 0.3, Math.RandomFloat(0, Math.PI2), blood.m_fSize, 1, material, STAIN_TIME, -1);
		if (stain)
		{
			m_aStains.Insert(stain);
			m_aStainAges.Insert(0);
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Whether one more torn bird gets its cloud of feathers. In a crowd nobody misses it, blood and torn off pieces are there anyway
	static bool HasFeathers()
	{
		GZ_BirdHits all = Get();
		if (!all)
			return true;
		float now = all.GetWorld().GetWorldTime();
		while (!all.m_aBursts.IsEmpty() && now - all.m_aBursts[0] > BURST_TIME)
			all.m_aBursts.RemoveOrdered(0);
		if (all.m_aBursts.Count() >= MAX_BURSTS)
			return false;
		all.m_aBursts.Insert(now);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Feathers at a place. up: where most of them fly to
	static ParticleEffectEntity Feathers(ResourceName effect, vector pos, vector up, IEntity follow = null)
	{
		if (effect.IsEmpty() || !GetGame() || !GetGame().GetWorld())
			return null;

		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.TargetWorld = GetGame().GetWorld();
		params.TransformMode = ETransformMode.WORLD;
		params.UseFrameEvent = true;
		up.Normalize();
		vector side = Vector(up[1], -up[0], 0);
		if (side.LengthSq() < 0.05)
			side = "1 0 0";
		side.Normalize();
		Math3D.DirectionAndUpMatrix(side * up, up, params.Transform);
		params.Transform[3] = pos;
		ParticleEffectEntity made = ParticleEffectEntity.SpawnParticleEffect(effect, params);
		// lies around for up to 45 s, and every trace near it would test it
		if (made)
			made.ClearFlags(EntityFlags.TRACEABLE, true);

		// FollowParent of the engine shows nothing here (tried 2026-12-29), so it is moved by hand
		GZ_BirdHits all = Get();
		if (!made || !follow || !all)
			return made;
		all.m_aTrails.Insert(made);
		all.m_aTrailBirds.Insert(follow);
		return made;
	}
}

//! All vehicles on this machine
modded class Vehicle
{
	//------------------------------------------------------------------------------------------------
	void Vehicle(IEntitySource src, IEntity parent)
	{
		if (GZ_BirdHits.s_aVehicles && GZ_BirdPlay.In(this))
			GZ_BirdHits.s_aVehicles.Insert(this);
	}
}
