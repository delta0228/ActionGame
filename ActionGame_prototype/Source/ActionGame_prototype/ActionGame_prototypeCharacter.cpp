#include "ActionGame_prototypeCharacter.h"
#include "ActionGame_prototypePlayerController.h"
#include "ActionGame_prototype.h"
#include "Action/ActionAbilitySystemComponent.h"
#include "Action/ActionAttributeSet.h"
#include "Action/ActionGameplayTags.h"
#include "Action/ActionGameplayAbilities.h"
#include "Action/ActionBossCharacter.h"
#include "Action/ActionEnemyCharacter.h"
#include "Action/ActionVFXActor.h"
#include "Action/ActionCombatWidget.h"
#include "Action/ActionHD2DSpriteComponent.h"
#include "Action/ActionPhysicalHitComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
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

	// AAA Paragon Kwang Rosewood (Executioner) SkeletalMesh + AnimBP + 4-Hit Sword Montages + AAA Particle VFX
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> KwangMeshFinder(TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Meshes/KwangRosewood.KwangRosewood"));
	if (KwangMeshFinder.Succeeded())
	{
		KwangSkeletalMesh = KwangMeshFinder.Object;
	}
	static ConstructorHelpers::FClassFinder<UAnimInstance> KwangAnimFinder(TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/Kwang_AnimBlueprint"));
	if (KwangAnimFinder.Succeeded())
	{
		KwangAnimBPClass = KwangAnimFinder.Class;
	}

	// Real AAA 3-Hit Combo Montages + ShadowRush/Execute Heavy Montage
	const TArray<const TCHAR*> KwangComboPaths = {
		TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/PrimaryAttack_A_Slow_Montage.PrimaryAttack_A_Slow_Montage"),
		TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/PrimaryAttack_B_Slow_Montage.PrimaryAttack_B_Slow_Montage"),
		TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/PrimaryAttack_C_Slow_Montage.PrimaryAttack_C_Slow_Montage")
	};
	for (const TCHAR* Path : KwangComboPaths)
	{
		ConstructorHelpers::FObjectFinder<UAnimMontage> MFinder(Path);
		if (MFinder.Succeeded()) AttackComboMontages.Add(MFinder.Object);
	}
	static ConstructorHelpers::FObjectFinder<UAnimMontage> HeavyM(TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Animations/PrimaryAttack_D_Slow_Montage.PrimaryAttack_D_Slow_Montage"));
	if (HeavyM.Succeeded()) ShadowRushMontage = HeavyM.Object;

	// Real AAA Paragon Combat VFX (Sparks, Sword Impact, Afterimage Dash, Lightning Rush, Hook Bolts, Ult Resonance, Execute Smash)
	static ConstructorHelpers::FObjectFinder<UParticleSystem> DefSparkFX(TEXT("/Game/ParagonGreystone/FX/Particles/Greystone/Abilities/Primary/FX/P_Greystone_Primary_Sparks.P_Greystone_Primary_Sparks"));
	if (DefSparkFX.Succeeded()) DeflectSparksVFX = DefSparkFX.Object;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> PrimImpFX(TEXT("/Game/ParagonKwang/FX/Particles/Abilities/Primary/FX/P_Kwang_Primary_Impact.P_Kwang_Primary_Impact"));
	if (PrimImpFX.Succeeded()) PrimaryImpactVFX = PrimImpFX.Object;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> StepFX(TEXT("/Game/ParagonKwang/FX/Particles/Abilities/Ultimate/FX/P_KwangAfterImage.P_KwangAfterImage"));
	if (StepFX.Succeeded()) QuickStepAfterimageVFX = StepFX.Object;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> RushFX(TEXT("/Game/ParagonKwang/FX/Particles/Abilities/LightStrike/FX/P_Kwang_LightStrike_Burst.P_Kwang_LightStrike_Burst"));
	if (RushFX.Succeeded()) ShadowRushBurstVFX = RushFX.Object;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> HookFX(TEXT("/Game/ParagonKwang/FX/Particles/Abilities/Sword/FX/P_Kwang_Sword_Bolts.P_Kwang_Sword_Bolts"));
	if (HookFX.Succeeded()) HookLightningVFX = HookFX.Object;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> UltFX(TEXT("/Game/ParagonKwang/FX/Particles/Abilities/Ultimate/FX/P_Kwang_Ult_Lightning.P_Kwang_Ult_Lightning"));
	if (UltFX.Succeeded()) ResonanceUltVFX = UltFX.Object;

	static ConstructorHelpers::FObjectFinder<UParticleSystem> ExecFX(TEXT("/Game/ParagonGreystone/FX/Particles/Greystone/Abilities/LeapAOE/FX/P_Greystone_LeapAOE_GroundSmash.P_Greystone_LeapAOE_GroundSmash"));
	if (ExecFX.Succeeded()) ExecuteSmashVFX = ExecFX.Object;

	// Dynamic combat flash light (Gold deflect / Cyan dash / Purple hook)
	CombatFlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CombatFlashLight"));
	CombatFlashLight->SetupAttachment(RootComponent);
	CombatFlashLight->SetRelativeLocation(FVector(35.f, 0.f, 45.f));
	CombatFlashLight->SetIntensity(0.f);
	CombatFlashLight->SetAttenuationRadius(380.f);

	// Subtle cool silver rim light for crisp Netherworld Covenant character silhouette separation on dark floors
	CharacterRimLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CharacterRimLight"));
	CharacterRimLight->SetupAttachment(RootComponent);
	CharacterRimLight->SetRelativeLocation(FVector(-65.f, -55.f, 130.f));
	CharacterRimLight->SetLightColor(FLinearColor(0.55f, 0.78f, 1.0f));
	CharacterRimLight->SetIntensity(3800.f);
	CharacterRimLight->SetAttenuationRadius(260.f);
	CharacterRimLight->SetCastShadows(false);

	// Optional HD-2D Pixel Sprite Billboard (activated only when launched with -HD2DMode)
	HD2DSprite = CreateDefaultSubobject<UActionHD2DSpriteComponent>(TEXT("HD2DSprite"));
	HD2DSprite->SetupAttachment(RootComponent);

	// M3 Physical Animation upper-body hit & parry recoil
	PhysicalHitComp = CreateDefaultSubobject<UActionPhysicalHitComponent>(TEXT("PhysicalHitComp"));

	// Real layered metallic deflect SFX + Kwang swing effort
	static ConstructorHelpers::FObjectFinder<USoundBase> HighSfx(TEXT("/Game/HighResArt/Audio/SFX_DeflectHigh.SFX_DeflectHigh"));
	if (HighSfx.Succeeded()) DeflectMetalHighSound = HighSfx.Object;
	static ConstructorHelpers::FObjectFinder<USoundBase> LowSfx(TEXT("/Game/HighResArt/Audio/SFX_DeflectLow.SFX_DeflectLow"));
	if (LowSfx.Succeeded()) DeflectImpactLowSound = LowSfx.Object;
	static ConstructorHelpers::FObjectFinder<USoundBase> KwangSwing(TEXT("/Game/ParagonKwang/Characters/Heroes/Kwang/Sounds/SoundCues/Kwang_Effort_Swing.Kwang_Effort_Swing"));
	if (KwangSwing.Succeeded()) SwingSound = KwangSwing.Object;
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
	DOREPLIFETIME(AActionGame_prototypeCharacter, PlayerClass);
}

void AActionGame_prototypeCharacter::SetPlayerClass(EActionPlayerClass NewClass)
{
	PlayerClass = NewClass;

	float ClassHP = 100.f;
	float ClassSpeed = 560.f;
	FLinearColor ClassTint(0.20f, 0.24f, 0.34f, 1.f);

	if (PlayerClass == EActionPlayerClass::AbyssalHunter)
	{
		ClassHP = 85.f;
		ClassSpeed = 640.f;
		ClassTint = FLinearColor(0.10f, 0.36f, 0.32f, 1.f);
	}
	else if (PlayerClass == EActionPlayerClass::CovenantPriest)
	{
		ClassHP = 115.f;
		ClassSpeed = 520.f;
		ClassTint = FLinearColor(0.32f, 0.18f, 0.42f, 1.f);
	}

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = ClassSpeed;
	}
	if (HasAuthority() && AttributeSet)
	{
		AttributeSet->InitMaxHealth(ClassHP);
		AttributeSet->InitHealth(ClassHP);
		AttributeSet->InitPosture(0.f);
	}
	if (GetMesh() && !UActionHD2DSpriteComponent::IsHD2DModeActive())
	{
		if (UMaterialInterface* DarkIron4K = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HighResArt/Materials/M_DarkIronArmor_4K.M_DarkIronArmor_4K")))
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(DarkIron4K, this))
			{
				MID->SetVectorParameterValue(TEXT("TintColor"), ClassTint);
				for (int32 s = 0; s < FMath::Max(1, GetMesh()->GetNumMaterials()); ++s)
				{
					GetMesh()->SetMaterial(s, MID);
				}
			}
		}
	}
	ShowFeedback(FString::Printf(TEXT("CLASS SELECTED: %s"), *GetPlayerClassDisplayName()), FLinearColor(0.85f, 0.92f, 1.f), 1.6f);
}

FString AActionGame_prototypeCharacter::GetPlayerClassDisplayName() const
{
	switch (PlayerClass)
	{
	case EActionPlayerClass::AbyssalHunter:  return TEXT("ABYSSAL HUNTER");
	case EActionPlayerClass::CovenantPriest: return TEXT("COVENANT PRIEST");
	default:                                 return TEXT("EXECUTIONER");
	}
}

void AActionGame_prototypeCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Enforce fixed cinematic quarter-view camera close enough to showcase AAA armor, cloth cape & swordplay
	const bool bHD2D = UActionHD2DSpriteComponent::IsHD2DModeActive();
	if (CameraBoom)
	{
		CameraBoom->SetUsingAbsoluteRotation(true);
		CameraBoom->TargetArmLength = bHD2D ? 1560.0f : 940.0f;
		CameraBoom->SetWorldRotation(bHD2D ? FRotator(-28.0f, -45.0f, 0.0f) : FRotator(-46.0f, -45.0f, 0.0f));
		CameraBoom->bUsePawnControlRotation = false;
		CameraBoom->bDoCollisionTest = false;
	}
	if (FollowCamera)
	{
		FollowCamera->SetFieldOfView(bHD2D ? 38.0f : 50.0f);
	}

	// Load dedicated Netherworld Polish player montages (Deflect, QuickStep, Execute, HitReact)
	if (!DeflectMontage)
	{
		DeflectMontage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/NetherworldPolish/Animations/AM_Player_Deflect.AM_Player_Deflect"));
	}
	if (!QuickStepMontage)
	{
		QuickStepMontage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/NetherworldPolish/Animations/AM_Player_QuickStep.AM_Player_QuickStep"));
	}
	if (!ExecuteMontage)
	{
		ExecuteMontage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/NetherworldPolish/Animations/AM_Player_Execute.AM_Player_Execute"));
	}
	if (!HitReactMontage)
	{
		HitReactMontage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/NetherworldPolish/Animations/AM_Player_HitReact.AM_Player_HitReact"));
	}

	// Override BP_ThirdPersonCharacter's Manny mesh with AAA Paragon Kwang Rosewood + Kwang AnimBP!
	if (GetMesh() && KwangSkeletalMesh)
	{
		GetMesh()->SetSkeletalMesh(KwangSkeletalMesh);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		if (KwangAnimBPClass)
		{
			GetMesh()->SetAnimInstanceClass(KwangAnimBPClass);
		}
		GetMesh()->SetVisibility(true, true);
	}
	if (PhysicalHitComp && GetMesh())
	{
		PhysicalHitComp->InitializeForMesh(GetMesh(), TEXT("spine_01"));
	}
	if (bHD2D && HD2DSprite && GetMesh())
	{
		HD2DSprite->InitializeHD2D(GetMesh(), 112, 245.f, 225.f, 4.f, 11.f, 1.95f);
	}

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
		if (HasAuthority())
		{
			GrantDefaultAbilities();
		}
	}

	// Phase 0: Load Data-Driven Executioner Config & Skill DataTable
	if (!CharacterConfigData)
	{
		CharacterConfigData = LoadObject<UActionCharacterConfigDataAsset>(nullptr, TEXT("/Game/Data/DA_Executioner.DA_Executioner"));
	}
	if (!SkillDataTable)
	{
		SkillDataTable = CharacterConfigData && CharacterConfigData->SkillDataTable
			? CharacterConfigData->SkillDataTable.Get()
			: LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_PlayerSkills.DT_PlayerSkills"));
	}
	if (CharacterConfigData)
	{
		GetCharacterMovement()->MaxWalkSpeed = CharacterConfigData->MoveSpeed;
		if (HasAuthority() && AttributeSet)
		{
			AttributeSet->InitMaxHealth(CharacterConfigData->MaxHealth);
			AttributeSet->InitHealth(CharacterConfigData->MaxHealth);
			AttributeSet->InitMaxPosture(CharacterConfigData->MaxPosture);
			AttributeSet->InitPosture(0.f);
			AttributeSet->InitMaxSoul(CharacterConfigData->MaxSoul);
			AttributeSet->InitSoul(CharacterConfigData->StartingSoul);
		}
	}

	bDemoAutoPlayEnabled = FParse::Param(FCommandLine::Get(), TEXT("DemoAutoPlay"));
}

const FActionSkillDataRow* AActionGame_prototypeCharacter::GetSkillData(FName SkillRowName) const
{
	return SkillDataTable ? SkillDataTable->FindRow<FActionSkillDataRow>(SkillRowName, TEXT("PlayerSkill")) : nullptr;
}

void AActionGame_prototypeCharacter::Notify_SetAttackActiveWindow(bool bActive)
{
	bAttackActiveWindow = bActive;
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

	// Keep real 3D animated skeleton visible & apply 4K Dark-Iron Charcoal Armor PBR (skip override in HD-2D mode so Kwang's rich cloth/steel highlights read crisply!)
	if (GetMesh() && !UActionHD2DSpriteComponent::IsHD2DModeActive())
	{
		GetMesh()->SetVisibility(true, true);
		if (UMaterialInterface* DarkIron4K = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HighResArt/Materials/M_DarkIronArmor_4K.M_DarkIronArmor_4K")))
		{
			if (UMaterialInstanceDynamic* ArmorMID = UMaterialInstanceDynamic::Create(DarkIron4K, this))
			{
				ArmorMID->SetVectorParameterValue(TEXT("TintColor"), FLinearColor(0.20f, 0.24f, 0.34f, 1.f));
				for (int32 s = 0; s < FMath::Max(1, GetMesh()->GetNumMaterials()); ++s)
				{
					GetMesh()->SetMaterial(s, ArmorMID);
				}
			}
		}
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
	// Crisp 0.04s blend-out on asymmetric cancel (per ANIMATION_GUIDE.md <= 0.05s)
	if (GetMesh() && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Stop(0.04f);
	}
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

	const FName RowName = (ComboStep == 1) ? TEXT("Combo_01") : (ComboStep == 2 ? TEXT("Combo_02") : TEXT("Combo_03"));
	const FActionSkillDataRow* Row = GetSkillData(RowName);
	const float ActiveWin = Row ? Row->ActiveWindow : 0.16f;
	const float RecWin = Row ? Row->RecoveryWindow : 0.24f;
	const float LaunchSpd = Row ? Row->LaunchSpeed : 220.f;
	const float PlayRate = Row ? Row->MontagePlayRate : 1.40f;

	SnapToCursorOrTarget();
	const FVector AimDir = GetAimDirection();

	bIsAttacking = true;
	bAttackActiveWindow = true;

	GetWorldTimerManager().SetTimer(AttackActiveTimerHandle, [this]()
	{
		bAttackActiveWindow = false;
	}, ActiveWin, false);

	GetWorldTimerManager().SetTimer(AttackRecoveryTimerHandle, [this]()
	{
		bIsAttacking = false;
	}, ActiveWin + RecWin, false);

	// Play 3D combo montage using DataTable PlayRate
	if (AttackComboMontages.Num() > 0 && GetMesh() && GetMesh()->GetAnimInstance())
	{
		if (UAnimMontage* Montage = AttackComboMontages[(ComboStep - 1) % AttackComboMontages.Num()])
		{
			GetMesh()->GetAnimInstance()->Montage_Play(Montage, PlayRate);
		}
	}

	LaunchCharacter(AimDir * LaunchSpd, false, false);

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

	const FName RowName = (InComboStep == 1) ? TEXT("Combo_01") : (InComboStep == 2 ? TEXT("Combo_02") : TEXT("Combo_03"));
	const FActionSkillDataRow* Row = GetSkillData(RowName);
	const float Range = Row ? Row->Range : 245.f;
	const float HealthDmg = Row ? Row->HealthDamage : ((InComboStep == 3) ? 34.f : 20.f);
	const float PostureDmg = Row ? Row->PostureDamage : ((InComboStep == 3) ? 18.f : 10.f);
	const float SoulGain = Row ? Row->SoulGainOnHit : 8.f;
	const float HitstopDur = Row ? Row->HitstopDuration : 0.03f;

	// Hit Regular MVP Enemies (Shieldbearer / Crossbowman)
	const float ClassReachBonus = (PlayerClass == EActionPlayerClass::CovenantPriest) ? 1.25f : 1.0f;
	const float ClassDmgMult = (PlayerClass == EActionPlayerClass::AbyssalHunter) ? 1.15f : 1.0f;
	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionEnemyCharacter::StaticClass(), Enemies);
	for (AActor* Actor : Enemies)
	{
		AActionEnemyCharacter* Enemy = Cast<AActionEnemyCharacter>(Actor);
		if (!Enemy || Enemy->IsDead()) continue;

		FVector ToEnemy = Enemy->GetActorLocation() - GetActorLocation();
		ToEnemy.Z = 0.f;
		if (ToEnemy.Size() <= Range * ClassReachBonus && FVector::DotProduct(AimDir, ToEnemy.GetSafeNormal()) >= 0.22f)
		{
			Enemy->Server_ApplyCombatHit(this, HealthDmg * ClassDmgMult, PostureDmg, false);
			if (PlayerClass == EActionPlayerClass::CovenantPriest && Enemy->GetAbilitySystemComponent())
			{
				Enemy->GetAbilitySystemComponent()->AddLooseGameplayTag(ActionGameplayTags::Debuff_SoulMark);
			}
			if (AttributeSet)
			{
				AttributeSet->SetSoul(FMath::Clamp(AttributeSet->GetSoul() + SoulGain, 0.f, AttributeSet->GetMaxSoul()));
			}
			Multicast_TriggerLocalHitstop(HitstopDur, 0.05f);
		}
	}

	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);
	for (AActor* Actor : Bosses)
	{
		AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Actor);
		if (!Boss || Boss->IsDead()) continue;

		FVector ToBoss = Boss->GetActorLocation() - GetActorLocation();
		ToBoss.Z = 0.f;
		if (ToBoss.Size() <= Range * ClassReachBonus && FVector::DotProduct(AimDir, ToBoss.GetSafeNormal()) >= 0.25f)
		{
			Boss->Server_ApplyCombatHit(this, HealthDmg * ClassDmgMult, PostureDmg, false);
			if (PlayerClass == EActionPlayerClass::CovenantPriest && Boss->GetAbilitySystemComponent())
			{
				Boss->GetAbilitySystemComponent()->AddLooseGameplayTag(ActionGameplayTags::Debuff_SoulMark);
			}
			if (AttributeSet)
			{
				AttributeSet->SetSoul(FMath::Clamp(AttributeSet->GetSoul() + SoulGain, 0.f, AttributeSet->GetMaxSoul()));
			}
			Multicast_TriggerLocalHitstop(HitstopDur, 0.05f);
		}
	}
}

void AActionGame_prototypeCharacter::PerformDeflectStart()
{
	if (bIsDowned || bIsExecuting) return;

	SnapToCursorOrTarget();

	bIsGuarding = true;
	bIsDeflecting = true;

	// Play real dedicated sword-raise Deflect stance montage immediately (Local Predicted, 0.03s BlendIn!)
	if (DeflectMontage && GetMesh() && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Play(DeflectMontage, 1.55f);
	}

	const FActionSkillDataRow* Row = GetSkillData(TEXT("Deflect"));
	const float BaseWin = Row ? Row->SpecialDuration : 0.22f;
	const float ResWin = Row ? Row->ResonanceBonusDuration : 0.34f;
	const float DeflectWindow = bIsResonanceActive ? ResWin : BaseWin;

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

		const FActionSkillDataRow* Row = GetSkillData(TEXT("Deflect"));
		const float BaseWin = Row ? Row->SpecialDuration : 0.22f;
		const float ResWin = Row ? Row->ResonanceBonusDuration : 0.34f;
		const float DeflectWindow = bIsResonanceActive ? ResWin : BaseWin;
		if (GetWorld())
		{
			LastDeflectAttemptTime = GetWorld()->GetTimeSeconds();
			DeflectWindowEndTime = LastDeflectAttemptTime + DeflectWindow;
		}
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

	const FActionSkillDataRow* Row = GetSkillData(TEXT("QuickStep"));
	const float Cd = Row ? Row->Cooldown : 0.30f;
	const float DashSpd = Row ? Row->LaunchSpeed : 1280.f;
	const float InvulnDur = Row ? Row->SpecialDuration : 0.22f;

	QuickStepReadyTime = GetWorld()->GetTimeSeconds() + Cd;

	FVector StepDir = LastMoveInputDir;
	if (StepDir.IsNearlyZero())
	{
		StepDir = GetAimDirection();
	}
	StepDir.Z = 0.f;
	StepDir.Normalize();

	SetActorRotation(FRotator(0.f, StepDir.Rotation().Yaw, 0.f));
	LaunchCharacter(StepDir * DashSpd + FVector(0.f, 0.f, 40.f), true, false);

	bIsInvulnerable = true;
	GetWorldTimerManager().SetTimer(InvulnTimerHandle, [this]() { bIsInvulnerable = false; }, InvulnDur, false);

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
	const FActionSkillDataRow* Row = GetSkillData(TEXT("ShadowRush"));
	const float Cost = Row ? Row->SoulCost : 15.f;
	const float Cd = Row ? Row->Cooldown : 4.0f;
	const float DashSpd = Row ? Row->LaunchSpeed : 1550.f;

	if (GetSoul() < Cost)
	{
		ShowFeedback(FString::Printf(TEXT("NOT ENOUGH SOUL (NEED %.0f)"), Cost), FLinearColor(0.5f, 0.7f, 1.f), 0.9f);
		return;
	}

	ShadowRushReadyTime = GetWorld()->GetTimeSeconds() + Cd;
	SnapToCursorOrTarget();
	const FVector AimDir = GetAimDirection();
	LaunchCharacter(AimDir * DashSpd + FVector(0.f, 0.f, 40.f), true, false);

	if (IsLocallyControlled())
	{
		Server_PerformShadowRush(AimDir);
	}
}

void AActionGame_prototypeCharacter::Server_PerformShadowRush_Implementation(FVector AimDir)
{
	const FActionSkillDataRow* Row = GetSkillData(TEXT("ShadowRush"));
	const float Cost = Row ? Row->SoulCost : 15.f;
	const float BaseHP = Row ? Row->HealthDamage : 48.f;
	const float BasePosture = Row ? Row->PostureDamage : 28.f;
	const float EmpMult = Row ? Row->EmpowerMultiplier : 1.65f;
	const float Range = Row ? Row->Range : 470.f;
	const float DashSpd = Row ? Row->LaunchSpeed : 1550.f;

	if (!AttributeSet || AttributeSet->GetSoul() < Cost || bIsDowned || bIsExecuting) return;

	AttributeSet->SetSoul(AttributeSet->GetSoul() - Cost);
	const bool bEmpowered = bPostDeflectEmpowered;
	bPostDeflectEmpowered = false;

	if (!AimDir.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, AimDir.Rotation().Yaw, 0.f));
		LaunchCharacter(AimDir * DashSpd + FVector(0.f, 0.f, 40.f), true, false);
	}

	Multicast_PlayCombatFX(GetActorLocation(), AimDir, 4);

	const float Mult = bEmpowered ? EmpMult : 1.0f;
	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionEnemyCharacter::StaticClass(), Enemies);
	for (AActor* Actor : Enemies)
	{
		AActionEnemyCharacter* Enemy = Cast<AActionEnemyCharacter>(Actor);
		if (!Enemy || Enemy->IsDead()) continue;
		FVector ToE = Enemy->GetActorLocation() - GetActorLocation();
		ToE.Z = 0.f;
		if (ToE.Size() <= Range && FVector::DotProduct(AimDir, ToE.GetSafeNormal()) >= 0.30f)
		{
			Enemy->Server_ApplyCombatHit(this, BaseHP * Mult, BasePosture * Mult, bEmpowered);
			Multicast_TriggerLocalHitstop(bEmpowered ? 0.06f : 0.04f, 0.05f);
		}
	}

	TArray<AActor*> Bosses;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionBossCharacter::StaticClass(), Bosses);
	for (AActor* Actor : Bosses)
	{
		AActionBossCharacter* Boss = Cast<AActionBossCharacter>(Actor);
		if (!Boss || Boss->IsDead()) continue;

		FVector ToBoss = Boss->GetActorLocation() - GetActorLocation();
		ToBoss.Z = 0.f;
		if (ToBoss.Size() <= Range && FVector::DotProduct(AimDir, ToBoss.GetSafeNormal()) >= 0.35f)
		{
			Boss->Server_ApplyCombatHit(this, BaseHP * Mult, BasePosture * Mult, bEmpowered);
			Multicast_TriggerLocalHitstop(bEmpowered ? 0.06f : 0.04f, 0.05f);
			Client_ShowFeedback(bEmpowered ? TEXT("EMPOWERED SHADOW RUSH! (1.65x)") : TEXT("SHADOW RUSH!"), FLinearColor(0.3f, 0.9f, 1.f));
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

	AActionBossCharacter* BestBoss = nullptr;
	AActionEnemyCharacter* BestEnemy = nullptr;
	float BestDist = 1100.f;

	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionEnemyCharacter::StaticClass(), Enemies);
	for (AActor* Actor : Enemies)
	{
		AActionEnemyCharacter* Enemy = Cast<AActionEnemyCharacter>(Actor);
		if (!Enemy || Enemy->IsDead()) continue;
		const float Dist = FVector::Dist(GetActorLocation(), Enemy->GetActorLocation());
		if (Dist < BestDist)
		{
			BestDist = Dist;
			BestEnemy = Enemy;
		}
	}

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
			BestBoss = Target;
			BestEnemy = nullptr;
		}
	}

	if (!BestBoss && !BestEnemy)
	{
		Client_ShowFeedback(TEXT("NO TARGET IN HOOK RANGE"), FLinearColor(0.8f, 0.8f, 0.8f));
		return;
	}

	AttributeSet->SetSoul(AttributeSet->GetSoul() - 20.f);
	if (BestEnemy)
	{
		// Small enemy: pull directly toward player per GAME_SPEC.md!
		FVector DirToEnemy = (BestEnemy->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		Multicast_PlayCombatFX(GetActorLocation(), BestEnemy->GetActorLocation(), 5);
		BestEnemy->LaunchCharacter(-DirToEnemy * 1150.f + FVector(0.f, 0.f, 130.f), true, false);
		BestEnemy->Server_ApplyCombatHit(this, 18.f, 20.f, false);
		Client_ShowFeedback(TEXT("ABYSSAL HOOK: ENEMY PULLED!"), FLinearColor(0.75f, 0.35f, 1.f));
		return;
	}

	AActionBossCharacter* BestTarget = BestBoss;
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

	// 10s Party-wide Deflect Window Buff (+ Covenant Priest heals HP & clears Posture!)
	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionGame_prototypeCharacter::StaticClass(), Players);
	for (AActor* Actor : Players)
	{
		if (AActionGame_prototypeCharacter* Ally = Cast<AActionGame_prototypeCharacter>(Actor))
		{
			Ally->Server_ApplyResonanceBuff(10.0f);
			if (PlayerClass == EActionPlayerClass::CovenantPriest && Ally->AttributeSet)
			{
				Ally->AttributeSet->SetHealth(FMath::Clamp(Ally->AttributeSet->GetHealth() + 35.f, 0.f, Ally->AttributeSet->GetMaxHealth()));
				Ally->AttributeSet->SetPosture(Ally->AttributeSet->GetPosture() * 0.5f);
			}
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

				TotalExecutions++;
				Multicast_PlayCombatFX(Boss->GetActorLocation(), DirToBoss.GetSafeNormal(), 7);
				Multicast_TriggerLocalHitstop(0.06f, 0.05f);
				Client_ShowFeedback(TEXT("EXECUTION! (1-PLAYER SERVER LOCK) -250 HP"), FLinearColor(1.f, 0.78f, 0.1f));
				return;
			}
		}
	}

	// Also allow [F] Execution on Posture-Broken regular enemies (Shieldbearer / Crossbowman)!
	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActionEnemyCharacter::StaticClass(), Enemies);
	for (AActor* Actor : Enemies)
	{
		AActionEnemyCharacter* Enemy = Cast<AActionEnemyCharacter>(Actor);
		if (!Enemy || !Enemy->IsPostureBroken()) continue;
		if (FVector::Dist(GetActorLocation(), Enemy->GetActorLocation()) <= 310.f)
		{
			if (Enemy->Server_ExecuteEnemy(this))
			{
				TotalExecutions++;
				FVector DirToE = (Enemy->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
				Multicast_PlayCombatFX(Enemy->GetActorLocation(), DirToE, 7);
				Multicast_TriggerLocalHitstop(0.06f, 0.05f);
				Client_ShowFeedback(TEXT("ENEMY EXECUTED! (+25 SOUL)"), FLinearColor(1.f, 0.78f, 0.15f));
				if (AttributeSet)
				{
					AttributeSet->SetSoul(FMath::Clamp(AttributeSet->GetSoul() + 25.f, 0.f, AttributeSet->GetMaxSoul()));
				}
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

	// 2.0s interaction to revive ally (1.0s for Covenant Priest passive!)
	const float ReviveDur = (PlayerClass == EActionPlayerClass::CovenantPriest) ? 1.0f : 2.0f;
	ReviveProgress = FMath::Clamp(ReviveProgress + DeltaTime / ReviveDur, 0.f, 1.f);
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

	// 1. QuickStep Invulnerable Frames (Abyssal Hunter gets Just-Dodge Soul & Empowered Counter!)
	if (bIsInvulnerable)
	{
		if (PlayerClass == EActionPlayerClass::AbyssalHunter && AttributeSet)
		{
			AttributeSet->SetSoul(FMath::Clamp(AttributeSet->GetSoul() + 15.f, 0.f, AttributeSet->GetMaxSoul()));
			bPostDeflectEmpowered = true;
			GetWorldTimerManager().SetTimer(EmpoweredTimerHandle, [this]() { bPostDeflectEmpowered = false; }, 2.5f, false);
			Client_ShowFeedback(TEXT("JUST DODGE! (+15 SOUL / Q EMPOWERED)"), FLinearColor(0.25f, 1.f, 0.85f));
		}
		else
		{
			Client_ShowFeedback(TEXT("SHADOW STEP DODGED! (INVULNERABLE)"), FLinearColor(0.4f, 0.95f, 1.f));
		}
		return false;
	}

	LastDamageTime = GetWorld()->GetTimeSeconds();

	// 2. Perfect Deflect (only on deflectable attacks)
	const float NowTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (!bUnblockable && bIsDeflecting)
	{
		TotalPerfectDeflects++;
		const float RemainingWin = FMath::Max(0.f, DeflectWindowEndTime - NowTime);
		OnParryEvaluated.Broadcast(true, RemainingWin, GetActorLocation() + FVector(0.f, 0.f, 45.f));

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

	// Compute timing offset telemetry for failed parry attempts (negative = early / window expired, positive = late/no guard)
	if (!bUnblockable)
	{
		const float DeltaSinceExpire = NowTime - DeflectWindowEndTime;
		const float ReportedOffset = (DeltaSinceExpire >= 0.f && DeltaSinceExpire < 1.0f) ? -DeltaSinceExpire : 0.0f;
		OnParryEvaluated.Broadcast(false, ReportedOffset, GetActorLocation() + FVector(0.f, 0.f, 45.f));
	}

	// GAS-routed Debug GodMode check: allows observing patterns & practicing parries without dying
	if (AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(ActionGameplayTags::State_Debug_GodMode))
	{
		Client_ShowFeedback(TEXT("GOD MODE (GAS State.Debug.GodMode)"), FLinearColor(0.35f, 1.f, 0.85f));
		return false;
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

void AActionGame_prototypeCharacter::ResetPlayerCombatState(const FTransform& ResetTransform)
{
	GetWorldTimerManager().ClearTimer(AttackActiveTimerHandle);
	GetWorldTimerManager().ClearTimer(AttackRecoveryTimerHandle);
	GetWorldTimerManager().ClearTimer(DeflectWindowTimerHandle);
	GetWorldTimerManager().ClearTimer(InvulnTimerHandle);
	GetWorldTimerManager().ClearTimer(HitstopTimerHandle);
	GetWorldTimerManager().ClearTimer(ResonanceTimerHandle);
	GetWorldTimerManager().ClearTimer(EmpoweredTimerHandle);

	bIsAttacking = false;
	bAttackActiveWindow = false;
	bIsDeflecting = false;
	bIsGuarding = false;
	bIsInvulnerable = false;
	bIsDowned = false;
	bIsExecuting = false;
	bIsResonanceActive = false;
	bPostDeflectEmpowered = false;
	ComboStep = 0;
	ReviveProgress = 0.f;
	BufferedInput = EBufferedCombatInput::None;
	QuickStepReadyTime = 0.f;
	ShadowRushReadyTime = 0.f;
	AbyssalHookReadyTime = 0.f;
	ResonanceReadyTime = 0.f;
	CustomTimeDilation = 1.0f;

	if (UAnimInstance* AnimInst = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInst->Montage_Stop(0.05f);
	}
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	SetActorTransform(ResetTransform, false, nullptr, ETeleportType::TeleportPhysics);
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
	// Longsword & KnightHelmet now ride directly on real skeletal hand_r & head bones!
}

void AActionGame_prototypeCharacter::Multicast_PlayCombatFX_Implementation(FVector Location, FVector Direction, int32 FxType)
{
	if (HD2DSprite && UActionHD2DSpriteComponent::IsHD2DModeActive())
	{
		switch (FxType)
		{
		case 0: HD2DSprite->TriggerJuicePunch(FLinearColor(0.22f, 0.28f, 0.38f), 1.10f, 0.93f); break;
		case 1: HD2DSprite->TriggerJuicePunch(FLinearColor(0.85f, 0.62f, 0.14f), 1.15f, 0.90f); break;
		case 3: HD2DSprite->TriggerJuicePunch(FLinearColor(0.10f, 0.45f, 0.65f), 1.18f, 0.88f); break;
		case 4: HD2DSprite->TriggerJuicePunch(FLinearColor(0.18f, 0.50f, 0.72f), 1.14f, 0.90f); break;
		case 7: HD2DSprite->TriggerJuicePunch(FLinearColor(0.90f, 0.60f, 0.12f), 1.16f, 0.88f); break;
		case 8: HD2DSprite->TriggerJuicePunch(FLinearColor(0.85f, 0.12f, 0.12f), 0.90f, 1.10f); break;
		default: break;
		}
	}

	const FRotator DirRot = Direction.Rotation();
	switch (FxType)
	{
	case 0: // Normal Slash Impact (AAA Kwang primary impact sparks + M3 Blade Smear)
		if (PrimaryImpactVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), PrimaryImpactVFX, Location + Direction * 115.f + FVector(0.f, 0.f, 20.f), DirRot, FVector(1.0f));
		}
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location + FVector(0.f, 0.f, 24.f), DirRot, EActionVFXKind::BladeSmear, FLinearColor(0.84f, 0.92f, 1.f), 0.13f, 0.95f, false);
		break;
	case 1: // Perfect Deflect (AAA Golden-Orange Metallic Sparks + Real Deflect Popup + Physical Recoil + Layered SFX)
		if (DeflectSparksVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), DeflectSparksVFX, Location, DirRot, FVector(2.2f));
		}
		AActionVFXActor::SpawnCombatVFX(GetWorld(), Location, DirRot, EActionVFXKind::DeflectClash, FLinearColor(1.f, 0.72f, 0.10f), 0.22f, 1.15f, true);
		UActionCombatWidget::SpawnFloatingCombatText(GetWorld(), Location, TEXT("DEFLECT!"), FLinearColor(1.f, 0.85f, 0.16f), 1.35f);
		if (PhysicalHitComp)
		{
			PhysicalHitComp->TriggerHitRecoil(-Direction, 1200.f, 0.34f, 0.22f);
		}
		FlashCombatLight(FLinearColor(1.f, 0.78f, 0.14f), 60000.f);
		PlayLayeredDeflectSound(Location);
		TriggerDirectionalCameraShake(Direction, 22.f);
		break;
	case 2: // Normal Guard (Smaller steel sparks)
		if (DeflectSparksVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), DeflectSparksVFX, Location, DirRot, FVector(1.1f));
		}
		UActionCombatWidget::SpawnFloatingCombatText(GetWorld(), Location, TEXT("GUARD"), FLinearColor(0.82f, 0.86f, 0.94f), 0.95f);
		TriggerDirectionalCameraShake(Direction, 10.f);
		break;
	case 3: // QuickStep Dedicated Dash Montage + Kwang Afterimage ghost!
		if (QuickStepMontage && GetMesh() && GetMesh()->GetAnimInstance())
		{
			GetMesh()->GetAnimInstance()->Montage_Play(QuickStepMontage, 1.75f);
		}
		if (QuickStepAfterimageVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), QuickStepAfterimageVFX, Location, GetActorRotation(), FVector(1.1f));
		}
		FlashCombatLight(FLinearColor(0.18f, 0.82f, 1.f), 22000.f);
		break;
	case 4: // ShadowRush AAA Kwang Lightning Burst + Heavy Sword Montage
		if (ShadowRushMontage && GetMesh() && GetMesh()->GetAnimInstance())
		{
			GetMesh()->GetAnimInstance()->Montage_Play(ShadowRushMontage, 1.45f);
		}
		if (ShadowRushBurstVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ShadowRushBurstVFX, Location + Direction * 150.f, DirRot, FVector(1.15f));
		}
		FlashCombatLight(FLinearColor(0.15f, 0.90f, 1.f), 42000.f);
		TriggerDirectionalCameraShake(Direction, 15.f);
		break;
	case 5: // AbyssalHook AAA Lightning Tether
		if (HookLightningVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), HookLightningVFX, Direction, FRotator::ZeroRotator, FVector(1.3f));
		}
		FlashCombatLight(FLinearColor(0.65f, 0.28f, 1.f), 32000.f);
		break;
	case 6: // Covenant Resonance AAA Lightning Ult Pillar!
		if (ResonanceUltVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ResonanceUltVFX, Location, FRotator::ZeroRotator, FVector(1.1f));
		}
		FlashCombatLight(FLinearColor(1.f, 0.86f, 0.22f), 55000.f);
		break;
	case 7: // Execute Deathblow Dedicated Execute Montage + Ground Smash + Floating -250!
		if (UAnimInstance* ExecAI = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			UAnimMontage* ExecM = ExecuteMontage ? ExecuteMontage.Get() : ShadowRushMontage.Get();
			if (ExecM) ExecAI->Montage_Play(ExecM, 1.25f);
		}
		if (ExecuteSmashVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ExecuteSmashVFX, Location - FVector(0.f, 0.f, 80.f), DirRot, FVector(1.1f));
		}
		if (DeflectSparksVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), DeflectSparksVFX, Location + FVector(0.f, 0.f, 35.f), DirRot, FVector(2.8f));
		}
		UActionCombatWidget::SpawnFloatingCombatText(GetWorld(), Location, TEXT("EXECUTE -250!"), FLinearColor(1.f, 0.72f, 0.08f), 1.50f);
		FlashCombatLight(FLinearColor(1.f, 0.72f, 0.06f), 68000.f);
		PlayLayeredDeflectSound(Location);
		TriggerDirectionalCameraShake(Direction, 32.f);
		break;
	case 8: // Player hit impact (Dedicated HitReact Montage + Physical Animation recoil)
		if (HitReactMontage && GetMesh() && GetMesh()->GetAnimInstance())
		{
			GetMesh()->GetAnimInstance()->Montage_Play(HitReactMontage, 1.35f);
		}
		if (PrimaryImpactVFX)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), PrimaryImpactVFX, Location, DirRot, FVector(1.3f));
		}
		if (PhysicalHitComp)
		{
			PhysicalHitComp->TriggerHitRecoil(Direction, 1750.f, 0.44f, 0.26f);
		}
		UActionCombatWidget::SpawnFloatingCombatText(GetWorld(), Location, TEXT("HIT!"), FLinearColor(1.f, 0.20f, 0.20f), 1.10f);
		FlashCombatLight(FLinearColor(1.f, 0.1f, 0.1f), 28000.f);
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
