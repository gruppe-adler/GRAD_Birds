//------------------------------------------------------------------------------------------------
//! Game Master right-click on a flock: "Bird follow cam". The view sits behind one bird,
//! Q and E jump to the previous or next bird, and the same entry hands the view back.
//! Local on the Game Master's machine, like the Workbench checkbox it replaces
class GZ_BirdFollowCamContextAction : SCR_BaseContextAction
{
	protected ref SCR_UIInfo m_BirdCamInfo;

	//------------------------------------------------------------------------------------------------
	override SCR_UIInfo GetInfo()
	{
		if (!m_BirdCamInfo)
			m_BirdCamInfo = SCR_UIInfo.CreateInfo("Bird follow cam", "The view sits behind one bird; Q and E jump to the previous or next bird. The same entry hands the view back.", "{6B30310C72F575D1}UI/Textures/Editor/EditableEntities/Systems/GZ_EditableEntity_Birds.edds");
		return m_BirdCamInfo;
	}

	//------------------------------------------------------------------------------------------------
	//! The flock under the cursor, or the first selected one
	protected GZ_BirdFlock FlockOf(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities)
	{
		if (hoveredEntity)
		{
			GZ_BirdFlock flock = GZ_BirdFlock.Cast(hoveredEntity.GetOwner());
			if (flock)
				return flock;
		}
		foreach (SCR_EditableEntityComponent entity : selectedEntities)
		{
			if (!entity)
				continue;
			GZ_BirdFlock flock = GZ_BirdFlock.Cast(entity.GetOwner());
			if (flock)
				return flock;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShown(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags)
	{
		return FlockOf(hoveredEntity, selectedEntities) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformed(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags)
	{
		return FlockOf(hoveredEntity, selectedEntities) != null;
	}

	//------------------------------------------------------------------------------------------------
	override void Perform(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags, int param = -1)
	{
		GZ_BirdFlock flock = FlockOf(hoveredEntity, selectedEntities);
		if (flock)
			flock.ToggleFollowCam();
	}
}

//------------------------------------------------------------------------------------------------
//! Every Game Master context menu also offers the bird follow cam when it sits on a flock
modded class SCR_ContextActionsEditorComponent
{
	protected static ref GZ_BirdFollowCamContextAction s_BirdFollowCamAction;

	//------------------------------------------------------------------------------------------------
	override int GetActions(out notnull array<SCR_BaseEditorAction> actions)
	{
		int count = super.GetActions(actions);
		if (!s_BirdFollowCamAction)
			s_BirdFollowCamAction = new GZ_BirdFollowCamContextAction();
		actions.Insert(s_BirdFollowCamAction);
		return count + 1;
	}
}

//------------------------------------------------------------------------------------------------
//! While the follow cam rides the GM editor camera, the flock keeps that camera's input
//! context alive, so the mouse drag and the wheel still reach it; the name lives here
modded class SCR_ManualCamera
{
	string GZ_GetActionContextName()
	{
		return m_sActionContext;
	}
}
