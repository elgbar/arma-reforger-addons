//! When an objective fails, vanilla leaves its unfinished steps open, for example "Drop off" after the whole team has died.
//! Here those steps are marked as failed too.
modded class SCR_ScenarioFrameworkLayerTask
{
	//! A task state can't be changed while the game still reports the previous change, in milliseconds
	protected static const int ASAO_FAIL_STEPS_DELAY = 1000;

	//------------------------------------------------------------------------------------------------
	override void OnTaskStateChanged(SCR_ETaskState previousState, SCR_ETaskState newState)
	{
		super.OnTaskStateChanged(previousState, newState);

		if (newState == SCR_ETaskState.FAILED && !m_bIsSubtask && !m_bTaskResolvedBeforeLoad)
			GetGame().GetCallqueue().CallLater(ASAO_FailOpenSteps, ASAO_FAIL_STEPS_DELAY);
	}

	//------------------------------------------------------------------------------------------------
	//! Steps that were never shown stay hidden
	protected void ASAO_FailOpenSteps()
	{
		if (!m_Task)
			return;

		array<SCR_Task> steps = m_Task.GetChildTasks();
		if (!steps)
			return;

		foreach (SCR_Task step : steps)
		{
			SCR_ETaskState state = step.GetTaskState();
			if (state == SCR_ETaskState.COMPLETED || state == SCR_ETaskState.FAILED || state == SCR_ETaskState.CANCELLED)
				continue;

			if (step.GetTaskUIVisibility() == SCR_ETaskUIVisibility.NONE)
				continue;

			SCR_ScenarioFrameworkTask frameworkStep = SCR_ScenarioFrameworkTask.Cast(step);
			if (frameworkStep && frameworkStep.GetLayerTask())
				frameworkStep.GetLayerTask().ProcessLayerTaskState(SCR_ETaskState.FAILED, true);
		}
	}
}
