class ASAO_SuppliesSuite : ASAO_SuiteBase
{
}

//! The crew talks about the purple smoke of a delivery only when the supplies are on board
//! -asaoSite A tests Andres Beacon and Lancre, C the crossroad and the castle
[Test(ASAO_SuppliesSuite, 60)]
class ASAO_Supplies_Smoke : ASAO_VoiceBase
{
	protected static const string LINE = "SOUND_VO_SUPPLYTRANSPORT_RENDEZVOUSARRIVAL_GOOSE";
	protected ref array<string> m_aPlaces = {"EASTCOAST_SUPPLY_CROSSROAD_SMOKE", "HILLS_SUPPLY_A_SUPPLYAREA_SMOKE"};
	//! The deliveries before the second place, it appears once they are done
	protected ref array<string> m_aBefore = {"EASTCOAST_SUPPLY", "HILLS_SUPPLY"};

	//------------------------------------------------------------------------------------------------
	protected void SetSupplies(float value)
	{
		SCR_ResourceContainer container = SCR_ResourceComponent.FindResourceComponent(GetSpawned("HELICOPTER_SLOT")).GetContainer(EResourceType.SUPPLIES);
		container.SetResourceValue(value);
		Check(container.GetResourceValue() == value, string.Format("The helicopter carries %1 supplies, wanted %2", container.GetResourceValue(), value));
	}

	//------------------------------------------------------------------------------------------------
	protected void Arrive(int place)
	{
		SetSupplies(0);
		m_System.m_aASAO_TestLines.Clear();
		HoverNear(m_aPlaces[place]);
	}

	//------------------------------------------------------------------------------------------------
	//! The line waits until the crew has finished its small talk
	protected bool IsSilent(float seconds)
	{
		return Listened(seconds) && !m_System.IsPlaying();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsQuiet(int place)
	{
		if (!IsSilent(5))
			return false;

		Check(CountLine(LINE) == 0, m_aPlaces[place] + " without supplies: nobody talks about the smoke, heard" + GetLines());
		SetSupplies(200);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsHeard(int place)
	{
		if (!IsSilent(5))
			return false;

		Check(CountLine(LINE) == 1, m_aPlaces[place] + " with supplies: the smoke is mentioned once, heard" + GetLines());
		return true;
	}

	[TestStep(TestStage.Main, 90)]
	bool Step1_FlyThere()
	{
		if (!IsBriefingOver())
			return false;

		string site;
		System.GetCLIParam("asaoSite", site);
		if (site == "A")
		{
			m_aPlaces = {"EASTCOAST_SUPPLY_ANDRESBEACON_SMOKE", "HILLS_SUPPLY_B_SMOKE_FIA"};
			m_aBefore = {"EASTCOAST_SUPPLY"};
		}

		Arrive(0);
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step2_Empty()
	{
		return IsQuiet(0);
	}

	[TestStep(TestStage.Main, 60)]
	bool Step3_Loaded()
	{
		return IsHeard(0);
	}

	[TestStep(TestStage.Main, 60)]
	bool Step4_NextDelivery()
	{
		if (!IsNewSecond())
			return false;

		if (m_aBefore.IsEmpty())
		{
			if (!GetSpawned(m_aPlaces[1]))
				return false;

			Arrive(1);
			return true;
		}

		SCR_ScenarioFrameworkLayerTask delivery = SCR_ScenarioFrameworkLayerTask.Cast(GetLayer(m_aBefore[0]));
		if (!delivery || !GetTask(m_aBefore[0]))
			return false;

		delivery.ASAO_TestComplete();
		m_aBefore.RemoveOrdered(0);
		return false;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step5_Empty()
	{
		return IsQuiet(1);
	}

	[TestStep(TestStage.Main, 60)]
	bool Step6_Loaded()
	{
		return IsHeard(1);
	}
}
