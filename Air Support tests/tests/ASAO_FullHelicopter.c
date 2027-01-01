//! Picks up a squad while there is only one free seat. The rest has to wait, and nothing may be stuck afterwards.
class ASAO_FullHelicopterBase : ASAO_CaseBase
{
	protected static const ResourceName PASSENGER = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	protected string m_sSquad;
	protected string m_sStep;
	protected string m_sObjective;
	protected string m_sDropOffTrigger;
	protected bool m_bHovering;
	protected bool m_bKicked;
	protected int m_iMembers;
	protected vector m_vSpot;
	protected ref array<IEntity> m_aPassengers = {};
	protected ref map<IEntity, vector> m_mStart = new map<IEntity, vector>();

	//------------------------------------------------------------------------------------------------
	protected int CountFreeSeats()
	{
		SCR_BaseCompartmentManagerComponent seats = SCR_BaseCompartmentManagerComponent.Cast(GetSpawned("HELICOPTER_SLOT").FindComponent(SCR_BaseCompartmentManagerComponent));
		array<BaseCompartmentSlot> slots = {};
		seats.GetCompartmentsOfType(slots, ECompartmentType.CARGO);
		int free;
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (!slot.GetOccupant())
				free++;
		}
		return free;
	}

	//------------------------------------------------------------------------------------------------
	protected void PrintSeats()
	{
		SCR_BaseCompartmentManagerComponent manager = SCR_BaseCompartmentManagerComponent.Cast(GetSpawned("HELICOPTER_SLOT").FindComponent(SCR_BaseCompartmentManagerComponent));
		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		foreach (int i, BaseCompartmentSlot slot : slots)
		{
			string who = "free";
			if (slot.GetOccupant())
				who = "other passenger";
			if (slot.GetOccupant() && !m_aPassengers.Contains(slot.GetOccupant()))
				who = "crew or squad " + slot.GetOccupant().GetPrefabData().GetPrefabName();

			Print(string.Format("ASAO TEST: 0 seat %1 %2 %3, accessible %4: %5", i, slot.Type(), typename.EnumToString(ECompartmentType, slot.GetType()), slot.IsCompartmentAccessible(), who));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int CountAboard()
	{
		IEntity helicopter = GetSpawned("HELICOPTER_SLOT");
		int aboard;
		string text;
		foreach (ChimeraCharacter soldier : GetLiving(m_sSquad))
		{
			bool isAboard = soldier.IsInVehicle() && soldier.GetRootParent() == helicopter;
			if (isAboard)
				aboard++;

			text += string.Format(" | %1 m, aboard %2", Math.Round(vector.Distance(soldier.GetOrigin(), helicopter.GetOrigin())), isAboard);
		}

		if (IsNewSecond() && Math.Mod(Math.Floor(Now()), 3) == 0)
			Print(string.Format("ASAO TEST: %1%2, free seats %3, pick-up is %4", m_sSquad, text, CountFreeSeats(), GetState(m_sStep)));

		return aboard;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Visit()
	{
		if (!m_bHovering)
		{
			if (!IsMissionReady() || !GetLayer(m_sSquad))
				return false;

			HoverNear(m_sSquad);
			m_bHovering = true;
		}

		if (!IsTeamComplete(m_sSquad) || !Waited(2))
			return false;

		m_iMembers = GetLiving(m_sSquad).Count();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool FillSeats()
	{
		if (!IsNewSecond())
			return false;

		IEntity helicopter = GetSpawned("HELICOPTER_SLOT");
		// The squad would take the seats of the door gunners
		array<string> gunners = {"GUNNER_01", "GUNNER_02"};
		foreach (string name : gunners)
		{
			ChimeraCharacter gunner = ChimeraCharacter.Cast(GetSpawned(name));
			if (gunner.IsInVehicle())
				continue;

			SCR_CompartmentAccessComponent.Cast(gunner.GetCompartmentAccessComponent()).MoveInVehicle(helicopter, ECompartmentType.TURRET, true);
			return false;
		}

		foreach (IEntity passenger : m_aPassengers)
		{
			if (!ChimeraCharacter.Cast(passenger).IsInVehicle())
				return false;
		}

		if (CountFreeSeats() <= 1)
		{
			Print(string.Format("ASAO TEST: %1 other passengers, free seats %2", m_aPassengers.Count(), CountFreeSeats()));
			PrintSeats();
			return CountFreeSeats() == 1;
		}

		EntitySpawnParams place = new EntitySpawnParams();
		place.TransformMode = ETransformMode.WORLD;
		helicopter.GetWorldTransform(place.Transform);
		IEntity soldier = GetGame().SpawnEntityPrefab(Resource.Load(PASSENGER), GetGame().GetWorld(), place);
		// Without orders they would get out after the landing
		AIControlComponent.Cast(soldier.FindComponent(AIControlComponent)).DeactivateAI();
		SCR_CompartmentAccessComponent.Cast(soldier.FindComponent(SCR_CompartmentAccessComponent)).MoveInVehicle(helicopter, ECompartmentType.CARGO, true);
		m_aPassengers.Insert(soldier);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Land()
	{
		if (m_vSpot == vector.Zero)
			m_vSpot = FindFlatSpot(GetLiving(m_sSquad)[0].GetOrigin(), 18);

		PutVehicle(GetSpawned("HELICOPTER_SLOT"), m_vSpot[0], m_vSpot[2]);
		foreach (ChimeraCharacter soldier : GetLiving(m_sSquad))
		{
			m_mStart.Set(soldier, soldier.GetOrigin());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool OneBoards()
	{
		if (CountAboard() < 1 || !Waited(15))
			return false;

		PrintSeats();

		Check(CountAboard() == 1, "Only one of " + m_sSquad + " has a seat, it is " + CountAboard());
		Check(GetState(m_sStep) != "COMPLETED", "The pick-up is not done while the others wait, it is " + GetState(m_sStep));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void RemovePassengers()
	{
		foreach (IEntity passenger : m_aPassengers)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(passenger);
		}
		m_aPassengers.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void FlyTo(string trigger)
	{
		vector pad = GetGame().GetWorld().FindEntityByName(trigger).GetOrigin();
		PutVehicle(GetSpawned("HELICOPTER_SLOT"), pad[0], pad[2]);
	}

	//------------------------------------------------------------------------------------------------
	//! The free seats are far away from those who wait
	protected bool NobodyTeleports()
	{
		if (CountAboard() > 1)
		{
			Check(false, "Nobody gets in from far away");
			return true;
		}

		if (!Waited(20))
			return false;

		Check(CountFreeSeats() >= m_iMembers - 1, "There are free seats now, it is " + CountFreeSeats());
		Check(CountAboard() == 1, "The others are still waiting, aboard are " + CountAboard());
		Check(GetState(m_sStep) != "COMPLETED", "The pick-up is still not done, it is " + GetState(m_sStep));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AllBoard(string moment)
	{
		if (CountAboard() < m_iMembers || !Waited(5))
			return false;

		int walked;
		foreach (IEntity soldier, vector start : m_mStart)
		{
			if (soldier && vector.Distance(start, soldier.GetOrigin()) > 3)
				walked++;
		}
		Print(string.Format("ASAO TEST: %1 of %2 left their place", walked, m_iMembers));
		Check(GetState(m_sStep) == "COMPLETED", "The pick-up is done once everybody is aboard, " + moment + ", it is " + GetState(m_sStep));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! A hard landing can throw someone out after the pick-up
	protected bool ComesBackAfterFallingOut()
	{
		if (!m_bKicked)
		{
			ChimeraCharacter soldier = GetLiving(m_sSquad)[0];
			m_bKicked = soldier.GetCompartmentAccessComponent().GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, true);
			return false;
		}

		if (CountAboard() == m_iMembers - 1)
			m_mStart.Clear();

		return m_mStart.IsEmpty() && CountAboard() == m_iMembers && Waited(3);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Delivered()
	{
		CountAboard();
		return GetState(m_sObjective) == "COMPLETED";
	}
}

class ASAO_FullPilotsSuite : ASAO_SuiteBase
{
}

[Test(ASAO_FullPilotsSuite, 300)]
class ASAO_FullPilots_TwoFlights : ASAO_FullHelicopterBase
{
	[TestStep(TestStage.Main, 60)]
	bool Step1()
	{
		string site;
		System.GetCLIParam("asaoSite", site);
		m_sSquad = "HILLS_SAR_" + site + "_PILOT";
		m_sStep = "HILLS_SAR_PICKUP_" + site;
		m_sObjective = "HILLS_SAR";
		if (site == "C")
			m_vSpot = "9632.22 0 5253.78";

		return Visit();
	}

	[TestStep(TestStage.Main, 30)]
	bool Step2()
	{
		return FillSeats();
	}

	[TestStep(TestStage.Main)]
	void Step3()
	{
		Land();
	}

	[TestStep(TestStage.Main, 90)]
	bool Step4()
	{
		return OneBoards();
	}

	[TestStep(TestStage.Main)]
	void Step5()
	{
		FlyTo("DROP_OFF_HOSPITAL_SAR_TRIGGER");
		RemovePassengers();
	}

	[TestStep(TestStage.Main, 40)]
	bool Step6()
	{
		return NobodyTeleports();
	}

	[TestStep(TestStage.Main)]
	void Step7()
	{
		Land();
	}

	[TestStep(TestStage.Main, 90)]
	bool Step8()
	{
		return AllBoard("on the second flight");
	}

	[TestStep(TestStage.Main, 60)]
	bool Step9()
	{
		return ComesBackAfterFallingOut();
	}

	[TestStep(TestStage.Main)]
	void Step10()
	{
		FlyTo("DROP_OFF_HOSPITAL_SAR_TRIGGER");
	}

	[TestStep(TestStage.Main, 60)]
	bool Step11()
	{
		return Delivered();
	}
}

class ASAO_FullTeamSuite : ASAO_SuiteBase
{
}

//! Site A and B are the two places of the extraction, C is the first ground team at the hospital
[Test(ASAO_FullTeamSuite, 300)]
class ASAO_FullTeam_OneSeat : ASAO_FullHelicopterBase
{
	protected bool m_bIsTransport;

	[TestStep(TestStage.Main, 60)]
	bool Step1()
	{
		string site;
		System.GetCLIParam("asaoSite", site);
		m_bIsTransport = site == "C";
		m_sObjective = "CENTRAL_EXTRACTION_TASK";
		m_sDropOffTrigger = "DROP_OFF_HOSPITAL_TRIGGER";
		m_sStep = "CENTRAL_EXTRACTION_PINEWOODLAKE";
		if (site == "B")
			m_sStep = "CENTRAL_EXTRACTION_MORTONVALLEY";

		m_sSquad = m_sStep + "_AI";
		if (m_bIsTransport)
		{
			m_sSquad = "PICK_UP_AI_1";
			m_sStep = "PICK_UP_1";
			m_sObjective = "EAST_COAST_TRANSPORT_TASK";
			m_sDropOffTrigger = "EAST_COAST_TRANSPORT_A_TRIGGER";
			if (!GetTask("EAST_COAST_TRANSPORT_A"))
				m_sDropOffTrigger = "EAST_COAST_TRANSPORT_B_TRIGGER";

			m_vSpot = GetGame().GetWorld().FindEntityByName("PICK_UP_TRIGGER_1").GetOrigin();
		}
		return Visit();
	}

	[TestStep(TestStage.Main, 30)]
	bool Step2()
	{
		return FillSeats();
	}

	[TestStep(TestStage.Main)]
	void Step3()
	{
		Land();
	}

	[TestStep(TestStage.Main, 90)]
	bool Step4()
	{
		return OneBoards();
	}

	[TestStep(TestStage.Main)]
	void Step5()
	{
		if (!m_bIsTransport)
			FlyTo(m_sDropOffTrigger);

		RemovePassengers();
	}

	[TestStep(TestStage.Main, 40)]
	bool Step6()
	{
		return m_bIsTransport || NobodyTeleports();
	}

	[TestStep(TestStage.Main)]
	void Step7()
	{
		if (!m_bIsTransport)
			Land();
	}

	[TestStep(TestStage.Main, 90)]
	bool Step8()
	{
		return AllBoard("once there are seats");
	}

	[TestStep(TestStage.Main, 60)]
	bool Step9()
	{
		return ComesBackAfterFallingOut();
	}

	[TestStep(TestStage.Main)]
	void Step10()
	{
		FlyTo(m_sDropOffTrigger);
	}

	[TestStep(TestStage.Main, 90)]
	bool Step11()
	{
		return Delivered();
	}
}
