// Copyright Punch A Bunch.
#include "UI/PABMenuSubsystem.h"

#include "Core/PABAssets.h"
#include "Core/PABGameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "UI/PABDialogWidget.h"
#include "UI/PABMenuWidget.h"

UPABMenuSubsystem* UPABMenuSubsystem::Get(const APlayerController* PC)
{
	const ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	return LP ? LP->GetSubsystem<UPABMenuSubsystem>() : nullptr;
}

APlayerController* UPABMenuSubsystem::GetPlayerController() const
{
	const ULocalPlayer* LP = GetLocalPlayer();
	return LP ? LP->PlayerController.Get() : nullptr;
}

void UPABMenuSubsystem::DropStale()
{
	// Menus of a controller that is gone (map change) are not reused.
	const APlayerController* PC = GetPlayerController();
	auto IsStale = [PC](const TObjectPtr<UPABMenuWidget>& Menu) { return !IsValid(Menu) || Menu->GetOwningPlayer() != PC; };
	for (const TObjectPtr<UPABMenuWidget>& Menu : Instances)
	{
		if (IsValid(Menu) && IsStale(Menu))
		{
			Menu->RemoveFromParent();
		}
	}
	Instances.RemoveAll(IsStale);
	Stack.RemoveAll(IsStale);
}

UPABMenuWidget* UPABMenuSubsystem::GetOrCreate(TSubclassOf<UPABMenuWidget> Class, int32 ZOrder)
{
	APlayerController* PC = GetPlayerController();
	if (!Class || !PC)
	{
		return nullptr;
	}
	DropStale();
	UPABMenuWidget* Menu = nullptr;
	for (UPABMenuWidget* Existing : Instances)
	{
		if (Existing->GetClass() == Class)
		{
			Menu = Existing;
			break;
		}
	}
	if (!Menu)
	{
		Menu = CreateWidget<UPABMenuWidget>(PC, Class);
		if (!Menu)
		{
			return nullptr;
		}
		Instances.Add(Menu);
	}
	if (!Menu->IsInViewport())
	{
		Menu->SetVisibility(ESlateVisibility::Collapsed); // ShowMenu fades it in
		Menu->AddToViewport(ZOrder);
	}
	return Menu;
}

UPABMenuWidget* UPABMenuSubsystem::GetTopMenu() const
{
	return Stack.Num() > 0 ? Stack.Last().Get() : nullptr;
}

UPABMenuWidget* UPABMenuSubsystem::OpenRootMenu(TSubclassOf<UPABMenuWidget> Class)
{
	UPABMenuWidget* Root = GetOrCreate(Class, MenuZOrder);
	if (!Root)
	{
		return nullptr;
	}
	for (UPABMenuWidget* Menu : Stack)
	{
		if (Menu != Root)
		{
			Menu->HideMenu();
		}
	}
	Stack.Reset();
	Stack.Add(Root);
	Root->ShowMenu();
	return Root;
}

UPABMenuWidget* UPABMenuSubsystem::PushMenu(TSubclassOf<UPABMenuWidget> Class)
{
	UPABMenuWidget* Menu = GetOrCreate(Class, MenuZOrder);
	if (!Menu)
	{
		return nullptr;
	}
	if (GetTopMenu() == Menu)
	{
		return Menu;
	}
	Stack.Remove(Menu);
	UPABMenuWidget* Below = GetTopMenu();
	Stack.Add(Menu);
	if (Below)
	{
		// Fade the current menu out, then the new one in (unless the stack changed meanwhile).
		TWeakObjectPtr<UPABMenuSubsystem> WeakThis(this);
		TWeakObjectPtr<UPABMenuWidget> WeakMenu(Menu);
		Below->HideMenu([WeakThis, WeakMenu]()
		{
			if (WeakThis.IsValid() && WeakMenu.IsValid() && WeakThis->GetTopMenu() == WeakMenu.Get())
			{
				WeakMenu->ShowMenu();
			}
		});
	}
	else
	{
		Menu->ShowMenu();
	}
	return Menu;
}

void UPABMenuSubsystem::PopMenu()
{
	DropStale();
	if (Stack.Num() < 2)
	{
		return;
	}
	UPABMenuWidget* Top = Stack.Pop();
	TWeakObjectPtr<UPABMenuSubsystem> WeakThis(this);
	TWeakObjectPtr<UPABMenuWidget> WeakBelow(Stack.Last());
	Top->HideMenu([WeakThis, WeakBelow]()
	{
		if (WeakThis.IsValid() && WeakBelow.IsValid() && WeakThis->GetTopMenu() == WeakBelow.Get())
		{
			WeakBelow->ShowMenu();
		}
	});
}

void UPABMenuSubsystem::CloseAllMenus()
{
	TArray<TObjectPtr<UPABMenuWidget>> Closing = MoveTemp(Stack);
	Stack.Reset();
	for (UPABMenuWidget* Menu : Closing)
	{
		if (IsValid(Menu))
		{
			Menu->HideMenu();
		}
	}
}

void UPABMenuSubsystem::RemoveMenusOf(const APlayerController* PC)
{
	auto IsOwned = [PC](const TObjectPtr<UPABMenuWidget>& Menu) { return !IsValid(Menu) || Menu->GetOwningPlayer() == PC; };
	for (const TObjectPtr<UPABMenuWidget>& Menu : Instances)
	{
		if (IsValid(Menu) && Menu->GetOwningPlayer() == PC)
		{
			Menu->RemoveFromParent();
		}
	}
	Instances.RemoveAll(IsOwned);
	Stack.RemoveAll(IsOwned);
}

void UPABMenuSubsystem::RefreshInfoDialog()
{
	UPABGameInstance* GI = Cast<UPABGameInstance>(GetLocalPlayer() ? GetLocalPlayer()->GetGameInstance() : nullptr);
	const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
	if (!GI || !Assets || !GetPlayerController())
	{
		return; // shown by the next screen (the menu controller refreshes it)
	}
	const bool bShow = !GI->DialogMessage.IsEmpty();
	UPABDialogWidget* Dialog = nullptr;
	if (bShow)
	{
		Dialog = Cast<UPABDialogWidget>(GetOrCreate(Assets->DialogWidget, DialogZOrder));
	}
	else
	{
		DropStale();
		const TObjectPtr<UPABMenuWidget>* Found = Instances.FindByPredicate([](const TObjectPtr<UPABMenuWidget>& Menu) { return Menu->IsA<UPABDialogWidget>(); });
		Dialog = Found ? Cast<UPABDialogWidget>(Found->Get()) : nullptr;
	}
	if (!Dialog)
	{
		return;
	}
	if (bShow)
	{
		TWeakObjectPtr<UPABGameInstance> WeakGI(GI);
		Dialog->SetContent(FText::FromString(GI->DialogTitle), FText::FromString(GI->DialogMessage));
		Dialog->OnConfirmed = [WeakGI]() { if (WeakGI.IsValid()) { WeakGI->CloseInfoDialog(); } };
		Dialog->ShowMenu();
	}
	else if (Dialog->IsMenuShown())
	{
		Dialog->HideMenu();
	}
}
