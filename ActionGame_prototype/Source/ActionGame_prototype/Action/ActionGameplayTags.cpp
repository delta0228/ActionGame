#include "Action/ActionGameplayTags.h"

namespace ActionGameplayTags
{
	// Abilities
	UE_DEFINE_GAMEPLAY_TAG(Ability_Attack, "Ability.Attack");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Deflect, "Ability.Deflect");
	UE_DEFINE_GAMEPLAY_TAG(Ability_QuickStep, "Ability.QuickStep");
	UE_DEFINE_GAMEPLAY_TAG(Ability_ShadowRush, "Ability.ShadowRush");
	UE_DEFINE_GAMEPLAY_TAG(Ability_AbyssalHook, "Ability.AbyssalHook");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Resonance, "Ability.Resonance");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Execute, "Ability.Execute");

	// States
	UE_DEFINE_GAMEPLAY_TAG(State_Deflecting, "State.Deflecting");
	UE_DEFINE_GAMEPLAY_TAG(State_Guarding, "State.Guarding");
	UE_DEFINE_GAMEPLAY_TAG(State_Invulnerable, "State.Invulnerable");
	UE_DEFINE_GAMEPLAY_TAG(State_PostureBroken, "State.PostureBroken");
	UE_DEFINE_GAMEPLAY_TAG(State_Downed, "State.Downed");
	UE_DEFINE_GAMEPLAY_TAG(State_Executing, "State.Executing");

	// Debuffs
	UE_DEFINE_GAMEPLAY_TAG(Debuff_SoulMark, "Debuff.SoulMark");

	// Boss Combat States
	UE_DEFINE_GAMEPLAY_TAG(Boss_State_Windup, "Boss.State.Windup");
	UE_DEFINE_GAMEPLAY_TAG(Boss_State_Active, "Boss.State.Active");
	UE_DEFINE_GAMEPLAY_TAG(Boss_State_Groggy, "Boss.State.Groggy");

	// Combat Gym Debug Tags
	UE_DEFINE_GAMEPLAY_TAG(State_Debug_GodMode, "State.Debug.GodMode");
	UE_DEFINE_GAMEPLAY_TAG(Data_Debug_SetPosture, "Data.Debug.SetPosture");
	UE_DEFINE_GAMEPLAY_TAG(Data_Debug_SetHealth, "Data.Debug.SetHealth");
}
