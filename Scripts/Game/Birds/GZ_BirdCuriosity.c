//! A curiosity marker: birds of the ticked species come and look at this spot, some of them
//! in flight, some landed. Placed as a child of a building prefab (the Workbench property
//! grid has the species as a checkmark list), or by the Game Master as "Bird Curiosity",
//! whose double-click dialog has the same list. The origin is where they look, the Z axis
//! where they come from and leave to. In flight they hover at the marker for a moment and
//! fly on; landed they touch down on the spot, so a landed marker belongs where the birds
//! should stand. Inside a barn the visit runs through its opening, and a closed door stops
//! it like always. The marker hides in the game, unless Show In Game is ticked (the Game
//! Master's variant has it ticked, so it stays visible and clickable).

//! The kinds of the addon, one bit each. The order is the one of the flock prefabs
enum GZ_EBirdSpecies
{
	SPARROW = 1,
	SWALLOW = 2,
	PIGEON = 4,
	DOVE = 8,
	MAGPIE = 16,
	ROLLER = 32,
	CROW = 64,
	CHUKAR = 128,
	KESTREL = 256,
	CHOUGH = 512,
	EAGLE = 1024,
	VULTURE = 2048,
	BEARDED_VULTURE = 4096
}

//------------------------------------------------------------------------------------------------
//! The curiosity marker as the search sees it: a place to hover at, with the way in through
//! the barn door filled in by the visiting flock
class GZ_CurioSpot : GZ_NestSpot
{
	GZ_BirdCuriosity m_Marker;      //!< the marker this spot belongs to
	bool m_bLand;                   //!< the visit ends on the ground: the bird sits down on the spot
	vector m_vGate;                 //!< where the approach ends, at least a wing above the floor: the nest rim offsets would lie underground below a marker on the ground
	vector m_vHover;                //!< where the bird hovers at the marker, never below the floor
	int m_iVisits;                  //!< booked visits, read by the behaviour tests
	bool m_bInside;                 //!< the marker's own knowledge: it stands inside a building, with the way in through its opening
	vector m_vInDoor;               //!< that building's opening, world
	vector m_vInDoorIn;             //!< from the opening into the building, level
}

//------------------------------------------------------------------------------------------------
class GZ_BirdCuriosityClass : GenericEntityClass
{
}

class GZ_BirdCuriosity : GenericEntity
{
	//! every marker of the world, so each flock can look for the ones that invite it
	static ref array<GZ_BirdCuriosity> s_aAll = {};

	// The species checkmark list of the Workbench property grid. The Game Master dialog
	// writes its own mask over it (m_iGMSpecies), -1 = untouched, the list below applies
	[Attribute("1", UIWidgets.CheckBox, "Sparrows come and look at this spot", category: "Species")]
	protected bool m_bSparrow;

	[Attribute("1", UIWidgets.CheckBox, "Barn swallows come and look at this spot. A marker inside a barn gives them a reason to fly in and straight out again, without a nest", category: "Species")]
	protected bool m_bSwallow;

	[Attribute("1", UIWidgets.CheckBox, "Pigeons come and look at this spot", category: "Species")]
	protected bool m_bPigeon;

	[Attribute("1", UIWidgets.CheckBox, "Doves come and look at this spot", category: "Species")]
	protected bool m_bDove;

	[Attribute("1", UIWidgets.CheckBox, "Magpies come and look at this spot", category: "Species")]
	protected bool m_bMagpie;

	[Attribute("1", UIWidgets.CheckBox, "Rollers come and look at this spot", category: "Species")]
	protected bool m_bRoller;

	[Attribute("1", UIWidgets.CheckBox, "Crows come and look at this spot", category: "Species")]
	protected bool m_bCrow;

	[Attribute("1", UIWidgets.CheckBox, "Chukars come and look at this spot", category: "Species")]
	protected bool m_bChukar;

	[Attribute("1", UIWidgets.CheckBox, "Kestrels come and look at this spot", category: "Species")]
	protected bool m_bKestrel;

	[Attribute("1", UIWidgets.CheckBox, "Choughs come and look at this spot", category: "Species")]
	protected bool m_bChough;

	[Attribute("1", UIWidgets.CheckBox, "Eagles come and look at this spot", category: "Species")]
	protected bool m_bEagle;

	[Attribute("1", UIWidgets.CheckBox, "Vultures come and look at this spot", category: "Species")]
	protected bool m_bVulture;

	[Attribute("1", UIWidgets.CheckBox, "Bearded vultures come and look at this spot", category: "Species")]
	protected bool m_bBeardedVulture;

	[Attribute("1", UIWidgets.CheckBox, "The birds hover at the marker for a moment and fly on, without landing", category: "Curiosity")]
	protected bool m_bCheckFlight;

	[Attribute("0", UIWidgets.CheckBox, "The birds fly in and sit down on the spot, look around, and take off with the others. Put the marker where they should stand", category: "Curiosity")]
	protected bool m_bCheckLanded;

	[Attribute("0", UIWidgets.CheckBox, "The marker keeps its feather model in the game, so the Game Master sees where it stands. Without it the model is only a Workbench preview", category: "Curiosity")]
	protected bool m_bShowInGame;

	// Game Master overrides, replicated (-1 = untouched, the list above applies)
	[RplProp(onRplName: "OnCurioConfig")]
	protected int m_iGMSpecies = -1;

	[RplProp(onRplName: "OnCurioConfig")]
	protected int m_iGMMode = -1;

	protected ref GZ_CurioSpot m_Spot;

	// the marker's own building knowledge, filled by LearnInside
	protected int m_iInsideTries;                 //!< rounds spent looking for the building around the marker, a dozen is enough
	protected IEntity m_Building;                 //!< the tightest house whose box holds the marker
	protected float m_fBestBox;                   //!< that house's box volume
	protected vector m_vBuildCentre;              //!< that house's centre, world, to judge its opening against
	protected IEntity m_Opening;                  //!< its always-open wall marker, when it has one
	protected IEntity m_Panel;                    //!< its nearest door panel
	protected float m_fOpeningDist;
	protected float m_fPanelDist;
	protected ref TraceParam m_InsideTrace = new TraceParam();

	//------------------------------------------------------------------------------------------------
	void GZ_BirdCuriosity(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnInit(IEntity owner)
	{
		if (!s_aAll)
			s_aAll = {};
		s_aAll.Insert(this);

		m_Spot = new GZ_CurioSpot();
		m_Spot.m_Marker = this;
		m_Spot.m_vPos = WorldOf(owner, vector.Zero);
		m_Spot.m_vOut = WorldDirOf(owner, vector.Forward);
		m_Spot.m_vOut[1] = 0;
		if (m_Spot.m_vOut.LengthSq() < 0.001)
			m_Spot.m_vOut = Vector(1, 0, 0);
		m_Spot.m_vOut.Normalize();
		m_Spot.m_bWall = false;

		// the marker learns its own building when it stands inside one, so every kind can
		// visit it, not only the flocks that nest in it; buildings that stream in later
		// are caught by the retries from ChooseCurious
		LearnInside(GetWorld());

		if (!m_bShowInGame)
			owner.ClearFlags(EntityFlags.VISIBLE);
	}

	//------------------------------------------------------------------------------------------------
	void ~GZ_BirdCuriosity()
	{
		if (s_aAll)
			s_aAll.RemoveItem(this);
	}

	//------------------------------------------------------------------------------------------------
	//! Nothing has to happen on a change: the flock asks for the values when it chooses a visit
	void OnCurioConfig()
	{
	}

	//------------------------------------------------------------------------------------------------
	int GetSpeciesMask()
	{
		if (m_iGMSpecies >= 0)
			return m_iGMSpecies;

		int mask = 0;
		if (m_bSparrow)
			mask = mask + GZ_EBirdSpecies.SPARROW;
		if (m_bSwallow)
			mask = mask + GZ_EBirdSpecies.SWALLOW;
		if (m_bPigeon)
			mask = mask + GZ_EBirdSpecies.PIGEON;
		if (m_bDove)
			mask = mask + GZ_EBirdSpecies.DOVE;
		if (m_bMagpie)
			mask = mask + GZ_EBirdSpecies.MAGPIE;
		if (m_bRoller)
			mask = mask + GZ_EBirdSpecies.ROLLER;
		if (m_bCrow)
			mask = mask + GZ_EBirdSpecies.CROW;
		if (m_bChukar)
			mask = mask + GZ_EBirdSpecies.CHUKAR;
		if (m_bKestrel)
			mask = mask + GZ_EBirdSpecies.KESTREL;
		if (m_bChough)
			mask = mask + GZ_EBirdSpecies.CHOUGH;
		if (m_bEagle)
			mask = mask + GZ_EBirdSpecies.EAGLE;
		if (m_bVulture)
			mask = mask + GZ_EBirdSpecies.VULTURE;
		if (m_bBeardedVulture)
			mask = mask + GZ_EBirdSpecies.BEARDED_VULTURE;
		return mask;
	}

	//------------------------------------------------------------------------------------------------
	//! 0 = in flight, 1 = landed, 2 = both, -1 = no style ticked: nobody comes
	int GetMode()
	{
		if (m_iGMMode >= 0)
			return m_iGMMode;

		if (m_bCheckFlight && m_bCheckLanded)
			return 2;
		if (m_bCheckLanded)
			return 1;
		if (m_bCheckFlight)
			return 0;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	GZ_CurioSpot GetSpot()
	{
		return m_Spot;
	}

	//------------------------------------------------------------------------------------------------
	//! Visits booked since the world began, for the behaviour tests
	int GetVisitCount()
	{
		if (!m_Spot)
			return 0;
		return m_Spot.m_iVisits;
	}

	//------------------------------------------------------------------------------------------------
	bool Invites(int species)
	{
		return (GetSpeciesMask() & species) != 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The marker's own building knowledge: when it stands inside a house, it keeps the way
	//! in through that building's opening. A marker inside a barn is otherwise at the mercy
	//! of the visiting flock having nest-scanned that very barn, which no kind but the
	//! swallows ever does, and a straight way from outside through the barn wall never fits
	//! the wings. Buildings that stream in after the marker are caught by the retries, a
	//! dozen rounds is enough; then the marker stops asking
	void LearnInside(BaseWorld world)
	{
		if (!m_Spot || m_Spot.m_bInside || !world || m_iInsideTries >= 12)
			return;
		m_iInsideTries++;

		// the tightest building box that holds the marker
		m_Building = null;
		m_fBestBox = 0;
		world.QueryEntitiesBySphere(m_Spot.m_vPos, 40, LookForBuilding, null, EQueryEntitiesFlags.ALL);
		if (!m_Building)
			return;

		// walls on three sides say inside; a marker on the roof or in front of the
		// house sees open air on more than one side and stays an outdoor spot
		int walls = 0;
		for (int side = 0; side < 4; side++)
		{
			vector dir = Vector(1, 0, 0);
			if (side == 1)
				dir = Vector(0, 0, 1);
			else if (side == 2)
				dir = Vector(-1, 0, 0);
			else if (side == 3)
				dir = Vector(0, 0, -1);
			m_InsideTrace.Start = m_Spot.m_vPos;
			m_InsideTrace.End = m_Spot.m_vPos + dir * 30;
			m_InsideTrace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
			m_InsideTrace.LayerMask = EPhysicsLayerDefs.Projectile;
			if (world.TraceMove(m_InsideTrace, null) < 1)
				walls++;
		}
		if (walls < 3)
			return;

		// the way in, like the nest search judges it: an always-open wall marker, else a
		// door panel of the prefab; whether the door stands open the birds judge in flight
		vector lo, hi;
		m_Building.GetBounds(lo, hi);
		m_vBuildCentre = WorldOf(m_Building, (lo + hi) * 0.5);
		float reach = Math.Sqrt((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[2] - lo[2]) * (hi[2] - lo[2])) * 0.5 + 2;
		m_Opening = null;
		m_Panel = null;
		m_fOpeningDist = 1000000000.0;
		m_fPanelDist = 1000000000.0;
		world.QueryEntitiesBySphere(m_vBuildCentre, reach, LookForWayIn, null, EQueryEntitiesFlags.ALL);

		if (m_Opening)
		{
			m_Spot.m_vInDoor = WorldOf(m_Opening, vector.Zero);
			m_Spot.m_vInDoorIn = WorldDirOf(m_Opening, vector.Forward);
		}
		else if (m_Panel)
		{
			vector plo, phi;
			m_Panel.GetBounds(plo, phi);
			m_Spot.m_vInDoor = WorldOf(m_Panel, (plo + phi) * 0.5);
			vector inward = m_vBuildCentre - m_Spot.m_vInDoor;
			inward[1] = 0;
			if (inward.LengthSq() < 0.01)
				return;
			inward.Normalize();
			m_Spot.m_vInDoorIn = inward;
		}
		else
			return;
		m_Spot.m_bInside = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the tightest house whose box holds the marker: the barn, not the whole farm
	protected bool LookForBuilding(IEntity entity)
	{
		if (entity == this || !GZ_BirdNests.IsHouse(entity))
			return true;

		vector low, high;
		WorldBoxOf(entity, low, high);
		vector pos = m_Spot.m_vPos;
		if (pos[0] < low[0] + 0.1 || pos[0] > high[0] - 0.1
			|| pos[1] < low[1] + 0.1 || pos[1] > high[1] - 0.1
			|| pos[2] < low[2] + 0.1 || pos[2] > high[2] - 0.1)
			return true;

		float box = (high[0] - low[0]) * (high[1] - low[1]) * (high[2] - low[2]);
		if (!m_Building || box < m_fBestBox)
		{
			m_Building = entity;
			m_fBestBox = box;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the building's nearest always-open wall marker and door panel
	protected bool LookForWayIn(IEntity entity)
	{
		if (GZ_BirdWallOpening.Cast(entity))
		{
			float dist = vector.DistanceSq(WorldOf(entity, vector.Zero), m_vBuildCentre);
			if (dist < m_fOpeningDist)
			{
				m_fOpeningDist = dist;
				m_Opening = entity;
			}
		}
		else if (entity.FindComponent(DoorComponent))
		{
			float dist = vector.DistanceSq(WorldOf(entity, vector.Zero), m_vBuildCentre);
			if (dist < m_fPanelDist)
			{
				m_fPanelDist = dist;
				m_Panel = entity;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void SetSpeciesBit(int bit, bool on)
	{
		int mask = GetSpeciesMask();
		if (on)
		{
			if ((mask & bit) == 0)
				mask = mask + bit;
		}
		else
		{
			if ((mask & bit) != 0)
				mask = mask - bit;
		}
		m_iGMSpecies = mask;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	void SetMode(int mode)
	{
		m_iGMMode = Math.ClampInt(mode, 0, 2);
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! The bit of a flock prefab by its name, 0 when the name says nothing. Bearded vulture
	//! first: the name of the one contains the name of the other
	static int SpeciesOf(string name)
	{
		if (name.Contains("BeardedVulture"))
			return GZ_EBirdSpecies.BEARDED_VULTURE;
		if (name.Contains("Vulture"))
			return GZ_EBirdSpecies.VULTURE;
		if (name.Contains("Swallow"))
			return GZ_EBirdSpecies.SWALLOW;
		if (name.Contains("Sparrow"))
			return GZ_EBirdSpecies.SPARROW;
		if (name.Contains("Pigeon"))
			return GZ_EBirdSpecies.PIGEON;
		if (name.Contains("Dove"))
			return GZ_EBirdSpecies.DOVE;
		if (name.Contains("Magpie"))
			return GZ_EBirdSpecies.MAGPIE;
		if (name.Contains("Roller"))
			return GZ_EBirdSpecies.ROLLER;
		if (name.Contains("Crow"))
			return GZ_EBirdSpecies.CROW;
		if (name.Contains("Chukar"))
			return GZ_EBirdSpecies.CHUKAR;
		if (name.Contains("Kestrel"))
			return GZ_EBirdSpecies.KESTREL;
		if (name.Contains("Chough"))
			return GZ_EBirdSpecies.CHOUGH;
		if (name.Contains("Eagle"))
			return GZ_EBirdSpecies.EAGLE;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The world-space box of an entity, however it stands, like the nest search takes it:
	//! buildings are root entities, their parent frame is the world
	protected static void WorldBoxOf(IEntity entity, out vector low, out vector high)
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
					if (corner[0] > high[0])
						high[0] = corner[0];
					if (corner[1] < low[1])
						low[1] = corner[1];
					if (corner[1] > high[1])
						high[1] = corner[1];
					if (corner[2] < low[2])
						low[2] = corner[2];
					if (corner[2] > high[2])
						high[2] = corner[2];
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! A point given in the entity's own frame, carried up every parent to the world: the
	//! marker may hang inside a building prefab, and buildings stand rotated
	protected static vector WorldOf(IEntity entity, vector local)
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
	//! A direction given in the entity's own frame, carried up every parent to the world
	protected static vector WorldDirOf(IEntity entity, vector local)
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
}
