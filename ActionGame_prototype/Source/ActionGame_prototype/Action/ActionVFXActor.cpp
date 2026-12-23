#include "Action/ActionVFXActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

AActionVFXActor::AActionVFXActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	PrimaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrimaryMesh"));
	PrimaryMesh->SetupAttachment(RootScene);
	PrimaryMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PrimaryMesh->SetCastShadow(false);

	SecondaryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecondaryMesh"));
	SecondaryMesh->SetupAttachment(RootScene);
	SecondaryMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SecondaryMesh->SetCastShadow(false);

	FlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FlashLight"));
	FlashLight->SetupAttachment(RootScene);
	FlashLight->SetIntensity(0.f);
	FlashLight->SetAttenuationRadius(480.f);
	FlashLight->SetCastShadows(false);

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> SparkFinder(TEXT("/Game/Variant_Combat/VFX/NS_Damage.NS_Damage"));
	if (SparkFinder.Succeeded())
	{
		SparkNiagara = SparkFinder.Object;
	}
}

void AActionVFXActor::SpawnCombatVFX(UWorld* World, const FVector& Location, const FRotator& Rotation, EActionVFXKind Kind, const FLinearColor& Color, float Duration, float MaxScale, bool bSpawnNiagaraSparks)
{
	if (!World) return;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AActionVFXActor* VFX = World->SpawnActor<AActionVFXActor>(AActionVFXActor::StaticClass(), Location, Rotation, Params))
	{
		VFX->InitVFX(Kind, Color, Duration, MaxScale, bSpawnNiagaraSparks);
	}
}

void AActionVFXActor::InitVFX(EActionVFXKind InKind, const FLinearColor& Color, float InDuration, float InMaxScale, bool bSpawnNiagaraSparks)
{
	VFXKind = InKind;
	LifeDuration = FMath::Max(0.05f, InDuration);
	TargetScale = InMaxScale;
	Elapsed = 0.f;

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* EmissiveMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HighResArt/Materials/M_EmissiveVFX.M_EmissiveVFX"));

	if (EmissiveMat)
	{
		PrimaryMID = UMaterialInstanceDynamic::Create(EmissiveMat, this);
		SecondaryMID = UMaterialInstanceDynamic::Create(EmissiveMat, this);
		if (PrimaryMID)
		{
			PrimaryMID->SetVectorParameterValue(TEXT("EmissiveColor"), Color * 4.5f);
			PrimaryMID->SetScalarParameterValue(TEXT("Opacity"), 0.55f);
		}
		if (SecondaryMID)
		{
			SecondaryMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(1.f, 0.88f, 0.55f) * 6.0f);
			SecondaryMID->SetScalarParameterValue(TEXT("Opacity"), 0.65f);
		}
	}

	// Razor-thin refined VFX + Niagara sparks (ZERO big glowing white boxes or giant opaque discs!)
	if (InKind == EActionVFXKind::DeflectClash)
	{
		PrimaryMesh->SetStaticMesh(CubeMesh);
		PrimaryMesh->SetRelativeScale3D(FVector(0.04f, 1.4f, 0.04f));
		SecondaryMesh->SetStaticMesh(CubeMesh);
		SecondaryMesh->SetRelativeRotation(FRotator(0.f, 90.f, 45.f));
		SecondaryMesh->SetRelativeScale3D(FVector(0.04f, 1.1f, 0.04f));
		InitialLightIntensity = 42000.f;
	}
	else if (InKind == EActionVFXKind::SlashArc)
	{
		PrimaryMesh->SetStaticMesh(CubeMesh);
		PrimaryMesh->SetRelativeLocation(FVector(95.f, 0.f, 0.f));
		PrimaryMesh->SetRelativeScale3D(FVector(0.05f, 1.8f, 0.02f));
		SecondaryMesh->SetVisibility(false);
		InitialLightIntensity = 14000.f;
	}
	else if (InKind == EActionVFXKind::RedTelegraph)
	{
		// Sleek razor-thin crimson danger cross + narrow ground laser line (never a big white box!)
		PrimaryMesh->SetStaticMesh(CubeMesh);
		PrimaryMesh->SetRelativeLocation(FVector(190.f, 0.f, -18.f));
		PrimaryMesh->SetRelativeScale3D(FVector(3.8f, 0.14f, 0.015f));
		if (PrimaryMID)
		{
			PrimaryMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(2.2f, 0.04f, 0.04f));
			PrimaryMID->SetScalarParameterValue(TEXT("Opacity"), 0.45f);
		}
		SecondaryMesh->SetStaticMesh(CubeMesh);
		SecondaryMesh->SetRelativeLocation(FVector(0.f, 0.f, 95.f));
		SecondaryMesh->SetRelativeRotation(FRotator(0.f, 0.f, 45.f));
		SecondaryMesh->SetRelativeScale3D(FVector(0.04f, 0.85f, 0.04f));
		if (SecondaryMID)
		{
			SecondaryMID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(3.5f, 0.05f, 0.05f));
			SecondaryMID->SetScalarParameterValue(TEXT("Opacity"), 0.7f);
		}
		InitialLightIntensity = 24000.f;
	}
	else if (InKind == EActionVFXKind::GroundRing)
	{
		// Pure PointLight + Niagara burst (no giant flat cylinder disc covering the floor!)
		PrimaryMesh->SetVisibility(false);
		SecondaryMesh->SetVisibility(false);
		InitialLightIntensity = 34000.f;
	}
	else if (InKind == EActionVFXKind::HookBeam)
	{
		PrimaryMesh->SetStaticMesh(CubeMesh);
		PrimaryMesh->SetRelativeLocation(FVector(TargetScale * 50.f, 0.f, 0.f));
		PrimaryMesh->SetRelativeScale3D(FVector(TargetScale, 0.04f, 0.04f));
		SecondaryMesh->SetVisibility(false);
		InitialLightIntensity = 22000.f;
	}

	if (PrimaryMID) PrimaryMesh->SetMaterial(0, PrimaryMID);
	if (SecondaryMID) SecondaryMesh->SetMaterial(0, SecondaryMID);

	if (FlashLight)
	{
		FlashLight->SetLightColor(Color);
		FlashLight->SetIntensity(InitialLightIntensity);
	}

	if (bSpawnNiagaraSparks && SparkNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), SparkNiagara, GetActorLocation(), GetActorRotation(), FVector(2.4f));
	}

	SetLifeSpan(LifeDuration + 0.05f);
}

void AActionVFXActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Elapsed += DeltaTime;
	const float Alpha = FMath::Clamp(Elapsed / LifeDuration, 0.f, 1.f);
	const float Inv = 1.f - Alpha;

	if (VFXKind == EActionVFXKind::DeflectClash)
	{
		const float Flare = FMath::Lerp(0.7f, TargetScale * 2.2f, FMath::Sqrt(Alpha));
		PrimaryMesh->SetRelativeScale3D(FVector(0.04f * Inv, Flare, 0.04f * Inv));
		SecondaryMesh->SetRelativeScale3D(FVector(0.04f * Inv, Flare * 0.85f, 0.04f * Inv));
		if (PrimaryMID) PrimaryMID->SetScalarParameterValue(TEXT("Opacity"), Inv * 0.65f);
		if (SecondaryMID) SecondaryMID->SetScalarParameterValue(TEXT("Opacity"), Inv * 0.75f);
	}
	else if (VFXKind == EActionVFXKind::SlashArc)
	{
		PrimaryMesh->SetRelativeScale3D(FVector(0.04f * Inv, 1.8f * TargetScale, 0.02f * Inv));
		if (PrimaryMID) PrimaryMID->SetScalarParameterValue(TEXT("Opacity"), Inv * 0.55f);
		AddActorLocalRotation(FRotator(0.f, 260.f * DeltaTime, 0.f));
	}
	else if (VFXKind == EActionVFXKind::RedTelegraph)
	{
		SecondaryMesh->AddLocalRotation(FRotator(0.f, 0.f, 180.f * DeltaTime));
	}
	else if (VFXKind == EActionVFXKind::HookBeam)
	{
		if (PrimaryMID) PrimaryMID->SetScalarParameterValue(TEXT("Opacity"), Inv * 0.7f);
	}

	if (FlashLight)
	{
		FlashLight->SetIntensity(InitialLightIntensity * Inv * Inv);
	}
}
