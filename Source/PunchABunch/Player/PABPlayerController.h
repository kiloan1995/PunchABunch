// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/PABTypes.h"
#include "PABPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UPABHUDWidget;
class APABRider;

UCLASS()
class PUNCHABUNCH_API APABPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	APABPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	UFUNCTION(Server, Reliable) void ServerSetName(const FString& NewName);
	UFUNCTION(Server, Reliable) void ServerRequestStart();
	UFUNCTION(Server, Reliable) void ServerSetLobbyGadget(EPABGadget Gadget);
	UFUNCTION(Server, Reliable) void ServerReturnToLobby();
	/** This player's loading screen for the current map is gone; the countdown waits for it (APABGameMode). */
	UFUNCTION(Server, Reliable) void ServerLoadingScreenDone();

	void SetMenuOpen(bool bOpen);
	bool IsMenuOpen() const { return bMenuOpen; }
	bool IsScoreboardHeld() const { return bScoreboardHeld; }
	void LeaveGame();

private:
	APABRider* GetRider() const;
	void UpdateSteering();
	void UpdateSpectating();
	void EnsureHUD();
	void PushRiderInputs();
	/** Ends the loading screen once this map is set up here, then reports to the server (once per map). */
	void UpdateLoadingScreen();

	void OnAccelStarted() { bAccelHeld = true; }
	void OnAccelCompleted() { bAccelHeld = false; }
	void OnBoostStarted() { bBoostHeld = true; }
	void OnBoostCompleted() { bBoostHeld = false; }
	void OnPrimaryStarted();
	void OnPrimaryCompleted();
	void OnSecondaryStarted();
	void OnSecondaryCompleted();
	void OnStart();
	void OnMenu();
	void OnScoresStarted() { bScoreboardHeld = true; }
	void OnScoresCompleted() { bScoreboardHeld = false; }
	void OnGadget1() { ServerSetLobbyGadget(EPABGadget::Magnet); }
	void OnGadget2() { ServerSetLobbyGadget(EPABGadget::Glove); }
	void OnGadget3() { ServerSetLobbyGadget(EPABGadget::Lance); }

	UInputAction* MakeAction(const TCHAR* Name);
	/** (Re)maps every action to its key: remappable ones from UPABGameUserSettings, the rest fixed. */
	void ApplyKeyBindings();

	/** Remappable actions, indexed by EPABKeyAction. */
	UPROPERTY(Transient) TArray<TObjectPtr<UInputAction>> BindableActions;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MenuAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> GadgetActions[3];
	FDelegateHandle KeyBindingsHandle;

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY(Transient) TArray<TObjectPtr<UInputAction>> Actions;
	UPROPERTY(Transient) TObjectPtr<UPABHUDWidget> HUDWidget;

	bool bAccelHeld = false;
	bool bBoostHeld = false;
	bool bPrimaryHeld = false;
	bool bSecondaryHeld = false;
	bool bMenuOpen = false;
	bool bScoreboardHeld = false;
	bool bNameSent = false;
	TWeakObjectPtr<AActor> SpectateTarget;
	/** Map whose loading screen end was reported to the server (the controller is kept across arena travel). */
	TWeakObjectPtr<UWorld> LoadedReportedWorld;
};
