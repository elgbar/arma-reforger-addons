//! Makes the object spawned by this slot free to use, so it doesn't need supplies nearby.
//! Same as adding SUPPLIES to Disabled Resource Types on an object that is placed directly in the world.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class ASAO_ScenarioFrameworkActionNoSupplyCost : SCR_ScenarioFrameworkActionBase
{
	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		IEntity entity;
		if (!object || !ValidateInputEntity(object, null, entity))
			return;

		SCR_ResourceComponent resources = SCR_ResourceComponent.Cast(entity.FindComponent(SCR_ResourceComponent));
		if (!resources)
		{
			Print(string.Format("ScenarioFramework Action: Object on %1 has no supply settings, Action %2 is not needed there.", object.GetName(), this), LogLevel.WARNING);
			return;
		}

		resources.SetResourceTypeEnabled(false, EResourceType.SUPPLIES);
	}
}
