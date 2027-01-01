class ASAO_ConvoySuite : ASAO_SuiteBase
{
}

//! The trucks leave at the start, Crucible reports them once at each checkpoint, and they stay in Villeneuve, where more soldiers defend them
[Test(ASAO_ConvoySuite, 60)]
class ASAO_Convoy_VisitsVilleneuve : ASAO_CaseBase
{
	protected static const string PREFIX = "HILLS_SEARCH_ATTACK_SUPPLYTRUCK_";
	protected vector m_vStartA;
	protected vector m_vEnd;
	protected string m_sPlaced;
	protected bool m_bPlacedAtPass;
	protected bool m_bPlacedAtMorton;
	protected bool m_bSkippingB;
	protected bool m_bHovering;

	//------------------------------------------------------------------------------------------------
	protected int CountLine(string name)
	{
		int count;
		foreach (string line : SCR_ScenarioFrameworkActionVoiceOverPlayLine.s_aASAO_TestLines)
		{
			if (line == name)
				count++;
		}
		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetDistanceToEnd(string truck)
	{
		return vector.DistanceXZ(GetSpawned(PREFIX + "TRUCK_" + truck).GetOrigin(), m_vEnd);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true if a living soldier sits in the mounted weapon
	protected bool IsManned(IEntity weapon)
	{
		if (!weapon)
			return false;

		BaseCompartmentManagerComponent seats = BaseCompartmentManagerComponent.Cast(weapon.FindComponent(BaseCompartmentManagerComponent));
		if (!seats)
			return false;

		array<BaseCompartmentSlot> slots = {};
		seats.GetCompartments(slots);
		return !slots.IsEmpty() && slots[0].GetOccupant() && SCR_DamageManagerComponent.GetDamageManager(slots[0].GetOccupant()).GetState() != EDamageState.DESTROYED;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity GetTurret()
	{
		IEntity vehicle = GetSpawned(PREFIX + "DEFENCE_BTR");
		if (!vehicle)
			return null;

		EntitySlotInfo slot = SlotManagerComponent.Cast(vehicle.FindComponent(SlotManagerComponent)).GetSlotByName("Turret");
		if (!slot)
			return null;

		return slot.GetAttachedEntity();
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
		array<string> names = {"WP_WAIT_START_FIRST", "WP_MOVE_MIDDLE", "WP_MOVE_LEMOULE", "WP_MOVE_END"};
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
		m_vEnd = GetGame().GetWorld().FindEntityByName(PREFIX + "WP_MOVE_END").GetOrigin();
		Check(GetSpawned(PREFIX + "DEFENCE_BTR") == null, "The defenders are not there yet");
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

	[TestStep(TestStage.Main)]
	bool Step3_SaintPierresPass()
	{
		if (!m_bPlacedAtPass)
		{
			vector pass = GetGame().GetWorld().FindEntityByName("Trigger_PetersPass").GetOrigin();
			PutVehicle(GetSpawned(PREFIX + "TRUCK_A"), pass[0], pass[2]);
			m_bPlacedAtPass = true;
		}
		return Waited(5);
	}

	[TestStep(TestStage.Main)]
	bool Step3b_Morton()
	{
		if (!m_bPlacedAtMorton)
		{
			vector morton = GetGame().GetWorld().FindEntityByName("Trigger_Morton").GetOrigin();
			PutVehicle(GetSpawned(PREFIX + "TRUCK_A"), morton[0], morton[2]);
			m_bPlacedAtMorton = true;
		}
		return Waited(5);
	}

	[TestStep(TestStage.Main, 90)]
	bool Step4_SkipDriveA()
	{
		return SkipDrive("A");
	}

	[TestStep(TestStage.Main, 90)]
	bool Step5_SkipDriveB()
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
	bool Step6_Arrives()
	{
		if (IsNewSecond() && Math.Mod(Math.Floor(Now()), 5) == 0)
			Print(string.Format("ASAO TEST: 0 trucks %1 m and %2 m from the end, line in Villeneuve %3", GetDistanceToEnd("A"), GetDistanceToEnd("B"), CountLine("SAD_CONVOY_CP4")));

		return GetDistanceToEnd("A") < 55 && GetDistanceToEnd("B") < 55;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step7_StaysAndIsDefended()
	{
		if (!Waited(60))
			return false;

		Check(GetDistanceToEnd("A") < 55 && GetDistanceToEnd("B") < 55, string.Format("Both trucks stay in Villeneuve, they are %1 m and %2 m from the end", GetDistanceToEnd("A"), GetDistanceToEnd("B")));
		for (int i = 1; i <= 4; i++)
		{
			Check(CountLine("SAD_CONVOY_CP" + i) == 1, string.Format("Crucible reports checkpoint %1 once, it was %2", i, CountLine("SAD_CONVOY_CP" + i)));
		}

		// nobody is near, so nothing distracts them
		array<string> crew = {"DRIVER", "GUNNER"};
		foreach (string name : crew)
		{
			ChimeraCharacter man = ChimeraCharacter.Cast(GetSpawned(PREFIX + "DEFENCE_BTR_" + name));
			if (man)
				Print(string.Format("ASAO TEST: 0 %1 of the BTR at %2, in a vehicle %3, state %4", name, man.GetOrigin(), man.IsInVehicle(), SCR_DamageManagerComponent.GetDamageManager(man).GetState()));
			else
				Print("ASAO TEST: 0 the BTR has no " + name);
		}
		Check(IsManned(GetTurret()), "There is a gunner in the BTR");
		Check(IsManned(GetSpawned(PREFIX + "DEFENCE_BTR")), "There is a driver in the BTR");
		IEntity vehicle = GetSpawned(PREFIX + "DEFENCE_BTR");
		if (vehicle)
		{
			Check(vehicle.GetWorldTransformAxis(1)[1] > 0.9, "The BTR stands upright");
			Check(SCR_DamageManagerComponent.GetDamageManager(vehicle).GetState() == EDamageState.UNDAMAGED, "The BTR is not damaged");
		}
		return true;
	}

	//! The soldiers on foot only appear when somebody is near
	[TestStep(TestStage.Main, 120)]
	bool Step8_Soldiers()
	{
		if (!m_bHovering)
		{
			HoverNear(PREFIX + "DEFENCE_SQUAD");
			m_bHovering = true;
		}

		array<string> teams = {PREFIX + "DEFENCE_SQUAD", PREFIX + "DEFENCE_FIRETEAM"};
		foreach (string team : teams)
		{
			if (!IsTeamComplete(team))
				return false;
		}
		if (!Waited(20))
			return false;

		int count;
		foreach (string team : teams)
		{
			foreach (ChimeraCharacter soldier : GetLiving(team))
			{
				float distance = vector.DistanceXZ(soldier.GetOrigin(), m_vEnd);
				Check(distance < 90, "A soldier on foot is near the trucks, it is " + distance + " m");
				count++;
			}
		}
		Check(count == 10, "Ten soldiers on foot defend the trucks, it is " + count);
		Check(IsManned(GetTurret()), "The gunner stays in the BTR when the helicopter comes");
		return true;
	}
}
