#include "Action/ActionAbilitySystemComponent.h"

UActionAbilitySystemComponent::UActionAbilitySystemComponent()
{
	SetIsReplicated(true);
	SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
}

bool UActionAbilitySystemComponent::TryActivateAbilityByTag(FGameplayTag AbilityTag)
{
	if (!AbilityTag.IsValid())
	{
		return false;
	}

	FGameplayTagContainer TagContainer;
	TagContainer.AddTag(AbilityTag);
	return TryActivateAbilitiesByTag(TagContainer);
}

void UActionAbilitySystemComponent::CancelAbilitiesByTag(FGameplayTag AbilityTag)
{
	if (!AbilityTag.IsValid())
	{
		return;
	}

	FGameplayTagContainer TagContainer;
	TagContainer.AddTag(AbilityTag);
	CancelAbilities(&TagContainer);
}
