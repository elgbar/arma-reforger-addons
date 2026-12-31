//! Fails an objective together with its unfinished steps, for example "Drop off" after the whole team has died.
//! The normal action leaves those steps open.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionFailObjective : SCR_ScenarioFrameworkActionChangeTaskState
{
	//! A task state can't be changed while the game still reports the previous change, in milliseconds
	protected static const int FAIL_STEPS_DELAY = 1000;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		super.OnActivate(object);

		if (!m_Getter)
			return;

		SCR_ScenarioFrameworkParam<IEntity> wrapper = SCR_ScenarioFrameworkParam<IEntity>.Cast(m_Getter.Get());
		if (!wrapper)
			return;

		SCR_ScenarioFrameworkTask task = SCR_ScenarioFrameworkTask.Cast(wrapper.GetValue());
		if (task)
			GetGame().GetCallqueue().CallLater(FailOpenSteps, FAIL_STEPS_DELAY, false, task);
	}

	//------------------------------------------------------------------------------------------------
	//! Steps that were never shown stay hidden
	protected void FailOpenSteps(SCR_ScenarioFrameworkTask task)
	{
		if (!task || task.GetTaskState() != SCR_ETaskState.FAILED)
			return;

		array<SCR_Task> steps = task.GetChildTasks();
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
