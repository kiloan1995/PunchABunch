// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PABLoadingScreen.generated.h"

class UPABLoadingScreenWidget;

/**
 * Loading screen for every seamless travel (lobby -> arena, arena -> arena, arena -> lobby), on the host and on
 * every client: the screen cuts to black when travel starts, the loading image fades in (LoadingFadeTime), stays
 * at least LoadingMinImageTime, and once the new map is ready it fades back to black and the screen is removed.
 *
 * "Ready" comes from the local player controller of the new map (NotifyWorldReady), once its HUD/menu and player
 * state exist. In the arena the controller then tells the server (APABPlayerController::ServerLoadingScreenDone),
 * which holds the countdown until every player is through (APABGameMode).
 *
 * Lives in the game instance. The look is the Widget Blueprint UPABAssetLibrary::LoadingScreenWidget
 * (WBP_PAB_LoadingScreen); it is owned by the game instance and sits directly in the game viewport, so it
 * survives the travel.
 */
UCLASS()
class PUNCHABUNCH_API UPABLoadingScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UPABLoadingScreenSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Shows the loading screen (black, then the image fades in). The map it is leaving can't end it. */
	void Begin(UWorld* LeavingWorld);
	/** The local player is set up in World. Ends the loading screen (after the minimum image time) unless World is the one being left. */
	void NotifyWorldReady(UWorld* World);
	/** Shown, in any stage (also while fading out). */
	bool IsActive() const { return Stage != EStage::Hidden; }

private:
	enum class EStage : uint8 { Hidden, FadingIn, Holding, FadingOut };

	bool Tick(float DeltaTime);
	void AddToViewport();
	void RemoveFromViewport();
	void Finish();
	void HandleSeamlessTravelStart(UWorld* World, const FString& MapName);
	void HandlePostLoadMap(UWorld* World);

	/** Creates the widget from the asset library on first use. Null when the library names none. */
	UPABLoadingScreenWidget* GetOrCreateWidget();

	UPROPERTY(Transient)
	TObjectPtr<UPABLoadingScreenWidget> Widget;
	/** The widget's Slate side, as it was added to the viewport. */
	TSharedPtr<SWidget> SlateWidget;
	EStage Stage = EStage::Hidden;
	/** 0 = black, 1 = image fully shown. */
	float Opacity = 0.f;
	/** Seconds the image has been fully shown. */
	float HoldTime = 0.f;
	bool bWorldReady = false;
	TWeakObjectPtr<UWorld> LeavingWorld;

	FTSTicker::FDelegateHandle TickHandle;
	FDelegateHandle TravelStartHandle;
	FDelegateHandle PostLoadMapHandle;
};
