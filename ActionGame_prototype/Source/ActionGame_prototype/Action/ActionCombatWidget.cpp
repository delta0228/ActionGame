#include "Action/ActionCombatWidget.h"
#include "Action/ActionBossCharacter.h"
#include "ActionGame_prototypeCharacter.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"

UBorder* UActionCombatWidget::CreateFramedPanel(UCanvasPanel* Root, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Pos, const FVector2D& Size, const FLinearColor& BgColor, const FLinearColor& BorderColor)
{
	UBorder* Outer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Outer->SetBrushColor(BorderColor);
	Outer->SetPadding(FMargin(2.f));

	UBorder* Inner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Inner->SetBrushColor(BgColor);
	Inner->SetPadding(FMargin(0.f));
	Outer->SetContent(Inner);

	if (UCanvasPanelSlot* CanvasSlot = Root->AddChildToCanvas(Outer))
	{
		CanvasSlot->SetAnchors(Anchors);
		CanvasSlot->SetAlignment(Alignment);
		CanvasSlot->SetPosition(Pos);
		CanvasSlot->SetSize(Size);
	}
	return Inner;
}

UProgressBar* UActionCombatWidget::CreateStyledBar(UCanvasPanel* Parent, const FVector2D& Pos, const FVector2D& Size, const FLinearColor& FillColor, const FLinearColor& BgColor)
{
	UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	Bar->SetFillColorAndOpacity(FillColor);
	Bar->SetPercent(1.f);

	FProgressBarStyle Style = Bar->GetWidgetStyle();
	Style.BackgroundImage.TintColor = FSlateColor(BgColor);
	Style.BackgroundImage.DrawAs = ESlateBrushDrawType::Box;
	Style.FillImage.TintColor = FSlateColor(FLinearColor::White);
	Style.FillImage.DrawAs = ESlateBrushDrawType::Box;
	Bar->SetWidgetStyle(Style);

	if (UCanvasPanelSlot* CanvasSlot = Parent->AddChildToCanvas(Bar))
	{
		CanvasSlot->SetPosition(Pos);
		CanvasSlot->SetSize(Size);
	}
	return Bar;
}

UTextBlock* UActionCombatWidget::CreateStyledText(UCanvasPanel* Parent, const FVector2D& Pos, const FVector2D& Size, int32 FontSize, const FLinearColor& Color, ETextJustify::Type Justify)
{
	UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Txt->SetColorAndOpacity(FSlateColor(Color));
	Txt->SetJustification(Justify);
	Txt->SetShadowOffset(FVector2D(1.5f, 1.5f));
	Txt->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.85f));
	FSlateFontInfo FontInfo = FCoreStyle::GetDefaultFontStyle("Bold", FontSize);
	Txt->SetFont(FontInfo);

	if (UCanvasPanelSlot* CanvasSlot = Parent->AddChildToCanvas(Txt))
	{
		CanvasSlot->SetPosition(Pos);
		CanvasSlot->SetSize(Size);
	}
	return Txt;
}

TSharedRef<SWidget> UActionCombatWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDRoot"));
		WidgetTree->RootWidget = Root;

		const FLinearColor GoldTrim(0.68f, 0.52f, 0.22f, 0.95f);
		const FLinearColor DarkBg(0.03f, 0.035f, 0.05f, 0.86f);
		const FLinearColor BarTrough(0.06f, 0.065f, 0.09f, 0.95f);

		// ====================================================================
		// 1. TOP-CENTER: Boss Ornate Frame (Dual-layer Ghost HP + Shaking Posture)
		// ====================================================================
		BossContainer = CreateFramedPanel(Root, FAnchors(0.5f, 0.f, 0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 22.f), FVector2D(560.f, 88.f), DarkBg, GoldTrim);
		UCanvasPanel* BossCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
		BossContainer->SetContent(BossCanvas);

		BossNameText = CreateStyledText(BossCanvas, FVector2D(0.f, 6.f), FVector2D(556.f, 24.f), 14, FLinearColor(0.96f, 0.89f, 0.72f), ETextJustify::Center);
		BossNameText->SetText(FText::FromString(TEXT("GREATSWORD KNIGHT")));

		// Trailing ghost damage bar underneath real crimson HP bar
		BossHPGhostBar = CreateStyledBar(BossCanvas, FVector2D(18.f, 34.f), FVector2D(520.f, 18.f), FLinearColor(0.95f, 0.85f, 0.55f, 0.85f), BarTrough);
		BossHPBar = CreateStyledBar(BossCanvas, FVector2D(18.f, 34.f), FVector2D(520.f, 18.f), FLinearColor(0.78f, 0.11f, 0.13f, 1.f), FLinearColor(0.f, 0.f, 0.f, 0.f));
		BossHPText = CreateStyledText(BossCanvas, FVector2D(26.f, 35.f), FVector2D(260.f, 18.f), 10, FLinearColor::White, ETextJustify::Left);

		BossPostureBar = CreateStyledBar(BossCanvas, FVector2D(18.f, 58.f), FVector2D(520.f, 14.f), FLinearColor(0.98f, 0.76f, 0.12f, 1.f), BarTrough);
		BossPostureText = CreateStyledText(BossCanvas, FVector2D(26.f, 58.f), FVector2D(260.f, 16.f), 9, FLinearColor(0.98f, 0.96f, 0.90f), ETextJustify::Left);

		// Boss Pattern / Execute Danger Banner directly below Boss Frame
		BossAlertText = CreateStyledText(Root, FVector2D(0.f, 118.f), FVector2D(760.f, 32.f), 15, FLinearColor(1.f, 0.85f, 0.15f), ETextJustify::Center);
		if (UCanvasPanelSlot* AlertSlot = Cast<UCanvasPanelSlot>(BossAlertText->Slot))
		{
			AlertSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
			AlertSlot->SetAlignment(FVector2D(0.5f, 0.f));
			AlertSlot->SetPosition(FVector2D(0.f, 118.f));
		}

		// ====================================================================
		// 2. BOTTOM-LEFT: Executioner Frame + 5 Skill Cards
		// ====================================================================
		UBorder* PlayerFrame = CreateFramedPanel(Root, FAnchors(0.f, 1.f, 0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(24.f, -24.f), FVector2D(326.f, 174.f), DarkBg, GoldTrim);
		UCanvasPanel* PlayerCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
		PlayerFrame->SetContent(PlayerCanvas);

		PlayerStatusText = CreateStyledText(PlayerCanvas, FVector2D(12.f, 7.f), FVector2D(300.f, 20.f), 11, FLinearColor(0.94f, 0.88f, 0.76f), ETextJustify::Left);
		PlayerStatusText->SetText(FText::FromString(TEXT("EXECUTIONER")));

		PlayerHPBar = CreateStyledBar(PlayerCanvas, FVector2D(12.f, 30.f), FVector2D(298.f, 16.f), FLinearColor(0.82f, 0.16f, 0.18f, 1.f), BarTrough);
		PlayerHPText = CreateStyledText(PlayerCanvas, FVector2D(18.f, 30.f), FVector2D(200.f, 16.f), 9, FLinearColor::White, ETextJustify::Left);

		PlayerPostureBar = CreateStyledBar(PlayerCanvas, FVector2D(12.f, 52.f), FVector2D(298.f, 13.f), FLinearColor(0.98f, 0.76f, 0.14f, 1.f), BarTrough);
		PlayerPostureText = CreateStyledText(PlayerCanvas, FVector2D(18.f, 51.f), FVector2D(200.f, 15.f), 8, FLinearColor::White, ETextJustify::Left);

		PlayerSoulBar = CreateStyledBar(PlayerCanvas, FVector2D(12.f, 71.f), FVector2D(298.f, 13.f), FLinearColor(0.18f, 0.78f, 1.f, 1.f), BarTrough);
		PlayerSoulText = CreateStyledText(PlayerCanvas, FVector2D(18.f, 70.f), FVector2D(200.f, 15.f), 8, FLinearColor::White, ETextJustify::Left);

		const TArray<FString> Keys = { TEXT("SPC\nSTEP"), TEXT("Q\nRUSH"), TEXT("E\nHOOK"), TEXT("R\nRESN"), TEXT("F\nEXEC") };
		for (int32 i = 0; i < 5; ++i)
		{
			UBorder* SlotOuter = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			SlotOuter->SetBrushColor(GoldTrim);
			SlotOuter->SetPadding(FMargin(1.5f));

			UBorder* SlotInner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			SlotInner->SetBrushColor(FLinearColor(0.05f, 0.06f, 0.085f, 0.95f));
			SlotOuter->SetContent(SlotInner);

			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(FText::FromString(Keys[i]));
			Label->SetJustification(ETextJustify::Center);
			Label->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 9));
			Label->SetColorAndOpacity(FSlateColor(FLinearColor(0.90f, 0.92f, 0.96f)));
			SlotInner->SetContent(Label);

			if (UCanvasPanelSlot* S = PlayerCanvas->AddChildToCanvas(SlotOuter))
			{
				S->SetPosition(FVector2D(12.f + i * 60.f, 98.f));
				S->SetSize(FVector2D(54.f, 58.f));
			}
			SkillSlotBorders.Add(SlotOuter);
			SkillSlotLabels.Add(Label);
		}

		// ====================================================================
		// 3. CENTER FLOATING COMBAT FEEDBACK + BOTTOM-RIGHT MINIMAL CONTROLS
		// ====================================================================
		CenterFeedbackText = CreateStyledText(Root, FVector2D(0.f, -140.f), FVector2D(720.f, 36.f), 17, FLinearColor(1.f, 0.85f, 0.15f), ETextJustify::Center);
		if (UCanvasPanelSlot* FbSlot = Cast<UCanvasPanelSlot>(CenterFeedbackText->Slot))
		{
			FbSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			FbSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			FbSlot->SetPosition(FVector2D(0.f, -135.f));
		}

		UTextBlock* Footer = CreateStyledText(Root, FVector2D(-20.f, -18.f), FVector2D(660.f, 22.f), 9, FLinearColor(0.76f, 0.75f, 0.70f, 0.85f), ETextJustify::Right);
		Footer->SetText(FText::FromString(TEXT("WASD Move  |  LMB Combo  |  RMB Deflect  |  SPACE Step  |  Q Rush  |  E Hook  |  R Resonance  |  F Execute / Revive")));
		if (UCanvasPanelSlot* FootSlot = Cast<UCanvasPanelSlot>(Footer->Slot))
		{
			FootSlot->SetAnchors(FAnchors(1.f, 1.f, 1.f, 1.f));
			FootSlot->SetAlignment(FVector2D(1.f, 1.f));
			FootSlot->SetPosition(FVector2D(-20.f, -14.f));
		}

		// ====================================================================
		// 4. TOP-RIGHT: Co-op Ally Status & 2s Revive Progress (M2 Multiplayer)
		// ====================================================================
		AllyContainer = CreateFramedPanel(Root, FAnchors(1.f, 0.f, 1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-22.f, 22.f), FVector2D(260.f, 78.f), DarkBg, GoldTrim);
		UCanvasPanel* AllyCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
		AllyContainer->SetContent(AllyCanvas);

		AllyNameText = CreateStyledText(AllyCanvas, FVector2D(10.f, 6.f), FVector2D(236.f, 18.f), 10, FLinearColor(0.84f, 0.94f, 1.f), ETextJustify::Left);
		AllyHPBar = CreateStyledBar(AllyCanvas, FVector2D(10.f, 28.f), FVector2D(236.f, 13.f), FLinearColor(0.24f, 0.78f, 0.42f, 1.f), BarTrough);
		AllyReviveBar = CreateStyledBar(AllyCanvas, FVector2D(10.f, 46.f), FVector2D(236.f, 10.f), FLinearColor(1.f, 0.82f, 0.16f, 1.f), BarTrough);
		AllyReviveBar->SetPercent(0.f);
		AllyStatusText = CreateStyledText(AllyCanvas, FVector2D(10.f, 58.f), FVector2D(236.f, 16.f), 8, FLinearColor(1.f, 0.85f, 0.25f), ETextJustify::Left);
		if (UWidget* AllyOuter = AllyContainer->GetParent())
		{
			AllyOuter->SetVisibility(ESlateVisibility::Collapsed);
		}

		// ====================================================================
		// 5. TOP-LEFT (below monitor): Stage Objective Banner (M4 Campaign)
		// ====================================================================
		StageObjectiveText = CreateStyledText(Root, FVector2D(24.f, 146.f), FVector2D(460.f, 44.f), 12, FLinearColor(0.98f, 0.88f, 0.54f), ETextJustify::Left);
		StageObjectiveText->SetText(FText::GetEmpty());

		// ====================================================================
		// 6. WORLD-TO-SCREEN FLOATING COMBAT POPUP LAYER (Damage / DEFLECT! / DODGE!)
		// ====================================================================
		FloatingTextLayer = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
		if (UCanvasPanelSlot* FloatSlot = Root->AddChildToCanvas(FloatingTextLayer))
		{
			FloatSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
			FloatSlot->SetOffsets(FMargin(0.f));
		}
	}

	return Super::RebuildWidget();
}

void UActionCombatWidget::SpawnFloatingCombatText(UWorld* World, const FVector& WorldLocation, const FString& Text, const FLinearColor& Color, float FontScale)
{
	if (!World) return;
	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UActionCombatWidget::StaticClass(), false);
	for (UUserWidget* W : Widgets)
	{
		if (UActionCombatWidget* HUD = Cast<UActionCombatWidget>(W))
		{
			HUD->AddFloatingTextInternal(WorldLocation, Text, Color, FontScale);
		}
	}
}

void UActionCombatWidget::AddFloatingTextInternal(const FVector& WorldLocation, const FString& Text, const FLinearColor& Color, float FontScale)
{
	if (!FloatingTextLayer || !WidgetTree) return;

	UTextBlock* Popup = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Popup->SetText(FText::FromString(Text));
	Popup->SetJustification(ETextJustify::Center);
	Popup->SetColorAndOpacity(FSlateColor(Color));
	Popup->SetShadowOffset(FVector2D(2.f, 2.f));
	Popup->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.95f));
	Popup->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", FMath::RoundToInt(15.f * FMath::Clamp(FontScale, 0.8f, 1.8f))));

	if (UCanvasPanelSlot* S = FloatingTextLayer->AddChildToCanvas(Popup))
	{
		S->SetAutoSize(true);
		S->SetAlignment(FVector2D(0.5f, 0.5f));
	}

	FFloatingCombatPopup Entry;
	Entry.Label = Popup;
	Entry.WorldOrigin = WorldLocation + FVector(0.f, 0.f, 75.f);
	Entry.BaseColor = Color;
	Entry.Elapsed = 0.f;
	Entry.Duration = 0.90f;
	Entry.HorizontalJitter = FMath::FRandRange(-28.f, 28.f);
	Entry.PeakScale = FMath::Clamp(1.18f * FontScale, 1.0f, 1.65f);
	ActivePopups.Add(Entry);
}

void UActionCombatWidget::SetStageObjectiveText(const FString& InObjectiveText)
{
	if (StageObjectiveText)
	{
		StageObjectiveText->SetText(FText::FromString(InObjectiveText));
	}
}

void UActionCombatWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UActionCombatWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UWorld* World = GetWorld();
	if (!World) return;

	AActionGame_prototypeCharacter* Player = Cast<AActionGame_prototypeCharacter>(GetOwningPlayerPawn());

	// Pick nearest living Boss (or nearest dead boss if all vanquished) so multi-boss stages display the right boss!
	AActionBossCharacter* Boss = nullptr;
	{
		TArray<AActor*> AllBosses;
		UGameplayStatics::GetAllActorsOfClass(World, AActionBossCharacter::StaticClass(), AllBosses);
		float BestDistSq = FLT_MAX;
		const FVector RefLoc = Player ? Player->GetActorLocation() : FVector::ZeroVector;
		for (AActor* A : AllBosses)
		{
			if (AActionBossCharacter* Cand = Cast<AActionBossCharacter>(A))
			{
				const float DistSq = FVector::DistSquared(RefLoc, Cand->GetActorLocation()) + (Cand->IsDead() ? 1e10f : 0.f);
				if (DistSq < BestDistSq)
				{
					BestDistSq = DistSq;
					Boss = Cand;
				}
			}
		}
	}

	// Update Co-op Ally Status Panel (M2 Listen Server 2-Player HUD)
	if (AllyContainer)
	{
		AActionGame_prototypeCharacter* Ally = nullptr;
		TArray<AActor*> AllPlayers;
		UGameplayStatics::GetAllActorsOfClass(World, AActionGame_prototypeCharacter::StaticClass(), AllPlayers);
		for (AActor* A : AllPlayers)
		{
			if (AActionGame_prototypeCharacter* P = Cast<AActionGame_prototypeCharacter>(A))
			{
				if (P != Player)
				{
					Ally = P;
					break;
				}
			}
		}

		if (UWidget* AllyOuter = AllyContainer->GetParent())
		{
			AllyOuter->SetVisibility(Ally ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		if (Ally)
		{
			const float AllyHP = Ally->GetMaxHealth() > 0.f ? Ally->GetHealth() / Ally->GetMaxHealth() : 0.f;
			if (AllyHPBar) AllyHPBar->SetPercent(AllyHP);
			if (AllyReviveBar) AllyReviveBar->SetPercent(Player ? Player->ReviveProgress : 0.f);
			if (AllyNameText)
			{
				AllyNameText->SetText(FText::FromString(Ally->IsDowned() ? TEXT("ALLY: DOWNED!") : TEXT("ALLY: CO-OP PARTNER")));
			}
			if (AllyStatusText)
			{
				if (Ally->IsDowned())
				{
					const float Pct = (Player ? Player->ReviveProgress : 0.f) * 100.f;
					AllyStatusText->SetText(FText::FromString(Pct > 1.f
						? FString::Printf(TEXT("REVIVING ALLY... %.0f%%"), Pct)
						: TEXT("APPROACH & HOLD [F] 2.0s TO REVIVE")));
				}
				else
				{
					AllyStatusText->SetText(FText::FromString(FString::Printf(TEXT("HP %.0f / %.0f"), Ally->GetHealth(), Ally->GetMaxHealth())));
				}
			}
		}
	}

	if (BossContainer && BossContainer->GetParent())
	{
		BossContainer->GetParent()->SetVisibility(Boss ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	// Update Boss UI with smooth ghost HP lag & dynamic posture shake
	if (Boss && BossHPBar && BossHPGhostBar && BossPostureBar)
	{
		const float TargetHP = Boss->GetMaxHealth() > 0.f ? Boss->GetHealth() / Boss->GetMaxHealth() : 0.f;
		const float TargetPosture = Boss->GetMaxPosture() > 0.f ? Boss->GetPosture() / Boss->GetMaxPosture() : 0.f;

		if (TargetPosture > LastBossPosture + 0.03f)
		{
			PostureShakeTimer = 0.22f;
		}
		LastBossPosture = TargetPosture;

		// Ghost HP catches up smoothly after damage (classic Souls/Sekiro feel)
		DisplayedBossHPRatio = (TargetHP < DisplayedBossHPRatio)
			? FMath::FInterpTo(DisplayedBossHPRatio, TargetHP, InDeltaTime, 2.2f)
			: TargetHP;
		DisplayedBossPostureRatio = FMath::FInterpTo(DisplayedBossPostureRatio, TargetPosture, InDeltaTime, 12.f);

		BossHPBar->SetPercent(TargetHP);
		BossHPGhostBar->SetPercent(DisplayedBossHPRatio);
		BossPostureBar->SetPercent(DisplayedBossPostureRatio);

		if (PostureShakeTimer > 0.f)
		{
			PostureShakeTimer = FMath::Max(0.f, PostureShakeTimer - InDeltaTime);
			const float Jitter = FMath::Sin(World->GetTimeSeconds() * 55.f) * 4.f * (PostureShakeTimer / 0.22f);
			BossPostureBar->SetRenderTranslation(FVector2D(Jitter, 0.f));
		}
		else
		{
			BossPostureBar->SetRenderTranslation(FVector2D::ZeroVector);
		}

		const FLinearColor PostureCol = Boss->IsPostureBroken()
			? FLinearColor(1.f, 0.42f + 0.25f * FMath::Abs(FMath::Sin(World->GetTimeSeconds() * 9.f)), 0.05f, 1.f)
			: FLinearColor(0.98f, 0.76f, 0.14f, 1.f);
		BossPostureBar->SetFillColorAndOpacity(PostureCol);

		const FString BossTitle = Boss->DisplayName.IsEmpty() ? TEXT("GREATSWORD KNIGHT") : Boss->DisplayName.ToString().ToUpper();
		BossNameText->SetText(FText::FromString(Boss->IsDead() ? (BossTitle + TEXT("  -  VANQUISHED")) : BossTitle));
		BossHPText->SetText(FText::FromString(FString::Printf(TEXT("HP  %.0f / %.0f"), Boss->GetHealth(), Boss->GetMaxHealth())));
		BossPostureText->SetText(FText::FromString(FString::Printf(TEXT("POSTURE  %.0f%%"), TargetPosture * 100.f)));

		if (Boss->IsPostureBroken())
		{
			BossAlertText->SetText(FText::FromString(TEXT(">>>  POSTURE BROKEN!  PRESS [F] TO EXECUTE  <<<")));
			BossAlertText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.85f, 0.12f)));
		}
		else if (Boss->CurrentPhase == EBossActionPhase::WindUp || Boss->CurrentPhase == EBossActionPhase::Active)
		{
			if (Boss->CurrentPattern == EBossAttackPattern::RedThrust)
			{
				BossAlertText->SetText(FText::FromString(TEXT("!  UNBLOCKABLE RED THRUST  -  [SPACE] SHADOW STEP  !")));
				BossAlertText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.16f, 0.16f)));
			}
			else if (Boss->CurrentPattern == EBossAttackPattern::SlowOverhead)
			{
				BossAlertText->SetText(FText::FromString(TEXT("[OVERHEAD SLAM]  PRESS [RMB] TO DEFLECT")));
				BossAlertText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.90f, 0.56f)));
			}
			else if (Boss->CurrentPattern == EBossAttackPattern::FastDoubleSlash)
			{
				BossAlertText->SetText(FText::FromString(TEXT("[DOUBLE SLASH]  DOUBLE [RMB] DEFLECT")));
				BossAlertText->SetColorAndOpacity(FSlateColor(FLinearColor(0.84f, 0.94f, 1.f)));
			}
		}
		else
		{
			BossAlertText->SetText(FText::GetEmpty());
		}
	}

	// Update Player UI & Skill Cards
	if (Player && PlayerHPBar && PlayerPostureBar && PlayerSoulBar)
	{
		FString Status = Player->GetPlayerClassDisplayName();
		if (Player->IsDowned()) Status += TEXT("  [DOWNED]");
		else if (Player->bIsResonanceActive) Status += TEXT("  [RESONANCE ACTIVE]");
		else if (Player->bPostDeflectEmpowered) Status += TEXT("  [Q EMPOWERED]");
		else if (Player->bIsDeflecting) Status += TEXT("  [DEFLECT]");
		else if (Player->bIsGuarding) Status += TEXT("  [GUARD]");
		PlayerStatusText->SetText(FText::FromString(Status));

		PlayerHPBar->SetPercent(Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth()));
		PlayerPostureBar->SetPercent(Player->GetPosture() / FMath::Max(1.f, Player->GetMaxPosture()));
		PlayerSoulBar->SetPercent(Player->GetSoul() / FMath::Max(1.f, Player->GetMaxSoul()));

		PlayerHPText->SetText(FText::FromString(FString::Printf(TEXT("HP  %.0f / %.0f"), Player->GetHealth(), Player->GetMaxHealth())));
		PlayerPostureText->SetText(FText::FromString(FString::Printf(TEXT("POSTURE  %.0f%%"), Player->GetPosture())));
		PlayerSoulText->SetText(FText::FromString(FString::Printf(TEXT("SOUL  %.0f / %.0f"), Player->GetSoul(), Player->GetMaxSoul())));

		const TArray<float> Cds = {
			Player->GetCooldownRemaining("QuickStep"),
			Player->GetCooldownRemaining("ShadowRush"),
			Player->GetCooldownRemaining("AbyssalHook"),
			Player->GetCooldownRemaining("Resonance"),
			0.f
		};
		const TArray<FString> ReadyLabels = { TEXT("SPC\nSTEP"), TEXT("Q\nRUSH"), TEXT("E\nHOOK"), TEXT("R\nRESN"), TEXT("F\nEXEC") };
		const TArray<bool> Highlights = {
			false,
			Player->bPostDeflectEmpowered,
			false,
			Player->GetSoul() >= 100.f,
			Boss && Boss->IsPostureBroken()
		};
		const TArray<FLinearColor> Accents = {
			FLinearColor(0.25f, 0.86f, 1.f),
			FLinearColor(0.20f, 0.92f, 1.f),
			FLinearColor(0.75f, 0.35f, 1.f),
			FLinearColor(1.f, 0.84f, 0.16f),
			FLinearColor(1.f, 0.58f, 0.08f)
		};
		const FLinearColor GoldTrim(0.62f, 0.48f, 0.22f, 0.92f);

		for (int32 i = 0; i < 5 && i < SkillSlotBorders.Num(); ++i)
		{
			if (Cds[i] > 0.f)
			{
				SkillSlotBorders[i]->SetBrushColor(FLinearColor(0.30f, 0.28f, 0.25f, 0.85f));
				SkillSlotLabels[i]->SetText(FText::FromString(FString::Printf(TEXT("%.1fs"), Cds[i])));
				SkillSlotLabels[i]->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.72f, 0.38f)));
			}
			else
			{
				SkillSlotBorders[i]->SetBrushColor(Highlights[i] ? Accents[i] : GoldTrim);
				SkillSlotLabels[i]->SetText(FText::FromString(ReadyLabels[i]));
				SkillSlotLabels[i]->SetColorAndOpacity(FSlateColor(Highlights[i] ? Accents[i] : FLinearColor(0.92f, 0.93f, 0.96f)));
			}
		}

		// Update Floating World-to-Screen Combat Popups (scale bounce + upward drift + smooth fade)
		if (ActivePopups.Num() > 0)
		{
			APlayerController* PC = GetOwningPlayer();
			for (int32 i = ActivePopups.Num() - 1; i >= 0; --i)
			{
				FFloatingCombatPopup& P = ActivePopups[i];
				P.Elapsed += InDeltaTime;
				UTextBlock* Lbl = P.Label.Get();
				if (!Lbl || P.Elapsed >= P.Duration)
				{
					if (Lbl) Lbl->RemoveFromParent();
					ActivePopups.RemoveAt(i);
					continue;
				}

				const float Alpha = P.Elapsed / P.Duration;
				const float Inv = 1.f - Alpha;
				const float PopScale = (Alpha < 0.16f) ? FMath::Lerp(0.65f, P.PeakScale, Alpha / 0.16f) : FMath::Lerp(P.PeakScale, 0.92f, (Alpha - 0.16f) / 0.84f);
				Lbl->SetRenderScale(FVector2D(PopScale, PopScale));
				Lbl->SetColorAndOpacity(FSlateColor(FLinearColor(P.BaseColor.R, P.BaseColor.G, P.BaseColor.B, FMath::Clamp(Inv * 1.4f, 0.f, 1.f))));

				if (PC)
				{
					FVector2D ScreenPos;
					if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, P.WorldOrigin, ScreenPos, false))
					{
						if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Lbl->Slot))
						{
							S->SetPosition(ScreenPos + FVector2D(P.HorizontalJitter, -Alpha * 68.f));
						}
					}
				}
			}
		}

		// Floating Feedback
		if (!Player->LastFeedbackText.IsEmpty() && World->GetTimeSeconds() < Player->FeedbackExpireTime)
		{
			CenterFeedbackText->SetText(FText::FromString(Player->LastFeedbackText));
			CenterFeedbackText->SetColorAndOpacity(FSlateColor(Player->LastFeedbackColor));
		}
		else
		{
			CenterFeedbackText->SetText(FText::GetEmpty());
		}
	}
}
