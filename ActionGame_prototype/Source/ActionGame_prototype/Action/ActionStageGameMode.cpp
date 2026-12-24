#include "Action/ActionStageGameMode.h"
#include "Action/ActionArenaEnvironment.h"
#include "Action/ActionStageManager.h"
#include "Action/ActionHUD.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AActionStageGameMode::AActionStageGameMode()
{
	HUDClass = AActionHUD::StaticClass();

	static ConstructorHelpers::FClassFinder<APawn> PawnBP(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PawnBP.Succeeded()) DefaultPawnClass = PawnBP.Class;

	static ConstructorHelpers::FClassFinder<APlayerController> PCBP(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController"));
	if (PCBP.Succeeded()) PlayerControllerClass = PCBP.Class;
}

void AActionStageGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority()) return;

	FVector ArenaCenter(240.f, 0.f, 0.f);
	if (AActor* Start = UGameplayStatics::GetActorOfClass(GetWorld(), APlayerStart::StaticClass()))
	{
		const FVector SLoc = Start->GetActorLocation();
		ArenaCenter = FVector(SLoc.X + 260.f, SLoc.Y, SLoc.Z - 96.f);
	}

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	if (!UGameplayStatics::GetActorOfClass(GetWorld(), AActionArenaEnvironment::StaticClass()))
	{
		GetWorld()->SpawnActor<AActionArenaEnvironment>(AActionArenaEnvironment::StaticClass(), ArenaCenter, FRotator::ZeroRotator, P);
	}
	if (!UGameplayStatics::GetActorOfClass(GetWorld(), AActionStageManager::StaticClass()))
	{
		GetWorld()->SpawnActor<AActionStageManager>(AActionStageManager::StaticClass(), ArenaCenter, FRotator::ZeroRotator, P);
	}
}
