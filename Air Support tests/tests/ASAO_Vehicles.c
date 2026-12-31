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
