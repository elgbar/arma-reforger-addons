//! Lets the group join the squad of a player as soon as the player has one, so that they follow orders such as Hold Fire.
//! The normal action tries it only once. The door gunners spawn before the player has a squad, so they would be left out of it.
[BaseContainerProps(), SCR_ContainerAIActionTitle()]
class ASAO_ScenarioFrameworkAIActionJoinPlayerSquad : SCR_ScenarioFrameworkAIActionJoinGroup
{
	protected static const int RETRY_INTERVAL_MS = 1000;

	//------------------------------------------------------------------------------------------------
	override void OnActivate()
	{
		if (IsPlayerSquadReady())
		{
			super.OnActivate();
			return;
		}

		ScriptCallQueue queue = SCR_ScenarioFrameworkSystem.GetCallQueuePausable();
		queue.Remove(JoinWhenReady);
		queue.CallLater(JoinWhenReady, RETRY_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void JoinWhenReady()
	{
		// The group is deleted when its last member dies, then there is nobody left who could join
		if (m_AIGroup && !IsPlayerSquadReady())
			return;

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(JoinWhenReady);
		if (!m_AIGroup)
			return;

		OnActivate();
		Print(string.Format("ASAO: Crew member joined the squad of player %1", m_iPlayerId));
	}

	//------------------------------------------------------------------------------------------------
	//! The AI members of a player's squad are in its slave group, and only the squad leader can add them
	protected bool IsPlayerSquadReady()
	{
		SCR_PlayerControllerGroupComponent groupController = SCR_PlayerControllerGroupComponent.GetPlayerControllerComponent(m_iPlayerId);
		if (!groupController)
			return false;

		SCR_AIGroup squad = groupController.GetPlayersGroup();
		return squad && squad.GetSlave() && squad.IsPlayerLeader(m_iPlayerId);
	}
}
