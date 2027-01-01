//! Keeps a crew in its vehicle when it gets stuck, it tries to drive on instead.
//! The game orders everybody out as soon as a vehicle is stuck for a while. The crew still leaves a burning or broken vehicle.
[BaseContainerProps(), SCR_ContainerAIActionTitle()]
class ASAO_ScenarioFrameworkAIActionStayInVehicle : SCR_ScenarioFrameworkAIAction
{
	protected SCR_AIGroupUtilityComponent m_Utility;

	//------------------------------------------------------------------------------------------------
	override void OnActivate()
	{
		super.OnActivate();

		m_Utility = SCR_AIGroupUtilityComponent.Cast(m_AIGroup.FindComponent(SCR_AIGroupUtilityComponent));
		if (!m_Utility)
			return;

		m_Utility.GetOnMoveFailed().Remove(OnMoveFailed);
		m_Utility.GetOnMoveFailed().Insert(OnMoveFailed);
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
