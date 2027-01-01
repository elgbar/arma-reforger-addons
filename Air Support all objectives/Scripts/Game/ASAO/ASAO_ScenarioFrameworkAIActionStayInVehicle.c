//! Keeps a crew in its vehicle when it gets stuck, it tries to drive on instead.
//! The game orders everybody out as soon as a vehicle is stuck for a while. The crew still leaves a burning or broken vehicle.
//! It can also do the opposite, and make a group leave its vehicles for good.
[BaseContainerProps(), SCR_ContainerAIActionTitle()]
class ASAO_ScenarioFrameworkAIActionStayInVehicle : SCR_ScenarioFrameworkAIAction
{
	[Attribute("1", desc: "If unchecked, everybody gets out at once and the group does not use its vehicles any more")]
	bool m_bStay;

	protected SCR_AIGroupUtilityComponent m_Utility;

	//------------------------------------------------------------------------------------------------
	override void OnActivate()
	{
		super.OnActivate();

		m_Utility = SCR_AIGroupUtilityComponent.Cast(m_AIGroup.FindComponent(SCR_AIGroupUtilityComponent));
		if (!m_Utility)
			return;

		if (!m_bStay)
		{
			LeaveVehicles();
			return;
		}

		// An old order to guard a place would send everybody out again
		m_Utility.SetStateAllActionsOfType(SCR_AIDefendActivity, EAIActionState.FAILED);

		m_Utility.GetOnMoveFailed().Remove(OnMoveFailed);
		m_Utility.GetOnMoveFailed().Insert(OnMoveFailed);
	}

	//------------------------------------------------------------------------------------------------
	//! The game keeps the vehicles of a group until everybody is out, and its next order to move sends the group back to them.
	//! An unconscious soldier never gets out by himself.
	protected void LeaveVehicles()
	{
		array<AIAgent> agents = {};
		m_AIGroup.GetAgents(agents);
		foreach (AIAgent agent : agents)
		{
			ChimeraCharacter soldier = ChimeraCharacter.Cast(agent.GetControlledEntity());
			if (soldier && soldier.IsInVehicle())
				soldier.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, false);
		}

		array<ref SCR_AIGroupVehicle> vehicles = {};
		m_Utility.m_VehicleMgr.GetAllVehicles(vehicles);
		foreach (SCR_AIGroupVehicle vehicle : vehicles)
			m_Utility.RemoveUsableVehicle(vehicle.GetVehicleUsageComponent());
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMoveFailed(int moveResult, IEntity vehicleUsed, bool isWaypointRelated, vector moveLocation)
	{
		// The game adds the order to get out right after this call
		if (vehicleUsed)
			GetGame().GetCallqueue().CallLater(CancelGetOut);
	}

	//------------------------------------------------------------------------------------------------
	protected void CancelGetOut()
	{
		if (m_Utility)
			m_Utility.SetStateAllActionsOfType(SCR_AIGetOutActivity, EAIActionState.FAILED);
	}
}
