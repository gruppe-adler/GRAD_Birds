//! Editor markers for the nest search, placed into building prefabs or into worlds.
//! Both hide themselves when the game runs: their model is only a Workbench preview,
//! so they can be found and dragged in the editor and never show up in a mission

//------------------------------------------------------------------------------------------------
//! A nest goes on this wall. Origin on the wall, Z away from it; the search anchors the
//! nest at the marker and only irons out the millimetres (wall, roof, rim, reach)
class GZ_BirdNestSpotClass : GenericEntityClass
{
}

class GZ_BirdNestSpot : GenericEntity
{
	void GZ_BirdNestSpot(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	override protected void EOnInit(IEntity owner)
	{
		owner.ClearFlags(EntityFlags.VISIBLE);
	}
}

//------------------------------------------------------------------------------------------------
//! The wall here is always open, however narrow the gap. Origin in the middle of the
//! opening, Z into the building: the birds take this way in and out without any search
class GZ_BirdWallOpeningClass : GenericEntityClass
{
}

class GZ_BirdWallOpening : GenericEntity
{
	void GZ_BirdWallOpening(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	override protected void EOnInit(IEntity owner)
	{
		owner.ClearFlags(EntityFlags.VISIBLE);
	}
}
