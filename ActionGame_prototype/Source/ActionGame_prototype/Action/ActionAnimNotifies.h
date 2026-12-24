#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "ActionAnimNotifies.generated.h"

/**
 * AnimNotifyState opening and closing exact active hit/cancel windows on Player Montage frames.
 * Used to sync melee hit frames and asymmetric cancel windows precisely to 3D animations.
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UAnimNotifyState_ActionAttackWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};

/**
 * M1 Core Loop AnimNotifyState for Boss Montages (e.g. AM_Boss_Overhead_M1).
 * Syncs GAS PhaseTag (Boss.State.Windup / Boss.State.Active), PlayRate curve (tame & tsume),
 * and frame-exact 3D sword-socket blade sweep evaluation during active strike frames.
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UAnimNotifyState_BossAttackPhase : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	/** GAS tag synced to Boss ASC during this window (Boss.State.Windup or Boss.State.Active). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|GAS")
	FGameplayTag PhaseTag;

	/** True during the exact blade-contact strike frames (e.g. 0.10s Active window). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|GAS")
	bool bIsActiveStrikeWindow = false;

	/** True for the second strike of a multi-hit pattern (e.g. FastDoubleSlash). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|GAS")
	bool bIsSecondHit = false;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};

/**
 * Legacy single-frame AnimNotify firing a boss strike evaluation on a single Montage frame.
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UAnimNotify_ActionBossStrike : public UAnimNotify
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	bool bIsSecondHit = false;

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};

/**
 * AnimNotify playing a pitch-randomized gothic stone footstep SFX.
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API UAnimNotify_ActionFootstep : public UAnimNotify
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	float VolumeMultiplier = 0.45f;

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
