#include "Action/ActionStageManager.h"
#include "Action/ActionEnemyCharacter.h"
#include "Action/ActionBossCharacter.h"
#include "Action/ActionMenuWidget.h"
#include "Action/ActionCombatWidget.h"
#include "Action/ActionAttributeSet.h"
#include "ActionGame_prototypePlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

AActionStageManager::AActionStageManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AActionStageManager::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		MenuWidget = CreateWidget<UActionMenuWidget>(PC, UActionMenuWidget::StaticClass());
		if (MenuWidget)
		{
			MenuWidget->AddToViewport(50);
		}
	}

	// If launched with -AutoStartStage1 (e.g. automated live verification), jump straight into Zone 1!
	if (FParse::Param(FCommandLine::Get(), TEXT("AutoStartStage1")))
	{
		StartCampaign(EActionPlayerClass::AbyssalHunter, false);
	}
	else
	{
		ShowTitle();
	}
}

void AActionStageManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (CurrentStagePhase == EActionStagePhase::Title || CurrentStagePhase == EActionStagePhase::Victory || CurrentStagePhase == EActionStagePhase::Defeat)
	{
		return;
	}

	UpdateObjectiveHUD();

	// Wire Party Wipe / Defeat Screen cleanly when all players are downed
	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	if (Players.Num() > 0)
	{
		bool bAnyAlive = false;
		for (AActor* A : Players)
		{
			if (AActionGame_prototypeCharacter* P = Cast<AActionGame_prototypeCharacter>(A))
			{
				if (!P->IsDowned()) { bAnyAlive = true; break; }
			}
		}
		if (!bAnyAlive)
		{
			CurrentStagePhase = EActionStagePhase::Defeat;
			if (MenuWidget)
			{
				MenuWidget->ShowDefeatScreen(this);
			}
		}
	}
}

void AActionStageManager::ShowTitle()
{
	ClearActiveEnemiesAndBosses();
	CurrentStagePhase = EActionStagePhase::Title;
	if (MenuWidget)
	{
		MenuWidget->ShowTitleScreen(this);
	}
}

void AActionStageManager::StartCampaign(EActionPlayerClass ChosenClass, bool bBossRushMode)
{
	bIsBossRush = bBossRushMode;
	CampaignStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	if (AActionGame_prototypeCharacter* Player = Cast<AActionGame_prototypeCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
	{
		Player->SetPlayerClass(ChosenClass);
		Player->TotalPerfectDeflects = 0;
		Player->TotalExecutions = 0;
	}

	if (MenuWidget)
	{
		MenuWidget->HideMenu();
	}

	ClearActiveEnemiesAndBosses();
	EnterStagePhase(bIsBossRush ? EActionStagePhase::Zone2_Cloister : EActionStagePhase::Zone1_Courtyard);
}

void AActionStageManager::ClearActiveEnemiesAndBosses()
{
	for (const TWeakObjectPtr<AActor>& W : ActiveWaveActors)
	{
		if (AActor* A = W.Get())
		{
			A->Destroy();
		}
	}
	ActiveWaveActors.Empty();
	RemainingTargetsInPhase = 0;
}

void AActionStageManager::SpawnEnemy(int32 ArchetypeIdx, const FVector& OffsetFromCenter)
{
	if (!HasAuthority() || !GetWorld()) return;

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector SpawnLoc = GetActorLocation() + OffsetFromCenter;
	if (AActionEnemyCharacter* E = GetWorld()->SpawnActor<AActionEnemyCharacter>(AActionEnemyCharacter::StaticClass(), SpawnLoc, FRotator(0.f, 180.f, 0.f), P))
	{
		E->ConfigureArchetype(ArchetypeIdx == 1 ? EActionEnemyArchetype::BlackironCrossbowman : EActionEnemyArchetype::RottenShieldbearer);
		E->OnEnemyDefeated.AddDynamic(this, &AActionStageManager::OnTrackedEnemyDefeated);
		ActiveWaveActors.Add(E);
		RemainingTargetsInPhase++;
	}
}

void AActionStageManager::SpawnBoss(int32 BossArchetypeIdx, const FVector& OffsetFromCenter)
{
	if (!HasAuthority() || !GetWorld()) return;

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector SpawnLoc = GetActorLocation() + OffsetFromCenter;
	if (AActionBossCharacter* B = GetWorld()->SpawnActor<AActionBossCharacter>(AActionBossCharacter::StaticClass(), SpawnLoc, FRotator(0.f, 180.f, 0.f), P))
	{
		B->bAutoRespawnOnDeath = false;
		EActionBossArchetype Arch = EActionBossArchetype::GreatswordKnight;
		if (BossArchetypeIdx == 1) Arch = EActionBossArchetype::AshenLancer;
		else if (BossArchetypeIdx == 2) Arch = EActionBossArchetype::AbyssalHighPriest;
		B->ConfigureBossArchetype(Arch);
		B->OnBossDefeated.AddDynamic(this, &AActionStageManager::OnTrackedBossDefeated);
		ActiveWaveActors.Add(B);
		RemainingTargetsInPhase++;
	}
}

void AActionStageManager::EnterStagePhase(EActionStagePhase NewPhase)
{
	CurrentStagePhase = NewPhase;
	RemainingTargetsInPhase = 0;

	if (NewPhase == EActionStagePhase::Zone1_Courtyard)
	{
		// Zone 1: 2 Rotten Shieldbearers + 1 Blackiron Crossbowman (Parry & Projectile Reflection!)
		SpawnEnemy(0, FVector(280.f, -150.f, 120.f));
		SpawnEnemy(0, FVector(310.f, 150.f, 120.f));
		SpawnEnemy(1, FVector(560.f, 0.f, 120.f));
	}
	else if (NewPhase == EActionStagePhase::Zone2_Cloister)
	{
		if (!bIsBossRush)
		{
			SpawnEnemy(0, FVector(320.f, -180.f, 120.f));
			SpawnEnemy(1, FVector(540.f, 200.f, 120.f));
		}
		// Mini-Boss: Ashen Lancer
		SpawnBoss(1, FVector(460.f, 0.f, 140.f));
	}
	else if (NewPhase == EActionStagePhase::Zone3_Sanctum_Knight)
	{
		// Main Stage Boss: Greatsword Knight
		SpawnBoss(0, FVector(420.f, 0.f, 140.f));
	}
	else if (NewPhase == EActionStagePhase::Zone3_Sanctum_HighPriest)
	{
		// Final Stage Boss: Abyssal High Priest (Phase 1 Melee -> Phase 2 Bolts + Hazard Rings)
		SpawnBoss(2, FVector(460.f, 0.f, 140.f));
	}
	else if (NewPhase == EActionStagePhase::Victory)
	{
		const float ClearTime = GetWorld() ? (GetWorld()->GetTimeSeconds() - CampaignStartTime) : 0.f;
		int32 Deflects = 0;
		int32 Executions = 0;
		FString ClsName = TEXT("EXECUTIONER");
		if (AActionGame_prototypeCharacter* P = Cast<AActionGame_prototypeCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
		{
			Deflects = P->TotalPerfectDeflects;
			Executions = P->TotalExecutions;
			ClsName = P->GetPlayerClassDisplayName();
		}
		if (MenuWidget)
		{
			MenuWidget->ShowVictoryScreen(this, ClearTime, Deflects, Executions, ClsName);
		}
	}

	UpdateObjectiveHUD();
}

void AActionStageManager::HealPlayersCheckpoint(float HealAmount)
{
	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	for (AActor* A : Players)
	{
		if (AActionGame_prototypeCharacter* P = Cast<AActionGame_prototypeCharacter>(A))
		{
			if (P->AttributeSet)
			{
				P->AttributeSet->SetHealth(FMath::Clamp(P->AttributeSet->GetHealth() + HealAmount, 0.f, P->AttributeSet->GetMaxHealth()));
				P->AttributeSet->SetPosture(0.f);
			}
			P->ShowFeedback(FString::Printf(TEXT("CHECKPOINT CLEARED! (+%.0f HP)"), HealAmount), FLinearColor(0.35f, 1.f, 0.55f), 2.2f);
		}
	}
}

void AActionStageManager::OnTrackedEnemyDefeated(AActionEnemyCharacter* DefeatedEnemy)
{
	RemainingTargetsInPhase = FMath::Max(0, RemainingTargetsInPhase - 1);
	if (RemainingTargetsInPhase == 0)
	{
		HealPlayersCheckpoint(45.f);
		FTimerHandle NextH;
		GetWorldTimerManager().SetTimer(NextH, [this]()
		{
			if (CurrentStagePhase == EActionStagePhase::Zone1_Courtyard)
			{
				EnterStagePhase(EActionStagePhase::Zone2_Cloister);
			}
		}, 2.2f, false);
	}
}

void AActionStageManager::OnTrackedBossDefeated(AActionBossCharacter* DefeatedBoss)
{
	RemainingTargetsInPhase = FMath::Max(0, RemainingTargetsInPhase - 1);
	if (RemainingTargetsInPhase == 0)
	{
		HealPlayersCheckpoint(65.f);
		FTimerHandle NextH;
		GetWorldTimerManager().SetTimer(NextH, [this]()
		{
			if (CurrentStagePhase == EActionStagePhase::Zone2_Cloister)
			{
				EnterStagePhase(EActionStagePhase::Zone3_Sanctum_Knight);
			}
			else if (CurrentStagePhase == EActionStagePhase::Zone3_Sanctum_Knight)
			{
				EnterStagePhase(EActionStagePhase::Zone3_Sanctum_HighPriest);
			}
			else if (CurrentStagePhase == EActionStagePhase::Zone3_Sanctum_HighPriest)
			{
				EnterStagePhase(EActionStagePhase::Victory);
			}
		}, 2.6f, false);
	}
}

void AActionStageManager::UpdateObjectiveHUD()
{
	FString ObjText;
	switch (CurrentStagePhase)
	{
	case EActionStagePhase::Zone1_Courtyard:
		ObjText = FString::Printf(TEXT("STAGE 1  [ZONE 1/3: COURTYARD]\nDefeat Vanguard Enemies (%d Remaining) - Parry Bolts Back!"), RemainingTargetsInPhase);
		break;
	case EActionStagePhase::Zone2_Cloister:
		ObjText = FString::Printf(TEXT("STAGE 1  [ZONE 2/3: CLOISTER]\nVanquish Mini-Boss ASHEN LANCER (%d Remaining)"), RemainingTargetsInPhase);
		break;
	case EActionStagePhase::Zone3_Sanctum_Knight:
		ObjText = TEXT("STAGE 1  [ZONE 3/3: SANCTUM]\nDefeat GREATSWORD KNIGHT");
		break;
	case EActionStagePhase::Zone3_Sanctum_HighPriest:
		ObjText = TEXT("STAGE 1  [FINAL BOSS]\nVanquish ABYSSAL HIGH PRIEST (2 Phases)");
		break;
	default:
		ObjText = TEXT("");
		break;
	}

	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), Widgets, UActionCombatWidget::StaticClass(), false);
	for (UUserWidget* W : Widgets)
	{
		if (UActionCombatWidget* HUD = Cast<UActionCombatWidget>(W))
		{
			HUD->SetStageObjectiveText(ObjText);
		}
	}
}
