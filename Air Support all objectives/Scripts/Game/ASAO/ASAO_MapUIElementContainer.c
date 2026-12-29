//! Fixes a vanilla gap: the open map only has icons for the tasks that were visible when it was opened.
//! A hidden task that became visible later got no icon until the map was closed and opened again.
modded class SCR_MapUIElementContainer
{
	//------------------------------------------------------------------------------------------------
	override void OnMapOpen(MapConfiguration config)
	{
		super.OnMapOpen(config);

		SCR_Task.GetOnTaskUIVisibilityChanged().Insert(ASAO_OnTaskUIVisibilityChanged);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMapClose(MapConfiguration config)
	{
		SCR_Task.GetOnTaskUIVisibilityChanged().Remove(ASAO_OnTaskUIVisibilityChanged);
		GetGame().GetCallqueue().Remove(OnTaskAdded);

		super.OnMapClose(config);
	}

	//------------------------------------------------------------------------------------------------
	protected void ASAO_OnTaskUIVisibilityChanged(SCR_Task task, SCR_ETaskUIVisibility visibility)
	{
		if (!task || !m_TaskSystem || !m_TaskSystem.IsTaskVisibleOnMap(task))
			return;

		// The new icon listens to this same event, so it has to wait until the event is done. Tasks that already have an icon are skipped there.
		GetGame().GetCallqueue().Call(OnTaskAdded, task);
	}
}
