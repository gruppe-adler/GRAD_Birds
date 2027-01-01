//! Game Master double-click editor attributes and zero-conflict registry/attribute hooks for GZ_BirdFlock modules.

//------------------------------------------------------------------------------------------------
//! Helper to resolve GZ_BirdFlock from an edited Game Master item
class GZ_BirdEditorAttributeHelper
{
	static GZ_BirdFlock GetFlock(Managed item)
	{
		SCR_EditableEntityComponent editable = SCR_EditableEntityComponent.Cast(item);
		if (!editable)
			return null;

		IEntity owner = editable.GetOwner();
		if (!owner)
			return null;

		return GZ_BirdFlock.Cast(owner);
	}
}

//------------------------------------------------------------------------------------------------
//! Helper to resolve GZ_BirdsConfig from an edited Game Master item
class GZ_BirdsConfigEditorAttributeHelper
{
	static GZ_BirdsConfig GetConfig(Managed item)
	{
		SCR_EditableEntityComponent editable = SCR_EditableEntityComponent.Cast(item);
		if (!editable)
			return null;

		IEntity owner = editable.GetOwner();
		if (!owner)
			return null;

		return GZ_BirdsConfig.Cast(owner);
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdCountEditorAttribute : SCR_BaseValueListEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(flock.GetBirdCount());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetBirdCount(Math.Round(var.GetFloat()));
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdRoamRadiusEditorAttribute : SCR_BaseValueListEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(Math.Round(flock.GetRoamRadius()));
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetRoamRadius(var.GetFloat());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdNestCountEditorAttribute : SCR_BaseValueListEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(flock.GetNestCount());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetNestCount(Math.Round(var.GetFloat()));
	}

	override void UpdateInterlinkedVariables(SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, bool isInit = false)
	{
		if (isInit)
			manager.SetAttributeAsSubAttribute(GZ_BirdNestReturnEditorAttribute);

		manager.SetAttributeEnabled(GZ_BirdNestReturnEditorAttribute, var && var.GetFloat() > 0);
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdNestReturnEditorAttribute : SCR_BaseValueListEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(flock.GetNestReturnPercent());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetNestReturnPercent(var.GetFloat());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdShynessEditorAttribute : SCR_BaseValueListEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(Math.Round(flock.GetRunRadius()));
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetRunRadius(var.GetFloat());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdCallPauseEditorAttribute : SCR_BaseValueListEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(Math.Round(flock.GetCallPause()));
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetCallPause(var.GetFloat());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdFlightStyleEditorAttribute : SCR_BaseFloatValueHolderEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateInt(flock.GetFlightStyle());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetFlightStyle(var.GetInt());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdOwnRhythmEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(flock.GetOwnRhythm());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetOwnRhythm(var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdMarkSpotsEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(flock.GetMarkSpots());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetMarkSpots(var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdLogEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(flock.GetLog());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdFlock flock = GZ_BirdEditorAttributeHelper.GetFlock(item);
		if (!flock)
			return;

		flock.SetLog(var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdPopulateEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(config.GetPopulate());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return;

		config.SetPopulate(var.GetBool());
	}

	override void UpdateInterlinkedVariables(SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, bool isInit = false)
	{
		if (isInit)
		{
			manager.SetAttributeAsSubAttribute(GZ_BirdPopulateCountEditorAttribute);
			manager.SetAttributeAsSubAttribute(GZ_BirdPopulateMixEditorAttribute);
		}

		manager.SetAttributeEnabled(GZ_BirdPopulateCountEditorAttribute, var && var.GetBool());
		manager.SetAttributeEnabled(GZ_BirdPopulateMixEditorAttribute, var && var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdPopulateCountEditorAttribute : SCR_BaseValueListEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(config.GetPopulateCount());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return;

		config.SetPopulateCount(Math.Round(var.GetFloat()));
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdPopulateMixEditorAttribute : SCR_BaseFloatValueHolderEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return null;

		return SCR_BaseEditorAttributeVar.CreateInt(config.GetPopulateMix());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return;

		config.SetPopulateMix(var.GetInt());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdTracePathsEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(config.GetTracePaths());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return;

		config.SetTracePaths(var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdTraceLifeEditorAttribute : SCR_BaseValueListEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(config.GetTraceLife());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdsConfig config = GZ_BirdsConfigEditorAttributeHelper.GetConfig(item);
		if (!config)
			return;

		config.SetTraceLife(Math.Round(var.GetFloat()));
	}
}

//------------------------------------------------------------------------------------------------
//! Helper to resolve GZ_BirdCuriosity from an edited Game Master item
class GZ_BirdCurioEditorAttributeHelper
{
	static GZ_BirdCuriosity GetCurio(Managed item)
	{
		SCR_EditableEntityComponent editable = SCR_EditableEntityComponent.Cast(item);
		if (!editable)
			return null;

		IEntity owner = editable.GetOwner();
		if (!owner)
			return null;

		return GZ_BirdCuriosity.Cast(owner);
	}
}

//------------------------------------------------------------------------------------------------
//! One species of the curiosity marker's checkmark list: this kind comes and looks
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesSparrowEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.SPARROW) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.SPARROW, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesSwallowEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.SWALLOW) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.SWALLOW, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesPigeonEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.PIGEON) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.PIGEON, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesDoveEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.DOVE) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.DOVE, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesMagpieEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.MAGPIE) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.MAGPIE, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesRollerEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.ROLLER) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.ROLLER, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesCrowEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.CROW) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.CROW, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesChukarEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.CHUKAR) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.CHUKAR, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesKestrelEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.KESTREL) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.KESTREL, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesChoughEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.CHOUGH) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.CHOUGH, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesEagleEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.EAGLE) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.EAGLE, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesVultureEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.VULTURE) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.VULTURE, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdSpeciesBeardedVultureEditorAttribute : SCR_BaseEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool((marker.GetSpeciesMask() & GZ_EBirdSpecies.BEARDED_VULTURE) != 0);
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetSpeciesBit(GZ_EBirdSpecies.BEARDED_VULTURE, var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
//! How the birds check the curiosity marker out: in flight, landed, or both
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class GZ_BirdCurioModeEditorAttribute : SCR_BaseFloatValueHolderEditorAttribute
{
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return null;

		return SCR_BaseEditorAttributeVar.CreateInt(marker.GetMode());
	}

	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		GZ_BirdCuriosity marker = GZ_BirdCurioEditorAttributeHelper.GetCurio(item);
		if (!marker)
			return;

		marker.SetMode(var.GetInt());
	}
}

//! Appends bird flock double-click attributes cleanly without modifying base Edit.conf or EditorModeEdit.et
modded class SCR_AttributesManagerEditorComponentClass
{
	protected static const ResourceName GZ_BIRD_ATTRIBUTES_CONFIG = "{6B305512F39DA2B0}Configs/Editor/AttributeLists/GZ_Birds_Attributes.conf";
	protected static const ResourceName GZ_BIRD_CURIOSITY_ATTRIBUTES_CONFIG = "{6B30D5110C1E4A03}Configs/Editor/AttributeLists/GZ_Birds_Curiosity_Attributes.conf";
	protected static const ResourceName GZ_BIRD_CONFIG_ATTRIBUTES_CONFIG = "{6B30D5110C1E6A03}Configs/Editor/AttributeLists/GZ_Birds_Config_Attributes.conf";

	void SCR_AttributesManagerEditorComponentClass(IEntityComponentSource componentSource, IEntitySource parentSource, IEntitySource prefabSource)
	{
		if (!m_AttributeLists || m_AttributeLists.IsEmpty())
			return;

		GZ_AppendAttributeList(GZ_BIRD_ATTRIBUTES_CONFIG);
		GZ_AppendAttributeList(GZ_BIRD_CURIOSITY_ATTRIBUTES_CONFIG);
		GZ_AppendAttributeList(GZ_BIRD_CONFIG_ATTRIBUTES_CONFIG);
	}

	//------------------------------------------------------------------------------------------------
	protected void GZ_AppendAttributeList(ResourceName config)
	{
		Resource res = Resource.Load(config);
		if (!res || !res.IsValid())
			return;

		BaseResourceObject obj = res.GetResource();
		if (!obj)
			return;

		BaseContainer container = obj.ToBaseContainer();
		if (!container)
			return;

		SCR_EditorAttributeList birdList = SCR_EditorAttributeList.Cast(BaseContainerTools.CreateInstanceFromContainer(container));
		if (!birdList)
			return;

		m_AttributeLists.Insert(birdList);
		birdList.InsertAllAttributes(m_aAttributes);
	}
}

//------------------------------------------------------------------------------------------------
//! Appends all 13 bird flock modules to the Game Master Systems browser cleanly without overriding base Systems.conf
modded class SCR_PlacingEditorComponentClass
{
	protected static const ResourceName GZ_BIRD_PLACEABLES_CONFIG = "{6B307E4C90A62921}Configs/Editor/PlaceableEntities/Systems/GZ_Birds.conf";

	void SCR_PlacingEditorComponentClass(IEntityComponentSource componentSource, IEntitySource parentSource, IEntitySource prefabSource)
	{
		if (!m_Registries || m_Registries.IsEmpty())
			return;

		Resource res = Resource.Load(GZ_BIRD_PLACEABLES_CONFIG);
		if (!res || !res.IsValid())
			return;

		BaseResourceObject obj = res.GetResource();
		if (!obj)
			return;

		BaseContainer container = obj.ToBaseContainer();
		if (!container)
			return;

		SCR_PlaceableEntitiesRegistry birdRegistry = SCR_PlaceableEntitiesRegistry.Cast(BaseContainerTools.CreateInstanceFromContainer(container));
		if (!birdRegistry)
			return;

		array<ResourceName> prefabs = birdRegistry.GetPrefabs();
		if (!prefabs || prefabs.IsEmpty())
			return;

		m_Registries.Insert(birdRegistry);
		m_aIndexes.Insert(m_iPrefabCount);
		m_iPrefabCount += prefabs.Count();
	}
}

//------------------------------------------------------------------------------------------------
//! Shows the species preview picture directly on the 3D Game Master world/map icon for bird flocks
modded class SCR_CustomEditableEntityUIComponent
{
	protected Widget m_wGZ_BorderBg;
	protected bool m_bGZ_Applied;

	override void OnInit(SCR_EditableEntityComponent entity, SCR_UIInfo info, SCR_EditableEntityBaseSlotUIComponent slot)
	{
		super.OnInit(entity, info, slot);

		Widget root = GetWidget();
		if (m_wGZ_BorderBg)
		{
			m_wGZ_BorderBg.RemoveFromHierarchy();
			m_wGZ_BorderBg = null;
		}
		else if (root)
		{
			Widget staleBg = root.FindAnyWidget("GZ_BirdBorderBg");
			if (staleBg)
				staleBg.RemoveFromHierarchy();
		}

		// If this pooled icon slot previously displayed a bird flock, restore vanilla chrome before returning
		if (m_bGZ_Applied && root)
		{
			Widget prevBcg = root.FindAnyWidget("Bcg");
			if (prevBcg)
				prevBcg.SetVisible(true);
			Widget prevFrame = root.FindAnyWidget("Frame");
			if (prevFrame)
				prevFrame.SetVisible(true);
			m_bGZ_Applied = false;
		}

		// Only replace the 3D world / map / tooltip icon for live placed bird flock entities
		// (leave Content Browser asset card badges where entity == null untouched)
		if (!entity || !info || !root)
			return;

		IEntity owner = entity.GetOwner();
		if (!owner || !GZ_BirdFlock.Cast(owner))
			return;

		SCR_EditableEntityUIInfo eInfo = SCR_EditableEntityUIInfo.Cast(info);
		if (!eInfo)
			return;

		ResourceName previewImg = eInfo.GetImage();
		if (previewImg.IsEmpty())
			return;

		ImageWidget iconWidget = ImageWidget.Cast(root.FindAnyWidget(m_sIconWidgetName));
		if (!iconWidget)
			return;

		// Hide the vanilla grey system diamond so the full-color 4:3 bird portrait reads cleanly
		Widget bcg = root.FindAnyWidget("Bcg");
		if (bcg)
			bcg.SetVisible(false);
		Widget frame = root.FindAnyWidget("Frame");
		if (frame)
			frame.SetVisible(false);

		// Add a crisp 2px dark backing border sized to 4:3 behind the portrait
		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (ws)
		{
			ImageWidget borderBg = ImageWidget.Cast(ws.CreateWidget(
				WidgetType.ImageWidgetTypeID,
				WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS | WidgetFlags.BLEND,
				Color.FromInt(ARGB(235, 16, 20, 26)),
				0,
				root
			));
			if (borderBg)
			{
				borderBg.SetName("GZ_BirdBorderBg");
				FrameSlot.SetAnchorMin(borderBg, 0, 0);
				FrameSlot.SetAnchorMax(borderBg, 1, 1);
				FrameSlot.SetOffsets(borderBg, -12, -2, -12, -2);
				m_wGZ_BorderBg = borderBg;
			}
		}

		// Render the species preview tile at full brightness in 4:3 framing
		iconWidget.SetZOrder(1);
		iconWidget.LoadImageTexture(0, previewImg);
		iconWidget.SetImage(0);
		iconWidget.SetFlags(WidgetFlags.VISIBLE | WidgetFlags.STRETCH | WidgetFlags.BLEND);
		iconWidget.SetColor(Color.FromInt(Color.WHITE));
		FrameSlot.SetAnchorMin(iconWidget, 0, 0);
		FrameSlot.SetAnchorMax(iconWidget, 1, 1);
		FrameSlot.SetOffsets(iconWidget, -10, 0, -10, 0);
		m_bGZ_Applied = true;
	}
}

//------------------------------------------------------------------------------------------------
//! Ensures Game Master hover tooltips on bird flock modules display the species 4:3 preview picture
modded class SCR_EntityTooltipEditorUIComponent
{
	override bool SetTooltip(SCR_UIInfo info, Managed instance = null)
	{
		bool ok = super.SetTooltip(info, instance);
		if (!ok || !info)
			return ok;

		SCR_EditableEntityComponent entity = SCR_EditableEntityComponent.Cast(instance);
		if (!entity || !entity.GetOwner() || !GZ_BirdFlock.Cast(entity.GetOwner()))
			return ok;

		SCR_EditableEntityUIInfo eInfo = SCR_EditableEntityUIInfo.Cast(info);
		if (!eInfo || eInfo.GetImage().IsEmpty())
			return ok;

		Widget root = GetWidget();
		if (!root)
			return ok;

		ImageWidget imageWidget = ImageWidget.Cast(root.FindAnyWidget(m_sImageWidgetName));
		if (imageWidget && imageWidget.LoadImageTexture(0, eInfo.GetImage()))
		{
			imageWidget.SetImage(0);
			imageWidget.SetVisible(true);

			Widget imageOverlay = root.FindAnyWidget(m_sImageOverlayWidgetName);
			if (imageOverlay)
				imageOverlay.SetVisible(true);
		}
		return ok;
	}
}

//------------------------------------------------------------------------------------------------
//! Displays the flock species name, preview picture, and description in the GM double-click properties dialog
modded class SCR_AttributesEditorUIComponent
{
	protected Widget m_wGZ_BirdCard;

	override void InitWidget(array<ResourceName> categoryConfigs, array<ref SCR_EditorAttributeCategory> categories)
	{
		super.InitWidget(categoryConfigs, categories);
		GZ_ApplyBirdFlockHeader();
	}

	//------------------------------------------------------------------------------------------------
	protected void GZ_ClearBirdFlockCard()
	{
		if (m_wGZ_BirdCard)
		{
			m_wGZ_BirdCard.RemoveFromHierarchy();
			m_wGZ_BirdCard = null;
		}
		else
		{
			Widget root = GetWidget();
			if (root)
			{
				Widget staleCard = root.FindAnyWidget("GZ_BirdFlockCard");
				if (staleCard)
					staleCard.RemoveFromHierarchy();
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void GZ_ApplyBirdFlockHeader()
	{
		GZ_ClearBirdFlockCard();

		if (!m_AttributesManager)
			return;

		array<Managed> editedItems = {};
		int count = m_AttributesManager.GetEditedItems(editedItems);
		if (count <= 0)
			return;

		SCR_EditableEntityComponent firstBirdEntity;
		bool sameSpecies = true;
		string firstName = string.Empty;

		foreach (Managed item : editedItems)
		{
			SCR_EditableEntityComponent editable = SCR_EditableEntityComponent.Cast(item);
			if (!editable || !editable.GetOwner() || !GZ_BirdFlock.Cast(editable.GetOwner()))
				return; // Not purely bird flock module(s) — leave vanilla header untouched

			string dn = editable.GetDisplayName();
			if (!firstBirdEntity)
			{
				firstBirdEntity = editable;
				firstName = dn;
			}
			else if (dn != firstName)
			{
				sameSpecies = false;
			}
		}

		if (!firstBirdEntity)
			return;

		SCR_EditableEntityUIInfo eInfo = SCR_EditableEntityUIInfo.Cast(firstBirdEntity.GetInfo());
		Widget root = GetWidget();
		if (!root)
			return;

		// Build clear header title
		string headerTitle;
		if (count == 1)
			headerTitle = firstName;
		else if (sameSpecies)
			headerTitle = string.Format("%1  <color rgba=\"226,168,79,255\">%2x</color>", firstName, count);
		else
			headerTitle = string.Format("Bird Flocks  <color rgba=\"226,168,79,255\">%1x</color>", count);

		// 1. Hide vanilla fallback "Editing: Scenario properties" TitlePage widget
		Widget titlePage = root.FindAnyWidget("TitlePage");
		if (titlePage)
			titlePage.SetVisible(false);

		// 2. Populate dialog title bar (PlatformImage + PlayerName inside TitlesHolder)
		ResourceName previewImg;
		if (eInfo)
			previewImg = eInfo.GetImage();

		if (m_PlatformImageWidget && !previewImg.IsEmpty() && sameSpecies)
		{
			if (m_PlatformImageWidget.LoadImageTexture(0, previewImg))
			{
				m_PlatformImageWidget.SetImage(0);
				m_PlatformImageWidget.SetFlags(WidgetFlags.VISIBLE | WidgetFlags.STRETCH | WidgetFlags.BLEND);
				m_PlatformImageWidget.SetColor(Color.FromInt(Color.WHITE));
				m_PlatformImageWidget.SetSize(60, 45);
				LayoutSlot.SetPadding(m_PlatformImageWidget, 8, 2, 12, 2);
				m_PlatformImageWidget.SetVisible(true);
			}
		}

		if (m_PlayerNameWidget)
		{
			m_PlayerNameWidget.SetText(headerTitle);
			LayoutSlot.SetPadding(m_PlayerNameWidget, 4, 4, 8, 0);
			m_PlayerNameWidget.SetVisible(true);
		}

		// 3. Add a sleek flock overview card (144x108 bird+nest photo + species name & description)
		//    inside AttributeDescriptionHolder so the species is unmistakable while tuning sliders
		Widget descHolder = root.FindAnyWidget("AttributeDescriptionHolder");
		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (!descHolder || !ws)
			return;

		OverlayWidget card = OverlayWidget.Cast(ws.CreateWidget(
			WidgetType.OverlayWidgetTypeID,
			WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS,
			Color.FromInt(Color.WHITE),
			0,
			descHolder
		));
		if (!card)
			return;

		card.SetName("GZ_BirdFlockCard");
		m_wGZ_BirdCard = card;
		LayoutSlot.SetPadding(card, 0, 4, 0, 6);

		// Dark subtle translucent card backdrop
		ImageWidget cardBg = ImageWidget.Cast(ws.CreateWidget(
			WidgetType.ImageWidgetTypeID,
			WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS | WidgetFlags.BLEND,
			Color.FromInt(ARGB(210, 14, 18, 22)),
			0,
			card
		));
		if (cardBg)
		{
			OverlaySlot.SetHorizontalAlign(cardBg, LayoutHorizontalAlign.Stretch);
			OverlaySlot.SetVerticalAlign(cardBg, LayoutVerticalAlign.Stretch);
		}

		HorizontalLayoutWidget row = HorizontalLayoutWidget.Cast(ws.CreateWidget(
			WidgetType.HorizontalLayoutWidgetTypeID,
			WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS,
			Color.FromInt(Color.WHITE),
			1,
			card
		));
		if (!row)
			return;

		OverlaySlot.SetHorizontalAlign(row, LayoutHorizontalAlign.Stretch);
		OverlaySlot.SetVerticalAlign(row, LayoutVerticalAlign.Center);
		OverlaySlot.SetPadding(row, 10, 8, 14, 8);

		// Left: crisp 144x108 (4:3) bird & nest preview portrait
		if (!previewImg.IsEmpty() && sameSpecies)
		{
			ImageWidget thumb = ImageWidget.Cast(ws.CreateWidget(
				WidgetType.ImageWidgetTypeID,
				WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS | WidgetFlags.STRETCH | WidgetFlags.BLEND,
				Color.FromInt(Color.WHITE),
				0,
				row
			));
			if (thumb && thumb.LoadImageTexture(0, previewImg))
			{
				thumb.SetImage(0);
				thumb.SetSize(144, 108);
				LayoutSlot.SetVerticalAlign(thumb, LayoutVerticalAlign.Center);
				LayoutSlot.SetPadding(thumb, 0, 0, 16, 0);
			}
		}

		// Right: species title + description
		VerticalLayoutWidget textCol = VerticalLayoutWidget.Cast(ws.CreateWidget(
			WidgetType.VerticalLayoutWidgetTypeID,
			WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS,
			Color.FromInt(Color.WHITE),
			1,
			row
		));
		if (!textCol)
			return;

		LayoutSlot.SetSizeMode(textCol, LayoutSizeMode.Fill);
		LayoutSlot.SetVerticalAlign(textCol, LayoutVerticalAlign.Center);

		RichTextWidget nameLabel = RichTextWidget.Cast(ws.CreateWidget(
			WidgetType.RichTextWidgetTypeID,
			WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS,
			Color.FromInt(Color.WHITE),
			0,
			textCol
		));
		if (nameLabel)
		{
			nameLabel.SetExactFontSize(26);
			nameLabel.SetText(headerTitle);
			LayoutSlot.SetPadding(nameLabel, 0, 0, 0, 4);
		}

		string descText;
		if (eInfo && sameSpecies)
			descText = eInfo.GetDescription();
		else
			descText = "Adjust bird count, roaming territory, home nests, shyness, call frequency, and flight style for the selected flocks.";

		RichTextWidget descLabel = RichTextWidget.Cast(ws.CreateWidget(
			WidgetType.RichTextWidgetTypeID,
			WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS,
			Color.FromInt(ARGB(235, 205, 212, 220)),
			1,
			textCol
		));
		if (descLabel)
		{
			descLabel.SetExactFontSize(18);
			descLabel.SetText(descText);
		}
	}
}
