#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ActionHUD.generated.h"

/**
 * High-contrast dark-fantasy prototype HUD (per SOUND_AND_GAMEFEEL.md visibility rules).
 * Renders Boss HP/Posture/Pattern telegraph, Player HP/Posture/Soul, Cooldowns, Revive bar, and Controls.
 */
UCLASS()
class ACTIONGAME_PROTOTYPE_API AActionHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	void DrawBar(float X, float Y, float W, float H, float Ratio, FLinearColor FillColor, FLinearColor BgColor, const FString& Label);
};
