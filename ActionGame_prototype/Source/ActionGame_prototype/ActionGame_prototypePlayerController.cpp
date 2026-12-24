#include "ActionGame_prototypePlayerController.h"
#include "Action/ActionCombatWidget.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "ActionGame_prototype.h"
#include "Widgets/Input/SVirtualJoystick.h"

void AActionGame_prototypePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalPlayerController())
	{
		// Isometric cursor always visible for cursor-aimed attacks & skills
		bShowMouseCursor = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);

		// Spawn Phase 2 UMG Combat HUD Widget (smooth ghost bars, shaking posture, skill cards)
		UClass* WidgetCls = CombatWidgetClass ? CombatWidgetClass.Get() : UActionCombatWidget::StaticClass();
		if (WidgetCls)
		{
			CombatWidgetInstance = CreateWidget<UActionCombatWidget>(this, WidgetCls);
			if (CombatWidgetInstance)
			{
				CombatWidgetInstance->AddToViewport(10);
			}
		}

		if (ShouldUseTouchControls() && MobileControlsWidgetClass)
		{
			MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);
			if (MobileControlsWidget)
			{
				MobileControlsWidget->AddToPlayerScreen(0);
			}
		}
	}
}

void AActionGame_prototypePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (IsLocalPlayerController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				if (CurrentContext)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}

			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					if (CurrentContext)
					{
						Subsystem->AddMappingContext(CurrentContext, 0);
					}
				}
			}
		}
	}
}

bool AActionGame_prototypePlayerController::ShouldUseTouchControls() const
{
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

bool AActionGame_prototypePlayerController::GetMouseWorldLocation(FVector& OutWorldLocation) const
{
	FVector WorldOrigin, WorldDir;
	if (!DeprojectMousePositionToWorld(WorldOrigin, WorldDir))
	{
		return false;
	}

	const float PlaneZ = GetPawn() ? GetPawn()->GetActorLocation().Z : 0.f;
	if (FMath::IsNearlyZero(WorldDir.Z))
	{
		return false;
	}

	const float T = (PlaneZ - WorldOrigin.Z) / WorldDir.Z;
	if (T <= 0.f)
	{
		return false;
	}

	OutWorldLocation = WorldOrigin + WorldDir * T;
	return true;
}
