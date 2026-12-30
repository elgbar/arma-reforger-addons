//! Makes sure a squad gets into the helicopter that comes to pick it up.
//! Vanilla only tells the squad to board when the helicopter is within 2 m of the bare ground. On top of rocks that never happens,
//! and on rough ground the squad may not find a way to the helicopter.
//! So once the helicopter has been standing next to the squad for a while, the squad is told to board anyway,
//! and whoever still does not move is put into a free seat.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionHelpAboard : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Helicopter that picks up the squad")]
	ref SCR_ScenarioFrameworkGet m_Helicopter;

	[Attribute(desc: "Name of the SlotAI that spawns the squad")]
	string m_sSquadSlot;

	[Attribute(desc: "Name of the SlotTrigger that tells the squad to board")]
	string m_sLandingTriggerSlot;

	[Attribute(desc: "Name of the SlotWaypoint the squad boards with")]
	string m_sBoardingWaypointSlot;

	[Attribute(defvalue: "50", desc: "Only help when the helicopter stands within this distance of the squad, in metres", params: "0 inf 1")]
	float m_fDistance;

	protected bool m_bToldToBoard;
	protected bool m_bReportedFull;
	protected int m_iSecondsLanded;
	protected int m_iSecondsStuck;
	protected ref map<IEntity, vector> m_mLastPositions = new map<IEntity, vector>();

	protected static const int CHECK_INTERVAL_MS = 1000;
	protected static const int SECONDS_UNTIL_ORDER = 5;
	protected static const int SECONDS_UNTIL_HELP = 8;
	protected static const float MAX_LANDED_SPEED = 0.3;
	protected static const float MAX_LANDED_HEIGHT = 3;
	protected static const float MIN_STEP = 0.3;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		ScriptCallQueue queue = SCR_ScenarioFrameworkSystem.GetCallQueuePausable();
		queue.Remove(CheckBoarding);
		queue.CallLater(CheckBoarding, CHECK_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckBoarding()
	{
		SCR_AIGroup squad = SCR_AIGroup.Cast(GetSpawnedEntity(m_sSquadSlot));
		AIWaypoint boardingWaypoint = AIWaypoint.Cast(GetSpawnedEntity(m_sBoardingWaypointSlot));
		IEntity helicopter = GetHelicopter();
		if (!squad || !boardingWaypoint || !helicopter)
			return;

		array<IEntity> aboard = {};
		array<IEntity> outside = {};
		SortSoldiers(squad, helicopter, aboard, outside);
		if (aboard.IsEmpty() && outside.IsEmpty())
			return;

		array<AIWaypoint> waypoints = {};
		squad.GetWaypoints(waypoints);
		bool isBoarding = waypoints.Contains(boardingWaypoint);
		if (isBoarding)
			m_bToldToBoard = true;

		if (outside.IsEmpty() && m_bToldToBoard && !isBoarding)
		{
			SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(CheckBoarding);
			return;
		}

		if (!outside.IsEmpty() && !HasLandedNear(helicopter, outside))
		{
			m_iSecondsLanded = 0;
			m_iSecondsStuck = 0;
			return;
		}

		m_iSecondsLanded++;
		if (!m_bToldToBoard)
		{
			if (m_iSecondsLanded >= SECONDS_UNTIL_ORDER)
				TellToBoard();

			return;
		}

		if (HasAnyoneMoved(outside))
			m_iSecondsStuck = 0;
		else
			m_iSecondsStuck++;

		if (m_iSecondsStuck < SECONDS_UNTIL_HELP)
			return;

		m_iSecondsStuck = 0;
		if (outside.IsEmpty())
		{
			Print(string.Format("ASAO: %1 is aboard, finishing the boarding", m_sSquadSlot), LogLevel.NORMAL);
			squad.CompleteWaypoint(boardingWaypoint);
			return;
		}

		SeatSoldiers(outside, helicopter);
	}

	//------------------------------------------------------------------------------------------------
	//! Does what the landing trigger does when it notices the helicopter by itself
	protected void TellToBoard()
	{
		SCR_ScenarioFrameworkTriggerEntity trigger = SCR_ScenarioFrameworkTriggerEntity.Cast(GetSpawnedEntity(m_sLandingTriggerSlot));
		if (!trigger)
			return;

		Print(string.Format("ASAO: The helicopter stands next to %1 but was not counted as landed, telling them to board", m_sSquadSlot), LogLevel.NORMAL);
		m_bToldToBoard = true;
		trigger.FinishTrigger(trigger);
	}

	//------------------------------------------------------------------------------------------------
	protected void SeatSoldiers(notnull array<IEntity> soldiers, notnull IEntity helicopter)
	{
		foreach (IEntity soldier : soldiers)
		{
			SCR_CompartmentAccessComponent access = SCR_CompartmentAccessComponent.Cast(soldier.FindComponent(SCR_CompartmentAccessComponent));
			if (!access)
				continue;

			if (access.MoveInVehicle(helicopter, ECompartmentType.CARGO))
			{
				Print(string.Format("ASAO: A soldier of %1 did not get in, putting them into a free seat", m_sSquadSlot), LogLevel.NORMAL);
			}
			else if (!m_bReportedFull)
			{
				Print(string.Format("ASAO: No free seat for %1", m_sSquadSlot), LogLevel.NORMAL);
				m_bReportedFull = true;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SortSoldiers(notnull SCR_AIGroup squad, notnull IEntity helicopter, notnull array<IEntity> aboard, notnull array<IEntity> outside)
	{
		array<AIAgent> agents = {};
		squad.GetAgents(agents);
		foreach (AIAgent agent : agents)
		{
			if (!agent)
				continue;

			ChimeraCharacter soldier = ChimeraCharacter.Cast(agent.GetControlledEntity());
			if (!soldier)
				continue;

			SCR_DamageManagerComponent damageManager = SCR_DamageManagerComponent.GetDamageManager(soldier);
			if (damageManager && damageManager.GetState() == EDamageState.DESTROYED)
				continue;

			if (soldier.IsInVehicle() && soldier.GetRootParent() == helicopter)
				aboard.Insert(soldier);
			else
				outside.Insert(soldier);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Measures the height above whatever is below the helicopter, so that rocks count as ground
	protected bool HasLandedNear(notnull IEntity helicopter, notnull array<IEntity> soldiers)
	{
		Physics physics = helicopter.GetPhysics();
		if (!physics || physics.GetVelocity().Length() > MAX_LANDED_SPEED)
			return false;

		bool isNear = false;
		foreach (IEntity soldier : soldiers)
		{
			if (vector.Distance(soldier.GetOrigin(), helicopter.GetOrigin()) <= m_fDistance)
				isNear = true;
		}

		if (!isNear)
			return false;

		TraceParam trace = new TraceParam();
		trace.Exclude = helicopter;
		trace.LayerMask = EPhysicsLayerDefs.Projectile;
		return SCR_TerrainHelper.GetHeightAboveTerrain(helicopter.GetOrigin() + vector.Up, null, false, trace) <= MAX_LANDED_HEIGHT;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasAnyoneMoved(notnull array<IEntity> soldiers)
	{
		bool hasMoved = false;
		foreach (IEntity soldier : soldiers)
		{
			vector position = soldier.GetOrigin();
			vector lastPosition;
			if (!m_mLastPositions.Find(soldier, lastPosition) || vector.Distance(position, lastPosition) > MIN_STEP)
				hasMoved = true;

			m_mLastPositions.Set(soldier, position);

			SCR_CompartmentAccessComponent access = SCR_CompartmentAccessComponent.Cast(soldier.FindComponent(SCR_CompartmentAccessComponent));
			if (access && access.IsGettingIn())
				hasMoved = true;
		}

		return hasMoved;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity GetHelicopter()
	{
		if (!m_Helicopter)
			return null;

		SCR_ScenarioFrameworkParam<IEntity> helicopter = SCR_ScenarioFrameworkParam<IEntity>.Cast(m_Helicopter.Get());
		if (!helicopter)
			return null;

		return helicopter.GetValue();
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity GetSpawnedEntity(string slotName)
	{
		IEntity slotEntity = GetGame().GetWorld().FindEntityByName(slotName);
		if (!slotEntity)
			return null;

		SCR_ScenarioFrameworkLayerBase slot = SCR_ScenarioFrameworkLayerBase.Cast(slotEntity.FindComponent(SCR_ScenarioFrameworkLayerBase));
		if (!slot)
			return null;

		return slot.GetSpawnedEntity();
	}

	//------------------------------------------------------------------------------------------------
	override void RestoreToDefault()
	{
		super.RestoreToDefault();

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(CheckBoarding);
		m_bToldToBoard = false;
		m_bReportedFull = false;
		m_iSecondsLanded = 0;
		m_iSecondsStuck = 0;
		m_mLastPositions.Clear();
	}
}
