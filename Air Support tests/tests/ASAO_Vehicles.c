class ASAO_VehiclesSuite : ASAO_SuiteBase
{
}

//! The game removes a vehicle 20 minutes after its crew got out. That must not happen to the convoy and the BRDM, their objectives need them.
[Test(ASAO_VehiclesSuite, 60)]
class ASAO_Vehicles_Stay : ASAO_CaseBase
{
	protected ref array<string> m_aNames = {"HILLS_SEARCH_ATTACK_SUPPLYTRUCK_TRUCK_A", "HILLS_SEARCH_ATTACK_SUPPLYTRUCK_TRUCK_B", "HILLS_SEARCH_ATTACK_VEHICLE"};
	protected SCR_GarbageSystem m_Cleanup;

	[TestStep(TestStage.Main)]
	bool Step1_Cleanup()
	{
		if (!IsMissionReady() || !Waited(10))
			return false;

		foreach (string name : m_aNames)
		{
			IEntity vehicle = GetSpawned(name);
			Check(vehicle != null, name + " is there at the start");
			if (!vehicle)
				continue;

			// the same as when the last one gets out
			m_Cleanup = SCR_GarbageSystem.GetByEntityWorld(vehicle);
			m_Cleanup.Insert(vehicle);
		}
		return true;
	}

	//! Ends the 20 minutes early. It skips what was added in the same moment.
	[TestStep(TestStage.Main)]
	bool Step2_EndWait()
	{
		if (!Waited(3))
			return false;

		if (m_Cleanup)
			m_Cleanup.Flush(1);
		return true;
	}

	[TestStep(TestStage.Main)]
	bool Step3_StillThere()
	{
		if (!Waited(5))
			return false;

		foreach (string name : m_aNames)
		{
			Check(GetSpawned(name) != null, name + " is still there after the cleanup");
		}
		return true;
	}
}

//! Vehicles that the AI drives may not run out of fuel. The player's helicopter uses fuel as usual.
[Test(ASAO_VehiclesSuite, 120)]
class ASAO_Vehicles_UseNoFuel : ASAO_CaseBase
{
	//! The engines of these run during the test
	protected ref array<string> m_aRunning = {"USTerritoryLife2Vehicle2", "NoMansLandSovietVehicle1"};
	protected ref array<string> m_aNames = {"AirportLayerBackgroundVehicle", "AirportParkedVehicle4", "USTerritoryLife1Vehicle", "USTerritoryLife3Vehicle", "USTerritoryLife4Vehicle", "USTerritoryLife5Vehicle", "HILLS_SEARCH_ATTACK_VEHICLE", "HILLS_SEARCH_ATTACK_SUPPLYTRUCK_TRUCK_A", "HILLS_SEARCH_ATTACK_SUPPLYTRUCK_TRUCK_B"};
	protected ref map<string, float> m_mFuel = new map<string, float>();
	protected float m_fHelicopterFuel;

	//------------------------------------------------------------------------------------------------
	//! \return all fuel in the tanks, in liters
	protected float GetFuel(notnull IEntity vehicle)
	{
		array<BaseFuelNode> tanks = {};
		FuelManagerComponent.Cast(vehicle.FindComponent(FuelManagerComponent)).GetFuelNodesList(tanks);
		float fuel;
		foreach (BaseFuelNode tank : tanks)
			fuel += tank.GetFuel();

		return fuel;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsRunning(notnull IEntity vehicle)
	{
		return VehicleControllerComponent.Cast(vehicle.FindComponent(VehicleControllerComponent)).IsEngineOn();
	}

	[TestStep(TestStage.Main, 60)]
	bool Step1_Settings()
	{
		if (!IsMissionReady() || !Waited(10))
			return false;

		array<string> names = {};
		names.InsertAll(m_aNames);
		names.InsertAll(m_aRunning);
		// these only appear with their objective or when somebody is near
		array<string> later = {"HospitalSetupVehicle1", "CAS_MONTIGNAC_SOUTH_USSR_BTR", "CAS_MONTIGNAC_EAST_BTR_A"};
		foreach (string name : later)
		{
			if (GetSpawned(name))
				names.Insert(name);
			else
				Print("ASAO TEST: 0 not there yet: " + name);
		}
		foreach (string name : names)
		{
			IEntity vehicle = GetSpawned(name);
			Check(vehicle != null, name + " is there");
			if (!vehicle)
				continue;

			SCR_FuelConsumptionComponent engine = SCR_FuelConsumptionComponent.Cast(vehicle.FindComponent(SCR_FuelConsumptionComponent));
			SCR_FuelConsumptionComponentClass settings = SCR_FuelConsumptionComponentClass.Cast(engine.GetComponentData(vehicle));
			Check(settings.m_fFuelConsumption == 0 && settings.m_fFuelConsumptionIdle == 0, string.Format("%1 uses no fuel, it is %2 and %3 l per hour", name, settings.m_fFuelConsumption, settings.m_fFuelConsumptionIdle));
		}

		array<string> start = {"HELICOPTER_SLOT"};
		start.InsertAll(m_aRunning);
		foreach (string name : start)
		{
			IEntity vehicle = GetSpawned(name);
			if (vehicle && !IsRunning(vehicle))
				VehicleControllerComponent.Cast(vehicle.FindComponent(VehicleControllerComponent)).ForceStartEngine();
		}
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step2_Measure()
	{
		if (m_mFuel.IsEmpty())
		{
			if (!Waited(5))
				return false;

			foreach (string name : m_aRunning)
			{
				Check(IsRunning(GetSpawned(name)), "The engine runs, " + name);
				m_mFuel.Set(name, GetFuel(GetSpawned(name)));
			}
			m_fHelicopterFuel = GetFuel(GetSpawned("HELICOPTER_SLOT"));
			return false;
		}

		if (!Waited(25))
			return false;

		foreach (string name, float before : m_mFuel)
		{
			IEntity vehicle = GetSpawned(name);
			Check(IsRunning(vehicle), "The engine is still running, " + name);
			Check(before > 1, string.Format("There is fuel at the start, %1 l, %2", before, name));
			Check(GetFuel(vehicle) > before - 0.001, string.Format("No fuel is used in 25 seconds, it was %1 l, %2", before - GetFuel(vehicle), name));
		}

		IEntity helicopter = GetSpawned("HELICOPTER_SLOT");
		Check(IsRunning(helicopter), "The engine of the helicopter is still running");
		Check(GetFuel(helicopter) < m_fHelicopterFuel - 0.5, string.Format("The helicopter uses fuel, it was %1 l in 25 seconds", m_fHelicopterFuel - GetFuel(helicopter)));
		return true;
	}
}
