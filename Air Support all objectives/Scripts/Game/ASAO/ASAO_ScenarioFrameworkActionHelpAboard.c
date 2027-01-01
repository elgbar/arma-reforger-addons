//! Makes sure that a whole squad gets into the helicopter that comes to pick it up, and only then executes its actions.
//! Vanilla counts a pick-up as done when the boarding ends, even if there was no room for everybody. The drop-off waits for the whole squad
//! though, so the objective could not be completed anymore. So whoever had no seat is told to board again when the helicopter is back.
//! Vanilla also only tells the squad to board when the helicopter is within 2 m of the bare ground. On top of rocks that never happens,
//! and on rough ground the squad may not find a way to the helicopter.
//! So once the helicopter has been standing next to the squad for a while, the squad is told to board anyway,
//! and whoever is near and still does not move is put into a free seat.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionHelpAboard : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Helicopter that picks up the squad")]
	ref SCR_ScenarioFrameworkGet m_Helicopter;

	[Attribute(desc: "Name of the SlotAI that spawns the squad")]
	string m_sSquadSlot;

	[Attribute(desc: "Name of the SlotTrigger that tells the squad to board. Leave it empty if the squad has been told already when this action is activated.")]
	string m_sLandingTriggerSlot;

	[Attribute(desc: "Name of the SlotWaypoint the squad boards with")]
	string m_sBoardingWaypointSlot;

	[Attribute(defvalue: "50", desc: "Only help soldiers within this distance of the helicopter, in metres", params: "0 inf 1")]
	float m_fDistance;

	[Attribute(desc: "Actions to execute once everybody is aboard")]
	ref array<ref SCR_ScenarioFrameworkActionBase> m_aActionsWhenAboard;

	protected bool m_bToldToBoard;
	protected bool m_bReportedFull;
	protected bool m_bPickedUp;
	protected int m_iSecondsLanded;
	protected int m_iSecondsStuck;
	protected int m_iSecondsAboard;
	protected ref map<IEntity, vector> m_mLastPositions = new map<IEntity, vector>();

	protected static const int CHECK_INTERVAL_MS = 1000;
	protected static const int SECONDS_UNTIL_ORDER = 5;
	protected static const int SECONDS_UNTIL_HELP = 8;
	protected static const int SECONDS_UNTIL_PICKED_UP = 2;
	protected static const float MAX_LANDED_SPEED = 0.3;
	protected static const float MAX_LANDED_HEIGHT = 3;
	protected static const float MIN_STEP = 0.3;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		m_bToldToBoard = m_sLandingTriggerSlot.IsEmpty();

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

		array<AIWaypoint> waypoints = {};
		squad.GetWaypoints(waypoints);
		bool isBoarding = waypoints.Contains(boardingWaypoint);
		if (isBoarding)
			m_bToldToBoard = true;

		// After the pick-up, other orders can only mean that the squad has arrived and gets out
		if (m_bPickedUp && !isBoarding && !waypoints.IsEmpty())
		{
			SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(CheckBoarding);
			return;
		}

		array<IEntity> aboard = {};
		array<IEntity> outside = {};
		SortSoldiers(squad, helicopter, aboard, outside);
		if (outside.IsEmpty())
		{
			if (!aboard.IsEmpty())
				OnEverybodyAboard(squad, boardingWaypoint, isBoarding);

			return;
		}

		m_iSecondsAboard = 0;
		array<IEntity> near = {};
		foreach (IEntity soldier : outside)
		{
			if (vector.Distance(soldier.GetOrigin(), helicopter.GetOrigin()) <= m_fDistance)
				near.Insert(soldier);
		}

		if (near.IsEmpty() || !HasLanded(helicopter))
		{
			m_iSecondsLanded = 0;
			m_iSecondsStuck = 0;
			return;
		}

		if (!HasFreeSeat(helicopter))
		{
			m_iSecondsLanded = 0;
			m_iSecondsStuck = 0;
			if (!m_bReportedFull)
				Print(string.Format("ASAO: No free seat for %1 of %2, they wait", outside.Count(), m_sSquadSlot), LogLevel.NORMAL);

			m_bReportedFull = true;
			return;
		}

		m_bReportedFull = false;
		m_iSecondsLanded++;
		if (!isBoarding)
		{
			m_iSecondsStuck = 0;
			if (m_iSecondsLanded >= SECONDS_UNTIL_ORDER)
				TellToBoard(squad, boardingWaypoint);

			return;
		}

		if (HasAnyoneMoved(near))
			m_iSecondsStuck = 0;
		else
			m_iSecondsStuck++;

		if (m_iSecondsStuck < SECONDS_UNTIL_HELP)
			return;

		m_iSecondsStuck = 0;
		SeatSoldiers(near, helicopter);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnEverybodyAboard(notnull SCR_AIGroup squad, notnull AIWaypoint boardingWaypoint, bool isBoarding)
	{
		m_iSecondsLanded = 0;
		m_iSecondsStuck = 0;
		m_iSecondsAboard++;
		if (m_iSecondsAboard < SECONDS_UNTIL_PICKED_UP)
			return;

		if (isBoarding)
			squad.CompleteWaypoint(boardingWaypoint);

		if (m_bPickedUp)
			return;

		m_bPickedUp = true;
		Print(string.Format("ASAO: Everybody of %1 is aboard", m_sSquadSlot), LogLevel.NORMAL);
		if (!m_aActionsWhenAboard)
			return;

		IEntity squadSlot = GetGame().GetWorld().FindEntityByName(m_sSquadSlot);
		foreach (SCR_ScenarioFrameworkActionBase action : m_aActionsWhenAboard)
		{
			action.Init(squadSlot);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TellToBoard(notnull SCR_AIGroup squad, notnull AIWaypoint boardingWaypoint)
	{
		m_iSecondsLanded = 0;
		if (m_bToldToBoard)
		{
			Print(string.Format("ASAO: There is a free seat for %1, telling them to board", m_sSquadSlot), LogLevel.NORMAL);
			squad.AddWaypointAt(boardingWaypoint, 0);
			return;
		}

		// Does what the landing trigger does when it notices the helicopter by itself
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
			if (access && access.MoveInVehicle(helicopter, ECompartmentType.CARGO))
				Print(string.Format("ASAO: A soldier of %1 did not get in, putting them into a free seat", m_sSquadSlot), LogLevel.NORMAL);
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
	//! A seat that a soldier is still walking to counts as free
	protected bool HasFreeSeat(notnull IEntity helicopter)
	{
		SCR_BaseCompartmentManagerComponent manager = SCR_BaseCompartmentManagerComponent.Cast(helicopter.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!manager)
			return false;

		array<BaseCompartmentSlot> seats = {};
		manager.GetCompartmentsOfType(seats, ECompartmentType.CARGO);
		foreach (BaseCompartmentSlot seat : seats)
		{
			if (!seat.GetOccupant())
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Measures the height above whatever is below the helicopter, so that rocks count as ground
	protected bool HasLanded(notnull IEntity helicopter)
	{
		Physics physics = helicopter.GetPhysics();
		if (!physics || physics.GetVelocity().Length() > MAX_LANDED_SPEED)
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
	override array<ref SCR_ScenarioFrameworkActionBase> GetSubActions()
	{
		return m_aActionsWhenAboard;
	}

	//------------------------------------------------------------------------------------------------
	override void RestoreToDefault()
	{
		super.RestoreToDefault();

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(CheckBoarding);
		m_bToldToBoard = false;
		m_bReportedFull = false;
		m_bPickedUp = false;
		m_iSecondsLanded = 0;
		m_iSecondsStuck = 0;
		m_iSecondsAboard = 0;
		m_mLastPositions.Clear();
	}
}
