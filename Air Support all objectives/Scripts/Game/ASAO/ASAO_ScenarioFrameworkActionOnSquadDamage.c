//! Reacts to damage to anyone in a group, also to members that appear later.
//! The game deletes the members of a group when the player is far away and creates new ones when the player returns.
//! The vanilla parent only knows the members that exist when it is activated.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionOnSquadDamage : SCR_ScenarioFrameworkActionOnDamage
{
	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		super.OnActivate(object);

		SCR_AIGroup group = SCR_AIGroup.Cast(m_Entity);
		if (!group)
			return;

		group.GetOnAgentAdded().Remove(OnMemberAdded);
		group.GetOnAgentAdded().Insert(OnMemberAdded);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMemberAdded(AIAgent member)
	{
		IEntity soldier = member.GetControlledEntity();
		if (soldier)
			SetupInvoker(soldier);
	}
}
