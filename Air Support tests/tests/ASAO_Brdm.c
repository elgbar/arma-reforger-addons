class ASAO_BrdmSuite : ASAO_SuiteBase
{
}

//! The BRDM near Levie patrols with a full crew, even when nobody is near. The crew does not get out when it is stuck.
[Test(ASAO_BrdmSuite, 60)]
class ASAO_Brdm_Patrol : ASAO_CaseBase
{
	protected bool m_bStuck;
	protected vector m_vHeldAt;

	//------------------------------------------------------------------------------------------------
	protected bool IsSeated(string name, ECompartmentType type)
	{
		ChimeraCharacter man = ChimeraCharacter.Cast(GetSpawned(name));
		if (!man || !man.IsInVehicle())
			return false;

		BaseCompartmentSlot seat = man.GetCompartmentAccessComponent().GetCompartment();
		return seat && seat.GetType() == type && seat.GetVehicle() == GetSpawned("HILLS_SEARCH_ATTACK_VEHICLE");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckCrew(string when)
	{
		Check(IsSeated("HILLS_SEARCH_ATTACK_CREW", ECompartmentType.PILOT), "Driver is in the BRDM " + when);
		Check(IsSeated("HILLS_SEARCH_ATTACK_GUNNER", ECompartmentType.TURRET), "Gunner is in the BRDM " + when);
	}

	//------------------------------------------------------------------------------------------------
	//! The patrol is a ring that begins with the point next to the BRDM
	protected void CheckRoute()
	{
		AIWaypointCycle cycle = AIWaypointCycle.Cast(GetSpawned("HILLS_SEARCH_ATTACK_WP_CYCLE"));
		array<AIWaypoint> route = {};
		if (cycle)
			cycle.GetWaypoints(route);

		array<string> names = {"SAD_SlotWaypoint1", "SAD_SlotWaypoint2", "SAD_SlotWaypoint3", "SAD_SlotWaypoint4", "SAD_SlotWaypoint5"};
		string order;
		bool correct = route.Count() == names.Count();
		foreach (int i, AIWaypoint point : route)
		{
			foreach (string name : names)
			{
				if (GetSpawned(name) == point)
					order += " " + name;
			}
			if (correct && GetSpawned(names[i]) != point)
				correct = false;
		}
		Check(correct, "Patrol order is" + order);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMoveFailed(int moveResult, IEntity vehicleUsed, bool isWaypointRelated, vector moveLocation)
	{
		if (vehicleUsed && moveResult == EMoveError.STUCK)
			m_bStuck = true;
	}

	//------------------------------------------------------------------------------------------------
	[TestStep(TestStage.Main, 90)]
	bool Step1_Drives()
	{
		if (!IsMissionReady() || !Waited(25))
			return false;

		CheckRoute();
		CheckCrew("after 25 seconds");
		IEntity vehicle = GetSpawned("HILLS_SEARCH_ATTACK_VEHICLE");
		float distance = vector.Distance(vehicle.GetOrigin(), GetLayer("HILLS_SEARCH_ATTACK_VEHICLE").GetOwner().GetOrigin());
		Check(distance > 10, string.Format("BRDM has left its place, %1 m", Math.Round(distance)));

		SCR_ScenarioFrameworkSlotAI driver = SCR_ScenarioFrameworkSlotAI.Cast(GetLayer("HILLS_SEARCH_ATTACK_CREW"));
		if (driver && driver.m_AIGroup)
			SCR_AIGroupUtilityComponent.Cast(driver.m_AIGroup.FindComponent(SCR_AIGroupUtilityComponent)).GetOnMoveFailed().Insert(OnMoveFailed);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Holds it in place. The game gives up after 15 seconds and orders everybody out, that takes another 10 seconds.
	[TestStep(TestStage.Main, 60)]
	bool Step2_Stuck()
	{
		IEntity vehicle = GetSpawned("HILLS_SEARCH_ATTACK_VEHICLE");
		vehicle.GetPhysics().SetVelocity(vector.Zero);
		vehicle.GetPhysics().SetAngularVelocity(vector.Zero);
		if (!Waited(32))
			return false;

		m_vHeldAt = vehicle.GetOrigin();
		Check(m_bStuck, "The game has noticed that the BRDM is stuck");
		CheckCrew("while it is stuck");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	[TestStep(TestStage.Main, 60)]
	bool Step3_DrivesOn()
	{
		if (!Waited(20))
			return false;

		float distance = vector.Distance(GetSpawned("HILLS_SEARCH_ATTACK_VEHICLE").GetOrigin(), m_vHeldAt);
		Check(distance > 10, string.Format("BRDM drives on, %1 m", Math.Round(distance)));
		CheckCrew("when it drives on");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Only the BRDM itself counts for the objective
	[TestStep(TestStage.Main)]
	bool Step4_Destroyed()
	{
		string before = GetState("HILLS_SEARCH_ATTACK_BRDM");
		Check(before != "COMPLETED" && before != "NOT THERE", "Objective is open before, " + before);
		SCR_DamageManagerComponent.GetDamageManager(GetSpawned("HILLS_SEARCH_ATTACK_VEHICLE")).SetHealthScaled(0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	[TestStep(TestStage.Main)]
	bool Step5_Completed()
	{
		if (!Waited(3))
			return false;

		Check(GetState("HILLS_SEARCH_ATTACK_BRDM") == "COMPLETED", "Objective is done once the BRDM is destroyed, " + GetState("HILLS_SEARCH_ATTACK_BRDM"));
		return true;
	}
}
