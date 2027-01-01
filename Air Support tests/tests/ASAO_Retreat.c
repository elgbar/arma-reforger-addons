class ASAO_RetreatSuite : ASAO_SuiteBase
{
}

//! Once the ambush is won, the surviving enemies stop fighting and run to the middle of Villeneuve. They do not come back after the player has left.
//! Start the game with -asaoSite A, B or C to choose the squad that is left. Site B follows them until they are there, and the Americans who drive after them
[Test(ASAO_RetreatSuite, 480)]
class ASAO_Retreat_Ambush : ASAO_CaseBase
{
	protected static const string TASK = "WEST_COAST_CAS_AMBUSH";
	protected static const string PREFIX = "WEST_COAST_CAS_B_USSR_";
	protected ref array<string> m_aSquads = {"AI_1", "AI_3", "AI_4", "AI_5"};
	//! The driver and the gunner of a car with a machine gun
	protected static const string CREW = "AI_2";
	protected static const float MIN_PROGRESS = 70;
	//! On their way around trees and rocks they may come a bit closer to the convoy than they were
	protected static const float MAX_APPROACH = 25;
	//! The car has to turn on the road first
	protected static const float MAX_APPROACH_CAR = 45;
	protected static const string US_PREFIX = "WEST_COAST_CAS_B_US_";
	protected static const ref array<string> US_SQUADS = {"DEFENDERS_1", "DEFENDERS_2"};
	//! The Americans park at the edge of the village. They do not get further here, because the last enemies cannot be hurt in this test
	protected static const float US_RADIUS = 200;
	//! Some of the nine may be hit or stay behind to fight
	protected static const int US_MEN = 5;
	//! The middle of the village, the squads spread out there and take cover from the Americans
	protected static const float VILLAGE_RADIUS = 100;
	//! The squad without losses. The ambush is won once at most a fifth of the other four is left.
	protected string m_sLeft;
	protected ref map<string, float> m_mStart = new map<string, float>();
	protected ref map<string, float> m_mConvoyStart = new map<string, float>();
	protected ref map<string, float> m_mConvoyClosest = new map<string, float>();
	protected bool m_bHovering;
	protected bool m_bCrewReady;
	protected vector m_vGoal;
	protected bool m_bUntilThere;
	protected ref map<string, int> m_mSeated = new map<string, int>();
	//! The most men that were there on foot at the same time, some of them may be shot later
	protected ref map<string, int> m_mArrived = new map<string, int>();
	//! The fight in Villeneuve goes on when the player leaves
	protected static const ref array<string> STAYING = {"WEST_COAST_CAS_B_US_DEFENDERS_1", "WEST_COAST_CAS_B_US_DEFENDERS_2", "WEST_COAST_CAS_B_US_VEHICLE_2", "WEST_COAST_CAS_B_US_VEHICLE_3", "WEST_COAST_CAS_B_US_VEHICLE_4", "VilleneufAI", "VilleneufVehicleSlot1"};
	protected ref map<string, IEntity> m_mStaying = new map<string, IEntity>();
	protected bool m_bKnockedOut;

	//------------------------------------------------------------------------------------------------
	//! Asks the group itself, because the slot of a single soldier does not know a soldier who came back
	protected array<ChimeraCharacter> GetSoldiers(string slot, string prefix = PREFIX)
	{
		array<ChimeraCharacter> soldiers = {};
		SCR_AIGroup group = SCR_ScenarioFrameworkSlotAI.Cast(GetLayer(prefix + slot)).m_AIGroup;
		if (!group)
			return soldiers;

		array<AIAgent> agents = {};
		group.GetAgents(agents);
		foreach (AIAgent agent : agents)
		{
			ChimeraCharacter soldier = ChimeraCharacter.Cast(agent.GetControlledEntity());
			if (soldier && SCR_DamageManagerComponent.GetDamageManager(soldier).GetState() != EDamageState.DESTROYED)
				soldiers.Insert(soldier);
		}
		return soldiers;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the distance of the last soldier of the squad to Villeneuve
	protected float GetDistance(string slot)
	{
		float distance = -1;
		foreach (ChimeraCharacter soldier : GetSoldiers(slot))
			distance = Math.Max(distance, vector.DistanceXZ(soldier.GetOrigin(), m_vGoal));
		return distance;
	}

	[TestStep(TestStage.Main, 180)]
	bool Step1_Ready()
	{
		if (!IsMissionReady())
			return false;

		if (!m_bHovering)
		{
			m_bHovering = true;
			m_vGoal = GetGame().GetWorld().FindEntityByName(PREFIX + "WAYPOINT_RETREAT_STAY").GetOrigin();
			HoverNear(PREFIX + "AI_5");
		}

		// the Americans may shoot one of them while the squads are still appearing
		if (!m_bCrewReady)
			m_bCrewReady = IsCrewReady();

		foreach (string squad : m_aSquads)
		{
			if (GetState(TASK) == "COMPLETED")
				break;
			// somebody may be shot before the last one has appeared
			if (!IsTeamComplete(PREFIX + squad) && !Waited(45))
				return false;
		}

		Check(m_bCrewReady, "The car has a crew of two with weapons at the start");
		Check(GetState(TASK) != "COMPLETED", "The ambush is not won yet, it is " + GetState(TASK));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the distance between the squad and the place of the closest vehicle of the American convoy, the vehicles drive away later
	protected float GetConvoyDistance(string slot)
	{
		float closest = float.MAX;
		for (int i = 1; i <= 4; i++)
		{
			foreach (ChimeraCharacter soldier : GetSoldiers(slot))
				closest = Math.Min(closest, vector.DistanceXZ(soldier.GetOrigin(), GetLayer(US_PREFIX + "VEHICLE_" + i).GetOwner().GetOrigin()));
		}
		return closest;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckCrew(string when)
	{
		array<ChimeraCharacter> crew = GetSoldiers(CREW);
		Check(crew.Count() == 2, string.Format("The car has a crew of two %1, they are %2", when, crew.Count()));
		foreach (ChimeraCharacter soldier : crew)
		{
			array<IEntity> weapons = {};
			soldier.GetWeaponManager().GetWeaponsList(weapons);
			Check(soldier.IsInVehicle(), "The crew sits in the car " + when);
			Check(!weapons.IsEmpty(), "The crew has weapons " + when);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsCrewReady()
	{
		array<ChimeraCharacter> crew = GetSoldiers(CREW);
		foreach (ChimeraCharacter soldier : crew)
		{
			array<IEntity> weapons = {};
			soldier.GetWeaponManager().GetWeaponsList(weapons);
			if (!soldier.IsInVehicle() || weapons.IsEmpty())
				return false;
		}
		return crew.Count() == 2;
	}

	//------------------------------------------------------------------------------------------------
	//! A gunner without a driver gets out as soon as he cannot aim at his target
	[TestStep(TestStage.Main, 60)]
	bool Step1b_Fight()
	{
		string site;
		System.GetCLIParam("asaoSite", site);
		if (site != "C")
			return true;
		// the Americans shoot at them
		foreach (ChimeraCharacter soldier : GetSoldiers(CREW))
			SCR_DamageManagerComponent.GetDamageManager(soldier).EnableDamageHandling(false);
		if (!Waited(40))
			return false;
		CheckCrew("during the fight");
		return true;
	}

	[TestStep(TestStage.Main)]
	bool Step2_Win()
	{
		string site;
		System.GetCLIParam("asaoSite", site);
		if (site == "A")
			m_sLeft = "AI_5";
		else if (site == "B")
		{
			m_sLeft = "AI_3";
			m_bUntilThere = true;
		}
		else
			m_sLeft = CREW;

		array<string> all = {CREW};
		all.InsertAll(m_aSquads);
		foreach (string squad : all)
		{
			array<ChimeraCharacter> soldiers = GetSoldiers(squad);
			int survivors = soldiers.Count() / 5;
			if (squad == m_sLeft)
				survivors = soldiers.Count();

			foreach (int i, ChimeraCharacter soldier : soldiers)
			{
				// the others still shoot at them
				if (i < survivors)
					SCR_DamageManagerComponent.GetDamageManager(soldier).EnableDamageHandling(false);
				else
					Kill(soldier);
			}

			if (survivors > 0)
			{
				m_mStart.Set(squad, GetDistance(squad));
				m_mConvoyStart.Set(squad, GetConvoyDistance(squad));
				m_mConvoyClosest.Set(squad, GetConvoyDistance(squad));
			}
		}
		Print(string.Format("ASAO TEST: %1 is left, %2 squads have to run", m_sLeft, m_mStart.Count()));
		return true;
	}

	[TestStep(TestStage.Main, 360)]
	bool Step3_Run()
	{
		bool isNewSecond = IsNewSecond();
		if (isNewSecond && Math.Mod(Math.Floor(Now()), 10) == 0)
		{
			string text = "ASAO TEST: " + GetState(TASK);
			foreach (string squad, float start : m_mStart)
				text += string.Format(" | %1: %2 left, %3 m to go", squad, GetSoldiers(squad).Count(), Math.Round(GetDistance(squad)));
			Print(text);
		}

		if (m_sLeft == CREW && isNewSecond && Math.Mod(Math.Floor(Now()), 3) == 0 && !GetSoldiers(CREW).IsEmpty())
			Print(string.Format("ASAO TEST: the car is at %1, seated %2, %3, can drive %4", GetSoldiers(CREW)[0].GetOrigin(), GetSoldiers(CREW)[0].IsInVehicle(), typename.EnumToString(EDamageState, SCR_DamageManagerComponent.GetDamageManager(GetSpawned(PREFIX + "CAR")).GetState()), SCR_AIVehicleUsability.VehicleCanMove(GetSpawned(PREFIX + "CAR"))));

		foreach (string squad, float start : m_mStart)
			m_mConvoyClosest.Set(squad, Math.Min(m_mConvoyClosest.Get(squad), GetConvoyDistance(squad)));

		foreach (string squad : US_SQUADS)
		{
			int seated;
			foreach (ChimeraCharacter soldier : GetSoldiers(squad, US_PREFIX))
			{
				if (soldier.IsInVehicle())
					seated++;
			}
			m_mSeated.Set(squad, Math.Max(m_mSeated.Get(squad), seated));
			m_mArrived.Set(squad, Math.Max(m_mArrived.Get(squad), CountAmericansThere(squad, true)));
		}
		if (m_bUntilThere)
			KnockOutPassenger();

		if (!Waited(GetSeconds()) && !(m_bUntilThere && IsEverybodyThere()))
			return false;

		Check(GetState(TASK) == "COMPLETED", "The ambush is won, it is " + GetState(TASK));
		foreach (string squad, float start : m_mStart)
		{
			float distance = GetDistance(squad);
			float convoyStart = m_mConvoyStart.Get(squad);
			float convoyClosest = m_mConvoyClosest.Get(squad);
			float maxApproach = MAX_APPROACH;
			if (squad == CREW)
				maxApproach = MAX_APPROACH_CAR;
			Check(convoyClosest > convoyStart - maxApproach, string.Format("%1 keeps away from the convoy, they were %2 m away and came as close as %3 m", squad, Math.Round(convoyStart), Math.Round(convoyClosest)));
			if (squad == CREW)
			{
				Check(distance >= 0 && distance < VILLAGE_RADIUS, string.Format("The car reaches the middle of Villeneuve, it is %1 m away", Math.Round(distance)));
				CheckCrew("on the way");
				continue;
			}
			if (m_bUntilThere)
				Check(distance >= 0 && distance < VILLAGE_RADIUS, string.Format("%1 reaches the middle of Villeneuve, they are %2 m away", squad, Math.Round(distance)));
			else
				Check(distance >= 0 && start - distance > MIN_PROGRESS, string.Format("%1 runs to Villeneuve, they were %2 m away and are %3 m away now", squad, Math.Round(start), Math.Round(distance)));
		}
		if (!m_bUntilThere)
			return true;

		foreach (string squad : US_SQUADS)
		{
			Check(m_mSeated.Get(squad) >= US_MEN, string.Format("The American squad %1 drives, %2 of them were in the truck", squad, m_mSeated.Get(squad)));
			Check(m_mArrived.Get(squad) >= US_MEN, string.Format("The American squad %1 reaches Villeneuve, %2 of them were there on foot, %3 are alive now", squad, m_mArrived.Get(squad), GetSoldiers(squad, US_PREFIX).Count()));
			Check(HasLeftTruck(squad), string.Format("The American squad %1 leaves its truck for good", squad));
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! An unconscious soldier does not get out by himself, and the others used to go back to the truck then
	protected void KnockOutPassenger()
	{
		array<ChimeraCharacter> soldiers = GetSoldiers(US_SQUADS[1], US_PREFIX);
		if (m_bKnockedOut || CountAmericansThere(US_SQUADS[1]) < US_MEN)
			return;

		m_bKnockedOut = true;
		SCR_CharacterDamageManagerComponent health = SCR_CharacterDamageManagerComponent.Cast(SCR_DamageManagerComponent.GetDamageManager(soldiers[soldiers.Count() - 1]));
		health.SetPermitUnconsciousness(true, true);
		health.ForceUnconsciousness();
		Print("ASAO TEST: one passenger is knocked out");
	}

	//------------------------------------------------------------------------------------------------
	//! \return true if nobody sits in the truck and the squad does not count it as its own any more
	protected bool HasLeftTruck(string squad)
	{
		foreach (ChimeraCharacter soldier : GetSoldiers(squad, US_PREFIX))
		{
			if (soldier.IsInVehicle())
				return false;
		}
		SCR_AIGroup group = SCR_ScenarioFrameworkSlotAI.Cast(GetLayer(US_PREFIX + squad)).m_AIGroup;
		if (!group)
			return GetSoldiers(squad, US_PREFIX).IsEmpty();

		return group.GetGroupUtilityComponent().m_VehicleMgr.GetVehiclesCount() == 0;
	}

	//------------------------------------------------------------------------------------------------
	protected int CountAmericansThere(string squad, bool onFoot = false)
	{
		int count;
		foreach (ChimeraCharacter soldier : GetSoldiers(squad, US_PREFIX))
		{
			if (vector.DistanceXZ(soldier.GetOrigin(), m_vGoal) < US_RADIUS && !(onFoot && soldier.IsInVehicle()))
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsEverybodyThere()
	{
		foreach (string squad, float start : m_mStart)
		{
			if (squad != CREW && GetDistance(squad) > VILLAGE_RADIUS)
				return false;
		}
		foreach (string squad : US_SQUADS)
		{
			if (m_mArrived.Get(squad) < US_MEN || !HasLeftTruck(squad))
				return false;
		}
		return true;
	}

	[TestStep(TestStage.Main, 30)]
	bool Step4_Leave()
	{
		if (!Waited(1))
			return false;

		foreach (string squad, float start : m_mStart)
			Print(string.Format("ASAO TEST: %1, %2 m from the helicopter", squad, vector.Distance(GetSoldiers(squad)[0].GetOrigin(), GetSpawned("HELICOPTER_SLOT").GetOrigin())));
		foreach (string name : STAYING)
		{
			if (GetSpawned(name))
				m_mStaying.Set(name, GetSpawned(name));
		}
		Check(m_mStaying.Contains("VilleneufAI") || m_bUntilThere, "The guard of Villeneuve is there");
		MoveHelicopter("2000 0 0");
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step5_Return()
	{
		if (!Waited(12))
			return false;

		foreach (string squad, float start : m_mStart)
			Check(!GetSpawned(PREFIX + squad), squad + " is gone after the player has left");
		CheckStaying("stays when the player leaves");

		MoveHelicopter("-2000 0 0");
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step6_StayGone()
	{
		if (!Waited(12))
			return false;

		foreach (string squad, float start : m_mStart)
			Check(GetSoldiers(squad).IsEmpty(), squad + " did not come back");
		CheckStaying("is the same when the player comes back");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A squad or a vehicle that was removed and created again is a different entity
	protected void CheckStaying(string what)
	{
		AIWorld aiWorld = GetGame().GetAIWorld();
		Print(string.Format("ASAO TEST: %1 of %2 soldiers are active", aiWorld.GetCurrentNumOfActiveAIs(), aiWorld.GetLimitOfActiveAIs()));
		foreach (string name, IEntity entity : m_mStaying)
			Check(entity && GetSpawned(name) == entity, name + " " + what);
	}

	//------------------------------------------------------------------------------------------------
	protected float GetSeconds()
	{
		if (m_bUntilThere)
			return 300;
		if (m_sLeft == CREW)
			return 130;
		return 75;
	}
}
