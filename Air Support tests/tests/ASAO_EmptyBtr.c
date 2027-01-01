class ASAO_EmptyBtrSuite : ASAO_SuiteBase
{
}

//! An empty BTR stands in Villeneuve. It is gone once the convoy has arrived and its defenders drive one, and it does not come back.
[Test(ASAO_EmptyBtrSuite, 200)]
class ASAO_EmptyBtr_Gone : ASAO_CaseBase
{
	protected static const string EMPTY_BTR = "VilleneufVehicleSlot2";
	protected static const string NEIGHBOUR = "VilleneufVehicleSlot1";
	protected static const string MANNED_BTR = "HILLS_SEARCH_ATTACK_SUPPLYTRUCK_DEFENCE_BTR";

	protected bool m_bHovering;

	[TestStep(TestStage.Main, 90)]
	bool Step1_Stands()
	{
		if (!IsMissionReady())
			return false;
		if (!m_bHovering)
		{
			m_bHovering = true;
			HoverNear(EMPTY_BTR);
		}
		if (!GetSpawned(EMPTY_BTR) || !GetSpawned(NEIGHBOUR))
			return false;

		Check(GetSpawned(MANNED_BTR) == null, "The defenders are not there yet");
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step2_ConvoyArrives()
	{
		if (!Waited(3))
			return false;

		SCR_ScenarioFrameworkSlotTrigger arrival = SCR_ScenarioFrameworkSlotTrigger.Cast(GetLayer("Trigger_Villeneuf"));
		foreach (SCR_ScenarioFrameworkActionBase action : arrival.m_aTriggerActions)
			action.OnActivate(arrival.GetOwner());
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step3_Gone()
	{
		if (!Waited(5))
			return false;

		Check(GetSpawned(EMPTY_BTR) == null, "The empty BTR is gone");
		Check(GetSpawned(NEIGHBOUR) != null, "The truck next to it is still there");
		Check(GetSpawned(MANNED_BTR) != null, "The BTR of the defenders is there");
		MoveHelicopter("3000 0 0");
		return true;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step4_Leave()
	{
		if (!Waited(12))
			return false;

		MoveHelicopter("-3000 0 0");
		return true;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step5_StaysGone()
	{
		if (!Waited(12))
			return false;

		Check(GetSpawned(NEIGHBOUR) != null, "The truck is still there when the player comes back");
		Check(GetSpawned(EMPTY_BTR) == null, "The empty BTR does not come back");
		return true;
	}
}
