class ASAO_LostTeamsSuite : ASAO_SuiteBase
{
}

//! An objective fails when its whole team is dead, but not while someone is alive
class ASAO_LostTeamBase : ASAO_CaseBase
{
	protected string m_sSquad;
	protected string m_sObjective;
	protected bool m_bHovering;
	protected int m_iProgress;
	protected int m_iFinished;

	//------------------------------------------------------------------------------------------------
	protected bool KillAllButOne()
	{
		if (!m_bHovering)
		{
			if (!IsMissionReady())
				return false;

			HoverNear(m_sSquad);
			m_bHovering = true;
		}

		if (!IsTeamComplete(m_sSquad) || !Waited(2))
			return false;

		array<ChimeraCharacter> team = GetLiving(m_sSquad);
		Print(string.Format("ASAO TEST: %1 has %2 members, %3 is %4", m_sSquad, team.Count(), m_sObjective, GetState(m_sObjective)));
		m_iProgress = GetCounter("TASK_PROGRESS_COUNTER");
		m_iFinished = GetCounter("TASK_FINISHED_COUNTER");
		for (int i = 1; i < team.Count(); i++)
		{
			Kill(team[i]);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool KillLast()
	{
		if (!Waited(3))
			return false;

		array<ChimeraCharacter> team = GetLiving(m_sSquad);
		Check(team.Count() == 1, "One member of " + m_sSquad + " is left, it is " + team.Count());
		Check(GetState(m_sObjective) != "FAILED", m_sObjective + " goes on with one survivor, it is " + GetState(m_sObjective));
		if (!team.IsEmpty())
			Kill(team[0]);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CheckFailed()
	{
		if (!Waited(4))
			return false;

		Check(GetState(m_sObjective) == "FAILED", m_sObjective + " failed without survivors, it is " + GetState(m_sObjective));
		Check(GetCounter("TASK_PROGRESS_COUNTER") == m_iProgress + 1, "It counts once as progress");
		Check(GetCounter("TASK_FINISHED_COUNTER") == m_iFinished, "It does not count as finished");

		SCR_ScenarioFrameworkTask task = GetTask(m_sObjective);
		if (!task)
			return true;

		array<SCR_Task> steps = task.GetChildTasks();
		if (!steps)
			return true;

		foreach (SCR_Task step : steps)
		{
			if (step.GetTaskUIVisibility() == SCR_ETaskUIVisibility.NONE)
				continue;

			string state = typename.EnumToString(SCR_ETaskState, step.GetTaskState());
			Check(state == "FAILED" || state == "COMPLETED" || state == "CANCELLED", "No step stays open, " + step.GetTaskName() + " is " + state);
		}
		return true;
	}
}

[Test(ASAO_LostTeamsSuite, 60)]
class ASAO_LostTeams_Pilots : ASAO_LostTeamBase
{
	[TestStep(TestStage.Main)]
	bool Step1()
	{
		string site;
		System.GetCLIParam("asaoSite", site);
		m_sSquad = "HILLS_SAR_" + site + "_PILOT";
		m_sObjective = "HILLS_SAR";
		return KillAllButOne();
	}

	[TestStep(TestStage.Main)]
	bool Step2()
	{
		return KillLast();
	}

	[TestStep(TestStage.Main)]
	bool Step3()
	{
		return CheckFailed();
	}
}

[Test(ASAO_LostTeamsSuite, 60)]
class ASAO_LostTeams_Extraction : ASAO_LostTeamBase
{
	[TestStep(TestStage.Main)]
	bool Step1()
	{
		m_sObjective = "CENTRAL_EXTRACTION_TASK";
		m_sSquad = "CENTRAL_EXTRACTION_PINEWOODLAKE_AI";
		if (!GetSpawned(m_sSquad))
			m_sSquad = "CENTRAL_EXTRACTION_MORTONVALLEY_AI";

		return KillAllButOne();
	}

	[TestStep(TestStage.Main)]
	bool Step2()
	{
		return KillLast();
	}

	[TestStep(TestStage.Main)]
	bool Step3()
	{
		return CheckFailed();
	}
}

[Test(ASAO_LostTeamsSuite, 60)]
class ASAO_LostTeams_TransportEast : ASAO_LostTeamBase
{
	[TestStep(TestStage.Main)]
	bool Step1()
	{
		m_sObjective = "EAST_COAST_TRANSPORT_TASK";
		m_sSquad = "PICK_UP_AI_1";
		return KillAllButOne();
	}

	[TestStep(TestStage.Main)]
	bool Step2()
	{
		return KillLast();
	}

	[TestStep(TestStage.Main)]
	bool Step3()
	{
		return CheckFailed();
	}
}
