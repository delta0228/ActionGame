#include "Action/ActionAnimNotifies.h"
#include "Action/ActionBossCharacter.h"
#include "ActionGame_prototypeCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void UAnimNotifyState_ActionAttackWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if (!MeshComp || !MeshComp->GetOwner()) return;

	if (AActionGame_prototypeCharacter* Player = Cast<AActionGame_prototypeCharacter>(MeshComp->GetOwner()))
	{
		Player->Notify_SetAttackActiveWindow(true);
	}
}

void UAnimNotifyState_ActionAttackWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	if (!MeshComp || !MeshComp->GetOwner()) return;

	if (AActionGame_prototypeCharacter* Player = Cast<AActionGame_prototypeCharacter>(MeshComp->GetOwner()))
	{
		Player->Notify_SetAttackActiveWindow(false);
	}
}

void UAnimNotifyState_BossAttackPhase::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if (!MeshComp || !MeshComp->GetOwner()) return;

	if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(MeshComp->GetOwner()))
	{
		Boss->Notify_OnAnimPhaseBegin(PhaseTag, bIsActiveStrikeWindow, bIsSecondHit);
	}
}

void UAnimNotifyState_BossAttackPhase::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
	if (!bIsActiveStrikeWindow || !MeshComp || !MeshComp->GetOwner()) return;

	if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(MeshComp->GetOwner()))
	{
		Boss->Notify_TickActiveBladeSweep(FrameDeltaTime, bIsSecondHit);
	}
}

void UAnimNotifyState_BossAttackPhase::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	if (!MeshComp || !MeshComp->GetOwner()) return;

	if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(MeshComp->GetOwner()))
	{
		Boss->Notify_OnAnimPhaseEnd(PhaseTag, bIsActiveStrikeWindow);
	}
}

void UAnimNotify_ActionBossStrike::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (!MeshComp || !MeshComp->GetOwner()) return;

	if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(MeshComp->GetOwner()))
	{
		Boss->Notify_TriggerBossStrike(bIsSecondHit);
	}
}

void UAnimNotify_ActionFootstep::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (!MeshComp || !MeshComp->GetOwner()) return;

	if (USoundBase* StepSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/HighResArt/Audio/SFX_StoneFootstep.SFX_StoneFootstep")))
	{
		UGameplayStatics::PlaySoundAtLocation(MeshComp->GetOwner(), StepSfx, MeshComp->GetComponentLocation(), VolumeMultiplier, FMath::FRandRange(0.92f, 1.08f));
	}
}
