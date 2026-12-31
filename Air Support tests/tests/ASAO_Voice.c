class ASAO_SmallTalkSuite : ASAO_SuiteBase
{
}

class ASAO_ReginaSuite : ASAO_SuiteBase
{
}

class ASAO_MontignacSuite : ASAO_SuiteBase
{
}

//! Without sound the voice system never ends a line by itself, so the tests do that
modded class SCR_VoiceoverSystem
{
	ref array<string> m_aASAO_TestLines = {};

	//------------------------------------------------------------------------------------------------
	string ASAO_TestGetSequence()
	{
		return m_sCurrentSequence;
	}

	//------------------------------------------------------------------------------------------------
	int ASAO_TestCountQueue()
	{
		return m_aQueue.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Ends the current line, the next one of the conversation follows
	void ASAO_TestNext()
	{
		if (!m_aQueue.IsEmpty())
		{
			PlayFromQueue();
			return;
		}

		Enable(false);
		OnFinished();
	}

	//------------------------------------------------------------------------------------------------
	override protected void PlayLineActual(string eventName, string subtitle, IEntity actor = null, string actorName = string.Empty, int animCommandParam = 0, bool interruptCurrentLine = 1, int finishAnimCommandParam = -1)
	{
		m_aASAO_TestLines.Insert(eventName);
		Print("ASAO TEST: Voice line " + eventName);
		super.PlayLineActual(eventName, subtitle, actor, actorName, animCommandParam, interruptCurrentLine, finishAnimCommandParam);
		// nobody has a voice here, so the game does not notice that the line plays
		Enable(true);
	}
}

class ASAO_VoiceBase : ASAO_CaseBase
{
	protected SCR_VoiceoverSystem m_System;

	//------------------------------------------------------------------------------------------------
	protected int CountLine(string name)
	{
		int count;
		foreach (string line : m_System.m_aASAO_TestLines)
		{
			if (line == name)
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected string GetLines()
	{
		string text;
		foreach (string line : m_System.m_aASAO_TestLines)
		{
			text += " " + line;
		}
		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! Lets the crew talk, one line per second
	//! \return true once the time is over and nobody speaks
	protected bool Listened(float seconds)
	{
		if (IsNewSecond() && m_System.IsPlaying())
			m_System.ASAO_TestNext();

		return Waited(seconds);
	}

	//------------------------------------------------------------------------------------------------
	//! The briefing at the start cuts off every other conversation, so the tests begin after it
	protected bool IsBriefingOver()
	{
		if (!IsMissionReady())
			return false;

		m_System = SCR_VoiceoverSystem.GetInstance();
		if (CountLine("SOUND_VO_SCENARIOSTART_COMMANOFFICER") == 0)
			return false;

		if (IsNewSecond() && m_System.IsPlaying())
			m_System.ASAO_TestNext();

		return !m_System.IsPlaying();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckOnce(string name)
	{
		Check(CountLine(name) == 1, string.Format("%1 is heard once, it was %2", name, CountLine(name)));
	}
}

//! Damage to the helicopter ends the small talk of the crew
[Test(ASAO_SmallTalkSuite, 60)]
class ASAO_Voice_SmallTalk : ASAO_VoiceBase
{
	//------------------------------------------------------------------------------------------------
	protected void SetHealth(string part, float health)
	{
		array<HitZone> hitZones = {};
		SCR_DamageManagerComponent.GetDamageManager(GetSpawned("HELICOPTER_SLOT")).GetAllHitZonesInHierarchy(hitZones);
		foreach (HitZone hitZone : hitZones)
		{
			SCR_HitZone zone = SCR_HitZone.Cast(hitZone);
			if (zone && !ChimeraCharacter.Cast(zone.GetOwner()) && typename.EnumToString(EVehicleHitZoneGroup, zone.GetHitZoneGroup()) == part)
				zone.SetHealthScaled(health);
		}
	}

	[TestStep(TestStage.Main)]
	bool Step1_FlyAway()
	{
		// the trigger has to notice the player at the base first
		if (!IsMissionReady() || !Waited(20))
			return false;

		m_System = SCR_VoiceoverSystem.GetInstance();
		HoverNear("HILLS_SAR_C_PILOT");
		return true;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step2_SmallTalkStarts()
	{
		if (m_System.IsPlaying() && m_System.ASAO_TestGetSequence().StartsWith("FLYAWAY"))
			return true;

		Listened(1);
		return false;
	}

	[TestStep(TestStage.Main)]
	void Step3_Damage()
	{
		Check(m_System.ASAO_TestCountQueue() > 0, "The crew has small talk with more lines to come, " + m_System.ASAO_TestCountQueue());
		m_System.m_aASAO_TestLines.Clear();
		SetHealth("ENGINE", 0.5);
	}

	[TestStep(TestStage.Main)]
	bool Step4_WarningAtOnce()
	{
		if (!Waited(3))
			return false;

		Check(GetLines() == " SOUND_VO_ENGINEDAMAGE_GOOSE", "Only the engine warning is heard after the damage, it was" + GetLines());
		Check(m_System.ASAO_TestCountQueue() == 0, "The rest of the small talk is dropped, lines left " + m_System.ASAO_TestCountQueue());
		SetHealth("ENGINE", 1);
		return true;
	}
}

//! The helicopter and the radio station of Regina have their own conversations, but both start with the same line
[Test(ASAO_ReginaSuite, 60)]
class ASAO_Voice_Regina : ASAO_VoiceBase
{
	[TestStep(TestStage.Main, 90)]
	bool Step1_FlyThere()
	{
		if (!IsBriefingOver())
			return false;

		m_System.m_aASAO_TestLines.Clear();
		HoverNear("HILLS_ATTACK_REGINA_TARGET_MI8");
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step2_Listen()
	{
		if (!Listened(20))
			return false;

		int greetings = CountLine("SOUND_VO_DESTROYHELICOPTER_ARRIVAL_GOOSE_01") + CountLine("SOUND_VO_DESTROYRADIOSTATION_ARRIVAL_GOOSE_01");
		Check(greetings == 1, string.Format("Regina in sight is heard once, it was %1", greetings));
		CheckOnce("SOUND_VO_DESTROYHELICOPTER_ARRIVAL_CRUCIBLE");
		CheckOnce("SOUND_VO_DESTROYHELICOPTER_ARRIVAL_GOOSE_02");
		CheckOnce("SOUND_VO_DESTROYRADIOSTATION_ARRIVAL_CRUCIBLE");
		CheckOnce("SOUND_VO_DESTROYRADIOSTATION_ARRIVAL_GOOSE_02");
		return true;
	}
}

//! Both objectives in Montignac use the same conversations. -asaoSite A ends the eastern one first, else the southern one
[Test(ASAO_MontignacSuite, 60)]
class ASAO_Voice_Montignac : ASAO_VoiceBase
{
	protected string m_sFirst = "CAS_TASK_MONTIGNAC_SOUTH";
	protected string m_sSecond = "CAS_MONTIGNAC_EAST";

	//------------------------------------------------------------------------------------------------
	protected void Complete(string name)
	{
		SCR_ScenarioFrameworkLayerTask.Cast(GetLayer(name)).ASAO_TestComplete();
		Print("ASAO TEST: " + name + " is " + GetState(name));
	}

	[TestStep(TestStage.Main, 90)]
	bool Step1_FlyThere()
	{
		if (!IsBriefingOver())
			return false;

		string site;
		System.GetCLIParam("asaoSite", site);
		if (site == "A")
		{
			m_sFirst = "CAS_MONTIGNAC_EAST";
			m_sSecond = "CAS_TASK_MONTIGNAC_SOUTH";
		}

		m_System.m_aASAO_TestLines.Clear();
		HoverNear(m_sFirst);
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step2_CallForHelp()
	{
		if (!Listened(20))
			return false;

		Check(GetState(m_sFirst) == "PROGRESSED" && GetState(m_sSecond) == "PROGRESSED", string.Format("Both objectives noticed the helicopter, they are %1 and %2", GetState(m_sFirst), GetState(m_sSecond)));
		CheckOnce("SOUND_VO_CASMONTIGNAC_ARRIVAL_MARAUDER");
		CheckOnce("SOUND_VO_CASMONTIGNAC_ARRIVAL_GOOSE");
		Complete(m_sFirst);
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step3_FirstDone()
	{
		if (!Listened(5))
			return false;

		Check(CountLine("SOUND_VO_CASMONTIGNAC_COMPLETION_MARAUDER") == 0, "The enemy does not pull out while the other half of Montignac is under attack");
		Complete(m_sSecond);
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step4_BothDone()
	{
		if (!Listened(6))
			return false;

		CheckOnce("SOUND_VO_CASMONTIGNAC_COMPLETION_MARAUDER");
		CheckOnce("SOUND_VO_CASMONTIGNAC_COMPLETION_GOOSE");
		return true;
	}
}
