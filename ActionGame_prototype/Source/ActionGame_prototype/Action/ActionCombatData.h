#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/DataAsset.h"
#include "ActionCombatData.generated.h"

class UAnimMontage;
class UAnimSequence;

UENUM(BlueprintType)
enum class EActionBossPatternKind : uint8
{
	None            UMETA(DisplayName = "None"),
	SlowOverhead    UMETA(DisplayName = "Slow Overhead Slam"),
	FastDoubleSlash UMETA(DisplayName = "Fast Double Slash"),
	RedThrust       UMETA(DisplayName = "Unblockable Red Thrust")
};

/**
 * DataTable Row for Player Skills & Basic Combos (backed by Data/DT_PlayerSkills.csv).
 * Enables zero-recompile AI balancing and rapid class expansion.
 */
USTRUCT(BlueprintType)
struct ACTIONGAME_PROTOTYPE_API FActionSkillDataRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float SoulCost = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float SoulGainOnHit = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float Cooldown = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float HealthDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float PostureDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float EmpowerMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float Range = 240.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float ActiveWindow = 0.16f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float RecoveryWindow = 0.24f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float HitstopDuration = 0.03f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float LaunchSpeed = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float SpecialDuration = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float ResonanceBonusDuration = 0.32f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float MontagePlayRate = 1.35f;
};

/**
 * DataTable Row for Boss Attack Patterns (backed by Data/DT_BossPatterns.csv).
 * Enables zero-recompile boss pattern tuning and rapid boss expansion.
 */
USTRUCT(BlueprintType)
struct ACTIONGAME_PROTOTYPE_API FActionBossPatternRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	FString PatternKindName = TEXT("SlowOverhead");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float WindUpTime = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float TrackingLockRatio = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float ActiveDuration = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float RecoveryTime = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float SecondHitDelay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float HealthDamage = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float SecondHitHealthDamage = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float PostureDamageOnGuard = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float DeflectBossPostureDamage = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float StrikeRange = 310.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float MinAimDot = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	bool bUnblockable = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float LungeSpeed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float WindUpPlayRate = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float ActivePlayRate = 1.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BossPattern")
	float NextCooldown = 1.30f;
};

/**
 * Primary Data Asset defining a Character or Boss archetype (stats + DataTable references).
 */
UCLASS(BlueprintType)
class ACTIONGAME_PROTOTYPE_API UActionCharacterConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	bool bIsBoss = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float MaxPosture = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float MaxSoul = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attributes")
	float StartingSoul = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float MoveSpeed = 560.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Posture")
	float PostureDecayRate = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Posture")
	float PostureDecayDelay = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tables")
	TObjectPtr<UDataTable> SkillDataTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tables")
	TObjectPtr<UDataTable> BossPatternDataTable;
};
