//! Some voice lines of SP02 have a wrong sound name, subtitle or speaker in the voice data of the game.
//! Corrects them when they are played.
modded class SCR_VoiceoverSystem
{
	protected bool m_bASAO_ReginaReported;

	//------------------------------------------------------------------------------------------------
	//! The conversations about the helicopter and the radio station both start with "Regina in sight", it is only said once
	override protected void PlayFromQueue(bool start = false)
	{
		if (!m_aQueue.IsEmpty())
		{
			string eventName = m_aQueue[0].GetSoundEventName();
			if (eventName == "SOUND_VO_DESTROYHELICOPTER_ARRIVAL_GOOSE_01" || eventName == "SOUND_VO_DESTROYRADIOSTATION_ARRIVAL_GOOSE_01")
			{
				if (m_bASAO_ReginaReported)
					m_aQueue.RemoveOrdered(0);

				m_bASAO_ReginaReported = true;
			}
		}

		super.PlayFromQueue(start);
	}

	//------------------------------------------------------------------------------------------------
	override protected void PlayLineActual(string eventName, string subtitle, IEntity actor = null, string actorName = string.Empty, int animCommandParam = 0, bool interruptCurrentLine = 1, int finishAnimCommandParam = -1)
	{
		// The sound name ends with a line break, so the sound was never found
		if (eventName.StartsWith("SOUND_VO_TAKEOFF_LEFTGUNNER"))
		{
			eventName = "SOUND_VO_TAKEOFF_LEFTGUNNER";
			actorName = "#AR-SP02_LeftGunner-UC";
		}
		else if (eventName == "SOUND_VO_SAR_HOSPITAL_EAGLE")
		{
			eventName = "SOUND_VO_SAR_HOSPITAL_EAGLEA";
		}
		else if (eventName == "SOUND_VO_SAR_HOSPITAL_CRUCIBLE")
		{
			actorName = "#AR-SP02_Crucible-UC";
		}

		super.PlayLineActual(eventName, subtitle, actor, actorName, animCommandParam, interruptCurrentLine, finishAnimCommandParam);
	}

	//------------------------------------------------------------------------------------------------
	override protected void ShowSubtitle(string subtitle, string actorName, string eventName)
	{
		super.ShowSubtitle(ASAO_GetExistingSubtitle(subtitle), actorName, eventName);
	}

	//------------------------------------------------------------------------------------------------
	protected string ASAO_GetExistingSubtitle(string subtitle)
	{
		if (subtitle == "#AR-SP02_Voiceover_CasCavarlyHill_FriendlyFire_Marauder")
			return "#AR-SP02_Voiceover_CasCalvaryHill_FriendlyFire_Marauder";

		if (subtitle == "#AR-SP02_Voiceover_TakeOff_Gunner")
			return "#AR-SP02_Voiceover_TakeOff_LeftGunner";

		// Line 02 has a text but no recording, line 03 has the recording but no text
		if (subtitle == "#AR-SP02_Voiceover_SAR_Hospital_Goose_03")
			return "#AR-SP02_Voiceover_SAR_Hospital_Goose_02";

		return subtitle;
	}
}
