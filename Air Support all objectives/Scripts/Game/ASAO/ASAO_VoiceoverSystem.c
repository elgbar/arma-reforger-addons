//! Some voice lines of SP02 have a wrong sound name, subtitle or speaker in the voice data of the game.
//! Corrects them when they are played.
//! Also lets warnings end the small talk of the crew.
modded class SCR_VoiceoverSystem
{
	protected string m_sASAO_SmallTalk;

	//! World time in milliseconds
	protected float m_fASAO_QuietUntil;

	//------------------------------------------------------------------------------------------------
	bool ASAO_CanStartSmallTalk()
	{
		return !IsPlaying() && GetWorld().GetWorldTime() >= m_fASAO_QuietUntil;
	}

	//------------------------------------------------------------------------------------------------
	//! \param sequenceName Conversation that ASAO_StopSmallTalk may end
	void ASAO_SetSmallTalk(string sequenceName)
	{
		m_sASAO_SmallTalk = sequenceName;
	}

	//------------------------------------------------------------------------------------------------
	//! Ends the small talk of the crew, other conversations go on
	//! \param quietTime How long no new small talk may start, in seconds
	void ASAO_StopSmallTalk(int quietTime)
	{
		m_fASAO_QuietUntil = Math.Max(m_fASAO_QuietUntil, GetWorld().GetWorldTime() + quietTime * 1000);

		if (m_sASAO_SmallTalk.IsEmpty() || m_sCurrentSequence != m_sASAO_SmallTalk)
			return;

		m_sASAO_SmallTalk = string.Empty;
		if (!IsPlaying())
			return;

		m_aQueue.Clear();
		Stop();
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
