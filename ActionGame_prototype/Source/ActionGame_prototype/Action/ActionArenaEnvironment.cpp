#include "Action/ActionArenaEnvironment.h"
#include "Action/ActionHD2DSpriteComponent.h"
#include "Action/ActionBossCharacter.h"
#include "ActionGame_prototypeCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AActionArenaEnvironment::AActionArenaEnvironment()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	ArenaRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ArenaRoot"));
	RootComponent = ArenaRoot;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded()) CubeMesh = CubeFinder.Object;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylFinder.Succeeded()) CylinderMesh = CylFinder.Object;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded()) SphereMesh = SphereFinder.Object;

	// Clean Stylized Dark Obsidian Flagstone Floor (replaces busy gravel noise so character silhouettes pop like Netherworld Covenant!)
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> StylizedFloor(TEXT("/Game/NetherworldPolish/Materials/M_StylizedSanctumFloor.M_StylizedSanctumFloor"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FloorMat(TEXT("/Game/HighResArt/Materials/M_GothicFloor_4K.M_GothicFloor_4K"));
	if (StylizedFloor.Succeeded()) MatGothicFloor4K = StylizedFloor.Object;
	else if (FloorMat.Succeeded()) MatGothicFloor4K = FloorMat.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PillarMat(TEXT("/Game/HighResArt/Materials/M_GothicPillar_4K.M_GothicPillar_4K"));
	if (PillarMat.Succeeded()) MatGothicPillar4K = PillarMat.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EmissiveMat(TEXT("/Game/HighResArt/Materials/M_EmissiveVFX.M_EmissiveVFX"));
	if (EmissiveMat.Succeeded()) MatEmissiveVFX = EmissiveMat.Object;

	// High-Poly Scanned Props (Poly Haven + Mint CC0)
	static ConstructorHelpers::FObjectFinder<UStaticMesh> StatueFinder(TEXT("/Game/HighResArt/Models/GothicStatue/gothic_statue_2k/StaticMeshes/gothic_statue_2k.gothic_statue_2k"));
	if (StatueFinder.Succeeded()) MeshGothicStatue = StatueFinder.Object;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BrazierFinder(TEXT("/Game/HighResArt/Models/StoneBrazier/stone_fire_pit_2k/StaticMeshes/stone_fire_pit_2k.stone_fire_pit_2k"));
	if (BrazierFinder.Succeeded()) MeshStoneBrazier = BrazierFinder.Object;

	const TArray<const TCHAR*> RockPaths = {
		TEXT("/Game/HighResArt/Models/RuinedStones/namaqualand_stones_01_2k/StaticMeshes/namaqualand_stones_01_a.namaqualand_stones_01_a"),
		TEXT("/Game/HighResArt/Models/RuinedStones/namaqualand_stones_01_2k/StaticMeshes/namaqualand_stones_01_b.namaqualand_stones_01_b"),
		TEXT("/Game/HighResArt/Models/RuinedStones/namaqualand_stones_01_2k/StaticMeshes/namaqualand_stones_01_c.namaqualand_stones_01_c"),
		TEXT("/Game/HighResArt/Models/RuinedStones/namaqualand_stones_01_2k/StaticMeshes/namaqualand_stones_01_d.namaqualand_stones_01_d")
	};
	for (const TCHAR* Path : RockPaths)
	{
		if (UStaticMesh* Rock = LoadObject<UStaticMesh>(nullptr, Path))
		{
			RuinedRockMeshes.Add(Rock);
		}
	}

	// Cool Gothic Cathedral Mist (matches concept_quarterview_deflect.jpg)
	CathedralFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("CathedralFog"));
	CathedralFog->SetupAttachment(ArenaRoot);
	CathedralFog->SetFogDensity(0.032f);
	CathedralFog->SetFogInscatteringColor(FLinearColor(0.035f, 0.055f, 0.095f));
	CathedralFog->SetFogMaxOpacity(0.86f);
	CathedralFog->SetStartDistance(550.f);

	// M3 ART_DIRECTION.md Filmic Dark-Fantasy Look-Dev PostProcess
	CinematicPostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("CinematicPostProcess"));
	CinematicPostProcess->SetupAttachment(ArenaRoot);
	CinematicPostProcess->bUnbound = true;
	CinematicPostProcess->Settings.bOverride_BloomIntensity = true;
	CinematicPostProcess->Settings.BloomIntensity = 0.72f;
	CinematicPostProcess->Settings.bOverride_BloomThreshold = true;
	CinematicPostProcess->Settings.BloomThreshold = 1.35f;
	CinematicPostProcess->Settings.bOverride_VignetteIntensity = true;
	CinematicPostProcess->Settings.VignetteIntensity = 0.48f;
	CinematicPostProcess->Settings.bOverride_ColorContrast = true;
	CinematicPostProcess->Settings.ColorContrast = FVector4(1.10f, 1.11f, 1.14f, 1.0f);
	CinematicPostProcess->Settings.bOverride_ColorSaturation = true;
	CinematicPostProcess->Settings.ColorSaturation = FVector4(0.94f, 0.96f, 1.04f, 1.0f);
	CinematicPostProcess->Settings.bOverride_ColorGain = true;
	CinematicPostProcess->Settings.ColorGain = FVector4(1.02f, 1.01f, 1.05f, 1.0f);
	CinematicPostProcess->Settings.bOverride_AutoExposureBias = true;
	CinematicPostProcess->Settings.AutoExposureBias = 0.12f;
}

UStaticMeshComponent* AActionArenaEnvironment::AddArenaMesh(const FName& Name, UStaticMesh* Mesh, const FVector& RelLoc, const FVector& RelScale, const FRotator& RelRot, UMaterialInterface* Material, const FLinearColor* OptionalTint, bool bEnableCollision)
{
	if (!Mesh) return nullptr;

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
	Comp->SetStaticMesh(Mesh);
	Comp->SetupAttachment(ArenaRoot);
	Comp->SetRelativeLocation(RelLoc);
	Comp->SetRelativeScale3D(RelScale);
	Comp->SetRelativeRotation(RelRot);
	Comp->SetCollisionEnabled(bEnableCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Comp->RegisterComponent();

	if (Material)
	{
		const int32 NumMats = FMath::Max(1, Comp->GetNumMaterials());
		if (OptionalTint)
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Material, this))
			{
				MID->SetVectorParameterValue(TEXT("TintColor"), *OptionalTint);
				MID->SetVectorParameterValue(TEXT("EmissiveColor"), *OptionalTint);
				for (int32 m = 0; m < NumMats; ++m)
				{
					Comp->SetMaterial(m, MID);
				}
			}
		}
		else
		{
			for (int32 m = 0; m < NumMats; ++m)
			{
				Comp->SetMaterial(m, Material);
			}
		}
	}
	return Comp;
}

void AActionArenaEnvironment::SetupMoodyLevelLighting()
{
	// Crisp Cold Moonlight (defines dark gothic silver rim highlights on armor & statues)
	TArray<AActor*> DirLights;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ADirectionalLight::StaticClass(), DirLights);
	for (AActor* Actor : DirLights)
	{
		if (ADirectionalLight* DL = Cast<ADirectionalLight>(Actor))
		{
			if (UDirectionalLightComponent* Comp = Cast<UDirectionalLightComponent>(DL->GetLightComponent()))
			{
				Comp->SetIntensity(2.4f);
				Comp->SetLightColor(FLinearColor(0.48f, 0.68f, 1.0f));
				DL->SetActorRotation(FRotator(-44.f, -38.f, 0.f));
			}
		}
	}

	TArray<AActor*> SkyLights;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASkyLight::StaticClass(), SkyLights);
	for (AActor* Actor : SkyLights)
	{
		if (ASkyLight* SL = Cast<ASkyLight>(Actor))
		{
			if (USkyLightComponent* Comp = SL->GetLightComponent())
			{
				Comp->SetIntensity(0.42f);
				Comp->SetLightColor(FLinearColor(0.28f, 0.38f, 0.60f));
			}
		}
	}

	// Hide bright green/grey template prototype blocks inside our cathedral arena footprint
	const FVector Center = GetActorLocation();
	TArray<AActor*> StaticActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AStaticMeshActor::StaticClass(), StaticActors);
	for (AActor* Actor : StaticActors)
	{
		if (!Actor) continue;
		const FString Name = Actor->GetName();
		if (Name.Contains(TEXT("Floor")) || Name.Contains(TEXT("Plane"))) continue;
		if (FVector::Dist2D(Actor->GetActorLocation(), Center) < 2800.f)
		{
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
		}
	}
}

void AActionArenaEnvironment::BeginPlay()
{
	Super::BeginPlay();

	SetupMoodyLevelLighting();

	// 1. Clean Stylized Dark Obsidian Flagstone Floor (accepts Filling Telegraph Decals cleanly!)
	if (UMaterialInterface* RuntimeStylized = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/NetherworldPolish/Materials/M_StylizedSanctumFloor.M_StylizedSanctumFloor")))
	{
		MatGothicFloor4K = RuntimeStylized;
	}
	AddArenaMesh(TEXT("CathedralMainFloor"), CubeMesh, FVector(0.f, 0.f, -26.f), FVector(38.f, 38.f, 0.5f), FRotator::ZeroRotator, MatGothicFloor4K, nullptr, true);

	UStaticMesh* ArchwayMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/HighResArt/CC0/Arena_StoneArchway/Arena_StoneArchway/StaticMeshes/Arena_StoneArchway.Arena_StoneArchway"));
	UStaticMesh* AbbeyMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/HighResArt/CC0/Arena_RuinedAbbey/Arena_RuinedAbbey/StaticMeshes/Arena_RuinedAbbey.Arena_RuinedAbbey"));
	UStaticMesh* WallTorchMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/HighResArt/CC0/Arena_WallTorch/Arena_WallTorch/StaticMeshes/Arena_WallTorch.Arena_WallTorch"));

	// Phase 2 Visual Tone Unification: override bright ivory CC0 archway/abbey clay with 4K Dark Gothic Stone PBR!
	const FLinearColor DarkGothicStoneTint(0.18f, 0.20f, 0.26f, 1.f);
	const FLinearColor DarkAbbeyTint(0.14f, 0.16f, 0.22f, 1.f);

	// 2. 6 Sculpted Gothic Stone Archways framing the combat ring (dark weathered 4K stone!)
	const int32 NumArches = 6;
	const float ArchRadius = 860.f;
	for (int32 i = 0; i < NumArches; ++i)
	{
		const float AngleRad = FMath::DegreesToRadians((360.f / NumArches) * i + 30.f);
		const FVector Pos(FMath::Cos(AngleRad) * ArchRadius, FMath::Sin(AngleRad) * ArchRadius, 0.f);
		const FVector InwardDir = (-Pos).GetSafeNormal2D();
		const FRotator FaceCenterRot = InwardDir.Rotation();

		if (ArchwayMesh)
		{
			AddArenaMesh(*FString::Printf(TEXT("GothicArch_%d"), i), ArchwayMesh, Pos + FVector(0.f, 0.f, 235.f), FVector(2.8f, 2.8f, 2.8f), FaceCenterRot + FRotator(0.f, 90.f, 0.f), MatGothicPillar4K, &DarkGothicStoneTint, true);
		}

		// Subtle warm medieval stone brazier with RESTRAINED ember light
		const FVector BrazierPos = Pos + InwardDir * 155.f;
		if (MeshStoneBrazier)
		{
			AddArenaMesh(*FString::Printf(TEXT("StoneBrazier_%d"), i), MeshStoneBrazier, BrazierPos, FVector(1.25f, 1.25f, 1.25f), FaceCenterRot, nullptr, nullptr, true);
		}
		if (WallTorchMesh)
		{
			AddArenaMesh(*FString::Printf(TEXT("WallTorch_%d"), i), WallTorchMesh, Pos + InwardDir * 85.f + FVector(0.f, 0.f, 195.f), FVector(0.65f, 0.65f, 0.65f), FaceCenterRot, MatGothicPillar4K, &DarkAbbeyTint, false);
		}

		UPointLightComponent* Torch = NewObject<UPointLightComponent>(this, *FString::Printf(TEXT("TorchLight_%d"), i));
		Torch->SetupAttachment(ArenaRoot);
		Torch->SetRelativeLocation(BrazierPos + FVector(0.f, 0.f, 95.f));
		Torch->SetLightColor(FLinearColor(1.0f, 0.48f, 0.14f));
		const float BaseInt = 11500.f; // 1/5th of before -> dark moody pockets of warm firelight!
		Torch->SetIntensity(BaseInt);
		Torch->SetAttenuationRadius(620.f);
		Torch->SetCastShadows(i % 2 == 0);
		Torch->RegisterComponent();

		TorchLights.Add(Torch);
		TorchBaseIntensities.Add(BaseInt);

		// Scatter High-Poly Ruined Rubble Stones around archway bases
		if (RuinedRockMeshes.Num() > 0)
		{
			UStaticMesh* RockMesh = RuinedRockMeshes[i % RuinedRockMeshes.Num()];
			const FVector SideOffset(-InwardDir.Y * 180.f, InwardDir.X * 180.f, 0.f);
			AddArenaMesh(*FString::Printf(TEXT("RuinedRock_%d"), i), RockMesh, Pos + SideOffset, FVector(1.35f + (i % 3) * 0.3f), FRotator(0.f, i * 63.f, 0.f), nullptr, nullptr, false);
		}
	}

	// 3. 2 Massive Ruined Gothic Abbey backdrops unified to dark gothic 4K stone
	if (AbbeyMesh)
	{
		AddArenaMesh(TEXT("RuinedAbbey_North"), AbbeyMesh, FVector(1080.f, -620.f, 360.f), FVector(4.4f, 4.4f, 4.4f), FRotator(0.f, 135.f, 0.f), MatGothicPillar4K, &DarkAbbeyTint, false);
		AddArenaMesh(TEXT("RuinedAbbey_East"), AbbeyMesh, FVector(-620.f, 1080.f, 360.f), FVector(4.2f, 4.2f, 4.2f), FRotator(0.f, -45.f, 0.f), MatGothicPillar4K, &DarkAbbeyTint, false);
	}

	// Phase 2 Audio: Play subtle dark gothic cathedral wind & torch ambience
	if (USoundBase* AmbSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/HighResArt/Audio/SFX_CathedralAmbience.SFX_CathedralAmbience")))
	{
		UGameplayStatics::SpawnSound2D(GetWorld(), AmbSfx, 0.35f, 1.0f, 0.f, nullptr, false, false);
	}

	// 4. 4 High-Poly Nanite Gothic Statues standing guard
	if (MeshGothicStatue)
	{
		for (int32 s = 0; s < 4; ++s)
		{
			const float Ang = FMath::DegreesToRadians(90.f * s + 45.f);
			const FVector StatuePos(FMath::Cos(Ang) * 740.f, FMath::Sin(Ang) * 740.f, 0.f);
			const FRotator LookIn = (-StatuePos).GetSafeNormal2D().Rotation() + FRotator(0.f, -90.f, 0.f);
			AddArenaMesh(*FString::Printf(TEXT("GothicStatue_%d"), s), MeshGothicStatue, StatuePos, FVector(2.0f, 2.0f, 2.0f), LookIn, nullptr, nullptr, true);
		}
	}

	// Subtle cool blue moonlight key light centered on the boss fight
	UPointLightComponent* MoonPool = NewObject<UPointLightComponent>(this, TEXT("ArenaMoonPool"));
	MoonPool->SetupAttachment(ArenaRoot);
	MoonPool->SetRelativeLocation(FVector(0.f, 0.f, 680.f));
	MoonPool->SetLightColor(FLinearColor(0.55f, 0.74f, 1.0f));
	MoonPool->SetIntensity(26000.f);
	MoonPool->SetAttenuationRadius(1500.f);
	MoonPool->SetCastShadows(false);
	MoonPool->RegisterComponent();

	// HD-2D Mode: Octopath-style Tilt-Shift Miniature Diorama Bokeh DoF + Enhanced Bloom & Warmth
	if (UActionHD2DSpriteComponent::IsHD2DModeActive() && CinematicPostProcess)
	{
		CinematicPostProcess->Settings.bOverride_DepthOfFieldFstop = true;
		CinematicPostProcess->Settings.DepthOfFieldFstop = 2.0f;
		CinematicPostProcess->Settings.bOverride_DepthOfFieldSensorWidth = true;
		CinematicPostProcess->Settings.DepthOfFieldSensorWidth = 36.f;
		CinematicPostProcess->Settings.bOverride_DepthOfFieldFocalDistance = true;
		CinematicPostProcess->Settings.DepthOfFieldFocalDistance = 1560.f;
		CinematicPostProcess->Settings.BloomIntensity = 0.78f;
		CinematicPostProcess->Settings.BloomThreshold = 1.30f;
		CinematicPostProcess->Settings.VignetteIntensity = 0.56f;
		CinematicPostProcess->Settings.ColorSaturation = FVector4(1.04f, 1.03f, 1.06f, 1.0f);
		CinematicPostProcess->Settings.ColorContrast = FVector4(1.10f, 1.10f, 1.12f, 1.0f);
	}
}

void AActionArenaEnvironment::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float T = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < TorchLights.Num(); ++i)
	{
		if (TorchLights[i])
		{
			const float Flicker = 1.0f + 0.16f * FMath::Sin(T * 8.2f + i * 1.9f) + 0.08f * FMath::Sin(T * 19.1f + i * 3.1f);
			TorchLights[i]->SetIntensity(TorchBaseIntensities[i] * Flicker);
		}
	}

	// Keep HD-2D Tilt-Shift Depth of Field razor-focused on the fighting characters while blurring foreground & background arches!
	if (UActionHD2DSpriteComponent::IsHD2DModeActive() && CinematicPostProcess)
	{
		if (APlayerCameraManager* CamMgr = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0))
		{
			const FVector CamLoc = CamMgr->GetCameraLocation();
			FVector FocusTarget = GetActorLocation();
			if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
			{
				FocusTarget = PlayerPawn->GetActorLocation();
				if (AActor* Boss = UGameplayStatics::GetActorOfClass(GetWorld(), AActionBossCharacter::StaticClass()))
				{
					FocusTarget = FMath::Lerp(FocusTarget, Boss->GetActorLocation(), 0.45f);
				}
			}
			const float TargetDist = FVector::Dist(CamLoc, FocusTarget);
			CinematicPostProcess->Settings.DepthOfFieldFocalDistance = FMath::FInterpTo(
				CinematicPostProcess->Settings.DepthOfFieldFocalDistance,
				TargetDist,
				DeltaTime,
				8.f
			);
		}
	}
}
