#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "ActionGameplayAbilities.generated.h"

class AActionGame_prototypeCharacter;

/**
 * Base GameplayAbility for ActionGame_prototype (Executioner class).
 */
UCLASS(Abstract)
class ACTIONGAME_PROTOTYPE_API UActionGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UActionGameplayAbility();

protected:
	AActionGame_prototypeCharacter* GetActionCharacter(const FGameplayAbilityActorInfo* ActorInfo) const;
};

/** LMB: 3-Hit Fast Combo Attack (Ability.Attack) */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UGA_BasicAttack : public UActionGameplayAbility
{
	GENERATED_BODY()

public:
	UGA_BasicAttack();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** RMB: Deflect & Guard (Ability.Deflect) - Immediately cancels Attack */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UGA_Deflect : public UActionGameplayAbility
{
	GENERATED_BODY()

public:
	UGA_Deflect();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Space: Quick Step (Ability.QuickStep) - 0 cost, 0.3s CD, 0.2s Invulnerable */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UGA_QuickStep : public UActionGameplayAbility
{
	GENERATED_BODY()

public:
	UGA_QuickStep();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Q: Shadow Rush (Ability.ShadowRush) - 15 Soul, 4s CD, Empowered after Perfect Deflect */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UGA_ShadowRush : public UActionGameplayAbility
{
	GENERATED_BODY()

public:
	UGA_ShadowRush();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** E: Abyssal Hook (Ability.AbyssalHook) - 20 Soul, 8s CD, Pulls small enemies or zips to Boss */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UGA_AbyssalHook : public UActionGameplayAbility
{
	GENERATED_BODY()

public:
	UGA_AbyssalHook();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** R: Covenant Resonance (Ability.Resonance) - 100 Soul, 40s CD, 10s party deflect buff + pause enemy posture decay */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UGA_Resonance : public UActionGameplayAbility
{
	GENERATED_BODY()

public:
	UGA_Resonance();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** F: Execute / Deathblow (Ability.Execute) - Server 1-Player Lock on Posture-Broken enemy */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UGA_Execute : public UActionGameplayAbility
{
	GENERATED_BODY()

public:
	UGA_Execute();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
