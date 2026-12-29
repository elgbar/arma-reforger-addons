[EntityEditorProps(category: "GameScripted/Utility", description: "Keeps a small area free of trees and bushes.")]
class ASAO_TreeClearingEntityClass : GenericEntityClass
{
}

//! Removes the trees and bushes of the map that stand within its radius.
//! The map only loads its plants around the player, so SCR_PrefabDeleterEntity, which looks once at the start
//! of the mission, finds nothing in places far from the start. This one keeps looking.
class ASAO_TreeClearingEntity : GenericEntity
{
	[Attribute(defvalue: "5", desc: "Trees and bushes that stand within this distance are removed, in metres", params: "0.1 100 0.1")]
	protected float m_fRadius;

	[Attribute(desc: "Name of the scenario framework layer that has to be spawned first. Leave empty to start right away.")]
	protected string m_sLayerName;

	protected ref array<IEntity> m_aFoundPlants = {};

	protected static const int CHECK_INTERVAL_MS = 5000;

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		GetGame().GetCallqueue().CallLater(ClearPlants, CHECK_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearPlants()
	{
		if (!IsLayerSpawned())
			return;

		m_aFoundPlants.Clear();
		GetWorld().QueryEntitiesBySphere(GetOrigin(), m_fRadius, CollectPlant);
		if (m_aFoundPlants.IsEmpty())
			return;

		Print(string.Format("ASAO: Removing %1 trees and bushes at %2", m_aFoundPlants.Count(), GetOrigin()), LogLevel.NORMAL);

		foreach (IEntity plant : m_aFoundPlants)
		{
			if (plant) // may be gone together with its parent
				RplComponent.DeleteRplEntity(plant, false);
		}

		m_aFoundPlants.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsLayerSpawned()
	{
		if (m_sLayerName.IsEmpty())
			return true;

		IEntity entity = GetWorld().FindEntityByName(m_sLayerName);
		if (!entity)
			return false;

		SCR_ScenarioFrameworkLayerBase layer = SCR_ScenarioFrameworkLayerBase.Cast(entity.FindComponent(SCR_ScenarioFrameworkLayerBase));
		return layer && layer.GetIsInitiated();
	}

	//------------------------------------------------------------------------------------------------
	protected bool CollectPlant(IEntity entity)
	{
		// The query also finds plants that only reach into the area with their branches
		if (Tree.Cast(entity) && vector.DistanceXZ(GetOrigin(), entity.GetOrigin()) <= m_fRadius)
			m_aFoundPlants.Insert(entity);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	void ASAO_TreeClearingEntity(IEntitySource src, IEntity parent)
	{
		if (GetGame().InPlayMode())
			SetEventMask(EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	void ~ASAO_TreeClearingEntity()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(ClearPlants);
	}

#ifdef WORKBENCH
	//------------------------------------------------------------------------------------------------
	override int _WB_GetAfterWorldUpdateSpecs(IEntitySource src)
	{
		return EEntityFrameUpdateSpecs.CALL_WHEN_ENTITY_VISIBLE | EEntityFrameUpdateSpecs.CALL_WHEN_ENTITY_SELECTED;
	}

	//------------------------------------------------------------------------------------------------
	override void _WB_AfterWorldUpdate(float timeSlice)
	{
		super._WB_AfterWorldUpdate(timeSlice);

		Shape.CreateSphere(0x44FFCC00, ShapeFlags.WIREFRAME | ShapeFlags.ONCE | ShapeFlags.TRANSP, GetOrigin(), m_fRadius);
	}
#endif
}
