//! Some voice lines of SP02 point to a subtitle that exists under a slightly different name.
//! Shows the right text instead of the name.
modded class SCR_VoiceoverSystem
{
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

		return subtitle;
	}
}
