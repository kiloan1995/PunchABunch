// Copyright Punch A Bunch.
#include "UI/PABPauseMenuWidget.h"

#include "Core/PABAssets.h"
#include "Player/PABPlayerController.h"
#include "UI/PABMenuSubsystem.h"
#include "UI/PABOptionsWidget.h"
#include "UI/PABWidgets.h"

void UPABPauseMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ResumeButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->SetMenuOpen(false); }
	});
	SettingsButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
		UPABMenuSubsystem* Menus = GetMenus();
		if (Assets && Menus) { Menus->PushMenu(Assets->OptionsWidget); }
	});
	LeaveButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->LeaveGame(); }
	});
}
