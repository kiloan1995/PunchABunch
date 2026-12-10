// Copyright Punch A Bunch.
#include "UI/PABPauseMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Player/PABPlayerController.h"
#include "UI/PABOptionsWidget.h"
#include "UI/PABUIStyle.h"

namespace
{
	void PlaceCentered(UCanvasPanel* Canvas, UWidget* W)
	{
		UCanvasPanelSlot* S = Canvas->AddChildToCanvas(W);
		S->SetAnchors(FAnchors(0.5f, 0.5f));
		S->SetAlignment(FVector2D(0.5f, 0.5f));
		S->SetPosition(FVector2D::ZeroVector);
		S->SetAutoSize(true);
	}
}

void UPABPauseMenuWidget::BuildMenu()
{
	UWidgetTree* T = WidgetTree;
	UCanvasPanel* Root = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	T->RootWidget = Root;

	PausePanel = PABUI::Panel(T, 34.f);
	UVerticalBox* PV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	PV->AddChildToVerticalBox(PABUI::Title(T, TEXT("Take a breather"), 40))->SetHorizontalAlignment(HAlign_Center);
	UPABButton* Resume = UPABButton::Make(T, TEXT("Back to the brawl"), 26, EPABButton::Primary, [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->SetMenuOpen(false); }
	}, TEXT("T_UI_IconPlay"));
	UPABButton* Leave = UPABButton::Make(T, TEXT("Leave to main menu"), 24, EPABButton::Secondary, [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->LeaveGame(); }
	}, TEXT("T_UI_IconDoor"));
	UPABButton* OptionsButton = UPABButton::Make(T, TEXT("Settings"), 24, EPABButton::Secondary, [this]()
	{
		ShowOptions(true);
	}, TEXT("T_UI_IconGear"));
	PV->AddChildToVerticalBox(PABUI::Sized(T, PABUI::Sparkled(T, Resume, 42.f), 460.f, 112.f))->SetPadding(FMargin(0, 14, 0, 4));
	for (UPABButton* Button : { OptionsButton, Leave })
	{
		UVerticalBoxSlot* S = PV->AddChildToVerticalBox(PABUI::Sized(T, Button, 400.f, 94.f));
		S->SetPadding(FMargin(0, 4));
		S->SetHorizontalAlignment(HAlign_Center);
	}
	PausePanel->SetContent(PV);
	PlaceCentered(Root, PausePanel);

	Options = CreateWidget<UPABOptionsWidget>(this, UPABOptionsWidget::StaticClass());
	Options->OnBack = [this]() { ShowOptions(false); };
	PlaceCentered(Root, Options);
	ApplyOptions(false);
}

void UPABPauseMenuWidget::Open()
{
	if (!IsMenuShown())
	{
		ApplyOptions(false);
	}
	ShowMenu();
}

void UPABPauseMenuWidget::ShowOptions(bool bShow)
{
	SwitchMenu([this, bShow]() { ApplyOptions(bShow); });
}

void UPABPauseMenuWidget::ApplyOptions(bool bShow)
{
	PausePanel->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	Options->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bShow)
	{
		Options->Refresh();
	}
}
