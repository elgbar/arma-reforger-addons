//! Picks a new random waiting time for two vehicles that wait at the same place.
//! The last one waits longer than the first one, so that they always leave in the same order and with some distance.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionRandomWait : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Name of the SlotWaypoint where the vehicle that leaves first waits")]
	string m_sFirstWaypointSlot;

	[Attribute(desc: "Name of the SlotWaypoint where the vehicle that leaves last waits")]
	string m_sLastWaypointSlot;

	[Attribute(defvalue: "180", desc: "Shortest wait, in seconds", params: "0 inf 1")]
	int m_iMinTime;

	[Attribute(defvalue: "360", desc: "Longest wait, in seconds", params: "0 inf 1")]
	int m_iMaxTime;

	[Attribute(defvalue: "90", desc: "How much longer the last vehicle waits than the first one, in seconds", params: "0 inf 1")]
	int m_iExtraTime;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		int time = Math.RandomIntInclusive(m_iMinTime, Math.Max(m_iMinTime, m_iMaxTime - m_iExtraTime));
		SetWaitingTime(m_sFirstWaypointSlot, time);
		SetWaitingTime(m_sLastWaypointSlot, time + m_iExtraTime);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetWaitingTime(string slotName, int time)
	{
		IEntity slotEntity = GetGame().GetWorld().FindEntityByName(slotName);
		if (!slotEntity)
			return;

		SCR_ScenarioFrameworkLayerBase slot = SCR_ScenarioFrameworkLayerBase.Cast(slotEntity.FindComponent(SCR_ScenarioFrameworkLayerBase));
		if (!slot)
			return;

		SCR_TimedWaypoint waypoint = SCR_TimedWaypoint.Cast(slot.GetSpawnedEntity());
		if (!waypoint)
			return;

		waypoint.SetHoldingTime(time);
		Print(string.Format("ASAO: %1 now lasts %2 seconds", slotName, time), LogLevel.NORMAL);
	}
}
