#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "ActionAbilitySystemComponent.generated.h"

/**
 * Minimal GAS AbilitySystemComponent skeleton for multiplayer Action RPG.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ACTIONGAME_PROTOTYPE_API UActionAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	UActionAbilitySystemComponent();

	/** Try activating any granted ability carrying the given GameplayTag. */
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	bool TryActivateAbilityByTag(FGameplayTag AbilityTag);

	/** Cancel any active abilities carrying the given GameplayTag. */
	UFUNCTION(BlueprintCallable, Category = "GAS|Abilities")
	void CancelAbilitiesByTag(FGameplayTag AbilityTag);
};
