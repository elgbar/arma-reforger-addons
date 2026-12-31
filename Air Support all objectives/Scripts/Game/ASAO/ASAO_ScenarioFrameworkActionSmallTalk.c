//! Plays a conversation of the crew that has nothing to do with the mission.
//! It waits until nobody else speaks and no warning was given for a while. A warning ends it, see ASAO_ScenarioFrameworkActionStopSmallTalk.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionSmallTalk : SCR_ScenarioFrameworkActionVoiceOverPlaySequence
{
	protected static const int CHECK_INTERVAL_MS = 1000;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		SCR_VoiceoverSystem voiceoverSystem = SCR_VoiceoverSystem.GetInstance();
		if (!voiceoverSystem)
			return;

		if (!voiceoverSystem.ASAO_CanStartSmallTalk())
		{
			ScriptCallQueue queue = SCR_ScenarioFrameworkSystem.GetCallQueuePausable();
			queue.Remove(OnActivate);
			queue.CallLater(OnActivate, CHECK_INTERVAL_MS, false, object);
			return;
		}

		if (!AreSpeakersAlive())
			return;

		voiceoverSystem.ASAO_SetSmallTalk(m_sSequenceName);
		super.OnActivate(object);
	}

	//------------------------------------------------------------------------------------------------
	protected bool AreSpeakersAlive()
	{
		SCR_ScenarioFrameworkGetArrayOfEntities speakers = SCR_ScenarioFrameworkGetArrayOfEntities.Cast(m_ActorGetter);
		if (!speakers)
			return false;

		foreach (SCR_ScenarioFrameworkGet getter : speakers.m_aGetters)
		{
			SCR_ScenarioFrameworkParam<IEntity> wrapper = SCR_ScenarioFrameworkParam<IEntity>.Cast(getter.Get());
			if (!wrapper || !wrapper.GetValue())
				return false;

			SCR_DamageManagerComponent damageManager = SCR_DamageManagerComponent.GetDamageManager(wrapper.GetValue());
			if (!damageManager || damageManager.GetState() == EDamageState.DESTROYED)
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void RestoreToDefault()
	{
		super.RestoreToDefault();

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(OnActivate);
	}
}

//! Ends the small talk of the crew because something serious happened, and keeps new small talk away for a while.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionStopSmallTalk : SCR_ScenarioFrameworkActionBase
{
	[Attribute(defvalue: "60", desc: "How long the crew has no small talk after this, in seconds", params: "0 inf 1")]
	int m_iQuietTime;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		SCR_VoiceoverSystem voiceoverSystem = SCR_VoiceoverSystem.GetInstance();
		if (voiceoverSystem)
			voiceoverSystem.ASAO_StopSmallTalk(m_iQuietTime);
	}
}
