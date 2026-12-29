//! Shows the hidden steps of an objective. Attach it to the finish actions of the step that comes before them.
//! A step is hidden by setting its Task UI Visibility to NONE.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionShowNextStep : SCR_ScenarioFrameworkActionBase
{
	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		SCR_ScenarioFrameworkLayerTask finishedStep;
		if (object)
			finishedStep = SCR_ScenarioFrameworkLayerTask.Cast(object.FindComponent(SCR_ScenarioFrameworkLayerTask));

		SCR_ScenarioFrameworkTask objective;
		if (finishedStep && finishedStep.GetTask())
			objective = SCR_ScenarioFrameworkTask.Cast(finishedStep.GetTask().GetParentTask());

		SCR_TaskSystem taskSystem = SCR_TaskSystem.GetInstance();
		if (!objective || !taskSystem)
		{
			Print(string.Format("ScenarioFramework Action: Objective not found for Action %1. Its next step stays hidden.", this), LogLevel.ERROR);
			return;
		}

		array<SCR_Task> steps = objective.GetChildTasks();
		if (!steps)
			return;

		foreach (SCR_Task step : steps)
		{
			if (step.GetTaskUIVisibility() == SCR_ETaskUIVisibility.NONE)
				taskSystem.SetTaskUIVisibility(step, SCR_ETaskUIVisibility.ALL);
		}

		// An open task list has no entry for a hidden step, so it wouldn't notice the change
		SCR_TaskManagerUIComponent taskManager = SCR_TaskManagerUIComponent.GetInstance();
		if (taskManager)
			taskManager.RefreshTaskList();
	}
}
