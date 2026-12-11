// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "PABMenuSubsystem.generated.h"

class APlayerController;
class UPABDialogWidget;
class UPABMenuWidget;

/**
 * The local player's menus. Every menu screen is its own Widget Blueprint (a UPABMenuWidget) that lives in the
 * viewport once per class and world, so a screen such as Options exists once and is reused from wherever it
 * is opened. Menus form a stack: opening one fades the current one out first, closing it fades the one below
 * back in. The info dialog (UPABGameInstance::ShowInfoDialog) is an overlay above the stack.
 */
UCLASS()
class PUNCHABUNCH_API UPABMenuSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	static UPABMenuSubsystem* Get(const APlayerController* PC);

	/** Starts a new stack with Class's menu at the bottom (the screen's main menu); other menus fade out. */
	UPABMenuWidget* OpenRootMenu(TSubclassOf<UPABMenuWidget> Class);
	/** Opens Class's menu over the current one, which fades out first. */
	UPABMenuWidget* PushMenu(TSubclassOf<UPABMenuWidget> Class);
	/** Closes the top menu; the one below fades back in. The bottom menu stays. */
	void PopMenu();
	/** Fades every menu of the stack out (e.g. closing the pause menu). */
	void CloseAllMenus();
	/** Takes every menu owned by PC off the screen at once. Call from the controller's EndPlay. */
	void RemoveMenusOf(const APlayerController* PC);

	UPABMenuWidget* GetTopMenu() const;

	/** Shows or hides the info dialog to match UPABGameInstance's DialogTitle / DialogMessage. */
	void RefreshInfoDialog();

	/** Viewport Z order of menus and of the dialog (HUD 0 below, loading screen 9000 above). */
	static constexpr int32 MenuZOrder = 10;
	static constexpr int32 DialogZOrder = 50;

private:
	APlayerController* GetPlayerController() const;
	/** This world's instance of Class, created and added to the viewport (collapsed) when needed. */
	UPABMenuWidget* GetOrCreate(TSubclassOf<UPABMenuWidget> Class, int32 ZOrder);
	void DropStale();

	UPROPERTY(Transient) TArray<TObjectPtr<UPABMenuWidget>> Instances;
	/** Open menus, bottom first. */
	UPROPERTY(Transient) TArray<TObjectPtr<UPABMenuWidget>> Stack;
};
