//! Waits until everyone it watches is far enough from a place, then runs its actions once.
//! Use it to build something out of sight.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionWaitUntilAway : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "The place to measure from")]
	ref SCR_ScenarioFrameworkGet m_Place;

	[Attribute(desc: "Who has to be away from the place. Entities that do not exist at the moment are skipped.")]
	ref SCR_ScenarioFrameworkGetArrayOfEntities m_Watched;

	[Attribute(defvalue: "750", desc: "How far away they have to be, in metres", params: "0 inf 1")]
	float m_fDistance;

	[Attribute(desc: "What to do once they are away")]
	ref array<ref SCR_ScenarioFrameworkActionBase> m_aActions;

	protected static const int CHECK_INTERVAL_MS = 2000;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		if (!m_Watched || !GetPlace())
		{
			Print(string.Format("ScenarioFramework Action: Action %1 has nobody to watch or no place to measure from. It won't do anything.", this), LogLevel.ERROR);
			return;
		}

		m_Entity = object;

		ScriptCallQueue queue = SCR_ScenarioFrameworkSystem.GetCallQueuePausable();
		queue.Remove(CheckDistance);
		queue.CallLater(CheckDistance, CHECK_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckDistance()
	{
		if (!IsEveryoneAway())
			return;

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(CheckDistance);

		foreach (SCR_ScenarioFrameworkActionBase action : m_aActions)
		{
			action.OnActivate(m_Entity);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsEveryoneAway()
	{
		IEntity place = GetPlace();
		if (!place)
			return false;

		SCR_ScenarioFrameworkParam<array<IEntity>> watched = SCR_ScenarioFrameworkParam<array<IEntity>>.Cast(m_Watched.Get());
		if (!watched || watched.GetValue().IsEmpty())
			return false;

		foreach (IEntity entity : watched.GetValue())
		{
			if (vector.Distance(entity.GetOrigin(), place.GetOrigin()) < m_fDistance)
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity GetPlace()
	{
		if (!m_Place)
			return null;

		SCR_ScenarioFrameworkParam<IEntity> place = SCR_ScenarioFrameworkParam<IEntity>.Cast(m_Place.Get());
		if (!place)
			return null;

		return place.GetValue();
	}

	//------------------------------------------------------------------------------------------------
	override array<ref SCR_ScenarioFrameworkActionBase> GetSubActions()
	{
		return m_aActions;
	}

	//------------------------------------------------------------------------------------------------
	override void RestoreToDefault()
	{
		super.RestoreToDefault();

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(CheckDistance);
	}
}
