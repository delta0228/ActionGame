#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "ActionAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * Core GAS AttributeSet (HP, Posture, Soul) - No Stamina per GAME_SPEC.
 * All attributes are server-authoritative and replicated to clients.
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UActionAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UActionAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health", ReplicatedUsing = OnRep_Health)
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UActionAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health", ReplicatedUsing = OnRep_MaxHealth)
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UActionAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Posture", ReplicatedUsing = OnRep_Posture)
	FGameplayAttributeData Posture;
	ATTRIBUTE_ACCESSORS(UActionAttributeSet, Posture)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Posture", ReplicatedUsing = OnRep_MaxPosture)
	FGameplayAttributeData MaxPosture;
	ATTRIBUTE_ACCESSORS(UActionAttributeSet, MaxPosture)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Soul", ReplicatedUsing = OnRep_Soul)
	FGameplayAttributeData Soul;
	ATTRIBUTE_ACCESSORS(UActionAttributeSet, Soul)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Soul", ReplicatedUsing = OnRep_MaxSoul)
	FGameplayAttributeData MaxSoul;
	ATTRIBUTE_ACCESSORS(UActionAttributeSet, MaxSoul)

protected:
	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldHealth);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);

	UFUNCTION()
	void OnRep_Posture(const FGameplayAttributeData& OldPosture);

	UFUNCTION()
	void OnRep_MaxPosture(const FGameplayAttributeData& OldMaxPosture);

	UFUNCTION()
	void OnRep_Soul(const FGameplayAttributeData& OldSoul);

	UFUNCTION()
	void OnRep_MaxSoul(const FGameplayAttributeData& OldMaxSoul);
};
