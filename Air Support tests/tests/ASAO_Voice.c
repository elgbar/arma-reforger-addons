class ASAO_VoiceSuite : ASAO_SuiteBase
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
	void ASAO_TestFinish()
	{
		m_aQueue.Clear();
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

//! Damage to the helicopter ends the small talk of the crew, and it stays quiet for a while after that
[Test(ASAO_VoiceSuite, 60)]
class ASAO_Voice_SmallTalk : ASAO_CaseBase
{
	protected SCR_VoiceoverSystem m_System;
	protected ref ASAO_ScenarioFrameworkActionSmallTalk m_Waiting;
	protected float m_fDamaged;

	//------------------------------------------------------------------------------------------------
	protected void SetHealth(string part, float health)
	{
		array<HitZone> hitZones = {};
		SCR_DamageManagerComponent.GetDamageManager(GetSpawned("HELICOPTER_SLOT")).GetAllHitZonesInHierarchy(hitZones);
		int count;
		foreach (HitZone hitZone : hitZones)
		{
			SCR_HitZone zone = SCR_HitZone.Cast(hitZone);
			if (!zone || ChimeraCharacter.Cast(zone.GetOwner()) || typename.EnumToString(EVehicleHitZoneGroup, zone.GetHitZoneGroup()) != part)
				continue;

			zone.SetHealthScaled(health);
			count++;
		}
		Print(string.Format("ASAO TEST: %1 parts of %2 set to %3", count, part, health));
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasLine(string start)
	{
		foreach (string line : m_System.m_aASAO_TestLines)
		{
			if (line.StartsWith(start))
				return true;
		}
		return false;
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
		if (!IsNewSecond())
			return false;

		if (m_System.IsPlaying() && m_System.ASAO_TestGetSequence().StartsWith("FLYAWAY"))
			return true;

		if (m_System.IsPlaying())
			m_System.ASAO_TestFinish();
		return false;
	}

	[TestStep(TestStage.Main)]
	void Step3_Damage()
	{
		Check(m_System.ASAO_TestCountQueue() > 0, "The crew has small talk with more lines to come, " + m_System.ASAO_TestCountQueue());

		// more small talk waits for its turn
		SCR_ScenarioFrameworkGetArrayOfEntities speakers = new SCR_ScenarioFrameworkGetArrayOfEntities();
		speakers.m_aGetters = {};
		array<string> crew = {"COPILOT", "GUNNER_02", "GUNNER_01"};
		foreach (string member : crew)
		{
			SCR_ScenarioFrameworkGetSpawnedEntity getter = new SCR_ScenarioFrameworkGetSpawnedEntity();
			getter.m_sLayerName = member;
			speakers.m_aGetters.Insert(getter);
		}
		m_Waiting = new ASAO_ScenarioFrameworkActionSmallTalk();
		m_Waiting.m_iMaxNumberOfActivations = -1;
		m_Waiting.m_sSequenceName = "CHATTER";
		m_Waiting.m_ActorGetter = speakers;
		m_Waiting.m_PlayerGetter = new SCR_ScenarioFrameworkGetPlayerEntity();
		m_Waiting.OnActivate(null);

		m_System.m_aASAO_TestLines.Clear();
		SetHealth("ENGINE", 0.5);
		m_fDamaged = Now();
	}

	[TestStep(TestStage.Main)]
	bool Step4_WarningAtOnce()
	{
		if (!Waited(3))
			return false;

		Check(GetLines() == " SOUND_VO_ENGINEDAMAGE_GOOSE", "Only the engine warning is heard after the damage, it was" + GetLines());
		Check(m_System.ASAO_TestCountQueue() == 0, "The rest of the small talk is dropped, lines left " + m_System.ASAO_TestCountQueue());
		m_System.ASAO_TestFinish();
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step5_StaysQuiet()
	{
		if (!Waited(30))
			return false;

		Check(!HasLine("SOUND_VO_CHATTER") && !HasLine("SOUND_VO_FLYAWAY"), "No small talk half a minute after the warning, heard" + GetLines());
		return true;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step6_ComesLater()
	{
		if (m_System.IsPlaying() && !HasLine("SOUND_VO_CHATTER"))
			m_System.ASAO_TestFinish();

		if (!HasLine("SOUND_VO_CHATTER"))
			return false;

		Check(Now() - m_fDamaged >= 60, "The waiting small talk comes at least a minute after the warning, it was " + (Now() - m_fDamaged) + " s");
		SetHealth("ENGINE", 1);
		return true;
	}

	[TestStep(TestStage.Main)]
	bool Step7_LightDamage()
	{
		// the warning counts as over once the engine is repaired
		if (!Waited(3))
			return false;

		m_System.m_aASAO_TestLines.Clear();
		SetHealth("HULL", 0.65);
		return true;
	}

	[TestStep(TestStage.Main, 30)]
	bool Step8_LightDamageAtOnce()
	{
		if (!Waited(3))
			return false;

		Check(m_System.ASAO_TestCountQueue() == 0, "Light damage ends the small talk too, lines left " + m_System.ASAO_TestCountQueue());
		m_System.ASAO_TestFinish();
		return true;
	}

	[TestStep(TestStage.Main)]
	bool Step9_LightDamageLine()
	{
		if (!Waited(2))
			return false;

		Check(HasLine("SOUND_VO_DAMAGEOVERALL_GOOSE_01"), "The copilot reports the hit, heard" + GetLines());
		return true;
	}
}
