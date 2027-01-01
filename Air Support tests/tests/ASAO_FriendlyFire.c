class ASAO_FriendlyFireSuite : ASAO_SuiteBase
{
}

//! The mission must not really end here, otherwise only one soldier could be tested
[BaseContainerProps(), SCR_ContainerActionTitle()]
modded class SCR_ScenarioFrameworkActionEndMission
{
	static bool s_bOnlyCount;
	static ref array<string> s_aEndings = {};

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (s_bOnlyCount)
			s_aEndings.Insert(typename.EnumToString(EGameOverTypes, m_eOverriddenGameOverType));
		else
			super.OnActivate(object);
	}
}

//! Everyone the player carries: shooting them ends the mission, a hard landing with them on board does not
class ASAO_FriendlyFireBase : ASAO_CaseBase
{
	protected string m_sSquad;
	protected bool m_bHovering;
	protected bool m_bGone;
	protected bool m_bReturning;
	protected int m_iMembers;
	protected ref array<ChimeraCharacter> m_aFirstMembers;

	//------------------------------------------------------------------------------------------------
	protected bool Visit()
	{
		if (!m_bHovering)
		{
			if (!IsMissionReady() || !GetLayer(m_sSquad))
				return false;

			SCR_ScenarioFrameworkActionEndMission.s_bOnlyCount = true;
			HoverNear(m_sSquad);
			m_bHovering = true;
		}

		if (!IsTeamComplete(m_sSquad) || !Waited(2))
			return false;

		m_bHovering = false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The game removes soldiers that are far away from the player and creates new ones later
	protected bool GoneAndBack()
	{
		SCR_AIGroup group = SCR_AIGroup.Cast(GetSpawned(m_sSquad));
		if (!m_bGone)
		{
			HurtEveryone("when they appear");
			m_iMembers = group.GetAgentsCount();
			m_aFirstMembers = GetLiving(m_sSquad);
			group.DespawnMembers();
			m_bGone = true;
			return false;
		}

		if (!m_bReturning)
		{
			if (group.GetAgentsCount() > 0 || !Waited(1))
				return false;

			Check(group.IsDormant(), m_sSquad + " is gone");
			group.RequestSpawn();
			m_bReturning = true;
			return false;
		}

		if (GetLiving(m_sSquad).Count() != m_iMembers || !Waited(2))
			return false;

		foreach (ChimeraCharacter first : m_aFirstMembers)
		{
			Check(!first, "The first members do not exist anymore");
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! One hit is reported several times, for the body part and for the health.
	//! \return how often the mission would have ended, -1 if it was not because of friendly fire
	protected int Hurt(ChimeraCharacter soldier, EDamageType type, IEntity attacker)
	{
		SCR_ScenarioFrameworkActionEndMission.s_aEndings.Clear();
		SCR_CharacterDamageManagerComponent damage = SCR_CharacterDamageManagerComponent.Cast(soldier.GetDamageManager());
		vector hit[3];
		hit[0] = soldier.GetOrigin();
		hit[1] = vector.Forward;
		hit[2] = vector.Up;
		SCR_DamageContext context = new SCR_DamageContext(type, 15, hit, soldier, damage.GetHitZoneByName("LThigh"), Instigator.CreateInstigator(attacker), null, -1, -1);
		damage.HandleDamage(context);

		foreach (string ending : SCR_ScenarioFrameworkActionEndMission.s_aEndings)
		{
			if (ending != "END4")
				return -1;
		}
		return SCR_ScenarioFrameworkActionEndMission.s_aEndings.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected bool HurtEveryone(string moment)
	{
		array<ChimeraCharacter> squad = GetLiving(m_sSquad);
		IEntity player = GetGame().GetPlayerController().GetControlledEntity();
		foreach (int i, ChimeraCharacter soldier : squad)
		{
			string who = string.Format("%1, soldier %2, %3", m_sSquad, i + 1, moment);
			int landing = Hurt(soldier, EDamageType.COLLISION, player);
			int enemy = Hurt(soldier, EDamageType.KINETIC, GetLiving(m_sSquad)[0]);
			int shot = Hurt(soldier, EDamageType.KINETIC, player);
			int grenade = Hurt(soldier, EDamageType.PROCESSED_FRAGMENTATION, player);
			int rocket = Hurt(soldier, EDamageType.EXPLOSIVE, player);
			Check(landing == 0, who + ": a hard landing is not friendly fire, endings " + landing);
			Check(enemy == 0, who + ": shots by others are not the player's fault, endings " + enemy);
			Check(shot > 0, who + ": a shot by the player ends the mission, endings " + shot);
			Check(grenade > 0, who + ": a grenade by the player ends the mission, endings " + grenade);
			Check(rocket > 0, who + ": a rocket by the player ends the mission, endings " + rocket);
			SCR_DamageManagerComponent.GetDamageManager(soldier).FullHeal();
		}
		Check(!squad.IsEmpty(), "There is someone to test in " + m_sSquad);
		return true;
	}
}

[Test(ASAO_FriendlyFireSuite, 180)]
class ASAO_FriendlyFire_Pilots : ASAO_FriendlyFireBase
{
	[TestStep(TestStage.Main, 60)]
	bool Step1()
	{
		string site;
		System.GetCLIParam("asaoSite", site);
		m_sSquad = "HILLS_SAR_" + site + "_PILOT";
		return Visit();
	}

	[TestStep(TestStage.Main, 60)]
	bool Step2()
	{
		return GoneAndBack();
	}

	[TestStep(TestStage.Main)]
	bool Step3()
	{
		return HurtEveryone("after coming back");
	}
}

[Test(ASAO_FriendlyFireSuite, 180)]
class ASAO_FriendlyFire_Extraction : ASAO_FriendlyFireBase
{
	[TestStep(TestStage.Main, 60)]
	bool Step1()
	{
		m_sSquad = "CENTRAL_EXTRACTION_PINEWOODLAKE_AI";
		if (!GetSpawned(m_sSquad))
			m_sSquad = "CENTRAL_EXTRACTION_MORTONVALLEY_AI";

		return Visit();
	}

	[TestStep(TestStage.Main, 60)]
	bool Step2()
	{
		return GoneAndBack();
	}

	[TestStep(TestStage.Main)]
	bool Step3()
	{
		return HurtEveryone("after coming back");
	}
}

//! The three squads at the hospital appear one after another
[Test(ASAO_FriendlyFireSuite, 180)]
class ASAO_FriendlyFire_Transport1 : ASAO_FriendlyFireBase
{
	[TestStep(TestStage.Main, 60)]
	bool Step1()
	{
		m_sSquad = "PICK_UP_AI_1";
		return Visit();
	}

	[TestStep(TestStage.Main, 60)]
	bool Step2()
	{
		return GoneAndBack();
	}

	[TestStep(TestStage.Main)]
	bool Step3()
	{
		HurtEveryone("after coming back");
		SCR_ScenarioFrameworkLayerTask.Cast(GetLayer("EAST_COAST_TRANSPORT_TASK")).ASAO_TestComplete();
		return true;
	}
}

[Test(ASAO_FriendlyFireSuite, 180)]
class ASAO_FriendlyFire_Transport2 : ASAO_FriendlyFireBase
{
	[TestStep(TestStage.Main, 60)]
	bool Step1()
	{
		m_sSquad = "PICK_UP_AI_2";
		return Visit();
	}

	[TestStep(TestStage.Main)]
	bool Step2()
	{
		HurtEveryone("when they appear");
		SCR_ScenarioFrameworkLayerTask.Cast(GetLayer("HILLS_TRANSPORT")).ASAO_TestComplete();
		return true;
	}
}

[Test(ASAO_FriendlyFireSuite, 180)]
class ASAO_FriendlyFire_Transport3 : ASAO_FriendlyFireBase
{
	[TestStep(TestStage.Main, 60)]
	bool Step1()
	{
		m_sSquad = "PICK_UP_AI_3";
		return Visit();
	}

	[TestStep(TestStage.Main)]
	bool Step2()
	{
		return HurtEveryone("when they appear");
	}
}

//! A landing that hurts the rescued pilots is not an attack on them
class ASAO_HardLandingSuite : ASAO_SuiteBase
{
}

[Test(ASAO_HardLandingSuite, 120)]
class ASAO_HardLanding_Pilots : ASAO_FriendlyFireBase
{
	protected bool m_bFalling;
	protected int m_iSpeed = 10;
	protected int m_iInjuries;

	//------------------------------------------------------------------------------------------------
	protected void OnPilotDamage(BaseDamageContext context)
	{
		if (context.damageType != EDamageType.COLLISION || context.damageValue <= 0)
			return;

		bool isBlamed = context.instigator && context.instigator.GetInstigatorEntity() == GetGame().GetPlayerController().GetControlledEntity();
		Print(string.Format("ASAO TEST: Landing at %1 m/s hurts a pilot, damage %2, the player is blamed %3", m_iSpeed, context.damageValue, isBlamed));
		if (isBlamed)
			m_iInjuries++;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step1_Ready()
	{
		string site;
		System.GetCLIParam("asaoSite", site);
		m_sSquad = "HILLS_SAR_" + site + "_PILOT";
		if (!Visit())
			return false;

		foreach (ChimeraCharacter pilot : GetLiving(m_sSquad))
		{
			SCR_DamageManagerComponent.GetDamageManager(pilot).GetOnDamage().Insert(OnPilotDamage);
		}
		return true;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step2_Land()
	{
		IEntity helicopter = GetSpawned("HELICOPTER_SLOT");
		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.GetDamageManager(helicopter);
		if (!m_bFalling)
		{
			bool aboard = true;
			foreach (ChimeraCharacter pilot : GetLiving(m_sSquad))
			{
				if (pilot.IsInVehicle())
					continue;

				aboard = false;
				SCR_CompartmentAccessComponent.Cast(pilot.GetCompartmentAccessComponent()).MoveInVehicle(helicopter, ECompartmentType.CARGO, true);
			}
			if (!aboard || !Waited(0.5))
				return false;

			damage.FullHeal();
			damage.EnableDamageHandling(true);
			// Not at the hospital, the pilots would get out there
			vector pad = GetGame().GetWorld().FindEntityByName("HELICOPTER_SLOT").GetOrigin();
			PutVehicle(helicopter, pad[0], pad[2]);
			vector position = helicopter.GetOrigin();
			position[1] = position[1] + 3;
			helicopter.SetOrigin(position);
			helicopter.GetPhysics().SetVelocity(Vector(0, -m_iSpeed, 0));
			SCR_ScenarioFrameworkActionEndMission.s_aEndings.Clear();
			m_bFalling = true;
		}

		if (!Waited(3))
			return false;

		damage.EnableDamageHandling(false);
		m_bFalling = false;
		string endings;
		foreach (string ending : SCR_ScenarioFrameworkActionEndMission.s_aEndings)
		{
			endings += " " + ending;
		}
		Print(string.Format("ASAO TEST: Landing at %1 m/s, pilots alive %2, injuries %3, endings:%4", m_iSpeed, GetLiving(m_sSquad).Count(), m_iInjuries, endings));
		Check(!SCR_ScenarioFrameworkActionEndMission.s_aEndings.Contains("END4"), string.Format("A landing at %1 m/s is not friendly fire", m_iSpeed));
		m_iSpeed += 3;
		return m_iInjuries > 0 || GetLiving(m_sSquad).IsEmpty() || m_iSpeed > 25;
	}

	[TestStep(TestStage.Main)]
	void Step3_Hurt()
	{
		Check(m_iInjuries > 0, "The landing was hard enough to hurt the pilots");
	}
}
