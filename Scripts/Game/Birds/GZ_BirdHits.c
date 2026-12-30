//! How hard a bird is hit
enum GZ_EBirdHit
{
	BUMP,	//!< a graze or a push: it panics and loses feathers on its way
	KILL,	//!< dead in one piece: it falls and stays lying
	BURST	//!< nothing left but feathers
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
}

class GZ_BirdHitsClass : GenericEntityClass
{
}

//! What hits birds: projectiles, explosions, vehicles and rotors. The birds have no bodies in the game's physics, they exist on every player's machine alone.
//! So each machine compares the paths of projectiles and vehicles with its own birds.
//! Vehicles: every machine for itself, from what is to be seen there. Projectiles of players: the machine of the shooter decides and tells the others.
class GZ_BirdHits : GenericEntity
{
	static const float RANGE = 600;				//!< m from the camera, further away nothing is looked at
	static const float HEAVY_SPEED = 8.34;		//!< m/s = 30 km/h: a faster vehicle tears a bird up
	static const float SLOWEST = 1;				//!< m/s, slower vehicles do nothing
	static const float HEAVY_ENERGY = 10000;	//!< J: 12.7 mm and more tears up every bird, wherever it hits
	static const int MAX_SHOTS = 60;
	static const int MAX_BODIES = 12;
	protected static const ResourceName BLOOD = "{6B2F714AEBE494CF}Particles/Animals/Feathers/GZ_Blood_Hit.ptc";
	static const float LIE_TIME = 240;			//!< s a dead bird lies there at least

	static ref array<Vehicle> s_aVehicles = {};	//!< all on this machine
	static bool s_bLog;

	protected static GZ_BirdHits s_Instance;

	protected ref array<ref GZ_BirdShot> m_aShots = {};
	protected ref array<ref GZ_BirdVehicle> m_aMoving = {};
	protected ref array<ref GZ_BirdBody> m_aBodies = {};
	protected ref array<ParticleEffectEntity> m_aTrails = {};	// effects that go along with a bird
	protected ref array<IEntity> m_aTrailBirds = {};
	protected ref TraceParam m_Trace = new TraceParam();
	protected ref array<IEntity> m_aExclude = {};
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
			foreach (ParticleEffectEntity trail : m_aTrails)
			{
				if (trail)
					trail.StopEmission();
			}
		}
		m_aBodies.Clear();
		m_aTrails.Clear();
		m_aTrailBirds.Clear();
		m_aShots.Clear();
		m_aMoving.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! The entity that does it, or null where there are no birds. The flocks call this when they appear
	static GZ_BirdHits Get()
	{
		if (System.IsConsoleApp() || !GZ_BirdPlay.In(null))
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
	//! A weapon was fired or a grenade thrown
	//! \param shooter  the weapon or the person: it does not stop its own bullet
	static void Track(IEntity projectile, IEntity shooter)
	{
		if (!projectile || !GZ_BirdFlock.AnyShown())
			return;

		GZ_BirdHits all = Get();
		if (!all || all.m_aShots.Count() >= MAX_SHOTS || vector.DistanceSq(projectile.GetOrigin(), all.m_vCamera) > RANGE * RANGE * 4)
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

		// only the shooter's machine decides about the shots of a player
		int player = ShooterOf(shot.m_Shooter);
		int local = SCR_PlayerController.GetLocalPlayerId();
		if (player > 0 && local > 0 && player != local)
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

		vector camera[4];
		GetWorld().GetCurrentCamera(camera);
		m_vCamera = camera[3];

		for (int i = m_aBodies.Count() - 1; i >= 0; i--)
		{
			if (!MoveBody(m_aBodies[i], timeSlice))
				m_aBodies.Remove(i);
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
			if (m_aBodies.IsEmpty() && m_aTrails.IsEmpty())
				ClearEventMask(EntityEvent.FRAME);
			return;
		}

		for (int k = m_aShots.Count() - 1; k >= 0; k--)
		{
			if (!MoveShot(m_aShots[k], timeSlice))
				m_aShots.Remove(k);
		}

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
			m_Trace.ExcludeArray = null;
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
				GZ_BirdFlock.TestShot(from, bend, 0.5 * shot.m_fMass * speed * speed, shot.m_bOurs);
			speed = shot.m_vVel.Length();
			if (alive && bent)
				GZ_BirdFlock.TestShot(bend, to, 0.5 * shot.m_fMass * speed * speed, shot.m_bOurs);
			else if (alive)
				GZ_BirdFlock.TestShot(from, to, 0.5 * shot.m_fMass * speed * speed, shot.m_bOurs);
		}

		if (!alive && shot.m_fBlast > 0)
		{
			GZ_BirdFlock.TestBlast(to, shot.m_fBlast);
			if (shot.m_bOurs)
				Tell(to, vector.Zero, -1, shot.m_fBlast);
		}
		return alive && shot.m_fAge < 60 && vector.DistanceSq(to, m_vCamera) < RANGE * RANGE * 9;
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
			if (!m_aMoving[i].m_Entity || vector.DistanceSq(m_aMoving[i].m_Entity.GetOrigin(), m_vCamera) > RANGE * RANGE)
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
			if (vector.DistanceSq(vehicle.GetOrigin(), m_vCamera) > RANGE * RANGE)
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
			m_aExclude.Clear();
			m_Trace.Start = body.m_vPos;
			m_Trace.End = next;
			m_Trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
			m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
			m_Trace.ExcludeArray = m_aExclude;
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

		// FollowParent of the engine shows nothing here (tried 2026-12-29), so it is moved by hand
		GZ_BirdHits all = Get();
		if (!made || !follow || !all)
			return made;
		all.m_aTrails.Insert(made);
		all.m_aTrailBirds.Insert(follow);
		return made;
	}

	//------------------------------------------------------------------------------------------------
	//! This player has hit something: the server passes it on
	//! \param home  place of the flock
	//! \param hit  GZ_EBirdHit, or -1 for an explosion at place
	static void Tell(vector place, vector home, int hit, float radius)
	{
		SCR_PlayerController me = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (me)
			me.GZ_TellBirdHit(place, home, hit, radius);
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody else has hit something
	static void Hear(vector place, vector home, int hit, float radius)
	{
		if (System.IsConsoleApp())
			return;
		if (hit < 0)
			GZ_BirdFlock.TestBlast(place, Math.Clamp(radius, 0, 25));
		else
			GZ_BirdFlock.HearHit(place, home, hit);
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

//! Birds hit by a player, from his machine to the server and from there to all the others near it
modded class SCR_PlayerController
{
	protected static const float GZ_BIRD_NEWS = 700;	// m, players further away see nothing of it
	protected static const int GZ_BIRD_MOST = 20;		// per second and player, more is not passed on
	protected int m_iGZ_BirdSecond;
	protected int m_iGZ_BirdHits;

	//------------------------------------------------------------------------------------------------
	void GZ_TellBirdHit(vector place, vector home, int hit, float radius)
	{
		if (!Replication.IsRunning())
			return;
		if (Replication.IsServer())
			GZ_RpcAskBirdHit(place, home, hit, radius);
		else
			Rpc(GZ_RpcAskBirdHit, place, home, hit, radius);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void GZ_RpcAskBirdHit(vector place, vector home, int hit, float radius)
	{
		int second = System.GetTickCount() / 1000;
		if (second != m_iGZ_BirdSecond)
		{
			m_iGZ_BirdSecond = second;
			m_iGZ_BirdHits = 0;
		}
		m_iGZ_BirdHits++;
		if (m_iGZ_BirdHits > GZ_BIRD_MOST)
			return;

		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int player : players)
		{
			SCR_PlayerController other = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(player));
			if (!other || other == this)
				continue;

			IEntity body = other.GetControlledEntity();
			if (body && vector.DistanceSqXZ(body.GetOrigin(), place) > GZ_BIRD_NEWS * GZ_BIRD_NEWS)
				continue;

			if (other == GetGame().GetPlayerController())
				GZ_BirdHits.Hear(place, home, hit, radius);
			else
				other.GZ_SendBirdHit(place, home, hit, radius);
		}
	}

	//------------------------------------------------------------------------------------------------
	void GZ_SendBirdHit(vector place, vector home, int hit, float radius)
	{
		Rpc(GZ_RpcDoBirdHit, place, home, hit, radius);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GZ_RpcDoBirdHit(vector place, vector home, int hit, float radius)
	{
		GZ_BirdHits.Hear(place, home, hit, radius);
	}
}
