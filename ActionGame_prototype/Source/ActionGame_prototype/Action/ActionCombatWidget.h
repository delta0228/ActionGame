#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ActionCombatWidget.generated.h"

class UCanvasPanel;
class UBorder;
class UProgressBar;
class UTextBlock;

/**
 * Phase 2 UMG Combat HUD Widget (Blueprintable base for WBP_CombatHUD).
 * Features:
 * - Smoothly interpolated Boss HP Ghost/Lag damage bar (Souls/Sekiro style)
 * - Dynamic Posture bar shake on impact & pulsing Gold Execute alert at 100%
 * - Crimson danger banner on Boss Red Thrust
 * - Player Executioner HP / Posture / Soul bars + 5 Skill Cards with live cooldowns
 */
UCLASS(Blueprintable)
class ACTIONGAME_PROTOTYPE_API UActionCombatWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UBorder* CreateFramedPanel(UCanvasPanel* Root, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Pos, const FVector2D& Size, const FLinearColor& BgColor, const FLinearColor& BorderColor);
	UProgressBar* CreateStyledBar(UCanvasPanel* Parent, const FVector2D& Pos, const FVector2D& Size, const FLinearColor& FillColor, const FLinearColor& BgColor);
	UTextBlock* CreateStyledText(UCanvasPanel* Parent, const FVector2D& Pos, const FVector2D& Size, int32 FontSize, const FLinearColor& Color, ETextJustify::Type Justify = ETextJustify::Left);

	// Boss UI Elements
	UPROPERTY()
	TObjectPtr<UBorder> BossContainer;

	UPROPERTY()
	TObjectPtr<UTextBlock> BossNameText;

	UPROPERTY()
	TObjectPtr<UProgressBar> BossHPGhostBar;

	UPROPERTY()
	TObjectPtr<UProgressBar> BossHPBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> BossHPText;

	UPROPERTY()
	TObjectPtr<UProgressBar> BossPostureBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> BossPostureText;

	UPROPERTY()
	TObjectPtr<UTextBlock> BossAlertText;

	// Player UI Elements
	UPROPERTY()
	TObjectPtr<UTextBlock> PlayerStatusText;

	UPROPERTY()
	TObjectPtr<UProgressBar> PlayerHPBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> PlayerHPText;

	UPROPERTY()
	TObjectPtr<UProgressBar> PlayerPostureBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> PlayerPostureText;

	UPROPERTY()
	TObjectPtr<UProgressBar> PlayerSoulBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> PlayerSoulText;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> SkillSlotBorders;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> SkillSlotLabels;

	UPROPERTY()
	TObjectPtr<UTextBlock> CenterFeedbackText;

	// M2 Co-op Ally Status & Revive HUD Elements (auto-shown when 2+ players are in session)
	UPROPERTY()
	TObjectPtr<UBorder> AllyContainer;

	UPROPERTY()
	TObjectPtr<UTextBlock> AllyNameText;

	UPROPERTY()
	TObjectPtr<UProgressBar> AllyHPBar;

	UPROPERTY()
	TObjectPtr<UProgressBar> AllyReviveBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> AllyStatusText;

	// M4 Stage Objective Tracker Banner (auto-hidden when empty)
	UPROPERTY()
	TObjectPtr<UTextBlock> StageObjectiveText;

public:
	UFUNCTION(BlueprintCallable, Category = "Combat|UI")
	void SetStageObjectiveText(const FString& InObjectiveText);

	/** Netherworld Covenant style World-to-Screen Floating Combat Popup (Damage, DEFLECT!, POSTURE BREAK!, DODGE!). */
	static void SpawnFloatingCombatText(UWorld* World, const FVector& WorldLocation, const FString& Text, const FLinearColor& Color, float FontScale = 1.0f);

	void AddFloatingTextInternal(const FVector& WorldLocation, const FString& Text, const FLinearColor& Color, float FontScale);

protected:
	struct FFloatingCombatPopup
	{
		TWeakObjectPtr<UTextBlock> Label;
		FVector WorldOrigin = FVector::ZeroVector;
		FLinearColor BaseColor = FLinearColor::White;
		float Elapsed = 0.f;
		float Duration = 0.85f;
		float HorizontalJitter = 0.f;
		float PeakScale = 1.25f;
	};

	UPROPERTY()
	TObjectPtr<UCanvasPanel> FloatingTextLayer;

	TArray<FFloatingCombatPopup> ActivePopups;

	// Smooth trailing animation state
	float DisplayedBossHPRatio = 1.f;
	float DisplayedBossPostureRatio = 0.f;
	float LastBossPosture = 0.f;
	float PostureShakeTimer = 0.f;
};
