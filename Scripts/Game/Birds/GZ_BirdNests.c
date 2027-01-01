//! How nests are placed in the world for a bird species
enum GZ_ENestMode
{
	WALL_EAVE,		//!< wall right below a roof (swallow, tree sparrow, roller; falls back to steep earth/cliff banks)
	LEDGE,			//!< horizontal building ledge, roof corner or balcony (pigeon, dove)
	TREE_POLE,		//!< tree crown forks and power pole cross-arms (crow, magpie; falls back to high ledges)
	CLIFF,			//!< steep rock/cliff ledges, castle/ruin crags (eagle, vulture, bearded vulture, chough, kestrel)
	GROUND			//!< concealed ground scrape on stony slopes near rocks (chukar)
}

//! A place for a bird's nest
class GZ_NestSpot
{
	vector m_vPos;		//!< world position of the nest origin
	vector m_vOut;		//!< outward facing / approach direction, level
	vector m_vUp = vector.Up;	//!< surface normal for horizontal/ground nests
	bool m_bCorner;		//!< a second wall stands right beside it
	bool m_bWall;		//!< true = wall-mounted (origin on wall, Z out); false = rests horizontally on support
	vector m_vFree;		//!< along the wall, away from the corner; zero without one
	bool m_bBusy;		//!< a bird is currently at/in this nest
	float m_fScore;
	string m_sRoof;		//!< model of the roof/support, for the log
	bool m_bInterior;	//!< inside a barn, reached through its opening
	vector m_vDoor;		//!< middle of that opening, on the wall plane
	vector m_vDoorIn;	//!< from the opening into the barn, level
}

//! A barn whose inside the birds reach through its opening
class GZ_BirdBarn
{
	vector m_vLow;		//!< world-space box
	vector m_vHigh;
	vector m_vDoor;		//!< middle of the opening, on the wall plane
	vector m_vIn;		//!< from the opening into the barn, level
}

//! Finds places for bird nests around a flock's home: under eaves, on ledges, in trees/poles, on cliffs, or on the ground.
//! Each support's position is the seed, so all players see the same nests without any network traffic.
class GZ_BirdNests
{
	static const float REACH = 2.5;			//!< metres above the ground or floor from which an elevated nest is safe
	static const float WIDTH = 0.18;		//!< of a swallow nest
	static const float DEPTH = 0.1;			//!< of a swallow nest, away from the wall
	static const float HEIGHT = 0.11;		//!< of a swallow nest
	static const float APART = 1.2;			//!< default metres between two nests
	static const int TRIES = 260;			//!< for each building (WALL_EAVE)
	static const int TRIES_OTHER = 40;		//!< per support entity for LEDGE / TREE_POLE / CLIFF
	static const int TRIES_TERRAIN = 140;	//!< terrain samples for CLIFF / BANK / GROUND
	static const int TRIES_PER_FRAME = 6;	//!< a try is 1 to 12 traces

	protected static const ref array<string> NO_HOUSES = {"Tunnel", "Karez", "CoalMine", "Wall", "_Sup"};
	//! only ruins fall back to the wall walk for their way in: they have no door panels and no curated markers
	protected static const ref array<string> RUIN_NAMES = {"Ruin", "ruin"};
	//! ruins have no door panels and no curated markers: their gaps are found by the wall walk alone
	//! models whose collision has edges where nothing is to be seen: a nest below them would hang on the bare wall or in the air. Found by looking at one place per model on the whole map
	protected static const ref array<string> FALSE_ROOFS = {"Terrace_K_1_", "House_K_1_", "House_C_3_", "House_C_11_", "House_C_12_EP1", "House_L_3_", "House_L_7_",
		"TerraceHouse_Base_", "TerraceHouse_Lane", "A_Mosque_small_1_EP2", "Shed_02_", "Shed_03", "PortableCabin"};
	protected static const ref array<string> TREE_NAMES = {"Tree", "Poplar", "Willow", "Pine", "Birch", "Oak", "Olive", "Elm", "Walnut", "Almond", "Acacia", "Ficus", "Cypress", "Spruce", "t_"};
	protected static const ref array<string> CLIFF_NAMES = {"Cliff", "Rock", "Boulder", "Stone", "Castle", "Citadel", "Tower", "Ruin", "Fort", "Crag"};
	protected static const ref array<string> ROCK_NAMES = {"Rock", "Boulder", "Stone", "Cliff", "Debris"};
	protected static const ref array<float> LEDGE_OFFSETS = {-0.11, 0.11};
	protected static const ref array<float> WALL_SHIFTS = {-0.4, 0.0, 0.4};
	protected static ref array<IEntity> s_aAll = {};	// nests of all flocks, so that two flocks do not use one place

	//------------------------------------------------------------------------------------------------
	//! Empties the static registry without touching freed entities (world teardown / Workbench Play stop)
	static void ForgetWorld()
	{
		if (s_aAll)
			s_aAll.Clear();
	}

	protected ref array<IEntity> m_aBuildings = {};
	protected ref array<IEntity> m_aFallbacks = {};		// secondary supports (e.g. buildings for CLIFF/TREE_POLE fallback, rocks for GROUND)
	protected ref array<GZ_BirdPole> m_aPoles = {};
	protected ref array<IEntity> m_aNests = {};
	protected ref array<ref GZ_NestSpot> m_aFound = {};
	protected ref array<ref GZ_NestSpot> m_aSpots = {};	// of the nests
	protected ref array<ref GZ_BirdBarn> m_aBarns = {};	// barns whose inside is in use
	protected ref array<ResourceName> m_aModels = {};
	protected ref RandomGenerator m_Rnd = new RandomGenerator();
	protected ref TraceParam m_Trace = new TraceParam();
	protected ref TraceSphere m_BallTrace = new TraceSphere();	// ways that must fit the wings
	protected GZ_ENestMode m_eMode = GZ_ENestMode.WALL_EAVE;
	protected float m_fApart = APART;
	protected float m_fRadius = 70;
	protected int m_iBuilding = -1;
	protected int m_iFallback = 0;
	protected int m_iPole = 0;
	protected int m_iTerrainTry = 0;
	protected int m_iTry;
	protected int m_iMost;
	protected int m_iPerBuilding;
	protected bool m_bLog;
	protected vector m_vHome;
	protected vector m_vDoor;		// the opening of the building being searched
	protected vector m_vDoorIn;		// from that opening into the barn
	protected bool m_bBarn;			// the inside of the building being searched is in use too
	protected int m_iDoorTraces;		// budget, so the opening search cannot make one frame expensive
	protected ref array<IEntity> m_aMarkerNests = {};	//!< nest-spot markers found at the building being searched
	protected IEntity m_MarkerOpening;						//!< that building's nearest always-open wall marker
	protected IEntity m_DoorPanel;							//!< that building's nearest door panel
	protected float m_fOpeningDist;							//!< distance of that marker from the building's centre
	protected float m_fDoorDist;								//!< distance of that panel from the building's centre
	protected vector m_vScanCentre;						//!< the building's centre, to measure those distances from


	//------------------------------------------------------------------------------------------------
	void ~GZ_BirdNests()
	{
		Clear(true);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] most nests altogether
	void Start(BaseWorld world, vector home, float radius, notnull array<ResourceName> models, int most, int perBuilding, bool log, GZ_ENestMode mode = GZ_ENestMode.WALL_EAVE, float minApart = 1.2)
	{
		Clear();
		m_aModels.Copy(models);
		m_iMost = most;
		m_iPerBuilding = perBuilding;
		m_bLog = log;
		m_vHome = home;
		m_fRadius = radius;
		m_eMode = mode;
		m_fApart = Math.Max(minApart, 0.5);
		m_iBuilding = 0;
		m_iFallback = 0;
		m_iPole = 0;
		m_iTerrainTry = 0;
		m_iTry = 0;

		if (m_eMode == GZ_ENestMode.WALL_EAVE || m_eMode == GZ_ENestMode.LEDGE)
		{
			world.QueryEntitiesBySphere(home, radius, AddBuilding, null, EQueryEntitiesFlags.STATIC);
		}
		else if (m_eMode == GZ_ENestMode.TREE_POLE)
		{
			world.QueryEntitiesBySphere(home, radius, AddTreeOrHouse, null, EQueryEntitiesFlags.STATIC);
			array<GZ_BirdWire> dummyWires = {};
			GZ_BirdWires.FindNear(home, radius, dummyWires, m_aPoles);
		}
		else if (m_eMode == GZ_ENestMode.CLIFF)
		{
			world.QueryEntitiesBySphere(home, radius, AddCliffOrHouse, null, EQueryEntitiesFlags.STATIC);
		}
		else if (m_eMode == GZ_ENestMode.GROUND)
		{
			world.QueryEntitiesBySphere(home, radius, AddRock, null, EQueryEntitiesFlags.STATIC);
		}

		if (m_bLog)
			Print(string.Format("[GZ_BirdNests] mode %1: %2 primary, %3 fallback, %4 poles in reach", m_eMode, m_aBuildings.Count(), m_aFallbacks.Count(), m_aPoles.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	void Clear(bool deleteEntities = true)
	{
		foreach (IEntity nest : m_aNests)
		{
			if (!nest)
				continue;

			if (s_aAll)
				s_aAll.RemoveItem(nest);
			if (deleteEntities)
				SCR_EntityHelper.DeleteEntityAndChildren(nest);
		}
		// Compact any null entries left by engine world teardown
		if (s_aAll)
		{
			for (int i = s_aAll.Count() - 1; i >= 0; i--)
			{
				if (!s_aAll[i])
					s_aAll.Remove(i);
			}
		}
		m_aNests.Clear();
		m_aBuildings.Clear();
		m_aFallbacks.Clear();
		m_aPoles.Clear();
		m_aFound.Clear();
		m_aSpots.Clear();
		m_aBarns.Clear();
		m_iBuilding = -1;
		m_iFallback = 0;
		m_iPole = 0;
		m_iTerrainTry = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Releases temporary search candidate lists once all nest sites are built or exhausted
	protected void FinishSearch()
	{
		m_iBuilding = -1;
		m_iTry = 0;
		m_aBuildings.Clear();
		m_aFallbacks.Clear();
		m_aPoles.Clear();
		m_aFound.Clear();
	}

	//------------------------------------------------------------------------------------------------
	int Count()
	{
		return m_aNests.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! True when a place lies inside a barn, with the way out through its opening
	bool DoorOut(vector pos, out vector door, out vector inward)
	{
		foreach (GZ_BirdBarn barn : m_aBarns)
		{
			if (pos[0] < barn.m_vLow[0] || pos[0] > barn.m_vHigh[0] || pos[1] < barn.m_vLow[1] || pos[1] > barn.m_vHigh[1] || pos[2] < barn.m_vLow[2] || pos[2] > barn.m_vHigh[2])
				continue;

			door = barn.m_vDoor;
			inward = barn.m_vIn;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Where birds can pass into a building: the first opening in its walls that fits the bird,
	//! on whatever side, at whatever height, and as narrow as a swallow needs it. The wide
	//! openings are walked over first with a coarse grid, and only when there is none the fine
	//! walk looks for holes the size of the bird, so a big building without any stays cheap.
	//! The door becomes the middle of the opening's height band, on the wall plane
	protected bool FindDoor(BaseWorld world, IEntity building)
	{
		m_vDoor = vector.Zero;
		m_vDoorIn = vector.Zero;

		vector lo, hi;
		building.GetBounds(lo, hi);
		if (hi[0] - lo[0] < 2.5 || hi[2] - lo[2] < 2.5 || hi[1] - lo[1] < 2.2)
			return false;

		m_iDoorTraces = 1600;
		float floor = lo[1] + 0.35;
		float top = Math.Min(hi[1] - 0.25, lo[1] + 5.5);

		// doors, gates, broken windows: the wide openings, found with few traces
		if (DoorWalk(world, building, lo, hi, floor, top, 0.75, 0.6))
			return true;
		// nothing wide: gaps as wide as the bird, at the price of a finer grid and an own budget
		m_iDoorTraces = 2400;
		return DoorWalk(world, building, lo, hi, floor, top, 0.25, 0.3);
	}

	//------------------------------------------------------------------------------------------------
	//! Walks a grid of the given width over the four walls and takes the first opening the bird
	//! fits through, from the ground up. False when the budget of traces runs dry
	protected bool DoorWalk(BaseWorld world, IEntity building, vector lo, vector hi, float floor, float top, float alongStep, float yStep)
	{
		for (int side = 0; side < 4; side++)
		{
			// the wall plane and the way in, in the building's own axes
			vector inward = Vector(1, 0, 0);
			float plane = lo[0];
			float alongMin = lo[2] + 0.3;
			float alongMax = hi[2] - 0.3;
			bool alongZ = true;
			if (side == 1)
			{
				plane = hi[0];
				inward = Vector(-1, 0, 0);
			}
			else if (side == 2)
			{
				plane = lo[2];
				inward = Vector(0, 0, 1);
				alongMin = lo[0] + 0.3;
				alongMax = hi[0] - 0.3;
				alongZ = false;
			}
			else if (side == 3)
			{
				plane = hi[2];
				inward = Vector(0, 0, -1);
				alongMin = lo[0] + 0.3;
				alongMax = hi[0] - 0.3;
				alongZ = false;
			}
			if (alongMax - alongMin < 0.3)
				continue;

			for (float y = floor; y < top; y += yStep)
			{
				for (float along = alongMin; along <= alongMax; along += alongStep)
				{
					if (m_iDoorTraces <= 0)
						return false;
					m_iDoorTraces--;
					vector at = Vector(plane, y, along);
					if (!alongZ)
						at = Vector(along, y, plane);
					if (DoorGap(world, building, inward, at, floor, top))
						return true;
				}
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! An opening at one point of the wall: the bird fits through with its wings at this height,
	//! and the band up and down measures how tall the opening is. Half a metre of clear height
	//! is plenty for a swallow; the door takes the middle of the band
	protected bool DoorGap(BaseWorld world, IEntity building, vector inward, vector at, float floor, float top)
	{
		// from outside the wall into the room, the same measure the bats of GRAD Zuhak take their rooms with
		if (!Passes(world, building.CoordToParent(at - inward * 1.6), building.CoordToParent(at + inward * 2.8)))
			return false;

		float highProbe = at[1];
		float lowProbe = at[1];
		for (float up = at[1] + 0.2; up < top + 0.2 && up < at[1] + 1.4; up += 0.2)
		{
			m_iDoorTraces--;
			if (!Passes(world, building.CoordToParent(at - inward * 1.6 + vector.Up * (up - at[1])), building.CoordToParent(at + inward * 2.8 + vector.Up * (up - at[1]))))
				break;
			highProbe = up;
		}
		for (float down = at[1] - 0.2; down > floor - 0.2 && down > at[1] - 1.4; down -= 0.2)
		{
			m_iDoorTraces--;
			if (!Passes(world, building.CoordToParent(at - inward * 1.6 + vector.Up * (down - at[1])), building.CoordToParent(at + inward * 2.8 + vector.Up * (down - at[1]))))
				break;
			lowProbe = down;
		}
		if (highProbe - lowProbe < 0.2)
			return false;

		vector door = at;
		door[1] = (highProbe + lowProbe) * 0.5;
		m_vDoor = building.CoordToParent(door);
		m_vDoorIn = building.VectorToParent(inward);
		m_vDoorIn[1] = 0;
		m_vDoorIn.Normalize();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Nothing flies where a ball the size of the wings touches: the same measure the bats
	//! of GRAD Zuhak take their rooms with. The opening must fit, not only the ray through it
	protected bool Passes(BaseWorld world, vector from, vector to)
	{
		m_BallTrace.Start = from;
		m_BallTrace.End = to;
		m_BallTrace.Radius = 0.15;
		m_BallTrace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		m_BallTrace.LayerMask = EPhysicsLayerDefs.Projectile;
		return world.TraceMove(m_BallTrace, null) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddBarn(IEntity building)
	{
		GZ_BirdBarn barn = new GZ_BirdBarn();
		vector lo, hi;
		WorldBoundsOf(building, lo, hi);
		barn.m_vLow = lo;
		barn.m_vHigh = hi;
		barn.m_vDoor = m_vDoor;
		barn.m_vIn = m_vDoorIn;
		m_aBarns.Insert(barn);
	}

	//------------------------------------------------------------------------------------------------
	//! The world-space box of an entity, however it stands
	protected void WorldBoundsOf(IEntity entity, out vector low, out vector high)
	{
		vector lo, hi;
		entity.GetBounds(lo, hi);
		vector first = entity.CoordToParent(lo);
		low = first;
		high = first;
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
	bool IsSearching()
	{
		return m_iBuilding >= 0;
	}

	//------------------------------------------------------------------------------------------------
	GZ_NestSpot GetSpot(int index)
	{
		return m_aSpots[index];
	}

	//------------------------------------------------------------------------------------------------
	protected void InsertByDistance(array<IEntity> list, IEntity entity)
	{
		float dist = vector.DistanceSq(entity.GetOrigin(), m_vHome);
		int at = 0;
		while (at < list.Count() && vector.DistanceSq(list[at].GetOrigin(), m_vHome) < dist)
		{
			at++;
		}
		list.InsertAt(entity, at);
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddBuilding(IEntity entity)
	{
		if (!IsHouse(entity))
			return true;

		InsertByDistance(m_aBuildings, entity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddTreeOrHouse(IEntity entity)
	{
		if (IsTree(entity))
			InsertByDistance(m_aBuildings, entity);
		else if (IsHouse(entity))
			InsertByDistance(m_aFallbacks, entity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddCliffOrHouse(IEntity entity)
	{
		if (IsCliffOrRuin(entity))
			InsertByDistance(m_aBuildings, entity);
		else if (IsHouse(entity))
			InsertByDistance(m_aFallbacks, entity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddRock(IEntity entity)
	{
		if (!entity)
			return true;

		string name = EntityNameOf(entity);
		if (name.IsEmpty())
			return true;

		foreach (string key : ROCK_NAMES)
		{
			if (name.Contains(key))
			{
				InsertByDistance(m_aFallbacks, entity);
				break;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static string EntityNameOf(IEntity entity)
	{
		if (!entity)
			return "";
		if (entity.GetPrefabData())
		{
			string pname = entity.GetPrefabData().GetPrefabName();
			if (!pname.IsEmpty())
				return pname;
		}
		if (entity.GetVObject())
			return entity.GetVObject().GetResourceName();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Buildings above the ground, large enough to have a roof out of reach
	static bool IsHouse(IEntity entity)
	{
		if (!Building.Cast(entity))
			return false;

		string name = EntityNameOf(entity);
		if (!name.IsEmpty())
		{
			foreach (string other : NO_HOUSES)
			{
				if (name.Contains(other))
					return false;
			}
		}

		vector low, high;
		entity.GetBounds(low, high);
		vector size = high - low;
		if (size[1] < REACH || size[0] < 2 || size[2] < 2)
			return false;

		vector top = entity.CoordToParent((low + high) * 0.5 + vector.Up * (size[1] * 0.5));
		return top[1] > entity.GetWorld().GetSurfaceY(top[0], top[2]) + REACH;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsTree(IEntity entity)
	{
		if (!entity)
			return false;

		string name = EntityNameOf(entity);
		if (name.IsEmpty())
			return false;

		bool match = false;
		foreach (string key : TREE_NAMES)
		{
			if (name.Contains(key))
			{
				match = true;
				break;
			}
		}
		if (!match)
			return false;

		vector low, high;
		entity.GetBounds(low, high);
		vector size = high - low;
		return size[1] >= 3.5 && size[0] >= 1.2 && size[2] >= 1.2;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsCliffOrRuin(IEntity entity)
	{
		if (!entity)
			return false;

		string name = EntityNameOf(entity);
		if (name.IsEmpty())
			return false;

		bool match = false;
		foreach (string key : CLIFF_NAMES)
		{
			if (name.Contains(key))
			{
				match = true;
				break;
			}
		}
		if (!match)
			return false;

		vector low, high;
		entity.GetBounds(low, high);
		vector size = high - low;
		return size[1] >= 2.5 && (size[0] >= 2.0 || size[2] >= 2.0);
	}

	//------------------------------------------------------------------------------------------------
	protected bool AboveWater(BaseWorld world, vector pos)
	{
		if (world.IsOcean() && pos[1] < world.GetOceanBaseHeight() + 0.35)
			return false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Call it every frame until it returns true: then all supports are done
	bool Work(BaseWorld world)
	{
		if (m_iBuilding < 0)
			return true;

		if (m_aNests.Count() >= m_iMost)
		{
			FinishSearch();
			return true;
		}

		if (m_eMode == GZ_ENestMode.GROUND)
			return WorkGround(world);

		// 1. Primary entity supports (buildings, trees, or cliff/rock meshes)
		if (m_iBuilding < m_aBuildings.Count())
		{
			IEntity support = m_aBuildings[m_iBuilding];
			int maxTries = TRIES;
			if (m_eMode != GZ_ENestMode.WALL_EAVE)
				maxTries = TRIES_OTHER;

			if (m_iTry == 0)
			{
				m_aFound.Clear();
				if (support)
				{
					vector at = support.GetOrigin();
					m_Rnd.SetSeed(1 + Math.AbsInt(at[0] * 31 + at[2] * 57 + at[1] * 7));
					if (m_eMode == GZ_ENestMode.WALL_EAVE && Known(world, support))
					{
						m_iTry = maxTries;
					}
					m_bBarn = false;
					if (m_eMode == GZ_ENestMode.WALL_EAVE)
					{
						// the way in, from the certain to the searched: a marker that says
						// the wall is open, else a door panel of the prefab, else the wall
						// walk, which only ruins need: their gaps have no parts
						m_vDoor = vector.Zero;
						m_vDoorIn = vector.Zero;
						ScanBuilding(world, support);
						if (m_MarkerOpening)
						{
							m_vDoor = WorldOf(m_MarkerOpening, vector.Zero);
							m_vDoorIn = WorldDirOf(m_MarkerOpening, vector.Forward);
						}
						else if (m_DoorPanel)
						{
							DoorOf(support, m_DoorPanel);
						}
						else if (m_iTry < maxTries && RuinNamed(support))
						{
							FindDoor(world, support);
						}
						if (m_vDoor.LengthSq() > 0.01)
						{
							m_bBarn = true;
							AddBarn(support);
						}
						// the nest-spot markers carry places; the search anchors the nest
						// at each and only irons out the millimetres. With markers the
						// random tries are not wanted: curated places are enough
						foreach (IEntity marker : m_aMarkerNests)
						{
							MarkerNest(world, marker);
						}
						if (m_aMarkerNests.Count() > 0)
							m_iTry = maxTries;
					}
				}
			}

			for (int i = 0; i < TRIES_PER_FRAME && support && m_iTry < maxTries; i++)
			{
				m_iTry++;
				GZ_NestSpot spot;
				if (m_eMode == GZ_ENestMode.WALL_EAVE)
				{
					if (m_bBarn && m_iTry % 2 == 0)
						spot = Try(world, support, true);
					else
						spot = Try(world, support, false);
				}
				else if (m_eMode == GZ_ENestMode.LEDGE)
					spot = TryLedge(world, support);
				else if (m_eMode == GZ_ENestMode.TREE_POLE)
					spot = TryTree(world, support);
				else if (m_eMode == GZ_ENestMode.CLIFF)
					spot = TryCliffEntity(world, support);

				if (spot && AboveWater(world, spot.m_vPos))
					m_aFound.Insert(spot);
			}
			if (support && m_iTry < maxTries)
				return false;

				Choose(world, support);
			m_iBuilding++;
			m_iTry = 0;
			return false;
		}

		// 2. Power poles for TREE_POLE mode (crows / magpies nesting on cross-arms)
		if (m_eMode == GZ_ENestMode.TREE_POLE && m_iPole < m_aPoles.Count())
		{
			GZ_BirdPole pole = m_aPoles[m_iPole];
			m_iPole++;
			if (pole)
			{
				m_Rnd.SetSeed(1 + Math.AbsInt(pole.m_vPos[0] * 41 + pole.m_vPos[2] * 73));
				GZ_NestSpot pspot = TryPoleNest(world, pole);
				if (pspot && AboveWater(world, pspot.m_vPos) && IsFree(pspot.m_vPos))
					Build(world, pspot);
			}
			return false;
		}

		// 3. Steep terrain ledges (CLIFF) or eroded clay banks (WALL_EAVE Roller fallback when no houses are near)
		if ((m_eMode == GZ_ENestMode.CLIFF || (m_eMode == GZ_ENestMode.WALL_EAVE && m_aNests.IsEmpty() && !IsSwallowModel())) && m_iTerrainTry < TRIES_TERRAIN)
		{
			if (m_iTerrainTry == 0)
				m_Rnd.SetSeed(1 + Math.AbsInt(m_vHome[0] * 19 + m_vHome[2] * 37));

			for (int i = 0; i < TRIES_PER_FRAME && m_iTerrainTry < TRIES_TERRAIN && m_aNests.Count() < m_iMost; i++)
			{
				m_iTerrainTry++;
				GZ_NestSpot tspot;
				if (m_eMode == GZ_ENestMode.CLIFF)
					tspot = TryCliffTerrain(world);
				else
					tspot = TryEarthBank(world);

				if (tspot && AboveWater(world, tspot.m_vPos) && IsFree(tspot.m_vPos))
					Build(world, tspot);
			}
			return false;
		}

		// 4. Secondary building-ledge fallback for CLIFF (e.g. Kestrel near village/tower) or TREE_POLE (sparse open ground)
		if ((m_eMode == GZ_ENestMode.CLIFF || m_eMode == GZ_ENestMode.TREE_POLE) && m_iFallback < m_aFallbacks.Count())
		{
			IEntity house = m_aFallbacks[m_iFallback];
			if (m_iTry == 0)
			{
				m_aFound.Clear();
				if (house)
				{
					vector hat = house.GetOrigin();
					m_Rnd.SetSeed(1 + Math.AbsInt(hat[0] * 43 + hat[2] * 67));
				}
			}
			for (int i = 0; i < TRIES_PER_FRAME && house && m_iTry < 24; i++)
			{
				m_iTry++;
				GZ_NestSpot lspot = TryLedge(world, house);
				if (lspot && AboveWater(world, lspot.m_vPos))
					m_aFound.Insert(lspot);
			}
			if (house && m_iTry < 24)
				return false;

			if (house)
				Choose(world, house);
			m_iFallback++;
			m_iTry = 0;
			return false;
		}

		FinishSearch();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsSwallowModel()
	{
		foreach (ResourceName res : m_aModels)
		{
			if (res.Contains("SwallowNest"))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Ground scrapes (Chukar): deterministic stony-slope sites, preferring shelter beside nearby rocks
	protected bool WorkGround(BaseWorld world)
	{
		if (m_iTerrainTry >= TRIES_TERRAIN || m_aNests.Count() >= m_iMost)
		{
			FinishSearch();
			return true;
		}

		if (m_iTerrainTry == 0)
			m_Rnd.SetSeed(1 + Math.AbsInt(m_vHome[0] * 29 + m_vHome[2] * 61));

		for (int i = 0; i < TRIES_PER_FRAME && m_iTerrainTry < TRIES_TERRAIN && m_aNests.Count() < m_iMost; i++)
		{
			m_iTerrainTry++;
			float x, z;
			// Prefer spots nestled right beside an actual rock/boulder when available
			if (m_iTerrainTry <= m_aFallbacks.Count() * 3 && !m_aFallbacks.IsEmpty())
			{
				IEntity rock = m_aFallbacks[m_Rnd.RandInt(0, m_aFallbacks.Count())];
				if (!rock)
					continue;
				vector rLow, rHigh;
				rock.GetBounds(rLow, rHigh);
				float rRad = Math.Max(rHigh[0] - rLow[0], rHigh[2] - rLow[2]) * 0.5 + m_Rnd.RandFloatXY(0.35, 1.15);
				float rAng = m_Rnd.RandFloatXY(0, Math.PI2);
				vector rOrg = rock.GetOrigin();
				x = rOrg[0] + Math.Cos(rAng) * rRad;
				z = rOrg[2] + Math.Sin(rAng) * rRad;
			}
			else
			{
				float ang = m_Rnd.RandFloatXY(0, Math.PI2);
				float dist = m_fRadius * Math.Sqrt(m_Rnd.RandFloatXY(0.05, 1.0));
				x = m_vHome[0] + Math.Cos(ang) * dist;
				z = m_vHome[2] + Math.Sin(ang) * dist;
			}

			float y = world.GetSurfaceY(x, z);
			vector pos = Vector(x, y, z);
			if (!AboveWater(world, pos))
				continue;

			// Must be open sky above, not inside a building or rock
			vector hitPos, hitNorm;
			if (Hit(world, pos + vector.Up * 12, pos + vector.Up * 0.15, hitPos, hitNorm))
				continue;

			// Compute terrain normal via 3-point sample
			float yx = world.GetSurfaceY(x + 0.35, z);
			float yz = world.GetSurfaceY(x, z + 0.35);
			vector up = (Vector(0, yz - y, 0.35) * Vector(0.35, yx - y, 0)).Normalized();
			if (up[1] < 0)
				up = -up;
			if (up[1] < 0.84)
				continue;

			if (!IsFree(pos))
				continue;

			float yaw = m_Rnd.RandFloatXY(0, Math.PI2);
			GZ_NestSpot spot = new GZ_NestSpot();
			spot.m_vPos = pos + up * 0.005;
			spot.m_vUp = up;
			spot.m_vOut = Vector(Math.Cos(yaw), 0, Math.Sin(yaw));
			spot.m_bWall = false;
			spot.m_fScore = 1.0;
			spot.m_sRoof = "terrain_ground";
			Build(world, spot);
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Eroded steep clay/loess bank fallback for cavity nesters (European Roller) in open country
	protected GZ_NestSpot TryEarthBank(BaseWorld world)
	{
		float ang = m_Rnd.RandFloatXY(0, Math.PI2);
		float dist = m_fRadius * Math.Sqrt(m_Rnd.RandFloatXY(0.08, 1.0));
		float x = m_vHome[0] + Math.Cos(ang) * dist;
		float z = m_vHome[2] + Math.Sin(ang) * dist;
		float y = world.GetSurfaceY(x, z);

		// Find steep face (slope >= 1.5 m drop across 2.5 m)
		vector bestOut = vector.Zero;
		float bestDrop = 0;
		for (int k = 0; k < 4; k++)
		{
			float a = k * (Math.PI * 0.5) + ang;
			vector d = Vector(Math.Cos(a), 0, Math.Sin(a));
			float drop = y - world.GetSurfaceY(x + d[0] * 2.5, z + d[2] * 2.5);
			if (drop > bestDrop)
			{
				bestDrop = drop;
				bestOut = d;
			}
		}
		if (bestDrop < 1.5)
			return null;

		// Place cavity slightly below the crest on the steep slope face
		vector pos = Vector(x + bestOut[0] * 0.6, world.GetSurfaceY(x + bestOut[0] * 0.6, z + bestOut[2] * 0.6) + 0.02, z + bestOut[2] * 0.6);
		vector p2, n2;
		if (Hit(world, pos + bestOut * 0.25, pos + bestOut * 1.4, p2, n2))
			return null;

		GZ_NestSpot spot = new GZ_NestSpot();
		spot.m_vPos = pos;
		spot.m_vOut = bestOut;
		spot.m_bWall = true;
		spot.m_fScore = bestDrop;
		spot.m_sRoof = "earth_bank";
		return spot;
	}

	//------------------------------------------------------------------------------------------------
	//! Flat ledge, roof corner, or balcony on a building (Pigeon, Dove)
	protected GZ_NestSpot TryLedge(BaseWorld world, IEntity building)
	{
		vector low, high;
		building.GetBounds(low, high);
		vector topLocal = Vector(
			Math.Lerp(low[0], high[0], m_Rnd.RandFloatXY(0.08, 0.92)),
			high[1] + 0.8,
			Math.Lerp(low[2], high[2], m_Rnd.RandFloatXY(0.08, 0.92))
		);
		vector start = building.CoordToParent(topLocal);
		vector end = building.CoordToParent(Vector(topLocal[0], low[1] + REACH, topLocal[2]));

		vector pos, norm;
		if (!Hit(world, start, end, pos, norm) || norm[1] < 0.88 || !IsTrue(m_Trace.TraceEnt))
			return null;

		if (pos[1] < world.GetSurfaceY(pos[0], pos[2]) + REACH)
			return null;

		// Check level support across a 22 cm footprint
		vector p2, n2;
		foreach (float dx : LEDGE_OFFSETS)
		{
			if (!Hit(world, pos + Vector(dx, 0.15, 0), pos + Vector(dx, -0.15, 0), p2, n2) || Math.AbsFloat(p2[1] - pos[1]) > 0.04)
				return null;
		}

		vector away = pos - building.GetOrigin();
		away[1] = 0;
		if (away.LengthSq() < 0.01)
			away = Vector(1, 0, 0);
		away.Normalize();

		// Clear flight path up and outward
		if (Hit(world, pos + vector.Up * 0.12, pos + vector.Up * 0.65 + away * 0.8, p2, n2))
			return null;

		GZ_NestSpot spot = new GZ_NestSpot();
		spot.m_vPos = pos;
		spot.m_vUp = norm;
		spot.m_vOut = away;
		spot.m_bWall = false;
		spot.m_fScore = 1.0 + m_Rnd.RandFloat01();
		spot.m_sRoof = EntityNameOf(building);
		return spot;
	}

	//------------------------------------------------------------------------------------------------
	//! Tree crown fork (Crow, Magpie)
	protected GZ_NestSpot TryTree(BaseWorld world, IEntity tree)
	{
		vector low, high;
		tree.GetBounds(low, high);
		vector size = high - low;
		float rad = Math.Min(size[0], size[2]) * 0.22;
		float ang = m_Rnd.RandFloatXY(0, Math.PI2);
		float r = m_Rnd.RandFloatXY(0.08, Math.Max(0.15, rad));
		float yLocal = Math.Lerp(low[1], high[1], m_Rnd.RandFloatXY(0.58, 0.80));
		vector local = Vector((low[0] + high[0]) * 0.5 + Math.Cos(ang) * r, yLocal, (low[2] + high[2]) * 0.5 + Math.Sin(ang) * r);
		vector pos = tree.CoordToParent(local);
		if (pos[1] < world.GetSurfaceY(pos[0], pos[2]) + 3.2)
			return null;

		vector hitPos, hitNorm;
		if (Hit(world, pos + vector.Up * 1.4, pos - vector.Up * 1.0, hitPos, hitNorm) && hitNorm[1] > 0.65)
			pos = hitPos;

		vector away = Vector(Math.Cos(ang), 0, Math.Sin(ang));
		GZ_NestSpot spot = new GZ_NestSpot();
		spot.m_vPos = pos;
		spot.m_vUp = vector.Up;
		spot.m_vOut = away;
		spot.m_bWall = false;
		spot.m_fScore = 1.0 + (yLocal - low[1]) / Math.Max(size[1], 1.0) + m_Rnd.RandFloat01() * 0.5;
		spot.m_sRoof = EntityNameOf(tree);
		return spot;
	}

	//------------------------------------------------------------------------------------------------
	//! Power pole cross-arm (Crow, Magpie fallback when few trees are nearby)
	protected GZ_NestSpot TryPoleNest(BaseWorld world, GZ_BirdPole pole)
	{
		float aside = m_Rnd.RandFloatXY(-0.85, 0.85);
		vector foot = pole.m_vPos + pole.m_vAlong * aside;
		vector pos, norm;
		if (!Hit(world, foot + pole.m_vUp * 35, foot + pole.m_vUp * 4, pos, norm) || norm[1] < 0.82)
			return null;

		vector away = Vector(pole.m_vAlong[2], 0, -pole.m_vAlong[0]);
		away.Normalize();
		if (m_Rnd.RandFloat01() < 0.5)
			away = -away;

		GZ_NestSpot spot = new GZ_NestSpot();
		spot.m_vPos = pos;
		spot.m_vUp = vector.Up;
		spot.m_vOut = away;
		spot.m_bWall = false;
		spot.m_fScore = 1.0;
		spot.m_sRoof = "power_pole";
		return spot;
	}

	//------------------------------------------------------------------------------------------------
	//! Cliff / rock / castle crag ledge (Eagle, Vulture, BeardedVulture, Chough, Kestrel)
	protected GZ_NestSpot TryCliffEntity(BaseWorld world, IEntity cliff)
	{
		vector low, high;
		cliff.GetBounds(low, high);
		vector topLocal = Vector(
			Math.Lerp(low[0], high[0], m_Rnd.RandFloatXY(0.1, 0.9)),
			high[1] + 1.0,
			Math.Lerp(low[2], high[2], m_Rnd.RandFloatXY(0.1, 0.9))
		);
		vector start = cliff.CoordToParent(topLocal);
		vector end = cliff.CoordToParent(Vector(topLocal[0], low[1] + 2.0, topLocal[2]));

		vector pos, norm;
		if (!Hit(world, start, end, pos, norm) || norm[1] < 0.80)
			return null;

		if (pos[1] < world.GetSurfaceY(pos[0], pos[2]) + 3.0)
			return null;

		vector away = pos - cliff.GetOrigin();
		away[1] = 0;
		if (away.LengthSq() < 0.01)
			away = Vector(1, 0, 0);
		away.Normalize();

		vector p2, n2;
		if (Hit(world, pos + vector.Up * 0.25, pos + vector.Up * 1.2 + away * 2.5, p2, n2))
			return null;

		GZ_NestSpot spot = new GZ_NestSpot();
		spot.m_vPos = pos;
		spot.m_vUp = norm;
		spot.m_vOut = away;
		spot.m_bWall = false;
		spot.m_fScore = (pos[1] - m_vHome[1]) * 0.05 + m_Rnd.RandFloat01();
		spot.m_sRoof = EntityNameOf(cliff);
		return spot;
	}

	//------------------------------------------------------------------------------------------------
	//! High mountain ridge / steep cliff terrain ledge fallback
	protected GZ_NestSpot TryCliffTerrain(BaseWorld world)
	{
		float ang = m_Rnd.RandFloatXY(0, Math.PI2);
		float dist = m_fRadius * Math.Sqrt(m_Rnd.RandFloatXY(0.1, 1.0));
		float x = m_vHome[0] + Math.Cos(ang) * dist;
		float z = m_vHome[2] + Math.Sin(ang) * dist;
		float y = world.GetSurfaceY(x, z);

		// Look for a local shelf next to a steep drop-off (>= 2.8 m drop within 6 m)
		vector bestOut = vector.Zero;
		float bestDrop = 0;
		for (int k = 0; k < 4; k++)
		{
			float a = k * (Math.PI * 0.5) + ang;
			vector d = Vector(Math.Cos(a), 0, Math.Sin(a));
			float drop = y - world.GetSurfaceY(x + d[0] * 6.0, z + d[2] * 6.0);
			if (drop > bestDrop)
			{
				bestDrop = drop;
				bestOut = d;
			}
		}
		if (bestDrop < 2.8)
			return null;

		float yx = world.GetSurfaceY(x + 0.5, z);
		float yz = world.GetSurfaceY(x, z + 0.5);
		vector up = (Vector(0, yz - y, 0.5) * Vector(0.5, yx - y, 0)).Normalized();
		if (up[1] < 0)
			up = -up;
		if (up[1] < 0.78)
			return null;

		vector pos = Vector(x, y, z);
		vector p2, n2;
		if (Hit(world, pos + vector.Up * 15, pos + vector.Up * 0.3, p2, n2))
			return null;

		GZ_NestSpot spot = new GZ_NestSpot();
		spot.m_vPos = pos;
		spot.m_vUp = up;
		spot.m_vOut = bestOut;
		spot.m_bWall = false;
		spot.m_fScore = bestDrop + m_Rnd.RandFloat01();
		spot.m_sRoof = "cliff_terrain";
		return spot;
	}

	//------------------------------------------------------------------------------------------------
	//! Places from the list made with the drawn walls and roofs of the houses. Only what differs from house to house is tested here: ground, neighbours, things in front
	//! \return false for a house that is not in the list: then Try() feels for places
	protected bool Known(BaseWorld world, IEntity building)
	{
		string house;
		if (building.GetPrefabData())
			house = building.GetPrefabData().GetPrefabName();
		if (house == "" && building.GetVObject())
			house = building.GetVObject().GetResourceName();

		array<ref GZ_NestSpot> spots = {};
		if (!GZ_BirdNestPlaces.Get(house, spots))
			return false;

		// only places that suit count: a house that was looked at and holds nothing stays open
		// for the random tries, and with them for the opening search
		bool found = false;
		foreach (GZ_NestSpot spot : spots)
		{
			spot.m_vPos = building.CoordToParent(spot.m_vPos);
			spot.m_vOut = building.VectorToParent(spot.m_vOut).Normalized();
			spot.m_vFree = building.VectorToParent(spot.m_vFree).Normalized();
			spot.m_bWall = true;
			spot.m_sRoof = house;
			if (!Suits(world, spot))
				continue;

			spot.m_fScore = 1 + m_Rnd.RandFloat01();
			if (spot.m_bCorner)
				spot.m_fScore += 2;
			m_aFound.Insert(spot);
			found = true;
		}
		return found;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true if a place of the list is good at this house, too
	protected bool Suits(BaseWorld world, GZ_NestSpot spot)
	{
		if (Math.AbsFloat(spot.m_vOut[1]) > 0.1)
			return false;

		vector pos, normal;
		vector front = spot.m_vPos + spot.m_vOut * (DEPTH * 0.6) - vector.Up * 0.05;
		if (!Hit(world, front, front - spot.m_vOut * 0.4, pos, normal) || !Hit(world, front, front + vector.Up * 0.6, pos, normal))
			return false;

		vector stand = spot.m_vPos + spot.m_vOut * 0.45 - vector.Up * 0.05;
		if (stand[1] < world.GetSurfaceY(stand[0], stand[2]) + REACH || Hit(world, stand, stand - vector.Up * REACH, pos, normal))
			return false;

		vector entry = spot.m_vPos + spot.m_vOut * (DEPTH + 0.03) - vector.Up * 0.03;
		return !Hit(world, entry, entry + spot.m_vOut * 0.7, pos, normal);
	}

	//------------------------------------------------------------------------------------------------
	//! The best places of one support get a nest
	protected void Choose(BaseWorld world, IEntity building)
	{
		int wanted = m_Rnd.RandIntInclusive(1, m_iPerBuilding);
		int made = 0;
		while (made < wanted && m_aNests.Count() < m_iMost)
		{
			GZ_NestSpot best;
			foreach (GZ_NestSpot spot : m_aFound)
			{
				if (spot.m_fScore > 0 && (!best || spot.m_fScore > best.m_fScore))
					best = spot;
			}
			if (!best)
				break;

			best.m_fScore = 0;
			if (!IsFree(best.m_vPos))
				continue;

			Build(world, best);
			made++;
			if (m_bLog)
				Print(string.Format("[GZ_BirdNests] nest at %1, wall %2, corner %3, on %4", best.m_vPos.ToString(), best.m_bWall, best.m_bCorner, best.m_sRoof), LogLevel.NORMAL);
		}
		m_aFound.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsFree(vector pos)
	{
		float minSq = m_fApart * m_fApart;
		foreach (IEntity nest : s_aAll)
		{
			if (nest && vector.DistanceSq(nest.GetOrigin(), pos) < minSq)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Build(BaseWorld world, GZ_NestSpot spot)
	{
		if (m_aModels.IsEmpty())
			return;

		Resource model = Resource.Load(m_aModels[m_Rnd.RandInt(0, m_aModels.Count())]);
		if (!model || !model.IsValid())
			return;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		if (spot.m_bWall)
		{
			params.Transform[0] = vector.Up * spot.m_vOut;
			params.Transform[1] = vector.Up;
			params.Transform[2] = spot.m_vOut;
		}
		else
		{
			vector up = spot.m_vUp;
			if (up.LengthSq() < 0.5)
				up = vector.Up;
			up.Normalize();
			vector fwd = spot.m_vOut - up * vector.Dot(spot.m_vOut, up);
			if (fwd.LengthSq() < 0.01)
				fwd = Vector(0, 0, 1) - up * up[2];
			fwd.Normalize();
			vector right = (up * fwd).Normalized();
			fwd = (right * up).Normalized();
			params.Transform[0] = right;
			params.Transform[1] = up;
			params.Transform[2] = fwd;
		}
		params.Transform[3] = spot.m_vPos;
		params.Scale = m_Rnd.RandFloatXY(0.92, 1.08);
		IEntity nest = GetGame().SpawnEntityPrefabLocal(model, world, params);
		if (!nest)
			return;

		m_aNests.Insert(nest);
		m_aSpots.Insert(spot);
		s_aAll.Insert(nest);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Hit(BaseWorld world, vector from, vector to, out vector pos, out vector normal)
	{
		m_Trace.Start = from;
		m_Trace.End = to;
		m_Trace.Flags = TraceFlags.ENTS;
		m_Trace.LayerMask = EPhysicsLayerDefs.Projectile;
		float part = world.TraceMove(m_Trace, null);
		if (part >= 1)
			return false;

		pos = vector.Lerp(from, to, part);
		normal = m_Trace.TraceNorm;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! One feel for a place: from outside to the wall, up to the roof, then the surroundings
	GZ_NestSpot Try(BaseWorld world, IEntity building, bool inside = false)
	{
		vector low, high;
		building.GetBounds(low, high);
		int across = 0;				// the wall lies along this axis of the building
		int inwards = 2;
		if (m_Rnd.RandFloat01() < 0.5)
		{
			across = 2;
			inwards = 0;
		}

		vector from, to;
		if (inside)
		{
			// from the middle of the room onto one of the inner walls, high under the roof;
			// a low shed has its beams lower than a barn, so the band bends with the ceiling
			float partIn = m_Rnd.RandFloat01();
			from[across] = Math.Lerp(low[across] + 1.2, high[across] - 1.2, partIn);
			float underRoof = high[1] - 0.6;
			float overFloor = Math.Min(low[1] + 2.4, underRoof - 0.8);
			if (overFloor < low[1] + 1.1)
				return null;
			from[1] = Math.Lerp(overFloor, underRoof, m_Rnd.RandFloat01());
			from[inwards] = (low[inwards] + high[inwards]) * 0.5;
			to = from;
			if (m_Rnd.RandFloat01() < 0.5)
				to[inwards] = low[inwards] + 0.1;
			else
				to[inwards] = high[inwards] - 0.1;
		}
		else
		{
			float part = m_Rnd.RandFloat01();
			if (m_Rnd.RandFloat01() < 0.4)
			{
				part *= 0.12;
				if (m_Rnd.RandFloat01() < 0.5)
					part = 1 - part;
			}
			from[across] = Math.Lerp(low[across], high[across], part);
			from[1] = Math.Lerp(low[1], high[1], m_Rnd.RandFloatXY(0.55, 1.0));
			from[inwards] = low[inwards] - 0.5;
			to = from;
			to[inwards] = (low[inwards] + high[inwards]) * 0.5;
			if (m_Rnd.RandFloat01() < 0.5)
				from[inwards] = high[inwards] + 0.5;
		}
		from = building.CoordToParent(from);
		to = building.CoordToParent(to);
		if (from[1] < world.GetSurfaceY(from[0], from[2]) + 1)
		{
			return null;
		}

		vector wall, normal;
		if (!Hit(world, from, to, wall, normal) || Math.AbsFloat(normal[1]) > 0.2)
		{
			return null;
		}
		if (IsDoor(m_Trace.TraceEnt))
		{
			return null;
		}
		if (!IsTrue(m_Trace.TraceEnt))
		{
			return null;
		}

		vector away = normal;
		away[1] = 0;
		away.Normalize();
		if (vector.Dot(away, from - to) < 0)
		{
			return null;
		}

		return TryFinish(world, wall, away, inside);
	}

	//------------------------------------------------------------------------------------------------
	//! The checks from the wall point on: the shelter above, the reach from below, the beam
	//! beside, and the entry lane in front. Shared by the random wall samples and by the
	//! curated nest-spot markers
	protected GZ_NestSpot TryFinish(BaseWorld world, vector wall, vector away, bool inside)
	{
		vector normal;
		// the roof above
		vector roof, down;
		vector front = wall + away * (DEPTH * 0.6);
		if (!Hit(world, front, front + vector.Up * 3, roof, down) || down[1] > -0.75 || !IsTrue(m_Trace.TraceEnt))
		{
			return null;
		}

		vector outer;
		if (!Hit(world, wall + away * (DEPTH + 0.06), wall + away * (DEPTH + 0.06) + vector.Up * 2.1, outer, down) || Math.AbsFloat(outer[1] - roof[1]) > 0.3 || !IsTrue(m_Trace.TraceEnt))
		{
			return null;
		}

		// out of reach, from the ground as from balconies and stairs; inside a building the
		// ceiling sits lower, and nobody reaches up in a dark shed either
		float reach = REACH;
		if (inside)
			reach = 1.2;
		float level = Math.Min(roof[1], outer[1]) - m_Rnd.RandFloatXY(0.045, 0.075);
		vector ground, up;
		vector stand = wall + away * 0.45;
		stand[1] = level - 0.05;
		if (stand[1] < world.GetSurfaceY(stand[0], stand[2]) + reach || Hit(world, stand, stand - vector.Up * reach, ground, up))
		{
			return null;
		}

		vector side = vector.Up * away;
		vector rim;
		if (!Wall(world, front, away, level, rim))
		{
			return null;
		}

		GZ_NestSpot spot = new GZ_NestSpot();
		spot.m_bWall = true;
		vector other;
		for (float sign = -1; sign < 2; sign += 2)
		{
			vector beside = rim + away * (DEPTH * 0.6) - vector.Up * 0.05;
			if (!Hit(world, beside, beside + side * (sign * 0.5), other, normal))
				continue;

			vector further = beside + away * 0.16;
			vector end;
			if (!Hit(world, further, further + side * (sign * 0.55), end, normal))
			{
				// not a returning corner, only a thin edge beside: no bonus, but no reason to leave
				continue;
			}

			spot.m_bCorner = true;
			spot.m_vFree = side * (-1 * sign);
			float gap = vector.Distance(beside, other) - WIDTH * 0.5;
			rim = rim + side * (sign * gap);
			break;
		}

		vector lower;
		foreach (float shift : WALL_SHIFTS)
		{
			vector place = rim + side * (shift * WIDTH) + away * (DEPTH * 0.6);
			if (!Wall(world, place, away, level, lower) || Math.AbsFloat(vector.Dot(lower - rim, away)) > 0.06)
			{
				return null;
			}
			if (!Wall(world, place, away, level - HEIGHT, lower) || Math.AbsFloat(vector.Dot(lower - rim, away)) > 0.06)
			{
				return null;
			}
			place[1] = level - 0.02;
			if (!Hit(world, place, place + vector.Up * 0.16, roof, down) || !IsTrue(m_Trace.TraceEnt))
			{
				return null;
			}
		}

		for (float way = -1; way < 2; way += 2)
		{
			if (spot.m_bCorner && vector.Dot(spot.m_vFree, side) * way < 0)
				continue;

			vector next = rim + side * (way * 0.22) + away * (DEPTH * 0.6) - vector.Up * 0.03;
			if (!Hit(world, next, next + vector.Up * 0.25, roof, down) || !IsTrue(m_Trace.TraceEnt))
			{
				// the roof does not continue on this side of the nest: it still shelters the spot itself
				continue;
			}
			spot.m_sRoof = m_Trace.TraceEnt.GetVObject().GetResourceName();
			next = rim + away * (DEPTH * 0.6) + vector.Up * 0.01;
			if (Hit(world, next, next + side * (way * WIDTH * 0.62), other, normal))
			{
				return null;
			}
		}

		vector entry = rim + away * (DEPTH + 0.03) - vector.Up * 0.03;
		if (Hit(world, entry, entry + away * 0.7, other, normal))
		{
			return null;
		}

		// flush against the wall: a touch inside it beats a visible gap in front, and too deep does no harm
		spot.m_vPos = rim - away * 0.03;
		spot.m_vOut = away;
		spot.m_fScore = 1 + m_Rnd.RandFloat01();
		if (spot.m_bCorner)
			spot.m_fScore += 2;
		if (inside)
		{
			// inside a barn: reached through the opening, and worth more than a place in the weather
			spot.m_bInterior = true;
			spot.m_vDoor = m_vDoor;
			spot.m_vDoorIn = m_vDoorIn;
			spot.m_fScore += 1;
		}
		return spot;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsTrue(IEntity entity)
	{
		if (!entity || !entity.GetVObject())
			return false;

		string model = entity.GetVObject().GetResourceName();
		foreach (string wrong : FALSE_ROOFS)
		{
			if (model.Contains(wrong))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Doors and gates move
	protected bool IsDoor(IEntity entity)
	{
		return entity && (entity.FindComponent(DoorComponent) || entity.FindComponent(BaseSlotComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! A point given in an entity's own frame, carried up every parent to the world: markers
	//! and door panels hang inside the building's prefab, and the building stands rotated
	protected vector WorldOf(IEntity entity, vector local)
	{
		vector pos = entity.CoordToParent(local);
		IEntity parent = entity.GetParent();
		while (parent)
		{
			pos = parent.CoordToParent(pos);
			parent = parent.GetParent();
		}
		return pos;
	}

	//------------------------------------------------------------------------------------------------
	//! A direction given in an entity's own frame, carried up every parent to the world
	protected vector WorldDirOf(IEntity entity, vector local)
	{
		vector dir = entity.VectorToParent(local);
		IEntity parent = entity.GetParent();
		while (parent)
		{
			dir = parent.VectorToParent(dir);
			parent = parent.GetParent();
		}
		return dir;
	}

	//------------------------------------------------------------------------------------------------
	//! One sweep of the sphere around the building: nest-spot markers, always-open wall
	//! markers, and door panels of the prefab. No traces, no names, one query per building
	protected void ScanBuilding(BaseWorld world, IEntity building)
	{
		m_aMarkerNests.Clear();
		m_MarkerOpening = null;
		m_DoorPanel = null;
		m_fOpeningDist = 1000000000.0;
		m_fDoorDist = 1000000000.0;

		vector lo, hi;
		building.GetBounds(lo, hi);
		m_vScanCentre = WorldOf(building, (lo + hi) * 0.5);
		float reach = Math.Sqrt((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[2] - lo[2]) * (hi[2] - lo[2])) * 0.5 + 2;
		world.QueryEntitiesBySphere(m_vScanCentre, reach, CollectMarkers, null, EQueryEntitiesFlags.ALL);
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the nearest always-open wall marker, every nest-spot marker, and the door panel
	//! nearest to the building's centre, so a neighbour's door on a tightly packed lot loses
	protected bool CollectMarkers(IEntity entity)
	{
		if (GZ_BirdWallOpening.Cast(entity))
		{
			float dist = vector.DistanceSq(WorldOf(entity, vector.Zero), m_vScanCentre);
			if (dist < m_fOpeningDist)
			{
				m_fOpeningDist = dist;
				m_MarkerOpening = entity;
			}
		}
		else if (GZ_BirdNestSpot.Cast(entity))
		{
			m_aMarkerNests.Insert(entity);
		}
		else if (entity.FindComponent(DoorComponent))
		{
			float dist = vector.DistanceSq(WorldOf(entity, vector.Zero), m_vScanCentre);
			if (dist < m_fDoorDist)
			{
				m_fDoorDist = dist;
				m_DoorPanel = entity;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A door panel of the prefab stands for the way in: the door is the panel's centre, the
	//! way in points at the building's centre. Whether the door stands open the birds judge
	//! live, on every flight through the gap, so a closed door stays closed
	protected void DoorOf(IEntity building, IEntity panel)
	{
		vector lo, hi;
		panel.GetBounds(lo, hi);
		m_vDoor = WorldOf(panel, (lo + hi) * 0.5);

		vector blo, bhi;
		building.GetBounds(blo, bhi);
		vector inward = WorldOf(building, (blo + bhi) * 0.5) - m_vDoor;
		inward[1] = 0;
		if (inward.LengthSq() < 0.01)
		{
			return;
		}
		inward.Normalize();
		m_vDoorIn = inward;
	}

	//------------------------------------------------------------------------------------------------
	protected bool RuinNamed(IEntity building)
	{
		string name = EntityNameOf(building);
		foreach (string key : RUIN_NAMES)
		{
			if (name.Contains(key))
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! A curated nest spot: the marker says which wall, the algorithm irons out the
	//! millimetres. Snapped onto the wall, the place goes through the same shelter, reach
	//! and beam checks as any randomly found one, and is worth more: somebody chose it
	protected void MarkerNest(BaseWorld world, IEntity marker)
	{
		vector wall = WorldOf(marker, vector.Zero);
		vector away = WorldDirOf(marker, vector.Forward);
		away[1] = 0;
		if (away.LengthSq() < 0.001)
		{
			away = vector.Forward;
		}
		away.Normalize();

		// onto the wall behind the marker, whatever the placement in the editor drifted to
		vector pos, normal;
		if (!Hit(world, wall + away * 0.5, wall + away * 0.5 - away * 1.0, pos, normal) || Math.AbsFloat(normal[1]) > 0.2)
		{
			return;
		}
		normal[1] = 0;
		normal.Normalize();
		if (vector.Dot(normal, away) < 0.5)
		{
			return;
		}
		wall = pos;
		away = normal;

		vector door, inward;
		bool inside = DoorOut(wall + away * 0.5, door, inward);
		GZ_NestSpot spot = TryFinish(world, wall, away, inside);
		if (spot)
		{
			spot.m_fScore += 3;
			m_aFound.Insert(spot);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Where the wall is at this height, straight behind a point in front of it
	protected bool Wall(BaseWorld world, vector front, vector away, float level, out vector pos)
	{
		vector normal;
		front[1] = level;
		return Hit(world, front, front - away * (DEPTH * 0.6 + 0.1), pos, normal) && vector.Dot(normal, away) > 0.95;
	}
}
