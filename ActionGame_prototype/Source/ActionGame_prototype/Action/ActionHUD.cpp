#include "Action/ActionHUD.h"
#include "Action/ActionBossCharacter.h"
#include "ActionGame_prototypeCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"

void AActionHUD::DrawBar(float X, float Y, float W, float H, float Ratio, FLinearColor FillColor, FLinearColor BgColor, const FString& Label)
{
	const float Clamped = FMath::Clamp(Ratio, 0.f, 1.f);
	// Tarnished metallic outer trim
	DrawRect(BgColor, X - 2.f, Y - 2.f, W + 4.f, H + 4.f);
	// Dark recessed obsidian trough
	DrawRect(FLinearColor(0.03f, 0.032f, 0.045f, 0.94f), X, Y, W, H);
	if (Clamped > 0.f)
	{
		const float FillW = W * Clamped;
		DrawRect(FillColor, X, Y, FillW, H);
		// Subtle top highlight bevel for polished metallic UI feel
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.16f), X, Y, FillW, FMath::Max(2.f, H * 0.28f));
	}
	if (!Label.IsEmpty())
	{
		DrawText(Label, FLinearColor(0.96f, 0.94f, 0.88f), X + 8.f, Y + 1.f, GEngine ? GEngine->GetSmallFont() : nullptr, 1.0f, false);
	}
}

void AActionHUD::DrawHUD()
{
	Super::DrawHUD();

	// Phase 2: UActionCombatWidget (UMG) now renders the primary dark-fantasy HUD;
	// keep AHUD clean so we don't draw duplicate bars on top of the UMG widget.
	return;

	if (!Canvas || !GEngine)
	{
		return;
	}

	UFont* Font = GEngine->GetMediumFont();
	UFont* SmallFont = GEngine->GetSmallFont();
	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;

	const FLinearColor GoldTrim(0.62f, 0.48f, 0.22f, 0.92f);
	const FLinearColor PanelBg(0.035f, 0.038f, 0.052f, 0.82f);

	AActionGame_prototypeCharacter* Player = Cast<AActionGame_prototypeCharacter>(GetOwningPawn());
	AActionBossCharacter* Boss = Cast<AActionBossCharacter>(UGameplayStatics::GetActorOfClass(GetWorld(), AActionBossCharacter::StaticClass()));

	// ========================================================================
	// 1. TOP-CENTER: Ornate Dark-Fantasy Boss Frame (per concept_quarterview_deflect.jpg)
	// ========================================================================
	if (Boss)
	{
		const float BossBarW = FMath::Min(540.f, W * 0.46f);
		const float BossX = (W - BossBarW) * 0.5f;
		const float BossY = 34.f;

		// Ornate dark backing plate with gold corner accents
		DrawRect(PanelBg, BossX - 14.f, BossY - 26.f, BossBarW + 28.f, 76.f);
		DrawRect(GoldTrim, BossX - 14.f, BossY - 26.f, BossBarW + 28.f, 2.f);
		DrawRect(GoldTrim, BossX - 14.f, BossY + 48.f, BossBarW + 28.f, 2.f);

		const FString BossTitle = Boss->IsDead()
			? TEXT("GREATSWORD KNIGHT  -  VANQUISHED")
			: TEXT("GREATSWORD KNIGHT");
		DrawText(BossTitle, FLinearColor(0.94f, 0.87f, 0.72f), BossX + BossBarW * 0.5f - 85.f, BossY - 22.f, Font, 1.0f, false);

		// Boss HP (Deep Crimson)
		const float HpRatio = Boss->GetMaxHealth() > 0.f ? Boss->GetHealth() / Boss->GetMaxHealth() : 0.f;
		DrawBar(BossX, BossY, BossBarW, 18.f, HpRatio, FLinearColor(0.76f, 0.11f, 0.13f), GoldTrim,
			FString::Printf(TEXT("HP  %.0f / %.0f"), Boss->GetHealth(), Boss->GetMaxHealth()));

		// Boss Posture (Molten Gold)
		const float PostureRatio = Boss->GetMaxPosture() > 0.f ? Boss->GetPosture() / Boss->GetMaxPosture() : 0.f;
		const FLinearColor PostureColor = Boss->IsPostureBroken() ? FLinearColor(1.f, 0.48f, 0.05f) : FLinearColor(0.98f, 0.76f, 0.14f);
		DrawBar(BossX, BossY + 24.f, BossBarW, 14.f, PostureRatio, PostureColor, GoldTrim,
			FString::Printf(TEXT("POSTURE  %.0f%%"), PostureRatio * 100.f));

		// Telegraph / Execute Prompt directly under boss bar
		if (Boss->IsPostureBroken())
		{
			DrawText(TEXT(">>>  POSTURE BROKEN!  PRESS [F] TO EXECUTE  <<<"), FLinearColor(1.f, 0.84f, 0.12f), BossX + 52.f, BossY + 56.f, Font, 1.15f, false);
		}
		else if (Boss->CurrentPhase == EBossActionPhase::WindUp || Boss->CurrentPhase == EBossActionPhase::Active)
		{
			if (Boss->CurrentPattern == EBossAttackPattern::RedThrust)
			{
				DrawText(TEXT("!!  UNBLOCKABLE RED THRUST  -  [SPACE] SHADOW STEP  !!"), FLinearColor(1.f, 0.18f, 0.18f), BossX + 22.f, BossY + 56.f, Font, 1.1f, false);
			}
			else if (Boss->CurrentPattern == EBossAttackPattern::SlowOverhead)
			{
				DrawText(TEXT("[OVERHEAD SLAM]  [RMB] DEFLECT"), FLinearColor(1.f, 0.90f, 0.58f), BossX + 120.f, BossY + 56.f, Font, 1.0f, false);
			}
			else if (Boss->CurrentPattern == EBossAttackPattern::FastDoubleSlash)
			{
				DrawText(TEXT("[DOUBLE SLASH]  DOUBLE [RMB] DEFLECT"), FLinearColor(0.86f, 0.94f, 1.f), BossX + 100.f, BossY + 56.f, Font, 1.0f, false);
			}
		}
	}

	// ========================================================================
	// 2. BOTTOM-LEFT: Sleek Dark-Fantasy Player Bars + 5 Square Skill Slots
	// ========================================================================
	if (Player)
	{
		const float BaseX = 28.f;
		const float BaseY = H - 154.f;
		const float BarW = 280.f;

		DrawRect(PanelBg, BaseX - 12.f, BaseY - 28.f, BarW + 24.f, 162.f);
		DrawRect(GoldTrim, BaseX - 12.f, BaseY - 28.f, BarW + 24.f, 2.f);

		FString StatusTag = TEXT("EXECUTIONER");
		if (Player->IsDowned()) StatusTag += TEXT("  [DOWNED]");
		else if (Player->bIsResonanceActive) StatusTag += TEXT("  [RESONANCE ACTIVE]");
		else if (Player->bPostDeflectEmpowered) StatusTag += TEXT("  [Q EMPOWERED]");
		else if (Player->bIsDeflecting) StatusTag += TEXT("  [DEFLECT]");
		else if (Player->bIsGuarding) StatusTag += TEXT("  [GUARD]");
		DrawText(StatusTag, FLinearColor(0.92f, 0.88f, 0.78f), BaseX, BaseY - 22.f, SmallFont, 1.05f, false);

		DrawBar(BaseX, BaseY, BarW, 16.f, Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth()),
			FLinearColor(0.82f, 0.16f, 0.18f), GoldTrim,
			FString::Printf(TEXT("HP  %.0f / %.0f"), Player->GetHealth(), Player->GetMaxHealth()));

		DrawBar(BaseX, BaseY + 22.f, BarW, 13.f, Player->GetPosture() / FMath::Max(1.f, Player->GetMaxPosture()),
			FLinearColor(0.98f, 0.76f, 0.14f), GoldTrim,
			FString::Printf(TEXT("POSTURE  %.0f%%"), Player->GetPosture()));

		DrawBar(BaseX, BaseY + 41.f, BarW, 13.f, Player->GetSoul() / FMath::Max(1.f, Player->GetMaxSoul()),
			FLinearColor(0.18f, 0.78f, 1.f), GoldTrim,
			FString::Printf(TEXT("SOUL  %.0f / %.0f"), Player->GetSoul(), Player->GetMaxSoul()));

		// 5 Crisp Square Skill Slots: [SPACE] [Q] [E] [R] [F]
		struct FSlotInfo { FString Key; FString Name; float Cd; bool bHighlight; FLinearColor Accent; };
		const TArray<FSlotInfo> Slots = {
			{ TEXT("SPC"), TEXT("STEP"), Player->GetCooldownRemaining("QuickStep"), false, FLinearColor(0.2f, 0.85f, 1.f) },
			{ TEXT("Q"),   TEXT("RUSH"), Player->GetCooldownRemaining("ShadowRush"), Player->bPostDeflectEmpowered, FLinearColor(0.2f, 0.9f, 1.f) },
			{ TEXT("E"),   TEXT("HOOK"), Player->GetCooldownRemaining("AbyssalHook"), false, FLinearColor(0.75f, 0.35f, 1.f) },
			{ TEXT("R"),   TEXT("RESN"), Player->GetCooldownRemaining("Resonance"), Player->GetSoul() >= 100.f, FLinearColor(1.f, 0.82f, 0.15f) },
			{ TEXT("F"),   TEXT("EXEC"), 0.f, Boss && Boss->IsPostureBroken(), FLinearColor(1.f, 0.65f, 0.08f) }
		};

		const float SlotSize = 50.f;
		const float SlotGap = 7.f;
		const float SlotY = BaseY + 66.f;
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			const float SX = BaseX + i * (SlotSize + SlotGap);
			const FLinearColor BorderCol = Slots[i].bHighlight ? Slots[i].Accent : GoldTrim;
			DrawRect(BorderCol, SX - 2.f, SlotY - 2.f, SlotSize + 4.f, SlotSize + 4.f);
			DrawRect(FLinearColor(0.05f, 0.055f, 0.075f, 0.94f), SX, SlotY, SlotSize, SlotSize);

			if (Slots[i].Cd > 0.f)
			{
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f), SX, SlotY, SlotSize, SlotSize);
				DrawText(FString::Printf(TEXT("%.1f"), Slots[i].Cd), FLinearColor(0.95f, 0.7f, 0.4f), SX + 12.f, SlotY + 17.f, SmallFont, 1.1f, false);
			}
			else
			{
				DrawRect(FLinearColor(Slots[i].Accent.R, Slots[i].Accent.G, Slots[i].Accent.B, Slots[i].bHighlight ? 0.32f : 0.12f), SX, SlotY, SlotSize, SlotSize);
				DrawText(Slots[i].Name, Slots[i].Accent, SX + 8.f, SlotY + 19.f, SmallFont, 0.92f, false);
			}

			DrawText(Slots[i].Key, FLinearColor(0.95f, 0.92f, 0.84f), SX + 4.f, SlotY + 2.f, SmallFont, 0.85f, false);
		}

		// Ally Revive bar
		if (Player->ReviveProgress > 0.f)
		{
			DrawBar(W * 0.5f - 140.f, H * 0.64f, 280.f, 18.f, Player->ReviveProgress,
				FLinearColor(0.25f, 1.f, 0.45f), GoldTrim, TEXT("REVIVING ALLY... (Hold [F])"));
		}

		// Floating Center Feedback Toast
		if (!Player->LastFeedbackText.IsEmpty() && GetWorld()->GetTimeSeconds() < Player->FeedbackExpireTime)
		{
			DrawText(Player->LastFeedbackText, FLinearColor(0.f, 0.f, 0.f, 0.75f), W * 0.5f - 168.f, H * 0.31f + 2.f, Font, 1.25f, false);
			DrawText(Player->LastFeedbackText, Player->LastFeedbackColor, W * 0.5f - 170.f, H * 0.31f, Font, 1.25f, false);
		}
	}

	// ========================================================================
	// 3. MINIMAL SLEEK FOOTER CONTROL HINT (keeps 3D Gothic Arena unobstructed)
	// ========================================================================
	const FString Footer = TEXT("WASD Move  |  LMB Combo  |  RMB Deflect  |  SPACE Step  |  Q Rush  |  E Hook  |  R Resonance  |  F Execute");
	DrawRect(FLinearColor(0.025f, 0.028f, 0.04f, 0.62f), W - 620.f, H - 30.f, 600.f, 22.f);
	DrawText(Footer, FLinearColor(0.75f, 0.74f, 0.70f), W - 610.f, H - 27.f, SmallFont, 0.90f, false);
}
