class ASAO_MapSuite : ASAO_SuiteBase
{
}

//! The icon used to be in the search area of the BRDM, away from the convoy's route
[Test(ASAO_MapSuite, 60)]
class ASAO_Map_IconOnRoute : ASAO_CaseBase
{
	[TestStep(TestStage.Main)]
	bool Step1_Check()
	{
		if (!IsMissionReady())
			return false;

		vector icon = GetTask("HILLS_SEARCH_ATTACK_SUPPLYTRUCK").GetTaskPosition();
		// one of the dots in the middle of the route
		float distance = vector.DistanceXZ(icon, GetGame().GetWorld().FindEntityByName("SlotMarker64").GetOrigin());
		Check(distance < 5, string.Format("The icon is on the middle of the route, it is at %1, %2 m away", icon, distance));
		return true;
	}
}

//! There used to be a second circle that stayed after the BRDM was destroyed
[Test(ASAO_MapSuite, 60)]
class ASAO_Map_CircleOfBrdm : ASAO_CaseBase
{
	//------------------------------------------------------------------------------------------------
	protected int CountCircles()
	{
		int count;
		vector center = GetGame().GetWorld().FindEntityByName("HILLS_SEARCH_ATTACK_BRDM_AREAMARKER").GetOrigin();
		foreach (SCR_MapMarkerEntity marker : SCR_MapMarkerManagerComponent.GetInstance().GetDynamicMarkers())
		{
			if (SCR_MapMarkerDotCircle.Cast(marker) && vector.DistanceXZ(marker.GetOrigin(), center) < 100)
				count++;
		}
		return count;
	}

	[TestStep(TestStage.Main)]
	bool Step1_Before()
	{
		if (!IsMissionReady())
			return false;

		Check(CountCircles() == 1, string.Format("The BRDM has one circle, it has %1", CountCircles()));
		SCR_ScenarioFrameworkLayerTask.Cast(GetLayer("HILLS_SEARCH_ATTACK_BRDM")).ASAO_TestComplete();
		return true;
	}

	[TestStep(TestStage.Main)]
	bool Step2_After()
	{
		if (!Waited(3))
			return false;

		Check(GetState("HILLS_SEARCH_ATTACK_BRDM") == "COMPLETED" && CountCircles() == 0, string.Format("No circle is left once the BRDM is destroyed, there are %1", CountCircles()));
		return true;
	}
}
