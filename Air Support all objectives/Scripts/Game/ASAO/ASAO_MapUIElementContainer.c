//! Fixes two vanilla problems with the task icons on the map.
//! 1. The open map only has icons for the tasks that were visible when it was opened. A hidden task that became visible later got no icon until the map was closed and opened again.
//! 2. Tasks at the same place had their icons on top of each other, so only one of them could be seen. They are now stacked above each other, with the finished ones on top.
modded class SCR_MapUIElementContainer
{
	//! Tasks this close to each other are at the same place, in metres
	protected static const float ASAO_SAME_PLACE_RADIUS = 50;

	//! Distance between two stacked icons. The icons are 64 high.
	protected static const float ASAO_STACK_SPACING = 60;

	//------------------------------------------------------------------------------------------------
	override void OnMapOpen(MapConfiguration config)
	{
		super.OnMapOpen(config);

		SCR_Task.GetOnTaskUIVisibilityChanged().Insert(ASAO_OnTaskUIVisibilityChanged);
		SCR_Task.GetOnTaskStateChanged().Insert(ASAO_OnTaskStateChanged);
	}

	//------------------------------------------------------------------------------------------------
	override void OnMapClose(MapConfiguration config)
	{
		SCR_Task.GetOnTaskUIVisibilityChanged().Remove(ASAO_OnTaskUIVisibilityChanged);
		SCR_Task.GetOnTaskStateChanged().Remove(ASAO_OnTaskStateChanged);
		GetGame().GetCallqueue().Remove(OnTaskAdded);
		GetGame().GetCallqueue().Remove(UpdateIcons);

		super.OnMapClose(config);
	}

	//------------------------------------------------------------------------------------------------
	protected void ASAO_OnTaskUIVisibilityChanged(SCR_Task task, SCR_ETaskUIVisibility visibility)
	{
		if (!task || !m_TaskSystem)
			return;

		// The new icon listens to this same event, so it has to wait until the event is done. Tasks that already have an icon are skipped there.
		if (m_TaskSystem.IsTaskVisibleOnMap(task))
			GetGame().GetCallqueue().Call(OnTaskAdded, task);

		// The other icons at the same place have to make room or close the gap
		GetGame().GetCallqueue().Call(UpdateIcons);
	}

	//------------------------------------------------------------------------------------------------
	//! A task that is done moves up in its stack
	protected void ASAO_OnTaskStateChanged(SCR_Task task, SCR_ETaskState state)
	{
		GetGame().GetCallqueue().Call(UpdateIcons);
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateIcons()
	{
		super.UpdateIcons();

		if (!m_TaskSystem)
			return;

		array<SCR_TaskMapUIComponent> icons = {};
		array<SCR_TaskMapUIComponent> finishedIcons = {};
		foreach (Widget widget, SCR_MapUIElement element : m_mIcons)
		{
			SCR_TaskMapUIComponent icon = SCR_TaskMapUIComponent.Cast(element);
			if (!widget || !icon || !icon.GetTask() || !m_TaskSystem.IsTaskVisibleOnMap(icon.GetTask()))
				continue;

			if (ASAO_IsFinished(icon.GetTask()))
				finishedIcons.Insert(icon);
			else
				icons.Insert(icon);
		}

		icons.InsertAll(finishedIcons);

		array<ref array<SCR_TaskMapUIComponent>> stacks = {};
		foreach (SCR_TaskMapUIComponent icon : icons)
		{
			array<SCR_TaskMapUIComponent> stack = ASAO_FindStack(stacks, icon);
			if (stack)
				stack.Insert(icon);
			else
				stacks.Insert({icon});
		}

		foreach (array<SCR_TaskMapUIComponent> stack : stacks)
		{
			if (stack.Count() > 1)
				ASAO_SpreadStack(stack);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool ASAO_IsFinished(notnull SCR_Task task)
	{
		SCR_ETaskState state = task.GetTaskState();
		return state == SCR_ETaskState.COMPLETED || state == SCR_ETaskState.FAILED || state == SCR_ETaskState.CANCELLED;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the icons that the given icon would cover, or null if it has its place for itself
	protected array<SCR_TaskMapUIComponent> ASAO_FindStack(notnull array<ref array<SCR_TaskMapUIComponent>> stacks, notnull SCR_TaskMapUIComponent icon)
	{
		foreach (array<SCR_TaskMapUIComponent> stack : stacks)
		{
			if (vector.DistanceXZ(stack[0].GetPos(), icon.GetPos()) > ASAO_SAME_PLACE_RADIUS)
				continue;

			float distanceX = FrameSlot.GetPosX(stack[0].GetRoot()) - FrameSlot.GetPosX(icon.GetRoot());
			float distanceY = FrameSlot.GetPosY(stack[0].GetRoot()) - FrameSlot.GetPosY(icon.GetRoot());
			if (Math.AbsFloat(distanceX) < ASAO_STACK_SPACING && Math.AbsFloat(distanceY) < ASAO_STACK_SPACING)
				return stack;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Places the icons above each other. The first one stays at the place of its task.
	protected void ASAO_SpreadStack(notnull array<SCR_TaskMapUIComponent> stack)
	{
		float x = FrameSlot.GetPosX(stack[0].GetRoot());
		float y = FrameSlot.GetPosY(stack[0].GetRoot());

		foreach (int i, SCR_TaskMapUIComponent icon : stack)
		{
			FrameSlot.SetPos(icon.GetRoot(), x, y - i * ASAO_STACK_SPACING);
		}
	}
}
