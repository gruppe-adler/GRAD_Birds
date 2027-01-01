//! The config module of the addon for the Game Master: place it once, double-click it, and it
//! carries the settings that belong to the birds as a whole, not to one flock: the flight path
//! trace, which draws a line behind every flying bird, red where the way went through an object
//! instead of around it, and Populate Terrain, which fills the whole map with flocks from this
//! one module. The module hides in the game, unless Show In Game is ticked (the Game Master's
//! variant has it ticked, so it stays visible and clickable).

class GZ_BirdsConfigClass : GenericEntityClass
{
}

class GZ_BirdsConfig : GenericEntity
{
	//! every config module of the world; the first one placed carries the settings
	static ref array<GZ_BirdsConfig> s_aAll = {};

	[Attribute("0", UIWidgets.CheckBox, "Show the module in the game, so the Game Master finds and opens it", category: "Config")]
	protected bool m_bShowInGame;

	// Flight path trace, red where the way went through an object (-1 = never touched)
	[RplProp(onRplName: "OnConfigChanged")]
	protected int m_iGMTrace = -1;

	[RplProp(onRplName: "OnConfigChanged")]
	protected int m_iGMTraceLife = -1;

	// Game Master auto-populate of the whole terrain from this one module (-1 = never touched)
	[RplProp(onRplName: "OnConfigChanged")]
	protected int m_iGMPopulate = -1;

	[RplProp(onRplName: "OnConfigChanged")]
	protected int m_iGMPopulateCount = -1;

	[RplProp(onRplName: "OnConfigChanged")]
	protected int m_iGMPopulateMix = -1;

	protected RplComponent m_Rpl;
	protected ref RandomGenerator m_Rnd = new RandomGenerator();
	protected vector m_vHome;                            // where this module sits

	void GZ_BirdsConfig(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	override protected void EOnInit(IEntity owner)
	{
		if (!s_aAll)
			s_aAll = {};
		s_aAll.Insert(this);

		m_Rpl = RplComponent.Cast(FindComponent(RplComponent));
		m_vHome = GetOrigin();

		if (!m_bShowInGame)
			owner.ClearFlags(EntityFlags.VISIBLE);

		// a saved module with Populate Terrain ticked fills the map right away
		GetGame().GetCallqueue().CallLater(PopulateCheck, 1000, false);
	}

	void ~GZ_BirdsConfig()
	{
		if (s_aAll)
			s_aAll.RemoveItem(this);
	}

	//------------------------------------------------------------------------------------------------
	// The settings as the Game Master dialog reads and writes them

	bool GetTracePaths() { return m_iGMTrace > 0; }

	int GetTraceLife()
	{
		if (m_iGMTraceLife > 0)
			return m_iGMTraceLife;
		return 60;
	}

	bool GetPopulate() { return m_iGMPopulate > 0; }

	int GetPopulateCount()
	{
		if (m_iGMPopulateCount > 0)
			return m_iGMPopulateCount;
		return 16;
	}

	int GetPopulateMix()
	{
		if (m_iGMPopulateMix > 0)
			return m_iGMPopulateMix;
		return 0;
	}

	void SetTracePaths(bool on)
	{
		if (on)
			m_iGMTrace = 1;
		else
			m_iGMTrace = 0;
		Replication.BumpMe();
		OnConfigChanged();
	}

	void SetTraceLife(int life)
	{
		m_iGMTraceLife = Math.ClampInt(life, 10, 300);
		Replication.BumpMe();
		OnConfigChanged();
	}

	void SetPopulate(bool on)
	{
		if (on)
			m_iGMPopulate = 1;
		else
			m_iGMPopulate = 0;
		Replication.BumpMe();
		OnConfigChanged();
	}

	void SetPopulateCount(int count)
	{
		m_iGMPopulateCount = Math.ClampInt(count, 2, 60);
		Replication.BumpMe();
		OnConfigChanged();
	}

	void SetPopulateMix(int mix)
	{
		m_iGMPopulateMix = Math.ClampInt(mix, 0, 2);
		Replication.BumpMe();
		OnConfigChanged();
	}

	//------------------------------------------------------------------------------------------------
	//! Applies replicated Game Master changes: the flocks read the trace live, the server alone
	//! spawns and removes the populated flocks
	protected void OnConfigChanged()
	{
		GetGame().GetCallqueue().CallLater(PopulateCheck, 50, false);
	}

	//------------------------------------------------------------------------------------------------
	//! What every flock asks on its trace tick: the settings of the first config module
	static bool TracePaths()
	{
		if (s_aAll.Count() > 0 && s_aAll[0].m_iGMTrace > 0)
			return true;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	static int TraceLife()
	{
		if (s_aAll.Count() > 0 && s_aAll[0].m_iGMTraceLife > 0)
			return s_aAll[0].m_iGMTraceLife;
		return 60;
	}

	//------------------------------------------------------------------------------------------------
	// Game Master auto-populate: one placed config module fills the whole terrain with flocks,
	// village species at the houses the search knows, wild species over open land. The spawned
	// flocks are GM-editable modules themselves; they go away when Populate is unticked again.

	protected static const ResourceName POP_PIGEON = "{6B301F4DCD5156E2}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Pigeon.et";
	protected static const ResourceName POP_DOVE = "{6B306917E05BCC7E}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Dove.et";
	protected static const ResourceName POP_SPARROW = "{6B30FB2620549A2A}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Sparrow.et";
	protected static const ResourceName POP_SWALLOW = "{6B30AA0F80F805DA}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Swallow.et";
	protected static const ResourceName POP_CROW = "{6B30C03982B08DC4}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Crow.et";
	protected static const ResourceName POP_MAGPIE = "{6B3006614E9506AD}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Magpie.et";
	protected static const ResourceName POP_ROLLER = "{6B3035E75DDBE49D}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Roller.et";
	protected static const ResourceName POP_KESTREL = "{6B30FA0F6B089C4D}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Kestrel.et";
	protected static const ResourceName POP_CHOUGH = "{6B3062988E0405DF}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Chough.et";
	protected static const ResourceName POP_CHUKAR = "{6B306EA6893A602F}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Chukar.et";
	protected static const ResourceName POP_VULTURE = "{6B301E2970CB2856}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Vulture.et";
	protected static const ResourceName POP_EAGLE = "{6B3043E5E083E668}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_Eagle.et";
	protected static const ResourceName POP_BEARDEDVULTURE = "{6B302D2E907EB83C}PrefabsEditable/Animals/Birds/E_GZ_BirdFlock_BeardedVulture.et";
	protected static const float POP_APART = 220;      // m between two spawned flocks
	protected static const float POP_MARGIN = 220;      // m kept from the edge of the terrain

	protected ref array<IEntity> m_aPopulated = {};   // the flocks this module has spawned
	protected ref array<vector> m_aPopPlaces = {};    // where they sit
	protected ref array<IEntity> m_aHouses = {};      // the houses of the terrain, found once while populating
	protected bool m_bPopOn;                          // what is applied right now
	protected int m_iPopCount;
	protected int m_iPopMix;

	//------------------------------------------------------------------------------------------------
	//! A house the seat and nest search knows: it has authored nest spots
	protected bool KnownHouse(string name)
	{
		array<ref GZ_NestSpot> spots = {};
		return GZ_BirdNestPlaces.Get(name, spots);
	}

	//------------------------------------------------------------------------------------------------
	//! Sphere query callback while populating: keeps the houses the seat and nest search know
	protected bool CollectPopHouse(IEntity entity)
	{
		if (m_aHouses.Count() >= 400)
			return true;

		string name = GZ_BirdWires.PrefabOf(entity);
		if (!name.IsEmpty() && (name.Contains("AfghanHouse") || name.Contains("Barn") || KnownHouse(name)))
			m_aHouses.Insert(entity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A good place for a flock: solid ground, not too steep, not under water
	protected bool PopLandOk(BaseWorld world, vector at)
	{
		float y = world.GetSurfaceY(at[0], at[2]);

		if (world.IsOcean() && world.GetOceanHeight(at[0], at[2]) > y)
			return false;

		// too steep when the ground 12 m around jumps by more than 11 m (about 42 degrees)
		float east = world.GetSurfaceY(at[0] + 12, at[2]);
		float west = world.GetSurfaceY(at[0] - 12, at[2]);
		float south = world.GetSurfaceY(at[0], at[2] + 12);
		float north = world.GetSurfaceY(at[0], at[2] - 12);
		if (east - y > 11 || y - east > 11)
			return false;
		if (west - y > 11 || y - west > 11)
			return false;
		if (south - y > 11 || y - south > 11)
			return false;
		if (north - y > 11 || y - north > 11)
			return false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! True when this module itself and no other spawned flock sit within POP_APART
	protected bool PopApartFrom(vector pos)
	{
		if (vector.DistanceSq(pos, m_vHome) < POP_APART * POP_APART)
			return false;

		foreach (vector other : m_aPopPlaces)
		{
			if (vector.DistanceSq(pos, other) < POP_APART * POP_APART)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The species that live at houses
	protected void PopVillageSpecies(notnull array<ResourceName> list)
	{
		list.Insert(POP_SPARROW);
		list.Insert(POP_SWALLOW);
		list.Insert(POP_PIGEON);
		list.Insert(POP_DOVE);
		list.Insert(POP_MAGPIE);
		list.Insert(POP_ROLLER);
		list.Insert(POP_CROW);
	}

	//------------------------------------------------------------------------------------------------
	//! The species of the open land
	protected void PopWildSpecies(notnull array<ResourceName> list)
	{
		list.Insert(POP_CHUKAR);
		list.Insert(POP_KESTREL);
		list.Insert(POP_CROW);
		list.Insert(POP_CHOUGH);
		list.Insert(POP_EAGLE);
		list.Insert(POP_VULTURE);
		list.Insert(POP_BEARDEDVULTURE);
	}

	//------------------------------------------------------------------------------------------------
	//! Runs on the server after the Game Master has changed the populate settings
	protected void PopulateCheck()
	{
		if (!m_Rpl || !Replication.IsServer() || m_iGMPopulate < 0)
			return;

		bool want = m_iGMPopulate > 0;

		int count = 16;
		if (m_iGMPopulateCount > 0)
			count = m_iGMPopulateCount;

		int mix = 0;
		if (m_iGMPopulateMix > 0)
			mix = m_iGMPopulateMix;

		if (!want)
		{
			if (m_aPopulated.Count() > 0)
				PopulateClear();
			return;
		}

		if (m_bPopOn && m_iPopCount == count && m_iPopMix == mix)
			return;

		PopulateClear();
		PopulateRun(count, mix);
	}

	//------------------------------------------------------------------------------------------------
	//! Removes every flock this module has spawned across the terrain
	protected void PopulateClear()
	{
		m_bPopOn = false;
		foreach (IEntity flock : m_aPopulated)
		{
			if (flock)
				SCR_EntityHelper.DeleteEntityAndChildren(flock);
		}
		m_aPopulated.Clear();
		m_aPopPlaces.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Spawns the flocks: village species at the houses of the map, wild species on open land
	protected void PopulateRun(int count, int mix)
	{
		BaseWorld world = GetWorld();
		if (!world)
			return;

		// the whole terrain
		vector mins, maxs;
		world.GetBoundBox(mins, maxs);

		// safety when the world reports no useful bounds: a wide circle around this module
		if (maxs[0] - mins[0] < 500 || maxs[2] - mins[2] < 500)
		{
			mins = Vector(m_vHome[0] - 2500, 0, m_vHome[2] - 2500);
			maxs = Vector(m_vHome[0] + 2500, 0, m_vHome[2] + 2500);
		}

		// the houses of the map, found once on a coarse grid of sphere queries
		m_aHouses.Clear();
		float step = 250;
		for (float x = mins[0] + step; x < maxs[0] - step; x += step)
		{
			for (float z = mins[2] + step; z < maxs[2] - step; z += step)
			{
				world.QueryEntitiesBySphere(Vector(x, world.GetSurfaceY(x, z), z), step * 0.7, CollectPopHouse, null, EQueryEntitiesFlags.ALL);
			}
		}

		array<ResourceName> village = {};
		array<ResourceName> wild = {};
		PopVillageSpecies(village);
		PopWildSpecies(wild);

		int placed = 0;
		int tries = 0;
		while (placed < count && tries < count * 40)
		{
			tries++;

			bool villageBird = false;
			if (mix == 1)
				villageBird = true;
			else if (mix == 2)
				villageBird = false;
			else
				villageBird = m_aHouses.Count() > 0 && m_Rnd.RandFloat01() < 0.55;

			// no houses found: village birds have to live somewhere else too
			if (villageBird && m_aHouses.IsEmpty())
				villageBird = false;

			vector pos = vector.Zero;
			if (villageBird)
			{
				// at one of the houses, a little besides it
				IEntity house = m_aHouses[m_Rnd.RandInt(0, m_aHouses.Count())];
				vector home = house.GetOrigin();
				float ang = m_Rnd.RandFloat01() * Math.PI2;
				float reach = 15 + m_Rnd.RandFloat01() * 35;
				pos = Vector(home[0] + Math.Sin(ang) * reach, 0, home[2] + Math.Cos(ang) * reach);
			}
			else
			{
				// somewhere on the open land
				pos = Vector(Math.Lerp(mins[0] + POP_MARGIN, maxs[0] - POP_MARGIN, m_Rnd.RandFloat01()), 0, Math.Lerp(mins[2] + POP_MARGIN, maxs[2] - POP_MARGIN, m_Rnd.RandFloat01()));
			}

			if (!PopLandOk(world, pos) || !PopApartFrom(pos))
				continue;

			pos[1] = world.GetSurfaceY(pos[0], pos[2]);

			ResourceName pick;
			if (villageBird)
				pick = village[m_Rnd.RandInt(0, village.Count())];
			else
				pick = wild[m_Rnd.RandInt(0, wild.Count())];

			Resource resource = Resource.Load(pick);
			if (!resource || !resource.IsValid())
				continue;

			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			Math3D.MatrixIdentity4(params.Transform);
			params.Transform[3] = pos;
			IEntity flock = GetGame().SpawnEntityPrefab(resource, world, params);
			if (!flock)
				continue;

			m_aPopulated.Insert(flock);
			m_aPopPlaces.Insert(pos);
			placed++;
		}

		m_bPopOn = placed > 0;
		m_iPopCount = count;
		m_iPopMix = mix;

		Print(string.Format("[GZ_BirdsConfig] populate: %1 of %2 flocks placed, %3 houses found, home at %4", placed, count, m_aHouses.Count(), m_vHome));
	}
}
