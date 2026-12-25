#include "Action/ActionTelegraphDecal.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

AActionTelegraphDecal::AActionTelegraphDecal()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	TelegraphDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("TelegraphDecal"));
	TelegraphDecal->SetupAttachment(RootScene);
	// Point Decal straight down onto the sanctum stone floor while RootScene handles clean Actor Yaw!
	TelegraphDecal->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	TelegraphDecal->SortOrder = 10;
}

AActionTelegraphDecal* AActionTelegraphDecal::SpawnTelegraph(
	UWorld* World,
	const FVector& Location,
	const FRotator& Rotation,
	EActionTelegraphShape Shape,
	const FVector& Extent,
	const FLinearColor& Color,
	float FillDuration,
	AActor* OptionalFollowActor)
{
	if (!World) return nullptr;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AActionTelegraphDecal* Actor = World->SpawnActor<AActionTelegraphDecal>(AActionTelegraphDecal::StaticClass(), Location, Rotation, Params))
	{
		Actor->InitDecal(Shape, Extent, Color, FillDuration, OptionalFollowActor);
		return Actor;
	}
	return nullptr;
}

void AActionTelegraphDecal::InitDecal(EActionTelegraphShape Shape, const FVector& Extent, const FLinearColor& Color, float FillDuration, AActor* OptionalFollowActor)
{
	TotalFillDuration = FMath::Max(0.10f, FillDuration);
	Elapsed = 0.f;
	FollowActor = OptionalFollowActor;

	// DecalSize with (-90, 0, 0) relative rotation:
	// Local X = Downward Projection Depth (World -Z)
	// Local Y = Actor Right (Decal UV.x)
	// Local Z = Actor Forward (Decal UV.y)
	if (Shape == EActionTelegraphShape::LinearCorridor)
	{
		// Extent.X = Corridor Length (along Actor Forward -> DecalSize.Z), Extent.Y = Corridor Width (along Actor Right -> DecalSize.Y)
		TelegraphDecal->DecalSize = FVector(240.f, Extent.Y * 0.5f, Extent.X * 0.5f);
		if (FollowActor.IsValid())
		{
			FollowLocalOffset = FVector(Extent.X * 0.5f, 0.f, 0.f);
		}
	}
	else
	{
		// Radial Circle: Extent.X = Radius
		TelegraphDecal->DecalSize = FVector(240.f, Extent.X, Extent.X);
	}

	if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/NetherworldPolish/Materials/M_TelegraphDecal_Fill.M_TelegraphDecal_Fill")))
	{
		DecalMID = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (DecalMID)
		{
			DecalMID->SetVectorParameterValue(TEXT("TelegraphColor"), Color);
			DecalMID->SetScalarParameterValue(TEXT("FillProgress"), 0.0f);
			DecalMID->SetScalarParameterValue(TEXT("ShapeMode"), Shape == EActionTelegraphShape::LinearCorridor ? 1.0f : 0.0f);
			DecalMID->SetScalarParameterValue(TEXT("EmissiveMult"), Shape == EActionTelegraphShape::LinearCorridor ? 2.6f : 2.2f);
			DecalMID->SetScalarParameterValue(TEXT("GlobalOpacity"), 0.85f);
			TelegraphDecal->SetDecalMaterial(DecalMID);
		}
	}

	SetLifeSpan(TotalFillDuration + HoldFadeDuration + 0.05f);
}

void AActionTelegraphDecal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (AActor* Target = FollowActor.Get())
	{
		const FRotator YawRot(0.f, Target->GetActorRotation().Yaw, 0.f);
		const FVector WorldOffset = YawRot.RotateVector(FollowLocalOffset);
		SetActorLocationAndRotation(FVector(Target->GetActorLocation().X, Target->GetActorLocation().Y, 4.f) + WorldOffset, YawRot);
	}

	Elapsed += DeltaTime;
	if (!DecalMID) return;

	if (Elapsed <= TotalFillDuration)
	{
		const float Prog = FMath::Clamp(Elapsed / TotalFillDuration, 0.f, 1.f);
		DecalMID->SetScalarParameterValue(TEXT("FillProgress"), Prog);
		DecalMID->SetScalarParameterValue(TEXT("GlobalOpacity"), 0.88f);
	}
	else
	{
		const float FadeAlpha = FMath::Clamp((Elapsed - TotalFillDuration) / HoldFadeDuration, 0.f, 1.f);
		DecalMID->SetScalarParameterValue(TEXT("FillProgress"), 1.0f);
		DecalMID->SetScalarParameterValue(TEXT("GlobalOpacity"), (1.f - FadeAlpha) * 0.95f);
	}
}
