#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace ActionGameplayTags
{
	// Abilities
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Deflect);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_QuickStep);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_ShadowRush);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_AbyssalHook);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Resonance);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Execute);

	// States
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Deflecting);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Guarding);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Invulnerable);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_PostureBroken);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Downed);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Executing);

	// Debuffs
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Debuff_SoulMark);

	// Boss Combat States (synced with ActionBossCharacter phases & CombatGym monitor)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Boss_State_Windup);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Boss_State_Active);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Boss_State_Groggy);

	// Combat Gym Debug Tags (GAS-routed GodMode & SetByCaller data tags)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Debug_GodMode);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Debug_SetPosture);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Debug_SetHealth);
}
