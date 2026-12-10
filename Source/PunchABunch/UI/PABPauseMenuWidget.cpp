// Copyright Punch A Bunch.
#include "UI/PABPauseMenuWidget.h"

#include "Player/PABPlayerController.h"
#include "UI/PABOptionsWidget.h"
#include "UI/PABWidgets.h"

void UPABPauseMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ResumeButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->SetMenuOpen(false); }
	});
	SettingsButton->OnClickedNative.AddWeakLambda(this, [this]() { ShowOptions(true); });
	LeaveButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->LeaveGame(); }
	});
	Options->OnBack = [this]() { ShowOptions(false); };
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
	Options->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (bShow)
	{
		Options->Refresh();
	}
}
