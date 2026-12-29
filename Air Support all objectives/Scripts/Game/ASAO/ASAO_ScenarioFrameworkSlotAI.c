//! When the player leaves an area while its groups are still spawning, vanilla postpones the removal of the area until the last soldier has joined their group.
//! It then deletes the group while that soldier is still being added, which causes a NULL pointer exception in SCR_CallsignGroupComponent.
//! Here the group is removed one frame later instead.
modded class SCR_ScenarioFrameworkSlotAI
{
	protected bool m_bASAO_IsAddingAgent;

	//------------------------------------------------------------------------------------------------
	override void OnAgentAdded(AIAgent child)
	{
		m_bASAO_IsAddingAgent = true;
		super.OnAgentAdded(child);
		m_bASAO_IsAddingAgent = false;
	}

	//------------------------------------------------------------------------------------------------
	override void DynamicDespawn(SCR_ScenarioFrameworkLayerBase layer)
	{
		if (m_bASAO_IsAddingAgent)
		{
			SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Call(DynamicDespawn, layer);
			return;
		}

		super.DynamicDespawn(layer);
	}
}
