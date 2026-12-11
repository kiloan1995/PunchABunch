// Copyright Punch A Bunch.
#include "UI/PABMainMenuWidget.h"

#include "Core/PABAssets.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/PABDirectConnectWidget.h"
#include "UI/PABMenuSubsystem.h"
#include "UI/PABOptionsWidget.h"
#include "UI/PABPlayMenuWidget.h"
#include "UI/PABWidgets.h"

void UPABMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	PlayButton->OnClickedNative.AddWeakLambda(this, [this]() { OpenPlay(); });
	DirectConnectButton->OnClickedNative.AddWeakLambda(this, [this]() { OpenDirectConnect(); });
	SettingsButton->OnClickedNative.AddWeakLambda(this, [this]() { OpenOptions(); });
	QuitButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	});
}

void UPABMainMenuWidget::OpenPlay()
{
	if (UPABMenuSubsystem* Menus = GetMenus()) { Menus->PushMenu(PlayMenuClass); }
}

void UPABMainMenuWidget::OpenDirectConnect()
{
	if (UPABMenuSubsystem* Menus = GetMenus()) { Menus->PushMenu(DirectConnectClass); }
}

void UPABMainMenuWidget::OpenOptions()
{
	const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
	UPABMenuSubsystem* Menus = GetMenus();
	if (Assets && Menus)
	{
		Menus->PushMenu(Assets->OptionsWidget);
	}
}

void UPABMainMenuWidget::OpenStartPageFromCommandLine()
{
	int32 StartPage = 0;
	FParse::Value(FCommandLine::Get(), TEXT("PABMenuPage="), StartPage);
	switch (StartPage)
	{
	case 1: OpenPlay(); break;
	case 2: OpenOptions(); break;
	case 3: OpenDirectConnect(); break;
	default: break;
	}
}
