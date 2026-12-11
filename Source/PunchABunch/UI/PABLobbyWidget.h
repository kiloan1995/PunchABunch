// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABLobbyWidget.generated.h"

class APABLobbyGameState;
class APABLobbyPlayerController;
class APABPlayerState;
class UBorder;
class UImage;
class UPanelWidget;
class UPABButton;
class UPABLobbyPlayerRow;
class UPABPlaque;
class UPABSelector;
class UTextBlock;
class UTexture2D;

/**
 * What both lobby screens share: player list, house color, arena card, Settings and Leave. The host and the
 * guests get their own screens (WBP_PAB_LobbyHost from Artboard/styles_lobby_host, WBP_PAB_LobbyClient from
 * Artboard/styles_lobby_client); APABLobbyPlayerController opens the one for its role.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABLobbyWidget : public UPABMenuWidget
{
	GENERATED_BODY()

public:
	void UpdateLobby();

	/** Player rows made for PlayerList (rows placed in the designer are used first). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Lobby")
	TSubclassOf<UPABLobbyPlayerRow> RowClass;

	/** Arena card picture while the arenas are played in random order. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Lobby")
	TObjectPtr<UTexture2D> RandomArenaThumbnail;

protected:
	virtual void NativeOnInitialized() override;

	/** Role-specific part of UpdateLobby: rules, ready/start state. ArenaName is "Random Arenas" without a fixed arena. */
	virtual void UpdateRole(const APABLobbyGameState& GS, const APABPlayerState& Me, const FString& ArenaName, bool bFixedArena, int32 Waiting) {}
	/** "Players (n/10)". */
	virtual void SetPlayersHeading(const FText& Heading) {}

	/** Runs Action with the owning lobby controller when Button is clicked. */
	void BindAction(UPABButton* Button, TFunction<void(APABLobbyPlayerController*)> Action);
	APABLobbyPlayerController* GetPC() const;

	static constexpr int32 MaxRows = 10;

	/** Back (host) / Leave Lobby (guest). */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UPABButton> LeaveButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UPABButton> SettingsButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UPABButton> ColorPrev;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UPABButton> ColorNext;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UBorder> ColorSwatch;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UTextBlock> ColorName;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UTextBlock> ArenaTitle;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UImage> Thumb;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby", meta = (BindWidget)) TObjectPtr<UPanelWidget> PlayerList;

private:
	void FillRows();
	/** Shows the arena picture in Thumb; the designed brush's size decides the crop (centre slice of the 16:9 picture). */
	void SetThumbnail(UTexture2D* Texture);
	void OpenOptions();

	UPROPERTY(Transient) TArray<TObjectPtr<UPABLobbyPlayerRow>> Rows;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> ShownThumb;
	bool bThumbSet = false;
};

/** Host lobby (WBP_PAB_LobbyHost): arena and rules pickers, player list, Start Game. */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABLobbyHostWidget : public UPABLobbyWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void UpdateRole(const APABLobbyGameState& GS, const APABPlayerState& Me, const FString& ArenaName, bool bFixedArena, int32 Waiting) override;
	virtual void SetPlayersHeading(const FText& Heading) override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> ArenaPrev;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> ArenaNext;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UTextBlock> ArenaValue;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABSelector> LivesSelector;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABSelector> SpeedSelector;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UTextBlock> PlayersHeading;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Host", meta = (BindWidget)) TObjectPtr<UPABButton> StartButton;
};

/** Guest lobby (WBP_PAB_LobbyClient): Ready, the host's rules on the arena card, player list. */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABLobbyClientWidget : public UPABLobbyWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void UpdateRole(const APABLobbyGameState& GS, const APABPlayerState& Me, const FString& ArenaName, bool bFixedArena, int32 Waiting) override;
	virtual void SetPlayersHeading(const FText& Heading) override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UPABButton> ReadyButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> RoundsValue;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> LivesValue;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UTextBlock> SpeedValue;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Lobby|Client", meta = (BindWidget)) TObjectPtr<UPABPlaque> PlayersPlaque;

private:
	bool bLastReady = false;
};
