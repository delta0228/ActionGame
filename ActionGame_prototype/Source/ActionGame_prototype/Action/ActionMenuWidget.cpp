#include "Action/ActionMenuWidget.h"
#include "Action/ActionStageManager.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"

UButton* UActionMenuWidget::MakeStyledButton(UCanvasPanel* Parent, const FVector2D& Pos, const FVector2D& Size, const FString& Label, const FLinearColor& BgColor, UTextBlock*& OutText)
{
	UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Btn->SetBackgroundColor(BgColor);

	OutText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	OutText->SetText(FText::FromString(Label));
	OutText->SetJustification(ETextJustify::Center);
	OutText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 11));
	OutText->SetColorAndOpacity(FSlateColor(FLinearColor(0.96f, 0.93f, 0.84f)));
	Btn->SetContent(OutText);

	if (UCanvasPanelSlot* S = Parent->AddChildToCanvas(Btn))
	{
		S->SetPosition(Pos);
		S->SetSize(Size);
	}
	return Btn;
}

TSharedRef<SWidget> UActionMenuWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MenuRoot"));
		WidgetTree->RootWidget = Root;

		BackdropPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		BackdropPanel->SetBrushColor(FLinearColor(0.02f, 0.025f, 0.04f, 0.84f));
		if (UCanvasPanelSlot* BgSlot = Root->AddChildToCanvas(BackdropPanel))
		{
			BgSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
			BgSlot->SetOffsets(FMargin(0.f));
		}

		// Center Ornate Card
		UBorder* FrameOuter = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		FrameOuter->SetBrushColor(FLinearColor(0.72f, 0.54f, 0.20f, 0.98f));
		FrameOuter->SetPadding(FMargin(2.5f));
		UBorder* FrameInner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		FrameInner->SetBrushColor(FLinearColor(0.04f, 0.045f, 0.065f, 0.96f));
		FrameOuter->SetContent(FrameInner);

		if (UCanvasPanelSlot* CardSlot = Root->AddChildToCanvas(FrameOuter))
		{
			CardSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CardSlot->SetPosition(FVector2D(0.f, 0.f));
			CardSlot->SetSize(FVector2D(660.f, 460.f));
		}

		UCanvasPanel* Card = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
		FrameInner->SetContent(Card);

		auto AddLabel = [&](const FVector2D& Pos, const FVector2D& Size, int32 FontSz, const FLinearColor& Col, const FString& Txt)
		{
			UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			T->SetText(FText::FromString(Txt));
			T->SetJustification(ETextJustify::Center);
			T->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", FontSz));
			T->SetColorAndOpacity(FSlateColor(Col));
			if (UCanvasPanelSlot* S = Card->AddChildToCanvas(T))
			{
				S->SetPosition(Pos);
				S->SetSize(Size);
			}
			return T;
		};

		TitleHeaderText = AddLabel(FVector2D(20.f, 24.f), FVector2D(616.f, 42.f), 22, FLinearColor(0.98f, 0.85f, 0.45f), TEXT("NETHERWORLD: COVENANT OF STEEL"));
		SubtitleStatsText = AddLabel(FVector2D(20.f, 70.f), FVector2D(616.f, 44.f), 11, FLinearColor(0.78f, 0.82f, 0.90f), TEXT("Quarter-View Dark Fantasy Co-op Action RPG  |  Stage 1 Complete Demo"));

		// Class Selection Row
		UTextBlock* Dummy = nullptr;
		BtnClassExec   = MakeStyledButton(Card, FVector2D(28.f, 134.f),  FVector2D(190.f, 52.f), TEXT("EXECUTIONER"),     FLinearColor(0.22f, 0.28f, 0.42f, 1.f), Dummy);
		BtnClassHunter = MakeStyledButton(Card, FVector2D(233.f, 134.f), FVector2D(190.f, 52.f), TEXT("ABYSSAL HUNTER"),  FLinearColor(0.14f, 0.30f, 0.28f, 1.f), Dummy);
		BtnClassPriest = MakeStyledButton(Card, FVector2D(438.f, 134.f), FVector2D(190.f, 52.f), TEXT("COVENANT PRIEST"), FLinearColor(0.28f, 0.16f, 0.36f, 1.f), Dummy);

		TxtClassDesc = AddLabel(FVector2D(28.f, 198.f), FVector2D(600.f, 44.f), 10, FLinearColor(0.86f, 0.90f, 0.96f),
			TEXT("Balanced Parry & Rush Specialist  |  HP 100  |  Q Shadow Rush / E Hook / R Resonance"));

		// Mode Buttons
		BtnStartCampaign = MakeStyledButton(Card, FVector2D(130.f, 260.f), FVector2D(396.f, 50.f), TEXT("PLAY STAGE 1 CAMPAIGN (3 ZONES + 3 BOSSES)"), FLinearColor(0.68f, 0.14f, 0.16f, 1.f), Dummy);
		BtnStartBossRush = MakeStyledButton(Card, FVector2D(130.f, 322.f), FVector2D(396.f, 44.f), TEXT("BOSS RUSH (ASHEN LANCER -> KNIGHT -> HIGH PRIEST)"), FLinearColor(0.24f, 0.22f, 0.36f, 1.f), Dummy);
		BtnOpenGym       = MakeStyledButton(Card, FVector2D(130.f, 378.f), FVector2D(396.f, 40.f), TEXT("OPEN COMBAT GYM (PARRY & POSTURE LAB)"), FLinearColor(0.16f, 0.22f, 0.28f, 1.f), Dummy);
		BtnRetry         = MakeStyledButton(Card, FVector2D(178.f, 300.f), FVector2D(300.f, 54.f), TEXT("PLAY AGAIN / RETRY"), FLinearColor(0.72f, 0.48f, 0.12f, 1.f), Dummy);

		BtnClassExec->OnClicked.AddDynamic(this, &UActionMenuWidget::OnSelectExecutioner);
		BtnClassHunter->OnClicked.AddDynamic(this, &UActionMenuWidget::OnSelectHunter);
		BtnClassPriest->OnClicked.AddDynamic(this, &UActionMenuWidget::OnSelectPriest);
		BtnStartCampaign->OnClicked.AddDynamic(this, &UActionMenuWidget::OnStartCampaignClicked);
		BtnStartBossRush->OnClicked.AddDynamic(this, &UActionMenuWidget::OnStartBossRushClicked);
		BtnOpenGym->OnClicked.AddDynamic(this, &UActionMenuWidget::OnOpenCombatGymClicked);
		BtnRetry->OnClicked.AddDynamic(this, &UActionMenuWidget::OnRetryOrRestartClicked);

		RefreshClassHighlight();
	}
	return Super::RebuildWidget();
}

void UActionMenuWidget::RefreshClassHighlight()
{
	if (!BtnClassExec || !BtnClassHunter || !BtnClassPriest || !TxtClassDesc) return;
	BtnClassExec->SetBackgroundColor(SelectedClass == EActionPlayerClass::Executioner ? FLinearColor(0.85f, 0.65f, 0.18f, 1.f) : FLinearColor(0.18f, 0.22f, 0.30f, 1.f));
	BtnClassHunter->SetBackgroundColor(SelectedClass == EActionPlayerClass::AbyssalHunter ? FLinearColor(0.18f, 0.78f, 0.65f, 1.f) : FLinearColor(0.14f, 0.24f, 0.24f, 1.f));
	BtnClassPriest->SetBackgroundColor(SelectedClass == EActionPlayerClass::CovenantPriest ? FLinearColor(0.68f, 0.34f, 0.92f, 1.f) : FLinearColor(0.24f, 0.15f, 0.30f, 1.f));

	if (SelectedClass == EActionPlayerClass::AbyssalHunter)
	{
		TxtClassDesc->SetText(FText::FromString(TEXT("High-Speed Evasion Specialist  |  HP 85 / Speed 640  |  Just-Dodge +15 Soul & Empowered Counter")));
	}
	else if (SelectedClass == EActionPlayerClass::CovenantPriest)
	{
		TxtClassDesc->SetText(FText::FromString(TEXT("Support & SoulMark Specialist  |  HP 115 / +25% Reach  |  R Heals Party & 1.0s Fast Revive")));
	}
	else
	{
		TxtClassDesc->SetText(FText::FromString(TEXT("Balanced Parry & Rush Specialist  |  HP 100 / Speed 560  |  Q Shadow Rush / E Hook / R Resonance")));
	}
}

void UActionMenuWidget::ShowTitleScreen(AActionStageManager* InManager)
{
	StageManager = InManager;
	SetVisibility(ESlateVisibility::Visible);
	if (TitleHeaderText) TitleHeaderText->SetText(FText::FromString(TEXT("NETHERWORLD: COVENANT OF STEEL")));
	if (SubtitleStatsText) SubtitleStatsText->SetText(FText::FromString(TEXT("Select Your Class & Begin Stage 1 Playable Demo (M4 Production)")));

	if (BtnClassExec) BtnClassExec->SetVisibility(ESlateVisibility::Visible);
	if (BtnClassHunter) BtnClassHunter->SetVisibility(ESlateVisibility::Visible);
	if (BtnClassPriest) BtnClassPriest->SetVisibility(ESlateVisibility::Visible);
	if (TxtClassDesc) TxtClassDesc->SetVisibility(ESlateVisibility::Visible);
	if (BtnStartCampaign) BtnStartCampaign->SetVisibility(ESlateVisibility::Visible);
	if (BtnStartBossRush) BtnStartBossRush->SetVisibility(ESlateVisibility::Visible);
	if (BtnOpenGym) BtnOpenGym->SetVisibility(ESlateVisibility::Visible);
	if (BtnRetry) BtnRetry->SetVisibility(ESlateVisibility::Collapsed);
	RefreshClassHighlight();
}

void UActionMenuWidget::ShowVictoryScreen(AActionStageManager* InManager, float ClearTimeSec, int32 Deflects, int32 Executions, const FString& ClassName)
{
	StageManager = InManager;
	SetVisibility(ESlateVisibility::Visible);
	if (TitleHeaderText) TitleHeaderText->SetText(FText::FromString(TEXT("STAGE 1 CLEARED  —  COVENANT FULFILLED")));
	if (SubtitleStatsText)
	{
		SubtitleStatsText->SetText(FText::FromString(FString::Printf(
			TEXT("Class: %s  |  Clear Time: %.1fs  |  Perfect Deflects: %d  |  Executions: %d"),
			*ClassName, ClearTimeSec, Deflects, Executions)));
	}
	if (BtnClassExec) BtnClassExec->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnClassHunter) BtnClassHunter->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnClassPriest) BtnClassPriest->SetVisibility(ESlateVisibility::Collapsed);
	if (TxtClassDesc) TxtClassDesc->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnStartCampaign) BtnStartCampaign->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnStartBossRush) BtnStartBossRush->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnOpenGym) BtnOpenGym->SetVisibility(ESlateVisibility::Visible);
	if (BtnRetry) BtnRetry->SetVisibility(ESlateVisibility::Visible);
}

void UActionMenuWidget::ShowDefeatScreen(AActionStageManager* InManager)
{
	StageManager = InManager;
	SetVisibility(ESlateVisibility::Visible);
	if (TitleHeaderText) TitleHeaderText->SetText(FText::FromString(TEXT("FALLEN IN THE ABYSS")));
	if (SubtitleStatsText) SubtitleStatsText->SetText(FText::FromString(TEXT("Master the Parry Rhythm & Rise Again")));
	if (BtnClassExec) BtnClassExec->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnClassHunter) BtnClassHunter->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnClassPriest) BtnClassPriest->SetVisibility(ESlateVisibility::Collapsed);
	if (TxtClassDesc) TxtClassDesc->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnStartCampaign) BtnStartCampaign->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnStartBossRush) BtnStartBossRush->SetVisibility(ESlateVisibility::Collapsed);
	if (BtnOpenGym) BtnOpenGym->SetVisibility(ESlateVisibility::Visible);
	if (BtnRetry) BtnRetry->SetVisibility(ESlateVisibility::Visible);
}

void UActionMenuWidget::HideMenu()
{
	SetVisibility(ESlateVisibility::Collapsed);
}

void UActionMenuWidget::OnSelectExecutioner() { SelectedClass = EActionPlayerClass::Executioner; RefreshClassHighlight(); }
void UActionMenuWidget::OnSelectHunter()      { SelectedClass = EActionPlayerClass::AbyssalHunter; RefreshClassHighlight(); }
void UActionMenuWidget::OnSelectPriest()      { SelectedClass = EActionPlayerClass::CovenantPriest; RefreshClassHighlight(); }

void UActionMenuWidget::OnStartCampaignClicked()
{
	if (StageManager.IsValid()) StageManager->StartCampaign(SelectedClass, false);
}

void UActionMenuWidget::OnStartBossRushClicked()
{
	if (StageManager.IsValid()) StageManager->StartCampaign(SelectedClass, true);
}

void UActionMenuWidget::OnOpenCombatGymClicked()
{
	UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("/Game/CombatGym/L_CombatGym")));
}

void UActionMenuWidget::OnRetryOrRestartClicked()
{
	if (StageManager.IsValid()) StageManager->ShowTitle();
}
