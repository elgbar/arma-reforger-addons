//! Lets the door gunners join the player's squad, so that they follow orders such as Hold Fire.
//! Vanilla tries it only once, when the gunners spawn. The player has no squad yet at that moment, so they were left out of it and ignored every order.
[BaseContainerProps(), SCR_ContainerAIActionTitle()]
modded class SCR_ScenarioFrameworkAIActionJoinGroup
{
	protected static const int ASAO_RETRY_INTERVAL_MS = 1000;

	//------------------------------------------------------------------------------------------------
	override void OnActivate()
	{
		if (m_Getter || m_iPlayerId <= 0 || ASAO_IsPlayerSquadReady())
		{
			super.OnActivate();
			return;
		}

		ScriptCallQueue queue = SCR_ScenarioFrameworkSystem.GetCallQueuePausable();
		queue.Remove(ASAO_JoinWhenReady);
		queue.CallLater(ASAO_JoinWhenReady, ASAO_RETRY_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void ASAO_JoinWhenReady()
	{
		// The group is deleted when its last member dies, then there is nobody left who could join
		if (m_AIGroup && !ASAO_IsPlayerSquadReady())
			return;

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(ASAO_JoinWhenReady);
		if (!m_AIGroup)
			return;

		OnActivate();
		Print(string.Format("ASAO: Crew member joined the squad of player %1", m_iPlayerId));
	}

	//------------------------------------------------------------------------------------------------
	//! The AI members of a player's squad are in its slave group, and only the squad leader can add them
	protected bool ASAO_IsPlayerSquadReady()
	{
		SCR_PlayerControllerGroupComponent groupController = SCR_PlayerControllerGroupComponent.GetPlayerControllerComponent(m_iPlayerId);
		if (!groupController)
			return false;

		SCR_AIGroup squad = groupController.GetPlayersGroup();
		return squad && squad.GetSlave() && squad.IsPlayerLeader(m_iPlayerId);
	}
}
