//! Executes actions once each time something passes a trigger.
//! A trigger that is not limited to one activation activates again and again while something is inside, and again for every vehicle of a convoy.
//! So this waits until nothing has been inside for a while before it executes the actions again.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionOncePerPass : SCR_ScenarioFrameworkActionBase
{
	[Attribute(defvalue: "120", desc: "The trigger must have been empty for this long before the next visit counts as a new pass, in seconds", params: "0 inf 1")]
	int m_iQuietTime;

	[Attribute(desc: "Actions to execute on each pass")]
	ref array<ref SCR_ScenarioFrameworkActionBase> m_aActions;

	protected bool m_bPassedBefore;
	protected float m_fLastInsideTime;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		// The trigger reports no entity when something leaves
		if (!object)
			return;

		float now = GetGame().GetWorld().GetWorldTime();
		bool newPass = !m_bPassedBefore || now - m_fLastInsideTime > m_iQuietTime * 1000;
		m_bPassedBefore = true;
		m_fLastInsideTime = now;

		if (!newPass || !CanActivate())
			return;

		Print(string.Format("ASAO: New pass at %1", object.GetOrigin()), LogLevel.NORMAL);
		foreach (SCR_ScenarioFrameworkActionBase action : m_aActions)
		{
			action.OnActivate(object);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void RestoreToDefault()
	{
		super.RestoreToDefault();

		m_bPassedBefore = false;
		foreach (SCR_ScenarioFrameworkActionBase action : m_aActions)
		{
			action.RestoreToDefault();
		}
	}

	//------------------------------------------------------------------------------------------------
	override array<ref SCR_ScenarioFrameworkActionBase> GetSubActions()
	{
		return m_aActions;
	}
}
