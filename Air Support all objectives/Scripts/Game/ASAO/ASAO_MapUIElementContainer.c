//! Fixes two vanilla problems with the task icons on the map.
//! 1. The open map only has icons for the tasks that were visible when it was opened. A hidden task that became visible later got no icon until the map was closed and opened again.
//! 2. Tasks at the same place had their icons on top of each other, so only one of them could be seen. They are now in a row, in the order they were given.
modded class SCR_MapUIElementContainer
{
	//! Tasks this close to each other are at the same place, in metres
	protected static const float ASAO_SAME_PLACE_RADIUS = 50;

	//! Distance between two icons in a row. The icons are 64 wide.
	protected static const float ASAO_ROW_SPACING = 60;

	//! Distance between an icon and its name, which is shown to the right of it. Same as in TaskMap.layout.
	protected static const float ASAO_NAME_PADDING = -10;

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
	override protected void UpdateIcons()
	{
		super.UpdateIcons();

		if (!m_TaskSystem)
			return;

		map<SCR_Task, SCR_TaskMapUIComponent> icons = new map<SCR_Task, SCR_TaskMapUIComponent>();
		foreach (Widget widget, SCR_MapUIElement element : m_mIcons)
		{
			SCR_TaskMapUIComponent icon = SCR_TaskMapUIComponent.Cast(element);
			if (widget && icon && icon.GetTask() && m_TaskSystem.IsTaskVisibleOnMap(icon.GetTask()))
				icons.Set(icon.GetTask(), icon);
		}

		// The task system has the tasks in the order they were given, so the icons keep their places when a task is done
		array<SCR_Task> tasks = {};
		m_TaskSystem.GetTasks(tasks);

		array<ref array<SCR_TaskMapUIComponent>> rows = {};
		foreach (SCR_Task task : tasks)
		{
			SCR_TaskMapUIComponent icon = icons.Get(task);
			if (!icon)
				continue;

			array<SCR_TaskMapUIComponent> row = ASAO_FindRow(rows, icon);
			if (row)
				row.Insert(icon);
			else
				rows.Insert({icon});
		}

		foreach (array<SCR_TaskMapUIComponent> row : rows)
		{
			ASAO_ArrangeRow(row);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return the icons that the given icon would cover, or null if it has its place for itself
	protected array<SCR_TaskMapUIComponent> ASAO_FindRow(notnull array<ref array<SCR_TaskMapUIComponent>> rows, notnull SCR_TaskMapUIComponent icon)
	{
		foreach (array<SCR_TaskMapUIComponent> row : rows)
		{
			if (vector.DistanceXZ(row[0].GetPos(), icon.GetPos()) > ASAO_SAME_PLACE_RADIUS)
				continue;

			float distanceX = FrameSlot.GetPosX(row[0].GetRoot()) - FrameSlot.GetPosX(icon.GetRoot());
			float distanceY = FrameSlot.GetPosY(row[0].GetRoot()) - FrameSlot.GetPosY(icon.GetRoot());
			if (Math.AbsFloat(distanceX) < ASAO_ROW_SPACING && Math.AbsFloat(distanceY) < ASAO_ROW_SPACING)
				return row;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Places the icons next to each other. The first one stays at the place of its task and the others follow to the right.
	protected void ASAO_ArrangeRow(notnull array<SCR_TaskMapUIComponent> row)
	{
		float x = FrameSlot.GetPosX(row[0].GetRoot());
		float y = FrameSlot.GetPosY(row[0].GetRoot());
		int last = row.Count() - 1;

		foreach (int i, SCR_TaskMapUIComponent icon : row)
		{
			if (i > 0)
				FrameSlot.SetPos(icon.GetRoot(), x + i * ASAO_ROW_SPACING, y);

			// The name comes after the last icon, otherwise it would cover the icons to the right
			Widget name = icon.GetRoot().FindAnyWidget("m_wTaskTitleButton");
			if (name)
				AlignableSlot.SetPadding(name, ASAO_NAME_PADDING + (last - i) * ASAO_ROW_SPACING, 0, 0, 0);
		}
	}
}
