//! Music entry for the music manager that writes to the log when it starts and stops.
class ASAO_BackgroundMusic : ScriptedMusic
{
	//------------------------------------------------------------------------------------------------
	override void OnPlay()
	{
		Print(string.Format("ASAO: Background music %1 started", GetName()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	override void OnStop()
	{
		Print(string.Format("ASAO: Background music %1 stopped", GetName()), LogLevel.NORMAL);
	}
}

//! Plays background music that fits the place where the player is, with a break between the tracks.
//! The location music of Conflict never starts in this mission, so the tracks are started here instead.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionBackgroundMusic : SCR_ScenarioFrameworkActionBase
{
	[Attribute(defvalue: "330", desc: "Time from the start of one track to the start of the next, in seconds. Music that the mission plays itself counts too.", params: "1 inf 1")]
	int m_iInterval;

	[Attribute(defvalue: "SOUND_COASTLINE", desc: "Music over the sea and along the coast. The names have to be configured in the music manager.")]
	string m_sMusicSea;

	[Attribute(defvalue: "SOUND_FOREST", desc: "Music over forest and open land")]
	string m_sMusicForest;

	[Attribute(defvalue: "SOUND_VILLAGE", desc: "Music over villages and towns")]
	string m_sMusicVillage;

	protected static float s_fLastStart;

	protected static const int CHECK_INTERVAL_MS = 5000;

	//------------------------------------------------------------------------------------------------
	//! Starts the wait for the next track from now
	static void RestartWait()
	{
		BaseWorld world = GetGame().GetWorld();
		if (world)
			s_fLastStart = world.GetWorldTime();
	}

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		RestartWait();

		ScriptCallQueue queue = SCR_ScenarioFrameworkSystem.GetCallQueuePausable();
		queue.Remove(PlayWhenDue);
		queue.CallLater(PlayWhenDue, CHECK_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void PlayWhenDue()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world || world.GetWorldTime() - s_fLastStart < m_iInterval * 1000)
			return;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gameMode || !gameMode.IsRunning())
			return;

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		MusicManager musicManager = world.GetMusicManager();
		if (!player || !musicManager)
			return;

		string music = GetMusicAt(world, player.GetOrigin());
		Print(string.Format("ASAO: Background music %1 is due", music), LogLevel.NORMAL);

		RestartWait();
		musicManager.Play(music);
	}

	//------------------------------------------------------------------------------------------------
	protected string GetMusicAt(notnull ChimeraWorld world, vector position)
	{
		position[1] = world.GetSurfaceY(position[0], position[2]);
		if (position[1] < 0)
			return m_sMusicSea;

		SoundWorld soundWorld = world.GetSoundWorld();
		if (!soundWorld)
			return m_sMusicForest;

		float sea, forest, village, meadow;
		soundWorld.GetMapValuesAtPos(position, sea, forest, village, meadow);

		if (village > sea && village > forest)
			return m_sMusicVillage;

		if (sea > forest)
			return m_sMusicSea;

		return m_sMusicForest;
	}

	//------------------------------------------------------------------------------------------------
	override void RestoreToDefault()
	{
		super.RestoreToDefault();

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(PlayWhenDue);
	}
}

//! Plays music of the mission and keeps the background music away meanwhile.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionPlayMusic : SCR_ScenarioFrameworkActionPlayMusic
{
	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		super.OnActivate(object);

		ASAO_ScenarioFrameworkActionBackgroundMusic.RestartWait();
	}
}
