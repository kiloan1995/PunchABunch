// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABLobbyWidget.generated.h"

class APABLobbyPlayerController;
class APABPlayerState;
class UBorder;
class UImage;
class UPanelWidget;
class UPABButton;
class UPABLobbyPlayerRow;
class UPABOptionsWidget;
class UPABPlaque;
class UPABSelector;
class UTextBlock;
class UTexture2D;

/**
 * Lobby screen (WBP_PAB_Lobby) in two layouts: HostLayer (Artboard/styles_lobby_host: rules, arena card,
 * wizards, Start) and ClientLayer (Artboard/styles_lobby_client: logo, Ready / Settings / Leave, arena card,
 * wizards). The one for the local player's role is shown; Options replaces MainLayer while open.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABLobbyWidget : public UPABMenuWidget
{
	GENERATED_BODY()

public:
	void UpdateLobby();

	/** Player rows made for HostPlayerList / ClientPlayerList. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Lobby")
	TSubclassOf<UPABLobbyPlayerRow> HostRowClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Lobby")
	TSubclassOf<UPABLobbyPlayerRow> ClientRowClass;

	/** Arena card picture while the arenas are played in random order. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Lobby")
	TObjectPtr<UTexture2D> RandomArenaThumbnail;

	/** Lines the status chip cycles through. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Lobby")
	TArray<FText> Tips;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Lobby", meta = (ClampMin = 1))
	float TipInterval = 7.f;

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UWidget> MainLayer;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UWidget> HostLayer;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UWidget> ClientLayer;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UPABOptionsWidget> Options;

	// Host layout
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> HostBackButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> HostSettingsButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> ArenaPrev;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> ArenaNext;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UTextBlock> ArenaValue;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABSelector> LivesSelector;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABSelector> SpeedSelector;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> HostColorPrev;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> HostColorNext;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UBorder> HostColorSwatch;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UTextBlock> HostColorName;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UTextBlock> HostArenaTitle;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UImage> HostThumb;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UTextBlock> HostRoundsText;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UTextBlock> HostPlayersHeading;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPanelWidget> HostPlayerList;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> StartButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UTextBlock> HostStatus;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UTextBlock> HostTip;

	// Client layout
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UPABButton> ReadyButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UPABButton> ClientSettingsButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UPABButton> LeaveButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UPABButton> ClientColorPrev;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UPABButton> ClientColorNext;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UBorder> ClientColorSwatch;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> ClientColorName;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> ClientArenaTitle;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UImage> ClientThumb;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> ClientRoundsValue;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> ClientLivesValue;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> ClientSpeedValue;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UPABPlaque> ClientPlayersPlaque;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UPanelWidget> ClientPlayerList;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> ClientStatus;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> ClientTip;

private:
	static constexpr int32 MaxRows = 8;

	void FillRows(UPanelWidget* List, TSubclassOf<UPABLobbyPlayerRow> RowClass, TArray<TObjectPtr<UPABLobbyPlayerRow>>& OutRows);
	/** Shows the arena picture in a thumbnail; the designed brush's size decides the crop (centre slice of the 16:9 picture). */
	static void SetThumbnail(UImage* Image, UTexture2D* Texture);
	/** Fades between the lobby and the settings screen. */
	void ShowOptions(bool bShow);
	void ApplyOptions(bool bShow);
	void SetTip(int32 Index);
	APABLobbyPlayerController* GetPC() const;

	UPROPERTY(Transient) TArray<TObjectPtr<UPABLobbyPlayerRow>> HostRows;
	UPROPERTY(Transient) TArray<TObjectPtr<UPABLobbyPlayerRow>> ClientRows;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> ShownThumb;
	bool bLastReady = false;
	int32 TipIndex = 0;
	float TipTimer = 0.f;
};
