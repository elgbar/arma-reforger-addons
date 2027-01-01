//! One warning of ASAO_ScenarioFrameworkActionWatchVehicleDamage.
[BaseContainerProps()]
class ASAO_VehicleDamageWarning
{
	[Attribute(desc: "Parts to watch. One damaged part is enough.", uiwidget: UIWidgets.ComboBox, enumType: EVehicleHitZoneGroup)]
	ref array<EVehicleHitZoneGroup> m_aParts;

	[Attribute(defvalue: "0.7", desc: "Warn when a part has this much health or less. 1 is intact, 0 is destroyed. Fuel tanks count as damaged while they leak, like the icon on the screen: a full tank leaks after any hit.", params: "0 1 0.01")]
	float m_fHealth;

	[Attribute(defvalue: "0", desc: "Drive shafts of a rotor only count once they are destroyed. They have no icon on the screen, and the rotor keeps turning until then.")]
	bool m_bShaftsOnlyIfDestroyed;

	[Attribute(defvalue: "0", desc: "Skip this warning if another one already applies")]
	bool m_bOnlyIfRestIntact;

	[Attribute(defvalue: "0", desc: "Warn when the vehicle is about to catch fire or burns, instead of watching parts. Does not wait for the pause between warnings.")]
	bool m_bFire;

	[Attribute(defvalue: "0", desc: "Warn when the vehicle smokes, from the moment a repair offers to extinguish it. The smoke can stop by itself or turn into fire.")]
	bool m_bSmoke;

	[Attribute(defvalue: "0", desc: "Skip this warning if the vehicle is about to catch fire or burns. Fire damages the parts too, so a line about a hit would be wrong.")]
	bool m_bSkipOnFire;

	[Attribute(desc: "What to do when the warning applies")]
	ref array<ref SCR_ScenarioFrameworkActionBase> m_aActions;

	bool m_bGiven;
}

//! Watches the parts of a vehicle and runs actions when they get damaged, for example to play a voice line.
//! Each warning is given once, and again only if the part has been repaired in between.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionWatchVehicleDamage : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Vehicle to watch (Optional if action is attached on Slot that spawns target entity)")]
	ref SCR_ScenarioFrameworkGet m_Getter;

	[Attribute(desc: "Warnings, most important first. Only one is given at a time.")]
	ref array<ref ASAO_VehicleDamageWarning> m_aWarnings;

	[Attribute(defvalue: "8", desc: "Shortest time between two warnings, in seconds", params: "0 inf 1")]
	int m_iPause;

	protected int m_iSecondsToWait;
	protected bool m_bSmokeReported;

	protected static const int CHECK_INTERVAL_MS = 1000;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		if (!ValidateInputEntity(object, m_Getter, m_Entity))
			return;

		ScriptCallQueue queue = SCR_ScenarioFrameworkSystem.GetCallQueuePausable();
		queue.Remove(CheckDamage);
		queue.CallLater(CheckDamage, CHECK_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckDamage()
	{
		if (m_iSecondsToWait > 0)
			m_iSecondsToWait--;

		if (!m_Entity)
			return;

		SCR_DamageManagerComponent damageManager = SCR_DamageManagerComponent.GetDamageManager(m_Entity);
		if (!damageManager)
			return;

		array<HitZone> hitZones = {};
		damageManager.GetAllHitZonesInHierarchy(hitZones);

		SCR_EBurningState fireState = SCR_EBurningState.NONE;
		SCR_FlammableHitZone hull = SCR_FlammableHitZone.Cast(damageManager.GetDefaultHitZone());
		if (hull)
			fireState = hull.GetFireState();

		// From here on the smoke always turns into fire
		bool onFire = fireState >= SCR_EBurningState.SMOKING_IGNITING;
		bool smokes = hull && damageManager.IsOnFire(hull);

		foreach (ASAO_VehicleDamageWarning warning : m_aWarnings)
		{
			SCR_HitZone damagedPart;
			if (!warning.m_bFire && !warning.m_bSmoke)
				damagedPart = FindDamagedPart(warning, hitZones);

			if (!damagedPart && !(warning.m_bFire && onFire) && !(warning.m_bSmoke && smokes))
			{
				warning.m_bGiven = false;
				continue;
			}

			if (warning.m_bGiven)
				continue;

			if (warning.m_bSkipOnFire && onFire)
			{
				warning.m_bGiven = true;
				continue;
			}

			// A fire is reported at once, unless the crew just said so because of the smoke
			if (m_iSecondsToWait > 0 && (!warning.m_bFire || m_bSmokeReported))
				continue;

			bool skip = warning.m_bOnlyIfRestIntact && IsAnyWarningGiven();
			warning.m_bGiven = true;
			if (skip)
				continue;

			if (damagedPart)
				Print(string.Format("ASAO: Damage warning, %1 is at %2 percent", damagedPart.GetName(), Math.Round(damagedPart.GetHealthScaled() * 100)), LogLevel.NORMAL);
			else
				Print(string.Format("ASAO: Fire warning, the state is %1", typename.EnumToString(SCR_EBurningState, fireState)), LogLevel.NORMAL);

			m_iSecondsToWait = m_iPause;
			m_bSmokeReported = warning.m_bSmoke;

			foreach (SCR_ScenarioFrameworkActionBase action : warning.m_aActions)
			{
				action.OnActivate(m_Entity);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_HitZone FindDamagedPart(notnull ASAO_VehicleDamageWarning warning, notnull array<HitZone> hitZones)
	{
		foreach (HitZone hitZone : hitZones)
		{
			SCR_HitZone part = SCR_HitZone.Cast(hitZone);
			if (!part || !IsDamaged(part, warning))
				continue;

			// The body parts of the crew use the same group numbers as the parts of a vehicle
			if (warning.m_aParts.Contains(part.GetHitZoneGroup()) && !ChimeraCharacter.Cast(part.GetOwner()))
				return part;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsDamaged(notnull SCR_HitZone part, notnull ASAO_VehicleDamageWarning warning)
	{
		SCR_FuelHitZone fuelTank = SCR_FuelHitZone.Cast(part);
		if (fuelTank && fuelTank.GetFuelTank())
			return fuelTank.GetFuelTank().GetLeakableFuel() > 0;

		// Only the rotor itself has a point on the vehicle, its shafts don't
		SCR_RotorHitZone rotor = SCR_RotorHitZone.Cast(part);
		if (warning.m_bShaftsOnlyIfDestroyed && rotor && !rotor.GetPointInfo())
			return rotor.GetDamageState() == EDamageState.DESTROYED;

		return part.GetHealthScaled() <= warning.m_fHealth;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsAnyWarningGiven()
	{
		foreach (ASAO_VehicleDamageWarning warning : m_aWarnings)
		{
			if (warning.m_bGiven)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override array<ref SCR_ScenarioFrameworkActionBase> GetSubActions()
	{
		array<ref SCR_ScenarioFrameworkActionBase> allActions = {};
		foreach (ASAO_VehicleDamageWarning warning : m_aWarnings)
		{
			foreach (SCR_ScenarioFrameworkActionBase action : warning.m_aActions)
			{
				allActions.Insert(action);
			}
		}

		return allActions;
	}

	//------------------------------------------------------------------------------------------------
	override void RestoreToDefault()
	{
		super.RestoreToDefault();

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(CheckDamage);
		m_iSecondsToWait = 0;
		m_bSmokeReported = false;

		foreach (ASAO_VehicleDamageWarning warning : m_aWarnings)
		{
			warning.m_bGiven = false;
		}
	}
}
