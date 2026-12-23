#include "Action/ActionGameplayAbilities.h"
#include "Action/ActionGameplayTags.h"
#include "ActionGame_prototypeCharacter.h"

UActionGameplayAbility::UActionGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

AActionGame_prototypeCharacter* UActionGameplayAbility::GetActionCharacter(const FGameplayAbilityActorInfo* ActorInfo) const
{
	return ActorInfo ? Cast<AActionGame_prototypeCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
}

// --- LMB: Basic Attack ---
UGA_BasicAttack::UGA_BasicAttack()
{
	FGameplayTagContainer Tags;
	Tags.AddTag(ActionGameplayTags::Ability_Attack);
	SetAssetTags(Tags);
}

void UGA_BasicAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (AActionGame_prototypeCharacter* Char = GetActionCharacter(ActorInfo))
	{
		Char->PerformBasicAttack();
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// --- RMB: Deflect / Guard ---
UGA_Deflect::UGA_Deflect()
{
	FGameplayTagContainer Tags;
	Tags.AddTag(ActionGameplayTags::Ability_Deflect);
	SetAssetTags(Tags);
	CancelAbilitiesWithTag.AddTag(ActionGameplayTags::Ability_Attack);
}

void UGA_Deflect::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (AActionGame_prototypeCharacter* Char = GetActionCharacter(ActorInfo))
	{
		Char->PerformDeflectStart();
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// --- Space: Quick Step ---
UGA_QuickStep::UGA_QuickStep()
{
	FGameplayTagContainer Tags;
	Tags.AddTag(ActionGameplayTags::Ability_QuickStep);
	SetAssetTags(Tags);
	CancelAbilitiesWithTag.AddTag(ActionGameplayTags::Ability_Attack);
}

void UGA_QuickStep::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (AActionGame_prototypeCharacter* Char = GetActionCharacter(ActorInfo))
	{
		Char->PerformQuickStep();
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// --- Q: Shadow Rush ---
UGA_ShadowRush::UGA_ShadowRush()
{
	FGameplayTagContainer Tags;
	Tags.AddTag(ActionGameplayTags::Ability_ShadowRush);
	SetAssetTags(Tags);
}

void UGA_ShadowRush::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (AActionGame_prototypeCharacter* Char = GetActionCharacter(ActorInfo))
	{
		Char->PerformShadowRush();
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// --- E: Abyssal Hook ---
UGA_AbyssalHook::UGA_AbyssalHook()
{
	FGameplayTagContainer Tags;
	Tags.AddTag(ActionGameplayTags::Ability_AbyssalHook);
	SetAssetTags(Tags);
}

void UGA_AbyssalHook::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (AActionGame_prototypeCharacter* Char = GetActionCharacter(ActorInfo))
	{
		Char->PerformAbyssalHook();
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// --- R: Resonance ---
UGA_Resonance::UGA_Resonance()
{
	FGameplayTagContainer Tags;
	Tags.AddTag(ActionGameplayTags::Ability_Resonance);
	SetAssetTags(Tags);
}

void UGA_Resonance::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (AActionGame_prototypeCharacter* Char = GetActionCharacter(ActorInfo))
	{
		Char->PerformResonance();
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// --- F: Execute ---
UGA_Execute::UGA_Execute()
{
	FGameplayTagContainer Tags;
	Tags.AddTag(ActionGameplayTags::Ability_Execute);
	SetAssetTags(Tags);
}

void UGA_Execute::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (AActionGame_prototypeCharacter* Char = GetActionCharacter(ActorInfo))
	{
		Char->PerformExecuteOrReviveStart();
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
