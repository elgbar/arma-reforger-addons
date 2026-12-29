//! Runs its actions once the whole group is dead.
//! The vanilla parent divides two integers, so its percentage drops to 0 as soon as one member is lost.
//! It also reacts to dormant groups, whose members are only removed because the player is far away.
[BaseContainerProps(), SCR_ContainerAIActionTitle()]
class ASAO_ScenarioFrameworkAIActionOnSquadLost : SCR_ScenarioFrameworkAIActionOnAgentCountChanged
{
	//------------------------------------------------------------------------------------------------
	override protected void Evaluate(SCR_AIGroup group, AIAgent child)
	{
		if (!group && child)
			group = SCR_AIGroup.Cast(child.GetParentGroup());

		if (!group || group.GetAgentsCount() > 0 || group.IsDormant())
			return;

		super.Evaluate(group, child);
	}
}
