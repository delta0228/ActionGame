#include "Action/ActionAttributeSet.h"
#include "Action/ActionBossCharacter.h"
#include "Net/UnrealNetwork.h"
#include "GameplayEffectExtension.h"

UActionAttributeSet::UActionAttributeSet()
{
	InitMaxHealth(100.f);
	InitHealth(100.f);
	InitMaxPosture(100.f);
	InitPosture(0.f);
	InitMaxSoul(100.f);
	InitSoul(30.f);
}

void UActionAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UActionAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UActionAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UActionAttributeSet, Posture, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UActionAttributeSet, MaxPosture, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UActionAttributeSet, Soul, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UActionAttributeSet, MaxSoul, COND_None, REPNOTIFY_Always);
}

void UActionAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetPostureAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxPosture());
	}
	else if (Attribute == GetSoulAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxSoul());
	}
}

void UActionAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));
	}
	else if (Data.EvaluatedData.Attribute == GetPostureAttribute())
	{
		const float ClampedPosture = FMath::Clamp(GetPosture(), 0.f, GetMaxPosture());
		SetPosture(ClampedPosture);

		// Route Posture changes via GAS GameplayEffect into the boss's recovery timer & groggy path
		if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(GetOwningActor()))
		{
			if (ClampedPosture > 0.f)
			{
				Boss->Notify_PostureModifiedFromGAS();
			}
			if (ClampedPosture >= GetMaxPosture() && GetMaxPosture() > 0.f)
			{
				Boss->TriggerPostureBrokenFromGAS();
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetSoulAttribute())
	{
		SetSoul(FMath::Clamp(GetSoul(), 0.f, GetMaxSoul()));
	}
}

void UActionAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UActionAttributeSet, Health, OldHealth);
}

void UActionAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UActionAttributeSet, MaxHealth, OldMaxHealth);
}

void UActionAttributeSet::OnRep_Posture(const FGameplayAttributeData& OldPosture)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UActionAttributeSet, Posture, OldPosture);
}

void UActionAttributeSet::OnRep_MaxPosture(const FGameplayAttributeData& OldMaxPosture)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UActionAttributeSet, MaxPosture, OldMaxPosture);
}

void UActionAttributeSet::OnRep_Soul(const FGameplayAttributeData& OldSoul)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UActionAttributeSet, Soul, OldSoul);
}

void UActionAttributeSet::OnRep_MaxSoul(const FGameplayAttributeData& OldMaxSoul)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UActionAttributeSet, MaxSoul, OldMaxSoul);
}
