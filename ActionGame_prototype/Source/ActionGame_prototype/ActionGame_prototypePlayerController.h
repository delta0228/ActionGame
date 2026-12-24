#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ActionGame_prototypePlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;
class UActionCombatWidget;

/**
 * Isometric Action PlayerController:
 * Enables visible mouse cursor and provides ground-plane cursor projection for Rotation Assist.
 */
UCLASS(abstract)
class AActionGame_prototypePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Projects mouse cursor onto the player's horizontal plane for crisp isometric aiming. */
	UFUNCTION(BlueprintPure, Category = "Input|Isometric")
	bool GetMouseWorldLocation(FVector& OutWorldLocation) const;

protected:
	UPROPERTY(EditAnywhere, Category ="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** Phase 2 UMG Combat HUD Widget (Blueprintable base for WBP_CombatHUD) */
	UPROPERTY(EditAnywhere, Category="UI")
	TSubclassOf<UActionCombatWidget> CombatWidgetClass;

	UPROPERTY()
	TObjectPtr<UActionCombatWidget> CombatWidgetInstance;

	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	bool ShouldUseTouchControls() const;
};
