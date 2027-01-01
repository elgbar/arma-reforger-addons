class ASAO_LancreSuite : ASAO_SuiteBase
{
}

//! After the delivery to Lancre, its squad walks to the new FARP. The FARP appears and the camp disappears once the player is 750 m away from both
[Test(ASAO_LancreSuite, 200)]
class ASAO_Lancre_Farp : ASAO_CaseBase
{
	protected static const string SQUAD = "HILLS_SUPPLY_B_DEFENDERS";
	protected static const string FARP = "FARP_LANCRE";
	protected static const float MIN_PROGRESS = 70;
	//! Trees and bushes that stand in the way of a helicopter which comes from the sea
	protected ref array<vector> m_aPlantSpots = {"11944.8 19.359 1907", "11945.75 19.055 1917", "11949.85 18.539 1929.85", "11965.75 16.019 1949.35"};
	protected int m_iPlants;
	protected bool m_bDelivered;
	protected bool m_bHovering;
	protected float m_fStart;

	//------------------------------------------------------------------------------------------------
	//! \return the distance between the squad and the FARP
	protected float GetDistance()
	{
		float distance = -1;
		vector goal = GetGame().GetWorld().FindEntityByName("HILLS_SUPPLY_B_WALK").GetOrigin();
		foreach (ChimeraCharacter soldier : GetLiving(SQUAD))
			distance = Math.Max(distance, vector.DistanceXZ(soldier.GetOrigin(), goal));
		return distance;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CountPlant(IEntity entity)
	{
		if (Tree.Cast(entity))
			m_iPlants++;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPlants(int wanted, string when)
	{
		m_iPlants = 0;
		foreach (vector spot : m_aPlantSpots)
			GetGame().GetWorld().QueryEntitiesBySphere(spot, 5, CountPlant);
		Check(m_iPlants == wanted, string.Format("%1 plants stand in the way %2, they are %3", wanted, when, m_iPlants));
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckPlaces(bool isChanged, string when)
	{
		bool farp = GetLayer(FARP) && GetLayer(FARP).GetIsInitiated();
		bool camp = GetSpawned("HILLS_SUPPLY_B_CAR") || GetGame().GetWorld().FindEntityByName("Lancre_Crates") || GetGame().GetWorld().FindEntityByName("Lancre_Supply");
		bool whole = GetSpawned("HILLS_SUPPLY_B_CAR") && GetGame().GetWorld().FindEntityByName("Lancre_Crates") && GetGame().GetWorld().FindEntityByName("Lancre_Supply");
		Check(farp == isChanged, string.Format("FARP %1: %2", when, farp));
		if (isChanged)
			Check(!camp, "Nothing of the camp is left " + when);
		else
			Check(whole, "The camp is complete " + when);
	}

	[TestStep(TestStage.Main, 60)]
	bool Step1_Deliver()
	{
		if (!IsMissionReady() || !GetLayer("EASTCOAST_SUPPLY") || !GetTask("EASTCOAST_SUPPLY"))
			return false;

		if (!m_bDelivered)
		{
			m_bDelivered = true;
			SCR_ScenarioFrameworkLayerTask.Cast(GetLayer("EASTCOAST_SUPPLY")).ASAO_TestComplete();
		}
		if (!GetLayer(SQUAD) || !GetTask("HILLS_SUPPLY"))
			return false;

		if (!m_bHovering)
		{
			m_bHovering = true;
			HoverNear(SQUAD);
		}
		if (!IsTeamComplete(SQUAD) || !Waited(2))
			return false;

		SCR_ScenarioFrameworkLayerTask.Cast(GetLayer("HILLS_SUPPLY")).ASAO_TestComplete();
		return true;
	}

	[TestStep(TestStage.Main, 30)]
	bool Step2_StillThere()
	{
		if (!Waited(12))
			return false;
		CheckPlaces(false, "while the player is there");
		CheckPlants(8, "while the player is there");
		m_fStart = GetDistance();
		MoveHelicopter("0 200 2500");
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step3_Away()
	{
		if (!Waited(40))
			return false;
		CheckPlaces(true, "after the player has left");
		CheckPlants(0, "after the player has left");
		float distance = GetDistance();
		Check(distance >= 0 && m_fStart - distance > MIN_PROGRESS, string.Format("The squad walks to the FARP, it was %1 m away and is %2 m away now", Math.Round(m_fStart), Math.Round(distance)));

		array<string> boxes = {"FARP4Repair", "FARP4Rockets", "FARP4Equipment", "FARP4Medical", "FARP4Ammo"};
		foreach (string box : boxes)
		{
			IEntity entity = GetSpawned(box);
			SCR_ResourceComponent resources;
			if (entity)
				resources = SCR_ResourceComponent.Cast(entity.FindComponent(SCR_ResourceComponent));
			Check(resources && !resources.IsResourceTypeEnabled(EResourceType.SUPPLIES), box + " works without supplies");
		}
		return true;
	}
}
