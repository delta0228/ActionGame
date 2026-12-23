#include "ActionGame_prototypeCharacter.h"
#include "ActionGame_prototypePlayerController.h"
#include "ActionGame_prototype.h"
#include "Action/ActionAbilitySystemComponent.h"
#include "Action/ActionAttributeSet.h"
#include "Action/ActionGameplayTags.h"
#include "Action/ActionGameplayAbilities.h"
#include "Action/ActionBossCharacter.h"
#include "Action/ActionVFXActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AActionGame_prototypeCharacter::AActionGame_prototypeCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Crisp isometric action movement (no stamina)
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 900.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 560.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2600.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.f;

	// Fixed Isometric / Quarter-View Camera per GAME_SPEC.md
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->TargetArmLength = 1150.0f;
	CameraBoom->SetRelativeRotation(FRotator(-55.0f, -45.0f, 0.0f));
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// GAS Components
	AbilitySystemComponent = CreateDefaultSubobject<UActionAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<UActionAttributeSet>(TEXT("AttributeSet"));

	// Real sculpted CC0 Hooded Executioner 3D Model (replaces mannequin + box cloak!)
	ExecutionerBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExecutionerBodyMesh"));
	ExecutionerBodyMesh->SetupAttachment(RootComponent);
	ExecutionerBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ExecFinder(TEXT("/Game/HighResArt/CC0/Player_Executioner/Player_Executioner/StaticMeshes/Player_Executioner.Player_Executioner"));
	if (ExecFinder.Succeeded())
	{
		ExecutionerBodyMesh->SetStaticMesh(ExecFinder.Object);
	}
	ExecutionerBodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -2.f));
	ExecutionerBodyMesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	ExecutionerBodyMesh->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.95f));

	// Real sculpted CC0 Medieval Longsword
	SwordPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SwordPivot"));
	SwordPivot->SetupAttachment(RootComponent);
	SwordPivot->SetRelativeLocation(FVector(16.f, 28.f, 6.f));

	LongswordMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LongswordMesh"));
	LongswordMesh->SetupAttachment(SwordPivot);
	LongswordMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SwordFinder(TEXT("/Game/HighResArt/CC0/Player_Longsword/Player_Longsword/StaticMeshes/Player_Longsword.Player_Longsword"));
	if (SwordFinder.Succeeded())
	{
		LongswordMesh->SetStaticMesh(SwordFinder.Object);
	}
	LongswordMesh->SetRelativeLocation(FVector(58.f, 0.f, 0.f));
	LongswordMesh->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	LongswordMesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.75f));

	// Dynamic combat flash light (Gold deflect / Cyan dash / Purple hook)
	CombatFlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CombatFlashLight"));
	CombatFlashLight->SetupAttachment(RootComponent);
	CombatFlashLight->SetRelativeLocation(FVector(35.f, 0.f, 45.f));
	CombatFlashLight->SetIntensity(0.f);
	CombatFlashLight->SetAttenuationRadius(380.f);
}

UAbilitySystemComponent* AActionGame_prototypeCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AActionGame_prototypeCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AActionGame_prototypeCharacter, bIsDeflecting);
	DOREPLIFETIME(AActionGame_prototypeCharacter, bIsGuarding);
	DOREPLIFETIME(AActionGame_prototypeCharacter, bIsInvulnerable);
	DOREPLIFETIME(AActionGame_prototypeCharacter, bIsDowned);
	DOREPLIFETIME(AActionGame_prototypeCharacter, bIsExecuting);
	DOREPLIFETIME(AActionGame_prototypeCharacter, bIsResonanceActive);
	DOREPLIFETIME(AActionGame_prototypeCharacter, bPostDeflectEmpowered);
	DOREPLIFETIME(AActionGame_prototypeCharacter, ComboStep);
	DOREPLIFETIME(AActionGame_prototypeCharacter, ReviveProgress);
}

void AActionGame_prototypeCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Enforce fixed isometric camera (tighter cinematic quarter-view angle to showcase 4K PBR details)
	if (CameraBoom)
	{
		CameraBoom->SetUsingAbsoluteRotation(true);
		CameraBoom->TargetArmLength = 980.0f;
		CameraBoom->SetWorldRotation(FRotator(-48.0f, -45.0f, 0.0f));
		CameraBoom->bUsePawnControlRotation = false;
		CameraBoom->bDoCollisionTest = false;
	}

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
		if (HasAuthority())
		{
			GrantDefaultAbilities();
		}
	}

	bDemoAutoPlayEnabled = FParse::Param(FCommandLine::Get(), TEXT("DemoAutoPlay"));

	// Hide BP_ThirdPersonCharacter's default mannequin mesh so sculpted Hooded Executioner 3D model is shown cleanly
	if (GetMesh())
	{
		GetMesh()->SetVisibility(false, true);
	}
}

void AActionGame_prototypeCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
		if (HasAuthority())
		{
			GrantDefaultAbilities();
		}
	}

	bDemoAutoPlayEnabled = FParse::Param(FCommandLine::Get(), TEXT("DemoAutoPlay"));

	// Hide BP_ThirdPersonCharacter's default mannequin mesh so sculpted Hooded Executioner 3D model is shown cleanly
	if (GetMesh())
	{
		GetMesh()->SetVisibility(false, true);
	}
}

void AActionGame_prototypeCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}
}

void AActionGame_prototypeCharacter::GrantDefaultAbilities()
{
	if (!HasAuthority() || !AbilitySystemComponent || bAbilitiesGranted)
	{
		return;
	}

	const TArray<TSubclassOf<UGameplayAbility>> AbilitiesToGrant = {
		UGA_BasicAttack::StaticClass(),
		UGA_Deflect::StaticClass(),
		UGA_QuickStep::StaticClass(),
		UGA_ShadowRush::StaticClass(),
		UGA_AbyssalHook::StaticClass(),
		UGA_Resonance::StaticClass(),
		UGA_Execute::StaticClass()
	};

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : AbilitiesToGrant)
	{
		if (AbilityClass)
		{
			AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this));
		}
	}

	bAbilitiesGranted = true;
}

void AActionGame_prototypeCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateSwordVisualPose(DeltaTime);
	UpdateCameraShake(DeltaTime);
	if (CombatFlashLight && CombatFlashLight->Intensity > 1.f)
	{
		CombatFlashLight->SetIntensity(FMath::FInterpTo(CombatFlashLight->Intensity, 0.f, DeltaTime, 12.f));
	}

	// Process buffered combat input as soon as lockouts clear
	ProcessBufferedInput();

	if (bDemoAutoPlayEnabled && IsLocallyControlled())
	{
		UpdateDemoAutoPlay(DeltaTime);
	}

	if (HasAuthority())
	{
		// Natural player posture recovery when not guarding and 2.5s since last hit
		const float Now = GetWorld()->GetTimeSeconds();
		if (!bIsGuarding && !bIsDowned && Now > LastDamageTime + 2.5f && AttributeSet && AttributeSet->GetPosture() > 0.f)
		{
			AttributeSet->SetPosture(FMath::Max(0.f, AttributeSet->GetPosture() - 18.f * DeltaTime));
		}

		UpdateAllyRevive(DeltaTime);
	}
}

void AActionGame_prototypeCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Space (JumpAction) -> QuickStep per GAME_SPEC
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AActionGame_prototypeCharacter::OnQuickStepPressed);
		}
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AActionGame_prototypeCharacter::Move);
		}
	}

	// Direct Action Key Bindings (work immediately with zero .uasset editing)
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AActionGame_prototypeCharacter::OnAttackPressed);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AActionGame_prototypeCharacter::OnDeflectPressed);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &AActionGame_prototypeCharacter::OnDeflectReleased);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AActionGame_prototypeCharacter::OnQuickStepPressed);
	PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, this, &AActionGame_prototypeCharacter::OnShadowRushPressed);
	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &AActionGame_prototypeCharacter::OnAbyssalHookPressed);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &AActionGame_prototypeCharacter::OnResonancePressed);
	PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &AActionGame_prototypeCharacter::OnExecutePressed);
	PlayerInputComponent->BindKey(EKeys::F, IE_Released, this, &AActionGame_prototypeCharacter::OnExecuteReleased);
}

void AActionGame_prototypeCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);
}

void AActionGame_prototypeCharacter::Look(const FInputActionValue& Value)
{
	// Intentionally ignored in fixed isometric quarter-view camera
}

void AActionGame_prototypeCharacter::DoMove(float Right, float Forward)
{
	if (bIsDowned || bIsExecuting || !GetController())
	{
		return;
	}

	// Move relative to fixed isometric camera yaw (-45 deg)
	const FRotator CamYawRot(0.f, CameraBoom ? CameraBoom->GetComponentRotation().Yaw : -45.f, 0.f);
	const FVector ForwardDir = FRotationMatrix(CamYawRot).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(CamYawRot).GetUnitAxis(EAxis::Y);

	const FVector Combined = (ForwardDir * Forward + RightDir * Right);
	if (!Combined.IsNearlyZero())
	{
		LastMoveInputDir = Combined.GetSafeNormal();
	}

	const float MoveScale = bIsGuarding ? 0.55f : 1.0f;
	AddMovementInput(ForwardDir, Forward * MoveScale);
	AddMovementInput(RightDir, Right * MoveScale);
}

void AActionGame_prototypeCharacter::DoLook(float Yaw, float Pitch)
{
	// Fixed isometric camera does not orbit with mouse
}

void AActionGame_prototypeCharacter::DoJumpStart()
{
	OnQuickStepPressed();
}

void AActionGame_prototypeCharacter::DoJumpEnd()
{
}

// ============================================================================
// Attribute & Cooldown Getters
// ============================================================================

float AActionGame_prototypeCharacter::GetHealth() const { return AttributeSet ? AttributeSet->GetHealth() : 0.f; }
float AActionGame_prototypeCharacter::GetMaxHealth() const { return AttributeSet ? AttributeSet->GetMaxHealth() : 100.f; }
float AActionGame_prototypeCharacter::GetPosture() const { return AttributeSet ? AttributeSet->GetPosture() : 0.f; }
float AActionGame_prototypeCharacter::GetMaxPosture() const { return AttributeSet ? AttributeSet->GetMaxPosture() : 100.f; }
float AActionGame_prototypeCharacter::GetSoul() const { return AttributeSet ? AttributeSet->GetSoul() : 0.f; }
float AActionGame_prototypeCharacter::GetMaxSoul() const { return AttributeSet ? AttributeSet->GetMaxSoul() : 100.f; }

float AActionGame_prototypeCharacter::GetCooldownRemaining(FName SkillName) const
{
	if (!GetWorld()) return 0.f;
	const float Now = GetWorld()->GetTimeSeconds();
	if (SkillName == "QuickStep") return FMath::Max(0.f, QuickStepReadyTime - Now);
	if (SkillName == "ShadowRush") return FMath::Max(0.f, ShadowRushReadyTime - Now);
	if (SkillName == "AbyssalHook") return FMath::Max(0.f, AbyssalHookReadyTime - Now);
	if (SkillName == "Resonance") return FMath::Max(0.f, ResonanceReadyTime - Now);
	return 0.f;
}

// ============================================================================
// Input Handlers + Buffering (0.18s) + Asymmetric Cancel
// ============================================================================

void AActionGame_prototypeCharacter::QueueBufferedInput(EBufferedCombatInput InputType)
{
	BufferedInput = InputType;
	BufferedInputExpireTime = GetWorld()->GetTimeSeconds() + 0.18f; // 0.15~0.20s per GAS_AND_NETWORK.md
}

void AActionGame_prototypeCharacter::ProcessBufferedInput()
{
	if (BufferedInput == EBufferedCombatInput::None || !IsLocallyControlled())
	{
		return;
	}

	if (GetWorld()->GetTimeSeconds() > BufferedInputExpireTime)
	{
		BufferedInput = EBufferedCombatInput::None;
		return;
	}

	// Only consume attack buffer once the active hit window finishes (Asymmetric Cancel rule)
	if (BufferedInput == EBufferedCombatInput::Attack && !bAttackActiveWindow)
	{
		BufferedInput = EBufferedCombatInput::None;
		if (AbilitySystemComponent) AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_Attack);
	}
	else if (BufferedInput == EBufferedCombatInput::QuickStep && GetCooldownRemaining("QuickStep") <= 0.f)
	{
		BufferedInput = EBufferedCombatInput::None;
		if (AbilitySystemComponent) AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_QuickStep);
	}
	else if (BufferedInput == EBufferedCombatInput::ShadowRush && GetCooldownRemaining("ShadowRush") <= 0.f)
	{
		BufferedInput = EBufferedCombatInput::None;
		if (AbilitySystemComponent) AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_ShadowRush);
	}
}

void AActionGame_prototypeCharacter::OnAttackPressed()
{
	if (bIsDowned || bIsExecuting) return;

	// Asymmetric Cancel: Attack -> Attack must wait until active hit window ends
	if (bAttackActiveWindow)
	{
		QueueBufferedInput(EBufferedCombatInput::Attack);
		return;
	}

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_Attack);
	}
}

void AActionGame_prototypeCharacter::OnDeflectPressed()
{
	if (bIsDowned || bIsExecuting) return;

	// Asymmetric Cancel: Attack -> Deflect allowed at ANY frame!
	CancelActiveAttack();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_Deflect);
	}
}

void AActionGame_prototypeCharacter::OnDeflectReleased()
{
	PerformDeflectRelease();
}

void AActionGame_prototypeCharacter::OnQuickStepPressed()
{
	if (bIsDowned || bIsExecuting) return;

	if (GetCooldownRemaining("QuickStep") > 0.f)
	{
		QueueBufferedInput(EBufferedCombatInput::QuickStep);
		return;
	}

	// Asymmetric Cancel: Attack -> QuickStep allowed at ANY frame!
	CancelActiveAttack();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_QuickStep);
	}
}

void AActionGame_prototypeCharacter::OnShadowRushPressed()
{
	if (bIsDowned || bIsExecuting) return;
	if (GetCooldownRemaining("ShadowRush") > 0.f)
	{
		QueueBufferedInput(EBufferedCombatInput::ShadowRush);
		return;
	}
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_ShadowRush);
	}
}

void AActionGame_prototypeCharacter::OnAbyssalHookPressed()
{
	if (bIsDowned || bIsExecuting) return;
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_AbyssalHook);
	}
}

void AActionGame_prototypeCharacter::OnResonancePressed()
{
	if (bIsDowned || bIsExecuting) return;
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_Resonance);
	}
}

void AActionGame_prototypeCharacter::OnExecutePressed()
{
	if (bIsDowned || bIsExecuting) return;
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->TryActivateAbilityByTag(ActionGameplayTags::Ability_Execute);
	}
}

void AActionGame_prototypeCharacter::OnExecuteReleased()
{
	PerformExecuteOrReviveRelease();
}

void AActionGame_prototypeCharacter::CancelActiveAttack()
{
	bIsAttacking = false;
	bAttackActiveWindow = false;
	GetWorldTimerManager().ClearTimer(AttackActiveTimerHandle);
	GetWorldTimerManager().ClearTimer(AttackRecoveryTimerHandle);
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAbilitiesByTag(ActionGameplayTags::Ability_Attack);
	}
}

// ============================================================================
// Cursor Rotation Assist
// ============================================================================

FVector AActionGame_prototypeCharacter::GetAimDirection() const
{
	if (bDemoAutoPlayEnabled)
	{
		if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(UGameplayStatics::GetActorOfClass(GetWorld(), AActionBossCharacter::StaticClass())))
		{
			FVector ToBoss = Boss->GetActorLocation() - GetActorLocation();
			ToBoss.Z = 0.f;
			if (!ToBoss.IsNearlyZero())
			{
				return ToBoss.GetSafeNormal();
			}
		}
	}

	if (const AActionGame_prototypePlayerController* PC = Cast<AActionGame_prototypePlayerController>(GetController()))
	{
		FVector CursorLoc;
		if (PC->GetMouseWorldLocation(CursorLoc))
		{
			FVector Dir = CursorLoc - GetActorLocation();
			Dir.Z = 0.f;
			if (!Dir.IsNearlyZero())
			{
				return Dir.GetSafeNormal();
			}
		}
	}
	return GetActorForwardVector();
}

void AActionGame_prototypeCharacter::SnapToCursorOrTarget()
{
	const FVector AimDir = GetAimDirection();
	if (!AimDir.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, AimDir.Rotation().Yaw, 0.f));
	}
}

// ============================================================================
// Core Ability Implementations (Local Predicted + Server Authority)
// ============================================================================

void AActionGame_prototypeCharacter::PerformBasicAttack()
{
	if (bIsDowned || bIsExecuting || bAttackActiveWindow)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastAttackTime > 1.15f)
	{
		ComboStep = 0;
	}
	ComboStep = (ComboStep % 3) + 1;
	LastAttackTime = Now;

	SnapToCursorOrTarget();
	const FVector AimDir = GetAimDirection();

	bIsAttacking = true;
	bAttackActiveWindow = true;

	// Short active window (0.16s), then recovery window (0.24s) where next combo can chain
	GetWorldTimerManager().SetTimer(AttackActiveTimerHandle, [this]()
	{
		bAttackActiveWindow = false;
	}, 0.16f, false);

	GetWorldTimerManager().SetTimer(AttackRecoveryTimerHandle, [this]()
	{
		bIsAttacking = false;
	}, 0.40f, false);

	// Play 3D combo montage if assigned
	if (AttackComboMontages.Num() > 0 && GetMesh() && GetMesh()->GetAnimInstance())
	{
		if (UAnimMontage* Montage = AttackComboMontages[(ComboStep - 1) % AttackComboMontages.Num()])
		{
			GetMesh()->GetAnimInstance()->Montage_Play(Montage, 1.35f);
		}
	}

	// Forward step feel on swing
	LaunchCharacter(AimDir * 220.f, false, false);

	if (SwingSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SwingSound, GetActorLocation(), 0.8f, FMath::FRandRange(0.95f, 1.05f));
	}

	if (IsLocallyControlled())
	{
		Server_PerformAttack(AimDir, ComboStep);
	}
}

void AActionGame_prototypeCharacter::Server_PerformAttack_Implementation(FVector AimDir, int32 InComboStep)
{
	if (bIsDowned || bIsExecuting) return;

	if (!AimDir.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, AimDir.Rotation().Yaw, 0.f));
	}

	Multicast_PlayCombatFX(GetActorLocation(), AimDir, 0);

	// Sweep nearby bosses/enemies in front cone
	const float Range = 240.f;
	const float HealthDmg = (InComboStep == 3) ? 32.f : 20.f;
	const float PostureDmg = (InComboStep == 3) ? 16.f : 10.f;

	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);
	for (AActor* Actor : Bosses)
	{
		AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Actor);
		if (!Boss || Boss->IsDead()) continue;

		FVector ToBoss = Boss->GetActorLocation() - GetActorLocation();
		ToBoss.Z = 0.f;
		if (ToBoss.Size() <= Range && FVector::DotProduct(AimDir, ToBoss.GetSafeNormal()) >= 0.25f)
		{
			Boss->Server_ApplyCombatHit(this, HealthDmg, PostureDmg, false);
			if (AttributeSet)
			{
				AttributeSet->SetSoul(FMath::Clamp(AttributeSet->GetSoul() + 8.f, 0.f, AttributeSet->GetMaxSoul()));
			}
			Multicast_TriggerLocalHitstop(0.03f, 0.05f);
		}
	}
}

void AActionGame_prototypeCharacter::PerformDeflectStart()
{
	if (bIsDowned || bIsExecuting) return;

	SnapToCursorOrTarget();

	// Local prediction for instant responsiveness
	bIsGuarding = true;
	bIsDeflecting = true;

	const float DeflectWindow = bIsResonanceActive ? 0.32f : 0.20f;
	GetWorldTimerManager().SetTimer(DeflectWindowTimerHandle, [this]()
	{
		bIsDeflecting = false;
	}, DeflectWindow, false);

	if (IsLocallyControlled())
	{
		Server_SetDeflectState(true);
	}
}

void AActionGame_prototypeCharacter::PerformDeflectRelease()
{
	bIsGuarding = false;
	bIsDeflecting = false;
	GetWorldTimerManager().ClearTimer(DeflectWindowTimerHandle);

	if (IsLocallyControlled())
	{
		Server_SetDeflectState(false);
	}
}

void AActionGame_prototypeCharacter::Server_SetDeflectState_Implementation(bool bStartGuard)
{
	if (bStartGuard && !bIsDowned && !bIsExecuting)
	{
		bIsGuarding = true;
		bIsDeflecting = true;
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->AddLooseGameplayTag(ActionGameplayTags::State_Guarding);
			AbilitySystemComponent->AddLooseGameplayTag(ActionGameplayTags::State_Deflecting);
		}

		const float DeflectWindow = bIsResonanceActive ? 0.32f : 0.20f;
		GetWorldTimerManager().SetTimer(DeflectWindowTimerHandle, [this]()
		{
			bIsDeflecting = false;
			if (AbilitySystemComponent)
			{
				AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_Deflecting);
			}
		}, DeflectWindow, false);
	}
	else
	{
		bIsGuarding = false;
		bIsDeflecting = false;
		GetWorldTimerManager().ClearTimer(DeflectWindowTimerHandle);
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_Guarding);
			AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_Deflecting);
		}
	}
}

void AActionGame_prototypeCharacter::PerformQuickStep()
{
	if (bIsDowned || bIsExecuting || GetCooldownRemaining("QuickStep") > 0.f)
	{
		return;
	}

	QuickStepReadyTime = GetWorld()->GetTimeSeconds() + 0.30f; // 0.3s CD per GAME_SPEC

	FVector StepDir = LastMoveInputDir;
	if (StepDir.IsNearlyZero())
	{
		StepDir = GetAimDirection();
	}
	StepDir.Z = 0.f;
	StepDir.Normalize();

	SetActorRotation(FRotator(0.f, StepDir.Rotation().Yaw, 0.f));
	LaunchCharacter(StepDir * 1250.f + FVector(0.f, 0.f, 40.f), true, false);

	// Local predicted invulnerability feel
	bIsInvulnerable = true;
	GetWorldTimerManager().SetTimer(InvulnTimerHandle, [this]() { bIsInvulnerable = false; }, 0.20f, false);

	if (IsLocallyControlled())
	{
		Server_PerformQuickStep(StepDir);
	}
}

void AActionGame_prototypeCharacter::Server_PerformQuickStep_Implementation(FVector StepDir)
{
	if (bIsDowned || bIsExecuting) return;

	if (!StepDir.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, StepDir.Rotation().Yaw, 0.f));
		LaunchCharacter(StepDir * 1250.f + FVector(0.f, 0.f, 40.f), true, false);
	}

	bIsInvulnerable = true;
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->AddLooseGameplayTag(ActionGameplayTags::State_Invulnerable);
	}
	Multicast_PlayCombatFX(GetActorLocation(), StepDir, 3);

	GetWorldTimerManager().SetTimer(InvulnTimerHandle, [this]()
	{
		bIsInvulnerable = false;
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_Invulnerable);
		}
	}, 0.20f, false);
}

void AActionGame_prototypeCharacter::PerformShadowRush()
{
	if (bIsDowned || bIsExecuting || GetCooldownRemaining("ShadowRush") > 0.f)
	{
		return;
	}
	if (GetSoul() < 15.f)
	{
		ShowFeedback(TEXT("NOT ENOUGH SOUL (NEED 15)"), FLinearColor(0.5f, 0.7f, 1.f), 0.9f);
		return;
	}

	ShadowRushReadyTime = GetWorld()->GetTimeSeconds() + 4.0f; // 4s CD
	SnapToCursorOrTarget();
	const FVector AimDir = GetAimDirection();
	LaunchCharacter(AimDir * 1500.f + FVector(0.f, 0.f, 40.f), true, false);

	if (IsLocallyControlled())
	{
		Server_PerformShadowRush(AimDir);
	}
}

void AActionGame_prototypeCharacter::Server_PerformShadowRush_Implementation(FVector AimDir)
{
	if (!AttributeSet || AttributeSet->GetSoul() < 15.f || bIsDowned || bIsExecuting) return;

	AttributeSet->SetSoul(AttributeSet->GetSoul() - 15.f);
	const bool bEmpowered = bPostDeflectEmpowered;
	bPostDeflectEmpowered = false;

	if (!AimDir.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, AimDir.Rotation().Yaw, 0.f));
		LaunchCharacter(AimDir * 1500.f + FVector(0.f, 0.f, 40.f), true, false);
	}

	Multicast_PlayCombatFX(GetActorLocation(), AimDir, 4);

	const float Mult = bEmpowered ? 1.6f : 1.0f;
	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);
	for (AActor* Actor : Bosses)
	{
		AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Actor);
		if (!Boss || Boss->IsDead()) continue;

		FVector ToBoss = Boss->GetActorLocation() - GetActorLocation();
		ToBoss.Z = 0.f;
		if (ToBoss.Size() <= 460.f && FVector::DotProduct(AimDir, ToBoss.GetSafeNormal()) >= 0.35f)
		{
			Boss->Server_ApplyCombatHit(this, 45.f * Mult, 26.f * Mult, bEmpowered);
			Multicast_TriggerLocalHitstop(bEmpowered ? 0.06f : 0.04f, 0.05f);
			Client_ShowFeedback(bEmpowered ? TEXT("EMPOWERED SHADOW RUSH! (1.6x)") : TEXT("SHADOW RUSH!"), FLinearColor(0.3f, 0.9f, 1.f));
		}
	}
}

void AActionGame_prototypeCharacter::PerformAbyssalHook()
{
	if (bIsDowned || bIsExecuting || GetCooldownRemaining("AbyssalHook") > 0.f)
	{
		return;
	}
	if (GetSoul() < 20.f)
	{
		ShowFeedback(TEXT("NOT ENOUGH SOUL (NEED 20)"), FLinearColor(0.5f, 0.7f, 1.f), 0.9f);
		return;
	}

	AbyssalHookReadyTime = GetWorld()->GetTimeSeconds() + 8.0f; // 8s CD
	SnapToCursorOrTarget();

	if (IsLocallyControlled())
	{
		Server_PerformAbyssalHook(GetAimDirection());
	}
}

void AActionGame_prototypeCharacter::Server_PerformAbyssalHook_Implementation(FVector AimDir)
{
	if (!AttributeSet || AttributeSet->GetSoul() < 20.f || bIsDowned || bIsExecuting) return;

	AActionBossCharacter* BestTarget = nullptr;
	float BestDist = 1100.f;

	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);
	for (AActor* Actor : Bosses)
	{
		AActionBossCharacter* Target = Cast<AActionBossCharacter>(Actor);
		if (!Target || Target->IsDead()) continue;

		const float Dist = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			BestTarget = Target;
		}
	}

	if (!BestTarget)
	{
		Client_ShowFeedback(TEXT("NO TARGET IN HOOK RANGE"), FLinearColor(0.8f, 0.8f, 0.8f));
		return;
	}

	AttributeSet->SetSoul(AttributeSet->GetSoul() - 20.f);
	FVector DirToTarget = (BestTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	DirToTarget.Z = 0.f;

	Multicast_PlayCombatFX(GetActorLocation(), BestTarget->GetActorLocation(), 5);

	if (BestTarget->bIsBoss)
	{
		// Boss/Large enemy: zip player rapidly toward boss
		LaunchCharacter(DirToTarget * 1750.f + FVector(0.f, 0.f, 120.f), true, false);
		BestTarget->Server_ApplyCombatHit(this, 12.f, 12.f, false);
		Client_ShowFeedback(TEXT("ABYSSAL HOOK: ZIP TO BOSS!"), FLinearColor(0.75f, 0.35f, 1.f));
	}
	else
	{
		// Small enemy: pull enemy toward player
		BestTarget->LaunchCharacter(-DirToTarget * 1200.f + FVector(0.f, 0.f, 120.f), true, false);
		BestTarget->Server_ApplyCombatHit(this, 15.f, 15.f, false);
		Client_ShowFeedback(TEXT("ABYSSAL HOOK: ENEMY PULLED!"), FLinearColor(0.75f, 0.35f, 1.f));
	}
}

void AActionGame_prototypeCharacter::PerformResonance()
{
	if (bIsDowned || bIsExecuting || GetCooldownRemaining("Resonance") > 0.f)
	{
		return;
	}
	if (GetSoul() < 100.f)
	{
		ShowFeedback(TEXT("REQUIRES 100% SOUL!"), FLinearColor(1.f, 0.8f, 0.3f), 1.0f);
		return;
	}

	ResonanceReadyTime = GetWorld()->GetTimeSeconds() + 40.0f; // 40s CD

	if (IsLocallyControlled())
	{
		Server_PerformResonance();
	}
}

void AActionGame_prototypeCharacter::Server_PerformResonance_Implementation()
{
	if (!AttributeSet || AttributeSet->GetSoul() < 100.f || bIsDowned || bIsExecuting) return;

	AttributeSet->SetSoul(0.f);
	Multicast_PlayCombatFX(GetActorLocation(), FVector::UpVector, 6);

	// 10s Party-wide Deflect Window Buff
	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	for (AActor* Actor : Players)
	{
		if (AActionGame_prototypeCharacter* Ally = Cast<AActionGame_prototypeCharacter>(Actor))
		{
			Ally->Server_ApplyResonanceBuff(10.0f);
		}
	}

	// Pause Enemy Posture Recovery for 10s
	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);
	for (AActor* Actor : Bosses)
	{
		if (AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Actor))
		{
			Boss->Server_SetPostureRecoveryPaused(10.0f);
		}
	}
}

void AActionGame_prototypeCharacter::Server_ApplyResonanceBuff(float Duration)
{
	if (!HasAuthority()) return;
	bIsResonanceActive = true;
	Client_ShowFeedback(TEXT("COVENANT RESONANCE! (10s DEFLECT BUFF + BOSS POSTURE LOCK)"), FLinearColor(1.f, 0.85f, 0.2f));
	GetWorldTimerManager().SetTimer(ResonanceTimerHandle, [this]()
	{
		bIsResonanceActive = false;
	}, Duration, false);
}

void AActionGame_prototypeCharacter::PerformExecuteOrReviveStart()
{
	if (bIsDowned || bIsExecuting) return;
	bHoldingExecuteKey = true;

	if (IsLocallyControlled())
	{
		Server_TryExecute();
		Server_SetReviving(true);
	}
}

void AActionGame_prototypeCharacter::PerformExecuteOrReviveRelease()
{
	bHoldingExecuteKey = false;
	if (IsLocallyControlled())
	{
		Server_SetReviving(false);
	}
}

void AActionGame_prototypeCharacter::Server_TryExecute_Implementation()
{
	if (bIsDowned || bIsExecuting) return;

	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);
	for (AActor* Actor : Bosses)
	{
		AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Actor);
		if (!Boss || !Boss->IsPostureBroken()) continue;

		if (FVector::Dist(GetActorLocation(), Boss->GetActorLocation()) <= 360.f)
		{
			if (Boss->Server_TryLockExecution(this))
			{
				bIsExecuting = true;
				bIsInvulnerable = true;
				if (AbilitySystemComponent)
				{
					AbilitySystemComponent->AddLooseGameplayTag(ActionGameplayTags::State_Executing);
				}

				// Snap player cleanly in front of Boss
				FVector DirToBoss = (Boss->GetActorLocation() - GetActorLocation());
				DirToBoss.Z = 0.f;
				if (!DirToBoss.IsNearlyZero())
				{
					SetActorRotation(FRotator(0.f, DirToBoss.Rotation().Yaw, 0.f));
				}

				Multicast_PlayCombatFX(Boss->GetActorLocation(), DirToBoss.GetSafeNormal(), 7);
				Multicast_TriggerLocalHitstop(0.06f, 0.05f);
				Client_ShowFeedback(TEXT("EXECUTION! (1-PLAYER SERVER LOCK) -250 HP"), FLinearColor(1.f, 0.78f, 0.1f));
				return;
			}
		}
	}
}

void AActionGame_prototypeCharacter::Server_OnExecutionFinished()
{
	if (!HasAuthority()) return;
	bIsExecuting = false;
	bIsInvulnerable = false;
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_Executing);
	}
}

void AActionGame_prototypeCharacter::Server_SetReviving_Implementation(bool bStartReviving)
{
	bHoldingExecuteKey = bStartReviving;
	if (!bHoldingExecuteKey)
	{
		ReviveProgress = 0.f;
	}
}

void AActionGame_prototypeCharacter::UpdateAllyRevive(float DeltaTime)
{
	if (!HasAuthority() || bIsDowned || bIsExecuting || !bHoldingExecuteKey)
	{
		ReviveProgress = 0.f;
		return;
	}

	AActionGame_prototypeCharacter* DownedAlly = nullptr;
	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	for (AActor* Actor : Players)
	{
		AActionGame_prototypeCharacter* Ally = Cast<AActionGame_prototypeCharacter>(Actor);
		if (Ally && Ally != this && Ally->IsDowned() && FVector::Dist(GetActorLocation(), Ally->GetActorLocation()) <= 260.f)
		{
			DownedAlly = Ally;
			break;
		}
	}

	if (!DownedAlly)
	{
		ReviveProgress = 0.f;
		return;
	}

	// 2.0s interaction to revive ally per GAME_SPEC.md
	ReviveProgress = FMath::Clamp(ReviveProgress + DeltaTime / 2.0f, 0.f, 1.f);
	if (ReviveProgress >= 1.0f)
	{
		ReviveProgress = 0.f;
		DownedAlly->bIsDowned = false;
		if (DownedAlly->AttributeSet)
		{
			DownedAlly->AttributeSet->SetHealth(DownedAlly->AttributeSet->GetMaxHealth() * 0.5f);
			DownedAlly->AttributeSet->SetPosture(0.f);
		}
		if (DownedAlly->AbilitySystemComponent)
		{
			DownedAlly->AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_Downed);
		}
		DownedAlly->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		DownedAlly->Client_ShowFeedback(TEXT("REVIVED BY ALLY!"), FLinearColor(0.3f, 1.f, 0.5f));
		Client_ShowFeedback(TEXT("ALLY REVIVED!"), FLinearColor(0.3f, 1.f, 0.5f));
	}
}

// ============================================================================
// Incoming Attack Resolution (Server Authority: Invuln -> Deflect -> Guard -> Hit)
// ============================================================================

bool AActionGame_prototypeCharacter::Server_ReceiveEnemyAttack(AActor* Attacker, float HealthDamage, float PostureDamage, bool bUnblockable)
{
	if (!HasAuthority() || bIsDowned || !AttributeSet)
	{
		return false;
	}

	const FVector HitDir = Attacker ? (GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();

	// 1. QuickStep Invulnerable Frames (evades even Red Unblockable Thrust!)
	if (bIsInvulnerable)
	{
		Client_ShowFeedback(TEXT("SHADOW STEP DODGED! (INVULNERABLE)"), FLinearColor(0.4f, 0.95f, 1.f));
		return false;
	}

	LastDamageTime = GetWorld()->GetTimeSeconds();

	// 2. Perfect Deflect (only on deflectable attacks)
	if (!bUnblockable && bIsDeflecting)
	{
		AttributeSet->SetSoul(FMath::Clamp(AttributeSet->GetSoul() + 20.f, 0.f, AttributeSet->GetMaxSoul()));
		AttributeSet->SetPosture(FMath::Clamp(AttributeSet->GetPosture() + PostureDamage * 0.25f, 0.f, AttributeSet->GetMaxPosture() - 1.f));

		// Empower Q ShadowRush for 2.5s
		bPostDeflectEmpowered = true;
		GetWorldTimerManager().SetTimer(EmpoweredTimerHandle, [this]() { bPostDeflectEmpowered = false; }, 2.5f, false);

		// Short crisp knockback + 0.06s local hitstop + gold spark + layered metal clang + directional shake
		LaunchCharacter(HitDir * 240.f, false, false);
		Multicast_TriggerLocalHitstop(0.06f, 0.05f);
		Multicast_PlayCombatFX(GetActorLocation() + FVector(0.f, 0.f, 35.f), HitDir, 1);
		Client_ShowFeedback(TEXT("PERFECT DEFLECT! (+20 SOUL / Q EMPOWERED)"), FLinearColor(1.f, 0.85f, 0.15f));
		return true;
	}

	// 3. Normal Guard (blocks HP, increases Posture)
	if (!bUnblockable && bIsGuarding)
	{
		const float NewPosture = FMath::Clamp(AttributeSet->GetPosture() + PostureDamage, 0.f, AttributeSet->GetMaxPosture());
		AttributeSet->SetPosture(NewPosture);
		LaunchCharacter(HitDir * 320.f, false, false);
		Multicast_PlayCombatFX(GetActorLocation() + FVector(0.f, 0.f, 35.f), HitDir, 2);
		Client_ShowFeedback(TEXT("GUARD (POSTURE UP)"), FLinearColor(0.85f, 0.85f, 0.9f));
		return false;
	}

	// 4. Direct Hit
	const float NewHealth = FMath::Clamp(AttributeSet->GetHealth() - HealthDamage, 0.f, AttributeSet->GetMaxHealth());
	AttributeSet->SetHealth(NewHealth);
	AttributeSet->SetPosture(FMath::Clamp(AttributeSet->GetPosture() + PostureDamage * 0.8f, 0.f, AttributeSet->GetMaxPosture()));
	LaunchCharacter(HitDir * 420.f, false, false);
	Multicast_PlayCombatFX(GetActorLocation() + FVector(0.f, 0.f, 35.f), HitDir, 8);
	Client_ShowFeedback(bUnblockable ? TEXT("RED THRUST HIT! PRESS [SPACE] TO DODGE!") : TEXT("HIT!"), FLinearColor(1.f, 0.25f, 0.25f));

	if (NewHealth <= 0.f)
	{
		bIsDowned = true;
		bIsGuarding = false;
		bIsDeflecting = false;
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->AddLooseGameplayTag(ActionGameplayTags::State_Downed);
		}
		GetCharacterMovement()->DisableMovement();
		Client_ShowFeedback(TEXT("DOWNED! (ALLY [F] 2s REVIVE / SOLO AUTO-RECOVER 4s)"), FLinearColor(1.f, 0.15f, 0.15f));

		// Solo prototype convenience: if only 1 player is in session, auto-revive after 4s so solo testing never soft-locks
		TArray<AActor*> Players;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
		if (Players.Num() <= 1)
		{
			FTimerHandle SoloReviveHandle;
			GetWorldTimerManager().SetTimer(SoloReviveHandle, [this]()
			{
				if (HasAuthority() && bIsDowned && AttributeSet)
				{
					bIsDowned = false;
					AttributeSet->SetHealth(AttributeSet->GetMaxHealth());
					AttributeSet->SetPosture(0.f);
					if (AbilitySystemComponent)
					{
						AbilitySystemComponent->RemoveLooseGameplayTag(ActionGameplayTags::State_Downed);
					}
					GetCharacterMovement()->SetMovementMode(MOVE_Walking);
					Client_ShowFeedback(TEXT("SOLO PROTOTYPE AUTO-REVIVE!"), FLinearColor(0.4f, 1.f, 0.5f));
				}
			}, 4.0f, false);
		}
	}

	return false;
}

// ============================================================================
// FX, Local Hitstop, Sound Layering & Directional Camera Shake
// ============================================================================

void AActionGame_prototypeCharacter::Multicast_TriggerLocalHitstop_Implementation(float Duration, float TimeDilation)
{
	CustomTimeDilation = TimeDilation;
	GetWorldTimerManager().SetTimer(HitstopTimerHandle, [this]()
	{
		CustomTimeDilation = 1.0f;
	}, Duration, false);
}

void AActionGame_prototypeCharacter::PlayLayeredDeflectSound(FVector Location)
{
	// Sound Layering + Pitch Randomization (0.95 ~ 1.05) per SOUND_AND_GAMEFEEL.md
	const float Pitch = FMath::FRandRange(0.95f, 1.05f);
	if (DeflectMetalHighSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeflectMetalHighSound, Location, 1.0f, Pitch);
	}
	if (DeflectImpactLowSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeflectImpactLowSound, Location, 0.9f, Pitch * 0.96f);
	}
}

void AActionGame_prototypeCharacter::TriggerDirectionalCameraShake(FVector HitDirection, float Intensity)
{
	if (!IsLocallyControlled()) return;
	CameraShakeDir = HitDirection.IsNearlyZero() ? GetActorForwardVector() : HitDirection.GetSafeNormal2D();
	CameraShakeDuration = 0.12f; // 0.10 ~ 0.15s per SOUND_AND_GAMEFEEL.md
	CameraShakeTimeRemaining = CameraShakeDuration;
	CameraShakeIntensity = Intensity;
}

void AActionGame_prototypeCharacter::UpdateCameraShake(float DeltaTime)
{
	if (!FollowCamera) return;

	if (CameraShakeTimeRemaining > 0.f)
	{
		CameraShakeTimeRemaining = FMath::Max(0.f, CameraShakeTimeRemaining - DeltaTime);
		const float Alpha = CameraShakeTimeRemaining / FMath::Max(0.01f, CameraShakeDuration);
		const float Wave = FMath::Sin(Alpha * PI * 3.f) * Alpha * CameraShakeIntensity;
		CameraShakeOffset = CameraShakeDir * Wave;
		FollowCamera->SetRelativeLocation(CameraShakeOffset);
	}
	else if (!CameraShakeOffset.IsNearlyZero())
	{
		CameraShakeOffset = FVector::ZeroVector;
		FollowCamera->SetRelativeLocation(FVector::ZeroVector);
	}
}

void AActionGame_prototypeCharacter::UpdateSwordVisualPose(float DeltaTime)
{
	if (!SwordPivot) return;

	if (bIsAttacking)
	{
		TargetSwordRot = (ComboStep % 2 == 1) ? FRotator(0.f, -105.f, 0.f) : FRotator(0.f, 105.f, 0.f);
	}
	else if (bIsDeflecting || bIsGuarding)
	{
		TargetSwordRot = FRotator(45.f, -35.f, 25.f);
	}
	else
	{
		TargetSwordRot = FRotator(15.f, 35.f, 0.f);
	}

	const float InterpSpeed = (bIsDeflecting || bIsAttacking) ? 35.f : 14.f;
	SwordPivot->SetRelativeRotation(FMath::RInterpTo(SwordPivot->GetRelativeRotation(), TargetSwordRot, DeltaTime, InterpSpeed));

	// Dynamic run stride bob & attack/dash lean on sculpted Hooded Executioner
	if (ExecutionerBodyMesh)
	{
		const float SpeedRatio = FMath::Clamp(GetVelocity().Size2D() / 520.f, 0.f, 1.f);
		const float RunBob = FMath::Sin(GetWorld()->GetTimeSeconds() * 14.f) * 5.5f * SpeedRatio;
		float TargetLean = SpeedRatio * 10.f;
		if (bIsAttacking) TargetLean = 18.f;
		else if (bIsDeflecting || bIsGuarding) TargetLean = -8.f;

		const FRotator CurR = ExecutionerBodyMesh->GetRelativeRotation();
		ExecutionerBodyMesh->SetRelativeRotation(FMath::RInterpTo(CurR, FRotator(0.f, -90.f, TargetLean), DeltaTime, 14.f));
		ExecutionerBodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -2.f + RunBob));
	}
}

void AActionGame_prototypeCharacter::Multicast_PlayCombatFX_Implementation(FVector Location, FVector Direction, int32 FxType)
{
	const FRotator DirRot = Direction.Rotation();
	switch (FxType)
	{
	case 0: // Normal Slash (Silver-white blade arc + light sparks)
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location + FVector(0.f, 0.f, 20.f), DirRot, EActionVFXKind::SlashArc, FLinearColor(0.85f, 0.92f, 1.f), 0.16f, 0.95f, false);
		break;
	case 1: // Perfect Deflect (Brilliant Gold-Orange clash burst + Niagara sparks + layered sound + directional shake)
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location, DirRot, EActionVFXKind::DeflectClash, FLinearColor(1.f, 0.68f, 0.08f), 0.28f, 1.25f, true);
		FlashCombatLight(FLinearColor(1.f, 0.78f, 0.12f), 55000.f);
		PlayLayeredDeflectSound(Location);
		TriggerDirectionalCameraShake(Direction, 22.f);
		break;
	case 2: // Normal Guard (Cool steel sparks)
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location, DirRot, EActionVFXKind::DeflectClash, FLinearColor(0.65f, 0.82f, 1.f), 0.18f, 0.7f, true);
		TriggerDirectionalCameraShake(Direction, 10.f);
		break;
	case 3: // QuickStep shadow cyan ring
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location, DirRot, EActionVFXKind::GroundRing, FLinearColor(0.15f, 0.85f, 1.f), 0.24f, 0.65f, false);
		FlashCombatLight(FLinearColor(0.15f, 0.8f, 1.f), 24000.f);
		break;
	case 4: // ShadowRush cyan-gold lunge slash + Niagara sparks
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location + FVector(0.f, 0.f, 20.f), DirRot, EActionVFXKind::SlashArc, FLinearColor(0.15f, 0.92f, 1.f), 0.26f, 1.45f, true);
		FlashCombatLight(FLinearColor(0.1f, 0.9f, 1.f), 38000.f);
		TriggerDirectionalCameraShake(Direction, 14.f);
		break;
	case 5: // AbyssalHook purple chain beam (Direction holds TargetLocation here)
	{
		const FVector Delta = Direction - Location;
		const float DistScale = FMath::Clamp(Delta.Size() / 100.f, 1.f, 12.f);
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location + FVector(0.f, 0.f, 30.f), Delta.Rotation(), EActionVFXKind::HookBeam, FLinearColor(0.72f, 0.22f, 1.f), 0.30f, DistScale, true);
		FlashCombatLight(FLinearColor(0.75f, 0.25f, 1.f), 35000.f);
		break;
	}
	case 6: // Resonance golden shockwave ring
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location + FVector(0.f, 0.f, 10.f), FRotator::ZeroRotator, EActionVFXKind::GroundRing, FLinearColor(1.f, 0.82f, 0.15f), 0.70f, 1.8f, true);
		FlashCombatLight(FLinearColor(1.f, 0.88f, 0.2f), 60000.f);
		break;
	case 7: // Execute golden deathblow burst + Niagara sparks
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location + FVector(0.f, 0.f, 30.f), DirRot, EActionVFXKind::DeflectClash, FLinearColor(1.f, 0.65f, 0.05f), 0.55f, 1.9f, true);
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location + FVector(0.f, 0.f, 10.f), FRotator::ZeroRotator, EActionVFXKind::GroundRing, FLinearColor(1.f, 0.8f, 0.1f), 0.55f, 1.6f, false);
		FlashCombatLight(FLinearColor(1.f, 0.72f, 0.05f), 68000.f);
		PlayLayeredDeflectSound(Location);
		TriggerDirectionalCameraShake(Direction, 32.f);
		break;
	case 8: // Player hit crimson burst
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location, DirRot, EActionVFXKind::DeflectClash, FLinearColor(1.f, 0.12f, 0.12f), 0.22f, 0.85f, true);
		FlashCombatLight(FLinearColor(1.f, 0.1f, 0.1f), 30000.f);
		TriggerDirectionalCameraShake(Direction, 24.f);
		break;
	default:
		break;
	}
}

void AActionGame_prototypeCharacter::ShowFeedback(const FString& Text, const FLinearColor& Color, float Duration)
{
	LastFeedbackText = Text;
	LastFeedbackColor = Color;
	FeedbackExpireTime = GetWorld()->GetTimeSeconds() + Duration;
}

void AActionGame_prototypeCharacter::Client_ShowFeedback_Implementation(const FString& Text, FLinearColor Color)
{
	ShowFeedback(Text, Color, 1.35f);
}

void AActionGame_prototypeCharacter::FlashCombatLight(const FLinearColor& Color, float Intensity)
{
	if (CombatFlashLight)
	{
		CombatFlashLight->SetLightColor(Color);
		CombatFlashLight->SetIntensity(Intensity);
	}
}

void AActionGame_prototypeCharacter::UpdateDemoAutoPlay(float DeltaTime)
{
	if (bIsDowned || bIsExecuting)
	{
		return;
	}

	DemoActionCooldown = FMath::Max(0.f, DemoActionCooldown - DeltaTime);

	// Timed 2nd deflect for Fast Double Slash ("탕-탕!" rhythm)
	if (DemoSecondDeflectTimer > 0.f)
	{
		DemoSecondDeflectTimer -= DeltaTime;
		if (DemoSecondDeflectTimer <= 0.f)
		{
			OnDeflectReleased();
			OnDeflectPressed();
			FTimerHandle RelHandle;
			GetWorldTimerManager().SetTimer(RelHandle, this, &AActionGame_prototypeCharacter::OnDeflectReleased, 0.22f, false);
		}
	}

	AActionBossCharacter* Boss = Cast<AActionBossCharacter>(UGameplayStatics::GetActorOfClass(GetWorld(), AActionBossCharacter::StaticClass()));
	if (!Boss || Boss->IsDead())
	{
		return;
	}

	FVector ToBoss = Boss->GetActorLocation() - GetActorLocation();
	ToBoss.Z = 0.f;
	const float Dist = ToBoss.Size();
	const FVector DirToBoss = ToBoss.GetSafeNormal();
	const FVector SideDir(-DirToBoss.Y * DemoStrafeSign, DirToBoss.X * DemoStrafeSign, 0.f);

	// 1. Boss Posture Broken -> Dash in & Execute [F]!
	if (Boss->IsPostureBroken())
	{
		if (Dist > 260.f)
		{
			AddMovementInput(DirToBoss, 1.0f);
		}
		else if (DemoActionCooldown <= 0.f)
		{
			OnExecutePressed();
			DemoActionCooldown = 1.0f;
		}
		return;
	}

	// 2. Boss WindUp -> Time Perfect Deflect [RMB] or QuickStep [Space] vs Red Thrust!
	if (Boss->CurrentPhase == EBossActionPhase::WindUp)
	{
		DemoBossWindUpElapsed += DeltaTime;
		if (!bDemoHandledCurrentPattern)
		{
			if (Boss->CurrentPattern == EBossAttackPattern::RedThrust && DemoBossWindUpElapsed >= 0.62f)
			{
				bDemoHandledCurrentPattern = true;
				DemoStrafeSign = -DemoStrafeSign;
				LastMoveInputDir = SideDir;
				OnQuickStepPressed();
				DemoActionCooldown = 0.45f;
			}
			else if (Boss->CurrentPattern == EBossAttackPattern::SlowOverhead && DemoBossWindUpElapsed >= 0.62f)
			{
				bDemoHandledCurrentPattern = true;
				OnDeflectPressed();
				FTimerHandle RelHandle;
				GetWorldTimerManager().SetTimer(RelHandle, this, &AActionGame_prototypeCharacter::OnDeflectReleased, 0.24f, false);
				DemoActionCooldown = 0.35f;
			}
			else if (Boss->CurrentPattern == EBossAttackPattern::FastDoubleSlash && DemoBossWindUpElapsed >= 0.38f)
			{
				bDemoHandledCurrentPattern = true;
				OnDeflectPressed();
				DemoSecondDeflectTimer = 0.36f; // Schedule 2nd deflect in "탕-탕!" rhythm
				DemoActionCooldown = 0.70f;
			}
		}
		return;
	}
	else
	{
		DemoBossWindUpElapsed = 0.f;
		bDemoHandledCurrentPattern = false;
	}

	// 3. Covenant Resonance [R] whenever Soul hits 100%
	if (GetSoul() >= 100.f && GetCooldownRemaining("Resonance") <= 0.f && DemoActionCooldown <= 0.f)
	{
		OnResonancePressed();
		DemoActionCooldown = 0.5f;
		return;
	}

	// 4. Empowered Shadow Rush [Q] right after Perfect Deflect!
	if (bPostDeflectEmpowered && GetSoul() >= 15.f && GetCooldownRemaining("ShadowRush") <= 0.f && Dist <= 420.f && DemoActionCooldown <= 0.f)
	{
		OnShadowRushPressed();
		DemoActionCooldown = 0.55f;
		return;
	}

	// 5. Abyssal Hook [E] when at medium-long range
	if (Dist > 420.f && Dist < 950.f && GetSoul() >= 20.f && GetCooldownRemaining("AbyssalHook") <= 0.f && DemoActionCooldown <= 0.f)
	{
		OnAbyssalHookPressed();
		DemoActionCooldown = 0.6f;
		return;
	}

	// 6. Close in and weave 3-hit LMB combos + isometric strafing
	if (Dist > 215.f)
	{
		AddMovementInput(DirToBoss, 1.0f);
		AddMovementInput(SideDir, 0.25f);
	}
	else
	{
		AddMovementInput(SideDir, 0.45f);
		if (DemoActionCooldown <= 0.f)
		{
			OnAttackPressed();
			DemoActionCooldown = 0.34f;
		}
	}
}
