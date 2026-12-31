class ASAO_ConvoySuite : ASAO_SuiteBase
{
}

//! The trucks leave at the start, report once per pass, wait 3 to 6 minutes in Villeneuve and drive back, the rear one first
[Test(ASAO_ConvoySuite, 60)]
class ASAO_Convoy_VisitsVilleneuve : ASAO_CaseBase
{
	protected static const string PREFIX = "HILLS_SEARCH_ATTACK_SUPPLYTRUCK_";
	protected ref array<IEntity> m_aTrucks = {};
	protected vector m_vStartA;
	protected float m_fFuelA;
	protected float m_fFuelB;
	protected vector m_vEnd;
	protected vector m_vTrigger;
	protected string m_sPlaced;
	protected float m_fLeftA = -1;
	protected float m_fLeftB = -1;
	protected bool m_bSkippingB;
	protected bool m_bArrivedA;
	protected bool m_bArrivedB;

	//------------------------------------------------------------------------------------------------
	protected int CountPasses()
	{
		int count;
		foreach (vector pass : ASAO_ScenarioFrameworkActionOncePerPass.s_aPasses)
		{
			if (vector.DistanceXZ(pass, m_vTrigger) < 5)
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! \return all fuel in the tanks of the truck, in liters
	protected float GetFuel(string truck)
	{
		FuelManagerComponent manager = FuelManagerComponent.Cast(GetSpawned(PREFIX + "TRUCK_" + truck).FindComponent(FuelManagerComponent));
		array<BaseFuelNode> tanks = {};
		manager.GetFuelNodesList(tanks);
		float fuel;
		foreach (BaseFuelNode tank : tanks)
		{
			fuel += tank.GetFuel();
		}
		return fuel;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetWait(string slot)
	{
		SCR_TimedWaypoint waypoint = SCR_TimedWaypoint.Cast(GetSpawned(PREFIX + slot));
		if (!waypoint)
			return -1;

		return waypoint.GetHoldingTime();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetWait(string slot, float time)
	{
		SCR_TimedWaypoint waypoint = SCR_TimedWaypoint.Cast(GetSpawned(PREFIX + slot));
		if (waypoint)
			waypoint.SetHoldingTime(time);
	}

	//------------------------------------------------------------------------------------------------
	//! The group of whoever sits behind the wheel
	protected AIGroup GetDriverGroup(string truck)
	{
		SCR_BaseCompartmentManagerComponent seats = SCR_BaseCompartmentManagerComponent.Cast(GetSpawned(PREFIX + "TRUCK_" + truck).FindComponent(SCR_BaseCompartmentManagerComponent));
		array<IEntity> drivers = {};
		seats.GetOccupantsOfType(drivers, ECompartmentType.PILOT);
		if (drivers.IsEmpty())
			return null;

		AIControlComponent control = AIControlComponent.Cast(drivers[0].FindComponent(AIControlComponent));
		if (!control || !control.GetControlAIAgent())
			return null;

		return control.GetControlAIAgent().GetParentGroup();
	}

	//------------------------------------------------------------------------------------------------
	//! The whole drive takes too long. Puts the truck at its next stops, facing the next checkpoint.
	//! \return true once the driver goes on to Villeneuve
	protected bool SkipDrive(string truck)
	{
		AIGroup driver = GetDriverGroup(truck);
		if (!driver)
			return false;

		AIWaypoint current = driver.GetCurrentWaypoint();
		if (IsNewSecond())
		{
			array<AIWaypoint> stops = {};
			driver.GetWaypoints(stops);
			string text = string.Format("ASAO TEST: Truck %1 at %2, stops left:", truck, GetSpawned(PREFIX + "TRUCK_" + truck).GetOrigin());
			foreach (AIWaypoint stop : stops)
			{
				text += " " + GetStopName(stop);
			}
			Print(text);
		}

		string name = GetStopName(current);
		if (name == "WP_MOVE_END")
			return m_sPlaced == truck + "WP_MOVE_LEMOULE";

		if (name != "WP_MOVE_MIDDLE" && name != "WP_MOVE_LEMOULE" || m_sPlaced == truck + name)
			return false;

		m_sPlaced = truck + name;
		string checkpoint = "Trigger_Morton";
		if (name == "WP_MOVE_LEMOULE")
			checkpoint = "Trigger_LeMoule";

		vector place = current.GetOrigin();
		vector direction = GetGame().GetWorld().FindEntityByName(checkpoint).GetOrigin() - place;
		PutVehicle(GetSpawned(PREFIX + "TRUCK_" + truck), place[0], place[2], direction.ToYaw());
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected string GetStopName(AIWaypoint waypoint)
	{
		array<string> names = {"WP_WAIT_START_FIRST", "WP_MOVE_MIDDLE", "WP_MOVE_LEMOULE", "WP_MOVE_END", "WP_WAIT_END_SHORT", "WP_WAIT_END_LONG", "WP_BACK_LEMOULE", "WP_BACK_MIDDLE", "WP_BACK_START", "WP_WAIT_START_SHORT", "WP_WAIT_START_LONG", "WP_CYCLE_A", "WP_CYCLE_B"};
		foreach (string name : names)
		{
			if (waypoint && waypoint == GetSpawned(PREFIX + name))
				return name;
		}
		return "none";
	}

	[TestStep(TestStage.Main)]
	bool Step1_Ready()
	{
		if (!IsMissionReady() || !GetSpawned(PREFIX + "TRUCK_A") || !GetSpawned(PREFIX + "TRUCK_B"))
			return false;

		m_vStartA = GetSpawned(PREFIX + "TRUCK_A").GetOrigin();
		m_fFuelA = GetFuel("A");
		m_fFuelB = GetFuel("B");
		m_vEnd = GetGame().GetWorld().FindEntityByName(PREFIX + "WP_MOVE_END").GetOrigin();
		m_vTrigger = GetGame().GetWorld().FindEntityByName("Trigger_Villeneuf").GetOrigin();
		return true;
	}

	[TestStep(TestStage.Main)]
	bool Step2_LeavesAtStart()
	{
		if (!Waited(35))
			return false;

		float driven = vector.DistanceXZ(m_vStartA, GetSpawned(PREFIX + "TRUCK_A").GetOrigin());
		Check(driven > 50, "The first truck leaves at the start, it drove " + driven + " m");
		return true;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step3_SkipDriveA()
	{
		return SkipDrive("A");
	}

	[TestStep(TestStage.Main, 90)]
	bool Step4_SkipDriveB()
	{
		// the first truck needs time to drive away
		if (!m_bSkippingB)
		{
			m_bSkippingB = Waited(15);
			return false;
		}

		return SkipDrive("B");
	}

	[TestStep(TestStage.Main, 300)]
	bool Step5_FirstPass()
	{
		if (IsNewSecond() && Math.Mod(Math.Floor(Now()), 5) == 0)
			Print(string.Format("ASAO TEST: trucks at %1 and %2, passes %3", GetSpawned(PREFIX + "TRUCK_A").GetOrigin(), GetSpawned(PREFIX + "TRUCK_B").GetOrigin(), CountPasses()));

		if (CountPasses() == 0)
			return false;

		float first = GetWait("WP_WAIT_END_SHORT");
		float last = GetWait("WP_WAIT_END_LONG");
		Check(first >= 180 && first <= 270, "The first one to leave waits 3 to 4.5 minutes, it is " + first + " s");
		Check(last == first + 90 && last <= 360, "The other one waits 90 s longer, it is " + last + " s");
		// no need to wait that long in a test, but the 90 s between them stay
		SetWait("WP_WAIT_END_SHORT", 15);
		SetWait("WP_WAIT_END_LONG", 105);
		return true;
	}

	[TestStep(TestStage.Main, 240)]
	bool Step6_WaitAndLeave()
	{
		if (!IsNewSecond())
			return false;

		float a = vector.DistanceXZ(GetSpawned(PREFIX + "TRUCK_A").GetOrigin(), m_vEnd);
		float b = vector.DistanceXZ(GetSpawned(PREFIX + "TRUCK_B").GetOrigin(), m_vEnd);
		if (a < 55)
			m_bArrivedA = true;
		if (b < 55)
			m_bArrivedB = true;
		if (m_bArrivedA && a > 150 && m_fLeftA < 0)
			m_fLeftA = Now();
		if (m_bArrivedB && b > 150 && m_fLeftB < 0)
			m_fLeftB = Now();

		if (Math.Mod(Math.Floor(Now()), 5) == 0)
			Print(string.Format("ASAO TEST: first truck %1 m, second truck %2 m from the end, passes %3", a, b, CountPasses()));

		return m_fLeftA > 0 && m_fLeftB > 0;
	}

	[TestStep(TestStage.Main)]
	void Step7_Check()
	{
		Check(m_fLeftB < m_fLeftA, "The rear truck leaves first");
		array<string> trucks = {"A", "B"};
		foreach (string truck : trucks)
		{
			string next;
			AIGroup driver = GetDriverGroup(truck);
			if (driver)
				next = GetStopName(driver.GetCurrentWaypoint());
			Check(next.StartsWith("WP_BACK"), "Truck " + truck + " drives back, its next stop is " + next);
		}
		// they would run dry on their third trip otherwise
		Check(m_fFuelA > 0 && m_fFuelB > 0, string.Format("The trucks start with fuel, it is %1 l and %2 l", m_fFuelA, m_fFuelB));
		Check(GetFuel("A") > m_fFuelA - 1, string.Format("The first truck uses no fuel, it went from %1 l to %2 l", m_fFuelA, GetFuel("A")));
		Check(GetFuel("B") > m_fFuelB - 1, string.Format("The second truck uses no fuel, it went from %1 l to %2 l", m_fFuelB, GetFuel("B")));
		Check(CountPasses() == 1, "Crucible reports Villeneuve once for both trucks and not when they leave, it was " + CountPasses());
	}
}
