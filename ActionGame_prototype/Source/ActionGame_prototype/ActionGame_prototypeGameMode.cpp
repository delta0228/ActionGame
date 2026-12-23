#include "ActionGame_prototypeGameMode.h"
#include "Action/ActionHUD.h"
#include "Action/ActionBossCharacter.h"
#include "Action/ActionArenaEnvironment.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"

AActionGame_prototypeGameMode::AActionGame_prototypeGameMode()
{
	HUDClass = AActionHUD::StaticClass();
	BossClassToSpawn = AActionBossCharacter::StaticClass();
}

void AActionGame_prototypeGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		return;
	}

	FVector ArenaCenter(320.f, 0.f, 0.f);
	FVector BossLoc(650.f, 0.f, 140.f);
	FRotator BossRot(0.f, 180.f, 0.f);

	if (AActor* Start = UGameplayStatics::GetActorOfClass(GetWorld(), APlayerStart::StaticClass()))
	{
		const FVector StartLoc = Start->GetActorLocation();
		const FVector Fwd = Start->GetActorForwardVector().GetSafeNormal2D();
		ArenaCenter = FVector(StartLoc.X + Fwd.X * 320.f, StartLoc.Y + Fwd.Y * 320.f, StartLoc.Z - 92.f);
		BossLoc = StartLoc + Fwd * BossSpawnForwardDistance + FVector(0.f, 0.f, 55.f);
		BossRot = (-Fwd).Rotation();
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	// 1. Spawn Dark-Fantasy Gothic Ruined Cathedral Arena (reflecting concept art)
	if (UGameplayStatics::GetActorOfClass(GetWorld(), AActionArenaEnvironment::StaticClass()) == nullptr)
	{
		GetWorld()->SpawnActor<AActionArenaEnvironment>(AActionArenaEnvironment::StaticClass(), ArenaCenter, FRotator::ZeroRotator, Params);
	}

	// 2. Spawn Greatsword Knight Boss
	if (BossClassToSpawn && UGameplayStatics::GetActorOfClass(GetWorld(), AActionBossCharacter::StaticClass()) == nullptr)
	{
		GetWorld()->SpawnActor<AActionBossCharacter>(BossClassToSpawn, BossLoc, BossRot, Params);
	}
}
