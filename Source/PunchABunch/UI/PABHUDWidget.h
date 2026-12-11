// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABHUDWidget.generated.h"

class APABPlayerState;
class UPanelWidget;
class UPABButton;
class UPABPauseMenuWidget;
class UPABPlaque;
class UPABPlayerCard;
class UPABScoreRow;
class UTextBlock;
class UWidgetAnimation;

/**
 * In-game HUD (WBP_PAB_HUD): player cards with hat-lives, phase banner, out-of-bounds edges,
 * scoreboard; opens the pause menu (its own menu, PauseMenuClass) while the controller's menu is open.
 * Animations: BannerPop (played when the big banner text changes),
 * ScoreboardIn (played when the scoreboard opens).
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void UpdateHUD(float DeltaTime);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB HUD")
	TSubclassOf<UPABPlayerCard> CardClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB HUD")
	TSubclassOf<UPABScoreRow> ScoreRowClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB HUD")
	TSubclassOf<UPABPauseMenuWidget> PauseMenuClass;

	/** Banner color when no player's house color applies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB HUD")
	FLinearColor BannerColor = FLinearColor::Yellow;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB HUD")
	FLinearColor BannerRespawnColor = FLinearColor(0.8f, 0.6f, 1.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB HUD")
	FLinearColor BannerNeutralColor = FLinearColor::White;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UPanelWidget> CardRow;
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UTextBlock> BannerBig;
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UTextBlock> BannerSmall;
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UTextBlock> ThornText;
	/** Controls hint; its text follows the player's key bindings. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> ControlsHelp;
	/** Out-of-bounds edges, designed at full strength; the code fades this widget's render opacity. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UWidget> OutOfBounds;

	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UWidget> ScorePanel;
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UPABPlaque> ScoreTitle;
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UPABScoreRow> ScoreHeader;
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UPanelWidget> ScoreList;
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UTextBlock> AwardsText;
	/** Final scoreboard, host: takes everybody back to the lobby. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UPABButton> LobbyButton;
	/** Final scoreboard, guests: hold to leave the game (its Progress bar fills while held). */
	UPROPERTY(BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidget)) TObjectPtr<UPABButton> LeaveHoldButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidgetAnimOptional)) TObjectPtr<UWidgetAnimation> BannerPop;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "PAB HUD", meta = (BindWidgetAnimOptional)) TObjectPtr<UWidgetAnimation> ScoreboardIn;

private:
	static constexpr int32 MaxPlayers = 10;
	static constexpr int32 MaxHats = 5;
	static constexpr float LeaveHoldTime = 2.f;

	void UpdateCards(const TArray<APABPlayerState*>& Players);
	void UpdateScoreboard(bool bVisible);
	void UpdateLeaveHold(float DeltaTime);
	void SetBanner(const FString& Big, const FString& Small, const FLinearColor& Color);
	void UpdateControlsHelp();

	FDelegateHandle KeyBindingsHandle;

	UPROPERTY(Transient) TArray<TObjectPtr<UPABPlayerCard>> Cards;
	UPROPERTY(Transient) TArray<TObjectPtr<UPABScoreRow>> ScoreRows;

	float OOBShown = 0.f;
	float LeaveHeld = 0.f;
	bool bLobbyRequested = false;
	bool bLeaving = false;
	bool bScoreboardShown = false;
	bool bPauseMenuOpen = false;
	int32 LastCountdownBeat = -1;
	float FlyTextTime = 0.f;
	int32 LastPhase = -1;
};
