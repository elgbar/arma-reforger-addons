class ASAO_GunnersSuite : ASAO_SuiteBase
{
}

//! The door gunners are in the squad of the player, otherwise they ignore orders such as Hold Fire
[Test(ASAO_GunnersSuite, 90)]
class ASAO_Gunners_Squad : ASAO_CaseBase
{
	[TestStep(TestStage.Main, 70)]
	bool Step1_Squad()
	{
		if (!IsMissionReady() || !Waited(5))
			return false;

		SCR_AIGroup squad = SCR_PlayerControllerGroupComponent.GetPlayerControllerComponent(1).GetPlayersGroup();
		Check(squad != null, "The player has a squad");
		array<AIAgent> members = {};
		if (squad && squad.GetSlave())
			squad.GetSlave().GetAgents(members);

		array<string> slots = {"GUNNER_01", "GUNNER_02"};
		foreach (string slot : slots)
		{
			IEntity gunner = GetSpawned(slot);
			bool found;
			foreach (AIAgent member : members)
				found = found || (gunner && member.GetControlledEntity() == gunner);
			Check(found, slot + " is in the squad of the player");
		}
		return true;
	}
}
