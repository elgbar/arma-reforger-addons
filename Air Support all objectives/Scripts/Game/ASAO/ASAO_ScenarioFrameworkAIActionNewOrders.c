//! Gives a squad that is already spawned new orders: it drops its current waypoints and follows the listed ones instead.
//! Vanilla only hands out waypoints when the squad spawns.
[BaseContainerProps(), SCR_ContainerAIActionTitle()]
class ASAO_ScenarioFrameworkAIActionNewOrders : SCR_ScenarioFrameworkAIAction
{
	[Attribute(desc: "Names of the SlotWaypoints to follow, in this order. They have to be spawned already.")]
	ref array<string> m_aWaypointSlots;

	//------------------------------------------------------------------------------------------------
	override void OnActivate()
	{
		super.OnActivate();

		array<AIWaypoint> newWaypoints = {};
		foreach (string slotName : m_aWaypointSlots)
		{
			IEntity slotEntity = GetGame().GetWorld().FindEntityByName(slotName);
			if (!slotEntity)
				continue;

			SCR_ScenarioFrameworkSlotWaypoint slot = SCR_ScenarioFrameworkSlotWaypoint.Cast(slotEntity.FindComponent(SCR_ScenarioFrameworkSlotWaypoint));
			if (!slot)
				continue;

			AIWaypoint waypoint = AIWaypoint.Cast(slot.GetSpawnedEntity());
			if (waypoint)
				newWaypoints.Insert(waypoint);
		}

		if (newWaypoints.IsEmpty())
		{
			Print("ASAO: No spawned waypoints found, the squad keeps its old orders.", LogLevel.ERROR);
			return;
		}

		array<AIWaypoint> oldWaypoints = {};
		m_AIGroup.GetWaypoints(oldWaypoints);
		foreach (AIWaypoint waypoint : oldWaypoints)
		{
			m_AIGroup.RemoveWaypoint(waypoint);
		}

		foreach (AIWaypoint waypoint : newWaypoints)
		{
			m_AIGroup.AddWaypoint(waypoint);
		}
	}
}
