#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "ActionAnimNotifies.generated.h"

/**
 * AnimNotifyState opening and closing exact active hit/cancel windows on Montage frames.
 * Used in Phase 1 to sync melee hit frames and asymmetric cancel windows precisely to 3D animations.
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
 * AnimNotify firing a boss strike evaluation on the exact blade-contact frame of a Montage.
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
