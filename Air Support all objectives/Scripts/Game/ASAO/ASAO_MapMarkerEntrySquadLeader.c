//! Fixes a vanilla null pointer exception when the player becomes squad leader.
//! The event is static, so an entry left over from an earlier world still receives it after its groups manager is gone.
[BaseContainerProps(), SCR_MapMarkerTitle()]
modded class SCR_MapMarkerEntrySquadLeader
{
	//------------------------------------------------------------------------------------------------
	override protected void OnPlayerLeaderChanged(int groupID, int playerId)
	{
		if (!m_GroupsManager)
			return;

		super.OnPlayerLeaderChanged(groupID, playerId);
	}
}
