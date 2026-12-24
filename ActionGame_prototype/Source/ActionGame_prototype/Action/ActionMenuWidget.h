#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ActionGame_prototypeCharacter.h"
#include "ActionMenuWidget.generated.h"

class UCanvasPanel;
class UBorder;
class UButton;
class UTextBlock;
class AActionStageManager;

UENUM(BlueprintType)
enum class EActionMenuScreen : uint8
{
	Hidden,
	Title,
	Victory,
	Defeat
};

/**
 * M4 Title / Class Selection / Victory Ending / Defeat Overlay Widget.
 * Allows selecting Executioner, Abyssal Hunter, or Covenant Priest and launching
 * Stage 1 Campaign, Boss Rush (All 3 Bosses), or Combat Gym.
 */
UCLASS(Blueprintable)
class ACTIONGAME_PROTOTYPE_API UActionMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowTitleScreen(AActionStageManager* InManager);
	void ShowVictoryScreen(AActionStageManager* InManager, float ClearTimeSec, int32 Deflects, int32 Executions, const FString& ClassName);
	void ShowDefeatScreen(AActionStageManager* InManager);
	void HideMenu();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	UButton* MakeStyledButton(UCanvasPanel* Parent, const FVector2D& Pos, const FVector2D& Size, const FString& Label, const FLinearColor& BgColor, UTextBlock*& OutText);

	UFUNCTION() void OnSelectExecutioner();
	UFUNCTION() void OnSelectHunter();
	UFUNCTION() void OnSelectPriest();
	UFUNCTION() void OnStartCampaignClicked();
	UFUNCTION() void OnStartBossRushClicked();
	UFUNCTION() void OnOpenCombatGymClicked();
	UFUNCTION() void OnRetryOrRestartClicked();

	void RefreshClassHighlight();

	UPROPERTY()
	TWeakObjectPtr<AActionStageManager> StageManager;

	EActionPlayerClass SelectedClass = EActionPlayerClass::Executioner;

	UPROPERTY() TObjectPtr<UBorder> BackdropPanel;
	UPROPERTY() TObjectPtr<UTextBlock> TitleHeaderText;
	UPROPERTY() TObjectPtr<UTextBlock> SubtitleStatsText;

	UPROPERTY() TObjectPtr<UButton> BtnClassExec;
	UPROPERTY() TObjectPtr<UButton> BtnClassHunter;
	UPROPERTY() TObjectPtr<UButton> BtnClassPriest;
	UPROPERTY() TObjectPtr<UTextBlock> TxtClassDesc;

	UPROPERTY() TObjectPtr<UButton> BtnStartCampaign;
	UPROPERTY() TObjectPtr<UButton> BtnStartBossRush;
	UPROPERTY() TObjectPtr<UButton> BtnOpenGym;
	UPROPERTY() TObjectPtr<UButton> BtnRetry;
};
