//! Everything the tests share. Runs the mission in single player without a window, see run_tests.sh.
class ASAO_SuiteBase : SCR_AutotestSuiteBase
{
	//! The game has already loaded the mission
	override ResourceName GetWorldFile()
	{
		return ResourceName.Empty;
	}
}

class ASAO_CaseBase : SCR_AutotestCaseBase
{
	protected float m_fWaitStart = -1;
	protected float m_fLastSecond = -1;
	protected float m_fLastDeploy = -10;
	protected static bool s_bReady;

	//------------------------------------------------------------------------------------------------
	protected float Now()
	{
		return GetGame().GetWorld().GetWorldTime() / 1000;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true once the time is over, after that it can be used again
	protected bool Waited(float seconds)
	{
		if (m_fWaitStart < 0)
			m_fWaitStart = Now();

		if (Now() - m_fWaitStart < seconds)
			return false;

		m_fWaitStart = -1;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true once per second
	protected bool IsNewSecond()
	{
		if (Now() - m_fLastSecond < 1)
			return false;

		m_fLastSecond = Now();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(bool isTrue, string message)
	{
		if (isTrue)
			Print("ASAO CHECK ok: " + message);
		else
			Print("ASAO CHECK WRONG: " + message);

		AssertTrue(isTrue, message);
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_ScenarioFrameworkLayerBase GetLayer(string name)
	{
		IEntity entity = GetGame().GetWorld().FindEntityByName(name);
		if (!entity)
			return null;

		return SCR_ScenarioFrameworkLayerBase.Cast(entity.FindComponent(SCR_ScenarioFrameworkLayerBase));
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity GetSpawned(string name)
	{
		SCR_ScenarioFrameworkLayerBase layer = GetLayer(name);
		if (!layer)
			return null;

		return layer.GetSpawnedEntity();
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_ScenarioFrameworkTask GetTask(string name)
	{
		SCR_ScenarioFrameworkLayerTask layerTask = SCR_ScenarioFrameworkLayerTask.Cast(GetLayer(name));
		if (!layerTask)
			return null;

		return layerTask.GetTask();
	}

	//------------------------------------------------------------------------------------------------
	protected string GetState(string name)
	{
		SCR_ScenarioFrameworkTask task = GetTask(name);
		if (!task)
			return "NOT THERE";

		return typename.EnumToString(SCR_ETaskState, task.GetTaskState());
	}

	//------------------------------------------------------------------------------------------------
	protected int GetCounter(string name)
	{
		SCR_ScenarioFrameworkLogicCounter counter = SCR_ScenarioFrameworkLogicCounter.Cast(GetGame().GetWorld().FindEntityByName(name));
		if (!counter)
			return -1;

		return counter.GetCounterValue();
	}

	//------------------------------------------------------------------------------------------------
	protected string GetEndScreen()
	{
		return typename.EnumToString(EGameOverTypes, SCR_ScenarioFrameworkSystem.GetInstance().m_eGameOverType);
	}

	//------------------------------------------------------------------------------------------------
	//! Deploys the player and waits until everybody sits in the helicopter
	protected bool IsMissionReady()
	{
		if (s_bReady)
			return true;

		IEntity helicopter = GetSpawned("HELICOPTER_SLOT");
		if (Now() < 8 || !helicopter || !GetTask("HILLS_SAR"))
			return false;

		PlayerController controller = GetGame().GetPlayerController();
		if (!controller)
			return false;

		ChimeraCharacter player = ChimeraCharacter.Cast(controller.GetControlledEntity());
		if (!player)
		{
			if (Now() - m_fLastDeploy > 3)
			{
				m_fLastDeploy = Now();
				Deploy(controller);
			}
			return false;
		}

		// An open menu pauses the game in single player
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (world.IsGameTimePaused())
		{
			GetGame().GetMenuManager().CloseAllMenus();
			world.PauseGameTime(false);
		}

		if (IsNewSecond())
		{
			bool seated = player.IsInVehicle();
			bool moved;
			if (!seated)
				moved = SCR_CompartmentAccessComponent.Cast(player.GetCompartmentAccessComponent()).MoveInVehicle(helicopter, ECompartmentType.PILOT, true);

			string text = string.Format("ASAO TEST: Player in the helicopter %1, seated now %2, paused %3, menu open %4", seated, moved, world.IsGameTimePaused(), GetGame().GetMenuManager().IsAnyMenuOpen());
			array<string> slots = {"COPILOT", "GUNNER_01", "GUNNER_02"};
			foreach (string slot : slots)
			{
				ChimeraCharacter member = ChimeraCharacter.Cast(GetSpawned(slot));
				text += " | " + slot + " there " + (member != null);
				if (member)
					text += " seated " + member.IsInVehicle();
			}
			Print(text);
		}

		if (!player.IsInVehicle())
			return false;

		array<string> crew = {"COPILOT", "GUNNER_01", "GUNNER_02"};
		foreach (string crewSlot : crew)
		{
			ChimeraCharacter member = ChimeraCharacter.Cast(GetSpawned(crewSlot));
			if (!member || !member.IsInVehicle())
				return false;

			SCR_DamageManagerComponent.GetDamageManager(member).EnableDamageHandling(false);
		}

		// Nobody flies the helicopter in a test, so it must not get shot down
		SCR_DamageManagerComponent.GetDamageManager(player).EnableDamageHandling(false);
		SCR_DamageManagerComponent.GetDamageManager(helicopter).EnableDamageHandling(false);
		s_bReady = true;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Deploy(PlayerController controller)
	{
		SCR_RespawnComponent respawn = SCR_RespawnComponent.Cast(controller.FindComponent(SCR_RespawnComponent));
		SCR_PlayerLoadoutComponent loadoutComponent = SCR_PlayerLoadoutComponent.Cast(controller.FindComponent(SCR_PlayerLoadoutComponent));
		Faction faction = GetGame().GetFactionManager().GetFactionByKey("US");
		SCR_BasePlayerLoadout loadout = GetGame().GetLoadoutManager().GetRandomFactionLoadout(faction);
		SCR_SpawnPoint point = SCR_SpawnPoint.GetRandomSpawnPointForFaction("US");
		Print(string.Format("ASAO TEST: Deploying the player, loadout %1, spawn point %2", loadout, point));
		if (!respawn || !loadoutComponent || !loadout || !point)
			return;

		loadoutComponent.RequestLoadout(loadout);
		respawn.RequestSpawn(new SCR_SpawnPointSpawnData(loadout.GetLoadoutResource(), point.GetRplId()));
	}

	//------------------------------------------------------------------------------------------------
	//! The game only creates soldiers near the player. Lets the helicopter hang in the air, far enough away to not count as a landing.
	protected void HoverNear(string squadSlot)
	{
		IEntity helicopter = GetSpawned("HELICOPTER_SLOT");
		vector place = GetGame().GetWorld().FindEntityByName(squadSlot).GetOrigin();
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = place + "300 0 0";
		transform[3][1] = Math.Max(GetGame().GetWorld().GetSurfaceY(place[0] + 300, place[2]), place[1]) + 80;
		BaseGameEntity.Cast(helicopter).Teleport(transform);

		Physics physics = helicopter.GetPhysics();
		physics.SetVelocity(vector.Zero);
		physics.SetAngularVelocity(vector.Zero);
		physics.SetActive(ActiveState.INACTIVE);
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveHelicopter(vector offset)
	{
		IEntity helicopter = GetSpawned("HELICOPTER_SLOT");
		vector transform[4];
		helicopter.GetWorldTransform(transform);
		transform[3] = transform[3] + offset;
		BaseGameEntity.Cast(helicopter).Teleport(transform);
		helicopter.GetPhysics().SetActive(ActiveState.INACTIVE);
	}

	//------------------------------------------------------------------------------------------------
	protected array<ChimeraCharacter> GetLiving(string squadSlot)
	{
		array<ChimeraCharacter> living = {};
		SCR_AIGroup group = SCR_AIGroup.Cast(GetSpawned(squadSlot));
		if (!group)
			return living;

		array<AIAgent> agents = {};
		group.GetAgents(agents);
		foreach (AIAgent agent : agents)
		{
			ChimeraCharacter soldier = ChimeraCharacter.Cast(agent.GetControlledEntity());
			if (!soldier)
				continue;

			SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.GetDamageManager(soldier);
			if (damage && damage.GetState() != EDamageState.DESTROYED)
				living.Insert(soldier);
		}
		return living;
	}

	//------------------------------------------------------------------------------------------------
	//! The members appear one after another, and the rules of a team only work once it is complete
	protected bool IsTeamComplete(string squadSlot)
	{
		SCR_AIGroup group = SCR_AIGroup.Cast(GetSpawned(squadSlot));
		if (!group)
			return false;

		if (IsNewSecond())
			Print(string.Format("ASAO TEST: %1 has %2 of %3 members", squadSlot, group.GetAgentsCount(), group.GetNumberOfMembersToSpawn()));

		return group.GetNumberOfMembersToSpawn() > 0 && GetLiving(squadSlot).Count() == group.GetNumberOfMembersToSpawn();
	}

	//------------------------------------------------------------------------------------------------
	protected void Kill(IEntity soldier)
	{
		SCR_DamageManagerComponent.GetDamageManager(soldier).Kill(Instigator.CreateInstigator(null));
	}

	//------------------------------------------------------------------------------------------------
	protected float GetSurfaceY(float x, float z, IEntity ignore)
	{
		TraceParam trace = new TraceParam();
		trace.Exclude = ignore;
		trace.LayerMask = EPhysicsLayerDefs.Projectile;
		float ground = GetGame().GetWorld().GetSurfaceY(x, z);
		return SCR_TerrainHelper.GetTerrainY(Vector(x, ground + 6, z), null, false, trace);
	}

	//------------------------------------------------------------------------------------------------
	//! Puts a vehicle down just above the ground and lets it fall
	protected void PutVehicle(IEntity vehicle, float x, float z, float yaw = 0)
	{
		vector transform[4];
		Math3D.AnglesToMatrix(Vector(yaw, 0, 0), transform);
		transform[3] = Vector(x, GetSurfaceY(x, z, vehicle) + 0.7, z);
		BaseGameEntity.Cast(vehicle).Teleport(transform);

		Physics physics = vehicle.GetPhysics();
		physics.SetVelocity(vector.Zero);
		physics.SetAngularVelocity(vector.Zero);
		physics.SetActive(ActiveState.ACTIVE);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the flattest of the spots around a place
	protected vector FindFlatSpot(vector center, float distance)
	{
		vector best;
		float bestDifference = float.MAX;
		for (int angle = 0; angle < 360; angle += 15)
		{
			vector spot = center + Vector(Math.Sin(angle * Math.DEG2RAD) * distance, 0, Math.Cos(angle * Math.DEG2RAD) * distance);
			float lowest = float.MAX;
			float highest = -float.MAX;
			for (int dx = -5; dx <= 5; dx += 2)
			{
				for (int dz = -5; dz <= 5; dz += 2)
				{
					float y = GetSurfaceY(spot[0] + dx, spot[2] + dz, null);
					lowest = Math.Min(lowest, y);
					highest = Math.Max(highest, y);
				}
			}

			if (highest - lowest < bestDifference)
			{
				bestDifference = highest - lowest;
				best = spot;
			}
		}

		Print(string.Format("ASAO TEST: Landing at %1, height difference %2 m", best, bestDifference));
		return best;
	}
}

modded class SCR_ScenarioFrameworkLayerTask
{
	//------------------------------------------------------------------------------------------------
	//! Cancels the open steps, because an objective with open steps can't be completed, then completes the objective
	void ASAO_TestComplete()
	{
		array<SCR_Task> childTasks = m_Task.GetChildTasks();
		if (childTasks)
		{
			array<SCR_Task> steps = {};
			steps.Copy(childTasks);
			foreach (SCR_Task step : steps)
			{
				SCR_ScenarioFrameworkTask frameworkStep = SCR_ScenarioFrameworkTask.Cast(step);
				if (!frameworkStep || !frameworkStep.GetLayerTask() || step.GetTaskState() == SCR_ETaskState.COMPLETED)
					continue;

				frameworkStep.GetLayerTask().SetLayerTaskState(SCR_ETaskState.CANCELLED);
				m_TaskSystem.SetTaskState(step, SCR_ETaskState.CANCELLED);
			}
		}

		SetLayerTaskState(SCR_ETaskState.COMPLETED);
		m_TaskSystem.SetTaskState(m_Task, SCR_ETaskState.COMPLETED);
	}
}

//! Start the game with -asaoSite A, B or C to choose the crash site. A and B also choose the place of the extraction, A and C the first delivery.
modded class SCR_ScenarioFrameworkLayerBase
{
	//------------------------------------------------------------------------------------------------
	override void SpawnRandomOneChild(bool previouslyRandomized = false)
	{
		string site, wanted;
		System.GetCLIParam("asaoSite", site);
		if (GetName() == "HILLS_SAR_VARIANTS" && site != "")
			wanted = "HILLS_SAR_" + site;
		else if (GetName() == "CENTRAL_EXTRACTION_TASK_SUBTASKS" && site == "A")
			wanted = "CENTRAL_EXTRACTION_PINEWOODLAKE";
		else if (GetName() == "CENTRAL_EXTRACTION_TASK_SUBTASKS" && site == "B")
			wanted = "CENTRAL_EXTRACTION_MORTONVALLEY";
		else if (GetName() == "EASTCOAST_SUPPLY_VARIANTS" && site == "A")
			wanted = "EASTCOAST_SUPPLY_ANDRESBEACON";
		else if (GetName() == "EASTCOAST_SUPPLY_VARIANTS" && site == "C")
			wanted = "EASTCOAST_SUPPLY_CROSSROAD";

		foreach (SCR_ScenarioFrameworkLayerBase child : m_aChildren)
		{
			if (wanted == "" || child.GetName() != wanted)
				continue;

			m_aRandomlySpawnedChildren.Insert(child);
			InitChild(child);
			return;
		}

		super.SpawnRandomOneChild(previouslyRandomized);
	}
}

//! Remembers which single voice lines the mission asked for
[BaseContainerProps(), SCR_ContainerActionTitle()]
modded class SCR_ScenarioFrameworkActionVoiceOverPlayLine
{
	static ref array<string> s_aASAO_TestLines = {};

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		int before = m_iNumberOfActivations;
		super.OnActivate(object);
		if (m_iNumberOfActivations > before)
			s_aASAO_TestLines.Insert(m_sLineName);
	}
}

//! There is no screen in a test, and without one this handler reports an error every frame
modded class SCR_InteractionHandlerComponent
{
	//------------------------------------------------------------------------------------------------
	protected override void OnPostFrame(IEntity owner, IEntity controlledEntity, float timeSlice)
	{
	}
}

//! There is no screen to show texts on either, the error would stop the actions that follow
modded class SCR_ScenarioFrameworkSystem
{
	//------------------------------------------------------------------------------------------------
	override void ShowLayout(int playerId = -1, EntityID actionOwnerEntId = EntityID.INVALID, int layoutId = -1, float fadeIn = -1, float fadeOut = -1, float visibilityTime = -1, float opacity = -1)
	{
	}
}
