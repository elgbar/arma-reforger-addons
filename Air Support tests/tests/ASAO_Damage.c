class ASAO_DamageSuite : ASAO_SuiteBase
{
}

//! The crew reports damage at the moment the warning icon lights up
//! -asaoSite A hits the parts, else the helicopter catches fire
[Test(ASAO_DamageSuite, 90)]
class ASAO_Damage_Warnings : ASAO_VoiceBase
{
	protected static const string FIRE = " SOUND_VO_ENGINEDAMAGE_GOOSE";
	protected string m_sSite;
	protected int m_iSeconds;

	//------------------------------------------------------------------------------------------------
	protected SCR_DamageManagerComponent GetDamage()
	{
		return SCR_DamageManagerComponent.GetDamageManager(GetSpawned("HELICOPTER_SLOT"));
	}

	//------------------------------------------------------------------------------------------------
	protected void SetHealth(string part, float health)
	{
		array<HitZone> hitZones = {};
		GetDamage().GetAllHitZonesInHierarchy(hitZones);
		foreach (HitZone hitZone : hitZones)
		{
			if (hitZone.GetName() == part)
				hitZone.SetHealthScaled(health);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SetFire(SCR_EBurningState state)
	{
		SCR_FlammableHitZone.Cast(GetDamage().GetDefaultHitZone()).SetFireState(state);
	}

	//------------------------------------------------------------------------------------------------
	protected void FillTanks()
	{
		array<BaseFuelNode> tanks = {};
		FuelManagerComponent.Cast(GetSpawned("HELICOPTER_SLOT").FindComponent(FuelManagerComponent)).GetFuelNodesList(tanks);
		foreach (BaseFuelNode tank : tanks)
		{
			tank.SetFuel(tank.GetMaxFuel());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Expect(string what, string lines)
	{
		Check(GetLines() == lines, string.Format("After %1 the crew says '%2', it was '%3'", what, lines, GetLines()));
		m_System.m_aASAO_TestLines.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void HitCockpit()
	{
		array<HitZone> hitZones = {};
		GetDamage().GetAllHitZonesInHierarchy(hitZones);
		int working;
		foreach (HitZone hitZone : hitZones)
		{
			if (hitZone.GetName() != "CockpitPanel")
				continue;

			vector place[3];
			place[0] = SCR_HitZone.Cast(hitZone).GetOwner().GetOrigin();
			place[1] = "0 0 1";
			place[2] = "0 0 1";
			SCR_DamageManagerComponent panel = SCR_DamageManagerComponent.GetDamageManager(SCR_HitZone.Cast(hitZone).GetOwner());
			panel.HandleDamage(new SCR_DamageContext(EDamageType.KINETIC, 300, place, SCR_HitZone.Cast(hitZone).GetOwner(), hitZone, Instigator.CreateInstigator(null), null, -1, -1));
			if (hitZone.GetHealthScaled() == 1)
				working++;
		}
		Check(working == 1, string.Format("The panel with the gauges survives a hit, panels intact %1", working));
	}

	[TestStep(TestStage.Main, 90)]
	bool Step1_Wait()
	{
		if (!IsBriefingOver())
			return false;

		System.GetCLIParam("asaoSite", m_sSite);
		GetDamage().EnableDamageHandling(true);
		m_System.m_aASAO_TestLines.Clear();
		return true;
	}

	[TestStep(TestStage.Main, 60)]
	bool Step2_Listen()
	{
		if (!IsNewSecond())
			return false;

		if (m_System.IsPlaying())
			m_System.ASAO_TestNext();

		m_iSeconds++;
		if (m_sSite != "A")
			return Burn();

		switch (m_iSeconds)
		{
			case 1: SetHealth("FuelTank_02", 0.8); SetHealth("Engine_01", 0.95); break;
			case 4: Expect("scratches, without an icon,", ""); SetHealth("FuelTank_02", 0.68); break;
			case 7: Expect("a leak", " SOUND_VO_FUELTANKDAMAGE_GOOSE"); break;
			case 16: SetHealth("RotorMain", 0.66); break;
			case 19: Expect("a hit on the rotor", " SOUND_VO_MAINROTORDAMAGED_GOOSE"); GetDamage().FullHeal(); break;
			case 28: SetHealth("Engine_01", 0.5); break;
			case 31: Expect("a repair and a hit on the engine", " SOUND_VO_ENGINEDAMAGE_GOOSE"); HitCockpit(); GetDamage().FullHeal(); FillTanks(); break;
			case 40: Expect("filling the tanks", ""); SetHealth("FuelTank_03", 0.95); break;
			case 43: Expect("a scratch on a full tank, which leaks at once,", " SOUND_VO_FUELTANKDAMAGE_GOOSE"); return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Burn()
	{
		switch (m_iSeconds)
		{
			case 1: SetFire(SCR_EBurningState.SMOKING_LIGHT); break;
			case 4: Expect("light smoke", FIRE); SetFire(SCR_EBurningState.SMOKING_IGNITING); break;
			case 7: Expect("the smoke gets worse right away", ""); break;
			case 14: Expect("the smoke turns into fire", FIRE); SetFire(SCR_EBurningState.BURNING); break;
			case 24: Expect("the fire goes on", ""); GetDamage().FullHeal(); break;
			case 27: Expect("a repair", ""); SetFire(SCR_EBurningState.BURNING); break;
			case 29: Expect("a new fire", FIRE); break;
			case 40: Expect("the new fire goes on", ""); return true;
		}
		return false;
	}
}
