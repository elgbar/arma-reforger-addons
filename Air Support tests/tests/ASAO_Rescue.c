class ASAO_RescueBase : ASAO_CaseBase
{
	protected string m_sSite;
	protected bool m_bWalked;
	protected bool m_bHovering;
	protected ref map<IEntity, vector> m_mStart = new map<IEntity, vector>();

	//------------------------------------------------------------------------------------------------
	protected string GetSquad()
	{
		return "HILLS_SAR_" + m_sSite + "_PILOT";
	}

	//------------------------------------------------------------------------------------------------
	protected bool Prepare()
	{
		System.GetCLIParam("asaoSite", m_sSite);
		if (!m_bHovering)
		{
			if (!IsMissionReady())
				return false;

			HoverNear(GetSquad());
			m_bHovering = true;
		}

		if (!IsTeamComplete(GetSquad()) || !Waited(2))
			return false;

		Check(GetLiving(GetSquad()).Count() == 2, "Two pilots wait at crash site " + m_sSite);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void LandAtPilots()
	{
		array<ChimeraCharacter> pilots = GetLiving(GetSquad());
		if (pilots.IsEmpty())
			return;

		vector spot;
		if (m_sSite == "C")
			spot = "9632.22 0 5253.78";
		else
			spot = FindFlatSpot(pilots[0].GetOrigin(), 18);

		PutVehicle(GetSpawned("HELICOPTER_SLOT"), spot[0], spot[2]);
		foreach (ChimeraCharacter pilot : pilots)
		{
			m_mStart.Set(pilot, pilot.GetOrigin());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return true once all pilots sit in the helicopter
	protected bool ArePilotsAboard()
	{
		IEntity helicopter = GetSpawned("HELICOPTER_SLOT");
		array<ChimeraCharacter> pilots = GetLiving(GetSquad());
		bool allAboard = !pilots.IsEmpty();
		bool newSecond = IsNewSecond();
		string text;
		foreach (ChimeraCharacter pilot : pilots)
		{
			bool aboard = pilot.IsInVehicle() && pilot.GetRootParent() == helicopter;
			if (!aboard)
				allAboard = false;

			if (!aboard && m_mStart.Contains(pilot) && vector.Distance(m_mStart.Get(pilot), pilot.GetOrigin()) > 3)
				m_bWalked = true;

			text += string.Format(" | pilot %1 m away, aboard %2", vector.Distance(helicopter.GetOrigin(), pilot.GetOrigin()), aboard);
		}

		if (newSecond)
		{
			Physics physics = helicopter.GetPhysics();
			VehicleHelicopterSimulation simulation = VehicleHelicopterSimulation.Cast(helicopter.FindComponent(VehicleHelicopterSimulation));
			vector position = helicopter.GetOrigin();
			Print(string.Format("ASAO TEST: contact %1, awake %2, speed %3, spin %4, over ground %5, over surface %6%7", simulation.HasAnyGroundContact(), physics.IsActive(), physics.GetVelocity().Length(), physics.GetAngularVelocity().Length(), SCR_TerrainHelper.GetHeightAboveTerrain(position), position[1] - GetSurfaceY(position[0], position[2], helicopter), text));
		}

		return allAboard;
	}
}

class ASAO_BoardingSuite : ASAO_SuiteBase
{
}

//! The pilots get into the helicopter at the crash site
[Test(ASAO_BoardingSuite, 60)]
class ASAO_Boarding_PilotsGetIn : ASAO_RescueBase
{
	[TestStep(TestStage.Main)]
	bool Step1_Ready()
	{
		return Prepare();
	}

	[TestStep(TestStage.Main)]
	void Step2_Land()
	{
		LandAtPilots();
	}

	[TestStep(TestStage.Main, 90)]
	bool Step3_Board()
	{
		return ArePilotsAboard();
	}

	[TestStep(TestStage.Main)]
	bool Step4_NextStep()
	{
		if (!Waited(10))
			return false;

		Print(string.Format("ASAO TEST: Pilots walked by themselves: %1", m_bWalked));
		Check(GetState("HILLS_SAR_PICKUP_" + m_sSite) == "COMPLETED", "The pick-up step is completed, it is " + GetState("HILLS_SAR_PICKUP_" + m_sSite));
		Check(GetTask("DROP_OFF_HOSPITAL_SAR") != null, "The hospital step has appeared");
		return true;
	}
}

class ASAO_EndingSuite : ASAO_SuiteBase
{
}

//! With all other objectives done, the rescue leads to the victory screen
[Test(ASAO_EndingSuite, 60)]
class ASAO_Ending_AllDoneIsVictory : ASAO_RescueBase
{
	protected ref array<string> m_aObjectives = {
		"CENTRAL_TASK_DESTROY_FUEL", "CAS_TASK_MONTIGNAC_SOUTH", "CENTRAL_EXTRACTION_TASK", "CENTRAL_TASK_AREA_SEARCH_ATTACK",
		"CAS_MONTIGNAC_EAST", "EASTCOAST_SUPPLY", "EAST_COAST_TRANSPORT_TASK", "HILLS_TRANSPORT", "HILLS_ATTACK_REGINA_MI8",
		"HILLS_SUPPLY", "HILLS_SUPPLY_CASTLE", "HILLS_SEARCH_ATTACK_BRDM", "HILLS_SEARCH_ATTACK_SUPPLYTRUCK",
		"HILLS_ATTACK_REGINA_RELAY", "WEST_COAST_SEARCH_ATTACK", "WEST_COAST_CAS_CALVARYHILL", "WEST_COAST_TRANSPORT",
		"WEST_COAST_DESTROY", "WEST_COAST_CAS_AMBUSH"
	};

	[TestStep(TestStage.Main)]
	bool Step1_Ready()
	{
		return Prepare();
	}

	[TestStep(TestStage.Main)]
	bool Step2_CompleteOthers()
	{
		foreach (int i, string objective : m_aObjectives)
		{
			if (!GetTask(objective))
				continue;

			SCR_ScenarioFrameworkLayerTask.Cast(GetLayer(objective)).ASAO_TestComplete();
			m_aObjectives.RemoveOrdered(i);
			return false;
		}

		return m_aObjectives.IsEmpty();
	}

	[TestStep(TestStage.Main)]
	bool Step3_CheckNineteen()
	{
		if (!Waited(3))
			return false;

		Check(GetCounter("TASK_FINISHED_COUNTER") == 19, "19 objectives count as finished, it is " + GetCounter("TASK_FINISHED_COUNTER"));
		Check(GetCounter("TASK_PROGRESS_COUNTER") == 19, "19 objectives count as progress, it is " + GetCounter("TASK_PROGRESS_COUNTER"));
		Check(GetState("END_TASK") == "NOT THERE", "The return to base has not started yet");
		LandAtPilots();
		return true;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step4_Board()
	{
		return ArePilotsAboard();
	}

	[TestStep(TestStage.Main)]
	bool Step5_FlyToHospital()
	{
		if (!GetTask("DROP_OFF_HOSPITAL_SAR") || !Waited(2))
			return false;

		SCR_ScenarioFrameworkTask task = GetTask("DROP_OFF_HOSPITAL_SAR");
		Check(task.GetTaskDescription().Contains("FOB Arizona"), "The hospital step has the new text: " + task.GetTaskDescription());
		Check(task.GetTaskIconSetName() == "Icon_M_Task_Get_Out", "The hospital step has the drop-off icon: " + task.GetTaskIconSetName());

		vector pad = GetGame().GetWorld().FindEntityByName("DROP_OFF_HOSPITAL_SAR_TRIGGER").GetOrigin();
		PutVehicle(GetSpawned("HELICOPTER_SLOT"), pad[0], pad[2]);
		return true;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step6_Unload()
	{
		return GetState("HILLS_SAR") == "COMPLETED";
	}

	[TestStep(TestStage.Main)]
	bool Step7_CheckTwenty()
	{
		if (!Waited(5))
			return false;

		string allFinished;
		SCR_ScenarioFrameworkSystem.GetInstance().GetVariable("BIS_AllTaskFinished", allFinished);
		Check(GetCounter("TASK_FINISHED_COUNTER") == 20, "20 objectives count as finished, it is " + GetCounter("TASK_FINISHED_COUNTER"));
		Check(GetCounter("TASK_PROGRESS_COUNTER") == 20, "20 objectives count as progress, it is " + GetCounter("TASK_PROGRESS_COUNTER"));
		Check(allFinished == "1", "The mission knows that everything is done, it is " + allFinished);
		Check(GetState("END_TASK") == "CREATED" || GetState("END_TASK") == "ASSIGNED", "The return to base has started, it is " + GetState("END_TASK"));
		Check(GetEndScreen() == "VICTORY", "The end screen is VICTORY, it is " + GetEndScreen());
		Check(SCR_BaseGameMode.Cast(GetGame().GetGameMode()).IsRunning(), "The mission is still running");

		IEntity helicopter = GetSpawned("HELICOPTER_SLOT");
		vector pad = GetGame().GetWorld().FindEntityByName("END_TASK_LANDING_TRIGGER").GetOrigin();
		PutVehicle(helicopter, pad[0], pad[2]);
		return true;
	}

	[TestStep(TestStage.Main)]
	bool Step8_MissionEnds()
	{
		if (SCR_BaseGameMode.Cast(GetGame().GetGameMode()).IsRunning())
			return false;

		Check(GetEndScreen() == "VICTORY", "The mission ended with VICTORY, it is " + GetEndScreen());
		return true;
	}
}
